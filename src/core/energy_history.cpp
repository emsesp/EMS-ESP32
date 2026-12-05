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

#include "energy_history.h"

#include "emsesp.h"

#ifndef EMSESP_STANDALONE
#include <LittleFS.h>
#endif

namespace emsesp {

EnergyHistory::Header EnergyHistory::header_{};
EnergyHistory::Sample EnergyHistory::baseline_{};
bool                  EnergyHistory::loaded_         = false;
uint8_t               EnergyHistory::last_mday_      = 255;
uint32_t              EnergyHistory::last_check_sec_ = 0;

#ifndef EMSESP_STANDALONE
static constexpr size_t HEADER_SIZE = sizeof(EnergyHistory::Header);
static constexpr size_t SAMPLE_SIZE = sizeof(EnergyHistory::Sample);
static constexpr size_t DAY_OFF     = HEADER_SIZE;
static constexpr size_t MONTH_OFF   = DAY_OFF + EnergyHistory::N_DAYS * SAMPLE_SIZE;
#else
// native/standalone has no LittleFS implementation — keep rings in RAM for API/console testing
static EnergyHistory::Sample day_ring_[EnergyHistory::N_DAYS]{};
static EnergyHistory::Sample month_ring_[EnergyHistory::N_MONTHS]{};
#endif

static uuid::log::Logger & eh_log() {
    static uuid::log::Logger log(F_(energy_history), uuid::log::Facility::DAEMON);
    return log;
}

// short names match the firmware entity ids used by the Energy donut
struct CounterSrc {
    uint8_t      device_type;
    int8_t       tag;
    const char * short_name;
};

static const CounterSrc SOURCES[EnergyHistory::N_COUNTERS] = {
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgconscomptotal"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "auxelecheatnrgconstotal"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgsupptotal"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgconscompheating"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "auxelecheatnrgconsheating"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgsuppheating"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "nrgconscomp"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "auxelecheatnrgcons"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "nrgsupp"},
    {EMSdevice::DeviceType::SOLAR, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "energytotal"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgconstotal"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "metertotal"},
};

static const char * SLOT_ID[EnergyHistory::N_COUNTERS] = {
    "compr_total",
    "boost_total",
    "supp_total",
    "compr_heat",
    "boost_heat",
    "supp_heat",
    "compr_dhw",
    "boost_dhw",
    "supp_dhw",
    "solar",
    "cons_total",
    "meter_total",
};

void EnergyHistory::start() {
    loaded_ = load();
    if (!loaded_) {
        memset(&header_, 0, sizeof(header_));
        header_.magic        = FILE_MAGIC;
        header_.version      = FILE_VER;
        header_.n_counters   = N_COUNTERS;
        header_.has_baseline = 0;
        memset(baseline_, 0, sizeof(baseline_));
#ifndef EMSESP_STANDALONE
        // create empty file sized for the rings
        File f = LittleFS.open(FILE_PATH, "w");
        if (f) {
            Sample zero{};
            f.write((uint8_t *)&header_, HEADER_SIZE);
            for (uint16_t i = 0; i < N_DAYS; i++) {
                f.write((uint8_t *)zero, SAMPLE_SIZE);
            }
            for (uint16_t i = 0; i < N_MONTHS; i++) {
                f.write((uint8_t *)zero, SAMPLE_SIZE);
            }
            f.close();
            loaded_ = true;
            eh_log().info("Energy history file created (%u bytes)", (unsigned)(HEADER_SIZE + (N_DAYS + N_MONTHS) * SAMPLE_SIZE));
        } else {
            eh_log().warning("Could not create energy history file");
        }
#else
        memset(day_ring_, 0, sizeof(day_ring_));
        memset(month_ring_, 0, sizeof(month_ring_));
        loaded_ = true;
        eh_log().info("Energy history using RAM rings (standalone)");
#endif
    }

    // baseline is only persisted as the last day sample; if we have the flag but no days yet, refresh from live counters
    if (header_.has_baseline && header_.day_count == 0) {
        Sample now{};
        if (read_counters(now)) {
            memcpy(baseline_, now, sizeof(Sample));
        } else {
            header_.has_baseline = 0;
        }
    }

    time_t now = time(nullptr);
    tm *   tm_ = localtime(&now);
    if (tm_ && EMSESP::system_.ntp_connected()) {
        last_mday_ = tm_->tm_mday;
        if (header_.has_baseline == 0) {
            take_snapshot(false);
        }
    }
}

void EnergyHistory::loop() {
    if (!EMSESP::system_.ntp_connected()) {
        return;
    }

    const uint32_t now_sec = uuid::get_uptime_sec();
    if (now_sec - last_check_sec_ < 30) {
        return;
    }
    last_check_sec_ = now_sec;

    time_t now = time(nullptr);
    tm *   tm_ = localtime(&now);
    if (!tm_ || tm_->tm_year < (2020 - 1900)) {
        return;
    }

    if (last_mday_ == 255) {
        last_mday_ = tm_->tm_mday;
        if (header_.has_baseline == 0) {
            take_snapshot(false);
        }
        return;
    }

    if ((uint8_t)tm_->tm_mday != last_mday_) {
        // local date rolled over → close the previous day
        take_snapshot(true);
        last_mday_ = tm_->tm_mday;
    }
}

bool EnergyHistory::load() {
#ifndef EMSESP_STANDALONE
    if (!LittleFS.exists(FILE_PATH)) {
        return false;
    }
    File f = LittleFS.open(FILE_PATH, "r");
    if (!f) {
        return false;
    }
    if (f.read((uint8_t *)&header_, HEADER_SIZE) != HEADER_SIZE) {
        f.close();
        return false;
    }
    if (header_.magic != FILE_MAGIC || header_.version != FILE_VER || header_.n_counters != N_COUNTERS) {
        f.close();
        eh_log().warning("Energy history file incompatible, recreating");
        LittleFS.remove(FILE_PATH);
        return false;
    }
    // last day sample is the baseline when we have days; otherwise zeros until first snapshot
    if (header_.day_count > 0) {
        uint16_t last = (header_.day_head + N_DAYS - 1) % N_DAYS;
        f.seek(DAY_OFF + last * SAMPLE_SIZE);
        f.read((uint8_t *)baseline_, SAMPLE_SIZE);
        header_.has_baseline = 1;
    }
    f.close();
    return true;
#else
    return false; // always start empty in RAM for standalone
#endif
}

bool EnergyHistory::save_header() {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r+");
    if (!f) {
        return false;
    }
    f.seek(0);
    const size_t n = f.write((uint8_t *)&header_, HEADER_SIZE);
    f.close();
    return n == HEADER_SIZE;
#else
    return true;
#endif
}

bool EnergyHistory::write_day(uint16_t index, const Sample & s) {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r+");
    if (!f) {
        return false;
    }
    f.seek(DAY_OFF + (index % N_DAYS) * SAMPLE_SIZE);
    const size_t n = f.write((uint8_t *)s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    memcpy(day_ring_[index % N_DAYS], s, sizeof(Sample));
    return true;
#endif
}

bool EnergyHistory::read_day(uint16_t index, Sample & s) {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r");
    if (!f) {
        return false;
    }
    f.seek(DAY_OFF + (index % N_DAYS) * SAMPLE_SIZE);
    const size_t n = f.read((uint8_t *)s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    memcpy(s, day_ring_[index % N_DAYS], sizeof(Sample));
    return true;
#endif
}

bool EnergyHistory::write_month(uint16_t index, const Sample & s) {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r+");
    if (!f) {
        return false;
    }
    f.seek(MONTH_OFF + (index % N_MONTHS) * SAMPLE_SIZE);
    const size_t n = f.write((uint8_t *)s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    memcpy(month_ring_[index % N_MONTHS], s, sizeof(Sample));
    return true;
#endif
}

bool EnergyHistory::read_month(uint16_t index, Sample & s) {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r");
    if (!f) {
        return false;
    }
    f.seek(MONTH_OFF + (index % N_MONTHS) * SAMPLE_SIZE);
    const size_t n = f.read((uint8_t *)s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    memcpy(s, month_ring_[index % N_MONTHS], sizeof(Sample));
    return true;
#endif
}

bool EnergyHistory::read_counters(Sample & out) {
    memset(out, 0, sizeof(Sample));
    bool any = false;
    for (uint8_t i = 0; i < N_COUNTERS; i++) {
        const CounterSrc & src   = SOURCES[i];
        uint32_t           centi = 0;
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (!emsdevice || emsdevice->device_type() != src.device_type) {
                continue;
            }
            if (emsdevice->get_value_centi_kwh(src.short_name, src.tag, centi)) {
                out[i] = centi;
                any    = true;
                break;
            }
        }
    }
    return any;
}

uint32_t EnergyHistory::ymd_today() {
    time_t now = time(nullptr);
    tm *   tm_ = localtime(&now);
    if (!tm_) {
        return 0;
    }
    return (uint32_t)(tm_->tm_year + 1900) * 10000u + (uint32_t)(tm_->tm_mon + 1) * 100u + (uint32_t)tm_->tm_mday;
}

uint32_t EnergyHistory::ym_today() {
    return ymd_today() / 100u;
}

void EnergyHistory::take_snapshot(bool from_midnight) {
    if (!loaded_ && !load()) {
        start();
        if (!loaded_) {
            return;
        }
    }

    Sample now{};
    if (!read_counters(now)) {
        // no boiler energy entities yet
        return;
    }

    if (!from_midnight || header_.has_baseline == 0) {
        // baseline only (first run or forced) — no day bar
        memcpy(baseline_, now, sizeof(Sample));
        header_.has_baseline = 1;
        // also park baseline as the "current" end so a forced snapshot after install is consistent
        if (!from_midnight) {
            save_header();
            eh_log().info("Energy history baseline taken");
            return;
        }
    }

    // midnight: the sample is end-of-day for the day that just ended
    append_day(now);
    memcpy(baseline_, now, sizeof(Sample));
    header_.has_baseline = 1;
    save_header();
}

void EnergyHistory::append_day(const Sample & end_of_day) {
    const uint32_t today = ymd_today();
    // completed day is yesterday in local time
    time_t   now       = time(nullptr) - 3600; // safe: after midnight, one hour back is still yesterday
    tm *     tm_       = localtime(&now);
    uint32_t completed = today;
    if (tm_) {
        completed = (uint32_t)(tm_->tm_year + 1900) * 10000u + (uint32_t)(tm_->tm_mon + 1) * 100u + (uint32_t)tm_->tm_mday;
    }

    if (!write_day(header_.day_head, end_of_day)) {
        eh_log().warning("Energy history day write failed");
        return;
    }

    header_.day_head = (header_.day_head + 1) % N_DAYS;
    if (header_.day_count < N_DAYS) {
        header_.day_count++;
    }
    header_.last_ymd = completed;
    maybe_rollup_month(completed, end_of_day);
    eh_log().info("Energy history day %u stored (%u days kept)", completed, header_.day_count);
}

void EnergyHistory::maybe_rollup_month(uint32_t completed_ymd, const Sample & end_of_day) {
    const uint32_t ym = completed_ymd / 100u;
    if (header_.last_ym == 0) {
        header_.last_ym = ym;
        return;
    }
    if (ym == header_.last_ym) {
        return;
    }
    // month changed: store end-of-previous-month cumulative
    if (!write_month(header_.month_head, end_of_day)) {
        return;
    }
    header_.month_head = (header_.month_head + 1) % N_MONTHS;
    if (header_.month_count < N_MONTHS) {
        header_.month_count++;
    }
    header_.last_ym = ym;
}

double EnergyHistory::centi_to_kwh(uint32_t c) {
    return (double)c / 100.0;
}

uint32_t EnergyHistory::delta_centi(uint32_t newer, uint32_t older) {
    return (newer >= older) ? (newer - older) : 0;
}

bool EnergyHistory::command(const char * value, const int8_t, JsonObject output) {
    if (value && !strcmp(value, "reset")) {
#ifndef EMSESP_STANDALONE
        LittleFS.remove(FILE_PATH);
#else
        memset(day_ring_, 0, sizeof(day_ring_));
        memset(month_ring_, 0, sizeof(month_ring_));
#endif
        loaded_ = false;
        memset(&header_, 0, sizeof(header_));
        memset(baseline_, 0, sizeof(baseline_));
        start();
        output["result"] = "reset";
        return true;
    }
    if (value && (!strcmp(value, "snapshot") || !strcmp(value, "force"))) {
        take_snapshot(true);
        output["result"] = "snapshot";
        output["days"]   = header_.day_count;
        return true;
    }
    // default: return day history
    return toJson(output, value && *value ? value : "day");
}

bool EnergyHistory::toJson(JsonObject output, const char * period) {
    if (!loaded_ && !load()) {
        output["days"]   = 0;
        output["months"] = 0;
        output["period"] = period ? period : "day";
        return true;
    }

    const char * p = period && *period ? period : "day";
    if (!strcmp(p, "year")) {
        p = "month"; // year view uses the month ring (up to 60 months)
    }

    JsonArray ids = output["counters"].to<JsonArray>();
    for (uint8_t i = 0; i < N_COUNTERS; i++) {
        ids.add(SLOT_ID[i]);
    }
    output["period"] = p;
    output["unit"]   = "kWh";

    JsonArray points = output["points"].to<JsonArray>();

    if (!strcmp(p, "month")) {
        output["months"] = header_.month_count;
        if (header_.month_count < 2) {
            return true;
        }
        Sample prev{}, cur{};
        for (uint16_t n = 1; n < header_.month_count; n++) {
            // oldest .. newest
            uint16_t idx_prev = (header_.month_head + N_MONTHS - header_.month_count + (n - 1)) % N_MONTHS;
            uint16_t idx_cur  = (header_.month_head + N_MONTHS - header_.month_count + n) % N_MONTHS;
            if (!read_month(idx_prev, prev) || !read_month(idx_cur, cur)) {
                continue;
            }
            JsonObject pt   = points.add<JsonObject>();
            JsonArray  vals = pt["v"].to<JsonArray>();
            uint32_t   cons = 0;
            uint32_t   supp = 0;
            for (uint8_t i = 0; i < N_COUNTERS; i++) {
                const uint32_t d = delta_centi(cur[i], prev[i]);
                vals.add(centi_to_kwh(d));
                if (i == COMP_TOTAL || i == BOOST_TOTAL) {
                    cons += d;
                }
                if (i == SUPP_TOTAL) {
                    supp = d;
                }
            }
            if (cons > 0) {
                pt["cop"] = (double)supp / (double)cons;
            }
            pt["i"] = (int)n;
        }
        return true;
    }

    // day period
    output["days"] = header_.day_count;
    if (header_.day_count < 2) {
        // still show "today so far" if we have a baseline
        Sample now{};
        if (header_.has_baseline && read_counters(now)) {
            JsonObject pt  = points.add<JsonObject>();
            pt["t"]        = "today";
            JsonArray vals = pt["v"].to<JsonArray>();
            uint32_t  cons = 0;
            uint32_t  supp = 0;
            for (uint8_t i = 0; i < N_COUNTERS; i++) {
                const uint32_t d = delta_centi(now[i], baseline_[i]);
                vals.add(centi_to_kwh(d));
                if (i == COMP_TOTAL || i == BOOST_TOTAL) {
                    cons += d;
                }
                if (i == SUPP_TOTAL) {
                    supp = d;
                }
            }
            if (cons > 0) {
                pt["cop"] = (double)supp / (double)cons;
            }
        }
        return true;
    }

    Sample prev{}, cur{};
    for (uint16_t n = 1; n < header_.day_count; n++) {
        uint16_t idx_prev = (header_.day_head + N_DAYS - header_.day_count + (n - 1)) % N_DAYS;
        uint16_t idx_cur  = (header_.day_head + N_DAYS - header_.day_count + n) % N_DAYS;
        if (!read_day(idx_prev, prev) || !read_day(idx_cur, cur)) {
            continue;
        }
        JsonObject pt  = points.add<JsonObject>();
        pt["i"]        = (int)n;
        JsonArray vals = pt["v"].to<JsonArray>();
        uint32_t  cons = 0;
        uint32_t  supp = 0;
        for (uint8_t i = 0; i < N_COUNTERS; i++) {
            const uint32_t d = delta_centi(cur[i], prev[i]);
            vals.add(centi_to_kwh(d));
            if (i == COMP_TOTAL || i == BOOST_TOTAL) {
                cons += d;
            }
            if (i == SUPP_TOTAL) {
                supp = d;
            }
        }
        if (cons > 0) {
            pt["cop"] = (double)supp / (double)cons;
        }
    }

    // append today-so-far
    Sample now{};
    if (header_.has_baseline && read_counters(now)) {
        JsonObject pt  = points.add<JsonObject>();
        pt["t"]        = "today";
        JsonArray vals = pt["v"].to<JsonArray>();
        uint32_t  cons = 0;
        uint32_t  supp = 0;
        for (uint8_t i = 0; i < N_COUNTERS; i++) {
            const uint32_t d = delta_centi(now[i], baseline_[i]);
            vals.add(centi_to_kwh(d));
            if (i == COMP_TOTAL || i == BOOST_TOTAL) {
                cons += d;
            }
            if (i == SUPP_TOTAL) {
                supp = d;
            }
        }
        if (cons > 0) {
            pt["cop"] = (double)supp / (double)cons;
        }
    }

    return true;
}

} // namespace emsesp
