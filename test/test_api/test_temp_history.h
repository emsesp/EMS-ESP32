// temperature history: the file format, the hourly means and the removal of old days

#include "temp_history.h"

#ifndef EMSESP_ENERGY_HISTORY_SMALL

using emsesp::TempHistory;

static const uint32_t TH_SLOT = 1800000000u / TempHistory::STEP / 96 * 96; // first quarter hour of a day
static const uint32_t TH_DAY  = TH_SLOT / 96;

static time_t th_time(uint32_t slot) {
    return static_cast<time_t>(slot) * TempHistory::STEP;
}

// one row with a value for the first series
static void th_store(uint32_t slot, int16_t deci) {
    int16_t values[64] = {deci};
    TempHistory::store(slot, 1, values);
}

// every series of the list keeps its own value, also the last one
void temp_history_all_series_test() {
    TempHistory::reset();
    const size_t n = TempHistory::series_count();
    TEST_ASSERT_TRUE(n <= 64);
    int16_t  values[64];
    uint64_t mask = 0;
    for (size_t i = 0; i < n; i++) {
        values[i] = static_cast<int16_t>(100 + i);
        mask |= 1ULL << i;
    }
    TempHistory::store(TH_SLOT, mask, values);

    JsonDocument doc;
    TempHistory::toJson(doc.to<JsonObject>(), 24, th_time(TH_SLOT), SIZE_MAX);
    JsonArray series = doc["series"];
    TEST_ASSERT_EQUAL(n, series.size());
    for (size_t i = 0; i < n; i++) {
        TEST_ASSERT_EQUAL(100 + i, series[i]["v"][95].as<int>()); // the newest value
    }
    TEST_ASSERT_EQUAL_STRING("outdoortemp", series[0]["name"]);
    TEST_ASSERT_EQUAL_STRING("inexhaust", series[n - 1]["name"]);
    TEST_ASSERT_EQUAL(th_time(TH_SLOT), doc["end"].as<uint32_t>());
}

void temp_history_mean_and_gap_test() {
    TempHistory::reset();
    th_store(TH_SLOT, 100);
    th_store(TH_SLOT + 1, 110);
    th_store(TH_SLOT + 1, 900); // the same quarter hour again, after a restart
    th_store(TH_SLOT + 3, 150);
    th_store(TH_SLOT + 2, 900); // the clock went back
    th_store(TH_SLOT + 8, -20); // one hour without a value

    JsonDocument day;
    TempHistory::toJson(day.to<JsonObject>(), 24, th_time(TH_SLOT + 8));
    JsonArray v = day["series"][0]["v"];
    TEST_ASSERT_EQUAL(96, v.size());
    TEST_ASSERT_EQUAL(100, v[95 - 8].as<int>());
    TEST_ASSERT_EQUAL(110, v[95 - 7].as<int>());
    TEST_ASSERT_TRUE(v[95 - 6].isNull());
    TEST_ASSERT_EQUAL(150, v[95 - 5].as<int>());
    TEST_ASSERT_EQUAL(-20, v[95].as<int>());

    JsonDocument month;
    TempHistory::toJson(month.to<JsonObject>(), 744, th_time(TH_SLOT + 8));
    TEST_ASSERT_EQUAL(3600, month["step"].as<int>());
    JsonArray m = month["series"][0]["v"];
    TEST_ASSERT_EQUAL(744, m.size());
    TEST_ASSERT_EQUAL((100 + 110 + 150) / 3, m[741].as<int>());
    TEST_ASSERT_TRUE(m[742].isNull());
    TEST_ASSERT_EQUAL(-20, m[743].as<int>());
}

// without PSRAM the answer is kept small: the step doubles until all series fit
void temp_history_value_budget_test() {
    TempHistory::reset();
    int16_t values[64] = {100, 200};
    for (uint32_t i = 0; i < 8; i++) {
        values[0] = static_cast<int16_t>(100 + i * 10);
        TempHistory::store(TH_SLOT + i, 3, values);
    }
    JsonDocument doc;
    TempHistory::toJson(doc.to<JsonObject>(), 744, th_time(TH_SLOT + 7), 1000); // 2 x 744 is too much
    TEST_ASSERT_EQUAL(744, doc["hours"].as<int>());
    TEST_ASSERT_EQUAL(7200, doc["step"].as<int>());
    JsonArray v = doc["series"][0]["v"];
    TEST_ASSERT_EQUAL(372, v.size());
    TEST_ASSERT_EQUAL(135, v[371].as<int>()); // mean of the eight samples
    TEST_ASSERT_EQUAL(200, doc["series"][1]["v"][371].as<int>());
}

// all values are at the start of the range and the doubled step begins just after them
void temp_history_only_old_values_test() {
    TempHistory::reset();
    th_store(TH_SLOT - 2970, 100);
    JsonDocument doc;
    TempHistory::toJson(doc.to<JsonObject>(), 744, th_time(TH_SLOT), 744);
    TEST_ASSERT_EQUAL(1, doc["series"].size());
    TempHistory::toJson(doc.to<JsonObject>(), 744, th_time(TH_SLOT), 400);
    TEST_ASSERT_EQUAL(0, doc["series"].size());
    TEST_ASSERT_EQUAL(0, doc["end"].as<int>());
}

// a wrong date must not cost more than one day of the history
void temp_history_prune_test() {
    for (const uint32_t wrong : {TH_DAY - 2000, TH_DAY + 2000}) {
        TempHistory::reset();
        for (uint32_t d = 0; d < TempHistory::N_DAYS; d++) {
            th_store((TH_DAY + d) * 96, 100);
        }
        th_store(wrong * 96, 100);
        TEST_ASSERT_TRUE(TempHistory::has_day(wrong));
        TEST_ASSERT_FALSE(TempHistory::has_day(TH_DAY));
        for (uint32_t d = 1; d < TempHistory::N_DAYS; d++) {
            TEST_ASSERT_TRUE(TempHistory::has_day(TH_DAY + d));
        }
    }
    // and in normal operation the oldest day goes when a new one starts
    TempHistory::reset();
    for (uint32_t d = 0; d <= TempHistory::N_DAYS; d++) {
        th_store((TH_DAY + d) * 96, 100);
    }
    TEST_ASSERT_FALSE(TempHistory::has_day(TH_DAY));
    TEST_ASSERT_TRUE(TempHistory::has_day(TH_DAY + 1));
    TEST_ASSERT_TRUE(TempHistory::has_day(TH_DAY + TempHistory::N_DAYS));
}

// the sample is read from the test devices
void temp_history_record_test() {
    TempHistory::reset();
    TempHistory::record(th_time(TH_SLOT));
    JsonDocument doc;
    TempHistory::toJson(doc.to<JsonObject>(), 24, th_time(TH_SLOT), SIZE_MAX);
    bool flow = false;
    bool room = false;
    for (JsonObject s : doc["series"].as<JsonArray>()) {
        flow |= s["name"] == "curflowtemp";
        room |= s["name"] == "currtemp" && s["tag"].as<std::string>().rfind("hc", 0) == 0;
    }
    TEST_ASSERT_TRUE(flow);
    TEST_ASSERT_TRUE(room);
    TempHistory::reset();
}

#endif

void run_temp_history_tests() {
#ifndef EMSESP_ENERGY_HISTORY_SMALL
    RUN_TEST(temp_history_all_series_test);
    RUN_TEST(temp_history_mean_and_gap_test);
    RUN_TEST(temp_history_value_budget_test);
    RUN_TEST(temp_history_only_old_values_test);
    RUN_TEST(temp_history_prune_test);
    RUN_TEST(temp_history_record_test);
#endif
}
