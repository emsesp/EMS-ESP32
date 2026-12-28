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

#include "energy_history.h"
#include "temp_history.h"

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
    // starts and run minutes: burner (gas), heating only, compressor (heat pump)
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "burnstarts"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "burnworkmin"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "heatstarts"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "heatworkmin"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "totalcompstarts"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""}, // comp_min (summed below)
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    // outdoor temperature slots are filled by fill_outdoor()
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, ""},
#endif
};

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
// outdoor temperature in order of preference; the damped value is smoothed, so its min/max are narrower
static const CounterSrc OUTDOOR_SRC[] = {
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "outdoortemp"},
    {EMSdevice::DeviceType::THERMOSTAT, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "dampedoutdoortemp"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "hptl2"},
};
#endif

// compressor minutes have no total counter: heating + hot water + cooling + pool
static const CounterSrc COMP_MIN_SRC[] = {
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "uptimecompheating"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DHW1, "uptimecomp"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "uptimecompcooling"},
    {EMSdevice::DeviceType::BOILER, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "uptimecomppool"},
};

// a heat pump module has no total compressor starts: heating + hot water (and no run time)
static const CounterSrc HP_STARTS_SRC[] = {
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, "heatingstarts"},
    {EMSdevice::DeviceType::HEATPUMP, DeviceValue::DeviceValueTAG::TAG_DHW1, "startshp"},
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

static const char * const SLOT_ID[EnergyHistory::N_COUNTERS] = {
    "compr_total", "boost_total", "supp_total",  "compr_heat", "boost_heat",  "supp_heat", "compr_dhw",   "boost_dhw",  "supp_dhw",
    "solar",       "cons_total",  "meter_total", "gas_heat",   "gas_dhw",     "nrg_heat",  "nrg_dhw",     "meter_heat", "meter_dhw",
    "compr_cool",  "supp_cool",   "burn_starts", "burn_min",   "heat_starts", "heat_min",  "comp_starts", "comp_min",
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    "hdd",         "t_mean",      "t_min",       "t_max",
#endif
};

static constexpr uint32_t RETRY_SEC       = 300; // look for counters again while there is no baseline
static constexpr uint32_t IDLE_LOG_SEC    = 600; // devices should be known by then
static uint32_t           last_retry_sec_ = 0;
static bool               idle_logged_    = false;
static bool               create_logged_  = false;
static bool               upgrade_failed_ = false; // keep the old file untouched until the next boot or a reset
static uint32_t           nrg_day_cap_    = 0;     // max centi-kWh per day for nrgheat/nrg (nominal power × 24 h), 0 = unknown

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
static constexpr uint32_t OUTDOOR_SEC       = 600;
static constexpr uint16_t OUTDOOR_MIN_N     = 36; // 6 h of readings, else the day stores no temperatures
static uint32_t           last_outdoor_sec_ = 0;

// today's outdoor temperature readings (0.1 °C). They survive restarts, panics and watchdog resets but not a power cycle
// or a changed RAM layout, hence the magic and checksum; readings of another day are dropped on restore
struct OutdoorDay {
    uint32_t magic;
    uint32_t ymd;
    int32_t  sum;
    uint16_t n;
    int16_t  min;
    int16_t  max;
    uint32_t check;
};

static constexpr uint32_t OUTDOOR_MAGIC = 0x4F445452; // 'ODTR'

#if defined(EMSESP_TEST)
static int16_t  test_minute_   = -1; // minute of the day for Today's degree days, -1 = the clock
static uint32_t test_today_ym_ = 0;  // month of the clock for test_rollup(), 0 = the clock
#endif

#ifndef EMSESP_STANDALONE
RTC_NOINIT_ATTR static OutdoorDay od_;
#else
static OutdoorDay od_;
#endif

static uint32_t od_checksum() {
    uint32_t c = od_.magic;
    c          = c * 31 + od_.ymd;
    c          = c * 31 + static_cast<uint32_t>(od_.sum);
    c          = c * 31 + od_.n;
    c          = c * 31 + static_cast<uint16_t>(od_.min);
    c          = c * 31 + static_cast<uint16_t>(od_.max);
    return c;
}

