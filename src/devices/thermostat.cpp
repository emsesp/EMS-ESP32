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

#include "thermostat.h"

#include <ctime>

namespace emsesp {

REGISTER_FACTORY(Thermostat, EMSdevice::DeviceType::THERMOSTAT);

uuid::log::Logger Thermostat::logger_{F_(thermostat), uuid::log::Facility::CONSOLE};

Thermostat::Thermostat(uint8_t device_type, uint8_t device_id, uint8_t product_id, const char * version, const char * name, uint8_t flags, uint8_t brand)
    : EMSdevice(device_type, device_id, product_id, version, name, flags, brand) {
    // pre-size containers; max in-code counts are ~78 telegrams / ~332 values
    // but real per-instance counts after flag-discriminated branches are
    // ~40-60 telegrams / ~150-220 values. Reserve generously to avoid realloc.
    reserve_telegram_functions(96);
    reserve_device_values(256);

    // RF remote sensor seen at 0x40, maybe this is also for different hc with id 0x40 - 0x47? emsesp.cpp maps only 0x40
    if (device_id >= 0x40 && device_id <= 0x47) {
        register_telegram_type(0x0435, "RFTemp", false, MAKE_PF_CB(process_RemoteTemp));
        register_device_values();
        return;
    }

    // remote thermostats with humidity: RC100H remote, each thermostat is for one hc
    if (device_id >= 0x38 && device_id <= 0x3F) {
        register_telegram_type(0x042B + device_id - 0x38, "RemoteTemp", false, MAKE_PF_CB(process_RemoteTemp));
        if (product_id != Roomctrl::RC200) {
            register_telegram_type(0x047B + device_id - 0x38, "RemoteHumidity", false, MAKE_PF_CB(process_RemoteHumidity));
            register_telegram_type(0x0273 + device_id - 0x38, "RemoteCorrection", true, MAKE_PF_CB(process_RemoteCorrection), 1);
            register_telegram_type(0x0A6A + device_id - 0x38, "RemoteBattery", true, MAKE_PF_CB(process_RemoteBattery), 2);
            // maybe fixed type for these telegrams?
            // register_telegram_type(0x0273, "RemoteCorrection", true, MAKE_PF_CB(process_RemoteCorrection), 1);
            // register_telegram_type(0x0A6B, "RemoteBattery", true, MAKE_PF_CB(process_RemoteBattery), 2);
        }

        register_device_values(); // register device values for common values (not heating circuit)
        return;                   // no values to add
    }

    // common telegram handlers
    register_telegram_type(EMS_TYPE_RCOutdoorTemp, "RCOutdoorTemp", false, MAKE_PF_CB(process_RCOutdoorTemp));
    register_telegram_type(EMS_TYPE_RCTime, "RCTime", false, MAKE_PF_CB(process_RCTime));
    register_telegram_type(0xA2, "RCError", false, MAKE_PF_CB(process_RCError));
    register_telegram_type(0x12, "RCErrorMessage", false, MAKE_PF_CB(process_RCErrorMessage));
    register_telegram_type(0x13, "RCErrorMessage2", false, MAKE_PF_CB(process_RCErrorMessage));

    uint8_t model = this->model();

    // RC10
    if (model == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        monitor_typeids   = {0xB1};
        set_typeids       = {0xB0};
        const size_t size = monitor_typeids.size();
        for (uint8_t i = 0; i < size; i++) {
            register_telegram_type(monitor_typeids[i], "RC10Monitor", false, MAKE_PF_CB(process_RC10Monitor));
            register_telegram_type(set_typeids[i], "RC10Set", false, MAKE_PF_CB(process_RC10Set));
        }

        // RC35
    } else if ((model == EMSdevice::EMS_DEVICE_FLAG_RC35) || (model == EMSdevice::EMS_DEVICE_FLAG_RC30_N)) {
        monitor_typeids = {0x3E, 0x48, 0x52, 0x5C};
        set_typeids     = {0x3D, 0x47, 0x51, 0x5B};
        timer_typeids   = {0x3F, 0x49, 0x53, 0x5D};
        if (hasOwn2()) {
            timer2_typeids = {0x42, 0x4C, 0x56, 0x60};
        }
        const size_t size = monitor_typeids.size();
        for (uint8_t i = 0; i < size; i++) {
            register_telegram_type(monitor_typeids[i], "RC35Monitor", false, MAKE_PF_CB(process_RC35Monitor), 15);
            register_telegram_type(set_typeids[i], "RC35Set", false, MAKE_PF_CB(process_RC35Set), 42);
            register_telegram_type(timer_typeids[i], "RC35Timer", false, MAKE_PF_CB(process_RC35Timer), 99);
            if (i < timer2_typeids.size()) {
                register_telegram_type(timer2_typeids[i], "RC35Timer2", false, MAKE_PF_CB(process_RC35Timer), 99);
            }
        }

        register_telegram_type(EMS_TYPE_IBASettings, "IBASettings", true, MAKE_PF_CB(process_IBASettings), 22);
        register_telegram_type(EMS_TYPE_wwSettings, "WWSettings", true, MAKE_PF_CB(process_RC35wwSettings), 10);
        register_telegram_type(0x38, "WWTimer", true, MAKE_PF_CB(process_RC35wwTimer), 99);
        register_telegram_type(0x39, "WWCircTimer", true, MAKE_PF_CB(process_RC35wwTimer), 99);

        // RC20
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC20) {
        if (device_id == 0x17) { // master
            monitor_typeids   = {0x91};
            set_typeids       = {0xA8};
            curve_typeids     = {0x90};
            timer_typeids     = {0x8F};
            const size_t size = monitor_typeids.size();
            for (uint8_t i = 0; i < size; i++) {
                register_telegram_type(monitor_typeids[i], "RC20Monitor", false, MAKE_PF_CB(process_RC20Monitor), 14);
                register_telegram_type(set_typeids[i], "RC20Set", false, MAKE_PF_CB(process_RC20Set), 30);
                register_telegram_type(curve_typeids[i], "RC20Temp", false, MAKE_PF_CB(process_RC20Temp), 7);
                register_telegram_type(timer_typeids[i], "RC20Timer", false, MAKE_PF_CB(process_RC20Timer), 99);
            }
        } else {
            // remote thermostat uses only 0xAF
            register_telegram_type(0xAF, "RC20Remote", false, MAKE_PF_CB(process_RC20Remote));
        }

        // RC20 newer
    } else if ((model == EMSdevice::EMS_DEVICE_FLAG_RC20_N) || (model == EMSdevice::EMS_DEVICE_FLAG_RC25)) {
        if (device_id == 0x17) { // master
            monitor_typeids   = {0xAE};
            set_typeids       = {0xAD};
            const size_t size = monitor_typeids.size();
            for (uint8_t i = 0; i < size; i++) {
                register_telegram_type(monitor_typeids[i], "RC20Monitor", false, MAKE_PF_CB(process_RC20Monitor_2), 8);
                register_telegram_type(set_typeids[i], "RC20Set", false, MAKE_PF_CB(process_RC20Set_2), 22);
            }
        } else {
            // remote thermostat uses only 0xAF
            register_telegram_type(0xAF, "RC20Remote", false, MAKE_PF_CB(process_RC20Remote));
        }

        // RC30
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        monitor_typeids   = {0x41};
        set_typeids       = {0xA7};
        curve_typeids     = {0x40};
        timer_typeids     = {0x3F};
        const size_t size = monitor_typeids.size();
        for (uint8_t i = 0; i < size; i++) {
            register_telegram_type(monitor_typeids[i], "RC30Monitor", false, MAKE_PF_CB(process_RC30Monitor), 14);
            register_telegram_type(set_typeids[i], "RC30Set", false, MAKE_PF_CB(process_RC30Set), 31);
            register_telegram_type(curve_typeids[i], "RC30Temp", false, MAKE_PF_CB(process_RC30Temp), 25);
            register_telegram_type(timer_typeids[i], "RC30Timer", false, MAKE_PF_CB(process_RC35Timer), 99);
        }

        register_telegram_type(0xA9, "RC30Vacation", true, MAKE_PF_CB(process_RC30Vacation), 57);
        register_telegram_type(EMS_TYPE_RC30wwSettings, "RC30WWSettings", true, MAKE_PF_CB(process_RC30wwSettings), 5);
        register_telegram_type(0x38, "WWTimer", true, MAKE_PF_CB(process_RC35wwTimer), 99);
        register_telegram_type(0x39, "WWCircTimer", true, MAKE_PF_CB(process_RC35wwTimer), 99);

        // EASY
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_EASY) {
        monitor_typeids = {0x0A};
        set_typeids.clear();
        register_telegram_type(monitor_typeids[0], "EasyMonitor", true, MAKE_PF_CB(process_EasyMonitor), 12);
        register_telegram_type(0x02A5, "EasyMonitor", false, MAKE_PF_CB(process_EasyMonitor), 7);

        // CRF
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CRF) {
        monitor_typeids = {0x02A5, 0x02A6, 0x02A7, 0x02A8};
        set_typeids.clear();
        // Comfort+2RF (246) needs offset 10 for mode; CRF200 only uses the first 7 bytes
        const uint8_t fetch_len = (product_id == 246) ? 11 : 7;
        const size_t  size      = monitor_typeids.size();
        for (uint8_t i = 0; i < size; i++) {
            register_telegram_type(monitor_typeids[i], "CRFMonitor", false, MAKE_PF_CB(process_CRFMonitor), fetch_len);
        }

    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CR11) {
        monitor_typeids = {0x02A5};
        set_typeids     = {0x02B9};
        curve_typeids   = {0x029B};
        register_telegram_type(monitor_typeids[0], "RC300Monitor", true, MAKE_PF_CB(process_CR11Monitor), 7);
        register_telegram_type(set_typeids[0], "RC300Set", false, MAKE_PF_CB(process_RC300Set), 29);
        register_telegram_type(curve_typeids[0], "RC300Curves", true, MAKE_PF_CB(process_RC300Curve), 9);

        // RC300/RC100 variants
    } else if (isRC300() || (model == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        monitor_typeids = {0x02A5, 0x02A6, 0x02A7, 0x02A8, 0x02A9, 0x02AA, 0x02AB, 0x02AC};
        set_typeids     = {0x02B9, 0x02BA, 0x02BB, 0x02BC, 0x02BD, 0x02BE, 0x02BF, 0x02C0};
        // 0x2CC is setting command to boiler, 0x2CD..0x2D4 is setting command to mixers, not a thermostat value, but also stored in thermostat
        // set2_typeids    = {0x02CC, 0x02CE, 0x02D0, 0x02D2}; // max. 4 heating circuits supported ny RC310
        set2_typeids              = {0x0421, 0x0422, 0x0423, 0x0424};
        summer_typeids            = {0x02AF, 0x02B0, 0x02B1, 0x02B2, 0x02B3, 0x02B4, 0x02B5, 0x02B6};
        curve_typeids             = {0x029B, 0x029C, 0x029D, 0x029E, 0x029F, 0x02A0, 0x02A1, 0x02A2};
        summer2_typeids           = {0x0471, 0x0472, 0x0473, 0x0474, 0x0475, 0x0476, 0x0477, 0x0478};
        hp_typeids                = {0x0467, 0x0468, 0x0469, 0x046A};
        hpmode_typeids            = {0x0291, 0x0292, 0x0293, 0x0294};
        const size_t monitor_size = monitor_typeids.size();
        for (uint8_t i = 0; i < monitor_size; i++) {
            register_telegram_type(monitor_typeids[i], "RC300Monitor", false, MAKE_PF_CB(process_RC300Monitor), 33);
            register_telegram_type(set_typeids[i], "RC300Set", false, MAKE_PF_CB(process_RC300Set), 29);
            register_telegram_type(summer_typeids[i], "RC300Summer", false, MAKE_PF_CB(process_RC300Summer), 14);
            register_telegram_type(curve_typeids[i], "RC300Curves", false, MAKE_PF_CB(process_RC300Curve), 9);
            register_telegram_type(summer2_typeids[i], "RC300Summer2", false, MAKE_PF_CB(process_RC300Summer2), 8);
        }

        const size_t set2_size = set2_typeids.size();
        for (uint8_t i = 0; i < set2_size; i++) {
            // register_telegram_type(set2_typeids[i], "RC300Set2", false, MAKE_PF_CB(process_RC300Set2));
            register_telegram_type(set2_typeids[i], "RC300Set2", false, MAKE_PF_CB(process_PID), 4);
            register_telegram_type(hp_typeids[i], "HPSet", false, MAKE_PF_CB(process_HPSet), 6);
            register_telegram_type(hpmode_typeids[i], "HPMode", false, MAKE_PF_CB(process_HPMode), 6);
        }

        // the reply is 20 bytes, only the first 12 are used; a custom entity further on reads it itself (#3549)
        register_telegram_type(0x2F5, "RC300WWmode", true, MAKE_PF_CB(process_RC300WWmode), 12);
        register_telegram_type(0x2F6, "RC300WW2mode", true, MAKE_PF_CB(process_RC300WWmode), 12);
        register_telegram_type(0x31B, "RC300WWtemp", true, MAKE_PF_CB(process_RC300WWtemp), 2);
        register_telegram_type(0x31D, "RC300WWmode2", false, MAKE_PF_CB(process_RC300WWmode2), 9);
        register_telegram_type(0x31E, "RC300WWmode2", false, MAKE_PF_CB(process_RC300WWmode2), 9);
        register_telegram_type(0x23A, "RC300OutdoorTemp", true, MAKE_PF_CB(process_RC300OutdoorTemp), 2);
        register_telegram_type(0x267, "RC300Floordry", false, MAKE_PF_CB(process_RC300Floordry), 2);
        if (model == EMSdevice::EMS_DEVICE_FLAG_RC100) {
            register_telegram_type(0x241, "RC300Settings", true, MAKE_PF_CB(process_RC300Settings), 23);
        } else {
            register_telegram_type(0x240, "RC300Settings", true, MAKE_PF_CB(process_RC300Settings), 23);
        }

        register_telegram_type(0xBB, "HybridSettings", true, MAKE_PF_CB(process_HybridSettings), 20);
        register_telegram_type(0x23E, "PVSettings", true, MAKE_PF_CB(process_PVSettings), 6);
        if (model == EMSdevice::EMS_DEVICE_FLAG_RC100) {
            register_telegram_type(0x43F, "CRHolidays", true, MAKE_PF_CB(process_RC300Holiday), 6);
        } else {
            register_telegram_type(0x269, "RC300Holiday", true, MAKE_PF_CB(process_RC300Holiday), 18);
        }

        register_telegram_type(0x16E, "Absent", true, MAKE_PF_CB(process_Absent), 1);
        register_telegram_type(0xBF, "ErrorMessage", false, MAKE_PF_CB(process_ErrorMessageBF));
        register_telegram_type(0xC0, "RCErrorMessage", false, MAKE_PF_CB(process_RCErrorMessage2));
        if (model == EMSdevice::EMS_DEVICE_FLAG_UI800) {
            register_telegram_type(0x470, "RC300Summer3", true, MAKE_PF_CB(process_RC300Summer3), 8);
            // UI800 does not broadcast its clock. The gateway's 0x06 (byte 7 = 0x08) is not the
            // thermostat RCTime, so poll it. A read is what updates datetime. #3495
            toggle_fetch(EMS_TYPE_RCTime, true);
        }
        register_telegram_type(0x614, "RCauxHeaterMode", true, MAKE_PF_CB(process_auxHeaterMode));
        register_telegram_type(0x67B, "RC300Pool", true, MAKE_PF_CB(process_RC300Pool), 2);

        // settings, changes on the thermostat itself show up within ~10 minutes (#3549)
        // RC300Set is also broadcast when another bus device writes it, so polling is only a fallback
        for (uint8_t i = 0; i < monitor_size; i++) {
            slow_fetch(set_typeids[i]);
            slow_fetch(summer_typeids[i]);
            slow_fetch(curve_typeids[i]);
            slow_fetch(summer2_typeids[i]);
        }
        for (uint8_t i = 0; i < set2_size; i++) {
            slow_fetch(set2_typeids[i]);
        }
        for (const uint16_t type_id : {0x240, 0x241, 0xBB, 0x23E, 0x269, 0x43F, 0x470}) {
            slow_fetch(type_id);
        }

        // weekly switch program, 84 bytes: 7 days * 6 points * (mode, time). #3520 #1594
        // program A/B and level/absolute pick which telegram is fetched; the others are only decoded if they match
        if (hasSwitchProg()) {
            for (uint8_t i = 0; i < 4; i++) {
                register_telegram_type(0x02C3 + i, "RC300Timer", false, MAKE_PF_CB(process_RC300Timer), 84);
                register_telegram_type(0x0449 + i, "RC300TimerB", false, MAKE_PF_CB(process_RC300Timer), 84);
                register_telegram_type(0x0683 + i, "RC300TimerAbs", false, MAKE_PF_CB(process_RC300Timer), 84);
                register_telegram_type(0x068D + i, "RC300TimerBAbs", false, MAKE_PF_CB(process_RC300Timer), 84);
            }
            // JSON output: readable with a read-only API key, no readonly mode or write limits. Registered once, they look up the thermostat
            Command::add_json(device_type, "switchprogram", command_switchprogram, FL_(switchprogram_cmd), CommandFlag::CMD_FLAG_HC);
        }
        if (isRC300()) {
            register_telegram_type(0x02FF, "RC300WWTimer", true, MAKE_PF_CB(process_RC300wwTimer), 84);
            register_telegram_type(0x0309, "RC300CircTimer", true, MAKE_PF_CB(process_RC300wwTimer), 84);
            Command::add_json(device_type, "switchprogram", command_dhwswitchprogram, FL_(switchprogram_cmd), CommandFlag::CMD_FLAG_DHW);
            Command::add_json(device_type, "circswitchprogram", command_circswitchprogram, FL_(switchprogram_cmd), CommandFlag::CMD_FLAG_DHW);
        }

        // read first three error-history records on start (only published on errors) - #3475
        EMSESP::send_read_request(0xC0, device_id, 0, 20);
        EMSESP::send_read_request(0xC0, device_id, 20, 20);
        EMSESP::send_read_request(0xC0, device_id, 40, 20);

        // JUNKERS/HT3
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (device_id >= 0x18 && device_id <= 0x1B) { // remote hc1-hc4
            register_telegram_type(0x123, "JunkersRemote", false, MAKE_PF_CB(process_JunkersRemoteMonitor));
            // register_device_values(); // register device values for common values (not heating circuit)
            // return;                   // no values to add
        }

        monitor_typeids           = {0x016F, 0x0170, 0x0171, 0x0172};
        const size_t junkers_size = monitor_typeids.size();
        for (uint8_t i = 0; i < junkers_size; i++) {
            register_telegram_type(monitor_typeids[i], "JunkersMonitor", false, MAKE_PF_CB(process_JunkersMonitor), 8);
        }

        if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
            // FR120, FR100
            set_typeids = {0x0179, 0x017A, 0x017B, 0x017C};
            for (uint8_t i = 0; i < junkers_size; i++) {
                register_telegram_type(set_typeids[i], "JunkersSet", false, MAKE_PF_CB(process_JunkersSet2), 11);
            }
        } else {
            set_typeids = {0x0165, 0x0166, 0x0167, 0x0168};
            for (uint8_t i = 0; i < junkers_size; i++) {
                register_telegram_type(set_typeids[i], "JunkersSet", false, MAKE_PF_CB(process_JunkersSet), 20);
            }
        }

        register_telegram_type(0xBB, "HybridSettings", true, MAKE_PF_CB(process_HybridSettings), 20);
        register_telegram_type(0x23, "JunkersSetMixer", true, MAKE_PF_CB(process_JunkersSetMixer), 1);
        register_telegram_type(0x1D3, "JunkersDhw", true, MAKE_PF_CB(process_JunkersWW), 3);
        register_telegram_type(0x11E, "JunkersDisp", true, MAKE_PF_CB(process_JunkersDisp), 18);
    }

    // register device values for common values (not heating circuit)
    register_device_values();

    // query all the heating circuits. This is only done once.
    // The automatic fetch will from now on only update the active heating circuits
    const size_t monitor_size_final = monitor_typeids.size();
    for (uint8_t i = 0; i < monitor_size_final; i++) {
        EMSESP::send_read_request(monitor_typeids[i], device_id);
    }

    const size_t set_size = set_typeids.size();
    for (uint8_t i = 0; i < set_size; i++) {
        EMSESP::send_read_request(set_typeids[i], device_id);
    }

    EMSESP::send_read_request(EMS_TYPE_RCTime, device_id);
    EMSESP::send_read_request(0x12, device_id); // read last error (only published on errors)
    EMSESP::send_read_request(0xA2, device_id); // read errorCode (only published on errors)
}

// returns the heating circuit object based on the hc number
// of nullptr if it doesn't exist yet
std::shared_ptr<Thermostat::HeatingCircuit> Thermostat::heating_circuit(const int8_t id) {
    // if hc_num is 0 then return the first existing hc in the list
    if (id == AUTO_HEATING_CIRCUIT) {
        for (const auto & heating_circuit : heating_circuits_) {
            if (heating_circuit->is_active()) {
                return heating_circuit;
            }
        }
    }

    // otherwise find a match
    uint8_t hc_num = (uint8_t)id;
    for (const auto & heating_circuit : heating_circuits_) {
        if ((heating_circuit->hc_num() == hc_num) && heating_circuit->is_active()) {
            return heating_circuit;
        }
    }

    LOG_DEBUG("Heating circuit not found on device 0x%02X", device_id());
    return nullptr; // not found
}

// determine which heating circuit the type ID is referring too
// returns pointer to the HeatingCircuit or nullptr if it can't be found
// if its a new one, the heating circuit object will be created and also the fetch flags set
std::shared_ptr<Thermostat::HeatingCircuit> Thermostat::heating_circuit(const std::shared_ptr<const Telegram> & telegram) {
    // do not create a hc on empty messages
    if (telegram->message_length == 0) {
        return nullptr;
    }

    // look through the Monitor and Set arrays to see if there is a match
    uint8_t hc_num  = 0; // 0 means we haven't found it yet
    bool    toggle_ = false;

    // search device-id types for remote thermostats first, they have only a single typeid for all hcs
    if (telegram->src >= 0x18 && telegram->src <= 0x1F) {
        hc_num  = telegram->src - 0x17;
        toggle_ = true;
    }

    // not found, search monitor message types
    if (hc_num == 0) {
        const size_t monitor_size = monitor_typeids.size();
        for (uint8_t i = 0; i < monitor_size; i++) {
            if (monitor_typeids[i] == telegram->type_id) {
                hc_num  = i + 1;
                toggle_ = true;
                break;
            }
        }
    }

    // not found, search status message/set types
    if (hc_num == 0) {
        const size_t set_size = set_typeids.size();
        for (uint8_t i = 0; i < set_size; i++) {
            if (set_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search set2 types
    if (hc_num == 0) {
        const size_t set2_size = set2_typeids.size();
        for (uint8_t i = 0; i < set2_size; i++) {
            if (set2_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search summer message types
    if (hc_num == 0) {
        const size_t summer_size = summer_typeids.size();
        for (uint8_t i = 0; i < summer_size; i++) {
            if (summer_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search summer message types
    if (hc_num == 0) {
        const size_t summer2_size = summer2_typeids.size();
        for (uint8_t i = 0; i < summer2_size; i++) {
            if (summer2_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search heating_curve message types
    if (hc_num == 0) {
        const size_t curve_size = curve_typeids.size();
        for (uint8_t i = 0; i < curve_size; i++) {
            if (curve_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search timer message types
    if (hc_num == 0) {
        const size_t timer_size = timer_typeids.size();
        for (uint8_t i = 0; i < timer_size; i++) {
            if (timer_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search timer message types
    if (hc_num == 0) {
        const size_t timer2_size = timer2_typeids.size();
        for (uint8_t i = 0; i < timer2_size; i++) {
            if (timer2_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search heatpump message types
    if (hc_num == 0) {
        const size_t hp_size = hp_typeids.size();
        for (uint8_t i = 0; i < hp_size; i++) {
            if (hp_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    if (hc_num == 0) {
        const size_t hpmode_size = hpmode_typeids.size();
        for (uint8_t i = 0; i < hpmode_size; i++) {
            if (hpmode_typeids[i] == telegram->type_id) {
                hc_num = i + 1;
                break;
            }
        }
    }

    // not found, search device-id types for remote thermostats
    if (hc_num == 0 && telegram->dest >= 0x20 && telegram->dest <= 0x27) {
        hc_num = telegram->dest - 0x20;
    }

    // still didn't recognize it, ignore it
    if (hc_num == 0) {
        return nullptr;
    }

    // if we have the heating circuit already present, returns its object reference
    // otherwise create a new object and add it
    for (const auto & heating_circuit : heating_circuits_) {
        if (heating_circuit->hc_num() == hc_num) {
            // a circuit can exist before its program is chosen (the test build creates hc1 up front)
            if (hasSwitchProg() && heating_circuit->switch_type_ == 0) {
                select_switchprog(heating_circuit);
            }
            return heating_circuit;
        }
    }

    // register new heatingcircuits only on active monitor telegrams
    if (!toggle_) {
        return nullptr;
    }

    /*
     * at this point we have discovered a new heating circuit
     */

    // if it's the first set the status flag
    if (heating_circuits_.empty()) {
        strlcpy(status_, "online", sizeof(status_));
    }

    // create a new heating circuit object and add to the list
    auto new_hc = std::make_shared<Thermostat::HeatingCircuit>(hc_num, model());
    heating_circuits_.push_back(new_hc);

    // sort based on hc number so there's a nice order when displaying
    // NOTE temporarily commented out the HC sorting until I'm 100% sure the return object still references the newly created object
    // not sure if new_hc and heating_circuits_.back() will still reference the new HC after its sorted - to check!
    // std::sort(heating_circuits_.begin(), heating_circuits_.end());

    // register the device values
    register_device_values_hc(new_hc);

    // set the flag saying we want its data during the next auto fetch
    // monitor is broadcasted, but not frequently in some thermostats (IVT, #356)

    if (monitor_typeids.size()) {
        toggle_fetch(monitor_typeids[hc_num - 1], toggle_);
    }

    if (set_typeids.size()) {
        toggle_fetch(set_typeids[hc_num - 1], toggle_);
    }

    if (hc_num <= set2_typeids.size()) {
        toggle_fetch(set2_typeids[hc_num - 1], toggle_);
    }

    if (summer_typeids.size()) {
        toggle_fetch(summer_typeids[hc_num - 1], toggle_);
    }

    if (curve_typeids.size()) {
        toggle_fetch(curve_typeids[hc_num - 1], toggle_);
    }

    if (timer_typeids.size()) {
        toggle_fetch(timer_typeids[hc_num - 1], toggle_);
    }

    if (timer2_typeids.size()) {
        toggle_fetch(timer2_typeids[hc_num - 1], toggle_);
    }

    if (summer2_typeids.size()) {
        toggle_fetch(summer2_typeids[hc_num - 1], toggle_);
    }

    if (hc_num <= hp_typeids.size()) {
        toggle_fetch(hp_typeids[hc_num - 1], toggle_);
    }

    if (hc_num <= hpmode_typeids.size()) {
        toggle_fetch(hpmode_typeids[hc_num - 1], toggle_);
        // control tells which remote to emulate, don't wait for the next scheduled fetch (#3539)
        EMSESP::send_read_request(hpmode_typeids[hc_num - 1], device_id());
    }

    // a remote restored after a restart shows its value until the next remotetemp arrives
    if (hc_num <= 4 && Roomctrl::is_remote(hc_num - 1)) {
        new_hc->remotetemp = Roomctrl::remotetemp(hc_num - 1);
        new_hc->remotehum  = Roomctrl::remotehum(hc_num - 1);
    }

    if (hasSwitchProg()) {
        select_switchprog(new_hc);
    }

    return new_hc; // return back point to new HC object
}

// add the HVAC/Climate HA component for the HC
void Thermostat::add_ha_climate(std::shared_ptr<HeatingCircuit> hc) const {
    if (!Mqtt::ha_enabled()) {
        hc->climate = EMS_VALUE_UINT8_NOTSET;
        return;
    }

    // create climate only if we have modes
    if (Helpers::hasValue(hc->mode) && Helpers::hasValue(hc->selTemp) && is_readable(&hc->selTemp)) {
        if (Helpers::hasValue(hc->roomTemp) && is_readable(&hc->roomTemp)) {
            hc->climate = 1; // use roomTemp as we have a sensor
        } else {
            hc->climate = 0; // use selTemp, as there is no sensor present in the thermostat
        }
    } else {
        hc->climate = EMS_VALUE_UINT8_NOTSET;
    }
}

// decodes the thermostat mode for the heating circuit based on the thermostat type
// modes are off, manual, auto, day, night and holiday
uint8_t Thermostat::HeatingCircuit::get_mode() const {
    uint8_t model = get_model();

    if (model == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        if (mode == 2) {
            return HeatingCircuit::Mode::DAY;
        } else if (mode == 1) {
            return HeatingCircuit::Mode::NIGHT;
        } else if (mode == 0) {
            return HeatingCircuit::Mode::OFF;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC20 || model == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        if (mode == 0) {
            return HeatingCircuit::Mode::OFF;
        } else if (mode == 1) {
            return HeatingCircuit::Mode::MANUAL;
        } else if (mode == 2) {
            return HeatingCircuit::Mode::AUTO;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CRF) {
        if (mode == 0) {
            return HeatingCircuit::Mode::AUTO;
        } else if (mode == 1) {
            return HeatingCircuit::Mode::OFF;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CR11) {
        if (mode > 0) {
            return HeatingCircuit::Mode::MANUAL;
        } else {
            return HeatingCircuit::Mode::OFF;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_BC400 || model == EMSdevice::EMS_DEVICE_FLAG_UI800 || model == EMSdevice::EMS_DEVICE_FLAG_CR120) {
        if (mode_new == 0) {
            return HeatingCircuit::Mode::OFF;
        } else if (mode_new == 1) {
            return HeatingCircuit::Mode::MANUAL;
        } else if (mode_new == 2) {
            return HeatingCircuit::Mode::AUTO;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC300 || model == EMSdevice::EMS_DEVICE_FLAG_R3000 || model == EMSdevice::EMS_DEVICE_FLAG_RC100
               || model == EMSdevice::EMS_DEVICE_FLAG_HMC310 || model == EMSdevice::EMS_DEVICE_FLAG_RC300V11) {
        if (mode == 0) {
            return HeatingCircuit::Mode::MANUAL;
        } else if (mode == 1) {
            return HeatingCircuit::Mode::AUTO;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (mode == 1) {
            return HeatingCircuit::Mode::MANUAL;
        } else if (mode == 2) {
            return HeatingCircuit::Mode::AUTO;
        } else if (mode == 3) {
            return HeatingCircuit::Mode::HOLIDAY;
        }
    } else { // default for all other thermostats
        if (mode == 0) {
            return HeatingCircuit::Mode::NIGHT;
        } else if (mode == 1) {
            return HeatingCircuit::Mode::DAY;
        } else if (mode == 2) {
            return HeatingCircuit::Mode::AUTO;
        }
    }

    return HeatingCircuit::Mode::UNKNOWN;
}

// figures out the thermostat day/night mode depending on the thermostat type
// mode types are day, night, eco, comfort
uint8_t Thermostat::HeatingCircuit::get_mode_type() const {
    uint8_t model = get_model();

    if (model == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (modetype == 2) {
            return HeatingCircuit::Mode::HEAT;
        } else if (modetype == 1) {
            return HeatingCircuit::Mode::ECO;
        } else if (modetype == 0) {
            return HeatingCircuit::Mode::NOFROST;
        }
    } else if ((model == EMSdevice::EMS_DEVICE_FLAG_RC35) || (model == EMSdevice::EMS_DEVICE_FLAG_RC30_N)) {
        if (modetype == 0) {
            return HeatingCircuit::Mode::NIGHT;
        } else if (modetype == 1) {
            return HeatingCircuit::Mode::DAY;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CR11) {
        return mode ? HeatingCircuit::Mode::MANUAL : HeatingCircuit::Mode::OFF;
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CRF) {
        if (modetype == 0) {
            return HeatingCircuit::Mode::OFF;
        } else if (modetype == 1) {
            return HeatingCircuit::Mode::ON;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC300 || model == EMSdevice::EMS_DEVICE_FLAG_R3000 || model == EMSdevice::EMS_DEVICE_FLAG_BC400
               || model == EMSdevice::EMS_DEVICE_FLAG_UI800 || model == EMSdevice::EMS_DEVICE_FLAG_HMC310 || model == EMSdevice::EMS_DEVICE_FLAG_RC300V11) {
        if (modetype == 0) {
            return HeatingCircuit::Mode::ECO;
        } else if (modetype == 1) {
            return HeatingCircuit::Mode::COMFORT;
        }
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC100 || model == EMSdevice::EMS_DEVICE_FLAG_CR120) {
        return HeatingCircuit::Mode::DAY; // no other modes on these devices
    }

    return HeatingCircuit::Mode::DAY;
}

std::shared_ptr<Thermostat::DhwCircuit> Thermostat::dhw_circuit(const uint8_t offset, const bool create) {
    // check for existing circuit
    for (const auto & dhw_circuit : dhw_circuits_) {
        if (dhw_circuit->offset() == offset) {
            return dhw_circuit;
        }
    }

    if (!create) {
        return nullptr;
    }

    // create a new circuit object and add to the list
    auto new_dhw = std::make_shared<Thermostat::DhwCircuit>(offset);
    dhw_circuits_.push_back(new_dhw);
    // register the device values
    register_device_values_dhw(new_dhw);

    return new_dhw; // return back point to new HC object
}

// type 0xB1 - data from the RC10 thermostat (0x17)
// Data: 04 23 00 BA 00 00 00 BA
void Thermostat::process_RC10Monitor(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    uint8_t mode = 1 << hc->mode;
    telegram->read_value(mode, 0);           // 1: nofrost, 2: night, 4: day
    has_update(hc->mode, mode >> 1);         // store as enum 0, 1, 2
    has_update(telegram, hc->selTemp, 1, 1); // is * 2, force as single byte
    has_update(telegram, hc->roomTemp, 2);   // is * 10
    has_update(telegram, hc->reduceminutes, 5);

    add_ha_climate(hc);
}

// type 0xB0 - for reading the mode from the RC10 thermostat (0x17)
// Data: 00 FF 00 1C 20 08 01
void Thermostat::process_RC10Set(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    auto dhw = dhw_circuit(0, true);
    has_update(telegram, ibaCalIntTemperature_, 0);
    has_update(telegram, backlight_, 1);
    has_update(telegram, dhw->wwMode_, 2);
    has_update(telegram, hc->nighttemp, 3);
    has_update(telegram, hc->daytemp, 4);
    has_update(telegram, hc->reducehours, 5);
    has_update(telegram, heatingpid_, 6);
}

// type 0xB2, mode setting Data: 04 00
// not used, we read mode from monitor 0xB1
void Thermostat::process_RC10Set_2(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    // uint8_t mode = 1 << hc->mode;
    // telegram->read_value(mode, 0);           // 1: nofrost, 2: night, 4: day
    // has_update(hc->mode, mode >> 1);          // store as enum 0, 1, 2
}

// 0xA8 - for reading the mode from the RC20 thermostat (0x17)
// RC20Set(0xA8), data: 01 00 FF F6 01 06 00 01 0D 01 00 FF FF 01 02 02 02 00 00 05 1E 05 1E 02 1C 00 FF 00 00 26 02
void Thermostat::process_RC20Set(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->mode, 23);        // 0:off, 1:manual, 2:auto
    has_update(telegram, hc->nofrosttemp, 24); // for mode off
    // has_update(telegram, hc->tempautotemp, 28); // no need to read this
    has_update(telegram, hc->manualtemp, 29);
}

// 0x90 - for reading curve temperature from the RC20 thermostat (0x17)
//
void Thermostat::process_RC20Temp(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->nighttemp, 3);
    has_update(telegram, hc->daylowtemp, 4);
    has_update(telegram, hc->daymidtemp, 5);
    has_update(telegram, hc->daytemp, 6);
}

// 0x8F - for reading timer from the RC20 thermostat (0x17)
// data: 04 5D 01 78 24 5D 21 6E 43 5D 41 78 64 5D 61 78 84 5D 81 78 E7 90 E7 90 E7 90 E7
// data: 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 (offset 27)
// data: E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 (offset 54)
// data: 90 E7 90 01 00 00 01 01 00 01 01 00 01 01 00 01 01 00 00 (offset 81)
void Thermostat::process_RC20Timer(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    if ((telegram->message_length == 2 && telegram->offset < 83 && !(telegram->offset & 1))
        || (!telegram->offset && telegram->message_length > 1 && !strlen(hc->switchtime1))) {
        char    data[sizeof(hc->switchtime1)];
        uint8_t no   = telegram->offset / 2;
        uint8_t day  = telegram->message_data[0] >> 5;
        uint8_t temp = telegram->message_data[0] & 7;
        uint8_t time = telegram->message_data[1];

        // we use EN settings for the day abbreviation
        auto sday = FL_(enum_dayOfWeek)[day][0];

        if (day == 7) {
            snprintf(data, sizeof(data), "%02d not_set", no);
        } else {
            snprintf(data, sizeof(data), "%02d %s %02d:%02d T%d", no, sday, time / 6, 10 * (time % 6), temp);
        }

        has_update(hc->switchtime1, data, sizeof(hc->switchtime1));
    }
}

// type 0xAE - data from the RC20 thermostat (0x17) - not for RC20's
// 17 00 AE 00 80 12 2E 00 D0 00 00 64 (#data=8)
// https://github.com/emsesp/EMS-ESP/issues/361
void Thermostat::process_RC20Monitor_2(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    // modes byte 0,1: day: 8002, night: 0000, auto-day:0402, auto-night:0400
    has_bitupdate(telegram, hc->modetype, 1, 1); // day/night
    has_update(telegram, hc->selTemp, 2, 1);     // is * 2, force as single byte
    has_update(telegram, hc->roomTemp, 3);       // is * 10
    has_bitupdate(telegram, hc->summermode, 1, 0);

    add_ha_climate(hc);
}

// 0xAD - for reading the mode from the RC20/ES72 thermostat (0x17)
// see https://github.com/emsesp/EMS-ESP/issues/334#issuecomment-611698259
// offset: 01-nighttemp, 02-daytemp, 03-mode, 0B-program(1-9), 0D-setpoint_roomtemp(temporary)
// 17 00 AD 00 01 27 29 01 4B 05 01 FF 28 19 0A 02 00 00
// RC25(0x17) -> All(0x00), ?(0xAD), data: 01 27 2D 00 44 05 01 FF 28 19 0A 07 00 00 F6 12 5A 11 00 28 05 05 00
void Thermostat::process_RC20Set_2(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->heatingtype, 0);
    has_update(telegram, hc->nighttemp, 1); // is * 2,
    has_update(telegram, hc->daytemp, 2);   // is * 2,
    has_update(telegram, hc->mode, 3);
    has_enumupdate(telegram, hc->program, 11, 1); // 1 .. 9 predefined programs
    has_update(telegram, hc->tempautotemp, 13);

    // RC25 extension:
    has_update(telegram, ibaMinExtTemperature_, 14);
    has_update(telegram, hc->minflowtemp, 15);
    has_update(telegram, hc->maxflowtemp, 16);
    has_update(telegram, hc->summertemp, 17);
}

// 0xAF - for reading the roomtemperature from the RC20/ES72 thermostat (0x18, 0x19, ..)
void Thermostat::process_RC20Remote(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, tempsensor1_, 0);
}

// 0x42B - for reading the roomtemperature from the RC100H remote thermostat (0x38, 0x39, ..)
// e.g. "38 10 FF 00 03 2B 00 D1 08 2A 01"
// also RF temp from 0x435
void Thermostat::process_RemoteTemp(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, tempsensor1_, 0);
    if (telegram->type_id >= 0x435) {
        return;
    }

    uint8_t hc = telegram->type_id - 0x42B;
    if (Roomctrl::is_remote(hc)) {
        toggle_fetch(0x273 + hc, false);
        toggle_fetch(0xA6A + hc, false);
    }
}

// 0x47B, ff - for reading humidity from the RC100H remote thermostat (0x38, 0x39, ..)
// e.g. "38 10 FF 00 03 7B 08 24 00 4B"
void Thermostat::process_RemoteHumidity(const std::shared_ptr<const Telegram> & telegram) {
    // has_update(telegram, dewtemperature_, 0); // this is int8
    // some thermostats use short telegram with int8 dewpoint, https://github.com/emsesp/EMS-ESP32/issues/1491
    // but it's not a dewpoint in offset 0, removed, see https://github.com/emsesp/EMS-ESP32/issues/3135
    has_update(telegram, humidity_, 1);
    // has_update(telegram, dewtemperature_, 2); // this is int16
    int16_t dew = EMS_VALUE_INT16_NOTSET;
    if (telegram->read_value(dew, 2)) {
        has_update(dewtemperature_, dew);
    } else if (telegram->offset == 0 && telegram->message_length < 4) {
        dew = Helpers::calc_dew(tempsensor1_, humidity_);
        has_update(dewtemperature_, dew);
    }
}

// 0x273 - for reading temperaturcorrection from the RC100H remote thermostat (0x38, 0x39, ..)
// Thermostat(0x38) -> Me(0x0B), RemoteCorrection(0x0273), data: 0A 00
void Thermostat::process_RemoteCorrection(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, ibaCalIntTemperature_, 0);
}

// 0xA6A - for reading battery from the RC100H remote thermostat (0x38, 0x39, ..)
void Thermostat::process_RemoteBattery(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, battery_, 1);
}

// type 0x0165, ff
void Thermostat::process_JunkersSet(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->controlmode, 0);       // 0-off, 1-unmixed-no-IPM, 2-unmixed-IPM, 3-mixed
    has_update(telegram, hc->control, 1);           // remote: 0-off, 1-FB10, 2-FB100
    has_update(telegram, hc->heatingtype, 2);       // 0-off, 1-curve, 2-radiator, 3-convector, 4-floor
    has_update(telegram, hc->minflowtemp, 3);       // degrees
    has_update(telegram, hc->designtemp, 4);        // degrees
    has_update(telegram, hc->maxflowtemp, 5);       // degrees
    has_update(telegram, hc->roominfl_factor, 6);   // %
    has_update(telegram, hc->roominfluence, 7);     // 0-off, 1-ext, 2-int, 3-auto
    has_update(telegram, hc->offsettemp, 8);        // 0-off, 0xFF-on
    has_enumupdate(telegram, hc->roomsensor, 9, 1); // 1-intern, 2-extern, 3-autoselect the lower value
    has_update(telegram, hc->nofrostmode, 10);      // 0-off, 0xFF-on
    has_update(telegram, hc->summertemp, 11);       // degrees
    // 12 Frostgrenztemperatur für Heizkeis (*2)?
    has_enumupdate(telegram, hc->program, 13, 1);     // 1-6: 1 = A, 2 = B,...
    has_enumupdate(telegram, hc->mode, 14, 1);        // 0 = nofrost, 1 = eco, 2 = heat, 3 = auto
    has_update(telegram, hc->nofrosttemp, 15);        // is * 2
    has_update(telegram, hc->nighttemp, 16);          // is * 2
    has_update(telegram, hc->daytemp, 17);            // is * 2
    has_enumupdate(telegram, hc->fastHeatup, 18, 1);  // slow, normal, fast
    has_enumupdate(telegram, hc->holidaymode, 19, 1); // as mode: nofrost, eco, heat, auto
}

// type 0x0179, ff for Junkers_OLD
void Thermostat::process_JunkersSet2(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->controlmode, 0);          // 0-off, 1-unmixed-no-IPM, 2-unmixed-IPM, 3-mixed
    has_update(telegram, hc->adaptfactor, 1);          // Anpassungsfaktor I, byte * 5 = %
    has_update(telegram, hc->gainfactor, 2);           // Verstärkungsfaktor V, byte * 5 = %
    has_update(telegram, hc->maxflowtemp, 3);          // degrees
    has_enumupdate(telegram, hc->mode, 4, 1);          // 0 = nofrost, 1 = eco, 2 = heat, 3 = auto
    has_update(telegram, hc->nofrosttemp, 5);          // is * 2
    has_update(telegram, hc->nighttemp, 6);            // is * 2
    has_update(telegram, hc->daytemp, 7);              // is * 2
    has_enumupdate(telegram, hc->holidaymode, 8, 1);   // as mode: 1-nofrost, 2-eco, 3-heat, 4-auto
    has_update(telegram, hc->switchonoptimization, 9); // 0-off, 0xFF-on
    has_enumupdate(telegram, hc->program, 10, 1);      // 1-6: 1 = A, 2 = B,...
}

// type 0x123 - FB10 Junkers remote
void Thermostat::process_JunkersRemoteMonitor(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, tempsensor1_, 0); // roomTemp from remote
}

// type 0xA3 - for external temp settings from the the RC* thermostats (e.g. RC35)
void Thermostat::process_RCOutdoorTemp(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, dampedoutdoortemp_, 0);
    has_update(telegram, tempsensor1_, 3); // sensor 1 - is * 10
    has_update(telegram, tempsensor2_, 5); // sensor 2 - is * 10
}

// 0x91 - data from the RC20 thermostat (0x17) - 15 bytes long
// RC20Monitor(0x91), data: 90 2A 00 D5 1A 00 00 05 00 5A 04 00 D6 00
// offset 8: setburnpower to boiler, offset 9: setflowtemp to boiler (thermostat: targetflowtemp) send via 0x1A
void Thermostat::process_RC20Monitor(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->selTemp, 1, 1); // is * 2, force as single byte
    has_update(telegram, hc->roomTemp, 2);   // is * 10

    add_ha_climate(hc);
}

// type 0x0A - data from the Nefit Easy/TC100 thermostat (0x18) - 31 bytes long
void Thermostat::process_EasyMonitor(const std::shared_ptr<const Telegram> & telegram) {
    monitor_typeids[0] = telegram->type_id;
    auto hc            = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    if (telegram->type_id == 0x0A) {
        int16_t temp = hc->roomTemp;
        if (telegram->read_value(temp, 8) && temp != 0) {
            has_update(telegram, hc->roomTemp, 8); // is * 100
            has_update(telegram, hc->selTemp, 10); // is * 100
            toggle_fetch(0x0A, true);
        }
    } else if (telegram->type_id == 0x02A5) { // see #2277
        int16_t temp = hc->roomTemp / 10;
        if (telegram->read_value(temp, 0)) {     // is * 10
            has_update(hc->roomTemp, temp * 10); // * 100
            toggle_fetch(0x0A, false);
        }

        int16_t sel = hc->selTemp / 50;
        if (telegram->read_value(sel, 6, 1)) { // is * 2
            has_update(hc->selTemp, sel * 50); // * 100
        }
    }

    add_ha_climate(hc);
}

// Settings Parameters - 0xA5 - RC30_1
void Thermostat::process_IBASettings(const std::shared_ptr<const Telegram> & telegram) {
    // 22 - display line on RC35

    // display on Thermostat: 0 int. temp, 1 int. setpoint, 2 ext. temp., 3 burner temp., 4 ww temp, 5 functioning mode, 6 time, 7 data, 8 smoke temp
    has_update(telegram, ibaMainDisplay_, 0);
    has_update(telegram, ibaLanguage_, 1);          // language on Thermostat: 0 german, 1 dutch, 2 french, 3 italian
    has_update(telegram, ibaCalIntTemperature_, 2); // offset int. temperature sensor, by * 0.1 Kelvin
    has_update(telegram, ibaBuildingType_, 6);      // building type: 0 = light, 1 = medium, 2 = heavy
    has_update(telegram, ibaMinExtTemperature_, 5); // min ext temp for heating curve, in deg., 0xF6=-10, 0x0 = 0, 0xFF=-1
    has_update(telegram, ibaClockOffset_, 12);      // offset (in sec) to clock, 0xff = -1 s, 0x02 = 2 s
    has_update(telegram, ibaDamping_, 21);          // damping 0-off, 0xff-on
}

// Settings WW 0x37 - RC35
void Thermostat::process_RC35wwSettings(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(0, true);
    has_bitupdate(telegram, dhw->wwProgMode_, 0, 0); // 0-like hc, 0xFF own prog
    has_bitupdate(telegram, dhw->wwCircProg_, 1, 0); // 0-like hc, 0xFF own prog
    has_update(telegram, dhw->wwMode_, 2);           // 0-off, 1-on, 2-auto
    has_update(telegram, dhw->wwCircMode_, 3);       // 0-off, 1-on, 2-auto
    has_update(telegram, dhw->wwDisinfecting_, 4);   // 0-off, 0xFF on
    has_update(telegram, dhw->wwDisinfectDay_, 5);   // 0-6 Day of week, 7 every day
    has_update(telegram, dhw->wwDisinfectHour_, 6);
    has_update(telegram, dhw->wwMaxTemp_, 8);    // Limiter 60 degrees
    has_update(telegram, dhw->wwOneTimeKey_, 9); // 0-off, 0xFF on
}

// Settings WW 0x3A - RC30
void Thermostat::process_RC30wwSettings(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(0, true);
    has_update(telegram, dhw->wwMode_, 0);         // 0-on, 1-off, 2-auto
    has_update(telegram, dhw->wwWhenModeOff_, 1);  // 0-off, 0xFF on
    has_update(telegram, dhw->wwDisinfecting_, 2); // 0-off, 0xFF on
    has_update(telegram, dhw->wwDisinfectDay_, 3); // 0-6 Day of week, 7 every day
    has_update(telegram, dhw->wwDisinfectHour_, 4);
}

// type 0x38 (ww) and 0x39 (circ)
void Thermostat::process_RC35wwTimer(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(0, true);
    if ((telegram->message_length == 2 && telegram->offset < 83 && !(telegram->offset & 1))
        || (!telegram->offset && telegram->type_id == 0x38 && !strlen(dhw->wwSwitchTime_) && telegram->message_length > 1)
        || (!telegram->offset && telegram->type_id == 0x39 && !strlen(dhw->wwCircSwitchTime_) && telegram->message_length > 1)) {
        uint8_t no   = telegram->offset / 2;
        uint8_t day  = telegram->message_data[0] >> 5;
        uint8_t on   = telegram->message_data[0] & 1;
        uint8_t time = telegram->message_data[1];

        char data[sizeof(dhw->wwSwitchTime_)];
        // we use EN settings for the day abbreviation
        auto sday = (FL_(enum_dayOfWeek)[day][0]);
        if (day == 7) {
            snprintf(data, sizeof(data), "%02d not_set", no);
        } else {
            snprintf(data, sizeof(data), "%02d %s %02d:%02d %s", no, sday, time / 6, 10 * (time % 6), on ? "on" : "off");
        }

        if (telegram->type_id == 0x38) {
            has_update(dhw->wwSwitchTime_, data, sizeof(dhw->wwSwitchTime_));
        } else {
            has_update(dhw->wwCircSwitchTime_, data, sizeof(dhw->wwCircSwitchTime_));
        }

        if (is_fetch(telegram->type_id)) {
            toggle_fetch(telegram->type_id, false); // dont fetch again
        }
    }

    // vacation/holiday only from dhw timer
    if (telegram->type_id != 0x38) {
        return;
    }

    if (telegram->message_length + telegram->offset > 92 && telegram->offset <= 87) {
        char data[sizeof(dhw->wwVacation_) + 4]; // avoid compiler warning
        snprintf(data,
                 sizeof(data),
                 "%02d.%02d.%04d-%02d.%02d.%04d",
                 telegram->message_data[87 - telegram->offset],
                 telegram->message_data[88 - telegram->offset],
                 telegram->message_data[89 - telegram->offset] + 2000,
                 telegram->message_data[90 - telegram->offset],
                 telegram->message_data[91 - telegram->offset],
                 telegram->message_data[92 - telegram->offset] + 2000);
        has_update(dhw->wwVacation_, data, sizeof(dhw->wwVacation_));
    }

    if (telegram->message_length + telegram->offset > 98 && telegram->offset <= 93) {
        char data[sizeof(dhw->wwHoliday_) + 4]; // avoid compiler warning
        snprintf(data,
                 sizeof(data),
                 "%02d.%02d.%04d-%02d.%02d.%04d",
                 telegram->message_data[93 - telegram->offset],
                 telegram->message_data[94 - telegram->offset],
                 telegram->message_data[95 - telegram->offset] + 2000,
                 telegram->message_data[96 - telegram->offset],
                 telegram->message_data[97 - telegram->offset],
                 telegram->message_data[98 - telegram->offset] + 2000);
        has_update(dhw->wwHoliday_, data, sizeof(dhw->wwHoliday_));
    }
}

// type 0x6F - FR10/FR50/FR100/FR110/FR120 Junkers
void Thermostat::process_JunkersMonitor(const std::shared_ptr<const Telegram> & telegram) {
    // ignore single byte telegram messages
    if (telegram->message_length <= 1) {
        return;
    }

    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_enumupdate(telegram, hc->modetype, 0, 1); // 1 = nofrost, 2 = eco, 3 = heat
    has_update(telegram, hc->selTemp, 2);         // value is * 10

    if ((hc->control == 1) || (hc->control == 2)) {
        has_update(telegram, hc->roomTemp, 6); // roomTemp from remote
    } else {
        has_update(telegram, hc->roomTemp, 4); // value is * 10
    }

    add_ha_climate(hc);
}

// 0xBB Heatpump optimization
// ?(0xBB), data: 00 00 00 00 00 00 00 00 00 00 00 FF 02 0F 1E 0B 1A 00 14 03
void Thermostat::process_HybridSettings(const std::shared_ptr<const Telegram> & telegram) {
    has_enumupdate(telegram, hybridStrategy_, 12, 1); // cost = 2, temperature = 3, mix = 4
    has_update(telegram, switchOverTemp_, 13);        // full degrees
    has_update(telegram, energyCostRatio_, 14);       // is *10
    has_update(telegram, fossileFactor_, 15);         // is * 10
    has_update(telegram, electricFactor_, 16);        // is * 10
    has_update(telegram, delayBoiler_, 18);           // minutes
    has_update(telegram, tempDiffBoiler_, 19);        // relative degrees
}

// 0x23E PV settings
void Thermostat::process_PVSettings(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, pvRaiseHeat_, 0);
    has_update(telegram, pvEnableWw_, 3);
    has_update(telegram, pvLowerCool_, 5);
}

// 0x16E Absent settings - hc or dhw or device_data? #1957
void Thermostat::process_Absent(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, absent_, 0);
}

void Thermostat::process_JunkersSetMixer(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->targetflowtemp, 0);
}

// Thermostat(0x10) -> All(0x00), ?(0x01D3), data: 01 00 00
void Thermostat::process_JunkersWW(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(0, true);
    has_bitupdate(telegram, dhw->wwCharge_, 0, 3);
}

// 0x11E
void Thermostat::process_JunkersDisp(const std::shared_ptr<const Telegram> & telegram) {
    uint8_t contrast = 0; // raw is 10..30, so 0 never hides a real value
    if (telegram->read_value(contrast, 0)) {
        has_update(ibaContrast_, (uint8_t)(contrast * 5)); // raw 10..30, factor 2.5 => 25..75 %, stored *2
    }
    has_enumupdate(telegram, ibaMainDisplay_, 1, {1, 2, 3, 6}); // 1=ww temp, 2=date, 3=ext temp, 6=set room temp
    has_update(telegram, ibaLanguage_, 3);
    has_enumupdate(telegram, ibaDateFormat_, 5, 1); // 1=DD.MM.YYYY, 2=MM/DD/YYYY
    has_update(telegram, ibaCalIntTemperature_, 8); // calibrate room temperature sensor, by * 0.1 K (-3.0 to 3.0K)
    has_update(telegram, ibaMinExtTemperature_, 16);
    has_update(telegram, ibaBuildingType_, 17); // percent /10
}

// type 0x02A5 - data from Worcester CRF200 / Comfort+2RF
// Comfort+2RF (product 246): https://github.com/emsesp/EMS-ESP32/discussions/3473
//   00 B2 21 18 FF FF 18 00 00 00 01 ...  - roomTemp*10, selTemp*2 at 3 and 6, mode at 10 (0=off, 1=auto, 4=manual)
void Thermostat::process_CRFMonitor(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->roomTemp, 0);   // is * 10
    has_update(telegram, hc->selTemp, 6, 1); // is * 2, force as single byte

    if (product_id() == 246) {
        // Comfort+2RF: mode is a full byte at offset 10, not the CRF200 bit fields in byte 2.
        // Map into enum_mode5 (auto=0, off=1). Manual (4) is reported as auto (heating on).
        uint8_t mode_raw = EMS_VALUE_UINT8_NOTSET;
        if (telegram->read_value(mode_raw, 10)) {
            has_update(hc->mode, static_cast<uint8_t>(mode_raw == 0 ? 1 : 0));
        }
    } else {
        has_bitupdate(telegram, hc->modetype, 2, 0); // bit 0, modetype (off=0 , on=1)
        has_bitupdate(telegram, hc->mode, 2, 4);     // bit 4, mode (auto=0, off=1)
        has_update(telegram, hc->targetflowtemp, 4);
    }

    add_ha_climate(hc);
}

// type 0x02A5 - data from CR11
void Thermostat::process_CR11Monitor(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->roomTemp, 0); // is * 10
    // has_update(hc->mode, 0);                 // set manual for CR11
    has_update(telegram, hc->selTemp, 6, 1); // is * 2, force as single byte
    has_update(telegram, hc->targetflowtemp, 4);
    if (hc->selTemp == 0) {
        hc->mode = 0;
    } else {
        hc->mode = 1;
    }

    add_ha_climate(hc);
}

// type 0x02A5 - data from the Nefit RC1010/3000 thermostat (0x18) and RC300/310s on 0x10
// Rx: 10 0B FF 00 01 A5 80 00 01 30 23 00 30 28 01 E7 03 03 01 01 E7 02 33 00 00 11 01 03 FF FF 00 04
void Thermostat::process_RC300Monitor(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->roomTemp, 0); // is * 10
    has_bitupdate(telegram, hc->modetype, 10, 1);
    // auto status, read mode in settings
    // has_bitupdate(telegram, hc->mode, 10, 0); // bit 0, mode (auto=1 or manual=0)

    // if manual, take the current setpoint temp at pos 6
    // if auto, take the next setpoint temp at pos 7
    // pos 3 is the current target temp and sometimes can be 0
    // see https://github.com/emsesp/EMS-ESP/issues/256#issuecomment-585171426
    // pos 3 actual setpoint (optimized), i.e. changes with temporary change, summer/holiday-modes
    // pos 6 actual setpoint according to programmed changes eco/comfort
    // pos 7 next setpoint in the future, time to next setpoint in pos 8/9
    has_update(telegram, hc->selTemp, 3, 1); // is * 2, force as single byte
    // has_bitupdate(telegram, hc->summermode, 2, 4);
    // summermode is bit 4 for boilers and bit 6 for heatpumps: 0:winter, 1:summer
    telegram->read_value(hc->statusbyte, 2);
    // use summertemp or hpoperatingstate, https://github.com/emsesp/EMS-ESP32/issues/747, #550, #503
    // 0x470 or any 0x471+ means offset 20 is the heat-pump state. Publish it on every circuit:
    // some BC400/UI800 only answer 0x471, while hc2+ still broadcast the state in 0x2A6 ff. #3097
    // An early offset-20 fragment leaves statusbyte unset (0xFF). (0xFF & 0x50) would
    // wrongly publish summer before the offset-0 frame arrives. #3471
    if (!Helpers::hasValue(hc->statusbyte)) {
        if (has_hpoperatingstate()) {
            has_enumupdate(telegram, hc->hpoperatingstate, 20, 1); // 1:heating, 2:off, 3:cooling
        }
        // leave summermode unpublished until statusbyte is known
    } else if ((hc->statusbyte & 1) || !has_hpoperatingstate()) {
        has_update(hc->summermode, hc->statusbyte & 0x50 ? 1 : 0);
        has_update(hc->hpoperatingstate, EMS_VALUE_UINT8_NOTSET);
    } else {
        has_enumupdate(telegram, hc->hpoperatingstate, 20, 1); // 1:heating, 2:off, 3:cooling
        // UI800 heatpumps report a valid summer bit, older RC300 heatpumps don't, #3257
        if (model() == EMSdevice::EMS_DEVICE_FLAG_UI800) {
            has_update(hc->summermode, hc->statusbyte & 0x50 ? 1 : 0);
        } else {
            has_update(hc->summermode, EMS_VALUE_UINT8_NOTSET);
        }
    }

    has_update(telegram, hc->targetflowtemp, 4);
    has_update(telegram, hc->curroominfl, 27);
    has_update(telegram, hc->currSolarInfl, 29);
    has_bitupdate(telegram, hc->coolingon, 32, 0);
    has_update(telegram, hc->vacationmode, 18);

    add_ha_climate(hc);
}

// type 0x02B9 EMS+ for reading from RC300/RC310 thermostat
// Thermostat(0x10) -> Me(0x0B), RC300Set(0x2B9), data: FF 2E 2A 26 1E 02 4E FF FF 00 1C 01 E1 20 01 0F 05 00 00 02 1F
void Thermostat::process_RC300Set(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr || model() == EMSdevice::EMS_DEVICE_FLAG_CR11) {
        return;
    }

    // NOTE when setting the room temp we pick from two values, hopefully one is correct!
    // manual is position 10
    // comfort is position 2, there are 3 levels in pos 3, 2, 1
    // eco is position 4
    // auto is position 8, temporary until next switch
    // actual setpoint taken from RC300Monitor (MichaelDvP 12.06.2020)
    // has_update(telegram, hc->selTemp, 8, 1);  // single byte conversion, value is * 2 - auto?
    // has_update(telegram, hc->selTemp, 10, 1); // single byte conversion, value is * 2 - manual

    // set mode for CR120, BC400, https://github.com/emsesp/EMS-ESP32/discussions/1779
    has_update(telegram, hc->mode_new, 21);  // for BC400, CR120
    has_bitupdate(telegram, hc->mode, 0, 0); // RC300, RC100
    has_update(telegram, hc->daytemp, 2);    // is * 2
    has_update(telegram, hc->nighttemp, 4);  // is * 2

    // has_update(telegram, hc->tempautotemp, 8); // is * 2
    // manipulate tempautotemp to show -1°C (with scale 0.5°C) if value is 0xFF
    // see https://github.com/emsesp/EMS-ESP32/issues/321
    int8_t tat = hc->tempautotemp;
    telegram->read_value(tat, 8);
    if ((uint8_t)tat == 0xFF) {
        tat = -2;
    }

    has_update(hc->tempautotemp, tat);

    if (model() == EMS_DEVICE_FLAG_CR120) {
        has_update(telegram, hc->manualtemp, 22); // is * 2
    } else {
        has_update(telegram, hc->manualtemp, 10); // is * 2
    }

    has_enumupdate(telegram, hc->program, 11, 1); // timer program 1 or 2

    has_enumupdate(telegram, hc->reducemode, 5, 1); // 1-outdoor temp threshold, 2-room temp threshold, 3-reduced mode
    has_update(telegram, hc->reducetemp, 9);
    has_update(telegram, hc->noreducetemp, 12);
    has_update(telegram, hc->cooltemp, 17);              // see https://github.com/emsesp/EMS-ESP32/issues/590 and 2456
    has_enumupdate(telegram, hc->switchProgMode, 19, 1); // 1-level, 2-absolute
    has_update(telegram, hc->redThreshold, 20);
    has_update(telegram, hc->boost, 23);
    has_update(telegram, hc->boosttime, 24);
    has_update(telegram, hc->cooling, 28);

    // program (offset 11) and switchprogmode (offset 19) choose the switch-program telegram
    select_switchprog(hc);
}

// program A level 0x02C3, program B level 0x0449, absolute temps 0x0683 / 0x068D, one id per hc. #1594
uint16_t Thermostat::switchprog_typeid(uint8_t hc, uint8_t program, uint8_t mode) const {
    if (hc > 3) {
        return 0;
    }

    if (program > 1) {
        program = 0;
    }

    if (mode > 1) {
        mode = 0;
    }

    if (program == 0) {
        return (mode ? 0x0683 : 0x02C3) + hc;
    }

    return (mode ? 0x068D : 0x0449) + hc;
}

// hc_num is 1-based. absolute is the temperature program (switchprogmode), not the level program
bool Thermostat::switchprog_hc(uint16_t type_id, uint8_t & hc_num, bool & absolute) const {
    uint16_t base = 0;
    absolute      = false;
    if (type_id >= 0x02C3 && type_id <= 0x02C6) {
        base = 0x02C3;
    } else if (type_id >= 0x0449 && type_id <= 0x044C) {
        base = 0x0449;
    } else if (type_id >= 0x0683 && type_id <= 0x0686) {
        base     = 0x0683;
        absolute = true;
    } else if (type_id >= 0x068D && type_id <= 0x0690) {
        base     = 0x068D;
        absolute = true;
    } else {
        return false;
    }

    hc_num = static_cast<uint8_t>(type_id - base) + 1;
    return true;
}

// fetch both programs: the selected one (switchraw_) and the other one (switchrawAlt_), so that either can be shown and edited.
// Selecting the other program only swaps the two, nothing is read again. A change between level and temperature drops both
void Thermostat::select_switchprog(const std::shared_ptr<HeatingCircuit> & hc) {
    if (hc == nullptr || hc->hc() > 3) {
        return;
    }

    uint8_t program = Helpers::hasValue(hc->program) ? hc->program : 0;
    if (program > 1) {
        program = 0;
    }
    uint8_t  mode    = Helpers::hasValue(hc->switchProgMode) ? hc->switchProgMode : 0;
    uint16_t type_id = switchprog_typeid(hc->hc(), program, mode);
    uint16_t alt_id  = switchprog_typeid(hc->hc(), program ? 0 : 1, mode);
    if (type_id == 0 || alt_id == 0 || (type_id == hc->switch_type_ && alt_id == hc->switch_type_alt_)) {
        return;
    }

    hc->switch_absolute_ = (mode == 1);

    // only the program changed: the one we had as "other" is now the selected one
    if (type_id == hc->switch_type_alt_ && alt_id == hc->switch_type_) {
        uint8_t tmp[sizeof(hc->switchraw_)];
        memcpy(tmp, hc->switchraw_, sizeof(tmp));
        memcpy(hc->switchraw_, hc->switchrawAlt_, sizeof(tmp));
        memcpy(hc->switchrawAlt_, tmp, sizeof(tmp));
        std::swap(hc->switch_type_, hc->switch_type_alt_);
        std::swap(hc->switch_try_, hc->switch_try_alt_);
        char text[sizeof(hc->switchtime1)];
        if (switchraw_complete(hc->switchraw_) && render_switchday(text, sizeof(text), hc->switchraw_, switch_day(hc->switchday_), hc->switch_absolute_)) {
            has_update(hc->switchtime1, text, sizeof(hc->switchtime1));
        } else {
            has_update(hc->switchtime1, "", sizeof(hc->switchtime1));
        }
        return;
    }

    if (hc->switch_type_) {
        toggle_fetch(hc->switch_type_, false);
    }
    if (hc->switch_type_alt_) {
        toggle_fetch(hc->switch_type_alt_, false);
    }

    memset(hc->switchraw_, 0xFE, sizeof(hc->switchraw_));
    memset(hc->switchrawAlt_, 0xFE, sizeof(hc->switchrawAlt_));
    hc->switch_type_     = type_id;
    hc->switch_type_alt_ = alt_id;
    hc->switch_try_      = 0;
    hc->switch_try_alt_  = 0;
    has_update(hc->switchtime1, "", sizeof(hc->switchtime1));
    toggle_fetch(type_id, true);
    toggle_fetch(alt_id, true);
    slow_fetch(type_id, false); // read every minute until complete
    slow_fetch(alt_id, false);
}

// 0-6 stays, 7 follows the clock (Monday = 0). Monday until the clock is set
uint8_t Thermostat::switch_day(uint8_t selected) const {
    if (selected < 7) {
        return selected;
    }

    time_t    now = time(nullptr);
    struct tm t{};
    if (now > 1700000000 && localtime_r(&now, &t) != nullptr) {
        return (t.tm_wday + 6) % 7;
    }

    return 0;
}

bool Thermostat::store_switchraw(uint8_t * raw, const std::shared_ptr<const Telegram> & telegram) const {
    if (telegram->offset >= 84 || telegram->message_length == 0) {
        return false;
    }

    uint8_t len = telegram->message_length;
    if (telegram->offset + len > 84) {
        len = 84 - telegram->offset;
    }

    memcpy(raw + telegram->offset, telegram->message_data, len);
    return true;
}

// time bytes stay 0xFE until their block arrives
bool Thermostat::switchraw_complete(const uint8_t * raw) const {
    for (uint8_t i = 1; i < 84; i += 2) {
        if (raw[i] == 0xFE) {
            return false;
        }
    }

    return true;
}

// RC100 (CR50): complete, and every day is heating (3), setback (1), three times
bool Thermostat::switchraw_fixed(const uint8_t * raw) const {
    for (uint8_t i = 0; i < 42; i++) {
        if (raw[i * 2] != ((i & 1) ? 1 : 3)) {
            return false;
        }
    }

    return switchraw_complete(raw);
}

// days of which every time byte has arrived (0-7)
uint8_t Thermostat::switchraw_days(const uint8_t * raw) const {
    uint8_t days = 0;
    for (uint8_t day = 0; day < 7; day++) {
        bool full = true;
        for (uint8_t i = 0; i < 6; i++) {
            if (raw[(day * 12) + (i * 2) + 1] == 0xFE) {
                full = false;
                break;
            }
        }
        if (full) {
            days++;
        }
    }
    return days;
}

// ask for a program that is still incomplete, at most every 30 seconds. Only the days from the first to the last missing one
// are read; the answer comes in parts, the bus code reads the rest
bool Thermostat::switchraw_ask(uint16_t type_id, const uint8_t * raw, uint32_t & last_try) {
    const uint32_t now = uuid::get_uptime();
    if (switchraw_complete(raw) || (last_try && now - last_try < 30000)) {
        return false;
    }

    uint8_t first = 7;
    uint8_t last  = 0;
    for (uint8_t day = 0; day < 7; day++) {
        for (uint8_t i = 0; i < 6; i++) {
            if (raw[(day * 12) + (i * 2) + 1] == 0xFE) {
                first = first < day ? first : day;
                last  = day;
                break;
            }
        }
    }

    last_try = now ? now : 1;
    read_command(type_id, first * 12, (last - first + 1) * 12);
    return true;
}

// The first minutes after the start: the programs would arrive with the 1 minute cycle, one after the other. Here one more read
// goes out every 10 seconds if the bus has nothing else waiting. Not at the very start (more devices may still show up),
// and only in the first half hour, then the normal cycle takes over again.
void Thermostat::load_tick() {
    if (!hasSwitchProg() || EMSbus::bus_uptime() < 90 || EMSbus::bus_uptime() > 1800 || !EMSESP::txservice_.tx_queue_empty()) {
        return;
    }

    for (const auto & hc : heating_circuits_) {
        if (!hc || hc->switch_type_ == 0 || !hc->is_active()) {
            continue;
        }
        // is_fetch: a program the thermostat answers empty (no program B on a BC400) is dropped from the fetch list after a while
        if ((is_fetch(hc->switch_type_, 1) && switchraw_ask(hc->switch_type_, hc->switchraw_, hc->switch_try_))
            || (is_fetch(hc->switch_type_alt_, 1) && switchraw_ask(hc->switch_type_alt_, hc->switchrawAlt_, hc->switch_try_alt_))) {
            return;
        }
    }

    auto dhw = dhw_circuit(0);
    if (dhw == nullptr) {
        return;
    }

    if (is_fetch(0x02FF, 1) && switchraw_ask(0x02FF, dhw->wwSwitchRaw_, dhw->wwTry_)) {
        return;
    }
    if (is_fetch(0x0309, 1)) {
        switchraw_ask(0x0309, dhw->wwCircRaw_, dhw->wwCircTry_);
    }
}

// the programs are only read every ~10 minutes, so the shown day has to follow the clock from here
void Thermostat::refresh_switchdays() {
    for (const auto & hc : heating_circuits_) {
        if (!hc || hc->switch_type_ == 0 || !switchraw_complete(hc->switchraw_)) {
            continue;
        }
        char text[sizeof(hc->switchtime1)];
        if (render_switchday(text, sizeof(text), hc->switchraw_, switch_day(hc->switchday_), hc->switch_absolute_)) {
            has_update(hc->switchtime1, text, sizeof(hc->switchtime1));
        }
    }

    auto dhw = dhw_circuit(0);
    if (dhw == nullptr) {
        return;
    }

    char text[64];
    if (switchraw_complete(dhw->wwSwitchRaw_) && render_switchday(text, sizeof(text), dhw->wwSwitchRaw_, switch_day(dhw->wwSwitchDay_), false, true)) {
        has_update(dhw->wwSwitchTime_, text, sizeof(dhw->wwSwitchTime_));
    }
    if (switchraw_complete(dhw->wwCircRaw_) && render_switchday(text, sizeof(text), dhw->wwCircRaw_, switch_day(dhw->wwCircSwitchDay_), false, true)) {
        has_update(dhw->wwCircSwitchTime_, text, sizeof(dhw->wwCircSwitchTime_));
    }
}

// all 7 days from switchraw_ for the Home schedule card - no EMS write, no switchday_ change
bool Thermostat::switch_program_toJson(JsonObject output, int8_t hc_id, int8_t program) const {
    if (!hasSwitchProg()) {
        return false;
    }

    std::shared_ptr<HeatingCircuit> hc;
    for (const auto & heating_circuit : heating_circuits_) {
        if (!heating_circuit || !heating_circuit->is_active() || heating_circuit->switch_type_ == 0) {
            continue;
        }
        if (hc_id < 0 || heating_circuit->hc_num() == static_cast<uint8_t>(hc_id)) {
            hc = heating_circuit;
            break;
        }
    }

    if (!hc) {
        return false;
    }

    char tag[8];
    snprintf(tag, sizeof(tag), "hc%u", hc->hc_num());
    output["hc"]       = hc->hc_num();
    output["tag"]      = tag;
    output["rc300"]    = isRC300(); // firmware model flag - UI must not guess from the device name
    output["absolute"] = hc->switch_absolute_;

    // program 1 = A, 2 = B, 0 = the selected one. "active" is the one the thermostat follows
    uint8_t active = (Helpers::hasValue(hc->program) && hc->program == 1) ? 2 : 1;
    if (program != 1 && program != 2) {
        program = active;
    }
    const uint8_t * raw = (program == active) ? hc->switchraw_ : hc->switchrawAlt_;
    output["program"]   = program;
    output["active"]    = active;
    output["programs"]  = is_fetch(hc->switch_type_alt_) ? 2 : 1; // the other program is dropped from the fetch list when it's answered empty
    output["loaded"]    = switchraw_days(raw);
    output["complete"]  = switchraw_complete(raw);
    // RC100: the modes are fixed, only the times can be written
    output["times_only"] = !isRC300() && !hc->switch_absolute_ && switchraw_fixed(raw);

    switch_days_toJson(output, raw, hc->switch_absolute_);

    return true;
}

// the 7 days of a program as JSON, shared by the heating circuits and hot water
// ww: hot water program 0x02FF has 2 = comfort, 3 = eco+ like dhw/modetype, the heating program the other way round #3622
void Thermostat::switch_days_toJson(JsonObject output, const uint8_t * raw, bool absolute, bool ww) const {
    JsonArray days = output["days"].to<JsonArray>();
    for (uint8_t day = 0; day < 7; day++) {
        const uint8_t * p        = raw + (day * 12);
        bool            received = false;
        for (uint8_t i = 0; i < 6; i++) {
            if (p[(i * 2) + 1] != 0xFE) {
                received = true;
                break;
            }
        }

        JsonObject dobj = days.add<JsonObject>();
        dobj["day"]     = FL_(enum_dayOfWeek)[day][0];
        JsonArray pts   = dobj["points"].to<JsonArray>();
        bool      any   = false;

        if (received) {
            for (uint8_t i = 0; i < 6; i++) {
                uint8_t mode = p[i * 2];
                uint8_t tim  = p[(i * 2) + 1];
                if (tim == 0xFE || tim == 0xFF || tim > 0x60) {
                    continue;
                }

                char mode_str[12];
                if (absolute) {
                    snprintf(mode_str, sizeof(mode_str), "%d.%d", mode / 2, (mode & 1) ? 5 : 0);
                } else if (mode == 0xFF) {
                    strlcpy(mode_str, FL_(on)[0], sizeof(mode_str));
                } else if (mode <= 3) {
                    strlcpy(mode_str, (ww ? FL_(enum_wwModeType) : FL_(enum_switchlevel))[mode][0], sizeof(mode_str));
                } else {
                    snprintf(mode_str, sizeof(mode_str), "%02X", mode);
                }

                const uint16_t minutes = static_cast<uint16_t>(tim) * 15;
                JsonObject     pt      = pts.add<JsonObject>();
                char           time_str[6];
                snprintf(time_str, sizeof(time_str), "%02u:%02u", minutes / 60, minutes % 60);
                pt["no"]      = i; // raw slot 0–5 (gaps possible - editor must write/clear by slot)
                pt["time"]    = time_str;
                pt["minutes"] = minutes;
                pt["mode"]    = mode_str;
                any           = true;
            }
        }

        dobj["empty"] = !any;
    }
}

// hot water (circ = false) or circulation pump (circ = true) program, same layout, levels only
bool Thermostat::switch_program_dhw_toJson(JsonObject output, bool circ) {
    if (!isRC300()) {
        return false;
    }

    auto dhw = dhw_circuit(0);
    if (dhw == nullptr) {
        return false;
    }

    const uint8_t * raw  = circ ? dhw->wwCircRaw_ : dhw->wwSwitchRaw_;
    const uint8_t   mode = circ ? dhw->wwCircMode_ : dhw->wwMode_;
    // the program the user edits: own program (RC300 and the like) or the automatic mode that follows it (BC400, UI800, HMC310)
    const bool newer = model() == EMSdevice::EMS_DEVICE_FLAG_BC400 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310;
    bool own;
    if (circ) {
        own = Helpers::hasValue(mode) && (newer ? (mode == 2 || mode == 3) : mode == 3);
    } else {
        own = Helpers::hasValue(mode) && mode == 4;
    }

    output["tag"]      = circ ? "circ" : "dhw";
    output["rc300"]    = true;
    output["absolute"] = false;
    output["program"]  = 1;
    output["active"]   = 1;
    output["own"]      = own;
    if (Helpers::hasValue(mode)) {
        output["mode"] = mode;
    }
    output["loaded"]   = switchraw_days(raw);
    output["complete"] = switchraw_complete(raw);
    switch_days_toJson(output, raw, false, true);
    return true;
}

bool Thermostat::switch_program_find(JsonObject output, int8_t hc_id, int8_t program, char target) {
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (!emsdevice || emsdevice->device_type() != EMSdevice::DeviceType::THERMOSTAT) {
            continue;
        }
        auto * thermostat = static_cast<Thermostat *>(emsdevice.get());
        if (target ? thermostat->switch_program_dhw_toJson(output, target == 'c') : thermostat->switch_program_toJson(output, hc_id, program)) {
            return true;
        }
    }
    return false;
}

// value: empty for the selected program, 1 (A) or 2 (B). Command::call holds devices_mutex_ for thermostat commands
bool Thermostat::command_switchprogram(const char * value, const int8_t id, JsonObject output) {
    int8_t program = 0;
    if (value && value[0]) {
        if (strcmp(value, "1") && strcmp(value, "2")) {
            return false;
        }
        program = value[0] - '0';
    }
    const int8_t hc_id = (id >= DeviceValueTAG::TAG_HC1 && id <= DeviceValueTAG::TAG_HC8) ? id : -1; // TAG_HC1 is 1
    return switch_program_find(output, hc_id, program, 0);
}

bool Thermostat::command_dhwswitchprogram(const char *, const int8_t, JsonObject output) {
    if (switch_program_find(output, -1, 0, 'd')) {
        return true;
    }
    output["message"] = "no hot water program";
    return false;
}

bool Thermostat::command_circswitchprogram(const char *, const int8_t, JsonObject output) {
    if (switch_program_find(output, -1, 0, 'c')) {
        return true;
    }
    output["message"] = "no circulation program";
    return false;
}

// one day, short enough for the 55-character value shown in the API, Web UI and MQTT
bool Thermostat::render_switchday(char * out, size_t len, const uint8_t * raw, uint8_t day, bool absolute, bool ww) const {
    if (out == nullptr || len < 12 || day > 6) {
        return false;
    }

    const uint8_t * p        = raw + (day * 12);
    bool            received = false;
    for (uint8_t i = 0; i < 6; i++) {
        if (p[(i * 2) + 1] != 0xFE) {
            received = true;
        }
    }

    if (!received) {
        return false;
    }

    const char * sday = FL_(enum_dayOfWeek)[day][0];
    char         full[96];
    char         compact[64];
    size_t       nf     = snprintf(full, sizeof(full), "%s", sday);
    size_t       nc     = snprintf(compact, sizeof(compact), "%s", sday);
    bool         any    = false;
    const char * abbr[] = {"o", "e", ww ? "c" : "+", ww ? "+" : "c"};

    for (uint8_t i = 0; i < 6; i++) {
        uint8_t mode = p[i * 2];
        uint8_t tim  = p[(i * 2) + 1];
        if (tim == 0xFE || tim == 0xFF || tim > 0x60) {
            continue;
        }

        char mode_full[12];
        char mode_short[8];
        if (absolute) {
            snprintf(mode_full, sizeof(mode_full), "%d.%d", mode / 2, (mode & 1) ? 5 : 0);
            strlcpy(mode_short, mode_full, sizeof(mode_short));
        } else if (mode == 0xFF) {
            strlcpy(mode_full, FL_(on)[0], sizeof(mode_full));
            strlcpy(mode_short, "n", sizeof(mode_short));
        } else if (mode <= 3) {
            strlcpy(mode_full, (ww ? FL_(enum_wwModeType) : FL_(enum_switchlevel))[mode][0], sizeof(mode_full));
            strlcpy(mode_short, abbr[mode], sizeof(mode_short));
        } else {
            snprintf(mode_full, sizeof(mode_full), "%02X", mode);
            strlcpy(mode_short, mode_full, sizeof(mode_short));
        }

        if (nf + 20 < sizeof(full)) {
            nf += snprintf(full + nf, sizeof(full) - nf, "%s%02d:%02d %s", any ? ", " : " ", tim / 4, (tim % 4) * 15, mode_full);
        }

        if (nc + 14 < sizeof(compact)) {
            // absolute form uses '=' so "06:0021.5" is unambiguous ("06:00=21.5")
            if (absolute) {
                nc += snprintf(compact + nc, sizeof(compact) - nc, " %02d:%02d=%s", tim / 4, (tim % 4) * 15, mode_short);
            } else {
                nc += snprintf(compact + nc, sizeof(compact) - nc, " %02d:%02d%s", tim / 4, (tim % 4) * 15, mode_short);
            }
        }

        any = true;
    }

    if (!any) {
        snprintf(out, len, "%s not_set", sday);
        return true;
    }

    const char * chosen = (strlen(full) < 55) ? full : compact;
    strlcpy(out, chosen, len);
    return out[0] != '\0';
}

// UI800/CS6800i (and the same RC300 ids): each point is [mode or temperature][time].
// time is 15-minute steps, 0x00 = 00:00 .. 0x60 = 24:00, 0xFF = point not used.
// The read arrives in blocks, so only the offset says where a byte belongs. #3520
void Thermostat::process_RC300Timer(const std::shared_ptr<const Telegram> & telegram) {
    uint8_t hc_num   = 0;
    bool    absolute = false;
    if (!switchprog_hc(telegram->type_id, hc_num, absolute)) {
        return;
    }

    auto hc = heating_circuit(hc_num);
    if (hc == nullptr) {
        return;
    }

    // the selected program is shown in switchtime, the other one is only kept
    const bool other = (telegram->type_id == hc->switch_type_alt_);
    if (telegram->type_id != hc->switch_type_ && !other) {
        return;
    }

    uint8_t * raw = other ? hc->switchrawAlt_ : hc->switchraw_;
    if (!store_switchraw(raw, telegram)) {
        return;
    }

    if (!other) {
        hc->switch_absolute_ = absolute;
        char text[sizeof(hc->switchtime1)];
        if (render_switchday(text, sizeof(text), hc->switchraw_, switch_day(hc->switchday_), absolute)) {
            has_update(hc->switchtime1, text, sizeof(hc->switchtime1));
        }
    }

    // complete: only re-read every ~10 minutes for changes made on the thermostat or in an app, our own writes update the raw data directly
    if (switchraw_complete(raw)) {
        slow_fetch(telegram->type_id);
    }
}

// 0x02FF hot water, 0x0309 circulation. Same 84-byte layout, levels only
void Thermostat::process_RC300wwTimer(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(0, true);
    if (dhw == nullptr) {
        return;
    }

    const bool circ = telegram->type_id == 0x0309;
    uint8_t *  raw  = circ ? dhw->wwCircRaw_ : dhw->wwSwitchRaw_;
    char *     text = circ ? dhw->wwCircSwitchTime_ : dhw->wwSwitchTime_;
    size_t     len  = circ ? sizeof(dhw->wwCircSwitchTime_) : sizeof(dhw->wwSwitchTime_);
    uint8_t    day  = switch_day(circ ? dhw->wwCircSwitchDay_ : dhw->wwSwitchDay_);
    if (!store_switchraw(raw, telegram)) {
        return;
    }

    char shown[64];
    if (render_switchday(shown, sizeof(shown), raw, day, false, true)) {
        has_update(text, shown, len);
    }

    if (switchraw_complete(raw)) {
        slow_fetch(telegram->type_id);
    }
}

// types 0x2AF ff
// RC300Summer(0x02AF), data: 00 28 00 00 3C 26 00 00 19 0F 00 (from a heatpump)
void Thermostat::process_RC300Summer(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->roominfluence, 0);
    has_update(telegram, hc->roominfl_factor, 1); // is * 10
    has_update(telegram, hc->offsettemp, 2);
    has_update(telegram, hc->solarInfl, 3);
    if (!is_received(summer2_typeids[hc->hc()]) && !has_summer3()) {
        has_update(telegram, hc->summertemp, 6);
        has_update(telegram, hc->summersetmode, 7);
    }

    // radiator or floor value, wait for 0x29B: process_RC300Curve() reads it again once the type is known #3626
    if (hc->heatingtype == 3) {
        has_update(telegram, hc->designtemp, 5);
    } else if (hc->heatingtype != EMS_VALUE_UINT8_NOTSET) {
        has_update(telegram, hc->designtemp, 4);
    }

    // minflowtemp could be in 8 or 13 #2969
    has_update(telegram, hc->minflowtemp, 13);
    has_update(telegram, hc->baseflowtemp, 8);
    has_update(telegram, hc->fastHeatup, 10);
    has_update(telegram, hc->comfortPointOffset, 11);
    has_update(telegram, hc->comfortPointTemp, 12);
}

// some UI800 (e.g. HMI800.2) don't send 0x470 and use the per-hc 0x471 ff instead, #3257
bool Thermostat::has_summer3() const {
    return model() == EMSdevice::EMS_DEVICE_FLAG_UI800 && is_received(0x470);
}

// monitor offset 20 is heating/off/cooling once this thermostat is known to be a heat pump.
// 0x470 covers every circuit. A single answered 0x471+ does too: hc2 may never reply to 0x472
// but still broadcasts its state in 0x2A6. #3097
bool Thermostat::has_hpoperatingstate() const {
    if (has_summer3()) {
        return true;
    }

    for (const uint16_t type_id : summer2_typeids) {
        if (is_received(type_id)) {
            return true;
        }
    }

    return false;
}

// type 0x470, only BC400/UI800
// (0x470), data: 01 0E 01 01 02 17 04 48
void Thermostat::process_RC300Summer3(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, hpoperatingmode, 0);
    has_update(telegram, summertemp, 1);
    has_update(telegram, heatondelay, 2);
    has_update(telegram, heatoffdelay, 3);
    has_update(telegram, instantstart, 4);
    has_update(telegram, coolstart, 5);
    has_update(telegram, coolondelay, 6);
    has_update(telegram, cooloffdelay, 7);
}

// types 0x471 ff summer2_typeids
// (0x473), data: 00 11 04 01 01 1C 08 04
void Thermostat::process_RC300Summer2(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    if (hc->statusbyte & 1) {
        has_update(telegram, hc->summersetmode, 0);
        has_update(hc->hpoperatingmode, EMS_VALUE_UINT8_NOTSET);
    } else {
        has_update(telegram, hc->hpoperatingmode, 0);
        has_update(hc->summersetmode, EMS_VALUE_UINT8_NOTSET);
    }

    has_update(telegram, hc->summertemp, 1);
    has_update(telegram, hc->heatondelay, 2);
    has_update(telegram, hc->heatoffdelay, 3);
    has_update(telegram, hc->instantstart, 4);
    has_update(telegram, hc->coolstart, 5);
    has_update(telegram, hc->coolondelay, 6);
    has_update(telegram, hc->cooloffdelay, 7);
}

// types 0x29B ff
// Thermostat(0x10) -> Me(0x0B), RC300Curves(0x29B), data: 01 01 00 FF FF 01 05 30 52
void Thermostat::process_RC300Curve(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_enumupdate(telegram, hc->controlmode, 0, 1); // 1-weather_compensated, 2-outside_footpoint,3-n/a, 4-room --  RC310
    const uint8_t heatingtype = hc->heatingtype;
    has_update(telegram, hc->heatingtype, 1); // 1=radiator, 2=convector, 3=floor
    // designtemp in 0x2AF depends on the type: read it again instead of waiting for the slow fetch #3626
    if (hc->heatingtype != heatingtype && hc->hc() < summer_typeids.size() && is_received(summer_typeids[hc->hc()])) {
        read_command(summer_typeids[hc->hc()], 4, 2);
    }
    has_update(telegram, hc->switchonoptimization, 4);
    has_update(telegram, hc->nofrostmode, 5); // 0-off, 1-room, 2-outdoor, 3-room & outdoor
    has_update(telegram, hc->nofrosttemp, 6);

    if (hc->heatingtype < 3) {
        has_update(telegram, hc->maxflowtemp, 8);
    } else {
        has_update(telegram, hc->maxflowtemp, 7);
    }
}

// types 0x31B
void Thermostat::process_RC300WWtemp(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(0, true);
    has_update(telegram, dhw->wwSetTemp_, 0);
    has_update(telegram, dhw->wwSetTempLow_, 1);
}

// type 02F5
// RC300WWmode(0x2F5), data: 01 FF 04 00 00 00 08 05 00 08 04 00 00 00 00 00 00 00 00 00 01
// RC300WWmode(0x2F6), data: 02 FF 04 00 00 00 08 05 00 08 04 00 00 00 00 00 00 00 00 00 01
void Thermostat::process_RC300WWmode(const std::shared_ptr<const Telegram> & telegram) {
    uint8_t circuit = 0;
    telegram->read_value(circuit, 0); // 00-no circuit, 01-boiler, 02-mixer
    auto dhw = dhw_circuit(telegram->type_id - 0x2F5, circuit != 0);
    if (dhw == nullptr) {
        // circuit 0: the thermostat has no such hot water circuit, stop asking every minute (#3549)
        if (telegram->offset == 0 && telegram->message_length > 0) {
            toggle_fetch(telegram->type_id, false);
        }
        return;
    }

    // circulation pump see: https://github.com/Th3M3/buderus_ems-wiki/blob/master/Einstellungen%20der%20Bedieneinheit%20RC310.md
    has_update(telegram, dhw->wwCircPump_, 1); // FF=off, 0=on ?

    if (model() == EMSdevice::EMS_DEVICE_FLAG_BC400 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310) {
        has_enumupdate(telegram, dhw->wwMode_, 2, {0, 5, 1, 2, 4});
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_R3000) {
        // https://github.com/emsesp/EMS-ESP32/pull/1722#discussion_r1582823521
        has_enumupdate(telegram, dhw->wwMode_, 2, {1, 2, 5}); // normal, comfort, eco+
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_CR120) {
        has_enumupdate(telegram, dhw->wwMode_, 2, {1, 2, 4}); // normal, comfort, auto
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        has_enumupdate(telegram, dhw->wwMode_, 2, {0, 2, 3}); // normal, on, auto
    } else {
        has_update(telegram, dhw->wwMode_, 2); // 0=off, 1=low, 2=high, 3=auto, 4=own prog, 5=eco+
    }

    has_update(telegram, dhw->wwCircMode_, 3); // 0=off, 1=on, 2=dhw prog (BC400+) / auto, 3=auto (BC400+) / own prog
    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC300V11) {
        uint8_t wwcd = (15 * dhw->wwChargeDuration_) % 256;
        if (telegram->read_value(wwcd, 10)) {
            has_update(dhw->wwChargeDuration_, (wwcd * 239) % 256);
        }
    } else {
        has_update(telegram, dhw->wwChargeDuration_, 10); // value in steps of 15 min
    }
    has_update(telegram, dhw->wwCharge_, 11);       // 0=off, 0xFF=on
    has_update(telegram, dhw->wwDisinfecting_, 5);  // 0=off, 0xFF=on
    has_update(telegram, dhw->wwDisinfectHour_, 6); // value in steps of 15 min
    has_update(telegram, dhw->wwDisinfectDay_, 7);  // 0-6 Day of week, 7 every day
    has_update(telegram, dhw->wwDailyHeating_, 8);  // 0=off, 0xFF=on
    has_update(telegram, dhw->wwDailyHeatTime_, 9); // value in steps of 15 min
}

// types 0x31D and 0x31E
// RC300WWmode2(0x31D), data: 00 00 09 07
void Thermostat::process_RC300WWmode2(const std::shared_ptr<const Telegram> & telegram) {
    auto dhw = dhw_circuit(telegram->type_id - 0x31D);
    if (dhw == nullptr) {
        return;
    }

    // 0x31D for WW system 1, 0x31E for WW system 2
    // pos 1 = holiday mode
    // pos 2 = current status of DHW setpoint
    // pos 3 = current status of DHW circulation pump
    has_update(telegram, dhw->wwExtra_, 0);    // 0=no, 1=yes
    has_update(telegram, dhw->wwModeType_, 8); // 0-off, 1-eco, 2-comfort, 3-eco+
}

// 0x23A damped outdoor temp
void Thermostat::process_RC300OutdoorTemp(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, dampedoutdoortemp2_, 0); // is *10
}

// 0x240 RC300 parameter, 0x0241 for CW100, see https://github.com/emsesp/EMS-ESP32/issues/2290
// RC300Settings(0x240), data: 26 00 03 00 00 00 00 00 FF 01 F6 06 FF 00 00 00 00 00 00 00 00 00 00
void Thermostat::process_RC300Settings(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, ibaCalIntTemperature_, 7);
    has_update(telegram, ibaDamping_, 8);
    has_enumupdate(telegram, ibaBuildingType_, 9, 1); // 1=light, 2=medium, 3=heavy
    has_update(telegram, ibaMinExtTemperature_, 10);
    has_update(telegram, hasSolar_, 13);
}

// 0x2CC - e.g. wwprio for  RC310 hcx parameter
void Thermostat::process_RC300Set2(const std::shared_ptr<const Telegram> & telegram) {
    // typeids are not in a row.  hc:0x2CC, hc2: 0x2CE  for RC310
    // telegram is either offset 3 with data length of 1 and values 0/1 (radiators) - 10 0B FF 03 01 CC 01 F6
    // or offset 0 with data length of 6 bytes - offset 3 values are 0x00 or 0xFF - 10 0B FF 00 01 CE FF 13 0A FF 1E 00 20

    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->wwprio, 3);
}

// 0x267 RC300 floordrying
void Thermostat::process_RC300Floordry(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, floordrystatus_, 0);
    has_update(telegram, floordrytemp_, 1);
}

// 0x269 - 0x26D  RC300 EMS+ holidaymodes 1 to 5
// special case R3000 only date in 0x269, CR50 only 0x043F
void Thermostat::process_RC300Holiday(const std::shared_ptr<const Telegram> & telegram) {
    if (telegram->offset || telegram->message_length < 6) {
        return;
    }

    char data[sizeof(vacation[0]) + 4];
    snprintf(data,
             sizeof(data),
             "%02d.%02d.%04d-%02d.%02d.%04d",
             telegram->message_data[2],
             telegram->message_data[1],
             telegram->message_data[0] + 2000,
             telegram->message_data[5],
             telegram->message_data[4],
             telegram->message_data[3] + 2000);
    has_update(vacation[0], data, sizeof(vacation[0]));
}

// https://github.com/emsesp/EMS-ESP32/issues/2735#issuecomment-3520124647
void Thermostat::process_PID(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    // Offset 0: Floorheating integral time in 10 min steps. Default is 25, range 16 to 32
    // Offset 1: HC radiator/convector intergral time in 1min steps. Default is 16, range 3 to 80
    // Offset 2: Heat Control characteristic as you figured out. Default is 3, Range 2-4
    // Offset 3: Optimized Pump run with on/off as you figured out
    if (hc->heatingtype == 3) {
        has_update(telegram, hc->inttimefloor, 0);
    } else if (hc->heatingtype != EMS_VALUE_UINT8_NOTSET) {
        has_update(telegram, hc->inttime, 1);
    }

    has_enumupdate(telegram, hc->heatingpid, 2, 2);
    has_update(telegram, hc->pumpopt, 3);
}

// 0x291 ff.  HP mode
// thermostat(0x10) -W-> Me(0x0B), HPMode(0x0291), data: 01 00 00 03 FF 00
void Thermostat::process_HPMode(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    const uint8_t control = hc->control;
    has_update(telegram, hc->control, 3);
    has_update(telegram, hc->hpmode, 5);

    // a remotetemp set before control was known, or the remote changed on the thermostat (#3539)
    if (hc->control != control && hc->remotetemp != HeatingCircuit::REMOTETEMP_OFF) {
        apply_remote(hc);
    }
}

// 0x416, see #3315
void Thermostat::process_auxHeaterMode(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, auxHeaterMode_, 2); // 0-off, 1-on, 2-auto
}

// 0x67B pool circuit on a MM100, see #3420
// Thermostat(0x10) -> All(0x00), ?(0x067B), data: FF 40
// offset 0: mode 0-off, 1-on, FF-auto; offset 1: flow temperature
void Thermostat::process_RC300Pool(const std::shared_ptr<const Telegram> & telegram) {
    uint8_t mode = 2; // not a valid mode, so read_value() returns true for every valid one
    if (telegram->read_value(mode, 0) && (mode <= 1 || mode == 0xFF)) {
        has_update(poolMode_, mode == 0xFF ? 2 : mode);
    }
    has_update(telegram, poolFlowTemp_, 1);
}

// 0x467 ff HP settings
void Thermostat::process_HPSet(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    // both cooling minimums are stored; hpminflowtemp keeps the one that matches the installed control (#3144, #3504)
    has_update(telegram, hc->hpminflowwith, 0);    // 7-35°C, with humidity sensor
    has_update(telegram, hc->hpminflowwithout, 1); // 7-35°C, without humidity sensor
    if (hc->control == 3 || hc->control == 6) {    // control with humidity
        has_update(telegram, hc->hpminflowtemp, 0);
    } else {
        has_update(telegram, hc->hpminflowtemp, 1);
    }

    // has_update(telegram, hc->roomtempoffset, 2); // 1-10K // not implemented, mentioned in #3144
    has_update(telegram, hc->roomtempdiff, 3); // 1-10K
    has_update(telegram, hc->dewoffset, 4);    // 2-10K

    // 0 = off, 0xFF = on. Stored as 0/1 so it publishes as a bool.
    // Seed must not be 0 or 0xFF: read_value() only returns true when the byte differs from the seed.
    uint8_t dew = 0x80;
    if (telegram->read_value(dew, 5) && (dew == 0 || dew == 0xFF)) {
        has_update(hc->dewpointcontrol, (uint8_t)(dew ? 1 : 0));
    }
}

// type 0x41 - data from the RC30 thermostat(0x10) - 14 bytes long
// RC30Monitor(0x41), data: 80 20 00 AC 00 00 00 02 00 05 09 00 AC 00
void Thermostat::process_RC30Monitor(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->selTemp, 1, 1); // is * 2, force as single byte
    has_update(telegram, hc->roomTemp, 2);

    add_ha_climate(hc);
}

// type 0xA7 - for reading the mode from the RC30 thermostat (0x10) and all the installation settings
// RC30Set(0xA7), data: 01 00 FF F6 01 06 00 01 0D 00 00 FF FF 01 02 02 02 00 00 05 1F 05 1F 01 0E 00 FF
// RC30Set(0xA7), data: 00 00 20 02 (offset 27)
void Thermostat::process_RC30Set(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, ibaLanguage_, 0);          // language on Thermostat: 0 german, 1 dutch, 2 french, 3 italian
    has_update(telegram, ibaCalIntTemperature_, 1); // offset int. temperature sensor, by * 0.1 Kelvin
    has_update(telegram, autodst_, 2);              // Automatic change Daylight Saving time: (0x00 = off, 0xFF = on)
    has_update(telegram, ibaBuildingType_, 4);      // building type: 0 = light, 1 = medium, 2 = heavy
    has_update(telegram, ibaClockOffset_, 10);      // offset (in sec) to clock, 0xff = -1 s, 0x02 = 2 s
    has_update(telegram, backlight_, 12);           // Keyboard lighting: (0x00 = off, 0xFF = on)
    has_update(telegram, mixingvalves_, 17);        // Number of Mixing Valves: (0x00=0, 0x01=1, 0x02=2)
    has_update(telegram, brightness_, 18);          // Screen brightness 0F=dark F1=light
    has_update(telegram, hc->mode, 23);
    has_update(telegram, hc->nofrosttemp, 24);  // Set Temperature when mode is Off / 10 (e.g.: 0x0F = 7.5 degrees Celsius)
    has_update(telegram, heatingpid_, 25);      // PID setting 00=1 01=2 02=3
    has_update(telegram, preheating_, 26);      // Preheating in the clock program: (0x00 = off, 0xFF = on)
    has_update(telegram, hc->tempautotemp, 28); // is * 2
    has_update(telegram, hc->manualtemp, 29);   // manualtemp is * 2
}

// type 0x40 (HC1) - for reading the operating mode from the RC30 thermostat (0x10)
// RC30Temp(0x40), data: 01 01 02 20 24 28 2A 1E 0E 00 01 5A 32 05 4B 2D 00 28 00 3C FF 11 00 05 00
void Thermostat::process_RC30Temp(const std::shared_ptr<const Telegram> & telegram) {
    // check to see we have a valid type. heating: 1 radiator, 2 convectors, 3 floors
    if (telegram->offset == 0 && telegram->message_data[0] == 0x00) {
        return;
    }

    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->heatingtype, 0); // 0- off, 1-radiator, 2-convector, 3-floor
    has_update(telegram, hc->controlmode, 1); // 0-outdoortemp, 1-roomtemp
    has_update(telegram, hc->nighttemp, 3);   // is * 2 (T1)
    has_update(telegram, hc->daylowtemp, 4);  // is * 2 (T2)
    has_update(telegram, hc->daymidtemp, 5);  // is * 2 (T3)
    has_update(telegram, hc->daytemp, 6);     // is * 2 (T4)
    has_update(telegram, hc->holidaytemp, 7); // is * 2
}

// type 0x3E (HC1), 0x48 (HC2), 0x52 (HC3), 0x5C (HC4) - data from the RC35 thermostat (0x10) - 16 bytes
void Thermostat::process_RC35Monitor(const std::shared_ptr<const Telegram> & telegram) {
    // Check if heatingciruit is active, see https://github.com/emsesp/EMS-ESP32/issues/786
    // roomtemp is measured value or 7D00 on active hc's, zero on inactive
    uint16_t active = 0;
    if (!telegram->read_value(active, 3)) {
        return;
    }

    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->selTemp, 2, 1); // is * 2, force to single byte, is 0 in summermode
    has_update(telegram, hc->roomTemp, 3);   // is * 10 - or 0x7D00 if thermostat is mounted on boiler

    has_bitupdate(telegram, hc->modetype, 1, 1);
    has_bitupdate(telegram, hc->summermode, 1, 0);
    has_bitupdate(telegram, hc->holidaymode, 0, 5);

    has_update(telegram, hc->targetflowtemp, 14);

    add_ha_climate(hc);
}

// type 0x3D (HC1), 0x47 (HC2), 0x51 (HC3), 0x5B (HC4) - Working Mode Heating - for reading the mode from the RC35 thermostat (0x10)
void Thermostat::process_RC35Set(const std::shared_ptr<const Telegram> & telegram) {
    // check to see we have a valid type. heating: 1 radiator, 2 convectors, 3 floors, 4 room supply
    if (telegram->offset == 0 && telegram->message_data[0] == 0x00) {
        return;
    }

    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    has_update(telegram, hc->heatingtype, 0);   // 0- off, 1-radiator, 2-convector, 3-floor
    has_update(telegram, hc->nighttemp, 1);     // is * 2
    has_update(telegram, hc->daytemp, 2);       // is * 2
    has_update(telegram, hc->holidaytemp, 3);   // is * 2
    has_update(telegram, hc->roominfluence, 4); // is * 1
    has_update(telegram, hc->offsettemp, 6);    // is * 2
    has_update(telegram, hc->mode, 7);          // night, day, auto

    has_update(telegram, hc->switchonoptimization, 19); // 0xFF for on

    has_update(telegram, hc->wwprio, 21);         // 0xFF for on
    has_update(telegram, hc->summertemp, 22);     // is * 1
    has_update(telegram, hc->nofrosttemp, 23);    // is * 1
    has_update(telegram, hc->nofrostmode, 28);    // 0-off, 1-outdoor, 2-roomtemp 5°C
    has_update(telegram, hc->flowtempoffset, 24); // is * 1, only in mixed circuits
    has_update(telegram, hc->reducemode, 25);     // 0-nofrost, 1-reduce, 2-roomhold, 3-outdoorhold
    has_update(telegram, hc->control, 26);        // 0-off, 1-RC20 (remote), 2-RC35
    has_update(telegram, hc->controlmode, 33);    // 0-outdoortemp, 1-roomtemp
    has_update(telegram, hc->tempautotemp, 37);
    has_update(telegram, hc->noreducetemp, 38);  // outdoor temperature for no reduce
    has_update(telegram, hc->reducetemp, 39);    // temperature for off/reduce
    has_update(telegram, hc->vacreducetemp, 40); // temperature for off/reduce in vacations
    has_update(telegram, hc->vacreducemode, 41); // vacations reduce mode
    has_update(telegram, hc->minflowtemp, 16);

    // RC35 stores values for floorheating in different position
    if (hc->heatingtype == 3 && model() == EMSdevice::EMS_DEVICE_FLAG_RC35) {
        has_update(telegram, hc->designtemp, 36);  // is * 1
        has_update(telegram, hc->maxflowtemp, 35); // is * 1
    } else {                                       // radiator/convector
        has_update(telegram, hc->designtemp, 17);  // is * 1
        has_update(telegram, hc->maxflowtemp, 15); // is * 1
    }

    setValueEnum(&hc->heatingtype, hc->control == 1 ? FL_(enum_heatingtype2) : FL_(enum_heatingtype));
}

// type 0x3F (HC1), 0x49 (HC2), 0x53 (HC3), 0x5D (HC4) - timer setting
void Thermostat::process_RC35Timer(const std::shared_ptr<const Telegram> & telegram) {
    auto hc = heating_circuit(telegram);
    if (hc == nullptr) {
        return;
    }

    uint8_t prog = telegram->type_id == timer_typeids[hc->hc()] ? 0 : 1;
    if ((telegram->message_length == 2 && telegram->offset < 83 && !(telegram->offset & 1))
        || (!telegram->offset && telegram->message_length > 1 && !prog && !strlen(hc->switchtime1))
        || (!telegram->offset && telegram->message_length > 1 && prog && !strlen(hc->switchtime2))) {
        char    data[sizeof(hc->switchtime1)];
        uint8_t no   = telegram->offset / 2;
        uint8_t day  = telegram->message_data[0] >> 5;
        uint8_t on   = model() == EMSdevice::EMS_DEVICE_FLAG_RC30 ? telegram->message_data[0] & 7 : telegram->message_data[0] & 1;
        uint8_t time = telegram->message_data[1];

        // we use EN settings for the day abbreviation
        auto sday = (FL_(enum_dayOfWeek)[day][0]);
        if (day == 7) {
            snprintf(data, sizeof(data), "%02d not_set", no);
        } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
            snprintf(data, sizeof(data), "%02d %s %02d:%02d T%d", no, sday, time / 6, 10 * (time % 6), on);
        } else {
            snprintf(data, sizeof(data), "%02d %s %02d:%02d %s", no, sday, time / 6, 10 * (time % 6), on ? "on" : "off");
        }

        if (!prog) {
            strlcpy(hc->switchtime1, data, sizeof(hc->switchtime1));
            has_update(hc->switchtime1); // always publish
        } else {
            strlcpy(hc->switchtime2, data, sizeof(hc->switchtime2));
            has_update(hc->switchtime2);
            if (is_fetch(telegram->type_id)) {
                toggle_fetch(telegram->type_id, false);
            }
        }
    }

