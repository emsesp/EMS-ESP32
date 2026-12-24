/*
 * EMS-ESP - https://github.com/emsesp/EMS-ESP
 * Copyright 2020-2026  emsesp.org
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

#include <ctime>

namespace emsesp {

std::mutex TempHistory::mutex_;
uint32_t   TempHistory::last_slot_ = 0;

struct TempSrc {
    uint8_t      dev;
    int8_t       tag;  // first tag
    uint8_t      tags; // number of tags (heating circuits, hot water)
    const char * name;
};

// the position in this list, expanded by tags, is the series number in the files: only add at the end
#define T_BOILER(n) {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}
#define T_HEATPUMP(n) {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}
#define T_SOLAR(n) {EMSdevice::DeviceType::SOLAR, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}
#define T_VENT(n) {EMSdevice::DeviceType::VENTILATION, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, n}

static const TempSrc SOURCES[] = {
    T_BOILER("outdoortemp"),
    T_BOILER("curflowtemp"),
    T_BOILER("rettemp"),
    T_BOILER("headertemp"),
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, 2, "curtemp"},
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
    T_BOILER("hpta4"),
    T_BOILER("hptw1"),
    T_HEATPUMP("curflowtemp"),
    T_HEATPUMP("rettemp"),
    T_HEATPUMP("hpta4"),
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
    {EMSdevice::DeviceType::POOL, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, 1, "pooltemp"},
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

static constexpr size_t MAX_SERIES = 64; // bits of the row mask
static constexpr size_t ROW_HEAD   = sizeof(uint32_t) + sizeof(uint64_t);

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

bool TempHistory::append_day(uint32_t day, const uint8_t * row, size_t len) {
#ifndef EMSESP_STANDALONE
    if (LittleFS.totalBytes() - LittleFS.usedBytes() < 16 * 1024) {
        return false; // leave the rest of the filesystem to settings and the energy history
    }
    char path[24];
    day_path(day, path, sizeof(path));
    File f = LittleFS.open(path, "a");
    if (!f) {
        return false;
    }
    const bool ok = f.write(row, len) == len;
    f.close();
    return ok;
#else
    days_[day].insert(days_[day].end(), row, row + len);
    return true;
#endif
}

// remove the days that are too old, and those a clock that was ahead wrote
void TempHistory::prune(uint32_t today) {
#ifndef EMSESP_STANDALONE
    std::vector<uint32_t> old;
    File                  root = LittleFS.open("/");
    for (File f = root.openNextFile(); f; f = root.openNextFile()) {
        unsigned long day = 0;
        const char *  name = f.name();
        if (name[0] == '/') {
            name++;
        }
        if (sscanf(name, "temp_hist_%lu.bin", &day) == 1 && (day > today || day + N_DAYS <= today)) {
            old.push_back(day);
        }
    }
    root.close();
    for (const auto day : old) {
        char path[24];
        day_path(day, path, sizeof(path));
        LittleFS.remove(path);
    }
#else
    for (auto it = days_.begin(); it != days_.end();) {
        it = (it->first > today || it->first + N_DAYS <= today) ? days_.erase(it) : std::next(it);
    }
#endif
}

void TempHistory::loop() {
    static uint32_t last_check = 0;
    static uint32_t last_day   = 0;
    const uint32_t  now_sec    = uuid::get_uptime_sec();
    // after a start the devices report their values one by one, a sample taken too early would miss some
    if (now_sec < 180 || now_sec - last_check < 30) {
        return;
    }
    last_check = now_sec;

    const time_t now = time(nullptr);
    if (now < 1577836800) { // clock not set yet (before 2020)
        return;
    }
    const uint32_t slot = static_cast<uint32_t>(now) / STEP;
    const uint32_t day  = slot / 96;
    if (slot == last_slot_) {
        return;
    }

    uint8_t  row[ROW_HEAD + MAX_SERIES * sizeof(int16_t)];
    uint64_t mask = 0;
    size_t   len  = ROW_HEAD;
    {
        std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
        size_t                        series = 0;
        for (const auto & src : SOURCES) {
            for (uint8_t t = 0; t < src.tags && series < MAX_SERIES; t++, series++) {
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
                    memcpy(row + len, &deci, sizeof(deci));
                    len += sizeof(deci);
                }
            }
        }
    }
    if (!mask) {
        return; // no device has reported yet, try again
    }
    memcpy(row, &slot, sizeof(slot));
    memcpy(row + sizeof(slot), &mask, sizeof(mask));

    std::lock_guard<std::mutex> lock(mutex_); // toJson runs on the web task
    if (day != last_day) {
        prune(day);
        last_day = day;
    }
    // after a restart the quarter hour can already be in the file, toJson takes the first row
    if (append_day(day, row, len)) {
        last_slot_ = slot;
    }
}

// {"step":900,"end":<epoch of the newest value>,"series":[{"name":"outdoortemp","dev":"boiler","tag":"","v":[52,null,...]}]}
void TempHistory::toJson(JsonObject output, uint16_t hours) {
    const uint16_t per    = hours > 168 ? 4 : 1; // quarter hours in one value
    const uint32_t points = hours * 4 / per;

    std::lock_guard<std::mutex> lock(mutex_);
    const time_t                now   = time(nullptr);
    const uint32_t              last  = static_cast<uint32_t>(now) / STEP / per; // newest bucket
    const uint32_t              first = last - points + 1;

    std::vector<uint8_t> buf;
    // calls f(bucket, series, value) for the rows in range, oldest first
    auto scan = [&](auto && f) {
        for (uint32_t day = first * per / 96; day <= (last * per + per - 1) / 96; day++) {
            if (!read_day(day, buf)) {
                continue;
            }
            uint32_t prev = 0;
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
                if (slot != prev && bucket >= first && bucket <= last) {
                    size_t p = pos;
                    for (uint8_t s = 0; s < MAX_SERIES; s++) {
                        if (mask & (1ULL << s)) {
                            int16_t value;
                            memcpy(&value, &buf[p], sizeof(value));
                            p += sizeof(value);
                            f(bucket - first, s, value);
                        }
                    }
                }
                prev = slot;
                pos += size;
            }
        }
    };

    uint64_t present = 0;
    uint32_t newest  = 0;
    scan([&](uint32_t i, uint8_t s, int16_t) {
        present |= 1ULL << s;
        newest = i > newest ? i : newest;
    });

    output["step"]   = STEP * per;
    output["end"]    = present ? (first + newest) * per * STEP : 0;
    JsonArray series = output["series"].to<JsonArray>();
    if (!present) {
        return;
    }

    size_t number = 0;
    for (const auto & src : SOURCES) {
        for (uint8_t t = 0; t < src.tags && number < MAX_SERIES; t++, number++) {
            if (!(present & (1ULL << number))) {
                continue;
            }
            // one series at a time, to keep the memory use small
            std::vector<int32_t> sum(newest + 1, 0);
            std::vector<uint8_t> count(newest + 1, 0);
            scan([&](uint32_t i, uint8_t s, int16_t value) {
                if (s == number && count[i] < UINT8_MAX) {
                    sum[i] += value;
                    count[i]++;
                }
            });
            JsonObject serie = series.add<JsonObject>();
            serie["name"]    = src.name;
            serie["dev"]     = EMSdevice::device_type_2_device_name(src.dev);
            const int8_t tag = src.tag + t;
            if (tag >= DeviceValue::DeviceValueTAG::TAG_DHW1) {
                serie["tag"] = "dhw" + std::to_string(tag - DeviceValue::DeviceValueTAG::TAG_DHW1 + 1);
            } else if (tag >= DeviceValue::DeviceValueTAG::TAG_HC1) {
                serie["tag"] = "hc" + std::to_string(tag - DeviceValue::DeviceValueTAG::TAG_HC1 + 1);
            }
            JsonArray v = serie["v"].to<JsonArray>();
            for (uint32_t i = 0; i <= newest; i++) {
                if (count[i]) {
                    v.add(sum[i] / count[i]);
                } else {
                    v.add(nullptr);
                }
            }
        }
    }
}

} // namespace emsesp

#endif
