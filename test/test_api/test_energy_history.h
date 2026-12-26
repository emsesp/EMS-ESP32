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
    EnergyHistory::widen_sample((const uint8_t *)raw, 12, 3, s);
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
            TEST_ASSERT_TRUE(pt["v"][EnergyHistory::GAS_HEAT].isNull()); // not recorded the day before
        }
    }
    TEST_ASSERT_TRUE(found);
}

// an 18-counter file gets the starts and minutes slots as MISSING: the first day with them has no spike, the next one counts
void energy_history_widen_starts_test() {
    uint32_t raw[1 + 18];
    raw[0] = 20261209;
    for (uint8_t i = 0; i < 18; i++) {
        raw[1 + i] = EnergyHistory::MISSING;
    }
    raw[1 + EnergyHistory::COMP_TOTAL] = 1000;
    EnergyHistory::Sample s;
    EnergyHistory::widen_sample((const uint8_t *)raw, 18, 3, s);
    TEST_ASSERT_EQUAL_UINT32(1000, s.c[EnergyHistory::COMP_TOTAL]);
    for (uint8_t i = EnergyHistory::BURN_STARTS; i < EnergyHistory::N_COUNTERS; i++) {
        TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[i]);
    }

    EnergyHistory::Sample d10 = s;
    d10.ymd                   = 20261210;
    d10.c[EnergyHistory::COMP_STARTS] = 1234500; // 12345 lifetime starts, first seen
    d10.c[EnergyHistory::COMP_MIN]    = 9000000; // 90000 lifetime minutes
    EnergyHistory::Sample d11         = d10;
    d11.ymd                           = 20261211;
    d11.c[EnergyHistory::COMP_STARTS] += 1200; // 12 starts
    d11.c[EnergyHistory::COMP_MIN] += 36000;   // 360 minutes
    const EnergyHistory::Sample days[] = {s, d10, d11};
    EnergyHistory::test_set(days, 3, nullptr, 0);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "day");
    TEST_ASSERT_EQUAL_STRING("comp_starts", out["counters"][EnergyHistory::COMP_STARTS].as<const char *>());
    int       seen   = 0;
    JsonArray points = out["points"];
    for (JsonObject pt : points) {
        if (pt["t"].is<const char *>()) {
            continue;
        }
        const uint32_t d = pt["d"];
        if (d == 20261210) {
            seen++;
            // first day with the new slots: no data yet, not 0 starts
            TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_STARTS].isNull());
            TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_MIN].isNull());
        } else if (d == 20261211) {
            seen++;
            TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_STARTS].as<double>() == 12);
            TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_MIN].as<double>() == 360);
        }
    }
    TEST_ASSERT_EQUAL_INT(2, seen);
}

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
// a v3 file with 28 counters has the starts at slot 18, before cooling: the kWh stay, the rest moves up two slots
void energy_history_widen_v3_28_test() {
    uint32_t raw[1 + 28];
    raw[0] = 20261205;
    for (uint8_t i = 0; i < 28; i++) {
        raw[1 + i] = 1000u * (i + 1);
    }
    EnergyHistory::Sample s;
    EnergyHistory::widen_sample((const uint8_t *)raw, 28, 3, s);
    TEST_ASSERT_EQUAL_UINT32(20261205, s.ymd);
    for (uint8_t i = 0; i < EnergyHistory::COMP_COOL; i++) {
        TEST_ASSERT_EQUAL_UINT32(1000u * (i + 1), s.c[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[EnergyHistory::COMP_COOL]);
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[EnergyHistory::SUPP_COOL]);
    for (uint8_t i = EnergyHistory::COMP_COOL; i < 28; i++) {
        TEST_ASSERT_EQUAL_UINT32(1000u * (i + 1), s.c[i + 2]);
    }
    TEST_ASSERT_EQUAL_UINT32(1000u * 19, s.c[EnergyHistory::BURN_STARTS]);
    TEST_ASSERT_EQUAL_UINT32(1000u * 28, s.c[EnergyHistory::T_MAX]);

    // a v4 file is only padded at the end
    EnergyHistory::widen_sample((const uint8_t *)raw, 28, 4, s);
    for (uint8_t i = 0; i < 28; i++) {
        TEST_ASSERT_EQUAL_UINT32(1000u * (i + 1), s.c[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[28]);
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[29]);
}

static void eh_temps(EnergyHistory::Sample & s, int16_t mean, int16_t lo, int16_t hi, uint32_t hdd) {
    s.c[EnergyHistory::T_MEAN] = EnergyHistory::TEMP_ZERO + mean;
    s.c[EnergyHistory::T_MIN]  = EnergyHistory::TEMP_ZERO + lo;
    s.c[EnergyHistory::T_MAX]  = EnergyHistory::TEMP_ZERO + hi;
    s.c[EnergyHistory::HDD]    = hdd;
}

// day bars carry the day's own outdoor temperatures (negative ones too) and the degree days as a difference;
// a day without readings sends null, and degree days missing in the older sample give no spike
void energy_history_outdoor_test() {
    EnergyHistory::Sample d1 = eh_sample(20261201, 100);
    EnergyHistory::Sample d2 = eh_sample(20261202, 200);
    EnergyHistory::Sample d3 = eh_sample(20261203, 300);
    EnergyHistory::Sample d4 = eh_sample(20261204, 400);
    eh_temps(d2, -25, -61, 12, 5000);   // HDD missing in d1 (older file)
    eh_temps(d3, 35, -10, 80, 6200);    // 12.0 K·day
    eh_temps(d4, 160, 120, 210, 6200);  // above the base: no degree days
    d4.c[EnergyHistory::T_MEAN] = EnergyHistory::MISSING; // no readings that day
    d4.c[EnergyHistory::T_MIN]  = EnergyHistory::MISSING;
    d4.c[EnergyHistory::T_MAX]  = EnergyHistory::MISSING;
    const EnergyHistory::Sample days[] = {d1, d2, d3, d4};
    EnergyHistory::test_set(days, 4, nullptr, 0);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "day");
    int       seen   = 0;
    JsonArray points = out["points"];
    for (JsonObject pt : points) {
        if (pt["t"].is<const char *>()) {
            continue;
        }
        JsonArray      v = pt["v"];
        const uint32_t d = pt["d"];
        if (d == 20261202) {
            seen++;
            TEST_ASSERT_TRUE(v[(size_t)EnergyHistory::HDD].as<double>() == 0);
            TEST_ASSERT_FLOAT_WITHIN(0.001f, -2.5f, v[(size_t)EnergyHistory::T_MEAN].as<float>());
            TEST_ASSERT_FLOAT_WITHIN(0.001f, -6.1f, v[(size_t)EnergyHistory::T_MIN].as<float>());
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.2f, v[(size_t)EnergyHistory::T_MAX].as<float>());
        } else if (d == 20261203) {
            seen++;
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 12.0f, v[(size_t)EnergyHistory::HDD].as<float>());
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.5f, v[(size_t)EnergyHistory::T_MEAN].as<float>());
        } else if (d == 20261204) {
            seen++;
            TEST_ASSERT_TRUE(v[(size_t)EnergyHistory::HDD].as<double>() == 0);
            TEST_ASSERT_TRUE(v[(size_t)EnergyHistory::T_MEAN].isNull());
        }
    }
    TEST_ASSERT_EQUAL_INT(3, seen);
}