    has_update(telegram, hc->program, 84); // 0 .. 10, 0-userprogram 1, 10-userprogram 2
    has_update(telegram, hc->pause, 85);   // time in hours
    has_update(telegram, hc->party, 86);   // time in hours

    // vacation dates are in positions 87 to 92
    if (telegram->offset <= 87 && (telegram->offset + telegram->message_length) > 92) {
        const uint8_t pos = 87 - telegram->offset;
        if ((pos + 5) < EMS_MAX_TELEGRAM_MESSAGE_LENGTH) {
            char data[sizeof(hc->vacation) + 4]; // avoid compiler warning
            snprintf(data,
                     sizeof(data),
                     "%02d.%02d.%04d-%02d.%02d.%04d",
                     telegram->message_data[pos],
                     telegram->message_data[pos + 1],
                     telegram->message_data[pos + 2] + 2000,
                     telegram->message_data[pos + 3],
                     telegram->message_data[pos + 4],
                     telegram->message_data[pos + 5] + 2000);
            has_update(hc->vacation, data, sizeof(hc->vacation));
        }
    }

    // holiday dates are in positions 93 to 98
    if (telegram->offset <= 93 && (telegram->offset + telegram->message_length) > 98) {
        const uint8_t pos = 93 - telegram->offset;
        if ((pos + 5) < EMS_MAX_TELEGRAM_MESSAGE_LENGTH) {
            char data[sizeof(hc->holiday) + 4]; // avoid compiler warning
            snprintf(data,
                     sizeof(data),
                     "%02d.%02d.%04d-%02d.%02d.%04d",
                     telegram->message_data[pos],
                     telegram->message_data[pos + 1],
                     telegram->message_data[pos + 2] + 2000,
                     telegram->message_data[pos + 3],
                     telegram->message_data[pos + 4],
                     telegram->message_data[pos + 5] + 2000);
            has_update(hc->holiday, data, sizeof(hc->holiday));
        }
    }
}