static void od_seal() {
    od_.magic = OUTDOOR_MAGIC;
    od_.check = od_checksum();
}

static void od_clear(uint32_t ymd) {
    od_.ymd = ymd;
    od_.sum = 0;
    od_.n   = 0;
    od_.min = 0;
    od_.max = 0;
    od_seal();
}
#endif

static uint32_t ymd_of(uint32_t ymd) {
    return ymd & ~EnergyHistory::EXCLUDED;
}

void EnergyHistory::start() {
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    // the date is checked by restore_outdoor() once the clock is set
    if (od_.magic != OUTDOOR_MAGIC || od_.check != od_checksum()) {
        od_clear(0);
    }
#endif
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
        tm     tm_buf;
        tm *   tm_ = localtime_r(&now, &tm_buf);
        if (tm_) {
            last_mday_ = tm_->tm_mday;
            close_missed_day();
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
            if (!missed_day()) {
                restore_outdoor(ymd_today()); // else yesterday's readings are kept for close_missed_day()
            }
#endif
            if (header_.has_baseline == 0) {
                take_snapshot(false);
            }
        }
    }
}

// a midnight that passed while EMS-ESP was off or restarting is closed now, so the day and on the 1st the month are stored
// Only once a device reports its counters, as read_counters() otherwise returns the old baseline and the day would show 0
bool EnergyHistory::missed_day() {
    return header_.has_baseline && header_.last_ymd && header_.last_ymd < ymd_yesterday();
}

void EnergyHistory::close_missed_day() {
    if (!missed_day()) {
        return;
    }
    Sample probe{};
    if (!read_counters(probe)) {
        return;
    }
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    restore_outdoor(ymd_yesterday()); // only yesterday's readings, not those of an older day
#endif
    take_snapshot(true);
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    restore_outdoor(ymd_today());
#endif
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
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_); // the Energy page and the history command run on other tasks

    time_t now = time(nullptr);
    tm     tm_buf;
    tm *   tm_ = localtime_r(&now, &tm_buf);
    if (!tm_) {
        return;
    }

    if (last_mday_ == 255) {
        last_mday_      = tm_->tm_mday;
        last_retry_sec_ = now_sec;
        close_missed_day();
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
        if (!missed_day()) {
            restore_outdoor(ymd_today());
        }
#endif
        if (header_.has_baseline == 0) {
            take_snapshot(false);
        }
        return;
    }

    if ((uint8_t)tm_->tm_mday != last_mday_) {
        if (day_already_stored(ymd_yesterday())) {
            last_mday_ = tm_->tm_mday;
            return;
        }
        // local date rolled over → close the previous day
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
        restore_outdoor(ymd_yesterday()); // drops readings of an older day kept for a missed day that wasn't closed yet
#endif
        take_snapshot(true);
        last_mday_ = tm_->tm_mday;
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
        od_clear(ymd_today());
#endif
        return;
    }

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    // not while the readings of a missed day wait to be stored
    if (!missed_day() && (last_outdoor_sec_ == 0 || now_sec - last_outdoor_sec_ >= OUTDOOR_SEC)) {
        last_outdoor_sec_ = now_sec;
        sample_outdoor();
    }
#endif

    // devices may not be known yet at boot, so keep looking for counters until there is a baseline
    // and to close a day missed during a restart; after the midnight check above, so it can't store the same day twice
    if (now_sec - last_retry_sec_ >= RETRY_SEC) {
        last_retry_sec_ = now_sec;
        if (header_.has_baseline == 0) {
            take_snapshot(false);
        } else {
            close_missed_day();
        }
    }
}