// a month's outdoor temperatures: mean of the day means, lowest min, highest max; days of other months
// and days without readings are left out, and today can be added as one more day
void energy_history_month_temps_test() {
    EnergyHistory::Sample d0 = eh_sample(20261130, 100);
    EnergyHistory::Sample d1 = eh_sample(20261201, 200);
    EnergyHistory::Sample d2 = eh_sample(20261202, 300);
    EnergyHistory::Sample d3 = eh_sample(20261203, 400);
    eh_temps(d0, -100, -150, -50, 0);
    eh_temps(d1, 20, -30, 60, 0);
    eh_temps(d2, 40, 10, 90, 0);
    const EnergyHistory::Sample days[] = {d0, d1, d2, d3};
    EnergyHistory::test_set(days, 4, nullptr, 0);

    EnergyHistory::Sample m{};
    TEST_ASSERT_TRUE(EnergyHistory::month_temps(202612, m));
    TEST_ASSERT_EQUAL_INT32(30, (int32_t)m.c[EnergyHistory::T_MEAN] - (int32_t)EnergyHistory::TEMP_ZERO);
    TEST_ASSERT_EQUAL_INT32(-30, (int32_t)m.c[EnergyHistory::T_MIN] - (int32_t)EnergyHistory::TEMP_ZERO);
    TEST_ASSERT_EQUAL_INT32(90, (int32_t)m.c[EnergyHistory::T_MAX] - (int32_t)EnergyHistory::TEMP_ZERO);

    TEST_ASSERT_TRUE(EnergyHistory::month_temps(202612, m, -60, 1, -80, -20));
    TEST_ASSERT_EQUAL_INT32(0, (int32_t)m.c[EnergyHistory::T_MEAN] - (int32_t)EnergyHistory::TEMP_ZERO);
    TEST_ASSERT_EQUAL_INT32(-80, (int32_t)m.c[EnergyHistory::T_MIN] - (int32_t)EnergyHistory::TEMP_ZERO);

    TEST_ASSERT_FALSE(EnergyHistory::month_temps(202610, m));
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, m.c[EnergyHistory::T_MEAN]);
}