// type 0x9A (HC1)
void Thermostat::process_RC30Vacation(const std::shared_ptr<const Telegram> & telegram) {
    if ((telegram->offset + telegram->message_length) > 57) {
        return;
    }

    static uint8_t vacation_telegram[57] = {0}; // make a copy of the whole telegram to access blocks
    memcpy(&vacation_telegram[telegram->offset], telegram->message_data, telegram->message_length);
    for (uint8_t index = 0, pos = 0; index < 8; index++, pos += 7) {
        char data[sizeof(vacation[0]) + 4]; // avoid compiler warning
        snprintf(data,
                 sizeof(data),
                 "%02d.%02d.%04d-%02d.%02d.%04d",
                 vacation_telegram[1 + pos],
                 vacation_telegram[2 + pos],
                 vacation_telegram[3 + pos] + 2000,
                 vacation_telegram[4 + pos],
                 vacation_telegram[5 + pos],
                 vacation_telegram[6 + pos] + 2000);
        if (vacation_telegram[1 + pos]) { // data is set (day >  0)
            has_update(vacation[index], data, sizeof(vacation[0]));
        }
    }
}

// process_RCTime - type 0x06 - date and time from a thermostat - 12 or 15 bytes long
void Thermostat::process_RCTime(const std::shared_ptr<const Telegram> & telegram) {
    if (telegram->offset > 0 || telegram->message_length < 8) {
        return;
    }

    if (hasSwitchProg()) {
        refresh_switchdays();
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_EASY) {
        return; // not supported
    }

    static uint8_t setTimeRetry = 0;
    uint8_t        dst          = 0xFE;
    bool           use_dst      = !telegram->read_value(dst, 9) || dst == 0xFF;
    if ((telegram->message_data[7] & 0x0C) && has_command(&dateTime_)) { // date and time not valid
        if (setTimeRetry < 3) {
            if (!use_dst) {
                set_datetime("ntp", 0); // set from NTP without dst
            } else {
                set_datetime("ntp", -1); // set from NTP
            }

            setTimeRetry++;
        }

        return;
    }

    // check clock
    time_t now  = time(nullptr);
    bool   sync = false;
    EMSESP::esp32React.getNTPSettingsService()->read([&](const NTPSettings & settings) { sync = settings.thermostat_sync != 0; });
    struct tm tm_buf;
    Helpers::thermostat_localtime(now, tm_buf); // in the thermostat's zone
    tm * tm_     = &tm_buf;
    bool tset_   = tm_->tm_year > 110;                       // year 2010 and up, time is valid
    tm_->tm_year = (telegram->message_data[0] & 0x7F) + 100; // IVT
    tm_->tm_mon  = telegram->message_data[1] - 1;
    tm_->tm_mday = telegram->message_data[3];
    tm_->tm_hour = telegram->message_data[2];
    tm_->tm_min  = telegram->message_data[4];
    tm_->tm_sec  = telegram->message_data[5];
    if (use_dst) {
        tm_->tm_isdst = telegram->message_data[7] & 0x01;
    }

    // render date to DD.MM.YYYY HH:MM and publish
    char newdatetime[sizeof(dateTime_)];
    strftime(newdatetime, sizeof(dateTime_), "%d.%m.%Y %H:%M", tm_);
    has_update(dateTime_, newdatetime, sizeof(dateTime_));

    bool   ivtclock = (telegram->message_data[0] & 0x80) == 0x80; // dont sync ivt-clock, #439
    time_t ttime    = Helpers::thermostat_mktime(*tm_);           // make thermostat time, it decides summer time
    // correct thermostat clock if we have valid ntp time, and could write the command
    if (sync && !ivtclock && tset_ && EMSESP::system_.ntp_connected() && !EMSESP::system_.readonly_mode() && has_command(&dateTime_)) {
        int difference = difftime(now, ttime);
        if (difference > 15 || difference < -15) {
            if (setTimeRetry < 3) {
                if (!use_dst) {
                    set_datetime("ntp", 0); // set from NTP without dst
                    LOG_INFO("thermostat time correction %d seconds from ntp, ignoring dst", difference);
                } else {
                    set_datetime("ntp", -1); // set from NTP
                    LOG_INFO("thermostat time correction %d seconds from ntp", difference);
                }

                setTimeRetry++;
            }
        } else {
            setTimeRetry = 0;
        }
    }
#ifndef EMSESP_STANDALONE
    if (!tset_ && tm_->tm_year > 110) { // emsesp clock not set, but thermostat clock
        struct timeval newnow = {.tv_sec = ttime, .tv_usec = 0};
#if CONFIG_IDF_TARGET_ESP32C3
        // unknown how to set time on C3
#else
        settimeofday(&newnow, nullptr);
        LOG_INFO("ems-esp time set from thermostat");
#endif
    }
#endif
}

