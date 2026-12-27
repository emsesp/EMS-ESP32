/*
 * EMS-ESP - https://github.com/emsesp/EMS-ESP32
 * Copyright (C) 2020-2026 The EMS-ESP authors and contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef EMSESP_ENERGY_HISTORY_H
#define EMSESP_ENERGY_HISTORY_H

#include <Arduino.h>
#include <ArduinoJson.h>

#include <vector>

// outdoor mean/min/max and heating degree days; left out on 4 MB boards to save flash
#ifndef EMSESP_ENERGY_HISTORY_SMALL
#define EMSESP_ENERGY_HISTORY_OUTDOOR
#endif

namespace emsesp {

// Midnight snapshots of heat-pump and boiler energy counters on LittleFS (~53 KB fixed ring, ~6 KB on 4 MB boards).
// Values are stored as centi-kWh (0.01 kWh); starts and minutes use the same ×100 scale. Day/month deltas are computed for the API.
class EnergyHistory {
  public:
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    static constexpr uint8_t N_COUNTERS = 30;
#else
    static constexpr uint8_t N_COUNTERS = 26; // up to COMP_MIN
#endif
#ifdef EMSESP_ENERGY_HISTORY_SMALL
    static constexpr uint16_t N_DAYS   = 32;
    static constexpr uint16_t N_MONTHS = 24;
#else
    static constexpr uint16_t N_DAYS   = 366;
    static constexpr uint16_t N_MONTHS = 60;
#endif
    static constexpr uint32_t     FILE_MAGIC = 0x48534D45; // 'EMSH'
    static constexpr uint16_t     FILE_VER   = 4;          // v4: cooling at slots 18-19, starts from slot 20
    static constexpr uint32_t     MISSING    = 0xFFFFFFFF; // counter not reported when sampled
    static constexpr uint32_t     EXCLUDED   = 0x80000000; // top bit of a day's ymd: hidden by the user (dates need 25 bits)
    static constexpr const char * FILE_PATH  = "/energy_history.bin";
    static constexpr uint32_t     TEMP_ZERO  = 10000; // stored outdoor temperature = 0.1 °C + TEMP_ZERO, so MISSING stays free
    static constexpr int16_t      HDD_BASE   = 155;   // heating degree day base, 0.1 °C

    // counter slots (fixed order for the file format)
    enum Slot : uint8_t {
        COMP_TOTAL = 0,
        BOOST_TOTAL,
        SUPP_TOTAL,
        COMP_HEAT,
        BOOST_HEAT,
        SUPP_HEAT,
        COMP_DHW,
        BOOST_DHW,
        SUPP_DHW,
        SOLAR_TOTAL,
        CONS_TOTAL,
        METER_TOTAL,
        GAS_HEAT, // gas boiler slots from here; boiler device only
        GAS_DHW,
        NRG_HEAT,
        NRG_DHW,
        METER_HEAT,
        METER_DHW,
        COMP_COOL, // heat pump cooling, added in file format with 20 counters
        SUPP_COOL,
        BURN_STARTS, // starts and run minutes from here
        BURN_MIN,
        HEAT_STARTS,
        HEAT_MIN,
        COMP_STARTS,
        COMP_MIN,
        HDD,    // cumulative heating degree days (0.01 K·day), a counter like the others; first slot not read from a device
        T_MEAN, // outdoor temperature of the day (or month) itself, not a delta
        T_MIN,
        T_MAX
    };

    static void start(); // call once after LittleFS is mounted
    static void loop();  // check for local midnight (needs a plausible clock)

    // force a snapshot now (admin / test). value "reset" wipes the file.
    static bool command(const char * value, const int8_t id, JsonObject output);

    // fill output with period = "day" | "month" | "year" (default day), or "heat" for the Heat Loss card.
    // max_points caps how many completed bars are returned (0 = all); UI typically asks for 14.
    static bool toJson(JsonObject output, const char * period, uint16_t max_points = 0);

    struct Header {
        uint32_t magic;
        uint16_t version;
        uint8_t  n_counters;
        uint8_t  has_baseline; // 1 after the first snapshot (baseline, no day bar yet)
        uint32_t last_ymd;     // YYYYMMDD of last completed day written into the day ring
        uint16_t day_count;    // number of valid day slots written (cap N_DAYS)
        uint16_t day_head;     // next write index in day ring
        uint16_t month_count;
        uint16_t month_head;
        uint32_t last_ym;     // YYYYMM of last month rollup
        uint32_t reopened_ym; // YYYYMM of a month a clock that was ahead closed early, its sample is replaced when it closes (0 none)
    };

    // one ring entry: calendar date + cumulative counters (centi-kWh)
    struct Sample {
        uint32_t ymd; // YYYYMMDD of the completed day (0 if unset / baseline-only)
        uint32_t c[N_COUNTERS];
    };

    // calendar days from a to b (YYYYMMDD, local time), -1 if either is unset or invalid
    static int ymd_day_diff(uint32_t a, uint32_t b);
    // true when a month bar from prev to cur doesn't cover exactly one calendar month
    static bool month_gap(uint32_t prev, uint32_t cur);
    // a stored sample of a file with old_n counters, with the newer slots set to MISSING. v3 files with 21-28 counters
    // have the starts at slot 18, before cooling: those move up two slots
    static void widen_sample(const uint8_t * raw, uint8_t old_n, uint16_t old_ver, Sample & out);
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    // mean of the day means, lowest and highest outdoor temperature of the stored days in month ym (YYYYMM),
    // plus extra_n samples summing to extra_sum (today); false when there is nothing
    static bool month_temps(uint32_t ym, Sample & out, int32_t extra_sum = 0, uint16_t extra_n = 0, int16_t extra_min = 0, int16_t extra_max = 0);
    // add an outdoor temperature reading (0.1 °C) to today's running mean, min and max
    static void add_outdoor(int16_t deci);
    // keep the readings saved before a restart if they are intact and from day ymd, else start the day again; true when kept
    static bool     restore_outdoor(uint32_t ymd);
    static uint16_t outdoor_count();
    static void     fill_outdoor(Sample & s, const Sample * prev, bool day_end); // day_end: close the day; else live so far
#endif

#if defined(EMSESP_TEST)
    // replace the history with these day and month samples, oldest first (RAM rings in standalone)
    static void test_set(const Sample * days, uint16_t n_days, const Sample * months, uint16_t n_months);
    // close a day with this month still open, returns the date of the month stored or 0
    // today_ym plays the clock's month, 0 is the clock
    // the day change check: drops days dated after yesterday, true when yesterday is stored
    static bool     test_day_stored(uint32_t yesterday, uint16_t * day_count);
    static uint32_t test_rollup(uint32_t completed_ymd, uint32_t last_ym, const Sample & end_of_day, uint16_t * month_count = nullptr, uint32_t today_ym = 0);
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    static void test_break_outdoor();            // corrupt the saved readings, like a power cycle
    static void test_set_minute(int16_t minute); // minute of the day for Today's degree days, -1 = the clock
#endif
#endif

  private:
    // delta of a day the user excluded, subtracted from its month bar
    struct Excluded {
        uint32_t ymd;
        uint32_t d[N_COUNTERS];
    };

    // first stored day a starts or run time counter appeared on (the day before had none), 0 and MISSING when there is none
    static constexpr uint8_t N_SEEN = COMP_MIN - BURN_STARTS + 1;
    struct FirstSeen {
        uint32_t ymd;
        uint32_t c;
    };

    static Header   header_;
    static Sample   baseline_; // last midnight (or first) snapshot, kept in RAM
    static bool     loaded_;
    static uint8_t  last_mday_; // for midnight detection
    static uint32_t last_check_sec_;

    static bool load();
    static bool create_file();
    static bool save_header();
    static bool write_day(uint16_t index, const Sample & s);
    static bool read_day(uint16_t index, Sample & s);
    static bool write_month(uint16_t index, const Sample & s);
    static bool read_month(uint16_t index, Sample & s);
    static bool read_counters(Sample & out, const Sample * fallback = nullptr);
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    static void sample_outdoor();
#endif
    static bool     clock_ok(); // true when local time looks set (year >= 2020)
    static uint32_t ymd_today();
    static uint32_t ymd_yesterday();
    static bool     missed_day();
    static void     close_missed_day();
    static uint32_t ym_today();
    static void     take_snapshot(bool from_midnight);
    static void     append_day(const Sample & end_of_day);
    static bool     store_day(const Sample & s, uint32_t ymd);
    static bool     day_already_stored(uint32_t yesterday);
    static bool     maybe_rollup_month(uint32_t completed_ymd, const Sample & end_of_day);
    static double   centi_to_kwh(uint32_t c);
    static uint32_t delta_centi(uint32_t newer, uint32_t older);
    static void     emit_delta_point(JsonObject pt, const Sample & prev, const Sample & cur, int index, bool daily, const uint32_t * minus = nullptr);
    static void     emit_values(JsonObject pt, const Sample & older, const Sample & newer, int span_days, const uint32_t * minus = nullptr);
    static void     heat_days(JsonObject output);
    static void     scan_days(std::vector<Excluded> & excluded, FirstSeen (&seen)[N_SEEN]);
    static bool     toggle_exclude(uint32_t ymd, JsonObject output);
};

} // namespace emsesp

#endif
