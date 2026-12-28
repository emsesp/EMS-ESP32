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

#include "temp_history.h"
#include "emsesp.h"

#ifndef EMSESP_ENERGY_HISTORY_SMALL

#ifndef EMSESP_STANDALONE
#include <LittleFS.h>
#else
#include <map>
#endif

#include <algorithm>
#include <ctime>

namespace emsesp {

std::mutex TempHistory::mutex_;
uint32_t   TempHistory::last_slot_ = 0;
uint32_t   TempHistory::last_day_  = 0;

struct TempSrc {
    uint8_t      dev;
    int8_t       tag;  // first tag
    uint8_t      tags; // number of tags (heating circuits, hot water)
    const char * name;
};

// the position in this list, expanded by tags, is the series number in the files, so don't reorder it.
// It is full: one more series needs a wider row mask and with that a new file name.
#define T_BOILER(n) {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}
#define T_HEATPUMP(n) {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}
#define T_SOLAR(n) {EMSdevice::DeviceType::SOLAR, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}
#define T_VENT(n) {EMSdevice::DeviceType::VENTILATION, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}

static constexpr TempSrc SOURCES[] = {
    T_BOILER("outdoortemp"),
    T_BOILER("curflowtemp"),
    T_BOILER("rettemp"),
    T_BOILER("headertemp"),
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, 1, "curtemp"},
    {EMSdevice::DeviceType::POOL, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, "pooltemp"},
    {EMSdevice::DeviceType::WATER, DeviceValue::DeviceValueTAG::TAG_DHW1, 2, "temp"},
    {EMSdevice::DeviceType::THERMOSTAT, DeviceValue::DeviceValueTAG::TAG_HC1, 8, "currtemp"},
    {EMSdevice::DeviceType::THERMOSTAT, DeviceValue::DeviceValueTAG::TAG_HC1, 8, "seltemp"},
    {EMSdevice::DeviceType::MIXER, DeviceValue::DeviceValueTAG::TAG_HC1, 8, "flowtemphc"},
    // heat pump, on the boiler or on a module of its own
    T_BOILER("hpbrinein"),
    T_BOILER("hpbrineout"),
    T_BOILER("hptc0"),
    T_BOILER("hptc1"),
    T_BOILER("hptc3"),
    T_BOILER("hptr1"),
    T_BOILER("hptr3"),
    T_BOILER("hptr4"),
    T_BOILER("hptr5"),
    T_BOILER("hptr6"),
    T_BOILER("hptr7"),
    T_BOILER("hptl2"),
    T_BOILER("hptw1"),
    T_HEATPUMP("curflowtemp"),
    T_HEATPUMP("rettemp"),
    T_HEATPUMP("hptr1"),
    T_HEATPUMP("hptr3"),
    T_HEATPUMP("hptr4"),
    T_HEATPUMP("hptr5"),
    T_HEATPUMP("hptr6"),
    T_HEATPUMP("hptl2"),
    T_SOLAR("collectortemp"),
    T_SOLAR("collector2temp"),
    T_SOLAR("cylbottomtemp"),
    T_SOLAR("cyl2bottomtemp"),
    T_SOLAR("cylmiddletemp"),
    T_SOLAR("cyltoptemp"),
    T_SOLAR("heatexchangertemp"),
    T_VENT("outfresh"),
    T_VENT("infresh"),
    T_VENT("outexhaust"),
    T_VENT("inexhaust"),
};

// where the Dashboard takes the outdoor temperature from when the boiler has no sensor value
static const TempSrc OUTDOOR_FALLBACK[] = {
    {EMSdevice::DeviceType::THERMOSTAT, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, "dampedoutdoortemp"},
    T_BOILER("hptl2"),
    T_HEATPUMP("hptl2"),
};

// the value of the first device of this type that has it
static bool read_value(uint8_t dev, const char * name, int8_t tag, int16_t & deci) {
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice && emsdevice->device_type() == dev && emsdevice->get_value_deci(name, tag, deci) && deci >= -500 && deci <= 2500) {
            return true;
        }
    }
    return false;
}