// process_RCError - type 0xA2 - error message - 14 bytes long
// 10 00 A2 00 41 32 32 03 30 00 02 00 00 00 00 00 00 02 CRC
//              A  2  2  816
void Thermostat::process_RCError(const std::shared_ptr<const Telegram> & telegram) {
    if (telegram->offset > 0 || telegram->message_length < 5) {
        return;
    }

    telegram->read_value(errorNumber_, 3);
    char code[sizeof(errorCode_)];
    code[0] = telegram->message_data[0];
    code[1] = telegram->message_data[1];
    code[2] = telegram->message_data[2];
    snprintf(&code[3], sizeof(code) - 3, "(%d)", errorNumber_);
    has_update(errorCode_, code, sizeof(errorCode_));
}

// 0x12 and 0x13 error log
// RCErrorMessage(0x12), data: 32 32 03 30 95 0A 0A 15 18 00 01 19 32 32 03 30 95 0A 09 05 18 00 01 19 31 38 03
// RCErrorMessage(0x12), data: 39 95 08 09 0F 19 00 01 17 64 31 03 34 95 07 10 08 00 00 01 70 (offset 27)
void Thermostat::process_RCErrorMessage(const std::shared_ptr<const Telegram> & telegram) {
    if (telegram->offset > 0 || telegram->message_length < 11) {
        return;
    }

    // data: displaycode(2), errornumber(2), year, month, hour, day, minute, duration(2), src-addr
    if (telegram->message_data[4] & 0x80) { // valid date
        static uint32_t lastCodeDate_ = 0;  // last code date
        uint16_t        codeNo        = EMS_VALUE_UINT16_NOTSET;
        char            code[4]       = {(char)telegram->message_data[0], (char)telegram->message_data[1], 0, 0};
        // 2-digit-codes needs to be prefixed with A to match faultcodes
        if (code[0] >= '0' && code[0] <= '9' && code[1] >= '0' && code[1] <= '9') {
            code[2] = code[1];
            code[1] = code[0];
            code[0] = 'A';
        }
        telegram->read_value(codeNo, 2);
        uint16_t year     = (telegram->message_data[4] & 0x7F) + 2000;
        uint8_t  month    = telegram->message_data[5];
        uint8_t  day      = telegram->message_data[7];
        uint8_t  hour     = telegram->message_data[6];
        uint8_t  min      = telegram->message_data[8];
        uint16_t duration = EMS_VALUE_INT16_NOTSET;
        uint32_t date     = (year - 2000) * 535680UL + month * 44640UL + day * 1440UL + hour * 60 + min;
        telegram->read_value(duration, 9);
        // store only the newest code from telegrams 12 and 13
        if (date > lastCodeDate_) {
            lastCodeDate_ = date;
            char newCode[sizeof(lastCode_)];
            snprintf(newCode, sizeof(newCode), "%s(%d) %02d.%02d.%d %02d:%02d (%d min)", code, codeNo, day, month, year, hour, min, duration);
            has_update(lastCode_, newCode, sizeof(lastCode_));
        }
    }
}

// 0xBF - active fault: bytes 5-7 display code (ASCII), bytes 8-9 code number (BE); 0 = none
// https://github.com/emsesp/EMS-ESP32/issues/3475
void Thermostat::process_ErrorMessageBF(const std::shared_ptr<const Telegram> & telegram) {
    if (telegram->offset == 0 && telegram->message_length >= 10) {
        uint16_t codeNo = EMS_VALUE_UINT16_NOTSET;
        telegram->read_value(codeNo, 8);
        if (Helpers::hasValue(codeNo) && codeNo != 0) {
            char code[4] = {0};
            code[0]      = telegram->message_data[5];
            code[1]      = telegram->message_data[6];
            code[2]      = telegram->message_data[7];
            if (std::isprint(code[0]) && std::isprint(code[1]) && std::isprint(code[2])) {
                char newCode[sizeof(errorCode_)];
                snprintf(newCode, sizeof(newCode), "%s(%d)", code, codeNo);
                has_update(errorCode_, newCode, sizeof(errorCode_));
            }
        } else {
            has_update(errorCode_, "", sizeof(errorCode_));
            lastCodeDate_ = 0;
            lastCodeOpen_ = false;
            lastCodeNo_   = 0;
        }
    }

    // refresh first three error-history records
    EMSESP::send_read_request(0xC0, device_id(), 0, 20);
    EMSESP::send_read_request(0xC0, device_id(), 20, 20);
    EMSESP::send_read_request(0xC0, device_id(), 40, 20);
}

// Prefer open (active) faults over finished ones when ranking lastcode - #3475
bool Thermostat::update_lastCode(const char * code, uint16_t codeNo, uint32_t date, bool is_open) {
    bool take = false;
    if (is_open) {
        take = !lastCodeOpen_ || date >= lastCodeDate_;
    } else if (lastCodeOpen_) {
        // finished entry replaces open only when it is the same fault resolving, not an older
        // entry with the same code (the history is read newest first)
        take = (codeNo == lastCodeNo_ && date >= lastCodeDate_);
    } else {
        take = date > lastCodeDate_;
    }

    if (!take) {
        return false;
    }

    lastCodeDate_ = date;
    lastCodeOpen_ = is_open;
    lastCodeNo_   = codeNo;
    has_update(lastCode_, code, sizeof(lastCode_));
    return true;
}

// 0xC0 error log for RC300; records are 20 bytes (offsets 0, 20, 40, ...)
void Thermostat::process_RCErrorMessage2(const std::shared_ptr<const Telegram> & telegram) {
    if ((telegram->offset % 20) != 0 || telegram->message_length < 20) {
        return;
    }

    uint8_t  code[4] = {telegram->message_data[5], telegram->message_data[6], telegram->message_data[7], 0};
    uint16_t codeNo  = telegram->message_data[8] * 256 + telegram->message_data[9];
    uint16_t year    = (telegram->message_data[10] & 0x7F) + 2000;
    uint8_t  month   = telegram->message_data[11];
    uint8_t  day     = telegram->message_data[13];
    uint8_t  hour    = telegram->message_data[12];
    uint8_t  min     = telegram->message_data[14];
    uint16_t year1   = (telegram->message_data[15] & 0x7F) + 2000;
    uint8_t  month1  = telegram->message_data[16];
    uint8_t  day1    = telegram->message_data[18];
    uint8_t  hour1   = telegram->message_data[17];
    uint8_t  min1    = telegram->message_data[19];
    if (!isprint(code[0]) || !isprint(code[1]) || !isprint(code[2])) {
        return;
    }

    char     buf[sizeof(lastCode_)] = {0};
    uint32_t date                   = 0;
    bool     is_open                = false;

    if (year == 2000) { // no clock
        uint32_t min2 = 65536UL * telegram->message_data[11] + 256UL * telegram->message_data[12] + telegram->message_data[13];
        snprintf(buf, sizeof(buf), "%s(%d) %d min", code, codeNo, min2);
        date = min2;
    } else if (year1 == 2000) {
        // no end date - error still persists (BC400 0xC0 does not set 0x80 on year bytes) - #3475
        is_open = true;
        date    = (year - 2000) * 535680UL + month * 44640UL + day * 1440UL + hour * 60 + min;
        snprintf(buf, sizeof(buf), "%s(%d) %02d.%02d.%d %02d:%02d - now", code, codeNo, day, month, year, hour, min);
    } else {
        date = (year1 - 2000) * 535680UL + month1 * 44640UL + day1 * 1440UL + hour1 * 60 + min1;
        snprintf(buf, sizeof(buf), "%s(%d) %02d.%02d.%d %02d:%02d-%02d.%02d.%d %02d:%02d", code, codeNo, day, month, year, hour, min, day1, month1, year1, hour1, min1);
    }

    update_lastCode(buf, codeNo, date, is_open);
}

/*
 *
 * *** settings ***
 *
 */

// hp mode RC300
bool Thermostat::set_roomtempdiff(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (Helpers::value2number(value, v)) {
        write_command(hp_typeids[hc->hc()], 3, v, hp_typeids[hc->hc()]);
        return true;
    }

    return false;
}

bool Thermostat::set_dewoffset(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (Helpers::value2number(value, v)) {
        write_command(hp_typeids[hc->hc()], 4, v, hp_typeids[hc->hc()]);
        return true;
    }

    return false;
}

bool Thermostat::set_hpminflowtemp(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (Helpers::value2temperature(value, v)) {
        if (hc->control == 3 || hc->control == 6) { // remotes with humidity
            write_command(hp_typeids[hc->hc()], 0, v, hp_typeids[hc->hc()]);
        } else {
            write_command(hp_typeids[hc->hc()], 1, v, hp_typeids[hc->hc()]);
        }

        return true;
    }

    return false;
}

bool Thermostat::set_hpminflow(const char * value, const int8_t id, const uint8_t offset) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (!Helpers::value2temperature(value, v, false, 7, 35)) {
        return false;
    }

    write_command(hp_typeids[hc->hc()], offset, v, hp_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_hpminflowwith(const char * value, const int8_t id) {
    return set_hpminflow(value, id, 0);
}

bool Thermostat::set_hpminflowwithout(const char * value, const int8_t id) {
    return set_hpminflow(value, id, 1);
}

// 0 = off, 0xFF = on
bool Thermostat::set_dewpointcontrol(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    bool v;
    if (!Helpers::value2bool(value, v)) {
        return false;
    }

    write_command(hp_typeids[hc->hc()], 5, v ? 0xFF : 0, hp_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_hpmode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t v;
    if (!Helpers::value2enum(value, v, FL_(enum_hpmode))) {
        return false;
    }

    write_command(hpmode_typeids[hc->hc()], 5, v, hpmode_typeids[hc->hc()]);
    return true;
}

// 0xBB Hybrid pump
bool Thermostat::set_hybridStrategy(const char * value, const int8_t id) {
    uint8_t v;
    if (!Helpers::value2enum(value, v, FL_(enum_hybridStrategy))) {
        return false;
    }

    write_command(0xBB, 12, v + 1, 0xBB);
    return true;
}

bool Thermostat::set_switchOverTemp(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2temperature(value, v)) {
        return false;
    }

    write_command(0xBB, 13, v, 0xBB);
    return true;
}

bool Thermostat::set_energyCostRatio(const char * value, const int8_t id) {
    float v;
    if (!Helpers::value2float(value, v)) {
        return false;
    }

    write_command(0xBB, 14, (uint8_t)(v * 10), 0xBB);
    return true;
}

bool Thermostat::set_fossileFactor(const char * value, const int8_t id) {
    float v;
    if (!Helpers::value2float(value, v)) {
        return false;
    }

    write_command(0xBB, 15, (uint8_t)(v * 10), 0xBB);
    return true;
}

bool Thermostat::set_electricFactor(const char * value, const int8_t id) {
    float v;
    if (!Helpers::value2float(value, v)) {
        return false;
    }

    write_command(0xBB, 16, (uint8_t)(v * 10), 0xBB);
    return true;
}

bool Thermostat::set_delayBoiler(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0xBB, 18, v, 0xBB);
    return true;
}

bool Thermostat::set_tempDiffBoiler(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2temperature(value, v, true)) {
        return false;
    }

    write_command(0xBB, 19, v, 0xBB);
    return true;
}

bool Thermostat::set_pvEnableWw(const char * value, const int8_t id) {
    bool v;
    if (Helpers::value2bool(value, v)) {
        write_command(0x23E, 3, v ? 0xFF : 0, 0x23E);
        return true;
    }

    return false;
}

bool Thermostat::set_pvRaiseHeat(const char * value, const int8_t id) {
    int v;
    if (Helpers::value2number(value, v)) {
        write_command(0x23E, 0, v, 0x23E);
        return true;
    }

    return false;
}

bool Thermostat::set_pvLowerCool(const char * value, const int8_t id) {
    int v;
    if (Helpers::value2number(value, v)) {
        write_command(0x23E, 5, v, 0x23E);
        return true;
    }

    return false;
}

// 0xA5 - Set minimum external temperature
bool Thermostat::set_minexttemp(const char * value, const int8_t id) {
    int mt;
    if (!Helpers::value2temperature(value, mt)) {
        return false;
    }

    if ((model() == EMSdevice::EMS_DEVICE_FLAG_RC20_N) || (model() == EMSdevice::EMS_DEVICE_FLAG_RC25)) {
        write_command(0xAD, 14, mt, 0xAD);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        write_command(0x241, 10, mt, 0x241);
    } else if (isRC300()) {
        write_command(0x240, 10, mt, 0x240);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        write_command(0x11E, 16, mt, 0x11E);
    } else {
        write_command(EMS_TYPE_IBASettings, 5, mt, EMS_TYPE_IBASettings);
    }

    return true;
}

// 0xA5/0xA7 - Clock offset
bool Thermostat::set_clockoffset(const char * value, const int8_t id) {
    int co;
    if (!Helpers::value2number(value, co)) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30Settings, 10, co, EMS_TYPE_RC30Settings);
    } else {
        write_command(EMS_TYPE_IBASettings, 12, co, EMS_TYPE_IBASettings);
    }

    return true;
}

// 0xA5/0xA7 - Calibrate internal temperature
bool Thermostat::set_calinttemp(const char * value, const int8_t id) {
    float ct;
    if (!Helpers::value2temperature(value, ct, true)) {
        return false;
    }

    auto t = (int8_t)(ct * 10);
    LOG_DEBUG("Calibrating internal temperature to %d.%d C", t / 10, t < 0 ? -t % 10 : t % 10);

    if (device_id() >= 0x38 && device_id() <= 0x3F) { // remote thermostats RC100H, CR10, ...
        write_command(0x273 + device_id() - 0x38, 0, t, 0x273 + device_id() - 0x38);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        write_command(0xB0, 0, t, 0xB0);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30Settings, 1, t, EMS_TYPE_RC30Settings);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        write_command(0x241, 7, t, 0x241);
    } else if (isRC300()) {
        write_command(0x240, 7, t, 0x240);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        write_command(0x11E, 8, t, 0x11E);
    } else {
        write_command(EMS_TYPE_IBASettings, 2, t, EMS_TYPE_IBASettings);
    }

    return true;
}

// 0xA5 - Set the display settings, RC30_N
bool Thermostat::set_display(const char * value, const int8_t id) {
    uint8_t ds;
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (Helpers::value2enum(value, ds, FL_(enum_ibaMainDisplayJ), {1, 2, 3, 6})) {
            write_command(0x11E, 1, ds, 0x11E);
            return true;
        }
    } else {
        if (Helpers::value2enum(value, ds, FL_(enum_ibaMainDisplay))) {
            write_command(EMS_TYPE_IBASettings, 0, ds, EMS_TYPE_IBASettings);
            return true;
        }
    }

    return false;
}

// 0x11E - Junkers date format
bool Thermostat::set_dateformat(const char * value, const int8_t id) {
    uint8_t df;
    if (!Helpers::value2enum(value, df, FL_(enum_ibaDateFormatJ))) {
        return false;
    }

    write_command(0x11E, 5, df + 1, 0x11E);
    return true;
}

// 0x11E - Junkers display contrast in %, 25..75 in steps of 2.5, sent as raw value 10..30
bool Thermostat::set_contrast(const char * value, const int8_t id) {
    float ct;
    if (!Helpers::value2float(value, ct) || ct < 25 || ct > 75) {
        return false;
    }

    write_command(0x11E, 0, (uint8_t)(ct / 2.5f + 0.5f), 0x11E);
    return true;
}

// 0xA7 - Set Screen brightness
bool Thermostat::set_brightness(const char * value, const int8_t id) {
    int bo;
    if (!Helpers::value2number(value, bo, -15, 15)) {
        return false;
    }

    write_command(EMS_TYPE_RC30Settings, 18, bo, EMS_TYPE_RC30Settings);

    return true;
}

// thermostat/hc<x>/remotetemp
// value of -1 (or out of 0..100) to turn off; HA number stays stateful at -1.0
bool Thermostat::set_remotetemp(const char * value, const int8_t id) {
    float f;
    if (!Helpers::value2temperature(value, f)) {
        return false;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    Roomctrl::received(hc->hc());
    int16_t bus_temp;
    if (f > 100 || f < 0) {
        hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF;
        bus_temp       = EMS_VALUE_INT16_NOTSET;
    } else {
        hc->remotetemp = (int16_t)(f * 10);
        bus_temp       = hc->remotetemp;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS && !has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        Roomctrl::set_remotetemp(Roomctrl::FB10, hc->hc(), bus_temp); // FB10
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N) {
        Roomctrl::set_remotetemp(Roomctrl::RC20, hc->hc(), bus_temp); // RC20
    } else if (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        return apply_remote(hc);
    }

    return true;
}

// RC300/RC100: hand remotetemp and remotehum to the room controller emulation, as the remote set in control (0x0291)
bool Thermostat::apply_remote(const std::shared_ptr<HeatingCircuit> & hc) {
    const int16_t bus_temp = (hc->remotetemp == HeatingCircuit::REMOTETEMP_OFF) ? EMS_VALUE_INT16_NOTSET : hc->remotetemp;

    uint8_t type;
    switch (hc->control) {
    case 0: // no remote fitted, emulate an RC200
    case 1:
        type = Roomctrl::RC200;
        break;
    case 2:
        type = Roomctrl::RC100;
        break;
    case 3:
        type = Roomctrl::RC100H;
        break;
    case 5:
        type = Roomctrl::RC120RF;
        break;
    case 6:
        type = Roomctrl::RT800;
        break;
    case EMS_VALUE_UINT8_NOTSET:
        // control isn't read yet, process_HPMode applies the values. A remote restored after a restart keeps its type (#3539)
        type = Roomctrl::type(hc->hc());
        if (type == Roomctrl::NONE) {
            return true;
        }
        break;
    default:
        hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF;
        Roomctrl::set_remotetemp(0, hc->hc(), EMS_VALUE_INT16_NOTSET); // unknown remote set, switch off
        return false;
    }

    Roomctrl::set_remotetemp(type, hc->hc(), bus_temp);
    if (bus_temp != EMS_VALUE_INT16_NOTSET && (type == Roomctrl::RC100H || type == Roomctrl::RC120RF || type == Roomctrl::RT800)) {
        Roomctrl::set_remotehum(type, hc->hc(), hc->remotehum);
    }
    return true;
}

void Thermostat::remote_timeout(const uint8_t hc_mask) {
    for (const auto & hc : heating_circuits_) {
        if (hc_mask & (1 << hc->hc())) {
            has_update(hc->remotetemp, HeatingCircuit::REMOTETEMP_OFF);
        }
    }
}

bool Thermostat::set_remotehum(const char * value, const int8_t id) {
    int h;
    if (!Helpers::value2number(value, h)) {
        return false;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    if (h > 100 || h < 0) {
        hc->remotehum = EMS_VALUE_UINT8_NOTSET;
    } else {
        hc->remotehum = h;
    }

    if (hc->control == EMS_VALUE_UINT8_NOTSET && (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        // control isn't read yet, process_HPMode applies the value. A remote restored after a restart keeps its type (#3539)
        const uint8_t type = Roomctrl::type(hc->hc());
        if (type == Roomctrl::RC100H || type == Roomctrl::RC120RF || type == Roomctrl::RT800) {
            Roomctrl::set_remotehum(type, hc->hc(), hc->remotehum);
        }
        return true;
    } else if (hc->control == 3) {
        Roomctrl::set_remotehum(Roomctrl::RC100H, hc->hc(), hc->remotehum); // RC100H
        return true;
    } else if (hc->control == 5) {
        Roomctrl::set_remotehum(Roomctrl::RC120RF, hc->hc(), hc->remotehum);
        return true;
    } else if (hc->control == 6) {
        Roomctrl::set_remotehum(Roomctrl::RT800, hc->hc(), hc->remotehum);
        return true;
    }

    Roomctrl::set_remotehum(Roomctrl::RC100H, hc->hc(), EMS_VALUE_UINT8_NOTSET); // RC100H
    return false;
}

// 0xA5/0xA7 - Set the building settings
bool Thermostat::set_building(const char * value, const int8_t id) {
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        int i;
        if (Helpers::value2number(value, i, 0, 100)) {
            write_command(0x11E, 17, i / 10, 0x11E);
            return true;
        }

        return false;
    }

    uint8_t bd;
    if (!Helpers::value2enum(value, bd, FL_(enum_ibaBuildingType))) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        write_command(0x241, 9, bd + 1, 0x241);
    } else if (isRC300()) {
        write_command(0x240, 9, bd + 1, 0x240);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30Settings, 4, bd, EMS_TYPE_RC30Settings);
    } else {
        write_command(EMS_TYPE_IBASettings, 6, bd, EMS_TYPE_IBASettings);
    }

    return true;
}

