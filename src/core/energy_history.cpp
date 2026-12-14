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
// native/standalone has no LittleFS implementation - keep rings in RAM for API/console testing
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
// separate HEATPUMP module with overlapping short names - read_counters tries both.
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
    // gas boilers: gas used (where reported), calculated from burner modulation (needs nompower), heat meter
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "gasmeterheat"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "gasmeter"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgheat"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "nrg"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "meterheat"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "meter"},
    // heat pump cooling
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgconscompcooling"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgsuppcooling"},
};

// Fallbacks on DeviceType::HEATPUMP (HM200 / HP module) where short names differ.
// compr_total is special-cased in read_counters as elheat + eldhw (elheat alone is heating only).
// cons_total has no HP equivalent - nrgtotal is supplied energy, not consumption.
static const CounterSrc HP_FALLBACK[EnergyHistory::GAS_HEAT] = {
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},           // compr_total (summed below)
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},           // boost_total
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgtotal"},   // supp_total
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "elheat"},     // compr_heat
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},           // boost_heat
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "nrgheat"},    // supp_heat
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, "eldhw"},             // compr_dhw
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, ""},                  // boost_dhw
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, "nrg"},               // supp_dhw
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},           // solar
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},           // cons_total
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "metertotal"}, // meter_total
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
    "gas_heat",
    "gas_dhw",
    "nrg_heat",
    "nrg_dhw",
    "meter_heat",
    "meter_dhw",
    "compr_cool",
    "supp_cool",
};

static constexpr uint32_t RETRY_SEC       = 300; // look for counters again while there is no baseline
static constexpr uint32_t IDLE_LOG_SEC    = 600; // devices should be known by then
static uint32_t           last_retry_sec_ = 0;
static bool               idle_logged_    = false;
static bool               create_logged_  = false;
static bool               upgrade_failed_ = false; // keep the old file untouched until the next boot or a reset
static uint32_t           nrg_day_cap_    = 0;     // max centi-kWh per day for nrgheat/nrg (nominal power × 24 h), 0 = unknown

static uint32_t ymd_of(uint32_t ymd) {
    return ymd & ~EnergyHistory::EXCLUDED;
}

void EnergyHistory::start() {
    loaded_ = load();
    if (!loaded_) {
        // the file is created by take_snapshot() once a counter has been read
        memset(&header_, 0, sizeof(header_));
        header_.magic      = FILE_MAGIC;
        header_.version    = FILE_VER;
        header_.n_counters = N_COUNTERS;
        memset(&baseline_, 0, sizeof(baseline_));
    }

    // the baseline is persisted as the last day sample. A file with the flag but no stored day comes from a build
    // that kept the first baseline in RAM only: take it again, take_snapshot() then stores it in the day ring
    if (header_.has_baseline && header_.day_count == 0) {
        header_.has_baseline = 0;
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
    // accept thermostat-set clocks as well as NTP - only require a plausible date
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
        last_mday_      = tm_->tm_mday;
        last_retry_sec_ = now_sec;
        if (header_.has_baseline == 0) {
            take_snapshot(false);
        }
        return;
    }

    if ((uint8_t)tm_->tm_mday != last_mday_) {
        // local date rolled over → close the previous day
        take_snapshot(true);
        last_mday_ = tm_->tm_mday;
        return;
    }

    // devices may not be known yet at boot, so keep looking for counters until there is a baseline
    if (header_.has_baseline == 0 && now_sec - last_retry_sec_ >= RETRY_SEC) {
        last_retry_sec_ = now_sec;
        take_snapshot(false);
    }
}

void EnergyHistory::widen_sample(const uint8_t * raw, uint8_t old_n, Sample & out) {
    if (old_n > N_COUNTERS) {
        old_n = N_COUNTERS;
    }
    for (auto & c : out.c) {
        c = MISSING;
    }
    memcpy(&out, raw, sizeof(uint32_t) * (1 + old_n));
}

#ifndef EMSESP_STANDALONE
static constexpr const char * TMP_PATH = "/energy_history.tmp";

