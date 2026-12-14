// energy history: date maths, file upgrade padding, hiding a day and its month bar

#include "energy_history.h"

using emsesp::EnergyHistory;

static const char * const EH_ZONES[] = {
    "CET-1CEST,M3.5.0,M10.5.0/3", // Amsterdam: DST 28 Mar and 31 Oct 2027
    "EST5EDT,M3.2.0,M11.1.0",     // New York: DST 14 Mar and 7 Nov 2027
    "UTC0",
};

// run fn in each time zone, then put the host zone back
template <typename F>
static void eh_in_zones(F fn) {
    const char *      tz  = getenv("TZ");
    const std::string old = tz ? tz : "";
    for (const char * zone : EH_ZONES) {
        setenv("TZ", zone, 1);
        tzset();
        fn(zone);
    }
    if (tz) {
        setenv("TZ", old.c_str(), 1);
    } else {
        unsetenv("TZ");
    }
    tzset();
}

static EnergyHistory::Sample eh_sample(uint32_t ymd, uint32_t compr_total) {
    EnergyHistory::Sample s;
    s.ymd = ymd;
    for (auto & c : s.c) {
        c = EnergyHistory::MISSING;
    }
    s.c[EnergyHistory::COMP_TOTAL] = compr_total;
    return s;
}

// compr_total in centi-kWh for the stored bar ending on ymd, or -1 if there is none
static int32_t eh_bar(JsonObject out, uint32_t ymd, bool * excluded = nullptr, bool * gap = nullptr) {
    JsonArray points = out["points"];
    for (JsonObject pt : points) {
        if (pt["t"].is<const char *>() || pt["d"].as<uint32_t>() != ymd) {
            continue;
        }
        if (excluded) {
            *excluded = pt["x"] | false;
        }
        if (gap) {
            *gap = pt["g"] | false;
        }
        return (int32_t)lround(pt["v"][EnergyHistory::COMP_TOTAL].as<double>() * 100);
    }
    return -1;
}