// 0xB0/0xA7 - Set RC10 heating pid
bool Thermostat::set_heatingpid(const char * value, const int8_t id) {
    uint8_t pid;
    if (!Helpers::value2enum(value, pid, FL_(enum_PID))) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        write_command(0xB0, 6, pid, 0xB0);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30Settings, 25, pid, EMS_TYPE_RC30Settings);
    } else if (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        auto hc = heating_circuit(id);
        if (hc == nullptr) {
            return false;
        }

        write_command(set2_typeids[hc->hc()], 2, pid + 2, set2_typeids[hc->hc()]);
    }

    return true;
}

bool Thermostat::set_pumpopt(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    bool b;
    if (Helpers::value2bool(value, b)) {
        write_command(set2_typeids[hc->hc()], 3, b ? 0xFF : 0, set2_typeids[hc->hc()]);
        return true;
    }

    return false;
}

bool Thermostat::set_inttime(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (Helpers::value2number(value, v)) {
        write_command(set2_typeids[hc->hc()], 1, v, set2_typeids[hc->hc()]);
        return true;
    }

    return false;
}

bool Thermostat::set_inttimefloor(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (Helpers::value2number(value, v)) {
        write_command(set2_typeids[hc->hc()], 0, v / 10, set2_typeids[hc->hc()]);
        return true;
    }

    return false;
}

// 0xA5 and 0x0240- Set the damping settings
bool Thermostat::set_damping(const char * value, const int8_t id) {
    bool dmp;
    if (Helpers::value2bool(value, dmp)) {
        if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
            write_command(0x241, 8, dmp ? 0xFF : 0, 0x241);
        } else if (isRC300()) {
            write_command(0x240, 8, dmp ? 0xFF : 0, 0x240);
        } else {
            write_command(EMS_TYPE_IBASettings, 21, dmp ? 0xFF : 0, EMS_TYPE_IBASettings);
        }

        return true;
    }

    return false;
}

// 0x0241- Set solar
bool Thermostat::set_solar(const char * value, const int8_t) {
    bool b;
    if (Helpers::value2bool(value, b)) {
        if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
            write_command(0x241, 13, b ? 0xFF : 0, 0x241);
        } else {
            write_command(0x240, 13, b ? 0xFF : 0, 0x240);
        }

        return true;
    }

    return false;
}

// 0xA5/0xA7 Set the language settings
bool Thermostat::set_language(const char * value, const int8_t id) {
    uint8_t lg;

    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (!Helpers::value2enum(value, lg, FL_(enum_ibaLanguageJ))) {
            return false;
        }

        write_command(0x11E, 3, lg, 0x11E);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        if (!Helpers::value2enum(value, lg, FL_(enum_ibaLanguage_RC30))) {
            return false;
        }

        write_command(EMS_TYPE_RC30Settings, 0, lg, EMS_TYPE_RC30Settings);
    } else {
        if (!Helpers::value2enum(value, lg, FL_(enum_ibaLanguage))) {
            return false;
        }

        write_command(EMS_TYPE_IBASettings, 1, lg, EMS_TYPE_IBASettings);
    }

    return true;
}

// Set the control-mode for hc 0-off, 1-RC20, 2-RC3x
bool Thermostat::set_control(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t ctrl;
    // Junkers
    // 1-FB10, 2-FB100
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS && !has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        if (Helpers::value2enum(value, ctrl, FL_(enum_j_control))) {
            hc->control = ctrl; // set in advance, dont wait for verify
            write_command(set_typeids[hc->hc()], 1, ctrl);
            return true;
        }

        // BC400
        // 1-RC100, 2-RC100H, 3-RC200
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_BC400) {
        if (Helpers::value2enum(value, ctrl, FL_(enum_control2))) {
            write_command(hpmode_typeids[hc->hc()], 3, ctrl);
            hc->control = ctrl; // set in advance, dont wait for verify
            if (hc->remotetemp >= 0 && ctrl > 0) {
                if (ctrl == 2) {
                    Roomctrl::set_remotetemp(Roomctrl::RC100, hc->hc(), hc->remotetemp);
                } else if (ctrl == 3) {
                    Roomctrl::set_remotetemp(Roomctrl::RC100H, hc->hc(), hc->remotetemp);
                } else if (ctrl == 5) {
                    Roomctrl::set_remotetemp(Roomctrl::RC120RF, hc->hc(), hc->remotetemp); // RC120
                } else if (ctrl == 6) {
                    Roomctrl::set_remotetemp(Roomctrl::RT800, hc->hc(), hc->remotetemp);
                } else {
                    hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF;
                    Roomctrl::set_remotetemp(0, hc->hc(), EMS_VALUE_INT16_NOTSET);
                }
            }

            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_UI800) {
        if (Helpers::value2enum(value, ctrl, FL_(enum_control3))) {
            write_command(hpmode_typeids[hc->hc()], 3, ctrl);
            hc->control = ctrl; // set in advance, dont wait for verify
            if (hc->remotetemp >= 0 && ctrl > 0) {
                if (ctrl == 6) {
                    Roomctrl::set_remotetemp(Roomctrl::RT800, hc->hc(), hc->remotetemp);
                } else {
                    hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF;
                    Roomctrl::set_remotetemp(0, hc->hc(), EMS_VALUE_INT16_NOTSET);
                }
            }

            return true;
        }

        // RC100 or RC300
        // 1-RC200, 2-RC100, 3-RC100H
    } else if (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        if (Helpers::value2enum(value, ctrl, FL_(enum_control1))) {
            write_command(hpmode_typeids[hc->hc()], 3, ctrl);
            hc->control = ctrl; // set in advance, dont wait for verify
            if (hc->remotetemp >= 0 && ctrl > 0) {
                if (ctrl == 1) {
                    Roomctrl::set_remotetemp(Roomctrl::RC200, hc->hc(), hc->remotetemp);
                } else if (ctrl == 2) {
                    Roomctrl::set_remotetemp(Roomctrl::RC100, hc->hc(), hc->remotetemp);
                } else if (ctrl == 3) {
                    Roomctrl::set_remotetemp(Roomctrl::RC100H, hc->hc(), hc->remotetemp);
                } else {
                    hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF;
                    Roomctrl::set_remotetemp(0, hc->hc(), EMS_VALUE_INT16_NOTSET);
                }

                // Roomctrl::set_remotetemp(ctrl == 1 ? Roomctrl::RC200 : ctrl == 3 ? Roomctrl::RC100H : Roomctrl::RC100, hc->hc(), hc->remotetemp);
            }

            return true;
        }
    } else if (Helpers::value2enum(value, ctrl, FL_(enum_control))) {
        write_command(set_typeids[hc->hc()], EMS_OFFSET_RC35Set_control, ctrl);
        hc->control = ctrl; // set in advance, dont wait for verify
        return true;
    }

    return false;
}

// Set sensor for Junkers, 1-external (from remote), 2-internal, 3-minimum value from int/ext
bool Thermostat::set_roomsensor(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t ctrl;
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS && !has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        if (Helpers::value2enum(value, ctrl, FL_(enum_roomsensor))) {
            write_command(set_typeids[hc->hc()], 9, ctrl + 1);
            return true;
        }
    }

    return false;
}

// sets the thermostat ww working mode, where mode is a string, ems and ems+
bool Thermostat::set_wwmode(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    uint8_t set;

    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode3))) {
            return false;
        }

        write_command(0xB0, 2, set, 0xB0);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_BC400 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310) {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode4), {0, 5, 1, 2, 4})) { // off, eco+, eco, comfort, auto
            return false;
        }

        write_command(0x02F5 + dhw->offset(), 2, set, 0x02F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_CR120) {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode6), {0, 2, 4})) { // normal, comfort, auto
            return false;
        }

        write_command(0x02F5 + dhw->offset(), 2, set, 0x02F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode2), {0, 2, 3})) { // off, on, auto
            return false;
        }

        write_command(0x02F5 + dhw->offset(), 2, set, 0x02F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_R3000) { // Rego3000 - https://github.com/emsesp/EMS-ESP32/issues/1692
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode5), {1, 2, 5})) {
            return false;
        }

        write_command(0x02F5 + dhw->offset(), 2, set, 0x02F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC300 || model() == EMSdevice::EMS_DEVICE_FLAG_RC300V11) {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode))) {
            return false;
        }

        write_command(0x02F5 + dhw->offset(), 2, set, 0x02F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode3))) {
            return false;
        }

        write_command(EMS_TYPE_RC30wwSettings, 0, set, EMS_TYPE_RC30wwSettings);
    } else {
        if (!Helpers::value2enum(value, set, FL_(enum_wwMode2))) {
            return false;
        }

        write_command(EMS_TYPE_wwSettings, 2, set, EMS_TYPE_wwSettings);
    }

    return true;
}

//Set ww when thermostat mode is off (RC30)
bool Thermostat::set_wwwhenmodeoff(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(EMS_TYPE_RC30wwSettings, 1, b ? 0xFF : 0x00, EMS_TYPE_RC30wwSettings);

    return true;
}

// Set ww temperature, ems+
bool Thermostat::set_wwtemp(const char * value, const int8_t id) {
    int t = 0;
    if (!Helpers::value2temperature(value, t, false, 0, 90)) {
        return false;
    }

    write_command(0x031B, 0, t, 0x031B);

    return true;
}

// Set ww low temperature, ems+
bool Thermostat::set_wwtemplow(const char * value, const int8_t id) {
    int t;
    if (!Helpers::value2temperature(value, t)) {
        return false;
    }

    write_command(0x031B, 1, t, 0x031B);

    return true;
}

// Set ww charge RC300, ems+
bool Thermostat::set_wwcharge(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    if ((model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS)) {
        // see https://github.com/emsesp/EMS-ESP32/discussions/2860#discussioncomment-15395821
        if (dhw->id() == DeviceValueTAG::TAG_DHW2) {
            write_command(0x0115, 2, b ? 0xFF : 0, 0x01D3);
        } else {
            uint16_t data = b ? 0xFFFF : 0;
            write_command(0x0115, 0, (uint8_t *)&data, 2, 0x01D3);
        }
    } else {
        write_command(0x02F5 + dhw->offset(), 11, b ? 0xFF : 0x00, 0x02F5 + dhw->offset());
    }

    return true;
}

// Set ww charge duration in steps of 15 min, ems+
bool Thermostat::set_wwchargeduration(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    int t;
    if (!Helpers::value2number(value, t)) {
        return false;
    }

    t = (t + 8) / 15;
    if (model() == EMS_DEVICE_FLAG_RC300V11) { // V11 see #3318
        // thermostat accepts external writes only up to 255 min, the modulo encoding for higher values is ignored
        if (15 * t > 255) {
            return false;
        }
        t = 15 * t;
    }

    write_command(0x2F5 + dhw->offset(), 10, t, 0x02F5 + dhw->offset());
    return true;
}

// set ww prio
bool Thermostat::set_wwprio(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    if (isRC300()) {
        write_command(set2_typeids[hc->hc()], 3, b ? 0xFF : 0x00, set2_typeids[hc->hc()]);
    } else {
        write_command(set_typeids[hc->hc()], 21, b ? 0xFF : 0x00, set_typeids[hc->hc()]);
    }

    return true;
}

// set cooling
bool Thermostat::set_cooling(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(set_typeids[hc->hc()], 28, b ? 0x01 : 0x00, set_typeids[hc->hc()]);
    return true;
}

// set cooling delays
bool Thermostat::set_coolondelay(const char * value, const int8_t id) {
    float f;
    if (!Helpers::value2float(value, f)) {
        return false;
    }

    if (has_summer3()) {
        write_command(0x470, 6, (uint8_t)(f * 4), 0x470);
        return true;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    write_command(summer2_typeids[hc->hc()], 6, (uint8_t)f, summer2_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_cooloffdelay(const char * value, const int8_t id) {
    float f;
    if (!Helpers::value2float(value, f)) {
        return false;
    }

    if (has_summer3()) {
        write_command(0x470, 7, (uint8_t)(f * 4), 0x470);
        return true;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    write_command(summer2_typeids[hc->hc()], 7, (uint8_t)f, summer2_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_switchProgMode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if (!Helpers::value2enum(value, set, FL_(enum_switchProgMode))) {
        return false;
    }

    write_command(set_typeids[hc->hc()], 19, set + 1, set_typeids[hc->hc()]);
    return true;
}

// sets the thermostat ww circulation working mode, where mode is a string
bool Thermostat::set_wwcircmode(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    uint8_t set;

    if (isRC300() || (model() == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        if (model() == EMSdevice::EMS_DEVICE_FLAG_BC400 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310) {
            if (!Helpers::value2enum(value, set, FL_(enum_wwCircMode2))) {
                return false;
            }
        } else if (!Helpers::value2enum(value, set, FL_(enum_wwCircMode))) {
            return false;
        }

        write_command(0x02F5 + dhw->offset(), 3, set, 0x02F5 + dhw->offset());
        return true;
    }

    if (!Helpers::value2enum(value, set, FL_(enum_wwMode2))) {
        return false;
    }

    write_command(EMS_TYPE_wwSettings, 3, set, EMS_TYPE_wwSettings);

    return true;
}

bool Thermostat::set_wwDailyHeating(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x2F5 + dhw->offset(), 8, b ? 0xFF : 0x00, 0x2F5 + dhw->offset());
    return true;
}

bool Thermostat::set_wwDailyHeatTime(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    int set;
    if (!Helpers::value2number(value, set)) {
        return false;
    }

    if (isRC300() || (model() == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        uint8_t t = (set + 8) / 15;
        if (t > 95) {
            return false;
        }

        write_command(0x2F5 + dhw->offset(), 9, t, 0x2F5 + dhw->offset());
    }

    return true;
}

bool Thermostat::set_wwDisinfect(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    if (isRC300() || (model() == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        write_command(0x2F5 + dhw->offset(), 5, b ? 0xFF : 0x00, 0x2F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30wwSettings, 2, b ? 0xFF : 0x00, EMS_TYPE_RC30wwSettings);
    } else {
        write_command(0x37, 4, b ? 0xFF : 0x00, 0x37);
    }

    return true;
}

bool Thermostat::set_wwDisinfectDay(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    uint8_t set;
    if (!Helpers::value2enum(value, set, FL_(enum_dayOfWeek))) {
        return false;
    }

    if (isRC300() || (model() == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        write_command(0x2F5 + dhw->offset(), 7, set, 0x2F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30wwSettings, 3, set, EMS_TYPE_RC30wwSettings);
    } else {
        write_command(0x37, 5, set, 0x37);
    }

    return true;
}

bool Thermostat::set_wwDisinfectHour(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    int set;
    if (isRC300() || (model() == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        if (!Helpers::value2number(value, set, 0, 1431)) {
            return false;
        }

        write_command(0x2F5 + dhw->offset(), 6, (set + 8) / 15, 0x2F5 + dhw->offset());
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        if (!Helpers::value2number(value, set, 0, 23)) {
            return false;
        }

        write_command(EMS_TYPE_RC30wwSettings, 4, set, EMS_TYPE_RC30wwSettings);
    } else {
        if (!Helpers::value2number(value, set, 0, 23)) {
            return false;
        }

        write_command(0x37, 6, set, 0x37);
    }

    return true;
}

bool Thermostat::set_wwMaxTemp(const char * value, const int8_t id) {
    int t;
    if (!Helpers::value2temperature(value, t, false, 0, 90)) {
        return false;
    }

    write_command(0x37, 8, t, 0x37);

    return true;
}

bool Thermostat::set_wwOneTimeKey(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x37, 9, b ? 0xFF : 0x00, 0x37);

    return true;
}

// for RC10, 0xB0 or RC30, 0xA7
bool Thermostat::set_backlight(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        write_command(EMS_TYPE_RC30Settings, 12, b ? 0xFF : 0x00, EMS_TYPE_RC30Settings);
    } else {
        write_command(0xB0, 1, b ? 0xFF : 0x00, 0xB0);
    }

    return true;
}

bool Thermostat::set_autodst(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(EMS_TYPE_RC30Settings, 2, b ? 0xFF : 0x00, EMS_TYPE_RC30Settings);

    return true;
}

bool Thermostat::set_preheating(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(EMS_TYPE_RC30Settings, 26, b ? 0xFF : 0x00, EMS_TYPE_RC30Settings);

    return true;
}

bool Thermostat::set_mixingvalves(const char * value, const int8_t id) {
    int m;
    if (!Helpers::value2number(value, m, 0, 2)) {
        return false;
    }

    write_command(EMS_TYPE_RC30Settings, 17, m, EMS_TYPE_RC30Settings);

    return true;
}

bool Thermostat::set_wwProgMode(const char * value, const int8_t id) {
    uint8_t set;
    if (!Helpers::value2enum(value, set, FL_(enum_wwProgMode))) {
        return false;
    }

    write_command(0x37, 0, set ? 0xFF : 0x00, 0x37);

    return true;
}

bool Thermostat::set_wwCircProg(const char * value, const int8_t id) {
    uint8_t set;
    if (!Helpers::value2enum(value, set, FL_(enum_wwProgMode))) {
        return false;
    }

    write_command(0x37, 1, set ? 0xFF : 0x00, 0x37);

    return true;
}

bool Thermostat::parse_holiday(const char * value, uint8_t (&data)[6]) {
    if (value == nullptr || strlen(value) != 21) {
        return false;
    }
    for (uint8_t i = 0; i < 21; i++) {
        const char c  = value[i];
        const bool ok = i == 10 ? (c == '-' || c == '+') : (i == 2 || i == 5 || i == 13 || i == 16) ? c == '.' : (c >= '0' && c <= '9');
        if (!ok) {
            return false;
        }
    }
    const auto num = [value](uint8_t pos, uint8_t digits) {
        int n = 0;
        for (uint8_t i = 0; i < digits; i++) {
            n = n * 10 + value[pos + i] - '0';
        }
        return n;
    };
    // the year is stored from 2000, the thousands digit is ignored
    const int d[6] = {num(0, 2), num(3, 2), num(7, 3), num(11, 2), num(14, 2), num(18, 3)};
    if (!d[0] || d[0] > 31 || !d[1] || d[1] > 12 || d[2] > 255 || !d[3] || d[3] > 31 || !d[4] || d[4] > 12 || d[5] > 255) {
        return false;
    }
    for (uint8_t i = 0; i < 6; i++) {
        data[i] = static_cast<uint8_t>(d[i]);
    }
    return true;
}

// set the holiday or vacations as string dd.mm.yyyy-dd.mm.yyyy
bool Thermostat::set_holiday(const char * value, const int8_t id, const bool vacation) {
    auto hc = heating_circuit(id);

    uint8_t data[6];
    if (!parse_holiday(value, data)) {
        return false;
    }

    if (!vacation || value[10] == '+') { // + for compatibility
        if (hc) {
            write_command(timer_typeids[hc->hc()], 93, data, 6, timer_typeids[hc->hc()]);

        } else {
            write_command(0x38, 93, data, 6, 0x38); // dhw
            write_command(0x39, 93, data, 6, 0);    // circ, no validate
        }
    } else {
        if (hc) {
            write_command(timer_typeids[hc->hc()], 87, data, 6, timer_typeids[hc->hc()]);
        } else {
            write_command(0x38, 87, data, 6, 0x38); // dhw
            write_command(0x39, 87, data, 6, 0);    // circ
        }
    }

    return true;
}

// set vacations as string dd.mm.yyyy-dd.mm.yyyy
// RC30 and rego 3000
bool Thermostat::set_RC30Vacation(const char * value, const int8_t id) {
    uint8_t data[6];
    if (!parse_holiday(value, data)) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_R3000) {
        write_command(0x269, 0, data, 6, 0x269);
        return true;
    }

    // RC30
    write_command(0xA9, 1 + 7 * (id - 1), data, 6, 0x9A);
    return true;
}

// set R3000 holiday as string dd.mm.yyyy-dd.mm.yyyy
// RC30 and rego 3000 and CR50
bool Thermostat::set_R3000Holiday(const char * value, const int8_t id) {
    uint8_t date[6];
    if (!parse_holiday(value, date)) {
        return false;
    }
    uint8_t data[6] = {date[2], date[1], date[0], date[5], date[4], date[3]}; // year, month, day

    if (model() == EMSdevice::EMS_DEVICE_FLAG_R3000) {
        write_command(0x269, 0, data, 6, 0x269);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        write_command(0x43F, 0, data, 6, 0x43F);
    }

    return true;
}

// set pause in hours
bool Thermostat::set_pause(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    if (value == nullptr) {
        read_command(timer_typeids[hc->hc()], 85, 1);
        return true;
    }

    int hrs = 0;
    if (!Helpers::value2number(value, hrs)) {
        return false;
    }

    write_command(timer_typeids[hc->hc()], 85, hrs);

    return true;
}

// set partymode in hours
bool Thermostat::set_party(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);

    if (hc == nullptr) {
        return false;
    }

    if (value == nullptr) {
        read_command(timer_typeids[hc->hc()], 86, 1);
        return true;
    }

    int hrs = 0;
    if (!Helpers::value2number(value, hrs)) {
        return false;
    }

    write_command(timer_typeids[hc->hc()], 86, hrs);

    return true;
}

bool Thermostat::set_absent(const char * value, const int8_t) {
    bool b;
    if (Helpers::value2bool(value, b)) {
        write_command(0x16E, 0, b ? 0xFF : 0, 0x16E);
        return true;
    }

    return false;
}

bool Thermostat::set_redthreshold(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    float t;
    if (Helpers::value2temperature(value, t)) {
        write_command(set_typeids[hc->hc()], 20, (int8_t)(t * 2), set_typeids[hc->hc()]);
        return true;
    }

    return false;
}

bool Thermostat::set_solarinfl(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    float t;
    if (Helpers::value2temperature(value, t)) {
        write_command(summer_typeids[hc->hc()], 3, (int8_t)t, summer_typeids[hc->hc()]);
        return true;
    }

    return false;
}

bool Thermostat::set_auxHeaterMode(const char * value, const int8_t) {
    uint8_t v;
    if (Helpers::value2enum(value, v, FL_(enum_wwMode2))) {
        write_command(0x614, 2, v, 0x614);
        return true;
    }

    return false;
}

bool Thermostat::set_poolMode(const char * value, const int8_t) {
    uint8_t v;
    if (Helpers::value2enum(value, v, FL_(enum_wwMode2))) {
        write_command(0x67B, 0, v == 2 ? 0xFF : v, 0x67B);
        return true;
    }

    return false;
}

bool Thermostat::set_poolFlowTemp(const char * value, const int8_t) {
    int v;
    if (Helpers::value2temperature(value, v)) {
        write_command(0x67B, 1, v, 0x67B);
        return true;
    }

    return false;
}

// set date&time as string dd.mm.yyyy-hh:mm:ss-dw-dst or "NTP" for setting to internet-time
// dw - day of week (0..6), dst- summertime (0/1)
// id is ignored
bool Thermostat::set_datetime(const char * value, const int8_t id) {
    uint8_t data[8];
    if (!Helpers::ems_datetime(value, id, data)) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        data[6]++;   // Junkers use 1-7 for day of the week
        data[7] = 0; // no dst setting
    }

    // LOG_INFO("Setting date and time: %02d.%02d.2%03d-%02d:%02d:%02d-%d-%d", data[3], data[1], data[0], data[2], data[4], data[5], data[6], data[7]);
    write_command(EMS_TYPE_time, 0, data, 8, EMS_TYPE_time);

    return true;
}

// set RC300 roominfluence factor
bool Thermostat::set_roominfl_factor(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    float val;
    if (!Helpers::value2float(value, val)) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        // offset 6 is nighttemp on FR100/FR120
        if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
            return false;
        }

        write_command(set_typeids[hc->hc()], 6, (uint8_t)((val + 5) / 10));

    } else {
        write_command(summer_typeids[hc->hc()], 1, (uint8_t)(val * 10));
    }

    return true;
}

// set Junkers roominfluence mode
bool Thermostat::set_roominfl_mode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    // offset 7 is daytemp on FR100/FR120
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS && has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        return false;
    }

    uint8_t val;
    if (!Helpers::value2enum(value, val, FL_(enum_roominfluence))) {
        return false;
    }

    write_command(set_typeids[hc->hc()], 7, (uint8_t)val);

    return true;
}

// FR100/FR120 Anpassungsfaktor I (offset 1, 0..100%) and Verstärkungsfaktor V (offset 2, 40..100%).
// The telegram byte is the percentage divided by 5.
bool Thermostat::set_junkers_factor(const char * value, const int8_t id, const uint8_t offset, const int min_percent) {
    if (!has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        return false;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    float val;
    if (!Helpers::value2float(value, val)) {
        return false;
    }

    int percent = (int)((val + 2.0f) / 5.0f) * 5; // nearest 5%
    if (percent < min_percent || percent > 100) {
        return false;
    }

    write_command(set_typeids[hc->hc()], offset, (uint8_t)(percent / 5), set_typeids[hc->hc()]);
    return true;
}

// sets the thermostat working mode
bool Thermostat::set_mode(const char * value, const int8_t id) {
    if ((value == nullptr) || (strlen(value) >= 20)) {
        return false;
    }

    // first determine which enum we are using
    const char * const ** mode_list = nullptr; // points to a translated list of modes
    switch (model()) {
    case EMSdevice::EMS_DEVICE_FLAG_RC10:
        mode_list = FL_(enum_mode6);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20:
    case EMSdevice::EMS_DEVICE_FLAG_RC30:
        mode_list = FL_(enum_mode2);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20_N:
    case EMSdevice::EMS_DEVICE_FLAG_RC25:
    case EMSdevice::EMS_DEVICE_FLAG_RC30_N:
    case EMSdevice::EMS_DEVICE_FLAG_RC35:
        mode_list = FL_(enum_mode3);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_BC400:
    case EMSdevice::EMS_DEVICE_FLAG_UI800:
    case EMSdevice::EMS_DEVICE_FLAG_CR120:
        mode_list = FL_(enum_mode2);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC300:
    case EMSdevice::EMS_DEVICE_FLAG_RC100:
    case EMSdevice::EMS_DEVICE_FLAG_R3000:
    case EMSdevice::EMS_DEVICE_FLAG_HMC310:
    case EMSdevice::EMS_DEVICE_FLAG_RC300V11:
        mode_list = FL_(enum_mode);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_JUNKERS:
        mode_list = FL_(enum_mode4);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_CRF:
        mode_list = FL_(enum_mode5);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_CR11:
        mode_list = FL_(enum_mode7);
        break;
    default:
        return false;
    }

    uint8_t enum_index = 0;

    // check for the mode being a full string name or single digit
    // if not found, try the HA mode list if HA is enabled
    if (!Helpers::value2enum(value, enum_index, mode_list)) {
        mode_list = FL_(enum_mode_ha);
        if (!Mqtt::ha_enabled() || !Helpers::value2enum(value, enum_index, mode_list)) {
            return false; // not found
        }
    }

    // compare the english string
    auto mode = mode_list[enum_index][0];
    if (!strcmp(mode, FL_(auto)[0])) {
        return set_mode_n(HeatingCircuit::Mode::AUTO, id);
    }

    if (!strcmp(mode, FL_(off)[0])) {
        return set_mode_n(HeatingCircuit::Mode::OFF, id);
    }

    if (!strcmp(mode, FL_(manual)[0])) {
        return set_mode_n(HeatingCircuit::Mode::MANUAL, id);
    }

    if (!strcmp(mode, FL_(day)[0])) {
        return set_mode_n(HeatingCircuit::Mode::DAY, id);
    }

    if (!strcmp(mode, FL_(night)[0])) {
        return set_mode_n(HeatingCircuit::Mode::NIGHT, id);
    }

    if (!strcmp(mode, FL_(heat)[0])) {
        return set_mode_n(HeatingCircuit::Mode::HEAT, id);
    }

    if (!strcmp(mode, FL_(nofrost)[0])) {
        return set_mode_n(HeatingCircuit::Mode::NOFROST, id);
    }

    if (!strcmp(mode, FL_(eco)[0])) {
        return set_mode_n(HeatingCircuit::Mode::ECO, id);
    }

    if (!strcmp(mode, FL_(holiday)[0])) {
        return set_mode_n(HeatingCircuit::Mode::HOLIDAY, id);
    }

    if (!strcmp(mode, FL_(comfort)[0])) {
        return set_mode_n(HeatingCircuit::Mode::COMFORT, id);
    }

    return false; // not found
}

// Set the thermostat working mode
// mode is HeatingCircuit::Mode
bool Thermostat::set_mode_n(const uint8_t mode, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t  set_mode_value, offset;
    uint8_t  hc_p            = hc->hc();
    uint16_t set_typeid      = set_typeids[hc_p];
    uint16_t validate_typeid = set_typeid;

    // set the value to send via EMS depending on the mode type
    switch (mode) {
    case HeatingCircuit::Mode::NIGHT:
    case HeatingCircuit::Mode::OFF:
        set_mode_value = 0;
        break;
    case HeatingCircuit::Mode::DAY:
    case HeatingCircuit::Mode::HEAT:
    case HeatingCircuit::Mode::MANUAL:
    case HeatingCircuit::Mode::NOFROST:
        set_mode_value = 1;
        break;
    default: // AUTO & ECO
        set_mode_value = 2;
        break;
    }

    uint8_t model_ = model();
    switch (model_) {
    case EMSdevice::EMS_DEVICE_FLAG_CR11:
        offset = 10;
        if (set_mode_value) {
            if (hc->selTemp > 0) {
                return true;
            }

            set_mode_value = 50; // set selTemp to 5 degrees
        }

        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC10:
        offset          = 0;
        validate_typeid = 0xB1;
        set_typeid      = 0xB2;
        if (mode == HeatingCircuit::Mode::NOFROST || mode == HeatingCircuit::Mode::OFF) {
            set_mode_value = 1;
        } else if (mode == HeatingCircuit::Mode::NIGHT) {
            set_mode_value = 2;
        } else { // DAY
            set_mode_value = 4;
        }

        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20:
        offset = EMS_OFFSET_RC20Set_mode;
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20_N: // ES72
    case EMSdevice::EMS_DEVICE_FLAG_RC25:
        offset = EMS_OFFSET_RC20_2_Set_mode;
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30:
        offset = EMS_OFFSET_RC30Set_mode;
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC35:
    case EMSdevice::EMS_DEVICE_FLAG_RC30_N:
        offset = EMS_OFFSET_RC35Set_mode;
        break;
    case EMSdevice::EMS_DEVICE_FLAG_BC400:
    case EMSdevice::EMS_DEVICE_FLAG_UI800:
    case EMSdevice::EMS_DEVICE_FLAG_CR120:
        offset = EMS_OFFSET_RCPLUSSet_mode_new;
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC300:
    case EMSdevice::EMS_DEVICE_FLAG_RC100:
    case EMSdevice::EMS_DEVICE_FLAG_R3000:
    case EMSdevice::EMS_DEVICE_FLAG_HMC310:
    case EMSdevice::EMS_DEVICE_FLAG_RC300V11:
        offset         = EMS_OFFSET_RCPLUSSet_mode;
        set_mode_value = set_mode_value == 2 ? 0xFF : 0;
        break;
    case EMSdevice::EMS_DEVICE_FLAG_JUNKERS:
        if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
            offset = EMS_OFFSET_JunkersSetMessage2_set_mode;
        } else {
            offset = EMS_OFFSET_JunkersSetMessage_set_mode;
        }

        // validate_typeid = monitor_typeids[hc_p];
        if (mode == HeatingCircuit::Mode::NOFROST) {
            set_mode_value = 0x01;
        } else if (mode == HeatingCircuit::Mode::ECO || (mode == HeatingCircuit::Mode::NIGHT)) {
            set_mode_value = 0x02;
        } else if ((mode == HeatingCircuit::Mode::HEAT) || (mode == HeatingCircuit::Mode::DAY)) {
            set_mode_value = 0x03; // comfort
        } else if (mode == HeatingCircuit::Mode::AUTO) {
            set_mode_value = 0x04;
        }

        break;
    default:
        offset = 0;
        break;
    }

    // add the write command to the Tx queue
    // post validate is the corresponding monitor or set type IDs as they can differ per model
    write_command(set_typeid, offset, set_mode_value, validate_typeid);

    // set hc->mode temporary until validate is received
    if (model_ == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        hc->mode = set_mode_value >> 1;
    } else if (model_ == EMSdevice::EMS_DEVICE_FLAG_BC400 || model_ == EMSdevice::EMS_DEVICE_FLAG_UI800 || model_ == EMSdevice::EMS_DEVICE_FLAG_CR120) {
        hc->mode_new = set_mode_value;
    } else if (model_ == EMSdevice::EMS_DEVICE_FLAG_RC300 || model_ == EMSdevice::EMS_DEVICE_FLAG_R3000 || model_ == EMSdevice::EMS_DEVICE_FLAG_HMC310
               || model_ == EMSdevice::EMS_DEVICE_FLAG_RC100 || model_ == EMSdevice::EMS_DEVICE_FLAG_RC300V11) {
        hc->mode = set_mode_value == 0xFF ? 1 : 0;
    } else if (model_ == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        hc->mode = set_mode_value - 1;
    } else {
        hc->mode = set_mode_value;
    }

    has_update(&hc->mode);

    return true;
}