// the day's readings are kept over a restart on the same day, dropped for another day or when corrupted
// (power cycle); a day closed with under 6 h of readings stores no temperatures and adds no degree days
void energy_history_outdoor_restore_test() {
    const time_t   now   = time(nullptr);
    const tm *     tm_   = localtime(&now);
    const uint32_t today = (uint32_t)(tm_->tm_year + 1900) * 10000 + (tm_->tm_mon + 1) * 100 + tm_->tm_mday;

    EnergyHistory::Sample prev = eh_sample(20261201, 0);
    prev.c[EnergyHistory::HDD] = 5000;
    EnergyHistory::Sample s    = eh_sample(20261202, 0);

    EnergyHistory::restore_outdoor(0);
    for (int i = 0; i < 36; i++) {
        EnergyHistory::add_outdoor(i < 18 ? 20 : 40); // mean 3.0 °C
    }
    TEST_ASSERT_TRUE(EnergyHistory::restore_outdoor(today));
    TEST_ASSERT_EQUAL_UINT16(36, EnergyHistory::outdoor_count());
    EnergyHistory::fill_outdoor(s, &prev, true);
    TEST_ASSERT_EQUAL_INT32(30, (int32_t)s.c[EnergyHistory::T_MEAN] - (int32_t)EnergyHistory::TEMP_ZERO);
    TEST_ASSERT_EQUAL_INT32(20, (int32_t)s.c[EnergyHistory::T_MIN] - (int32_t)EnergyHistory::TEMP_ZERO);
    TEST_ASSERT_EQUAL_INT32(40, (int32_t)s.c[EnergyHistory::T_MAX] - (int32_t)EnergyHistory::TEMP_ZERO);
    TEST_ASSERT_EQUAL_UINT32(5000 + 1250, s.c[EnergyHistory::HDD]); // 15.5 - 3.0 = 12.5 K·day

    EnergyHistory::test_break_outdoor();
    TEST_ASSERT_FALSE(EnergyHistory::restore_outdoor(today));
    TEST_ASSERT_EQUAL_UINT16(0, EnergyHistory::outdoor_count());

    EnergyHistory::add_outdoor(30);
    TEST_ASSERT_FALSE(EnergyHistory::restore_outdoor(20000101));
    TEST_ASSERT_EQUAL_UINT16(0, EnergyHistory::outdoor_count());

    for (int i = 0; i < 35; i++) {
        EnergyHistory::add_outdoor(30);
    }
    EnergyHistory::fill_outdoor(s, &prev, true);
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[EnergyHistory::T_MEAN]);
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[EnergyHistory::T_MIN]);
    TEST_ASSERT_EQUAL_UINT32(5000, s.c[EnergyHistory::HDD]);
    EnergyHistory::fill_outdoor(s, &prev, false); // Today still shows them
    TEST_ASSERT_EQUAL_INT32(30, (int32_t)s.c[EnergyHistory::T_MEAN] - (int32_t)EnergyHistory::TEMP_ZERO);

    EnergyHistory::restore_outdoor(0);
}