static constexpr size_t count_series() {
    size_t n = 0;
    for (const auto & src : SOURCES) {
        n += src.tags;
    }
    return n;
}

static constexpr size_t MAX_SERIES = 64; // bits of the row mask
static constexpr size_t ROW_HEAD   = sizeof(uint32_t) + sizeof(uint64_t);
static_assert(count_series() <= MAX_SERIES, "more temperature series than bits in the row mask");

#ifdef EMSESP_STANDALONE
static std::map<uint32_t, std::vector<uint8_t>> days_; // no LittleFS in the native build
#else
static void day_path(uint32_t day, char * path, size_t len) {
    snprintf(path, len, "/temp_hist_%lu.bin", static_cast<unsigned long>(day));
}
#endif

bool TempHistory::read_day(uint32_t day, std::vector<uint8_t> & out) {
#ifndef EMSESP_STANDALONE
    char path[24];
    day_path(day, path, sizeof(path));
    if (!LittleFS.exists(path)) {
        return false;
    }
    File f = LittleFS.open(path, "r");
    if (!f) {
        return false;
    }
    out.resize(f.size());
    const size_t n = f.read(out.data(), out.size());
    f.close();
    out.resize(n);
#else
    const auto it = days_.find(day);
    if (it == days_.end()) {
        return false;
    }
    out = it->second;
#endif
    return true;
}

void TempHistory::append_day(uint32_t day, const uint8_t * row, size_t len) {
#ifndef EMSESP_STANDALONE
    // leave the rest of the filesystem to settings and the energy history
    // usedBytes() is slow, totalBytes() would take the same time again
    const size_t used = LittleFS.usedBytes();
    if (EMSESP::system_.FStotal() * 1024 < used + 16 * 1024) {
        EMSESP::logger().warning("Temperature history not saved, filesystem almost full (%u KB used)", static_cast<unsigned>(used / 1024));
        return;
    }
    char path[24];
    day_path(day, path, sizeof(path));
    File f = LittleFS.open(path, "a");
    if (!f || f.write(row, len) != len) {
        EMSESP::logger().warning("Temperature history not saved, can't write %s", path);
    }
    f.close();
#else
    days_[day].insert(days_[day].end(), row, row + len);
#endif
}

// Keep today and the newest N_DAYS - 1 other days. The files are counted and not compared with the clock, so a wrong
// date (the clock can come from the thermostat) costs one day at most.
void TempHistory::prune(uint32_t today) {
    std::vector<uint32_t> days;
#ifndef EMSESP_STANDALONE
    File root = LittleFS.open("/");
    for (File f = root.openNextFile(); f; f = root.openNextFile()) {
        unsigned long day  = 0;
        const char *  name = f.name();
        if (name[0] == '/') {
            name++;
        }
        if (sscanf(name, "temp_hist_%lu.bin", &day) == 1 && day != today) {
            days.push_back(day);
        }
    }
    root.close();
#else
    for (const auto & d : days_) {
        if (d.first != today) {
            days.push_back(d.first);
        }
    }
#endif
    if (days.size() < N_DAYS) {
        return;
    }
    std::sort(days.begin(), days.end()); // oldest first
    for (size_t i = 0; i + N_DAYS <= days.size(); i++) {
#ifndef EMSESP_STANDALONE
        char path[24];
        day_path(days[i], path, sizeof(path));
        LittleFS.remove(path);
#else
        days_.erase(days[i]);
#endif
    }
}

// deletes all days, with the energy history (system history reset)
void TempHistory::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
#ifndef EMSESP_STANDALONE
    std::vector<uint32_t> days;
    File                  root = LittleFS.open("/");
    for (File f = root.openNextFile(); f; f = root.openNextFile()) {
        unsigned long day  = 0;
        const char *  name = f.name();
        if (name[0] == '/') {
            name++;
        }
        if (sscanf(name, "temp_hist_%lu.bin", &day) == 1) {
            days.push_back(day);
        }
    }
    root.close();
    for (const auto day : days) {
        char path[24];
        day_path(day, path, sizeof(path));
        LittleFS.remove(path);
    }