// sets the thermostat summermode for RC300
bool Thermostat::set_summermode(const char * value, const int8_t id) {
    uint8_t set;
    if (has_summer3()) {
        // 0x0470 offset 0, tested on a BC400 / WLW176i (#3470):
        // 0 off     - menu "Summer", app "Idle"; heating and cooling both disabled
        // 1 auto    - switches between heating and cooling on outdoor temperature
        // 2 heating - menu "Heating only", app "Always heating"
        // 3 cooling - menu "Cooling only", app "Always cooling"
        // Heating-only menus call 0 summer and 2 winter; those still write (#3230).
        if (Helpers::value2enum(value, set, FL_(enum_hpoperatingmode)) || Helpers::value2enum(value, set, FL_(enum_summermode))) {
            write_command(0x470, 0, set, 0x470);
            return true;
        }

        return false;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    if (is_received(summer2_typeids[hc->hc()])) {
        if ((hc->statusbyte & 1) && Helpers::value2enum(value, set, FL_(enum_summermode))) {
            write_command(summer2_typeids[hc->hc()], 0, set, summer2_typeids[hc->hc()]);
            return true;
        } else if (Helpers::value2enum(value, set, FL_(enum_hpoperatingmode))) {
            write_command(summer2_typeids[hc->hc()], 0, set, summer2_typeids[hc->hc()]);
            return true;
        }
    } else if (Helpers::value2enum(value, set, FL_(enum_summermode))) {
        write_command(summer_typeids[hc->hc()], 7, set, summer_typeids[hc->hc()]);
        return true;
    }

    return false;
}

// Set fastheatupfactor, ems+
bool Thermostat::set_fastheatup(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int set;

    if (!Helpers::value2number(value, set)) {
        return false;
    }

    write_command(summer_typeids[hc->hc()], 10, set, summer_typeids[hc->hc()]);
    return true;
}

// https://github.com/emsesp/EMS-ESP32/issues/2935
bool Thermostat::set_comfortPointTemp(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int set;
    if (!Helpers::value2temperature(value, set)) {
        return false;
    }

    write_command(summer_typeids[hc->hc()], 12, set, summer_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_comfortPointOffset(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int set;
    if (!Helpers::value2temperature(value, set, true)) {
        return false;
    }

    write_command(summer_typeids[hc->hc()], 11, set, summer_typeids[hc->hc()]);
    return true;
}

// Set holidaymode Junkers
bool Thermostat::set_holidaymode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t v;

    if (!Helpers::value2enum(value, v, FL_(enum_mode4))) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS && has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        write_command(set_typeids[hc->hc()], 8, v + 1, set_typeids[hc->hc()]);
    } else {
        write_command(set_typeids[hc->hc()], 19, v + 1, set_typeids[hc->hc()]);
    }

    return true;
}

// Set heatup mode Junkers
bool Thermostat::set_heatup(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t v;

    if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD) || !Helpers::value2enum(value, v, FL_(enum_heatup))) {
        return false;
    }

    write_command(set_typeids[hc->hc()], 18, v + 1, set_typeids[hc->hc()]);
    return true;
}

// Set switchonoptimization RC310
bool Thermostat::set_switchonoptimization(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    bool b;

    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N) {
        write_command(set_typeids[hc->hc()], 19, b ? 0xFF : 0x00, set_typeids[hc->hc()]);
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS && has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
        write_command(set_typeids[hc->hc()], 9, b ? 0xFF : 0x00, set_typeids[hc->hc()]);
    } else {
        write_command(curve_typeids[hc->hc()], 4, b ? 0xFF : 0x00, curve_typeids[hc->hc()]);
    }

    return true;
}

bool Thermostat::set_boost(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(set_typeids[hc->hc()], 23, b ? 0xFF : 0x00, set_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_boosttime(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(set_typeids[hc->hc()], 24, (uint8_t)v, set_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_heatondelay(const char * value, const int8_t id) {
    float f;
    if (!Helpers::value2float(value, f)) {
        return false;
    }

    if (has_summer3()) {
        write_command(0x470, 2, (uint8_t)(f * 4), 0x470);
        return true;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    write_command(summer2_typeids[hc->hc()], 2, (uint8_t)f, summer2_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_heatoffdelay(const char * value, const int8_t id) {
    float f;
    if (!Helpers::value2float(value, f)) {
        return false;
    }

    if (has_summer3()) {
        write_command(0x470, 3, (uint8_t)(f * 4), 0x470);
        return true;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    write_command(summer2_typeids[hc->hc()], 3, (uint8_t)f, summer2_typeids[hc->hc()]);
    return true;
}

bool Thermostat::set_instantstart(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    if (has_summer3()) {
        write_command(0x470, 4, (uint8_t)v, 0x470);
        return true;
    }

    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    write_command(summer2_typeids[hc->hc()], 4, (uint8_t)v, summer2_typeids[hc->hc()]);
    return true;
}

// sets the thermostat reducemode for RC35 and RC310
bool Thermostat::set_reducemode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        if (Helpers::value2enum(value, set, FL_(enum_reducemode1))) {
            write_command(set_typeids[hc->hc()], 5, set + 1, set_typeids[hc->hc()]);
            return true;
        }
    } else {
        if (Helpers::value2enum(value, set, FL_(enum_reducemode))) {
            write_command(set_typeids[hc->hc()], EMS_OFFSET_RC35Set_reducemode, set, set_typeids[hc->hc()]);
            return true;
        }
    }

    return false;
}

// sets the thermostat reducemode for RC35 vacations
bool Thermostat::set_vacreducemode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if (!Helpers::value2enum(value, set, FL_(enum_reducemode))) {
        return false;
    }

    write_command(set_typeids[hc->hc()], EMS_OFFSET_RC35Set_vacreducemode, set, set_typeids[hc->hc()]);
    return true;
}

// sets the thermostat nofrost mode for RC35, RC300/RC310
bool Thermostat::set_nofrostmode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        if (Helpers::value2enum(value, set, FL_(enum_nofrostmode1))) {
            write_command(curve_typeids[hc->hc()], 5, set, curve_typeids[hc->hc()]);
            return true;
        }
    } else {
        if (Helpers::value2enum(value, set, FL_(enum_nofrostmode))) {
            write_command(set_typeids[hc->hc()], EMS_OFFSET_RC35Set_nofrostmode, set, set_typeids[hc->hc()]);
            return true;
        }
    }

    return false;
}

// sets the thermostat heatingtype for RC35, RC300
bool Thermostat::set_heatingtype(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (!has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD) && Helpers::value2enum(value, set, FL_(enum_heatingtype1))) {
            write_command(set_typeids[hc->hc()], 0, set, set_typeids[hc->hc()]);
            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N) {
        if (Helpers::value2enum(value, set, hc->control == 1 ? FL_(enum_heatingtype2) : FL_(enum_heatingtype))) {
            write_command(set_typeids[hc->hc()], 0, set, set_typeids[hc->hc()]);
            return true;
        }
    } else if (Helpers::value2enum(value, set, FL_(enum_heatingtype))) {
        if ((model() == EMSdevice::EMS_DEVICE_FLAG_RC20_N) || (model() == EMSdevice::EMS_DEVICE_FLAG_RC25)) {
            write_command(set_typeids[hc->hc()], 0, set, set_typeids[hc->hc()]);
        } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
            write_command(curve_typeids[hc->hc()], 0, set, curve_typeids[hc->hc()]);
        } else {
            write_command(curve_typeids[hc->hc()], 1, set, curve_typeids[hc->hc()]);
        }

        return true;
    }

    return false;
}

// sets the thermostat controlmode for RC35, RC300
bool Thermostat::set_controlmode(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (Helpers::value2enum(value, set, FL_(enum_controlmode3))) {
            write_command(set_typeids[hc->hc()], 0, set, set_typeids[hc->hc()]);
            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100 || model() == EMSdevice::EMS_DEVICE_FLAG_CR120) {
        if (Helpers::value2enum(value, set, FL_(enum_controlmode))) {
            write_command(curve_typeids[hc->hc()], 0, set + 1, curve_typeids[hc->hc()]);
            return true;
        }
    } else if (isRC300()) {
        if (Helpers::value2enum(value, set, FL_(enum_controlmode1))) {
            write_command(curve_typeids[hc->hc()], 0, set + 1, curve_typeids[hc->hc()]);
            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        if (Helpers::value2enum(value, set, FL_(enum_controlmode2))) {
            write_command(curve_typeids[hc->hc()], 1, set, curve_typeids[hc->hc()]);
            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N) {
        if (Helpers::value2enum(value, set, FL_(enum_controlmode2))) {
            write_command(set_typeids[hc->hc()], 33, set, set_typeids[hc->hc()]);
            return true;
        }
    }

    return false;
}

// sets the thermostat time for nightmode for RC10, telegram 0xB0
bool Thermostat::set_reducehours(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    int v;

    if (Helpers::value2number(value, v)) {
        write_command(set_typeids[hc->hc()], 5, v, set_typeids[hc->hc()]);
        return true;
    }

    return false;
}

// sets a single switchtime in the thermostat program for RC35, ww, circ, hc..
bool Thermostat::set_switchtime(const char * value, const uint16_t type_id, char * out, size_t len) {
    if (value == nullptr) {
        return false;
    }

    uint8_t no   = 44;   // invalid value
    uint8_t day  = 8;    // invalid
    uint8_t on   = 8;    // invalid
    uint8_t time = 0x91; // invalid

    if (value[0] == '{') {
        JsonDocument         doc;
        DeserializationError error = deserializeJson(doc, value);
        if (error) {
            return false;
        }

        if (!doc["no"].is<int>()) {
            return false;
        }

        no = doc["no"];
        if (!doc["day"].is<const char *>() || !doc["mode"].is<const char *>() || !doc["time"].is<const char *>()) {
            EMSESP::wait_validate(type_id);
            read_command(type_id, 2 * no, 2);
            return true;
        }

        const char * s_day = doc["day"];
        if (!Helpers::value2enum(s_day, day, FL_(enum_dayOfWeek))) {
            return false;
        }

        const char * s_mode = doc["mode"];
        const char * s_time = doc["time"];
        if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N) {
            bool b;
            if (Helpers::value2bool(s_mode, b)) {
                on = b ? 1 : 0;
            }

            if (strlen(s_time) == 5 && s_time[2] == ':') {
                time = 6 * ((s_time[0] - '0') * 10 + (s_time[1] - '0')) + (s_time[3] - '0');
            }
        } else if ((model() == EMSdevice::EMS_DEVICE_FLAG_RC20) || (model() == EMSdevice::EMS_DEVICE_FLAG_RC30)) {
            if (s_mode[0] == 'T') {
                on = s_mode[1] - '0';
            } else {
                on = s_mode[0] - '0';
            }

            if (strlen(s_time) == 5 && s_time[2] == ':') {
                time = 6 * ((s_time[0] - '0') * 10 + (s_time[1] - '0')) + (s_time[3] - '0');
            }
        } else { // RC300
            Helpers::value2enum(s_mode, on, FL_(enum_switchmode));
            if (strlen(s_time) == 5 && s_time[2] == ':') {
                time = 4 * ((s_time[0] - '0') * 10 + (s_time[1] - '0')) + ((s_time[3] - '0') * 10 + (s_time[4] - '0')) / 15;
            }
        }

        if (strncmp(s_mode, "not_set", 7) == 0) {
            day  = 7;
            on   = 7;
            time = 0x90;
            // LOG_INFO("switchtime %02d cleared", no);
        } else if (day == 7) {
            return false; // day 7 marks an empty slot, a switchpoint can't be set for all days
        }
    } else {
        if (strlen(value) > 1) {
            no = (value[0] - '0') * 10 + (value[1] - '0');
        }

        if (strlen(value) == 2) {
            if (no < 42) {
                EMSESP::wait_validate(type_id);
                read_command(type_id, 2 * no, 2);
                return true;
            }

            return false;
        }

        if (strlen(value) > 4) {
            for (uint8_t i = 0; i < 7; i++) {
                // we use EN settings for the day abbreviation
                if (!strncmp(&value[3], (FL_(enum_dayOfWeek)[i][0]), 2)) {
                    day = i;
                }
            }
        }

        if (strlen(value) > 10) {
            time = 6 * ((value[6] - '0') * 10 + (value[7] - '0')) + (value[9] - '0');
        }

        if (strlen(value) > 13 && value[12] == 'o') {
            on = value[13] == 'n' ? 1 : 0;
        } else if (strlen(value) == 14 && value[12] == 'T') {
            on = value[13] - '0';
        } else if (strlen(value) == 13) {
            on = value[12] - '0';
        }

        if (strlen(value) >= 10 && strncmp(&value[3], "not_set", 7) == 0) {
            day  = 7;
            on   = 7;
            time = 0x90;
            // LOG_INFO("switchtime %02d cleared", no);
        }
    }

    uint8_t data[2] = {0xE7, 0x90}; // unset switchtime
    if (day != 7 && on != 7) {
        data[0] = (day << 5) + on;
        data[1] = time;
    }

    uint8_t min_on = 1;
    uint8_t max_on = 4;
    if ((model() == EMSdevice::EMS_DEVICE_FLAG_RC35) || (model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N)) {
        min_on = 0;
        max_on = 1;
    }

    if (no > 41 || time > 0x90 || day > 7 || ((on < min_on || on > max_on) && on != 7)) {
        // LOG_WARNING("Setting switchtime: Invalid data: %s", value);
        // LOG_WARNING("Setting switchtime: Invalid data: %02d.%1d.0x%02X.%1d", no, day, time, on);
        return false;
    }

    if (data[0] != 0xE7) {
        // we use EN settings for the day abbreviation
        auto sday = (FL_(enum_dayOfWeek)[day][0]);
        if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N) {
            snprintf(out, len, "%02d %s %02d:%02d %s", no, sday, time / 6, 10 * (time % 6), on ? "on" : "off");
        } else if ((model() == EMSdevice::EMS_DEVICE_FLAG_RC20) || (model() == EMSdevice::EMS_DEVICE_FLAG_RC30)) {
            snprintf(out, len, "%02d %s %02d:%02d T%d", no, sday, time / 6, 10 * (time % 6), on);
        } else {
            auto son = (FL_(enum_switchmode)[on][0]);
            snprintf(out, len, "%02d %s %02d:%02d %s", no, sday, time / 6, 10 * (time % 6), son);
        }
    } else {
        snprintf(out, len, "%02d not_set", no);
    }

    write_command(type_id, no * 2, &data[0], 2, 0);
    return true;
}

bool Thermostat::parse_switch_day(const char * s, uint8_t & day) const {
    if (s == nullptr || s[0] == '\0') {
        return false;
    }

    // 7 / "today" follows the clock
    if (s[1] == '\0' && s[0] >= '0' && s[0] <= '7') {
        day = s[0] - '0';
        return true;
    }

    if (!strcmp(s, "today")) {
        day = 7;
        return true;
    }

    return Helpers::value2enum(s, day, FL_(enum_dayOfWeek)) && day < 7;
}

bool Thermostat::parse_switch_time(const char * s, uint8_t & tim) const {
    if (s == nullptr || strlen(s) != 5 || s[2] != ':') {
        return false;
    }

    if (s[0] < '0' || s[0] > '9' || s[1] < '0' || s[1] > '9' || s[3] < '0' || s[3] > '9' || s[4] < '0' || s[4] > '9') {
        return false;
    }

    int hours   = ((s[0] - '0') * 10) + (s[1] - '0');
    int minutes = ((s[3] - '0') * 10) + (s[4] - '0');
    if (hours > 24 || minutes > 59 || (minutes % 15) != 0 || (hours == 24 && minutes != 0)) {
        return false;
    }

    tim = static_cast<uint8_t>((hours * 4) + (minutes / 15));
    return tim <= 0x60;
}

bool Thermostat::parse_switch_mode(const char * s, bool absolute, uint8_t & mode, bool & clear, bool ww) const {
    clear = false;
    if (s == nullptr || s[0] == '\0') {
        return false;
    }

    if (strncmp(s, "not_set", 7) == 0) {
        clear = true;
        return true;
    }

    if (absolute) {
        float temp = 0;
        if (!Helpers::value2float(s, temp)) {
            return false;
        }

        int raw = static_cast<int>((temp * 2.0f) + (temp >= 0 ? 0.5f : -0.5f));
        if (raw < 0 || raw > 60) { // 0 .. 30°C, same range as the manual setpoint
            return false;
        }

        mode = static_cast<uint8_t>(raw);
        return true;
    }

    if (Helpers::value2enum(s, mode, ww ? FL_(enum_wwModeType) : FL_(enum_switchlevel))) {
        return true;
    }

    std::string lower = Helpers::toLower(s);
    if (lower == "on" || lower == Helpers::toLower(Helpers::translated_word(FL_(on)))) {
        mode = 0xFF;
        return true;
    }

    return false;
}

// show one day, or write one point, of an RC300/UI800 switch program
bool Thermostat::set_rc300_switchtime(const char * value, uint8_t * raw, char * text, size_t text_len, uint8_t & day_sel, bool absolute, uint16_t type_id) {
    if (value == nullptr || raw == nullptr || text == nullptr) {
        return false;
    }

    uint8_t    day   = 0;
    uint8_t    no    = 0;
    uint8_t    mode  = 0;
    uint8_t    tim   = 0;
    bool       clear = false;
    bool       write = false;
    const bool ww    = type_id == 0x02FF || type_id == 0x0309;

    if (value[0] == '{') {
        JsonDocument         doc;
        DeserializationError error = deserializeJson(doc, value);
        if (error || !doc["day"].is<const char *>()) {
            return false;
        }

        if (!parse_switch_day(doc["day"], day)) {
            return false;
        }

        if (doc["no"].is<int>()) {
            int n = doc["no"];
            if (n < 0 || n > 5 || !doc["mode"].is<const char *>()) {
                return false;
            }

            no = static_cast<uint8_t>(n);
            if (!parse_switch_mode(doc["mode"], absolute, mode, clear, ww)) {
                return false;
            }

            if (!clear) {
                if (!doc["time"].is<const char *>() || !parse_switch_time(doc["time"], tim)) {
                    return false;
                }
            }

            write = true;
        }
    } else if (value[0] != '\0') {
        char         buf[64];
        const char * tok[4] = {nullptr, nullptr, nullptr, nullptr};
        strlcpy(buf, value, sizeof(buf));
        uint8_t ntok = 0;
        char *  save;
        for (char * p = strtok_r(buf, " ", &save); p != nullptr && ntok < 4; p = strtok_r(nullptr, " ", &save)) {
            tok[ntok++] = p;
        }

        if (ntok == 0 || !parse_switch_day(tok[0], day)) {
            return false;
        }

        if (ntok == 1) {
            write = false;
        } else if (ntok == 3 && tok[1][0] >= '0' && tok[1][0] <= '5' && tok[1][1] == '\0') {
            no = tok[1][0] - '0';
            if (!parse_switch_mode(tok[2], absolute, mode, clear, ww) || !clear) {
                return false; // "mo 0 not_set"
            }

            write = true;
        } else if (ntok == 4 && tok[1][0] >= '0' && tok[1][0] <= '5' && tok[1][1] == '\0') {
            no = tok[1][0] - '0';
            if (!parse_switch_time(tok[2], tim) || !parse_switch_mode(tok[3], absolute, mode, clear, ww) || clear) {
                return false;
            }

            write = true;
        } else {
            return false;
        }
    }

    if (write) {
        if (day > 6) {
            return false; // a point is written to a weekday, not "today"
        }
        // keep day_sel: writing a point must not change the day shown in switchtime1
        uint8_t data[2] = {clear ? static_cast<uint8_t>(0x03) : mode, clear ? static_cast<uint8_t>(0xFF) : tim};
        uint8_t offset  = static_cast<uint8_t>((day * 12) + (no * 2));
        if (!isRC300()) {
            // the mode of a point can't be changed and the times of a day must go up. #3623
            if (absolute || !switchraw_fixed(raw) || (!clear && mode != raw[offset])) {
                return false;
            }
            for (uint8_t i = 0; i < 6 && !clear; i++) {
                const uint8_t other = raw[(day * 12) + (i * 2) + 1];
                if (other != 0xFF && ((i < no && other >= tim) || (i > no && other <= tim))) {
                    return false;
                }
            }
            data[0] = raw[offset];
        }
        raw[offset]     = data[0];
        raw[offset + 1] = data[1];
        write_command(type_id, offset, data, 2, type_id);
    } else if (value[0] != '\0') {
        day_sel = day;
    }

    char shown[64];
    if (render_switchday(shown, sizeof(shown), raw, switch_day(day_sel), absolute, ww)) {
        has_update(text, shown, text_len);
    }

    return true;
}

// set switchtime for own1 program
bool Thermostat::set_switchtime1(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    if (hasSwitchProg()) {
        if (hc->switch_type_ == 0) {
            return false;
        }

        // {"program":1|2|"a"|"b", ...} writes to that program, also when it is not the selected one
        if (value != nullptr && value[0] == '{' && hc->switch_type_alt_ != 0) {
            JsonDocument doc;
            if (!deserializeJson(doc, value) && !doc["program"].isNull()) {
                uint8_t want = 0;
                if (doc["program"].is<int>()) {
                    want = doc["program"].as<int>();
                } else if (doc["program"].is<const char *>()) {
                    const char c = doc["program"].as<const char *>()[0];
                    want         = (c == 'a' || c == 'A' || c == '1') ? 1 : ((c == 'b' || c == 'B' || c == '2') ? 2 : 0);
                }
                if (want != 1 && want != 2) {
                    return false;
                }
                const uint8_t active = (Helpers::hasValue(hc->program) && hc->program == 1) ? 2 : 1;
                if (want != active) {
                    if (!switchraw_complete(hc->switchrawAlt_)) {
                        return false; // not read yet, the points of the other program are not known
                    }
                    char    shown[64];
                    uint8_t day_sel = 7; // the day shown for the selected program stays as it is
                    return set_rc300_switchtime(value, hc->switchrawAlt_, shown, sizeof(shown), day_sel, hc->switch_absolute_, hc->switch_type_alt_);
                }
            }
        }

        return set_rc300_switchtime(value, hc->switchraw_, hc->switchtime1, sizeof(hc->switchtime1), hc->switchday_, hc->switch_absolute_, hc->switch_type_);
    }

    char out[sizeof(hc->switchtime1)] = {'\0'};

    if (set_switchtime(value, timer_typeids[hc->hc()], out, sizeof(out))) {
        if (strlen(out)) {
            has_update(hc->switchtime1, out, sizeof(hc->switchtime1));
        }

        return true;
    }

    return false;
}

// set switchtime for own2 program
bool Thermostat::set_switchtime2(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    char out[sizeof(hc->switchtime2)] = {'\0'};

    if (set_switchtime(value, timer_typeids[hc->hc()] + 3, out, sizeof(out))) {
        if (strlen(out)) {
            has_update(hc->switchtime2, out, sizeof(hc->switchtime2));
        }

        return true;
    }

    return false;
}

// sets a single switchtime in the thermostat dhw program for RC35
bool Thermostat::set_wwCircSwitchTime(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    if (isRC300()) {
        return set_rc300_switchtime(value, dhw->wwCircRaw_, dhw->wwCircSwitchTime_, sizeof(dhw->wwCircSwitchTime_), dhw->wwCircSwitchDay_, false, 0x0309);
    }

    char out[sizeof(dhw->wwCircSwitchTime_)] = {'\0'};

    if (set_switchtime(value, 0x39, out, sizeof(out))) {
        if (strlen(out)) {
            has_update(dhw->wwCircSwitchTime_, out, sizeof(dhw->wwCircSwitchTime_));
        }

        return true;
    }

    return false;
}

// sets a single switchtime in the thermostat circulation program for RC35
bool Thermostat::set_wwSwitchTime(const char * value, const int8_t id) {
    auto dhw = dhw_circuit(id2dhw(id));
    if (dhw == nullptr) {
        return false;
    }

    if (isRC300()) {
        return set_rc300_switchtime(value, dhw->wwSwitchRaw_, dhw->wwSwitchTime_, sizeof(dhw->wwSwitchTime_), dhw->wwSwitchDay_, false, 0x02FF);
    }

    char out[sizeof(dhw->wwSwitchTime_)] = {'\0'};

    if (set_switchtime(value, 0x38, out, sizeof(out))) {
        if (strlen(out)) {
            has_update(dhw->wwSwitchTime_, out, sizeof(dhw->wwSwitchTime_));
        }

        return true;
    }

    return false;
}

// sets the thermostat program for RC35 and RC20
bool Thermostat::set_program(const char * value, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t set;
    if ((model() == EMSdevice::EMS_DEVICE_FLAG_RC20_N) || (model() == EMSdevice::EMS_DEVICE_FLAG_RC25)) {
        if (Helpers::value2enum(value, set, FL_(enum_progMode3))) {
            write_command(set_typeids[hc->hc()], 11, set + 1, set_typeids[hc->hc()]);
            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC35 || model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N || model() == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        if (Helpers::value2enum(value, set, hasOwn2() ? FL_(enum_progMode2) : FL_(enum_progMode5))) {
            write_command(timer_typeids[hc->hc()], 84, set, timer_typeids[hc->hc()]);
            return true;
        }
    } else if (isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
        if (Helpers::value2enum(value, set, FL_(enum_progMode))) {
            write_command(set_typeids[hc->hc()], 11, set + 1, set_typeids[hc->hc()]);
            return true;
        }
    } else if (model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        if (Helpers::value2enum(value, set, FL_(enum_progMode4))) {
            if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
                write_command(set_typeids[hc->hc()], 10, set + 1, set_typeids[hc->hc()]);
            } else {
                write_command(set_typeids[hc->hc()], 13, set + 1, set_typeids[hc->hc()]);
            }

            return true;
        }
    }

    return false;
}

// Set the temperature of the thermostat
// the id passed into this function is the heating circuit number
bool Thermostat::set_temperature(const float temperature, const uint8_t mode, const int8_t id) {
    auto hc = heating_circuit(id);
    if (hc == nullptr) {
        return false;
    }

    uint8_t  model           = this->model();
    int8_t   offset          = -1; // we use -1 to check if there is a value
    uint8_t  factor          = 2;  // some temperatures only use 1
    uint16_t validate_typeid = monitor_typeids[hc->hc()];
    uint16_t set_typeid      = set_typeids[hc->hc()];

    if (model == EMSdevice::EMS_DEVICE_FLAG_RC10) {
        switch (mode) {
        case HeatingCircuit::Mode::NIGHT:
            offset = 3;
            break;
        case HeatingCircuit::Mode::DAY:
            offset = 4;
            break;
        case HeatingCircuit::Mode::AUTO:
            if (hc->get_mode() == HeatingCircuit::Mode::NIGHT) {
                offset = 3;
            } else {
                offset = 4;
            }

            break;
        default:
            break;
        }

    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC20) {
        switch (mode) {
        case HeatingCircuit::Mode::NIGHT:
            offset          = 3;
            set_typeid      = curve_typeids[hc->hc()];
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::DAYLOW:
            offset          = 4;
            set_typeid      = curve_typeids[hc->hc()];
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::DAYMID:
            offset          = 5;
            set_typeid      = curve_typeids[hc->hc()];
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::DAY:
            offset          = 6;
            set_typeid      = curve_typeids[hc->hc()];
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::MANUAL:
            offset          = EMS_OFFSET_RC20Set_temp_manual;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::OFF:
            offset          = EMS_OFFSET_RC20Set_temp_off;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::AUTO:
            if (hc->get_mode() == HeatingCircuit::Mode::OFF) {
                offset = EMS_OFFSET_RC20Set_temp_off;
            } else if (hc->get_mode() == HeatingCircuit::Mode::MANUAL) {
                offset = EMS_OFFSET_RC20Set_temp_manual;
            } else {
                offset = EMS_OFFSET_RC20Set_temp_auto;
            }

            break;
        default:
            break;
        }

    } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC30) {
        switch (mode) {
        case HeatingCircuit::Mode::OFF:
            offset          = EMS_OFFSET_RC30Set_temp_off;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::MANUAL:
            offset          = EMS_OFFSET_RC30Set_temp_manual;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::TEMPAUTO:
            offset          = EMS_OFFSET_RC30Set_temp_auto;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::NIGHT:
            set_typeid      = curve_typeids[hc->hc()];
            offset          = EMS_OFFSET_RC30Temp_temp_night;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::DAYLOW:
            set_typeid      = curve_typeids[hc->hc()];
            offset          = EMS_OFFSET_RC30Temp_temp_daylow;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::DAYMID:
            set_typeid      = curve_typeids[hc->hc()];
            offset          = EMS_OFFSET_RC30Temp_temp_daymid;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::DAY:
            set_typeid      = curve_typeids[hc->hc()];
            offset          = EMS_OFFSET_RC30Temp_temp_day;
            validate_typeid = set_typeid;
            break;
        case HeatingCircuit::Mode::HOLIDAY:
            set_typeid      = curve_typeids[hc->hc()];
            offset          = EMS_OFFSET_RC30Temp_temp_holiday;
            validate_typeid = set_typeid;
            break;
        default:
            if (hc->get_mode() == HeatingCircuit::Mode::OFF) {
                offset = EMS_OFFSET_RC30Set_temp_off;
            } else if (hc->get_mode() == HeatingCircuit::Mode::MANUAL) {
                offset = EMS_OFFSET_RC30Set_temp_manual;
            } else {
                offset = EMS_OFFSET_RC30Set_temp_auto;
            }

            break;
        }

    } else if (model == EMSdevice::EMS_DEVICE_FLAG_CR11) {
        offset = 10; // just seltemp write to manualtemp
        if (temperature == 0) {
            hc->mode = 0;
        } else {
            hc->mode = 1;
        }
    } else if (isRC300() || (model == EMSdevice::EMS_DEVICE_FLAG_RC100)) {
        validate_typeid = set_typeids[hc->hc()];
        switch (mode) {
        case HeatingCircuit::Mode::SUMMER:
            if (has_summer3()) {
                write_command(0x470, 1, temperature, 0x470);
                return true;
            }

            if (is_received(summer2_typeids[hc->hc()])) {
                offset     = 0x01;
                set_typeid = summer2_typeids[hc->hc()];
            } else {
                offset     = 0x06;
                set_typeid = summer_typeids[hc->hc()];
            }

            validate_typeid = set_typeid;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::COOLSTART:
            if (has_summer3()) {
                write_command(0x470, 5, temperature, 0x470);
                return true;
            }

            offset          = 5;
            set_typeid      = summer2_typeids[hc->hc()];
            validate_typeid = set_typeid;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::MANUAL:
            if (model == EMSdevice::EMS_DEVICE_FLAG_CR120) {
                offset = 22; // manual offset CR120
            } else {
                offset = 10; // manual offset
            }

            break;
        case HeatingCircuit::Mode::TEMPAUTO:
            offset = 0x08; // auto offset
            if (temperature == -1) {
                factor = 1; // to write 0xFF
            }

            break;
        case HeatingCircuit::Mode::COOLTEMP:
            offset = 0x11;
            break;
        case HeatingCircuit::Mode::COMFORT:
            offset = 0x02; // comfort offset level 2
            break;
        case HeatingCircuit::Mode::ECO:
            offset = 0x04; // eco offset
            break;
        case HeatingCircuit::Mode::OFFSET:
            offset          = 2;
            set_typeid      = summer_typeids[hc->hc()];
            validate_typeid = set_typeid;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::DESIGN:
            set_typeid      = summer_typeids[hc->hc()];
            validate_typeid = set_typeid;
            if (hc->heatingtype == 3) {
                offset = 5;
            } else if (hc->heatingtype != EMS_VALUE_UINT8_NOTSET) {
                offset = 4; // not before the type is known, it could be the floor value #3626
            }

            factor = 1;
            break;
        case HeatingCircuit::Mode::BASEFLOW:
            set_typeid      = summer_typeids[hc->hc()];
            validate_typeid = set_typeid;
            offset          = 8;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::MINFLOW:
            set_typeid      = summer_typeids[hc->hc()];
            validate_typeid = set_typeid;
            offset          = 13;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::MAXFLOW:
            set_typeid      = curve_typeids[hc->hc()];
            validate_typeid = set_typeid;
            if (hc->heatingtype != EMS_VALUE_UINT8_NOTSET) {
                offset = hc->heatingtype == 3 ? 7 : 8;
            }
            factor = 1;
            break;
        case HeatingCircuit::Mode::NOFROST:
            set_typeid      = curve_typeids[hc->hc()];
            validate_typeid = set_typeid;
            offset          = 6;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::ROOMINFLUENCE:
            set_typeid      = summer_typeids[hc->hc()];
            validate_typeid = set_typeid;
            offset          = 0;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::NOREDUCE:
            validate_typeid = set_typeid;
            offset          = 12;
            factor          = 1;
            break;
        case HeatingCircuit::Mode::REDUCE:
            validate_typeid = set_typeid;
            offset          = 9;
            factor          = 1;
            break;
        default: // seltemp
            uint8_t mode_ = hc->get_mode();
            if (model == EMSdevice::EMS_DEVICE_FLAG_CR120 && mode_ == HeatingCircuit::Mode::MANUAL) {
                offset = 22; // manual offset CR120
            } else if (mode_ == HeatingCircuit::Mode::MANUAL) {
                offset = hc->hpoperatingstate == 2 ? 17 : 10; // cooling or manual offset
            } else {
                offset = 8; // auto offset
                // special case to reactivate auto temperature, see #737, #746
                if (temperature == -1) {
                    factor = 1;
                }
            }

            validate_typeid = monitor_typeids[hc->hc()]; // get setpoint roomtemp back
            break;
        }

    } else if ((model == EMSdevice::EMS_DEVICE_FLAG_RC20_N) || (model == EMSdevice::EMS_DEVICE_FLAG_RC25)) {
        switch (mode) {
        case HeatingCircuit::Mode::MINFLOW:
            offset = 15;
            factor = 1;
            break;
        case HeatingCircuit::Mode::MAXFLOW:
            offset = 16;
            factor = 1;
            break;
        case HeatingCircuit::Mode::SUMMER:
            offset = 17;
            factor = 1;
            break;
        case HeatingCircuit::Mode::TEMPAUTO:
            offset = 13;
            break;
        case HeatingCircuit::Mode::NIGHT: // change the night temp
            offset = EMS_OFFSET_RC20_2_Set_temp_night;
            break;
        case HeatingCircuit::Mode::DAY: // change the day temp
            offset = EMS_OFFSET_RC20_2_Set_temp_day;
            break;
        default:
            // automatic selection, if no type is defined, we use the standard code
            uint8_t mode_ = hc->get_mode();
            if (mode_ == HeatingCircuit::Mode::NIGHT) {
                offset = EMS_OFFSET_RC20_2_Set_temp_night;
            } else if (mode_ == HeatingCircuit::Mode::DAY) {
                offset = EMS_OFFSET_RC20_2_Set_temp_day;
            } else {
                offset = 13; // tempautotemp
            }

            break;
        }

    } else if ((model == EMSdevice::EMS_DEVICE_FLAG_RC35) || (model == EMSdevice::EMS_DEVICE_FLAG_RC30_N)) {
        validate_typeid = set_typeids[hc->hc()];
        switch (mode) {
        case HeatingCircuit::Mode::NIGHT: // change the night temp
            offset = EMS_OFFSET_RC35Set_temp_night;
            break;
        case HeatingCircuit::Mode::DAY: // change the day temp
            offset = EMS_OFFSET_RC35Set_temp_day;
            break;
        case HeatingCircuit::Mode::HOLIDAY: // change the holiday temp
            offset = EMS_OFFSET_RC35Set_temp_holiday;
            break;
        case HeatingCircuit::Mode::OFFSET: // change the offset temp
            offset = EMS_OFFSET_RC35Set_temp_offset;
            break;
        case HeatingCircuit::Mode::FLOWOFFSET: // change the offset of flowtemp
            offset = EMS_OFFSET_RC35Set_temp_flowoffset;
            factor = 1;
            break;
        case HeatingCircuit::Mode::DESIGN:
            if (hc->heatingtype == 3 && model == EMSdevice::EMS_DEVICE_FLAG_RC35) {
                offset = EMS_OFFSET_RC35Set_temp_design_floor;
            } else {
                offset = EMS_OFFSET_RC35Set_temp_design;
            }

            factor = 1;
            break;
        case HeatingCircuit::Mode::SUMMER:
            offset = EMS_OFFSET_RC35Set_temp_summer;
            factor = 1;
            break;
        case HeatingCircuit::Mode::NOFROST:
            offset = EMS_OFFSET_RC35Set_temp_nofrost;
            factor = 1;
            break;
        case HeatingCircuit::Mode::ROOMINFLUENCE:
            offset = 4;
            factor = 1;
            break;
        case HeatingCircuit::Mode::NOREDUCE:
            offset = EMS_OFFSET_RC35Set_noreducetemp;
            factor = 1;
            break;
        case HeatingCircuit::Mode::REDUCE:
            offset = EMS_OFFSET_RC35Set_reducetemp;
            factor = 1;
            break;
        case HeatingCircuit::Mode::VACREDUCE:
            offset = EMS_OFFSET_RC35Set_vacreducetemp;
            factor = 1;
            break;
        case HeatingCircuit::Mode::TEMPAUTO:
            offset = EMS_OFFSET_RC35Set_seltemp;
            break;
        case HeatingCircuit::Mode::MINFLOW:
            offset = 16;
            factor = 1;
            break;
        case HeatingCircuit::Mode::MAXFLOW:
            if (hc->heatingtype == 3 && model == EMSdevice::EMS_DEVICE_FLAG_RC35) {
                offset = 35;
            } else {
                offset = 15;
            }

            factor = 1;
            break;
        default:
            // automatic selection, if no type is defined, we use the standard code
            validate_typeid = monitor_typeids[hc->hc()]; //get setpoint roomtemp back
            uint8_t mode_   = hc->get_mode();
            if (mode_ == HeatingCircuit::Mode::NIGHT) {
                offset = EMS_OFFSET_RC35Set_temp_night;
            } else if (mode_ == HeatingCircuit::Mode::DAY) {
                offset = EMS_OFFSET_RC35Set_temp_day;
            } else if (model == EMSdevice::EMS_DEVICE_FLAG_RC35) {
                offset = EMS_OFFSET_RC35Set_seltemp; // https://github.com/emsesp/EMS-ESP/issues/310
            } else {
                // RC30_N missing temporary auto temperature https://github.com/emsesp/EMS-ESP32/issues/395
                uint8_t modetype = hc->get_mode_type();
                offset           = (modetype == HeatingCircuit::Mode::NIGHT) ? EMS_OFFSET_RC35Set_temp_night : EMS_OFFSET_RC35Set_temp_day;
            }

            break;
        }

    } else if (model == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        // figure out if we have older or new thermostats, Heating Circuits on 0x65 or 0x79
        // see https://github.com/emsesp/EMS-ESP/issues/335#issuecomment-593324716)
        bool old_junkers = (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD));
        if (!old_junkers) {
            switch (mode) {
            case HeatingCircuit::Mode::SUMMER:
                offset = 11;
                break;
            case HeatingCircuit::Mode::MINFLOW:
                offset = 3;
                factor = 1;
                break;
            case HeatingCircuit::Mode::MAXFLOW:
                offset = 5;
                factor = 1;
                break;
            case HeatingCircuit::Mode::DESIGN:
                offset = 4;
                factor = 1;
                break;
            case HeatingCircuit::Mode::NOFROST:
                offset = EMS_OFFSET_JunkersSetMessage_no_frost_temp;
                break;
            case HeatingCircuit::Mode::NIGHT:
            case HeatingCircuit::Mode::ECO:
                offset = EMS_OFFSET_JunkersSetMessage_night_temp;
                break;
            case HeatingCircuit::Mode::HEAT:
            case HeatingCircuit::Mode::DAY:
                offset = EMS_OFFSET_JunkersSetMessage_day_temp;
                break;
            default:
                // automatic selection, if no type is defined, we check mode and modetype
                uint8_t mode_ = hc->get_mode();
                if (mode_ == HeatingCircuit::Mode::NIGHT || mode_ == HeatingCircuit::Mode::ECO) {
                    offset = EMS_OFFSET_JunkersSetMessage_night_temp;
                } else if (mode_ == HeatingCircuit::Mode::DAY || mode_ == HeatingCircuit::Mode::HEAT) {
                    offset = EMS_OFFSET_JunkersSetMessage_day_temp;
                } else if (mode_ == HeatingCircuit::Mode::NOFROST) {
                    offset = EMS_OFFSET_JunkersSetMessage_no_frost_temp;
                } else {
                    // auto mode, missing temporary parameter, use modetype https://github.com/emsesp/EMS-ESP32/issues/400
                    uint8_t modetype = hc->get_mode_type();
                    if (modetype == HeatingCircuit::Mode::NIGHT || modetype == HeatingCircuit::Mode::ECO) {
                        offset = EMS_OFFSET_JunkersSetMessage_night_temp;
                    } else if (modetype == HeatingCircuit::Mode::DAY || modetype == HeatingCircuit::Mode::HEAT) {
                        offset = EMS_OFFSET_JunkersSetMessage_day_temp;
                    } else {
                        offset = EMS_OFFSET_JunkersSetMessage_no_frost_temp;
                    }
                }

                break;
            }

        } else {
            // older, like the FR100
            switch (mode) {
            case HeatingCircuit::Mode::MAXFLOW:
                offset = 3;
                factor = 1;
                break;
            case HeatingCircuit::Mode::NOFROST:
                offset = EMS_OFFSET_JunkersSetMessage2_no_frost_temp;
                break;
            case HeatingCircuit::Mode::ECO:
            case HeatingCircuit::Mode::NIGHT:
                offset = EMS_OFFSET_JunkersSetMessage2_eco_temp;
                break;
            case HeatingCircuit::Mode::HEAT:
            case HeatingCircuit::Mode::DAY:
                offset = EMS_OFFSET_JunkersSetMessage2_heat_temp;
                break;
            default:
                // automatic selection, if no type is defined, we check mode and modetype
                uint8_t mode_ = hc->get_mode();
                if (mode_ == HeatingCircuit::Mode::NIGHT || mode_ == HeatingCircuit::Mode::ECO) {
                    offset = EMS_OFFSET_JunkersSetMessage2_eco_temp;
                } else if (mode_ == HeatingCircuit::Mode::DAY || mode_ == HeatingCircuit::Mode::HEAT) {
                    offset = EMS_OFFSET_JunkersSetMessage2_heat_temp;
                } else if (mode_ == HeatingCircuit::Mode::NOFROST) {
                    offset = EMS_OFFSET_JunkersSetMessage2_no_frost_temp;
                } else {
                    // auto mode, missing temporary parameter, use modetype https://github.com/emsesp/EMS-ESP32/issues/400
                    uint8_t modetype = hc->get_mode_type();
                    if (modetype == HeatingCircuit::Mode::NIGHT || modetype == HeatingCircuit::Mode::ECO) {
                        offset = EMS_OFFSET_JunkersSetMessage2_eco_temp;
                    } else if (modetype == HeatingCircuit::Mode::DAY || modetype == HeatingCircuit::Mode::HEAT) {
                        offset = EMS_OFFSET_JunkersSetMessage2_heat_temp;
                    } else {
                        offset = EMS_OFFSET_JunkersSetMessage2_no_frost_temp;
                    }
                }

                break;
            }
        }
    }

    // if we know what to send and to where, go and do it
    if (offset != -1) {
        // add the write command to the Tx queue. value is *2
        // post validate is the corresponding monitor or set type IDs as they can differ per model
        write_command(set_typeid, offset, (uint8_t)(temperature * (float)factor), validate_typeid);

        // update selTemp now, readback from monitor telegram takes a while
        if (mode == HeatingCircuit::Mode::AUTO) {
            if (model == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
                has_update(hc->selTemp, (int16_t)(temperature * 10));
            } else {
                has_update(hc->selTemp, (int16_t)(temperature * factor));
            }
            // read_command(0x08, 0x18); // UBAMonitorFast
        }

        return true;
    }

    LOG_DEBUG("temperature mode %d not found", mode);
    return false;
}