// start the day again, add each reading `times` times, then fill a sample after one with prev_hdd degree days
static EnergyHistory::Sample eh_outdoor_day(std::initializer_list<int16_t> readings, int times, bool day_end, uint32_t prev_hdd = 0) {
    EnergyHistory::restore_outdoor(0);
    for (int16_t r : readings) {
        for (int i = 0; i < times; i++) {
            EnergyHistory::add_outdoor(r);
        }
    }
    EnergyHistory::Sample prev = eh_sample(20261201, 0);
    prev.c[EnergyHistory::HDD] = prev_hdd;
    EnergyHistory::Sample s    = eh_sample(20261202, 0);
    EnergyHistory::fill_outdoor(s, &prev, day_end);
    return s;
}

static int32_t eh_temp(const EnergyHistory::Sample & s, uint8_t slot) {
    return (int32_t)s.c[slot] - (int32_t)EnergyHistory::TEMP_ZERO;
}

// readings → the day's mean (rounded half away from zero), min, max and degree days; Today's share of the day
void energy_history_outdoor_calc_test() {
    // a mean of exactly half a step rounds away from zero, on both sides of 0 °C
    EnergyHistory::Sample s = eh_outdoor_day({0, 1}, 18, true);
    TEST_ASSERT_EQUAL_INT32(1, eh_temp(s, EnergyHistory::T_MEAN));
    s = eh_outdoor_day({0, -1}, 18, true);
    TEST_ASSERT_EQUAL_INT32(-1, eh_temp(s, EnergyHistory::T_MEAN));

    // frost day: -8.0 and -2.0 °C, mean -5.0 °C, 15.5 + 5.0 = 20.5 K·day on top of the previous total
    s = eh_outdoor_day({-80, -20}, 18, true, 5000);
    TEST_ASSERT_EQUAL_INT32(-50, eh_temp(s, EnergyHistory::T_MEAN));
    TEST_ASSERT_EQUAL_INT32(-80, eh_temp(s, EnergyHistory::T_MIN));
    TEST_ASSERT_EQUAL_INT32(-20, eh_temp(s, EnergyHistory::T_MAX));
    TEST_ASSERT_EQUAL_UINT32(5000 + 2050, s.c[EnergyHistory::HDD]);

    // at the base no degree days, just below it 0.1 K·day; the temperatures are stored either way
    s = eh_outdoor_day({155}, 36, true, 5000);
    TEST_ASSERT_EQUAL_UINT32(5000, s.c[EnergyHistory::HDD]);
    TEST_ASSERT_EQUAL_INT32(155, eh_temp(s, EnergyHistory::T_MEAN));
    s = eh_outdoor_day({154}, 36, true, 5000);
    TEST_ASSERT_EQUAL_UINT32(5010, s.c[EnergyHistory::HDD]);

    // no readings: no temperatures, degree days carried on; none in the previous sample (older file) or no previous sample counts as 0
    s = eh_outdoor_day({}, 0, true, 5000);
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[EnergyHistory::T_MEAN]);
    TEST_ASSERT_EQUAL_UINT32(EnergyHistory::MISSING, s.c[EnergyHistory::T_MAX]);
    TEST_ASSERT_EQUAL_UINT32(5000, s.c[EnergyHistory::HDD]);
    s = eh_outdoor_day({}, 0, true, EnergyHistory::MISSING);
    TEST_ASSERT_EQUAL_UINT32(0, s.c[EnergyHistory::HDD]);
    EnergyHistory::fill_outdoor(s, nullptr, true);
    TEST_ASSERT_EQUAL_UINT32(0, s.c[EnergyHistory::HDD]);

    // Today: 5.5 °C is 10 K·day for a whole day, scaled by the minutes so far; one reading is enough
    EnergyHistory::test_set_minute(720);
    s = eh_outdoor_day({55}, 1, false, 5000);
    TEST_ASSERT_EQUAL_UINT32(5000 + 500, s.c[EnergyHistory::HDD]);
    TEST_ASSERT_EQUAL_INT32(55, eh_temp(s, EnergyHistory::T_MEAN));
    EnergyHistory::test_set_minute(0);
    s = eh_outdoor_day({55}, 1, false, 5000);
    TEST_ASSERT_EQUAL_UINT32(5000, s.c[EnergyHistory::HDD]);
    EnergyHistory::test_set_minute(1439);
    s = eh_outdoor_day({55}, 1, false, 5000);
    TEST_ASSERT_EQUAL_UINT32(5000 + 999, s.c[EnergyHistory::HDD]);
    EnergyHistory::test_set_minute(-1);

    // the count stops at its limit instead of wrapping to 0; later readings are ignored
    eh_outdoor_day({10}, UINT16_MAX, true);
    EnergyHistory::add_outdoor(-500);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, EnergyHistory::outdoor_count());
    EnergyHistory::fill_outdoor(s, nullptr, true);
    TEST_ASSERT_EQUAL_INT32(10, eh_temp(s, EnergyHistory::T_MEAN));
    TEST_ASSERT_EQUAL_INT32(10, eh_temp(s, EnergyHistory::T_MIN));

    EnergyHistory::restore_outdoor(0);
}