#else
    days_.clear();
#endif
    last_slot_ = 0;
    last_day_  = 0;
}

#ifdef EMSESP_STANDALONE
size_t TempHistory::series_count() {
    return count_series();
}

bool TempHistory::has_day(uint32_t day) {
    return days_.count(day) != 0;
}
#endif

void TempHistory::loop() {
    static uint32_t last_check = 0;
    const uint32_t  now_sec    = uuid::get_uptime_sec();
    // after a start the devices report their values one by one, a sample taken too early would miss some
    if (now_sec < 180 || now_sec - last_check < 30) {
        return;
    }
    last_check = now_sec;
    record(time(nullptr));
}

// take the sample of this quarter hour from the devices, if it isn't stored yet
void TempHistory::record(time_t now) {
    if (now < 1577836800) { // clock not set yet (before 2020)
        return;
    }
    const uint32_t slot = static_cast<uint32_t>(now) / STEP;
    if (slot == last_slot_) {
        return;
    }

    uint64_t mask = 0;
    int16_t  values[MAX_SERIES];
    {
        std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
        size_t                        series = 0;
        for (const auto & src : SOURCES) {
            for (uint8_t t = 0; t < src.tags; t++, series++) {
                int16_t deci  = 0;
                bool    found = read_value(src.dev, src.name, src.tag + t, deci);
                if (!found && series == 0) { // outdoor temperature
                    for (const auto & other : OUTDOOR_FALLBACK) {
                        if ((found = read_value(other.dev, other.name, other.tag, deci))) {
                            break;
                        }
                    }
                }
                if (found) {
                    mask |= 1ULL << series;
                    values[series] = deci;
                }
            }
        }
    }
    store(slot, mask, values);
}

// append a row, values[i] is read where bit i of the mask is set
void TempHistory::store(uint32_t slot, uint64_t mask, const int16_t * values) {
    if (!mask) {
        return; // no device has reported yet, try again
    }
    uint8_t row[ROW_HEAD + MAX_SERIES * sizeof(int16_t)];
    size_t  len = ROW_HEAD;
    memcpy(row, &slot, sizeof(slot));
    memcpy(row + sizeof(slot), &mask, sizeof(mask));
    for (size_t series = 0; series < MAX_SERIES; series++) {
        if (mask & (1ULL << series)) {
            memcpy(row + len, &values[series], sizeof(int16_t));
            len += sizeof(int16_t);
        }
    }

    const uint32_t              day = slot / 96;
    std::lock_guard<std::mutex> lock(mutex_); // toJson runs on the web task
    if (day != last_day_) {
        prune(day); // before writing, so a full filesystem gets the space of the oldest day
        last_day_ = day;
    }
    // after a restart the quarter hour can already be in the file, toJson takes the first row
    append_day(day, row, len);
    last_slot_ = slot; // also if it failed: with a full filesystem the next try is in a quarter hour, not in 30 seconds
}