bool Thermostat::set_temperature_value(const char * value, const int8_t id, const uint8_t mode, bool relative) {
    float f;
    if (Helpers::value2temperature(value, f, relative)) {
        return set_temperature(f, mode, id);
    }

    return false;
}

// register main device values, top level for all thermostats (excluding heating circuits)
// as these are done in void Thermostat::register_device_values_hc()
void Thermostat::register_device_values() {
    // RF remote sensor seen at 0x40, maybe this is also for different hc with id 0x40 - 0x47? emsesp.cpp maps only 0x40
    if (device_id() >= 0x40 && device_id() <= 0x47) {
        int8_t tag = DeviceValueTAG::TAG_HC1 + device_id() - 0x40;
        register_device_value(tag, &tempsensor1_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(RFTemp), DeviceValueUOM::DEGREES);
        return;
    }

    // RC100H remote with humidity, this is also EMSdevice::EMS_DEVICE_FLAG_RC100 for set_calinttemp
    if (device_id() >= 0x38 && device_id() <= 0x3F) {
        // each device controls only one hc, so we tag the values
        int8_t tag = DeviceValueTAG::TAG_HC1 + device_id() - 0x38;
        register_device_value(tag, &tempsensor1_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(RFTemp), DeviceValueUOM::DEGREES);
        register_device_value(tag, &dewtemperature_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(dewTemperature), DeviceValueUOM::DEGREES);
        register_device_value(tag, &humidity_, DeviceValueType::UINT8, FL_(airHumidity), DeviceValueUOM::PERCENT);
        register_device_value(tag,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp));
        register_device_value(tag, &battery_, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(battery), DeviceValueUOM::PERCENT);
        return;
    }

    // Remotes RC20 and Junkers FB10, show only internal sensor
    if ((this->model() == EMSdevice::EMS_DEVICE_FLAG_RC20_N || this->model() == EMSdevice::EMS_DEVICE_FLAG_RC20
         || this->model() == EMSdevice::EMS_DEVICE_FLAG_JUNKERS)
        && device_id() >= 0x18 && device_id() <= 0x1B) {
        int8_t tag = DeviceValueTAG::TAG_HC1 + device_id() - 0x18;
        register_device_value(tag, &tempsensor1_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(RFTemp), DeviceValueUOM::DEGREES);
        return;
    }

    // Common for all thermostats
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &errorCode_, DeviceValueType::STRING, FL_(errorCode), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &lastCode_, DeviceValueType::STRING, FL_(lastCode), DeviceValueUOM::NONE);

    switch (this->model()) {
    case EMSdevice::EMS_DEVICE_FLAG_RC100:
    case EMSdevice::EMS_DEVICE_FLAG_RC300:
    case EMSdevice::EMS_DEVICE_FLAG_R3000:
    case EMSdevice::EMS_DEVICE_FLAG_BC400:
    case EMSdevice::EMS_DEVICE_FLAG_UI800:
    case EMSdevice::EMS_DEVICE_FLAG_CR120:
    case EMSdevice::EMS_DEVICE_FLAG_HMC310:
    case EMSdevice::EMS_DEVICE_FLAG_RC300V11:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &dateTime_,
                              DeviceValueType::STRING,
                              FL_(tpl_datetime),
                              FL_(dateTime),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_datetime));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &floordrystatus_,
                              DeviceValueType::ENUM,
                              FL_(enum_floordrystatus),
                              FL_(floordrystatus),
                              DeviceValueUOM::NONE);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &dampedoutdoortemp2_,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(dampedoutdoortemp),
                              DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &floordrytemp_, DeviceValueType::UINT8, FL_(floordrytemp), DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaBuildingType_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaBuildingType),
                              FL_(ibaBuildingType),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_building));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMinExtTemperature_,
                              DeviceValueType::INT8,
                              FL_(ibaMinExtTemperature),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_minexttemp));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ibaDamping_, DeviceValueType::BOOL, FL_(damping), DeviceValueUOM::NONE, MAKE_CF_CB(set_damping));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &hasSolar_, DeviceValueType::BOOL, FL_(hasSolar), DeviceValueUOM::NONE, MAKE_CF_CB(set_solar));
        if (model() == EMSdevice::EMS_DEVICE_FLAG_R3000 || model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &vacation[0],
                                  DeviceValueType::STRING,
                                  FL_(tpl_holidays),
                                  FL_(vacations),
                                  DeviceValueUOM::NONE,
                                  MAKE_CF_CB(set_R3000Holiday));
        }

        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &hybridStrategy_,
                              DeviceValueType::ENUM,
                              FL_(enum_hybridStrategy),
                              FL_(hybridStrategy),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_hybridStrategy));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &switchOverTemp_,
                              DeviceValueType::INT8,
                              FL_(switchOverTemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_switchOverTemp),
                              -20,
                              20);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &energyCostRatio_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(energyCostRatio),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_energyCostRatio),
                              0,
                              20);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &fossileFactor_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(fossileFactor),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_fossileFactor),
                              0,
                              5);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &electricFactor_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(electricFactor),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_electricFactor),
                              0,
                              5);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &delayBoiler_,
                              DeviceValueType::UINT8,
                              FL_(delayBoiler),
                              DeviceValueUOM::MINUTES,
                              MAKE_CF_CB(set_delayBoiler),
                              5,
                              120);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &tempDiffBoiler_,
                              DeviceValueType::UINT8,
                              FL_(tempDiffBoiler),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_tempDiffBoiler),
                              1,
                              99);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &pvEnableWw_, DeviceValueType::BOOL, FL_(pvEnableWw), DeviceValueUOM::NONE, MAKE_CF_CB(set_pvEnableWw));
        register_device_value(
            DeviceValueTAG::TAG_DEVICE_DATA, &pvRaiseHeat_, DeviceValueType::INT8, FL_(pvRaiseHeat), DeviceValueUOM::K, MAKE_CF_CB(set_pvRaiseHeat), 0, 5);
        register_device_value(
            DeviceValueTAG::TAG_DEVICE_DATA, &pvLowerCool_, DeviceValueType::INT8, FL_(pvLowerCool), DeviceValueUOM::K, MAKE_CF_CB(set_pvLowerCool), -5, 0);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &absent_, DeviceValueType::BOOL, FL_(absent), DeviceValueUOM::NONE, MAKE_CF_CB(set_absent));
        if (model() == EMSdevice::EMS_DEVICE_FLAG_UI800) {
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &hpoperatingmode,
                                  DeviceValueType::ENUM,
                                  FL_(enum_hpoperatingmode),
                                  FL_(hpoperatingmode),
                                  DeviceValueUOM::NONE,
                                  MAKE_CF_CB(set_summermode));
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &summertemp,
                                  DeviceValueType::UINT8,
                                  FL_(summertemp),
                                  DeviceValueUOM::DEGREES,
                                  MAKE_CF_CB(set_summertemp),
                                  10,
                                  30);
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &instantstart,
                                  DeviceValueType::UINT8,
                                  FL_(instantstart),
                                  DeviceValueUOM::K,
                                  MAKE_CF_CB(set_instantstart),
                                  1,
                                  10);
            register_device_value(
                DeviceValueTAG::TAG_DEVICE_DATA, &coolstart, DeviceValueType::UINT8, FL_(coolstart), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_coolstart), 24, 35);
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &heatondelay,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_DIV4,
                                  FL_(heatondelay),
                                  DeviceValueUOM::HOURS,
                                  MAKE_CF_CB(set_heatondelay),
                                  1,
                                  48);
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &heatoffdelay,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_DIV4,
                                  FL_(heatoffdelay),
                                  DeviceValueUOM::HOURS,
                                  MAKE_CF_CB(set_heatoffdelay),
                                  1,
                                  48);
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &coolondelay,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_DIV4,
                                  FL_(coolondelay),
                                  DeviceValueUOM::HOURS,
                                  MAKE_CF_CB(set_coolondelay),
                                  1,
                                  48);
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &cooloffdelay,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_DIV4,
                                  FL_(cooloffdelay),
                                  DeviceValueUOM::HOURS,
                                  MAKE_CF_CB(set_cooloffdelay),
                                  1,
                                  48);
        }
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &auxHeaterMode_,
                              DeviceValueType::ENUM,
                              FL_(enum_wwMode2),
                              FL_(auxHeaterMode),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_auxHeaterMode));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &poolMode_,
                              DeviceValueType::ENUM,
                              FL_(enum_wwMode2),
                              FL_(poolMode),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_poolMode));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &poolFlowTemp_,
                              DeviceValueType::UINT8,
                              FL_(poolFlowTemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_poolFlowTemp));

        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC10:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &heatingpid_,
                              DeviceValueType::ENUM,
                              FL_(enum_PID),
                              FL_(heatingPID),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_heatingpid));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &backlight_, DeviceValueType::BOOL, FL_(backlight), DeviceValueUOM::NONE, MAKE_CF_CB(set_backlight));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20_N:
    case EMSdevice::EMS_DEVICE_FLAG_RC25:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(dateTime), DeviceValueUOM::NONE); // can't set datetime
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMinExtTemperature_,
                              DeviceValueType::INT8,
                              FL_(ibaMinExtTemperature),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_minexttemp));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(dateTime), DeviceValueUOM::NONE); // can't set datetime
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(dateTime), DeviceValueUOM::NONE); // can't set datetime
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaClockOffset_,
                              DeviceValueType::INT8,
                              FL_(ibaClockOffset),
                              DeviceValueUOM::SECONDS,
                              MAKE_CF_CB(set_clockoffset)); // offset (in sec) to clock, 0xff=-1s, 0x02=2s
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &autodst_, DeviceValueType::BOOL, FL_(autodst), DeviceValueUOM::NONE, MAKE_CF_CB(set_autodst));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaLanguage_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaLanguage_RC30),
                              FL_(ibaLanguage),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_language));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &backlight_, DeviceValueType::BOOL, FL_(backlight), DeviceValueUOM::NONE, MAKE_CF_CB(set_backlight));
        register_device_value(
            DeviceValueTAG::TAG_DEVICE_DATA, &brightness_, DeviceValueType::INT8, FL_(brightness), DeviceValueUOM::NONE, MAKE_CF_CB(set_brightness), -15, 15);
        register_device_value(
            DeviceValueTAG::TAG_DEVICE_DATA, &mixingvalves_, DeviceValueType::UINT8, FL_(mixingvalves), DeviceValueUOM::NONE, MAKE_CF_CB(set_mixingvalves), 0, 2);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaBuildingType_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaBuildingType),
                              FL_(ibaBuildingType),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_building));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &heatingpid_,
                              DeviceValueType::ENUM,
                              FL_(enum_PID),
                              FL_(heatingPID),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_heatingpid));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &preheating_, DeviceValueType::BOOL, FL_(preheating), DeviceValueUOM::NONE, MAKE_CF_CB(set_preheating));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30_N:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(dateTime), DeviceValueUOM::NONE); // can't set datetime
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMainDisplay_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaMainDisplay),
                              FL_(ibaMainDisplay),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_display));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ibaLanguage_, DeviceValueType::ENUM, FL_(enum_ibaLanguage), FL_(ibaLanguage), DeviceValueUOM::NONE);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaClockOffset_,
                              DeviceValueType::INT8,
                              FL_(ibaClockOffset),
                              DeviceValueUOM::SECONDS,
                              MAKE_CF_CB(set_clockoffset)); // offset (in sec) to clock, 0xff=-1s, 0x02=2s
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMinExtTemperature_,
                              DeviceValueType::INT8,
                              FL_(ibaMinExtTemperature),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_minexttemp));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &tempsensor1_,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(tempsensor1),
                              DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &tempsensor2_,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(tempsensor2),
                              DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ibaDamping_, DeviceValueType::BOOL, FL_(damping), DeviceValueUOM::NONE, MAKE_CF_CB(set_damping));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dampedoutdoortemp_, DeviceValueType::INT8, FL_(dampedoutdoortemp), DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaBuildingType_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaBuildingType),
                              FL_(ibaBuildingType),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_building));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC35:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &dateTime_,
                              DeviceValueType::STRING,
                              FL_(tpl_datetime),
                              FL_(dateTime),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_datetime));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp),
                              -5,
                              5);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMinExtTemperature_,
                              DeviceValueType::INT8,
                              FL_(ibaMinExtTemperature),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_minexttemp),
                              -30,
                              0);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &tempsensor1_,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(tempsensor1),
                              DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &tempsensor2_,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(tempsensor2),
                              DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ibaDamping_, DeviceValueType::BOOL, FL_(damping), DeviceValueUOM::NONE, MAKE_CF_CB(set_damping));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dampedoutdoortemp_, DeviceValueType::INT8, FL_(dampedoutdoortemp), DeviceValueUOM::DEGREES);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaBuildingType_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaBuildingType),
                              FL_(ibaBuildingType),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_building));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_JUNKERS:
        // FR100 is not writable, see. https://github.com/emsesp/EMS-ESP32/issues/536
        // FW500 is not writable, see. https://github.com/emsesp/EMS-ESP32/issues/666
        if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(tpl_datetime), FL_(dateTime), DeviceValueUOM::NONE);
        } else {
            register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                                  &dateTime_,
                                  DeviceValueType::STRING,
                                  FL_(tpl_datetime),
                                  FL_(dateTime),
                                  DeviceValueUOM::NONE,
                                  MAKE_CF_CB(set_datetime));
        }

        // display settings and room sensor calibration, all from 0x11E, #3329
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMainDisplay_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaMainDisplayJ),
                              FL_(ibaMainDisplay),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_display));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaLanguage_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaLanguageJ),
                              FL_(ibaLanguage),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_language));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaDateFormat_,
                              DeviceValueType::ENUM,
                              FL_(enum_ibaDateFormatJ),
                              FL_(ibaDateFormat),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_dateformat));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaContrast_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(ibaContrast),
                              DeviceValueUOM::PERCENT,
                              MAKE_CF_CB(set_contrast),
                              25,
                              75);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaCalIntTemperature_,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(ibaCalIntTemperature),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_calinttemp),
                              -3,
                              3);

        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaBuildingType_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_MUL10,
                              FL_(ibaBuildingType),
                              DeviceValueUOM::PERCENT,
                              MAKE_CF_CB(set_building));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &ibaMinExtTemperature_,
                              DeviceValueType::INT8,
                              FL_(ibaMinExtTemperature),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_minexttemp));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &hybridStrategy_,
                              DeviceValueType::ENUM,
                              FL_(enum_hybridStrategy),
                              FL_(hybridStrategy),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_hybridStrategy));
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &switchOverTemp_,
                              DeviceValueType::INT8,
                              FL_(switchOverTemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_switchOverTemp),
                              -20,
                              20);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &energyCostRatio_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(energyCostRatio),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_energyCostRatio),
                              0,
                              20);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &fossileFactor_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(fossileFactor),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_fossileFactor),
                              0,
                              5);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &electricFactor_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(electricFactor),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_electricFactor),
                              0,
                              5);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &delayBoiler_,
                              DeviceValueType::UINT8,
                              FL_(delayBoiler),
                              DeviceValueUOM::MINUTES,
                              MAKE_CF_CB(set_delayBoiler),
                              5,
                              120);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                              &tempDiffBoiler_,
                              DeviceValueType::UINT8,
                              FL_(tempDiffBoiler),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_tempDiffBoiler),
                              1,
                              99);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_EASY:
        // Easy TC100 have no date/time, see issue #100, not sure about CT200, so leave it.
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(dateTime), DeviceValueUOM::NONE); // can't set datetime
        break;
    case EMSdevice::EMS_DEVICE_FLAG_CR11:
        break;
    case EMSdevice::EMS_DEVICE_FLAG_CRF:
    default:
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &dateTime_, DeviceValueType::STRING, FL_(dateTime), DeviceValueUOM::NONE); // can't set datetime
        break;
    }

#if defined(EMSESP_STANDALONE)
    // if we're just dumping out values, create a single dummy hc
    auto new_hc = std::make_shared<Thermostat::HeatingCircuit>(1, this->model()); // hc 1
    heating_circuits_.push_back(new_hc);
    register_device_values_hc(new_hc);

    // also a dhw circuit...
    auto new_dhw = std::make_shared<Thermostat::DhwCircuit>(0); // offset 0, dhw num 1
    dhw_circuits_.push_back(new_dhw);
    register_device_values_dhw(new_dhw);
#endif
}

