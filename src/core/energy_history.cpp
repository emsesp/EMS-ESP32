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

// Primary sources are EMS-plus heat pumps on the boiler device. Some installs use a
// separate HEATPUMP module with overlapping short names — read_counters tries both.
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

// Fallbacks on DeviceType::HEATPUMP (HM200 / HP module) where short names differ.
// compr_total is special-cased in read_counters as elheat + eldhw (elheat alone is heating only).
// cons_total has no HP equivalent — nrgtotal is supplied energy, not consumption.
static const CounterSrc HP_FALLBACK[EnergyHistory::N_COUNTERS] = {
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},            // compr_total (summed below)
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},            // boost_total
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgtotal"},    // supp_total
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "elheat"},      // compr_heat
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},            // boost_heat
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgheat"},     // supp_heat
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, "eldhw"},              // compr_dhw
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, ""},                   // boost_dhw
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, "nrg"},                // supp_dhw
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},            // solar
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},            // cons_total
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "metertotal"},  // meter_total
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
        memset(&baseline_, 0, sizeof(baseline_));
#ifndef EMSESP_STANDALONE
        // create empty file sized for the rings
        File f = LittleFS.open(FILE_PATH, "w");
        if (f) {
            Sample zero{};
            f.write((uint8_t *)&header_, HEADER_SIZE);
            for (uint16_t i = 0; i < N_DAYS; i++) {
                f.write((uint8_t *)&zero, SAMPLE_SIZE);
            }
            for (uint16_t i = 0; i < N_MONTHS; i++) {
                f.write((uint8_t *)&zero, SAMPLE_SIZE);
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
        // no fallback: baseline_ is zero-filled here, so a counter missing now must stay MISSING
        Sample now{};
        if (read_counters(now, nullptr)) {
            now.ymd   = baseline_.ymd;
            baseline_ = now;
        } else {
            header_.has_baseline = 0;
        }
    }

    if (!loaded_) {
        return;
    }

    if (clock_ok()) {
        time_t now = time(nullptr);
        tm *   tm_ = localtime(&now);
        if (tm_) {
            last_mday_ = tm_->tm_mday;
            if (header_.has_baseline == 0) {
                take_snapshot(false);
            }
        }
    }
}