// rewrite a file from a build with fewer counters, padding the new slots with MISSING so its history is kept
static bool migrate_file(File & in, EnergyHistory::Header h) {
    const uint8_t old_n    = h.n_counters;
    const size_t  old_size = sizeof(uint32_t) * (1 + old_n);
    File          out      = LittleFS.open(TMP_PATH, "w");
    if (!out) {
        return false;
    }
    h.n_counters = EnergyHistory::N_COUNTERS;
    bool ok      = out.write((const uint8_t *)&h, HEADER_SIZE) == HEADER_SIZE;
    in.seek(HEADER_SIZE);
    for (uint16_t i = 0; ok && i < EnergyHistory::N_DAYS + EnergyHistory::N_MONTHS; i++) {
        uint8_t               raw[SAMPLE_SIZE];
        EnergyHistory::Sample s;
        ok = in.read(raw, old_size) == old_size;
        EnergyHistory::widen_sample(raw, old_n, s);
        ok = ok && out.write((const uint8_t *)&s, SAMPLE_SIZE) == SAMPLE_SIZE;
    }
    out.close();
    if (!ok) {
        LittleFS.remove(TMP_PATH);
        return false;
    }
    in.close();
    LittleFS.remove(EnergyHistory::FILE_PATH);
    if (!LittleFS.rename(TMP_PATH, EnergyHistory::FILE_PATH)) {
        return false; // the temporary copy is renamed by load() on the next boot
    }
    eh_log().info("Energy history file upgraded from %u to %u counters", old_n, EnergyHistory::N_COUNTERS);
    return true;
}
#endif