// registers the values for a heating circuit
void Thermostat::register_device_values_hc(std::shared_ptr<Thermostat::HeatingCircuit> hc) {
    uint8_t model = hc->get_model();

    // heating circuit
    int8_t tag = DeviceValueTAG::TAG_HC1 + hc->hc();

    // different logic on how temperature values are stored, depending on model
    uint8_t seltemp_divider;
    uint8_t roomtemp_divider;

    if (model == EMSdevice::EMS_DEVICE_FLAG_EASY) {
        seltemp_divider  = DeviceValueNumOp::DV_NUMOP_DIV100;
        roomtemp_divider = DeviceValueNumOp::DV_NUMOP_DIV100;
    } else if (model == EMSdevice::EMS_DEVICE_FLAG_JUNKERS) {
        seltemp_divider  = DeviceValueNumOp::DV_NUMOP_DIV10;
        roomtemp_divider = DeviceValueNumOp::DV_NUMOP_DIV10;
    } else {
        seltemp_divider  = DeviceValueNumOp::DV_NUMOP_DIV2;
        roomtemp_divider = DeviceValueNumOp::DV_NUMOP_DIV10;
    }

    if (has_flags(EMSdevice::EMS_DEVICE_FLAG_NO_WRITE)) {
        register_device_value(tag, &hc->selTemp, DeviceValueType::INT16, seltemp_divider, FL_(selRoomTemp), DeviceValueUOM::DEGREES);
    } else {
        register_device_value(tag, &hc->selTemp, DeviceValueType::INT16, seltemp_divider, FL_(selRoomTemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_temp), 0, 30);
    }

    register_device_value(tag, &hc->roomTemp, DeviceValueType::INT16, roomtemp_divider, FL_(roomTemp), DeviceValueUOM::DEGREES);
    register_device_value(tag, &hc->climate, DeviceValueType::ENUM, FL_(enum_climate), FL_(haclimate), DeviceValueUOM::NONE, nullptr, 5, 30);

    switch (model) {
    case EMSdevice::EMS_DEVICE_FLAG_RC10:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode6), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(daytemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_daytemp));
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(nighttemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nighttemp));
        register_device_value(tag, &hc->reducehours, DeviceValueType::UINT8, FL_(reducehours), DeviceValueUOM::HOURS, MAKE_CF_CB(set_reducehours));
        register_device_value(tag, &hc->reduceminutes, DeviceValueType::UINT16, FL_(reduceminutes), DeviceValueUOM::MINUTES);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC100:
    case EMSdevice::EMS_DEVICE_FLAG_RC300:
    case EMSdevice::EMS_DEVICE_FLAG_R3000:
    case EMSdevice::EMS_DEVICE_FLAG_BC400:
    case EMSdevice::EMS_DEVICE_FLAG_UI800:
    case EMSdevice::EMS_DEVICE_FLAG_CR120:
    case EMSdevice::EMS_DEVICE_FLAG_HMC310:
    case EMSdevice::EMS_DEVICE_FLAG_RC300V11:
        if (model == EMSdevice::EMS_DEVICE_FLAG_BC400 || model == EMSdevice::EMS_DEVICE_FLAG_UI800 || model == EMSdevice::EMS_DEVICE_FLAG_CR120) {
            register_device_value(tag, &hc->mode_new, DeviceValueType::ENUM, FL_(enum_mode2), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        } else {
            register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        }

        register_device_value(tag, &hc->modetype, DeviceValueType::ENUM, FL_(enum_modetype), FL_(modetype), DeviceValueUOM::NONE);
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(ecotemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_ecotemp));
        register_device_value(tag,
                              &hc->manualtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(manualtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_manualtemp));
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(comforttemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_comforttemp));
        register_device_value(tag, &hc->summertemp, DeviceValueType::UINT8, FL_(summertemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_summertemp), 10, 30);
        register_device_value(tag, &hc->designtemp, DeviceValueType::UINT8, FL_(designtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_designtemp));
        register_device_value(tag, &hc->offsettemp, DeviceValueType::INT8, FL_(offsettemp), DeviceValueUOM::DEGREES_R, MAKE_CF_CB(set_offsettemp));
        register_device_value(tag, &hc->baseflowtemp, DeviceValueType::UINT8, FL_(baseflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_baseflowtemp));
        register_device_value(tag, &hc->minflowtemp, DeviceValueType::UINT8, FL_(minflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_minflowtemp));
        register_device_value(tag, &hc->maxflowtemp, DeviceValueType::UINT8, FL_(maxflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_maxflowtemp));
        register_device_value(tag, &hc->roominfluence, DeviceValueType::UINT8, FL_(roominfluence), DeviceValueUOM::DEGREES_R, MAKE_CF_CB(set_roominfluence));
        register_device_value(tag,
                              &hc->roominfl_factor,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(roominfl_factor),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_roominfl_factor));
        register_device_value(tag, &hc->curroominfl, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(curroominfl), DeviceValueUOM::DEGREES_R);
        register_device_value(
            tag, &hc->nofrostmode, DeviceValueType::ENUM, FL_(enum_nofrostmode1), FL_(nofrostmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_nofrostmode));
        register_device_value(tag, &hc->nofrosttemp, DeviceValueType::INT8, FL_(nofrosttemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nofrosttemp));
        register_device_value(tag, &hc->targetflowtemp, DeviceValueType::UINT8, FL_(targetflowtemp), DeviceValueUOM::DEGREES);
        register_device_value(
            tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        register_device_value(
            tag, &hc->summersetmode, DeviceValueType::ENUM, FL_(enum_summermode), FL_(summersetmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_summermode));
        register_device_value(tag,
                              &hc->hpoperatingmode,
                              DeviceValueType::ENUM,
                              FL_(enum_hpoperatingmode),
                              FL_(hpoperatingmode),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_summermode));
        register_device_value(tag, &hc->summermode, DeviceValueType::ENUM, FL_(enum_summer), FL_(summermode), DeviceValueUOM::NONE);
        register_device_value(tag, &hc->hpoperatingstate, DeviceValueType::ENUM, FL_(enum_operatingstate), FL_(hpoperatingstate), DeviceValueUOM::NONE);
        register_device_value(tag, &hc->vacationmode, DeviceValueType::BOOL, FL_(vacationmode), DeviceValueUOM::NONE);
        if (model == EMSdevice::EMS_DEVICE_FLAG_RC100 || model == EMSdevice::EMS_DEVICE_FLAG_CR120) {
            register_device_value(
                tag, &hc->controlmode, DeviceValueType::ENUM, FL_(enum_controlmode), FL_(controlmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_controlmode));
        } else {
            register_device_value(
                tag, &hc->controlmode, DeviceValueType::ENUM, FL_(enum_controlmode1), FL_(controlmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_controlmode));
        }

        register_device_value(tag, &hc->program, DeviceValueType::ENUM, FL_(enum_progMode), FL_(program), DeviceValueUOM::NONE, MAKE_CF_CB(set_program));
        register_device_value(tag,
                              &hc->tempautotemp,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(tempautotemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_tempautotemp),
                              -1,
                              30);
        register_device_value(
            tag, &hc->cooltemp, DeviceValueType::INT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(cooltemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_cooltemp), -1, 30);
        register_device_value(tag, &hc->fastHeatup, DeviceValueType::UINT8, FL_(fastheatup), DeviceValueUOM::PERCENT, MAKE_CF_CB(set_fastheatup));
        register_device_value(
            tag, &hc->comfortPointOffset, DeviceValueType::UINT8, FL_(comfortPointOffset), DeviceValueUOM::DEGREES_R, MAKE_CF_CB(set_comfortPointOffset), 0, 10);
        register_device_value(
            tag, &hc->comfortPointTemp, DeviceValueType::INT8, FL_(comfortPointTemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_comfortPointTemp), -5, 15);
        register_device_value(tag,
                              &hc->switchonoptimization,
                              DeviceValueType::BOOL,
                              FL_(switchonoptimization),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_switchonoptimization));
        register_device_value(tag, &hc->reducemode, DeviceValueType::ENUM, FL_(enum_reducemode1), FL_(reducemode), DeviceValueUOM::NONE, MAKE_CF_CB(set_reducemode));
        register_device_value(tag, &hc->noreducetemp, DeviceValueType::INT8, FL_(noreducetemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_noreducetemp));
        register_device_value(tag, &hc->reducetemp, DeviceValueType::INT8, FL_(reducetemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_reducetemp));
        register_device_value(tag, &hc->wwprio, DeviceValueType::BOOL, FL_(wwprio), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwprio));
        register_device_value(tag, &hc->cooling, DeviceValueType::BOOL, FL_(hpcooling), DeviceValueUOM::NONE, MAKE_CF_CB(set_cooling));
        register_device_value(tag, &hc->coolingon, DeviceValueType::BOOL, FL_(coolingOn), DeviceValueUOM::NONE);

        register_device_value(tag, &hc->hpmode, DeviceValueType::ENUM, FL_(enum_hpmode), FL_(hpmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_hpmode));
        register_device_value(tag, &hc->dewoffset, DeviceValueType::UINT8, FL_(dewoffset), DeviceValueUOM::K, MAKE_CF_CB(set_dewoffset), 2, 10);
        register_device_value(tag, &hc->roomtempdiff, DeviceValueType::UINT8, FL_(roomtempdiff), DeviceValueUOM::K, MAKE_CF_CB(set_roomtempdiff));
        register_device_value(tag, &hc->hpminflowtemp, DeviceValueType::UINT8, FL_(hpminflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_hpminflowtemp), 7, 35);
        register_device_value(tag, &hc->hpminflowwith, DeviceValueType::UINT8, FL_(hpminflowwith), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_hpminflowwith), 7, 35);
        register_device_value(
            tag, &hc->hpminflowwithout, DeviceValueType::UINT8, FL_(hpminflowwithout), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_hpminflowwithout), 7, 35);
        register_device_value(tag, &hc->dewpointcontrol, DeviceValueType::BOOL, FL_(dewpointcontrol), DeviceValueUOM::NONE, MAKE_CF_CB(set_dewpointcontrol));
        if (model == EMSdevice::EMS_DEVICE_FLAG_BC400) {
            register_device_value(tag, &hc->control, DeviceValueType::ENUM, FL_(enum_control2), FL_(control), DeviceValueUOM::NONE, MAKE_CF_CB(set_control));
        } else if (model == EMSdevice::EMS_DEVICE_FLAG_UI800) {
            register_device_value(tag, &hc->control, DeviceValueType::ENUM, FL_(enum_control3), FL_(control), DeviceValueUOM::NONE, MAKE_CF_CB(set_control));
        } else if (device_id() == 0x10) { // only master thermostats have control by remote
            register_device_value(tag, &hc->control, DeviceValueType::ENUM, FL_(enum_control1), FL_(control), DeviceValueUOM::NONE, MAKE_CF_CB(set_control));
        }

        // RC100/CR120 at 0x18 are the remote. The same model at 0x10 (a CW100 used as the only controller) can take one.
        if (device_id() == 0x10 || (model != EMSdevice::EMS_DEVICE_FLAG_RC100 && model != EMSdevice::EMS_DEVICE_FLAG_CR120)) {
            register_device_value(tag,
                                  &hc->remotetemp,
                                  DeviceValueType::INT16,
                                  DeviceValueNumOp::DV_NUMOP_DIV10,
                                  FL_(remotetemp),
                                  DeviceValueUOM::DEGREES,
                                  MAKE_CF_CB(set_remotetemp),
                                  -1,
                                  101);
            hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF; // registration resets to NOTSET; keep HA number stateful
            register_device_value(tag, &hc->remotehum, DeviceValueType::CMD, FL_(remotehum), DeviceValueUOM::PERCENT, MAKE_CF_CB(set_remotehum), -1, 101);
        }

        register_device_value(tag, &hc->heatondelay, DeviceValueType::UINT8, FL_(heatondelay), DeviceValueUOM::HOURS, MAKE_CF_CB(set_heatondelay), 1, 48);
        register_device_value(tag, &hc->heatoffdelay, DeviceValueType::UINT8, FL_(heatoffdelay), DeviceValueUOM::HOURS, MAKE_CF_CB(set_heatoffdelay), 1, 48);
        register_device_value(tag, &hc->coolondelay, DeviceValueType::UINT8, FL_(coolondelay), DeviceValueUOM::HOURS, MAKE_CF_CB(set_coolondelay), 1, 48);
        register_device_value(tag, &hc->cooloffdelay, DeviceValueType::UINT8, FL_(cooloffdelay), DeviceValueUOM::HOURS, MAKE_CF_CB(set_cooloffdelay), 1, 48);
        register_device_value(tag, &hc->instantstart, DeviceValueType::UINT8, FL_(instantstart), DeviceValueUOM::K, MAKE_CF_CB(set_instantstart), 1, 10);
        register_device_value(tag, &hc->coolstart, DeviceValueType::UINT8, FL_(coolstart), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_coolstart), 20, 35);
        register_device_value(tag, &hc->boost, DeviceValueType::BOOL, FL_(boost), DeviceValueUOM::NONE, MAKE_CF_CB(set_boost));
        register_device_value(tag, &hc->boosttime, DeviceValueType::UINT8, FL_(boosttime), DeviceValueUOM::HOURS, MAKE_CF_CB(set_boosttime));
        register_device_value(tag,
                              &hc->switchProgMode,
                              DeviceValueType::ENUM,
                              FL_(enum_switchProgMode),
                              FL_(switchProgMode),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_switchProgMode));
        if (hasSwitchProg()) {
            // one day of the weekly program. Send the day name to show another day. #3520
            register_device_value(
                tag, &hc->switchtime1, DeviceValueType::STRING, FL_(tpl_switchtime_rc300), FL_(switchtime), DeviceValueUOM::NONE, MAKE_CF_CB(set_switchtime1));
        }

        register_device_value(tag,
                              &hc->redThreshold,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(redthreshold),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_redthreshold),
                              12,
                              22);
        register_device_value(tag, &hc->solarInfl, DeviceValueType::INT8, FL_(solarinfl), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_solarinfl), -5, 0);
        register_device_value(tag, &hc->currSolarInfl, DeviceValueType::INT8, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(currsolarinfl), DeviceValueUOM::DEGREES);
        register_device_value(tag, &hc->heatingpid, DeviceValueType::ENUM, FL_(enum_PID), FL_(heatingPID), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingpid));
        register_device_value(tag, &hc->pumpopt, DeviceValueType::BOOL, FL_(pumpopt), DeviceValueUOM::NONE, MAKE_CF_CB(set_pumpopt));
        register_device_value(tag,
                              &hc->inttimefloor,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_MUL10,
                              FL_(inttimefloor),
                              DeviceValueUOM::MINUTES,
                              MAKE_CF_CB(set_inttimefloor),
                              160,
                              320);
        register_device_value(tag, &hc->inttime, DeviceValueType::UINT8, FL_(inttime), DeviceValueUOM::MINUTES, MAKE_CF_CB(set_inttime), 3, 80);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_CRF:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode5), FL_(mode), DeviceValueUOM::NONE);
        register_device_value(tag, &hc->modetype, DeviceValueType::ENUM, FL_(enum_modetype5), FL_(modetype), DeviceValueUOM::NONE);
        register_device_value(tag, &hc->targetflowtemp, DeviceValueType::UINT8, FL_(targetflowtemp), DeviceValueUOM::DEGREES);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_CR11:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode7), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        register_device_value(tag, &hc->targetflowtemp, DeviceValueType::UINT8, FL_(targetflowtemp), DeviceValueUOM::DEGREES);
        register_device_value(
            tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode2), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        register_device_value(tag,
                              &hc->manualtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(manualtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_manualtemp));
        register_device_value(
            tag, &hc->nofrosttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(offtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_offtemp));
        register_device_value(tag,
                              &hc->daylowtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(daylowtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_daylowtemp));
        register_device_value(tag,
                              &hc->daymidtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(daymidtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_daymidtemp));
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(dayhightemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_daytemp));
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(nighttemp2), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nighttemp));
        register_device_value(
            tag, &hc->switchtime1, DeviceValueType::STRING, FL_(tpl_switchtime1), FL_(switchtime), DeviceValueUOM::NONE, MAKE_CF_CB(set_switchtime1));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20_N:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode3), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        register_device_value(tag, &hc->modetype, DeviceValueType::ENUM, FL_(enum_modetype3), FL_(modetype), DeviceValueUOM::NONE);
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(daytemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_daytemp));
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(nighttemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nighttemp));
        register_device_value(tag, &hc->program, DeviceValueType::ENUM, FL_(enum_progMode3), FL_(program), DeviceValueUOM::NONE, MAKE_CF_CB(set_program));
        register_device_value(tag, &hc->minflowtemp, DeviceValueType::UINT8, FL_(minflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_minflowtemp));
        register_device_value(tag, &hc->maxflowtemp, DeviceValueType::UINT8, FL_(maxflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_maxflowtemp));
        register_device_value(tag,
                              &hc->tempautotemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(tempautotemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_tempautotemp));
        register_device_value(
            tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        register_device_value(tag, &hc->summertemp, DeviceValueType::UINT8, FL_(summertemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_summertemp), 10, 30);
        register_device_value(tag, &hc->summermode, DeviceValueType::ENUM, FL_(enum_summer), FL_(summermode), DeviceValueUOM::NONE);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC25:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode3), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        register_device_value(tag, &hc->modetype, DeviceValueType::ENUM, FL_(enum_modetype3), FL_(modetype), DeviceValueUOM::NONE);
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(daytemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_daytemp));
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(nighttemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nighttemp));
        register_device_value(tag, &hc->program, DeviceValueType::ENUM, FL_(enum_progMode3), FL_(program), DeviceValueUOM::NONE, MAKE_CF_CB(set_program));
        register_device_value(tag, &hc->minflowtemp, DeviceValueType::UINT8, FL_(minflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_minflowtemp));
        register_device_value(tag, &hc->maxflowtemp, DeviceValueType::UINT8, FL_(maxflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_maxflowtemp));
        register_device_value(tag,
                              &hc->tempautotemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(tempautotemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_tempautotemp));
        register_device_value(
            tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        register_device_value(tag, &hc->summertemp, DeviceValueType::UINT8, FL_(summertemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_summertemp), 9, 25);
        register_device_value(tag, &hc->summermode, DeviceValueType::ENUM, FL_(enum_summer), FL_(summermode), DeviceValueUOM::NONE);
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode2), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        // register_device_value(tag, &hc->holiday, DeviceValueType::STRING, FL_(tpl_holidays), FL_(holidays), DeviceValueUOM::NONE, MAKE_CF_CB(set_holiday));
        // register_device_value(tag, &hc->vacation, DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations), DeviceValueUOM::NONE, MAKE_CF_CB(set_vacation));
        register_device_value(tag, &hc->pause, DeviceValueType::UINT8, FL_(pause), DeviceValueUOM::HOURS, MAKE_CF_CB(set_pause));
        register_device_value(tag, &hc->party, DeviceValueType::UINT8, FL_(party), DeviceValueUOM::HOURS, MAKE_CF_CB(set_party));
        register_device_value(tag, &vacation[0], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations1), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation1));
        register_device_value(tag, &vacation[1], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations2), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation2));
        register_device_value(tag, &vacation[2], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations3), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation3));
        register_device_value(tag, &vacation[3], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations4), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation4));
        register_device_value(tag, &vacation[4], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations5), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation5));
        register_device_value(tag, &vacation[5], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations6), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation6));
        register_device_value(tag, &vacation[6], DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations7), DeviceValueUOM::NONE, MAKE_CF_CB(set_RC30Vacation7));
        register_device_value(tag, &hc->program, DeviceValueType::ENUM, FL_(enum_progMode5), FL_(program), DeviceValueUOM::NONE, MAKE_CF_CB(set_program));
        register_device_value(
            tag, &hc->switchtime1, DeviceValueType::STRING, FL_(tpl_switchtime1), FL_(switchtime1), DeviceValueUOM::NONE, MAKE_CF_CB(set_switchtime1));
        register_device_value(
            tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        register_device_value(
            tag, &hc->controlmode, DeviceValueType::ENUM, FL_(enum_controlmode2), FL_(controlmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_controlmode));
        register_device_value(tag,
                              &hc->holidaytemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(holidaytemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_holidaytemp));
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(nighttemp2), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nighttemp));
        register_device_value(tag,
                              &hc->daylowtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(daylowtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_daylowtemp));
        register_device_value(tag,
                              &hc->daymidtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(daymidtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_daymidtemp));
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(dayhightemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_daytemp));
        register_device_value(tag,
                              &hc->manualtemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(manualtemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_manualtemp));
        register_device_value(
            tag, &hc->nofrosttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(offtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_offtemp));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30_N:
    case EMSdevice::EMS_DEVICE_FLAG_RC35:
        register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode3), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        register_device_value(tag, &hc->modetype, DeviceValueType::ENUM, FL_(enum_modetype3), FL_(modetype), DeviceValueUOM::NONE);
        register_device_value(
            tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(daytemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_daytemp), 10, 30);
        register_device_value(tag,
                              &hc->nighttemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(nighttemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_nighttemp),
                              10,
                              30);
        register_device_value(tag, &hc->designtemp, DeviceValueType::UINT8, FL_(designtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_designtemp), 30, 90);
        register_device_value(tag,
                              &hc->offsettemp,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(offsettemp),
                              DeviceValueUOM::DEGREES_R,
                              MAKE_CF_CB(set_offsettemp),
                              -5,
                              5);
        register_device_value(tag,
                              &hc->holidaytemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(holidaytemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_holidaytemp),
                              5,
                              30);
        register_device_value(tag, &hc->targetflowtemp, DeviceValueType::UINT8, FL_(targetflowtemp), DeviceValueUOM::DEGREES);
        register_device_value(tag, &hc->summertemp, DeviceValueType::UINT8, FL_(summertemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_summertemp), 9, 25);
        register_device_value(tag, &hc->summermode, DeviceValueType::ENUM, FL_(enum_summer), FL_(summermode), DeviceValueUOM::NONE);
        register_device_value(tag, &hc->holidaymode, DeviceValueType::BOOL, FL_(holidaymode), DeviceValueUOM::NONE);
        register_device_value(tag, &hc->nofrosttemp, DeviceValueType::INT8, FL_(nofrosttemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_nofrosttemp), -20, 10);
        register_device_value(
            tag, &hc->nofrostmode, DeviceValueType::ENUM, FL_(enum_nofrostmode), FL_(nofrostmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_nofrostmode));
        register_device_value(tag, &hc->roominfluence, DeviceValueType::UINT8, FL_(roominfluence), DeviceValueUOM::DEGREES_R, MAKE_CF_CB(set_roominfluence), 0, 10);
        register_device_value(tag, &hc->minflowtemp, DeviceValueType::UINT8, FL_(minflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_minflowtemp), 5, 70);
        register_device_value(tag, &hc->maxflowtemp, DeviceValueType::UINT8, FL_(maxflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_maxflowtemp), 30, 90);
        register_device_value(tag, &hc->flowtempoffset, DeviceValueType::UINT8, FL_(flowtempoffset), DeviceValueUOM::DEGREES_R, MAKE_CF_CB(set_flowtempoffset), 0, 20);
        register_device_value(
            tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        register_device_value(tag, &hc->reducemode, DeviceValueType::ENUM, FL_(enum_reducemode), FL_(reducemode), DeviceValueUOM::NONE, MAKE_CF_CB(set_reducemode));
        register_device_value(
            tag, &hc->controlmode, DeviceValueType::ENUM, FL_(enum_controlmode2), FL_(controlmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_controlmode));
        register_device_value(tag, &hc->control, DeviceValueType::ENUM, FL_(enum_control), FL_(control), DeviceValueUOM::NONE, MAKE_CF_CB(set_control));
        register_device_value(tag, &hc->holiday, DeviceValueType::STRING, FL_(tpl_holidays), FL_(holidays), DeviceValueUOM::NONE, MAKE_CF_CB(set_holiday));
        register_device_value(tag, &hc->vacation, DeviceValueType::STRING, FL_(tpl_holidays), FL_(vacations), DeviceValueUOM::NONE, MAKE_CF_CB(set_vacation));
        register_device_value(tag,
                              &hc->program,
                              DeviceValueType::ENUM,
                              hasOwn2() ? FL_(enum_progMode2) : FL_(enum_progMode5),
                              FL_(program),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_program));
        register_device_value(tag, &hc->pause, DeviceValueType::UINT8, FL_(pause), DeviceValueUOM::HOURS, MAKE_CF_CB(set_pause), 0, 99);
        register_device_value(tag, &hc->party, DeviceValueType::UINT8, FL_(party), DeviceValueUOM::HOURS, MAKE_CF_CB(set_party), 0, 99);
        register_device_value(tag,
                              &hc->tempautotemp,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(tempautotemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_tempautotemp),
                              0,
                              30);
        register_device_value(tag, &hc->noreducetemp, DeviceValueType::INT8, FL_(noreducetemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_noreducetemp), -31, 10);
        register_device_value(tag, &hc->reducetemp, DeviceValueType::INT8, FL_(reducetemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_reducetemp), -20, 10);
        register_device_value(tag, &hc->vacreducetemp, DeviceValueType::INT8, FL_(vacreducetemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_vacreducetemp), -20, 10);
        register_device_value(
            tag, &hc->vacreducemode, DeviceValueType::ENUM, FL_(enum_reducemode), FL_(vacreducemode), DeviceValueUOM::NONE, MAKE_CF_CB(set_vacreducemode));
        register_device_value(tag,
                              &hc->remotetemp,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(remotetemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_remotetemp),
                              -1,
                              101);
        hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF; // registration resets to NOTSET; keep HA number stateful
        register_device_value(tag, &hc->wwprio, DeviceValueType::BOOL, FL_(wwprio), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwprio));
        register_device_value(tag,
                              &hc->switchonoptimization,
                              DeviceValueType::BOOL,
                              FL_(switchonoptimization),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_switchonoptimization));
        register_device_value(
            tag, &hc->switchtime1, DeviceValueType::STRING, FL_(tpl_switchtime), FL_(switchtime1), DeviceValueUOM::NONE, MAKE_CF_CB(set_switchtime1));
        if (hasOwn2()) {
            register_device_value(
                tag, &hc->switchtime2, DeviceValueType::STRING, FL_(tpl_switchtime), FL_(switchtime2), DeviceValueUOM::NONE, MAKE_CF_CB(set_switchtime2));
        }
        break;
    case EMSdevice::EMS_DEVICE_FLAG_JUNKERS: {
        // FR50 rejects writes to mode, heattemp and maxflowtemp and re-broadcasts the old value, see #3339
        const bool is_fr50 = (product_id() == 147);
        if (is_fr50) {
            register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode4), FL_(mode), DeviceValueUOM::NONE);
        } else {
            register_device_value(tag, &hc->mode, DeviceValueType::ENUM, FL_(enum_mode4), FL_(mode), DeviceValueUOM::NONE, MAKE_CF_CB(set_mode));
        }
        register_device_value(tag, &hc->modetype, DeviceValueType::ENUM, FL_(enum_modetype4), FL_(modetype), DeviceValueUOM::NONE);
        if (is_fr50) {
            register_device_value(tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(heattemp), DeviceValueUOM::DEGREES);
        } else {
            register_device_value(
                tag, &hc->daytemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(heattemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_heattemp));
        }
        register_device_value(
            tag, &hc->nighttemp, DeviceValueType::UINT8, DeviceValueNumOp::DV_NUMOP_DIV2, FL_(ecotemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_ecotemp));
        register_device_value(tag,
                              &hc->nofrosttemp,
                              DeviceValueType::INT8,
                              DeviceValueNumOp::DV_NUMOP_DIV2,
                              FL_(nofrosttemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_nofrosttemp));
        // FR100/FR120 use 0x0179. Offset 1 is Anpassungsfaktor, not the remote-control byte.
        if (!has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD) && device_id() == 0x10) {
            register_device_value(tag, &hc->control, DeviceValueType::ENUM, FL_(enum_j_control), FL_(control), DeviceValueUOM::NONE, MAKE_CF_CB(set_control));
        }

        register_device_value(tag, &hc->program, DeviceValueType::ENUM, FL_(enum_progMode4), FL_(program), DeviceValueUOM::NONE, MAKE_CF_CB(set_program));
        register_device_value(tag,
                              &hc->remotetemp,
                              DeviceValueType::INT16,
                              DeviceValueNumOp::DV_NUMOP_DIV10,
                              FL_(remotetemp),
                              DeviceValueUOM::DEGREES,
                              MAKE_CF_CB(set_remotetemp),
                              -1,
                              101);
        hc->remotetemp = HeatingCircuit::REMOTETEMP_OFF; // registration resets to NOTSET; keep HA number stateful
        register_device_value(tag, &hc->targetflowtemp, DeviceValueType::UINT8, FL_(targetflowtemp), DeviceValueUOM::DEGREES);
        register_device_value(tag, &hc->holidaymode, DeviceValueType::ENUM, FL_(enum_mode4), FL_(holidaymode), DeviceValueUOM::NONE, MAKE_CF_CB(set_holidaymode));
        register_device_value(tag,
                              &hc->switchonoptimization,
                              DeviceValueType::BOOL,
                              FL_(switchonoptimization),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_switchonoptimization));
        if (is_fr50) {
            register_device_value(tag, &hc->maxflowtemp, DeviceValueType::UINT8, FL_(maxflowtemp), DeviceValueUOM::DEGREES);
        } else {
            register_device_value(tag, &hc->maxflowtemp, DeviceValueType::UINT8, FL_(maxflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_maxflowtemp), 30, 90);
        }
        register_device_value(
            tag, &hc->controlmode, DeviceValueType::ENUM, FL_(enum_controlmode3), FL_(controlmode), DeviceValueUOM::NONE, MAKE_CF_CB(set_controlmode));
        if (has_flags(EMSdevice::EMS_DEVICE_FLAG_JUNKERS_OLD)) {
            // Fachmann menu: Anpassungsfaktor I 0..100%, Verstärkungsfaktor V 40..100%, both in steps of 5
            register_device_value(tag,
                                  &hc->adaptfactor,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_MUL5,
                                  FL_(adaptfactor),
                                  DeviceValueUOM::PERCENT,
                                  MAKE_CF_CB(set_adaptfactor),
                                  0,
                                  100);
            register_device_value(tag,
                                  &hc->gainfactor,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_MUL5,
                                  FL_(gainfactor),
                                  DeviceValueUOM::PERCENT,
                                  MAKE_CF_CB(set_gainfactor),
                                  40,
                                  100);
        } else {
            register_device_value(tag,
                                  &hc->summertemp,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_DIV2,
                                  FL_(summertemp),
                                  DeviceValueUOM::DEGREES,
                                  MAKE_CF_CB(set_summertemp),
                                  9,
                                  25);
            register_device_value(
                tag, &hc->roomsensor, DeviceValueType::ENUM, FL_(enum_roomsensor), FL_(roomsensor), DeviceValueUOM::NONE, MAKE_CF_CB(set_roomsensor));
            register_device_value(tag, &hc->fastHeatup, DeviceValueType::ENUM, FL_(enum_heatup), FL_(heatup), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatup));
            register_device_value(tag, &hc->minflowtemp, DeviceValueType::UINT8, FL_(minflowtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_minflowtemp), 5, 70);
            register_device_value(tag, &hc->designtemp, DeviceValueType::UINT8, FL_(designtemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_designtemp), 30, 90);
            register_device_value(tag,
                                  &hc->roominfluence,
                                  DeviceValueType::ENUM,
                                  FL_(enum_roominfluence),
                                  FL_(roominfluence),
                                  DeviceValueUOM::NONE,
                                  MAKE_CF_CB(set_roominfl_mode));
            register_device_value(tag,
                                  &hc->roominfl_factor,
                                  DeviceValueType::UINT8,
                                  DeviceValueNumOp::DV_NUMOP_MUL10,
                                  FL_(roominfl_factor),
                                  DeviceValueUOM::PERCENT,
                                  MAKE_CF_CB(set_roominfl_factor));
            register_device_value(
                tag, &hc->heatingtype, DeviceValueType::ENUM, FL_(enum_heatingtype1), FL_(heatingtype), DeviceValueUOM::NONE, MAKE_CF_CB(set_heatingtype));
        }

        break;
    }
    default:
        break;
    }
}

// registers the values for a heating circuit
void Thermostat::register_device_values_dhw(std::shared_ptr<Thermostat::DhwCircuit> dhw) {
    int8_t tag = dhw->id();
    switch (this->model()) {
    case EMSdevice::EMS_DEVICE_FLAG_RC100:
    case EMSdevice::EMS_DEVICE_FLAG_RC300:
    case EMSdevice::EMS_DEVICE_FLAG_R3000:
    case EMSdevice::EMS_DEVICE_FLAG_BC400:
    case EMSdevice::EMS_DEVICE_FLAG_UI800:
    case EMSdevice::EMS_DEVICE_FLAG_CR120:
    case EMSdevice::EMS_DEVICE_FLAG_HMC310:
    case EMSdevice::EMS_DEVICE_FLAG_RC300V11:
        if (model() == EMSdevice::EMS_DEVICE_FLAG_BC400 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310) {
            register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode4), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        } else if (model() == EMSdevice::EMS_DEVICE_FLAG_R3000) {
            register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode5), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        } else if (model() == EMSdevice::EMS_DEVICE_FLAG_CR120) {
            register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode6), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        } else if (model() == EMSdevice::EMS_DEVICE_FLAG_RC100) {
            register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode2), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        } else {
            register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        }

        register_device_value(tag, &dhw->wwModeType_, DeviceValueType::ENUM, FL_(enum_wwModeType), FL_(modetype), DeviceValueUOM::NONE);
        register_device_value(tag, &dhw->wwSetTemp_, DeviceValueType::UINT8, FL_(wwSetTemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_wwtemp));
        register_device_value(tag, &dhw->wwSetTempLow_, DeviceValueType::UINT8, FL_(wwSetTempLow), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_wwtemplow));
        if (model() == EMSdevice::EMS_DEVICE_FLAG_BC400 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310) {
            register_device_value(
                tag, &dhw->wwCircMode_, DeviceValueType::ENUM, FL_(enum_wwCircMode2), FL_(wwCircMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwcircmode));
        } else {
            register_device_value(
                tag, &dhw->wwCircMode_, DeviceValueType::ENUM, FL_(enum_wwCircMode), FL_(wwCircMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwcircmode));
        }
        register_device_value(tag,
                              &dhw->wwChargeDuration_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_MUL15,
                              FL_(wwChargeDuration),
                              DeviceValueUOM::MINUTES,
                              MAKE_CF_CB(set_wwchargeduration),
                              15,
                              2880);
        register_device_value(tag, &dhw->wwCharge_, DeviceValueType::BOOL, FL_(wwCharge), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwcharge));
        register_device_value(tag, &dhw->wwExtra_, DeviceValueType::BOOL, FL_(wwExtra), DeviceValueUOM::NONE);
        register_device_value(tag, &dhw->wwDisinfecting_, DeviceValueType::BOOL, FL_(wwDisinfecting), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfect));
        register_device_value(
            tag, &dhw->wwDisinfectDay_, DeviceValueType::ENUM, FL_(enum_dayOfWeek), FL_(wwDisinfectDay), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectDay));
        register_device_value(tag,
                              &dhw->wwDisinfectHour_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_MUL15,
                              FL_(wwDisinfectTime),
                              DeviceValueUOM::MINUTES,
                              MAKE_CF_CB(set_wwDisinfectHour),
                              0,
                              1431);
        register_device_value(tag, &dhw->wwDailyHeating_, DeviceValueType::BOOL, FL_(wwDailyHeating), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDailyHeating));
        register_device_value(tag,
                              &dhw->wwDailyHeatTime_,
                              DeviceValueType::UINT8,
                              DeviceValueNumOp::DV_NUMOP_MUL15,
                              FL_(wwDailyHeatTime),
                              DeviceValueUOM::MINUTES,
                              MAKE_CF_CB(set_wwDailyHeatTime),
                              0,
                              1431);
        if (isRC300()) {
            register_device_value(tag,
                                  &dhw->wwSwitchTime_,
                                  DeviceValueType::STRING,
                                  FL_(tpl_switchtime_rc300),
                                  FL_(switchtime),
                                  DeviceValueUOM::NONE,
                                  MAKE_CF_CB(set_wwSwitchTime));
            register_device_value(tag,
                                  &dhw->wwCircSwitchTime_,
                                  DeviceValueType::STRING,
                                  FL_(tpl_switchtime_rc300),
                                  FL_(wwcircswitchtime),
                                  DeviceValueUOM::NONE,
                                  MAKE_CF_CB(set_wwCircSwitchTime));
        }
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC10:
        register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode3), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20_N:
    case EMSdevice::EMS_DEVICE_FLAG_RC25:
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC20:
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30:
        register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode3), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        register_device_value(tag, &dhw->wwWhenModeOff_, DeviceValueType::BOOL, FL_(wwWhenModeOff), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwwhenmodeoff));
        register_device_value(tag, &dhw->wwDisinfecting_, DeviceValueType::BOOL, FL_(wwDisinfecting), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfect));
        register_device_value(
            tag, &dhw->wwDisinfectDay_, DeviceValueType::ENUM, FL_(enum_dayOfWeek), FL_(wwDisinfectDay), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectDay));
        register_device_value(tag, &dhw->wwDisinfectHour_, DeviceValueType::UINT8, FL_(wwDisinfectHour), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectHour), 0, 23);
        // register_device_value(tag, &dhw->wwHoliday_, DeviceValueType::STRING, FL_(tpl_holidays), FL_(wwHolidays), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwHoliday));
        // register_device_value(tag, &dhw->wwVacation_, DeviceValueType::STRING, FL_(tpl_holidays), FL_(wwVacations), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwVacation));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC30_N:
        register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode2), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        register_device_value(tag, &dhw->wwCircMode_, DeviceValueType::ENUM, FL_(enum_wwMode2), FL_(wwCircMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwcircmode));
        register_device_value(tag, &dhw->wwProgMode_, DeviceValueType::ENUM, FL_(enum_wwProgMode), FL_(wwProgMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwProgMode));
        register_device_value(tag, &dhw->wwCircProg_, DeviceValueType::ENUM, FL_(enum_wwProgMode), FL_(wwCircProg), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwCircProg));
        register_device_value(tag, &dhw->wwDisinfecting_, DeviceValueType::BOOL, FL_(wwDisinfecting), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfect));
        register_device_value(
            tag, &dhw->wwDisinfectDay_, DeviceValueType::ENUM, FL_(enum_dayOfWeek), FL_(wwDisinfectDay), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectDay));
        register_device_value(tag, &dhw->wwDisinfectHour_, DeviceValueType::UINT8, FL_(wwDisinfectHour), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectHour), 0, 23);
        register_device_value(tag, &dhw->wwMaxTemp_, DeviceValueType::UINT8, FL_(wwMaxTemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_wwMaxTemp));
        register_device_value(tag, &dhw->wwOneTimeKey_, DeviceValueType::BOOL, FL_(wwOneTimeKey), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwOneTimeKey));
        register_device_value(
            tag, &dhw->wwSwitchTime_, DeviceValueType::STRING, FL_(tpl_switchtime), FL_(switchtime), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwSwitchTime));
        register_device_value(tag,
                              &dhw->wwCircSwitchTime_,
                              DeviceValueType::STRING,
                              FL_(tpl_switchtime),
                              FL_(wwcircswitchtime),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_wwCircSwitchTime));
        register_device_value(tag, &dhw->wwHoliday_, DeviceValueType::STRING, FL_(tpl_holidays), FL_(wwHolidays), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwHoliday));
        register_device_value(tag, &dhw->wwVacation_, DeviceValueType::STRING, FL_(tpl_holidays), FL_(wwVacations), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwVacation));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_RC35:
        register_device_value(tag, &dhw->wwMode_, DeviceValueType::ENUM, FL_(enum_wwMode2), FL_(wwMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwmode));
        register_device_value(tag, &dhw->wwCircMode_, DeviceValueType::ENUM, FL_(enum_wwMode2), FL_(wwCircMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwcircmode));
        register_device_value(tag, &dhw->wwProgMode_, DeviceValueType::ENUM, FL_(enum_wwProgMode), FL_(wwProgMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwProgMode));
        register_device_value(tag, &dhw->wwCircProg_, DeviceValueType::ENUM, FL_(enum_wwProgMode), FL_(wwCircProg), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwCircProg));
        register_device_value(tag, &dhw->wwDisinfecting_, DeviceValueType::BOOL, FL_(wwDisinfecting), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfect));
        register_device_value(
            tag, &dhw->wwDisinfectDay_, DeviceValueType::ENUM, FL_(enum_dayOfWeek), FL_(wwDisinfectDay), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectDay));
        register_device_value(tag, &dhw->wwDisinfectHour_, DeviceValueType::UINT8, FL_(wwDisinfectHour), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwDisinfectHour), 0, 23);
        register_device_value(tag, &dhw->wwMaxTemp_, DeviceValueType::UINT8, FL_(wwMaxTemp), DeviceValueUOM::DEGREES, MAKE_CF_CB(set_wwMaxTemp), 60, 80);
        register_device_value(tag, &dhw->wwOneTimeKey_, DeviceValueType::BOOL, FL_(wwOneTimeKey), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwOneTimeKey));
        register_device_value(
            tag, &dhw->wwSwitchTime_, DeviceValueType::STRING, FL_(tpl_switchtime), FL_(switchtime), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwSwitchTime));
        register_device_value(tag,
                              &dhw->wwCircSwitchTime_,
                              DeviceValueType::STRING,
                              FL_(tpl_switchtime),
                              FL_(wwcircswitchtime),
                              DeviceValueUOM::NONE,
                              MAKE_CF_CB(set_wwCircSwitchTime));
        register_device_value(tag, &dhw->wwHoliday_, DeviceValueType::STRING, FL_(tpl_holidays), FL_(wwHolidays), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwHoliday));
        register_device_value(tag, &dhw->wwVacation_, DeviceValueType::STRING, FL_(tpl_holidays), FL_(wwVacations), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwVacation));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_JUNKERS:
        register_device_value(tag, &dhw->wwCharge_, DeviceValueType::BOOL, FL_(wwCharge), DeviceValueUOM::NONE, MAKE_CF_CB(set_wwcharge));
        break;
    case EMSdevice::EMS_DEVICE_FLAG_EASY:
    case EMSdevice::EMS_DEVICE_FLAG_CRF:
    default:
        break;
    }
}

} // namespace emsesp