void energy_history_day_diff_test() {
    eh_in_zones([](const char * zone) {
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, EnergyHistory::ymd_day_diff(20270327, 20270328), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(2, EnergyHistory::ymd_day_diff(20270327, 20270329), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, EnergyHistory::ymd_day_diff(20270313, 20270314), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(2, EnergyHistory::ymd_day_diff(20270313, 20270315), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(2, EnergyHistory::ymd_day_diff(20271030, 20271101), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(2, EnergyHistory::ymd_day_diff(20271106, 20271108), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, EnergyHistory::ymd_day_diff(20261231, 20270101), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(2, EnergyHistory::ymd_day_diff(20240228, 20240301), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, EnergyHistory::ymd_day_diff(20270328, 20270328), zone);
        TEST_ASSERT_EQUAL_INT_MESSAGE(-1, EnergyHistory::ymd_day_diff(0, 20270328), zone);
    });
}

void energy_history_month_gap_test() {
    eh_in_zones([](const char * zone) {
        TEST_ASSERT_FALSE_MESSAGE(EnergyHistory::month_gap(20261130, 20261231), zone);
        TEST_ASSERT_FALSE_MESSAGE(EnergyHistory::month_gap(20261231, 20270131), zone); // year change
        TEST_ASSERT_FALSE_MESSAGE(EnergyHistory::month_gap(20270228, 20270331), zone); // over the spring DST change
        TEST_ASSERT_FALSE_MESSAGE(EnergyHistory::month_gap(20240229, 20240331), zone); // leap year
        TEST_ASSERT_FALSE_MESSAGE(EnergyHistory::month_gap(20271031, 20271130), zone); // over the autumn DST change
        TEST_ASSERT_TRUE_MESSAGE(EnergyHistory::month_gap(20261130, 20270131), zone);  // December missing
        TEST_ASSERT_TRUE_MESSAGE(EnergyHistory::month_gap(20261115, 20261231), zone);  // started mid-month
        TEST_ASSERT_TRUE_MESSAGE(EnergyHistory::month_gap(20230227, 20230331), zone);
        TEST_ASSERT_FALSE_MESSAGE(EnergyHistory::month_gap(0, 20261231), zone);
    });
}

// a day bar over a missing day is flagged, also across the DST change
void energy_history_gap_bar_test() {
    eh_in_zones([](const char * zone) {
        const EnergyHistory::Sample days[] = {eh_sample(20270326, 100), eh_sample(20270327, 200), eh_sample(20270329, 500)};
        EnergyHistory::test_set(days, 3, nullptr, 0);
        JsonDocument doc;
        JsonObject   out = doc.to<JsonObject>();
        EnergyHistory::toJson(out, "day");
        bool gap = true;
        TEST_ASSERT_EQUAL_INT32_MESSAGE(100, eh_bar(out, 20270327, nullptr, &gap), zone);
        TEST_ASSERT_FALSE_MESSAGE(gap, zone);
        TEST_ASSERT_EQUAL_INT32_MESSAGE(300, eh_bar(out, 20270329, nullptr, &gap), zone);
        TEST_ASSERT_TRUE_MESSAGE(gap, zone);
    });
}

// a file with 12 counters keeps its date and values, the 6 new slots become MISSING (no lifetime-total spike)
void energy_history_widen_test() {
    uint32_t raw[1 + 12];
    raw[0] = 20261130;
    for (uint8_t i = 0; i < 12; i++) {
        raw[1 + i] = 1000u * (i + 1);
    }
    EnergyHistory::Sample s;
    EnergyHistory::widen_sample((const uint8_t *)raw, 12, s);
    TEST_ASSERT_EQUAL_UINT32(20261130, s.ymd);
    for (uint8_t i = 0; i < 12; i++) {
        TEST_ASSERT_EQUAL_UINT32(1000u * (i + 1), s.c[i]);
    }
    for (uint8_t i = 12; i < EnergyHistory::N_COUNTERS; i++) {
        TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[i]);
    }

    // the new slots have no delta against the next (18-counter) day
    EnergyHistory::Sample next = s;
    next.ymd                   = 20261201;
    next.c[0] += 150;
    next.c[EnergyHistory::GAS_HEAT]    = 500000; // lifetime gas total, first seen
    const EnergyHistory::Sample days[] = {s, next};
    EnergyHistory::test_set(days, 2, nullptr, 0);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "day");
    TEST_ASSERT_EQUAL_INT32(150, eh_bar(out, 20261201));
    bool      found  = false;
    JsonArray points = out["points"];
    for (JsonObject pt : points) {
        if (pt["d"].as<uint32_t>() == 20261201 && !pt["t"].is<const char *>()) {
            found = true;
            TEST_ASSERT_TRUE(pt["v"][EnergyHistory::GAS_HEAT].as<double>() == 0);
        }
    }
    TEST_ASSERT_TRUE(found);
}

// hiding a day zeroes its bar, leaves the next day alone and takes it out of its month; showing it again undoes both
void energy_history_exclude_test() {
    // a counter reset on 28 Nov shows as an 11 kWh spike
    const EnergyHistory::Sample days[] = {
        eh_sample(20261126, 1000),
        eh_sample(20261127, 1100),
        eh_sample(20261128, 2200),
        eh_sample(20261129, 2300),
        eh_sample(20261130, 2400),
    };
    const EnergyHistory::Sample months[] = {eh_sample(20261031, 0), eh_sample(20261130, 2400)};
    EnergyHistory::test_set(days, 5, months, 2);

    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    bool         x   = true;
    EnergyHistory::toJson(out, "day");
    TEST_ASSERT_EQUAL_INT32(1100, eh_bar(out, 20261128, &x));
    TEST_ASSERT_FALSE(x);
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    TEST_ASSERT_EQUAL_INT32(2400, eh_bar(out, 20261130));

    out = doc.to<JsonObject>();
    TEST_ASSERT_TRUE(EnergyHistory::command("exclude 20261128", 0, out));
    TEST_ASSERT_TRUE(out["excluded"].as<bool>());

    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "day");
    TEST_ASSERT_EQUAL_INT32(0, eh_bar(out, 20261128, &x));
    TEST_ASSERT_TRUE(x);
    TEST_ASSERT_EQUAL_INT32(100, eh_bar(out, 20261129, &x));
    TEST_ASSERT_FALSE(x);
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    TEST_ASSERT_EQUAL_INT32(1300, eh_bar(out, 20261130));

    out = doc.to<JsonObject>();
    TEST_ASSERT_TRUE(EnergyHistory::command("exclude 20261128", 0, out));
    TEST_ASSERT_FALSE(out["excluded"].as<bool>());
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    TEST_ASSERT_EQUAL_INT32(2400, eh_bar(out, 20261130));

    // a day outside the history, and a non-admin caller
    out = doc.to<JsonObject>();
    TEST_ASSERT_FALSE(EnergyHistory::command("exclude 20260101", 0, out));
    TEST_ASSERT_EQUAL_STRING("day not found", out["message"].as<const char *>());
    {
        Command::CallerRights guest(false);
        out = doc.to<JsonObject>();
        TEST_ASSERT_FALSE(EnergyHistory::command("exclude 20261128", 0, out));
        TEST_ASSERT_EQUAL_STRING("admin only", out["message"].as<const char *>());
    }

    out = doc.to<JsonObject>();
    EnergyHistory::command("reset", 0, out);
}

// compr_total in centi-kWh of the running month bar, or -1 if there is none
static int32_t eh_running_month(JsonObject out) {
    JsonArray points = out["points"];
    for (JsonObject pt : points) {
        if (pt["t"] == "month") {
            return (int32_t)lround(pt["v"][EnergyHistory::COMP_TOTAL].as<double>() * 100);
        }
    }
    return -1;
}

// YYYYMMDD of a day in the month two months before today, so the running month always ends after it
static uint32_t eh_two_months_ago(int mday) {
    time_t now = time(nullptr);
    tm     t{};
    localtime_r(&now, &t);
    t.tm_mon -= 2;
    t.tm_mday  = mday;
    t.tm_hour  = 12;
    t.tm_isdst = -1;
    mktime(&t);
    return (uint32_t)(t.tm_year + 1900) * 10000u + (uint32_t)(t.tm_mon + 1) * 100u + (uint32_t)t.tm_mday;
}

// before any month is stored, the month view shows the running month from the first stored day
void energy_history_running_month_test() {
    const uint32_t              d      = eh_two_months_ago(5);
    const EnergyHistory::Sample days[] = {eh_sample(d, 1000), eh_sample(d + 1, 1250), eh_sample(d + 2, 1400)};
    EnergyHistory::test_set(days, 3, nullptr, 0);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    // standalone has no devices, so the live counters are the last stored day
    TEST_ASSERT_EQUAL_INT32(400, eh_running_month(out));
    TEST_ASSERT_EQUAL_UINT32(1, out["points"].size());
    // the year view reads the same month points
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "year");
    TEST_ASSERT_EQUAL_INT32(400, eh_running_month(out));
}