void EnergyHistory::loop() {
    // accept thermostat-set clocks as well as NTP — only require a plausible date
    if (!clock_ok()) {
        return;
    }

    const uint32_t now_sec = uuid::get_uptime_sec();
    if (now_sec - last_check_sec_ < 30) {
        return;
    }
    last_check_sec_ = now_sec;

    time_t now = time(nullptr);
    tm *   tm_ = localtime(&now);
    if (!tm_) {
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
        f.read((uint8_t *)&baseline_, SAMPLE_SIZE);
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
    const size_t n = f.write((const uint8_t *)&s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    day_ring_[index % N_DAYS] = s;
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
    const size_t n = f.read((uint8_t *)&s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    s = day_ring_[index % N_DAYS];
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
    const size_t n = f.write((const uint8_t *)&s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    month_ring_[index % N_MONTHS] = s;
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
    const size_t n = f.read((uint8_t *)&s, SAMPLE_SIZE);
    f.close();
    return n == SAMPLE_SIZE;
#else
    s = month_ring_[index % N_MONTHS];
    return true;
#endif
}

bool EnergyHistory::read_counters(Sample & out, const Sample * fallback) {
    // start from the previous sample so a counter missing at midnight keeps its
    // last value (delta 0); with no previous sample it is marked MISSING, not 0
    if (fallback) {
        out = *fallback;
    } else {
        out.ymd = 0;
        for (uint8_t i = 0; i < N_COUNTERS; i++) {
            out.c[i] = MISSING;
        }
    }
    bool any = false;
    for (uint8_t i = 0; i < N_COUNTERS; i++) {
        const CounterSrc & src   = SOURCES[i];
        uint32_t           centi = 0;
        bool               got   = false;
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (!emsdevice || emsdevice->device_type() != src.device_type) {
                continue;
            }
            if (emsdevice->get_value_centi_kwh(src.short_name, src.tag, centi)) {
                out.c[i] = centi;
                any      = true;
                got      = true;
                break;
            }
        }
        if (got) {
            continue;
        }
        // also try the same short name on a HEATPUMP device, then the named fallback
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (!emsdevice || emsdevice->device_type() != EMSdevice::DeviceType::HEATPUMP) {
                continue;
            }
            if (emsdevice->get_value_centi_kwh(src.short_name, src.tag, centi)) {
                out.c[i] = centi;
                any      = true;
                got      = true;
                break;
            }
        }
        if (got) {
            continue;
        }
        // HP module: total electricity = heating + DHW (elheat alone understates CoP)
        if (i == 0) {
            uint32_t heat = 0;
            uint32_t dhw  = 0;
            bool     gotH = false;
            bool     gotD = false;
            for (const auto & emsdevice : EMSESP::emsdevices) {
                if (!emsdevice || emsdevice->device_type() != EMSdevice::DeviceType::HEATPUMP) {
                    continue;
                }
                if (!gotH && emsdevice->get_value_centi_kwh("elheat", DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, heat)) {
                    gotH = true;
                }
                if (!gotD && emsdevice->get_value_centi_kwh("eldhw", DeviceValue::DeviceValueTAG::TAG_DHW1, dhw)) {
                    gotD = true;
                }
            }
            if (gotH || gotD) {
                out.c[i] = heat + dhw;
                any      = true;
                continue;
            }
        }
        const CounterSrc & alt = HP_FALLBACK[i];
        if (!alt.short_name || !alt.short_name[0]) {
            continue;
        }
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (!emsdevice || emsdevice->device_type() != alt.device_type) {
                continue;
            }
            if (emsdevice->get_value_centi_kwh(alt.short_name, alt.tag, centi)) {
                out.c[i] = centi;
                any      = true;
                break;
            }
        }
    }
    return any || (fallback != nullptr);
}

bool EnergyHistory::clock_ok() {
    time_t now = time(nullptr);
    tm *   tm_ = localtime(&now);
    return tm_ && tm_->tm_year >= (2020 - 1900);
}

uint32_t EnergyHistory::ymd_today() {
    time_t now = time(nullptr);
    tm *   tm_ = localtime(&now);
    if (!tm_) {
        return 0;
    }
    return (uint32_t)(tm_->tm_year + 1900) * 10000u + (uint32_t)(tm_->tm_mon + 1) * 100u + (uint32_t)tm_->tm_mday;
}

uint32_t EnergyHistory::ymd_yesterday() {
    time_t now = time(nullptr);
    tm     tmb;
    tm *   tm_ = localtime_r(&now, &tmb);
    if (!tm_) {
        return 0;
    }
    tm_->tm_mday -= 1;
    tm_->tm_isdst = -1;
    if (mktime(tm_) == (time_t)-1) {
        return 0;
    }
    return (uint32_t)(tm_->tm_year + 1900) * 10000u + (uint32_t)(tm_->tm_mon + 1) * 100u + (uint32_t)tm_->tm_mday;
}

uint32_t EnergyHistory::ym_today() {
    return ymd_today() / 100u;
}

void EnergyHistory::take_snapshot(bool from_midnight) {
    // never call start() from here — if the history file can't be created,
    // start() would call take_snapshot() again and overflow the stack
    if (!loaded_) {
        return;
    }

    Sample         now{};
    const Sample * fallback = header_.has_baseline ? &baseline_ : nullptr;
    if (!read_counters(now, fallback)) {
        // no boiler energy entities yet
        return;
    }

    if (!from_midnight || header_.has_baseline == 0) {
        // baseline only (first run or forced) — no day bar
        baseline_            = now;
        baseline_.ymd        = ymd_today(); // "since" date for the Today bar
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
    baseline_            = now;
    baseline_.ymd        = ymd_today(); // start of the new day
    header_.has_baseline = 1;
    save_header();
}

void EnergyHistory::append_day(const Sample & end_of_day) {
    uint32_t completed = ymd_yesterday();
    if (!completed) {
        completed = ymd_today();
    }

    Sample stored = end_of_day;
    stored.ymd    = completed;

    if (!write_day(header_.day_head, stored)) {
        eh_log().warning("Energy history day write failed");
        return;
    }

    header_.day_head = (header_.day_head + 1) % N_DAYS;
    if (header_.day_count < N_DAYS) {
        header_.day_count++;
    }
    header_.last_ymd = completed;
    maybe_rollup_month(completed, stored);
    eh_log().info("Energy history day %u stored (%u days kept)", completed, header_.day_count);
}

void EnergyHistory::maybe_rollup_month(uint32_t completed_ymd, const Sample & end_of_day) {
    const uint32_t completed_ym = completed_ymd / 100u;
    const uint32_t today_ym     = ym_today();
    if (header_.last_ym == 0) {
        header_.last_ym = completed_ym;
        return;
    }
    // roll up on the night of the 1st (today's month ≠ the day that just ended),
    // not on the 2nd — otherwise each month runs 2nd–1st
    if (today_ym == completed_ym) {
        return;
    }
    // local midnight crossed into a new month: store end-of-previous-month cumulative
    Sample stored = end_of_day;
    stored.ymd    = completed_ymd; // last calendar day of the month that just ended
    if (!write_month(header_.month_head, stored)) {
        return;
    }
    header_.month_head = (header_.month_head + 1) % N_MONTHS;
    if (header_.month_count < N_MONTHS) {
        header_.month_count++;
    }
    header_.last_ym = today_ym;
}

double EnergyHistory::centi_to_kwh(uint32_t c) {
    return (double)c / 100.0;
}

uint32_t EnergyHistory::delta_centi(uint32_t newer, uint32_t older) {
    // a counter missing at either end has no delta; otherwise its first appearance
    // would show the lifetime total as one day. A real 0 (new install) is kept.
    if (newer == MISSING || older == MISSING) {
        return 0;
    }
    return (newer >= older) ? (newer - older) : 0;
}

// calendar day difference (b − a). returns -1 if either date is unset/invalid.
static int ymd_day_diff(uint32_t a, uint32_t b) {
    if (!a || !b) {
        return -1;
    }
    // noon and rounded, so a DST change (23 h or 25 h day) still counts as a whole day
    tm ta{};
    tm tb{};
    ta.tm_year  = static_cast<int>(a / 10000u) - 1900;
    ta.tm_mon   = static_cast<int>((a / 100u) % 100u) - 1;
    ta.tm_mday  = static_cast<int>(a % 100u);
    ta.tm_hour  = 12;
    ta.tm_isdst = -1;
    tb.tm_year  = static_cast<int>(b / 10000u) - 1900;
    tb.tm_mon   = static_cast<int>((b / 100u) % 100u) - 1;
    tb.tm_mday  = static_cast<int>(b % 100u);
    tb.tm_hour  = 12;
    tb.tm_isdst = -1;
    const time_t ea = mktime(&ta);
    const time_t eb = mktime(&tb);
    if (ea == static_cast<time_t>(-1) || eb == static_cast<time_t>(-1)) {
        return -1;
    }
    return static_cast<int>((eb - ea + 43200) / 86400);
}

// a month bar is complete when the previous sample is the last day of the month before cur's month
static bool month_gap(uint32_t prev, uint32_t cur) {
    if (!prev || !cur) {
        return false;
    }
    tm t{};
    t.tm_year  = static_cast<int>(prev / 10000u) - 1900;
    t.tm_mon   = static_cast<int>((prev / 100u) % 100u) - 1;
    t.tm_mday  = static_cast<int>(prev % 100u) + 1;
    t.tm_hour  = 12;
    t.tm_isdst = -1;
    if (mktime(&t) == static_cast<time_t>(-1)) {
        return false;
    }
    const uint32_t next_ym = static_cast<uint32_t>(t.tm_year + 1900) * 100u + static_cast<uint32_t>(t.tm_mon + 1);
    return t.tm_mday != 1 || next_ym != cur / 100u;
}

void EnergyHistory::emit_delta_point(JsonObject pt, const Sample & prev, const Sample & cur, int index, bool daily) {
    pt["i"] = index;
    if (cur.ymd) {
        pt["d"] = cur.ymd;
    }
    if (prev.ymd) {
        pt["p"] = prev.ymd; // previous sample's date — UI can spot multi-day gaps
    }
    if (daily ? ymd_day_diff(prev.ymd, cur.ymd) > 1 : month_gap(prev.ymd, cur.ymd)) {
        pt["g"] = true; // bar covers more than one calendar day / month
    }
    JsonArray vals = pt["v"].to<JsonArray>();
    uint32_t  cons = 0;
    uint32_t  supp = 0;
    for (uint8_t i = 0; i < N_COUNTERS; i++) {
        const uint32_t d = delta_centi(cur.c[i], prev.c[i]);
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

bool EnergyHistory::command(const char * value, const int8_t, JsonObject output) {
    if (value && !strcmp(value, "reset")) {
        // reading history is open; wiping it needs admin (MQTT/API)
        if (!Command::caller_is_admin()) {
            output["message"] = "admin only";
            return false;
        }
#ifndef EMSESP_STANDALONE
        LittleFS.remove(FILE_PATH);
#else
        memset(day_ring_, 0, sizeof(day_ring_));
        memset(month_ring_, 0, sizeof(month_ring_));
#endif
        loaded_ = false;
        memset(&header_, 0, sizeof(header_));
        memset(&baseline_, 0, sizeof(baseline_));
        start();
        output["result"] = "reset";
        return true;
    }
#if defined(EMSESP_TEST)
    // test/standalone only — a forced snapshot mid-day inserts a half-day bar
    if (value && (!strcmp(value, "snapshot") || !strcmp(value, "force"))) {
        take_snapshot(true);
        output["result"] = "snapshot";
        output["days"]   = header_.day_count;
        return true;
    }
#endif
    // default: return day history
    return toJson(output, value && *value ? value : "day");
}

bool EnergyHistory::toJson(JsonObject output, const char * period, uint16_t max_points) {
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

    auto emit_today = [&]() {
        Sample now{};
        if (!(header_.has_baseline && read_counters(now, &baseline_))) {
            return;
        }
        JsonObject pt        = points.add<JsonObject>();
        pt["t"]              = "today";
        const uint32_t today = ymd_today();
        if (today) {
            pt["d"] = today;
        }
        if (baseline_.ymd) {
            pt["p"] = baseline_.ymd;
        }
        // after a power cut spanning midnights, Today covers more than one day
        const int span = ymd_day_diff(baseline_.ymd, today);
        if (span > 1) {
            pt["g"] = true;
        }
        JsonArray vals = pt["v"].to<JsonArray>();
        uint32_t  cons = 0;
        uint32_t  supp = 0;
        for (uint8_t i = 0; i < N_COUNTERS; i++) {
            const uint32_t d = delta_centi(now.c[i], baseline_.c[i]);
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
    };

    if (!strcmp(p, "month")) {
        output["months"] = header_.month_count;
        if (header_.month_count < 2) {
            return true;
        }
        // how many completed month bars (deltas) to return
        uint16_t bars = header_.month_count - 1;
        if (max_points > 0 && max_points < bars) {
            bars = max_points;
        }
        const uint16_t skip = (header_.month_count - 1) - bars; // skip oldest deltas

#ifndef EMSESP_STANDALONE
        File f = LittleFS.open(FILE_PATH, "r");
        if (!f) {
            return true;
        }
        Sample prev{}, cur{};
        for (uint16_t n = 1; n < header_.month_count; n++) {
            if (n <= skip) {
                continue;
            }
            uint16_t idx_prev = (header_.month_head + N_MONTHS - header_.month_count + (n - 1)) % N_MONTHS;
            uint16_t idx_cur  = (header_.month_head + N_MONTHS - header_.month_count + n) % N_MONTHS;
            f.seek(MONTH_OFF + idx_prev * SAMPLE_SIZE);
            if (f.read((uint8_t *)&prev, SAMPLE_SIZE) != SAMPLE_SIZE) {
                continue;
            }
            f.seek(MONTH_OFF + idx_cur * SAMPLE_SIZE);
            if (f.read((uint8_t *)&cur, SAMPLE_SIZE) != SAMPLE_SIZE) {
                continue;
            }
            emit_delta_point(points.add<JsonObject>(), prev, cur, (int)n, false);
        }
        f.close();
#else
        Sample prev{}, cur{};
        for (uint16_t n = 1; n < header_.month_count; n++) {
            if (n <= skip) {
                continue;
            }
            uint16_t idx_prev = (header_.month_head + N_MONTHS - header_.month_count + (n - 1)) % N_MONTHS;
            uint16_t idx_cur  = (header_.month_head + N_MONTHS - header_.month_count + n) % N_MONTHS;
            if (!read_month(idx_prev, prev) || !read_month(idx_cur, cur)) {
                continue;
            }
            emit_delta_point(points.add<JsonObject>(), prev, cur, (int)n, false);
        }
#endif
        return true;
    }

    // day period
    output["days"] = header_.day_count;
    if (header_.day_count < 2) {
        emit_today();
        return true;
    }

    uint16_t bars = header_.day_count - 1;
    if (max_points > 0 && max_points < bars) {
        bars = max_points;
    }
    const uint16_t skip = (header_.day_count - 1) - bars;

#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r");
    if (!f) {
        emit_today();
        return true;
    }
    Sample prev{}, cur{};
    for (uint16_t n = 1; n < header_.day_count; n++) {
        if (n <= skip) {
            continue;
        }
        uint16_t idx_prev = (header_.day_head + N_DAYS - header_.day_count + (n - 1)) % N_DAYS;
        uint16_t idx_cur  = (header_.day_head + N_DAYS - header_.day_count + n) % N_DAYS;
        f.seek(DAY_OFF + idx_prev * SAMPLE_SIZE);
        if (f.read((uint8_t *)&prev, SAMPLE_SIZE) != SAMPLE_SIZE) {
            continue;
        }
        f.seek(DAY_OFF + idx_cur * SAMPLE_SIZE);
        if (f.read((uint8_t *)&cur, SAMPLE_SIZE) != SAMPLE_SIZE) {
            continue;
        }
        emit_delta_point(points.add<JsonObject>(), prev, cur, (int)n, true);
    }
    f.close();
#else
    Sample prev{}, cur{};
    for (uint16_t n = 1; n < header_.day_count; n++) {
        if (n <= skip) {
            continue;
        }
        uint16_t idx_prev = (header_.day_head + N_DAYS - header_.day_count + (n - 1)) % N_DAYS;
        uint16_t idx_cur  = (header_.day_head + N_DAYS - header_.day_count + n) % N_DAYS;
        if (!read_day(idx_prev, prev) || !read_day(idx_cur, cur)) {
            continue;
        }
        emit_delta_point(points.add<JsonObject>(), prev, cur, (int)n, true);
    }
#endif

    emit_today();
    return true;
}

} // namespace emsesp