bool EnergyHistory::load() {
#ifndef EMSESP_STANDALONE
    if (upgrade_failed_) {
        return false;
    }
    if (!LittleFS.exists(FILE_PATH) && !(LittleFS.exists(TMP_PATH) && LittleFS.rename(TMP_PATH, FILE_PATH))) {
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
    // a cut-off file, or one from a build with other ring sizes, can't be read at our offsets
    const size_t want = HEADER_SIZE + (size_t)(N_DAYS + N_MONTHS) * sizeof(uint32_t) * (1 + header_.n_counters);
    if (header_.magic == FILE_MAGIC && (f.size() != want || header_.day_count > N_DAYS || header_.month_count > N_MONTHS)) {
        f.close();
        eh_log().warning("Energy history file has the wrong size, recreating");
        LittleFS.remove(FILE_PATH);
        return false;
    }
    if (header_.magic == FILE_MAGIC && header_.version == FILE_VER && header_.n_counters && header_.n_counters < N_COUNTERS) {
        if (migrate_file(f, header_)) {
            return load();
        }
        f.close();
        upgrade_failed_ = true;
        eh_log().warning("Energy history file upgrade failed with %u KB free, %s, history paused until restart",
                         (unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024),
                         LittleFS.exists(FILE_PATH) ? "old file kept" : "upgraded copy is used after the restart");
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
        baseline_.ymd        = ymd_of(baseline_.ymd);
        header_.has_baseline = 1;
    }
    f.close();
    return true;
#else
    return false; // always start empty in RAM for standalone
#endif
}

bool EnergyHistory::create_file() {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "w");
    if (!f) {
        return false;
    }
    Sample zero{};
    bool   ok = f.write((uint8_t *)&header_, HEADER_SIZE) == HEADER_SIZE;
    for (uint16_t i = 0; ok && i < N_DAYS + N_MONTHS; i++) {
        ok = f.write((uint8_t *)&zero, SAMPLE_SIZE) == SAMPLE_SIZE;
    }
    f.close();
    if (!ok) {
        // filesystem full: don't leave a cut-off file behind
        LittleFS.remove(FILE_PATH);
        eh_log().warning("Energy history file not created, %u KB free", (unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024));
        return false;
    }
    eh_log().info("Energy history file created (%u bytes)", (unsigned)(HEADER_SIZE + (N_DAYS + N_MONTHS) * SAMPLE_SIZE));
#else
    memset(day_ring_, 0, sizeof(day_ring_));
    memset(month_ring_, 0, sizeof(month_ring_));
    eh_log().info("Energy history using RAM rings (standalone)");
#endif
    loaded_ = true;
    return true;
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
            // a heat pump boiler registers nrgheat/nrg and meterheat/meter as heat supplied and electricity, not burner energy
            if (i >= NRG_HEAT && i <= METER_DHW && (emsdevice->flags() & EMSdevice::EMS_DEVICE_FLAG_HEATPUMP)) {
                continue;
            }
            if (emsdevice->get_value_centi_kwh(src.short_name, src.tag, centi)) {
                out.c[i] = centi;
                any      = true;
                got      = true;
                break;
            }
        }
        if (got || i >= GAS_HEAT) {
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
    if (upgrade_failed_) {
        return;
    }
    Sample         now{};
    const Sample * fallback = header_.has_baseline ? &baseline_ : nullptr;
    if (!read_counters(now, fallback)) {
        if (!idle_logged_ && uuid::get_uptime_sec() >= IDLE_LOG_SEC) {
            idle_logged_ = true;
            eh_log().notice("No energy counters found, history idle");
        }
        return;
    }

    // never call start() from here - if the history file can't be created,
    // start() would call take_snapshot() again and overflow the stack
    if (!loaded_ && !create_file()) {
        if (!create_logged_) {
            create_logged_ = true;
            eh_log().warning("Could not create energy history file");
        }
        return;
    }

    if (!from_midnight || header_.has_baseline == 0) {
        // baseline only (first run or forced) - no day bar
        baseline_            = now;
        baseline_.ymd        = ymd_today(); // "since" date for the Today bar
        header_.has_baseline = 1;
        // also park baseline as the "current" end so a forced snapshot after install is consistent
        if (!from_midnight) {
            // the first baseline goes into the day ring as the end of yesterday, so Today survives
            // a restart before the first midnight and the running month has a start
            if (header_.day_count == 0) {
                store_day(now, ymd_yesterday());
            }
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
    if (!store_day(end_of_day, completed)) {
        return;
    }
    Sample stored = end_of_day;
    stored.ymd    = completed;
    maybe_rollup_month(completed, stored);
    eh_log().info("Energy history day %u stored (%u days kept)", completed, header_.day_count);
}

// write a sample as the end of day ymd into the next day slot
bool EnergyHistory::store_day(const Sample & s, uint32_t ymd) {
    Sample stored = s;
    stored.ymd    = ymd;
    if (!write_day(header_.day_head, stored)) {
        eh_log().warning("Energy history day write failed");
        return false;
    }
    header_.day_head = (header_.day_head + 1) % N_DAYS;
    if (header_.day_count < N_DAYS) {
        header_.day_count++;
    }
    header_.last_ymd = ymd;
    return true;
}

void EnergyHistory::maybe_rollup_month(uint32_t completed_ymd, const Sample & end_of_day) {
    const uint32_t completed_ym = completed_ymd / 100u;
    const uint32_t today_ym     = ym_today();
    if (header_.last_ym == 0) {
        header_.last_ym = completed_ym; // no return: a history started on the last day of a month still closes it
    }
    // roll up on the night of the 1st (today's month ≠ the day that just ended),
    // not on the 2nd - otherwise each month runs 2nd–1st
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

int EnergyHistory::ymd_day_diff(uint32_t a, uint32_t b) {
    if (!a || !b) {
        return -1;
    }
    // noon and rounded, so a DST change (23 h or 25 h day) still counts as a whole day
    tm ta{};
    tm tb{};
    ta.tm_year      = static_cast<int>(a / 10000u) - 1900;
    ta.tm_mon       = static_cast<int>((a / 100u) % 100u) - 1;
    ta.tm_mday      = static_cast<int>(a % 100u);
    ta.tm_hour      = 12;
    ta.tm_isdst     = -1;
    tb.tm_year      = static_cast<int>(b / 10000u) - 1900;
    tb.tm_mon       = static_cast<int>((b / 100u) % 100u) - 1;
    tb.tm_mday      = static_cast<int>(b % 100u);
    tb.tm_hour      = 12;
    tb.tm_isdst     = -1;
    const time_t ea = mktime(&ta);
    const time_t eb = mktime(&tb);
    if (ea == static_cast<time_t>(-1) || eb == static_cast<time_t>(-1)) {
        return -1;
    }
    return static_cast<int>((eb - ea + 43200) / 86400);
}

// a month bar is complete when the previous sample is the last day of the month before cur's month
bool EnergyHistory::month_gap(uint32_t prev, uint32_t cur) {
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

void EnergyHistory::emit_delta_point(JsonObject pt, const Sample & prev, const Sample & cur, int index, bool daily, const uint32_t * minus) {
    const uint32_t cur_ymd  = ymd_of(cur.ymd);
    const uint32_t prev_ymd = ymd_of(prev.ymd);
    pt["i"]                 = index;
    if (cur_ymd) {
        pt["d"] = cur_ymd;
    }
    if (prev_ymd) {
        pt["p"] = prev_ymd; // previous sample's date - UI can spot multi-day gaps
    }
    const int span = ymd_day_diff(prev_ymd, cur_ymd);
    if (!daily && prev_ymd && prev_ymd / 100u == cur_ymd / 100u) {
        pt["s"] = true; // month bar starts mid-month, where the history begins
    } else if (daily ? span > 1 : month_gap(prev_ymd, cur_ymd)) {
        pt["g"] = true; // bar covers more than one calendar day / month
    }
    if (cur.ymd & EXCLUDED) {
        pt["x"]        = true; // hidden by the user: no values, but kept so it can be shown again
        JsonArray vals = pt["v"].to<JsonArray>();
        for (uint8_t i = 0; i < N_COUNTERS; i++) {
            vals.add(0);
        }
        return;
    }
    emit_values(pt, prev, cur, span > 0 ? span : (daily ? 1 : 31), minus);
}

void EnergyHistory::emit_values(JsonObject pt, const Sample & older, const Sample & newer, int span_days, const uint32_t * minus) {
    JsonArray vals = pt["v"].to<JsonArray>();
    uint32_t  cons = 0;
    uint32_t  supp = 0;
    for (uint8_t i = 0; i < N_COUNTERS; i++) {
        uint32_t d = delta_centi(newer.c[i], older.c[i]);
        if (minus) {
            d = d > minus[i] ? d - minus[i] : 0;
        }
        // nrgheat / nrg are calculated and can be set by the user: a jump above nominal power
        // running for the whole period is a reset, not energy
        if ((i == NRG_HEAT || i == NRG_DHW) && nrg_day_cap_ && d > nrg_day_cap_ * (uint32_t)(span_days > 1 ? span_days : 1)) {
            d = 0;
        }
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

void EnergyHistory::collect_excluded(std::vector<Excluded> & out) {
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r");
    if (!f) {
        return;
    }
#endif
    Sample prev{};
    Sample cur{};
    for (uint16_t n = 0; n < header_.day_count; n++) {
        const uint16_t idx = (header_.day_head + N_DAYS - header_.day_count + n) % N_DAYS;
#ifndef EMSESP_STANDALONE
        f.seek(DAY_OFF + idx * SAMPLE_SIZE);
        if (f.read((uint8_t *)&cur, SAMPLE_SIZE) != SAMPLE_SIZE) {
            break;
        }
#else
        cur = day_ring_[idx];
#endif
        if (n > 0 && (cur.ymd & EXCLUDED)) {
            Excluded e;
            e.ymd = ymd_of(cur.ymd);
            for (uint8_t i = 0; i < N_COUNTERS; i++) {
                e.d[i] = delta_centi(cur.c[i], prev.c[i]);
            }
            out.push_back(e);
        }
        prev = cur;
    }
#ifndef EMSESP_STANDALONE
    f.close();
#endif
}

// hide a day from the history (or show it again): flips the EXCLUDED bit, the counters stay
bool EnergyHistory::toggle_exclude(uint32_t ymd, JsonObject output) {
    for (uint16_t n = 0; loaded_ && ymd && n < header_.day_count; n++) {
        const uint16_t idx = (header_.day_head + N_DAYS - header_.day_count + n) % N_DAYS;
        Sample         s{};
        if (!read_day(idx, s) || ymd_of(s.ymd) != ymd) {
            continue;
        }
        s.ymd ^= EXCLUDED;
        if (!write_day(idx, s)) {
            break;
        }
        output["ymd"]      = ymd;
        output["excluded"] = (s.ymd & EXCLUDED) != 0;
        return true;
    }
    output["message"] = "day not found";
    return false;
}

#if defined(EMSESP_TEST)
void EnergyHistory::test_set(const Sample * days, uint16_t n_days, const Sample * months, uint16_t n_months) {
    memset(&header_, 0, sizeof(header_));
    header_.magic      = FILE_MAGIC;
    header_.version    = FILE_VER;
    header_.n_counters = N_COUNTERS;
    if (!create_file()) {
        return;
    }
    for (uint16_t i = 0; i < n_days && i < N_DAYS; i++) {
        write_day(i, days[i]);
    }
    for (uint16_t i = 0; i < n_months && i < N_MONTHS; i++) {
        write_month(i, months[i]);
    }
    header_.day_count    = n_days < N_DAYS ? n_days : N_DAYS;
    header_.day_head     = header_.day_count % N_DAYS;
    header_.month_count  = n_months < N_MONTHS ? n_months : N_MONTHS;
    header_.month_head   = header_.month_count % N_MONTHS;
    header_.has_baseline = n_days > 0;
    if (n_days) {
        baseline_     = days[header_.day_count - 1];
        baseline_.ymd = ymd_of(baseline_.ymd);
    }
    save_header();
}
#endif

bool EnergyHistory::command(const char * value, const int8_t, JsonObject output) {
    if (value && !strncmp(value, "exclude", 7)) {
        if (!Command::caller_is_admin()) {
            output["message"] = "admin only";
            return false;
        }
        return toggle_exclude(strtoul(value + 7, nullptr, 10), output);
    }
    if (value && !strcmp(value, "reset")) {
        // reading history is open; wiping it needs admin (MQTT/API)
        if (!Command::caller_is_admin()) {
            output["message"] = "admin only";
            return false;
        }
#ifndef EMSESP_STANDALONE
        LittleFS.remove(FILE_PATH);
        LittleFS.remove(TMP_PATH);
#else
        memset(day_ring_, 0, sizeof(day_ring_));
        memset(month_ring_, 0, sizeof(month_ring_));
#endif
        loaded_         = false;
        upgrade_failed_ = false;
        memset(&header_, 0, sizeof(header_));
        memset(&baseline_, 0, sizeof(baseline_));
        start();
        output["result"] = "reset";
        return true;
    }
#if defined(EMSESP_TEST)
    // test/standalone only - a forced snapshot mid-day inserts a half-day bar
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
    // slots with data in the latest sample, so the UI can pick heat pump and/or gas views
    JsonArray present = output["present"].to<JsonArray>();
    for (uint8_t i = 0; header_.has_baseline && i < N_COUNTERS; i++) {
        if (baseline_.c[i] != MISSING && baseline_.c[i] > 0) {
            present.add(SLOT_ID[i]);
        }
    }
    nrg_day_cap_ = 0;
    for (const auto & emsdevice : EMSESP::emsdevices) {
        uint32_t nom_centi_kw = 0;
        if (emsdevice && emsdevice->device_type() == EMSdevice::DeviceType::BOILER
            && emsdevice->get_value_centi_kwh("nompower", DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, nom_centi_kw)) {
            nrg_day_cap_ = nom_centi_kw * 24; // kW × 24 h, in centi-kWh
            break;
        }
    }
    output["period"] = p;
    output["unit"]   = "kWh";
    output["days"]   = header_.day_count;
    output["months"] = header_.month_count;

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
        emit_values(pt, baseline_, now, span);
    };

    if (!strcmp(p, "month")) {
        // month samples are cumulative, so days the user excluded are subtracted from their month
        std::vector<Excluded> excluded;
        collect_excluded(excluded);
        auto emit_month = [&](const Sample & prev, const Sample & cur, int n) {
            uint32_t       minus[N_COUNTERS] = {};
            const uint32_t from              = ymd_of(prev.ymd);
            const uint32_t to                = ymd_of(cur.ymd);
            for (const auto & e : excluded) {
                if (e.ymd > from && e.ymd <= to) {
                    for (uint8_t i = 0; i < N_COUNTERS; i++) {
                        minus[i] += e.d[i];
                    }
                }
            }
            JsonObject pt = points.add<JsonObject>();
            emit_delta_point(pt, prev, cur, n, false, excluded.empty() ? nullptr : minus);
            return pt;
        };

        // oldest stored day: start of the first, partly recorded month, and of the running month until a month closes
        Sample first{};
        bool   have_first = header_.day_count > 0 && read_day((header_.day_head + N_DAYS - header_.day_count) % N_DAYS, first);
        first.ymd         = ymd_of(first.ymd);
        have_first        = have_first && first.ymd;
        Sample m_first{};
        Sample m_last{};
        if (header_.month_count > 0) {
            read_month((header_.month_head + N_MONTHS - header_.month_count) % N_MONTHS, m_first);
            read_month((header_.month_head + N_MONTHS - 1) % N_MONTHS, m_last);
        }
        // the month the history started in, up to its first month sample. A history started on the 1st
        // has its first day stored as the last day of the month before, which makes this a whole month
        const uint32_t m_first_ymd = ymd_of(m_first.ymd);
        const bool     lead =
            have_first && header_.month_count > 0 && first.ymd < m_first_ymd && (first.ymd / 100u == m_first_ymd / 100u || !month_gap(first.ymd, m_first_ymd));

        // how many completed month bars (deltas) to return
        const uint16_t completed = (lead ? 1 : 0) + (header_.month_count > 1 ? header_.month_count - 1 : 0);
        uint16_t       bars      = completed;
        if (max_points > 0 && max_points < bars) {
            bars = max_points;
        }
        uint16_t skip = completed - bars; // skip oldest deltas
        if (lead) {
            if (skip == 0) {
                emit_month(first, m_first, 0);
            } else {
                skip--;
            }
        }

        if (header_.month_count > 1) {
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
                emit_month(prev, cur, n);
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
                emit_month(prev, cur, n);
            }
#endif
        }

        // running month, like Today: from the last month sample (or the start of the history) to the live counters
        const Sample * start = header_.month_count > 0 ? &m_last : (have_first ? &first : nullptr);
        Sample         now{};
        const uint32_t today = ymd_today();
        if (start && today && ymd_of(start->ymd) < today && header_.has_baseline && read_counters(now, &baseline_)) {
            now.ymd       = today;
            JsonObject pt = emit_month(*start, now, header_.month_count);
            pt["t"]       = "month";
        }
        return true;
    }

    // day period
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