// {"hours":24,"step":900,"end":<epoch of the newest value>,"series":[{"name":"outdoortemp","dev":"boiler","v":[52,null,...]}]}
// The files are read twice: once for the series that are there, once to fill them all.
// Without PSRAM a week or month of many series doesn't fit in the heap, then more quarter hours go into one value.
void TempHistory::toJson(JsonObject output, uint16_t hours, time_t now, size_t max_values) {
    uint16_t per    = hours > 168 ? 4 : 1; // quarter hours in one value
    uint32_t points = hours * 4 / per;
    if (!max_values) {
        max_values = EMSESP::system_.PSram() ? SIZE_MAX : MAX_VALUES_NO_PSRAM;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    const uint32_t              slot_now = static_cast<uint32_t>(now ? now : time(nullptr)) / STEP;
    uint32_t                    last     = slot_now / per; // newest bucket
    uint32_t                    first    = last - points + 1;

    std::vector<uint8_t> buf;
    // calls f(quarter hour, series, value) for the rows in range, oldest first
    auto scan = [&](auto && f) {
        uint32_t prev = 0;
        for (uint32_t day = first * per / 96; day <= (last * per + per - 1) / 96; day++) {
            if (!read_day(day, buf)) {
                continue;
            }
            for (size_t pos = 0; pos + ROW_HEAD <= buf.size();) {
                uint32_t slot;
                uint64_t mask;
                memcpy(&slot, &buf[pos], sizeof(slot));
                memcpy(&mask, &buf[pos + sizeof(slot)], sizeof(mask));
                pos += ROW_HEAD;
                const size_t size = __builtin_popcountll(mask) * sizeof(int16_t);
                if (pos + size > buf.size()) {
                    break;
                }
                const uint32_t bucket = slot / per;
                // a quarter hour written again, or one the clock went back to, is left out
                if (slot > prev && bucket >= first && bucket <= last) {
                    size_t p = pos;
                    for (uint8_t s = 0; s < MAX_SERIES; s++) {
                        if (mask & (1ULL << s)) {
                            int16_t value;
                            memcpy(&value, &buf[p], sizeof(value));
                            p += sizeof(value);
                            f(slot, s, value);
                        }
                    }
                    prev = slot;
                }
                pos += size;
            }
        }
    };

    uint64_t present     = 0;
    uint32_t newest_slot = 0;
    scan([&](uint32_t slot, uint8_t s, int16_t) {
        present |= 1ULL << s;
        newest_slot = slot; // they come in time order
    });

    while (static_cast<size_t>(__builtin_popcountll(present)) * points > max_values) {
        per *= 2;
        points = hours * 4 / per;
        last   = slot_now / per;
        first  = last - points + 1;
    }
    if (newest_slot / per < first) {
        present = 0; // the wider buckets start a bit later, all values can be before that
    }
    const uint32_t newest = present ? newest_slot / per - first : 0;

    output["hours"]  = hours;
    output["step"]   = STEP * per;
    output["end"]    = present ? (first + newest) * per * STEP : 0;
    JsonArray series = output["series"].to<JsonArray>();
    if (!present) {
        return;
    }

    JsonArray values[MAX_SERIES];
    size_t    number = 0;
    for (const auto & src : SOURCES) {
        for (uint8_t t = 0; t < src.tags; t++, number++) {
            if (!(present & (1ULL << number))) {
                continue;
            }
            JsonObject serie = series.add<JsonObject>();
            serie["name"]    = src.name;
            serie["dev"]     = EMSdevice::device_type_2_device_name(src.dev);
            const int8_t tag = src.tag + t;
            if (tag >= DeviceValue::DeviceValueTAG::TAG_DHW1) {
                serie["tag"] = "dhw" + std::to_string(tag - DeviceValue::DeviceValueTAG::TAG_DHW1 + 1);
            } else if (tag >= DeviceValue::DeviceValueTAG::TAG_HC1) {
                serie["tag"] = "hc" + std::to_string(tag - DeviceValue::DeviceValueTAG::TAG_HC1 + 1);
            }
            values[number] = serie["v"].to<JsonArray>();
        }
    }

    // the rows come in time order, so one running sum and count per series is enough
    int32_t  sum[MAX_SERIES]   = {};
    uint8_t  count[MAX_SERIES] = {};
    uint32_t bucket            = 0;
    auto     flush             = [&]() {
        for (size_t s = 0; s < MAX_SERIES; s++) {
            if (present & (1ULL << s)) {
                if (count[s]) {
                    values[s].add(sum[s] / count[s]);
                } else {
                    values[s].add(nullptr);
                }
                sum[s]   = 0;
                count[s] = 0;
            }
        }
        bucket++;
    };
    scan([&](uint32_t slot, uint8_t s, int16_t value) {
        while (bucket < slot / per - first) {
            flush();
        }
        sum[s] += value;
        count[s]++;
    });
    while (bucket <= newest) {
        flush();
    }
}

} // namespace emsesp

#endif