#endif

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

// starts and run time added by an update in the middle of a month count from the first day that has them
void energy_history_starts_added_mid_month_test() {
    EnergyHistory::Sample nov30     = eh_sample(20261130, 1000);
    EnergyHistory::Sample dec12     = eh_sample(20261212, 2000);
    dec12.c[EnergyHistory::COMP_STARTS] = 1234500;
    dec12.c[EnergyHistory::COMP_MIN]    = 9000000;
    dec12.c[EnergyHistory::HDD]         = 5000;
    EnergyHistory::Sample dec31     = dec12;
    dec31.ymd                       = 20261231;
    dec31.c[EnergyHistory::COMP_TOTAL] = 3500;
    dec31.c[EnergyHistory::COMP_STARTS] += 300; // 3 starts
    dec31.c[EnergyHistory::COMP_MIN] += 570000; // 5700 minutes
    dec31.c[EnergyHistory::HDD] = 9000;
    const EnergyHistory::Sample days[]   = {nov30, dec12, dec31};
    const EnergyHistory::Sample months[] = {nov30, dec31};
    EnergyHistory::test_set(days, 3, months, 2);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    TEST_ASSERT_EQUAL_INT32(2500, eh_bar(out, 20261231)); // the energy still covers the whole month
    JsonObject pt = out["points"][0];
    TEST_ASSERT_EQUAL_UINT32(20261231, pt["d"].as<uint32_t>());
    TEST_ASSERT_EQUAL_UINT32(20261130, pt["p"].as<uint32_t>());
    TEST_ASSERT_EQUAL_UINT32(20261212, pt["c"].as<uint32_t>());
    TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_STARTS].as<double>() == 3);
    TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_MIN].as<double>() == 5700);
    TEST_ASSERT_TRUE(pt["v"][EnergyHistory::BURN_STARTS].isNull()); // never reported
    TEST_ASSERT_TRUE(pt["v"][EnergyHistory::HDD].isNull());         // would not match the energy of the whole month

    // the same while that month is still running (standalone has no devices, so the live counters are the last stored day)
    EnergyHistory::test_set(days, 3, months, 1);
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    pt = out["points"][0];
    TEST_ASSERT_EQUAL_STRING("month", pt["t"].as<const char *>());
    TEST_ASSERT_EQUAL_UINT32(20261212, pt["c"].as<uint32_t>());
    TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_MIN].as<double>() == 5700);

    // once the day before the update has left the stored days, the oldest day is not taken as the start
    const EnergyHistory::Sample later[] = {dec12, dec31};
    EnergyHistory::test_set(later, 2, months, 2);
    out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "month");
    pt = out["points"][0];
    TEST_ASSERT_TRUE(pt["c"].isNull());
    TEST_ASSERT_TRUE(pt["v"][EnergyHistory::COMP_MIN].isNull());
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

// YYYYMMDD of day mday, n months from today (negative is back)
static uint32_t eh_months_from_now(int n, int mday) {
    time_t now = time(nullptr);
    tm     t{};
    localtime_r(&now, &t);
    t.tm_mon += n;
    t.tm_mday  = mday;
    t.tm_hour  = 12;
    t.tm_isdst = -1;
    mktime(&t);
    return (uint32_t)(t.tm_year + 1900) * 10000u + (uint32_t)(t.tm_mon + 1) * 100u + (uint32_t)t.tm_mday;
}