void EnergyHistory::widen_sample(const uint8_t * raw, uint8_t old_n, uint16_t old_ver, Sample & out) {
    const bool    no_cool = old_ver <= 3 && old_n > SUPP_COOL + 1 && old_n <= 28;
    const uint8_t keep    = no_cool ? static_cast<uint8_t>(COMP_COOL) : (old_n > N_COUNTERS ? N_COUNTERS : old_n);
    for (auto & c : out.c) {
        c = MISSING;
    }
    memcpy(&out, raw, sizeof(uint32_t) * (1 + keep));
    for (uint8_t i = keep; no_cool && i < old_n && i + 2 < N_COUNTERS; i++) {
        memcpy(&out.c[i + 2], raw + sizeof(uint32_t) * (1 + i), sizeof(uint32_t));
    }
}

#ifndef EMSESP_STANDALONE
static constexpr const char * TMP_PATH = "/energy_history.tmp";

// rewrite a file from an older build in the current layout, with the new slots set to MISSING so its history is kept
static bool migrate_file(File & in, EnergyHistory::Header h) {
    const uint8_t  old_n    = h.n_counters;
    const uint16_t old_ver  = h.version;
    const size_t   old_size = sizeof(uint32_t) * (1 + old_n);
    File           out      = LittleFS.open(TMP_PATH, "w");
    if (!out) {
        return false;
    }
    h.version    = EnergyHistory::FILE_VER;
    h.n_counters = EnergyHistory::N_COUNTERS;
    bool ok      = out.write((const uint8_t *)&h, HEADER_SIZE) == HEADER_SIZE;
    in.seek(HEADER_SIZE);
    for (uint16_t i = 0; ok && i < EnergyHistory::N_DAYS + EnergyHistory::N_MONTHS; i++) {
        uint8_t               raw[SAMPLE_SIZE];
        EnergyHistory::Sample s;
        ok = in.read(raw, old_size) == old_size;
        EnergyHistory::widen_sample(raw, old_n, old_ver, s);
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
    eh_log().info("Energy history file upgraded from v%u with %u counters to v%u with %u", old_ver, old_n, EnergyHistory::FILE_VER, EnergyHistory::N_COUNTERS);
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
    const bool upgrade = header_.version == 3 || (header_.version == FILE_VER && header_.n_counters < N_COUNTERS);
    if (header_.magic == FILE_MAGIC && upgrade && header_.n_counters && header_.n_counters <= N_COUNTERS) {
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

// sum of counters on the first device of the sources' type that reports any of them
static bool sum_counters(const CounterSrc * srcs, size_t n, uint32_t & total) {
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (!emsdevice || emsdevice->device_type() != srcs[0].device_type) {
            continue;
        }
        uint32_t sum = 0;
        bool     got = false;
        for (size_t k = 0; k < n; k++) {
            uint32_t v = 0;
            if (emsdevice->get_value_centi_kwh(srcs[k].short_name, srcs[k].tag, v)) {
                sum += v;
                got = true;
            }
        }
        if (got) {
            total = sum;
            return true;
        }
    }
    return false;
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
    for (uint8_t i = 0; i < HDD; i++) {
        if (i == COMP_MIN) {
            if (sum_counters(COMP_MIN_SRC, sizeof(COMP_MIN_SRC) / sizeof(COMP_MIN_SRC[0]), out.c[i])) {
                any = true;
            }
            continue;
        }
        const CounterSrc & src   = SOURCES[i];
        uint32_t           centi = 0;
        bool               got   = false;
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (!emsdevice || emsdevice->device_type() != src.device_type) {
                continue;
            }
            // a heat pump boiler registers nrgheat/nrg and meterheat/meter as heat supplied and electricity, not burner energy,
            // and has no burner, so its burner starts and minutes are skipped too
            const bool burner_slot = (i >= NRG_HEAT && i <= METER_DHW) || (i >= BURN_STARTS && i <= HEAT_MIN);
            if (burner_slot && (emsdevice->flags() & EMSdevice::EMS_DEVICE_FLAG_HEATPUMP)) {
                continue;
            }
            if (emsdevice->get_value_centi_kwh(src.short_name, src.tag, centi)) {
                out.c[i] = centi;
                any      = true;
                got      = true;
                break;
            }
        }
        if (!got && i == COMP_STARTS && sum_counters(HP_STARTS_SRC, sizeof(HP_STARTS_SRC) / sizeof(HP_STARTS_SRC[0]), out.c[i])) {
            any = true;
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

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
void EnergyHistory::sample_outdoor() {
    for (const auto & src : OUTDOOR_SRC) {
        for (const auto & emsdevice : EMSESP::emsdevices) {
            int16_t deci = 0;
            if (emsdevice && emsdevice->device_type() == src.device_type && emsdevice->get_value_deci(src.short_name, src.tag, deci) && deci >= -500
                && deci <= 600) {
                add_outdoor(deci);
                return;
            }
        }
    }
}

void EnergyHistory::add_outdoor(int16_t deci) {
    if (od_.n == 0) {
        od_.ymd = ymd_today();
        od_.sum = 0;
        od_.min = deci;
        od_.max = deci;
    } else if (od_.n == UINT16_MAX) {
        return;
    }
    od_.sum += deci;
    od_.n++;
    od_.min = deci < od_.min ? deci : od_.min;
    od_.max = deci > od_.max ? deci : od_.max;
    od_seal();
}

bool EnergyHistory::restore_outdoor(uint32_t ymd) {
    if (od_.magic == OUTDOOR_MAGIC && od_.check == od_checksum() && od_.ymd == ymd) {
        return true;
    }
    od_clear(ymd);
    return false;
}

uint16_t EnergyHistory::outdoor_count() {
    return od_.n;
}

// degree days continue from prev; the temperatures are today's own, MISSING without readings
// (or, when closing the day, with too few of them to stand for the whole day)
void EnergyHistory::fill_outdoor(Sample & s, const Sample * prev, bool day_end) {
    const uint32_t prev_hdd = (prev && prev->c[HDD] != MISSING) ? prev->c[HDD] : 0;
    s.c[HDD]                = prev_hdd;
    s.c[T_MEAN]             = MISSING;
    s.c[T_MIN]              = MISSING;
    s.c[T_MAX]              = MISSING;
    if (od_.n == 0 || (day_end && od_.n < OUTDOOR_MIN_N)) {
        return;
    }
    const int16_t mean = (int16_t)lround((double)od_.sum / od_.n);
    uint32_t      hdd  = mean < HDD_BASE ? (uint32_t)(HDD_BASE - mean) * 10 : 0; // 0.1 K → 0.01 K·day
    if (!day_end) {
        // the part of the day so far
        int minute = -1;
#if defined(EMSESP_TEST)
        minute = test_minute_;
#endif
        if (minute < 0) {
            time_t now = time(nullptr);
            tm     tm_buf;
            tm *   tm_ = localtime_r(&now, &tm_buf);
            minute     = tm_ ? tm_->tm_hour * 60 + tm_->tm_min : 0;
        }
        hdd = hdd * (uint32_t)minute / 1440;
    }
    s.c[HDD]    = prev_hdd + hdd;
    s.c[T_MEAN] = TEMP_ZERO + mean;
    s.c[T_MIN]  = TEMP_ZERO + od_.min;
    s.c[T_MAX]  = TEMP_ZERO + od_.max;
}

#if defined(EMSESP_TEST)
void EnergyHistory::test_break_outdoor() {
    od_.check ^= 1;
}

void EnergyHistory::test_set_minute(int16_t minute) {
    test_minute_ = minute;
}
#endif

bool EnergyHistory::month_temps(uint32_t ym, Sample & out, int32_t extra_sum, uint16_t extra_n, int16_t extra_min, int16_t extra_max) {
    int32_t  sum = extra_sum;
    uint16_t n   = extra_n;
    int32_t  lo  = extra_n ? extra_min : INT32_MAX;
    int32_t  hi  = extra_n ? extra_max : INT32_MIN;
#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r");
#endif
    for (uint16_t k = 1; k <= header_.day_count; k++) {
        const uint16_t idx = (header_.day_head + N_DAYS - k) % N_DAYS;
        Sample         s;
#ifndef EMSESP_STANDALONE
        if (!f || !f.seek(DAY_OFF + idx * SAMPLE_SIZE) || f.read((uint8_t *)&s, SAMPLE_SIZE) != SAMPLE_SIZE) {
            break;
        }
#else
        s = day_ring_[idx];
#endif
        const uint32_t s_ym = ymd_of(s.ymd) / 100u;
        if (s_ym < ym) {
            break; // newest first, so the rest is older
        }
        if (s_ym != ym || s.c[T_MEAN] == MISSING) {
            continue;
        }
        sum += (int32_t)s.c[T_MEAN] - (int32_t)TEMP_ZERO;
        n++;
        lo = std::min(lo, (int32_t)s.c[T_MIN] - (int32_t)TEMP_ZERO);
        hi = std::max(hi, (int32_t)s.c[T_MAX] - (int32_t)TEMP_ZERO);
    }
#ifndef EMSESP_STANDALONE
    if (f) {
        f.close();
    }
#endif
    out.c[T_MEAN] = MISSING;
    out.c[T_MIN]  = MISSING;
    out.c[T_MAX]  = MISSING;
    if (n == 0) {
        return false;
    }
    out.c[T_MEAN] = (uint32_t)((int32_t)TEMP_ZERO + (int32_t)lround((double)sum / n));
    out.c[T_MIN]  = (uint32_t)((int32_t)TEMP_ZERO + lo);
    out.c[T_MAX]  = (uint32_t)((int32_t)TEMP_ZERO + hi);
    return true;
}
#endif

bool EnergyHistory::clock_ok() {
    time_t now = time(nullptr);
    tm     tm_buf;
    tm *   tm_ = localtime_r(&now, &tm_buf);
    return tm_ && tm_->tm_year >= (2020 - 1900);
}

uint32_t EnergyHistory::ymd_today() {
    time_t now = time(nullptr);
    tm     tm_buf;
    tm *   tm_ = localtime_r(&now, &tm_buf);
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
#if defined(EMSESP_TEST)
    if (test_today_ym_) {
        return test_today_ym_;
    }
#endif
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

#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    // at midnight the day's outdoor temperatures and degree days close the day; a baseline has none of its own
    if (from_midnight) {
        fill_outdoor(now, fallback, true);
    } else {
        now.c[HDD]    = (fallback && fallback->c[HDD] != MISSING) ? fallback->c[HDD] : 0;
        now.c[T_MEAN] = MISSING;
        now.c[T_MIN]  = MISSING;
        now.c[T_MAX]  = MISSING;
    }
#endif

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
    eh_log().info("Energy history day %u stored (%u days kept)", static_cast<unsigned int>(completed), header_.day_count);
}

// a clock stepped back over midnight (a fast clock corrected, a new time zone) would store a day again.
// Days dated after yesterday were stored by a clock that was ahead, they go: the counters are running
// totals, so the next day close covers their use
bool EnergyHistory::day_already_stored(uint32_t yesterday) {
    if (!yesterday) {
        return false;
    }
    // a clock far behind (a thermostat that lost its time) must not wipe the history: nothing is stored until it is right
    if (header_.last_ymd && ymd_day_diff(yesterday, header_.last_ymd) > 62) {
        eh_log().warning("Energy history: day %u not stored, days up to %u are already stored. Check the clock",
                         static_cast<unsigned int>(yesterday),
                         static_cast<unsigned int>(header_.last_ymd));
        return true;
    }
    const uint16_t had = header_.day_count;
    Sample         d{};
    while (header_.day_count > 0 && read_day((header_.day_head + N_DAYS - 1) % N_DAYS, d) && ymd_of(d.ymd) > yesterday) {
        header_.day_head = (header_.day_head + N_DAYS - 1) % N_DAYS;
        header_.day_count--;
    }
    if (header_.day_count != had) {
        header_.last_ymd = header_.day_count && read_day((header_.day_head + N_DAYS - 1) % N_DAYS, d) ? ymd_of(d.ymd) : 0;
        eh_log().warning("Energy history: %u days dated after %u dropped, the clock was ahead", had - header_.day_count, static_cast<unsigned int>(yesterday));
        save_header();
    }
    return header_.last_ymd == yesterday;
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

bool EnergyHistory::maybe_rollup_month(uint32_t completed_ymd, const Sample & end_of_day) {
    const uint32_t completed_ym = completed_ymd / 100u;
    const uint32_t today_ym     = ym_today();
    if (header_.last_ym == 0) {
        header_.last_ym = completed_ym; // no return: a history started on the last day of a month still closes it
    }
    if (header_.last_ym > today_ym) {
        header_.last_ym     = completed_ym; // set by a clock that was ahead, it must not hold back the next months
        header_.reopened_ym = completed_ym;
    }
    // roll up on the night of the 1st (today's month ≠ the day that just ended), not on the 2nd - otherwise each month runs 2nd–1st
    // A restart in the middle of the month after its 1st was missed closes the month still open (last_ym).
    // The sample is dated the day its counters were read, so a month closed late shows as a gap
    Sample stored = end_of_day;
    stored.ymd    = completed_ymd;
    uint32_t close_ym;
    if (completed_ym < today_ym) {
        close_ym = completed_ym;
    } else if (header_.last_ym < today_ym) {
        close_ym = header_.last_ym;
    } else {
        return false;
    }
    // local midnight crossed into a new month: store end-of-previous-month cumulative, with the month's outdoor temperatures
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    month_temps(close_ym, stored);
#endif
    // a month already closed by a clock that was ahead is replaced, not stored twice. Only that one: a clock set back
    // by years or a month closed late after an outage leave the stored months alone
    uint16_t       slot   = header_.month_head;
    const uint16_t newest = (header_.month_head + N_MONTHS - 1) % N_MONTHS;
    Sample         last{};
    const uint32_t next_ym = close_ym % 100u == 12 ? close_ym + 89 : close_ym + 1; // the early close is dated in the month after
    const bool     replace = header_.reopened_ym == close_ym && header_.month_count > 0 && read_month(newest, last)
                             && (ymd_of(last.ymd) / 100u == close_ym || ymd_of(last.ymd) / 100u == next_ym);
    header_.reopened_ym    = 0;
    if (replace) {
        slot = newest;
    }
    if (!write_month(slot, stored)) {
        return false;
    }
    if (!replace) {
        header_.month_head = (header_.month_head + 1) % N_MONTHS;
        if (header_.month_count < N_MONTHS) {
            header_.month_count++;
        }
    }
    header_.last_ym = today_ym;
    return true;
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

    auto diff = [&](uint8_t i) -> uint32_t {
        if (newer.c[i] == MISSING || older.c[i] == MISSING) {
            return 0;
        }
        const uint32_t d = delta_centi(newer.c[i], older.c[i]);
        return minus ? (d > minus[i] ? d - minus[i] : 0) : d;
    };
    // some heat pumps (Nefit EnviLine) report only the booster's heat as the total, then it is less than one of its parts
    auto       part      = [&](uint8_t i) { return newer.c[i] == MISSING ? 0 : newer.c[i]; };
    const bool sum_parts = newer.c[SUPP_TOTAL] < std::max(part(SUPP_HEAT), part(SUPP_DHW));

    for (uint8_t i = 0; i < N_COUNTERS; i++) {
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
        if (i >= T_MEAN) {
            // the period's own outdoor temperature, not a difference
            if (newer.c[i] == MISSING) {
                vals.add(nullptr);
            } else {
                vals.add(((int32_t)newer.c[i] - (int32_t)TEMP_ZERO) / 10.0);
            }
            continue;
        }
#endif
        // not recorded at one end (e.g. a counter added by a newer build): no value, not 0,
        // so the UI can tell a day without data from a day without use
        if (newer.c[i] == MISSING || older.c[i] == MISSING) {
            vals.add(nullptr);
            continue;
        }
        uint32_t d = diff(i);
        if (i == SUPP_TOTAL && sum_parts) {
            d = diff(SUPP_HEAT) + diff(SUPP_DHW) + diff(SUPP_COOL);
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

// one pass over the stored days for the month bars: the days the user excluded, and the day each starts and run time counter was added
void EnergyHistory::scan_days(std::vector<Excluded> & excluded, FirstSeen (&seen)[N_SEEN]) {
    for (auto & s : seen) {
        s = {0, MISSING};
    }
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
        // only a step from missing to present: the oldest stored day may have had the counter for long
        for (uint8_t i = 0; n > 0 && i < N_SEEN; i++) {
            const uint8_t k = BURN_STARTS + i;
            if (seen[i].c == MISSING && prev.c[k] == MISSING && cur.c[k] != MISSING) {
                seen[i] = {ymd_of(cur.ymd), cur.c[k]};
            }
        }
        if (n > 0 && (cur.ymd & EXCLUDED)) {
            Excluded e;
            e.ymd = ymd_of(cur.ymd);
            for (uint8_t i = 0; i < N_COUNTERS; i++) {
                e.d[i] = delta_centi(cur.c[i], prev.c[i]);
            }
            excluded.push_back(e);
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

bool EnergyHistory::test_day_stored(uint32_t yesterday, uint16_t * day_count) {
    const bool stored = day_already_stored(yesterday);
    *day_count        = header_.day_count;
    return stored;
}

uint32_t EnergyHistory::test_rollup(uint32_t completed_ymd, uint32_t last_ym, const Sample & end_of_day, uint16_t * month_count, uint32_t today_ym) {
    header_.last_ym    = last_ym;
    test_today_ym_     = today_ym;
    const bool written = maybe_rollup_month(completed_ymd, end_of_day);
    test_today_ym_     = 0;
    if (month_count) {
        *month_count = header_.month_count;
    }
    Sample m{};
    if (!written || !read_month((header_.month_head + N_MONTHS - 1) % N_MONTHS, m)) {
        return 0;
    }
    return ymd_of(m.ymd);
}
#endif

bool EnergyHistory::command(const char * value, const int8_t, JsonObject output) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_); // the web task, loop() writes the header and reads the devices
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
        TempHistory::reset();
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

// Heat for heating and outdoor mean of each stored day that says something about the house, for the Heat Loss card.
// Two plain lists, because a year of full points doesn't fit in the heap of a board without PSRAM.
void EnergyHistory::heat_days(JsonObject output) {
    output["period"] = "heat";
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
    JsonArray sources = output["sources"].to<JsonArray>();
    JsonArray heat    = output["heat"].to<JsonArray>();
    JsonArray temp    = output["t_mean"].to<JsonArray>();
    if (!header_.has_baseline || header_.day_count < 3) {
        return;
    }
    auto used = [](uint8_t i) { return baseline_.c[i] != MISSING && baseline_.c[i] > 0; };

    // the heat pump and the burner of a hybrid add up
    uint8_t slots[2];
    uint8_t n_slots = 0;
    if (used(SUPP_HEAT)) {
        slots[n_slots++] = SUPP_HEAT;
    }
    for (const uint8_t i : {GAS_HEAT, NRG_HEAT, METER_HEAT}) {
        if (used(i)) {
            slots[n_slots++] = i;
            break;
        }
    }
    if (!n_slots) {
        return;
    }
    for (uint8_t i = 0; i < n_slots; i++) {
        sources.add(SLOT_ID[slots[i]]);
    }

#ifndef EMSESP_STANDALONE
    File f = LittleFS.open(FILE_PATH, "r");
    if (!f) {
        return;
    }
    auto read = [&](uint16_t index, Sample & s) {
        f.seek(DAY_OFF + index * SAMPLE_SIZE);
        return f.read((uint8_t *)&s, SAMPLE_SIZE) == SAMPLE_SIZE;
    };
#else
    auto read = [](uint16_t index, Sample & s) { return read_day(index, s); };
#endif
    Sample   prev{}, cur{};
    bool     have_prev = false;
    uint16_t index     = (header_.day_head + N_DAYS - header_.day_count) % N_DAYS;
    // the first bar can cover only a part of its day
    for (uint16_t n = 1; n < header_.day_count; n++) {
        index = (index + 1) % N_DAYS;
        if (!read(index, cur)) {
            have_prev = false;
            continue;
        }
        bool     ok    = have_prev && !(cur.ymd & EXCLUDED) && cur.c[T_MEAN] != MISSING && ymd_day_diff(ymd_of(prev.ymd), cur.ymd) == 1;
        uint32_t centi = 0;
        for (uint8_t i = 0; ok && i < n_slots; i++) {
            const uint8_t s  = slots[i];
            ok               = prev.c[s] != MISSING && cur.c[s] != MISSING;
            const uint32_t d = ok ? delta_centi(cur.c[s], prev.c[s]) : 0;
            if (s == NRG_HEAT && nrg_day_cap_ && d > nrg_day_cap_) {
                ok = false; // set by the user, see emit_values()
            }
            centi += d;
        }
        for (const uint8_t s : {COMP_COOL, SUPP_COOL}) {
            if (prev.c[s] != MISSING && cur.c[s] != MISSING && cur.c[s] != prev.c[s]) {
                ok = false; // cooled that day
            }
        }
        if (ok) {
            heat.add(centi_to_kwh(centi));
            temp.add(((int32_t)cur.c[T_MEAN] - (int32_t)TEMP_ZERO) / 10.0);
        }
        prev      = cur;
        have_prev = true;
    }
#ifndef EMSESP_STANDALONE
    f.close();
#endif
#endif
}

bool EnergyHistory::toJson(JsonObject output, const char * period, uint16_t max_points) {
    if (!loaded_ && !load()) {
        output["days"]   = 0;
        output["months"] = 0;
        output["period"] = period ? period : "day";
        return true;
    }

    const char * p = period && *period ? period : "day";
    nrg_day_cap_   = 0;
    for (const auto & emsdevice : EMSESP::emsdevices) {
        uint32_t nom_centi_kw = 0;
        if (emsdevice && emsdevice->device_type() == EMSdevice::DeviceType::BOILER
            && emsdevice->get_value_centi_kwh("nompower", DeviceValue::DeviceValueTAG::TAG_DEVICE_DATA, nom_centi_kw)) {
            nrg_day_cap_ = nom_centi_kw * 24; // kW × 24 h, in centi-kWh
            break;
        }
    }
    if (!strcmp(p, "heat")) {
        heat_days(output);
        return true;
    }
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
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
        fill_outdoor(now, &baseline_, false);
#endif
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
        FirstSeen             seen[N_SEEN];
        scan_days(excluded, seen);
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
            // starts and run time added by an update in this month count from the first day that has them. Only those:
            // the energy and degree days of a bar must cover the same days
            // shortcut: needs that day and the one before in the day ring, so such a bar is empty again after N_DAYS
            Sample   start     = prev;
            uint32_t start_ymd = 0;
            for (uint8_t i = 0; i < N_SEEN; i++) {
                if (prev.c[BURN_STARTS + i] == MISSING && seen[i].ymd > from && seen[i].ymd < to) {
                    start.c[BURN_STARTS + i] = seen[i].c;
                    start_ymd                = std::max(start_ymd, seen[i].ymd);
                }
            }
            JsonObject pt = points.add<JsonObject>();
            emit_delta_point(pt, start, cur, n, false, excluded.empty() ? nullptr : minus);
            if (start_ymd) {
                pt["c"] = start_ymd;
            }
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
#ifdef EMSESP_ENERGY_HISTORY_OUTDOOR
            fill_outdoor(now, &baseline_, false);
            // today counts as one day of the month, with its mean so far
            const int32_t today_mean = od_.n ? (int32_t)lround((double)od_.sum / od_.n) : 0;
            month_temps(today / 100u, now, today_mean, od_.n ? 1 : 0, od_.min, od_.max);
#endif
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