// the month the history started in gets a bar up to its first month sample, marked as starting mid-month
void energy_history_first_month_test() {
    const EnergyHistory::Sample days[] = {
        eh_sample(20261105, 1000),
        eh_sample(20261130, 3000),
        eh_sample(20261231, 5500),
    };
    const EnergyHistory::Sample months[] = {eh_sample(20261130, 3000), eh_sample(20261231, 5500)};
    EnergyHistory::test_set(days, 3, months, 2);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    bool gap = true;
    TEST_ASSERT_EQUAL_INT32(2000, eh_bar(out, 20261130, nullptr, &gap));
    TEST_ASSERT_FALSE(gap);
    TEST_ASSERT_EQUAL_INT32(2500, eh_bar(out, 20261231, nullptr, &gap));
    TEST_ASSERT_FALSE(gap);
    bool      partial = false;
    JsonArray points  = out["points"];
    for (JsonObject pt : points) {
        if (pt["d"].as<uint32_t>() == 20261130 && !pt["t"].is<const char *>()) {
            partial = pt["s"] | false;
        }
    }
    TEST_ASSERT_TRUE(partial);

    // n=1 keeps the newest completed month only
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month", 1);
    TEST_ASSERT_EQUAL_INT32(-1, eh_bar(out, 20261130));
    TEST_ASSERT_EQUAL_INT32(2500, eh_bar(out, 20261231));
}

// a history started on the 1st stores its first day as the last day of the month before, so that month is a whole bar
void energy_history_start_on_first_test() {
    const EnergyHistory::Sample days[]   = {eh_sample(20261130, 1000), eh_sample(20261215, 2000), eh_sample(20261231, 3000)};
    const EnergyHistory::Sample months[] = {eh_sample(20261231, 3000)};
    EnergyHistory::test_set(days, 3, months, 1);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    bool gap = true;
    TEST_ASSERT_EQUAL_INT32(2000, eh_bar(out, 20261231, nullptr, &gap));
    TEST_ASSERT_FALSE(gap);
    bool      partial = true;
    JsonArray points  = out["points"];
    for (JsonObject pt : points) {
        if (pt["d"].as<uint32_t>() == 20261231 && !pt["t"].is<const char *>()) {
            partial = pt["s"] | false;
        }
    }
    TEST_ASSERT_FALSE(partial);
}

void run_energy_history_tests() {
    RUN_TEST(energy_history_day_diff_test);
    RUN_TEST(energy_history_month_gap_test);
    RUN_TEST(energy_history_gap_bar_test);
    RUN_TEST(energy_history_widen_test);
    RUN_TEST(energy_history_exclude_test);
    RUN_TEST(energy_history_running_month_test);
    RUN_TEST(energy_history_first_month_test);
    RUN_TEST(energy_history_start_on_first_test);
}