// the month closed on a 1st, after an outage, after a missed 1st, and after a clock that was ahead
void energy_history_month_close_test() {
    const uint32_t this_ym  = eh_months_from_now(0, 1) / 100u;
    const uint32_t first    = eh_months_from_now(0, 1);
    const uint32_t prev     = eh_months_from_now(-1, 28);
    const uint32_t prev_mid = eh_months_from_now(-1, 13);
    const uint32_t older    = eh_months_from_now(-2, 15);
    uint16_t       count    = 0;

    // night of the 1st
    EnergyHistory::test_set(nullptr, 0, nullptr, 0);
    TEST_ASSERT_EQUAL_UINT32(prev, EnergyHistory::test_rollup(prev, prev / 100u, eh_sample(prev, 100)));
    // off since two months ago until the 1st: the month of the last stored day is closed, not the oldest open one
    EnergyHistory::test_set(nullptr, 0, nullptr, 0);
    TEST_ASSERT_EQUAL_UINT32(prev, EnergyHistory::test_rollup(prev, older / 100u, eh_sample(prev, 200)));
    // restarted after missing the 1st: the open month is closed, dated the day its counters were read
    EnergyHistory::test_set(nullptr, 0, nullptr, 0);
    TEST_ASSERT_EQUAL_UINT32(first, EnergyHistory::test_rollup(first, prev / 100u, eh_sample(prev, 300)));
    // nothing more to close in this month
    TEST_ASSERT_EQUAL_UINT32(0, EnergyHistory::test_rollup(first, this_ym, eh_sample(prev, 300)));

    // a clock a month ahead closes last month early (dated in this month), once corrected that month closes again and replaces it
    EnergyHistory::test_set(nullptr, 0, nullptr, 0);
    TEST_ASSERT_EQUAL_UINT32(first, EnergyHistory::test_rollup(first, prev / 100u, eh_sample(first, 100), &count, this_ym));
    TEST_ASSERT_EQUAL_UINT32(0, EnergyHistory::test_rollup(prev_mid, this_ym, eh_sample(prev_mid, 110), &count, prev / 100u));
    TEST_ASSERT_EQUAL_UINT32(prev, EnergyHistory::test_rollup(prev, prev / 100u, eh_sample(prev, 200), &count));
    TEST_ASSERT_EQUAL_UINT16(1, count);

    // a clock set back by years adds its month and keeps the real ones
    EnergyHistory::test_set(nullptr, 0, nullptr, 0);
    EnergyHistory::test_rollup(prev, prev / 100u, eh_sample(prev, 100), &count);
    TEST_ASSERT_EQUAL_UINT32(20210131, EnergyHistory::test_rollup(20210131, this_ym, eh_sample(20210131, 5), &count, 202102));
    TEST_ASSERT_EQUAL_UINT16(2, count);

    // a later month is added
    EnergyHistory::test_set(nullptr, 0, nullptr, 0);
    TEST_ASSERT_EQUAL_UINT32(older, EnergyHistory::test_rollup(older, older / 100u, eh_sample(older, 50), &count));
    TEST_ASSERT_EQUAL_UINT16(1, count);
    TEST_ASSERT_EQUAL_UINT32(prev, EnergyHistory::test_rollup(prev, prev / 100u, eh_sample(prev, 100), &count));
    TEST_ASSERT_EQUAL_UINT16(2, count);
}

// at the day change, days a clock that was ahead stored go, and a day already stored isn't stored again
void energy_history_day_stored_test() {
    const EnergyHistory::Sample days[] = {eh_sample(20251108, 10), eh_sample(20251109, 20), eh_sample(20251211, 30)};
    uint16_t     count  = 0;
    EnergyHistory::test_set(days, 3, nullptr, 0);
    TEST_ASSERT_FALSE(EnergyHistory::test_day_stored(20251110, &count)); // 11 Dec goes, 10 Nov is stored next
    TEST_ASSERT_EQUAL_UINT16(2, count);
    TEST_ASSERT_TRUE(EnergyHistory::test_day_stored(20251109, &count)); // clock stepped back over midnight
    TEST_ASSERT_EQUAL_UINT16(2, count);
    TEST_ASSERT_FALSE(EnergyHistory::test_day_stored(20251111, &count)); // a normal midnight
    TEST_ASSERT_EQUAL_UINT16(2, count);
    // a clock far behind keeps every day and stores none
    TEST_ASSERT_TRUE(EnergyHistory::test_day_stored(20200101, &count));
    TEST_ASSERT_EQUAL_UINT16(2, count);
}

