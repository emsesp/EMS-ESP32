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

#ifndef EMSESP_TEMP_HISTORY_H
#define EMSESP_TEMP_HISTORY_H

#include <Arduino.h>
#include <ArduinoJson.h>

#include <mutex>
#include <vector>

namespace emsesp {

// Temperatures every 15 minutes for the Dashboard chart, one file per day on LittleFS (/temp_hist_<day>.bin, day = days
// since 1970 UTC). A row is the sample's quarter hour, a bit mask of the series that have a value and those values in
// 0.1 °C, so only devices that are there take space. 31 days are kept. Like the outdoor temperatures of the energy
// history, not on boards with 4 MB flash (EMSESP_ENERGY_HISTORY_SMALL).
#ifdef EMSESP_ENERGY_HISTORY_SMALL
class TempHistory {
  public:
    static void loop() {
    }
    static void toJson(JsonObject output, uint16_t) {
        output["off"] = true; // the Web UI leaves the card out
    }
    static void reset() {
    }
};
#else
class TempHistory {
  public:
    static constexpr uint16_t STEP                = 900;  // seconds between samples
    static constexpr uint16_t N_DAYS              = 32;   // today and the 31 before
    static constexpr size_t   MAX_VALUES_NO_PSRAM = 5000; // values in one answer, all series together

    static void loop();
    // hours is 24, 168 or 744 (month, hourly means), now 0 = the current time, max_values 0 = as the memory allows
    static void toJson(JsonObject output, uint16_t hours, time_t now = 0, size_t max_values = 0);
    static void record(time_t now);
    static void store(uint32_t slot, uint64_t mask, const int16_t * values);
    static void reset();
#ifdef EMSESP_STANDALONE
    static size_t series_count();
    static bool   has_day(uint32_t day);
#endif

  private:
    static std::mutex mutex_;
    static uint32_t   last_slot_; // epoch / STEP of the newest sample taken since the start
    static uint32_t   last_day_;  // day of that row, the old files are removed when it changes

    static bool read_day(uint32_t day, std::vector<uint8_t> & out);
    static void append_day(uint32_t day, const uint8_t * row, size_t len);
    static void prune(uint32_t today);
};
#endif

} // namespace emsesp

#endif