// a heat total below one of its parts (EnviLine: only the booster) is replaced by their sum
void energy_history_supp_total_test() {
    auto day = [](uint32_t ymd, uint32_t compr, uint32_t total, uint32_t heat, uint32_t dhw, uint32_t cool) {
        auto s                         = eh_sample(ymd, compr);
        s.c[EnergyHistory::SUPP_TOTAL] = total;
        s.c[EnergyHistory::SUPP_HEAT]  = heat;
        s.c[EnergyHistory::SUPP_DHW]   = dhw;
        s.c[EnergyHistory::SUPP_COOL]  = cool;
        return s;
    };
    auto check = [](const EnergyHistory::Sample * days, double supplied, double cop) {
        EnergyHistory::test_set(days, 2, nullptr, 0);
        JsonDocument doc;
        JsonObject   out = doc.to<JsonObject>();
        EnergyHistory::toJson(out, "day");
        JsonObject pt = out["points"][0];
        TEST_ASSERT_EQUAL_INT32(lround(supplied * 100), lround(pt["v"][EnergyHistory::SUPP_TOTAL].as<double>() * 100));
        TEST_ASSERT_EQUAL_INT32(lround(cop * 100), lround(pt["cop"].as<double>() * 100));
    };
    const EnergyHistory::Sample wrong[] = {day(20261126, 1388900, 153700, 3484000, 1952300, 576800), day(20261127, 1389900, 153700, 3487000, 1953300, 576800)};
    check(wrong, 40, 4);
    const EnergyHistory::Sample good[] = {day(20261126, 1000, 5000, 3000, 2000, 0), day(20261127, 2000, 8500, 5500, 3000, 0)};
    check(good, 35, 3.5);
}

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
void energy_history_heat_days_test() {
    auto day = [](uint32_t ymd, uint32_t heat, int16_t mean, uint32_t cool = 0) {
        auto s                        = eh_sample(ymd, 100);
        s.c[EnergyHistory::SUPP_HEAT] = heat;
        s.c[EnergyHistory::SUPP_COOL] = cool;
        if (mean != INT16_MIN) {
            s.c[EnergyHistory::T_MEAN] = EnergyHistory::TEMP_ZERO + mean;
        }
        return s;
    };
    const EnergyHistory::Sample days[] = {
        day(20261101, 1000, 50),
        day(20261102, 1500, 50),                                // the first bar, maybe part of a day
        day(20261103, 4500, -25),                               // kept: 30 kWh at -2.5
        day(20261105, 9000, 10),                                // two days
        day(20261106, 9900, INT16_MIN),                         // no temperature
        day(20261107, 9950, 120, 500),                          // cooled
        day(20261108 | EnergyHistory::EXCLUDED, 9990, 40, 500), // hidden
        day(20261109, 11990, 40, 500),                          // kept: 20 kWh at 4.0
    };
    EnergyHistory::test_set(days, 8, nullptr, 0);
    JsonDocument doc;
    JsonObject   out = doc.to<JsonObject>();
    EnergyHistory::toJson(out, "heat");
    std::string json;
    serializeJson(out, json);
    TEST_ASSERT_EQUAL_STRING("{\"period\":\"heat\",\"sources\":[\"supp_heat\"],\"heat\":[30,20],\"t_mean\":[-2.5,4]}", json.c_str());
}
#endif

void run_energy_history_tests() {
    RUN_TEST(energy_history_supp_total_test);
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    RUN_TEST(energy_history_heat_days_test);
#endif
    RUN_TEST(energy_history_day_diff_test);
    RUN_TEST(energy_history_month_gap_test);
    RUN_TEST(energy_history_gap_bar_test);
    RUN_TEST(energy_history_widen_test);
    RUN_TEST(energy_history_widen_starts_test);
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    RUN_TEST(energy_history_widen_v3_28_test);
    RUN_TEST(energy_history_outdoor_test);
    RUN_TEST(energy_history_month_temps_test);
    RUN_TEST(energy_history_outdoor_restore_test);
    RUN_TEST(energy_history_outdoor_calc_test);
#endif
    RUN_TEST(energy_history_exclude_test);
    RUN_TEST(energy_history_running_month_test);
    RUN_TEST(energy_history_starts_added_mid_month_test);
    RUN_TEST(energy_history_first_month_test);
    RUN_TEST(energy_history_start_on_first_test);
    RUN_TEST(energy_history_month_close_test);
    RUN_TEST(energy_history_day_stored_test);
}
