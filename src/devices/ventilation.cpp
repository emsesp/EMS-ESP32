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

#include "ventilation.h"

namespace emsesp {

REGISTER_FACTORY(Ventilation, EMSdevice::DeviceType::VENTILATION);

Ventilation::Ventilation(uint8_t device_type, uint8_t device_id, uint8_t product_id, const char * version, const char * name, uint8_t flags, uint8_t brand)
    : EMSdevice(device_type, device_id, product_id, version, name, flags, brand) {
    // HRV176/HRV156 module, device_id 0x51
    register_telegram_type(0x56B, "VentilationMode", true, MAKE_PF_CB(process_ModeMessage), 1);
    register_telegram_type(0x589, "VentilationAutoLevel", true, MAKE_PF_CB(process_AutoLevelMessage), 2);
    register_telegram_type(0x585, "Blowerspeed", false, MAKE_PF_CB(process_BlowerMessage));
    register_telegram_type(0x58D, "VentilationOperatingTime", false, MAKE_PF_CB(process_OperatingTimeMessage));
    register_telegram_type(0x583, "VentilationMonitor", false, MAKE_PF_CB(process_MonitorMessage));
    register_telegram_type(0x5D9, "Airquality", false, MAKE_PF_CB(process_VOCMessage));
    register_telegram_type(0x587, "Bypass", false, MAKE_PF_CB(process_BypassMessage));
    register_telegram_type(0x55C, "VentilationSet", true, MAKE_PF_CB(process_SetMessage), 4);
    register_telegram_type(0x556, "VentilationBalance", true, MAKE_PF_CB(process_BalanceMessage));
    register_telegram_type(0x561, "VentilationLevel", true, MAKE_PF_CB(process_LevelMessage));
    register_telegram_type(0x557, "VentilationAirflow", true, MAKE_PF_CB(process_AirflowMessage), 3);
    // The values added for 0x583 (airflow, humidity), 0x585 (filter used time), 0x556 (installer settings), 0x561 (level ranges), 0x58D (fan times),
    // 0x58F and 0x590 were found on a Bosch Vent 5000 C, type V5001C 260 (MV200, software 53.04) without enthalpy
    // exchanger, installed in variant A, with a UI800 controller and a K 40 RF gateway. Other units are untested.
    // 0x55B (durations), 0x55C offset 0 (manual bypass duration) and 0x55D (filter interval) were found on the same unit by
    // changing each setting on the UI800, which writes the single byte (e.g. 90 51 FF 09 04 5B 09), confirmed by the unit.
    register_telegram_type(0x55B, "VentilationDuration", true, MAKE_PF_CB(process_DurationMessage), 12);
    register_telegram_type(0x55D, "VentilationFilter", true, MAKE_PF_CB(process_FilterMessage), 5);
    register_telegram_type(0x58F, "VentilationPower", false, MAKE_PF_CB(process_PowerMessage));
    register_telegram_type(0x590, "VentilationEnergy", false, MAKE_PF_CB(process_EnergyMessage));

    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &outFresh_,
                          DeviceValueType::INT16,
                          DeviceValueNumOp::DV_NUMOP_DIV10,
                          FL_(outFresh),
                          DeviceValueUOM::DEGREES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &inFresh_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(inFresh), DeviceValueUOM::DEGREES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &outEx_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(outEx), DeviceValueUOM::DEGREES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &inEx_, DeviceValueType::INT16, DeviceValueNumOp::DV_NUMOP_DIV10, FL_(inEx), DeviceValueUOM::DEGREES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventInSpeed_, DeviceValueType::UINT8, FL_(ventInSpeed), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventOutSpeed_, DeviceValueType::UINT8, FL_(ventOutSpeed), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &operatingTime_, DeviceValueType::TIME, FL_(ventOperatingTime), DeviceValueUOM::MINUTES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &fan1OperatingTime_, DeviceValueType::TIME, FL_(ventFan1OperatingTime), DeviceValueUOM::MINUTES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &fan2OperatingTime_, DeviceValueType::TIME, FL_(ventFan2OperatingTime), DeviceValueUOM::MINUTES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &filterRemainingTime_, DeviceValueType::TIME, FL_(ventFilterRemainingTime), DeviceValueUOM::MINUTES);
    register_device_value(
        DeviceValueTAG::TAG_DEVICE_DATA, &mode_, DeviceValueType::ENUM, FL_(enum_ventMode), FL_(ventMode), DeviceValueUOM::NONE, MAKE_CF_CB(set_ventMode));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &voc_, DeviceValueType::UINT16, FL_(airquality), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humidity_, DeviceValueType::UINT8, FL_(airHumidity), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &humidityControl_,
                          DeviceValueType::ENUM,
                          FL_(enum_ventHumidityControl),
                          FL_(ventHumidityControl),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_humidityControl));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &airQualityControl_,
                          DeviceValueType::ENUM,
                          FL_(enum_ventAirQualityControl),
                          FL_(ventAirQualityControl),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_airQualityControl));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &sleepDuration_,
                          DeviceValueType::UINT8,
                          DeviceValueNumOp::DV_NUMOP_MUL5,
                          FL_(ventSleepDuration),
                          DeviceValueUOM::MINUTES,
                          MAKE_CF_CB(set_sleepDuration),
                          5,
                          120);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &intensiveDuration_,
                          DeviceValueType::UINT8,
                          DeviceValueNumOp::DV_NUMOP_MUL5,
                          FL_(ventIntensiveDuration),
                          DeviceValueUOM::MINUTES,
                          MAKE_CF_CB(set_intensiveDuration),
                          5,
                          60);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &partyDuration_,
                          DeviceValueType::UINT8,
                          FL_(ventPartyDuration),
                          DeviceValueUOM::HOURS,
                          MAKE_CF_CB(set_partyDuration),
                          1,
                          12);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &bypassDuration_,
                          DeviceValueType::UINT8,
                          FL_(ventBypassDuration),
                          DeviceValueUOM::HOURS,
                          MAKE_CF_CB(set_bypassDuration),
                          1,
                          12);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &filterReset_,
                          DeviceValueType::CMD,
                          FL_(enum_modetype5),
                          FL_(ventFilterReset),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_filterReset));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &filterInterval_,
                          DeviceValueType::UINT8,
                          FL_(ventFilterInterval),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_filterInterval),
                          1,
                          12);
    // fixed ranges behind the humidity and air quality levels of the demand control, read only
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humDryMin_, DeviceValueType::UINT8, FL_(ventHumDryMin), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humDryMax_, DeviceValueType::UINT8, FL_(ventHumDryMax), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humNormalMin_, DeviceValueType::UINT8, FL_(ventHumNormalMin), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humNormalMax_, DeviceValueType::UINT8, FL_(ventHumNormalMax), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humHumidMin_, DeviceValueType::UINT8, FL_(ventHumHumidMin), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &humHumidMax_, DeviceValueType::UINT8, FL_(ventHumHumidMax), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &aqHighMin_, DeviceValueType::UINT16, FL_(ventAqHighMin), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &aqHighMax_, DeviceValueType::UINT16, FL_(ventAqHighMax), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &aqNormalMin_, DeviceValueType::UINT16, FL_(ventAqNormalMin), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &aqNormalMax_, DeviceValueType::UINT16, FL_(ventAqNormalMax), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &aqAdequateMin_, DeviceValueType::UINT16, FL_(ventAqAdequateMin), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &aqAdequateMax_, DeviceValueType::UINT16, FL_(ventAqAdequateMax), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &hydrHeater_, DeviceValueType::BOOL, FL_(ventHydrHeater), DeviceValueUOM::NONE, MAKE_CF_CB(set_hydrHeater));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &extElPreheater_,
                          DeviceValueType::BOOL,
                          FL_(ventExtElPreheater),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_extElPreheater));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &groundExchanger_,
                          DeviceValueType::ENUM,
                          FL_(enum_ventGroundExchanger),
                          FL_(ventGroundExchanger),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_groundExchanger));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &elHeater_, DeviceValueType::BOOL, FL_(ventElHeater), DeviceValueUOM::NONE, MAKE_CF_CB(set_elHeater));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &enthalpyExchanger_,
                          DeviceValueType::BOOL,
                          FL_(ventEnthalpyExchanger),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_enthalpyExchanger));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &bypass_, DeviceValueType::BOOL, FL_(airbypass), DeviceValueUOM::NONE, MAKE_CF_CB(set_bypass));
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventOutRpm_, DeviceValueType::UINT16, FL_(ventOutRpm), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventInRpm_, DeviceValueType::UINT16, FL_(ventInRpm), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &ventOutVoltage_,
                          DeviceValueType::UINT8,
                          DeviceValueNumOp::DV_NUMOP_DIV10,
                          FL_(ventOutVoltage),
                          DeviceValueUOM::VOLTS);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &ventInVoltage_,
                          DeviceValueType::UINT8,
                          DeviceValueNumOp::DV_NUMOP_DIV10,
                          FL_(ventInVoltage),
                          DeviceValueUOM::VOLTS);
    register_device_value(
        DeviceValueTAG::TAG_DEVICE_DATA, &ventBalance_, DeviceValueType::UINT8, FL_(ventBalance), DeviceValueUOM::PERCENT, MAKE_CF_CB(set_ventBalance), 90, 110);
    register_device_value(
        DeviceValueTAG::TAG_DEVICE_DATA, &level1Pct_, DeviceValueType::UINT8, FL_(level1Pct), DeviceValueUOM::PERCENT, MAKE_CF_CB(set_level1Pct), 0, 150);
    register_device_value(
        DeviceValueTAG::TAG_DEVICE_DATA, &level2Pct_, DeviceValueType::UINT8, FL_(level2Pct), DeviceValueUOM::PERCENT, MAKE_CF_CB(set_level2Pct), 0, 150);
    register_device_value(
        DeviceValueTAG::TAG_DEVICE_DATA, &level4Pct_, DeviceValueType::UINT8, FL_(level4Pct), DeviceValueUOM::PERCENT, MAKE_CF_CB(set_level4Pct), 0, 150);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &bypassMinOutdoorTemp_,
                          DeviceValueType::UINT8,
                          FL_(bypassMinOutdoorTemp),
                          DeviceValueUOM::DEGREES,
                          MAKE_CF_CB(set_bypassMinOutdoorTemp),
                          12,
                          19);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &bypassMaxSupplyTemp_,
                          DeviceValueType::UINT8,
                          FL_(bypassMaxSupplyTemp),
                          DeviceValueUOM::DEGREES,
                          MAKE_CF_CB(set_bypassMaxSupplyTemp),
                          21,
                          30);
    // min/max limits taken from the device's ValueConfig (0xF9) responses
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &airflowNominal_,
                          DeviceValueType::UINT16,
                          FL_(airflowNom),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_airflowNominal),
                          75,
                          450);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &filterUsedTime_, DeviceValueType::TIME, FL_(ventFilterUsedTime), DeviceValueUOM::MINUTES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventInFlow_, DeviceValueType::UINT16, FL_(ventInFlow), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventOutFlow_, DeviceValueType::UINT16, FL_(ventOutFlow), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &outFreshHumidity_, DeviceValueType::UINT8, FL_(outFreshHumidity), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &inFreshHumidity_, DeviceValueType::UINT8, FL_(inFreshHumidity), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &outExHumidity_, DeviceValueType::UINT8, FL_(outExHumidity), DeviceValueUOM::PERCENT);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventPower_, DeviceValueType::UINT16, FL_(ventPower), DeviceValueUOM::W);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &ventFanPower_, DeviceValueType::UINT16, FL_(ventFanPower), DeviceValueUOM::W);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &heatRecoveryPower_, DeviceValueType::UINT16, FL_(heatRecoveryPower), DeviceValueUOM::W);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &nrgConsTotal_, DeviceValueType::UINT32, FL_(nrgConsTotal), DeviceValueUOM::WH);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &nrgConsFans_, DeviceValueType::UINT32, FL_(ventNrgConsFans), DeviceValueUOM::WH);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &nrgCons24h_, DeviceValueType::UINT32, FL_(ventNrgCons24h), DeviceValueUOM::WH);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &nrgRecovered_, DeviceValueType::UINT32, FL_(ventNrgRecovered), DeviceValueUOM::WH);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &nrgRecovered24h_, DeviceValueType::UINT32, FL_(ventNrgRecovered24h), DeviceValueUOM::WH);
}

// message 0x55C (04 5C on the bus), data: 08 01 11 17
// 1: bypass on/off, 2: bypass minimum outdoor temperature, 3: bypass maximum supply air temperature
void Ventilation::process_SetMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, bypassDuration_, 0); // manual bypass duration in hours, 1-12, default 8
    has_update(telegram, bypass_, 1);
    has_update(telegram, bypassMinOutdoorTemp_, 2);
    has_update(telegram, bypassMaxSupplyTemp_, 3);
}

// message 0x055B, data: 0C 01 02 01 03 30 02 08 03 08 04 03
// 0: sleep duration in 5 min steps (1-24, default 12 = 60 min), 9: party duration in hours (1-12, default 8),
// 11: intensive ventilation duration in 5 min steps (1-12, default 3 = 15 min). Offsets 2 and 7 are settable but unknown.
void Ventilation::process_DurationMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, sleepDuration_, 0);
    has_update(telegram, partyDuration_, 9);
    has_update(telegram, intensiveDuration_, 11);
}

// message 0x055D, data: 64 14 0C 00 01
// 2: filter interval in months (1-12, default 6). The remaining filter time in 0x585 follows as interval x 30 days - used time.
void Ventilation::process_FilterMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, filterInterval_, 2);
}

// message 0x0557, nominal airflow in m³/h as 16-bit value at offset 1, e.g. data: 00 DC (offset 1) = 220
void Ventilation::process_AirflowMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, airflowNominal_, 1);
}

// message 0x0583
void Ventilation::process_MonitorMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, outEx_, 0);      // Fortluft
    has_update(telegram, ventOutRpm_, 2); // Abluft rpm
    has_update(telegram, inEx_, 7);       // Abluft
    has_update(telegram, outFresh_, 13);  // Außenluft
    has_update(telegram, inFresh_, 15);   // Zuluft
    has_update(telegram, ventInRpm_, 17); // Zuluft rpm
    // airflow in m³/h and relative humidity in %, inferred from a Bosch Vent 5000 C (V5001C 260, variant A):
    // airflow follows the fan level, the humidities match the dew point of the outdoor air (Magnus formula).
    // Offset 40 (extract air humidity) equals airhumidity from 0x5D9 and is not registered again.
    // Open question: on a V5001C the fans and their sensors keep their place and swap roles with the installation
    // variant (A/B). Speeds (2/17), airflows and humidities match the controller display by function on variant A, but
    // the controller may convert them itself. Whether the bus reports by function or by position needs a variant B unit.
    has_update(telegram, ventOutFlow_, 26);      // Abluft m³/h
    has_update(telegram, ventInFlow_, 28);       // Zuluft m³/h
    has_update(telegram, outFreshHumidity_, 37); // Außenluft %
    has_update(telegram, inFreshHumidity_, 38);  // Zuluft %
    has_update(telegram, outExHumidity_, 39);    // Fortluft %
}

// message 0x585, 26 bytes: offsets 0/1 are exhaust/supply fan percentages
// Observed on a Bosch 5000c identifying as MV200: 0x575 also reports these percentages at offsets 2/3.
// Its 10-byte payload was 01 01 1E 1E 00 00 FF 80 00 02: L1/L1, 30%/30%.
// Offsets 0/1 are exhaust/supply levels; 0x575 is not registered to preserve 0x585 compatibility.
// Filter remaining time in minutes at offset 7, inferred from Bosch 5000c (MV200) logs.
// The preceding byte was always 0 in observed telegrams; it may be part of a 4-byte counter.
void Ventilation::process_BlowerMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, ventOutSpeed_, 0);
    has_update(telegram, ventInSpeed_, 1);
    // Remaining filter time in minutes at offset 6, inferred from Bosch 5000c (MV200) logs.
    has_update(telegram, filterRemainingTime_, 7, 3);
    // Filter time since the last filter change in minutes, 4-byte counter at offset 2 (read as 3 bytes like the other counters).
    // Used time + remaining time = filter interval (518400 min = 12 months on the tested unit).
    has_update(telegram, filterUsedTime_, 3, 3);
}

// message 0x058F, electrical and heat recovery power in W, e.g. data: 00 16 00 00 00 16 02 83 00 00 00 00
// offset 0: total electrical power, 4: fans, 6: heat recovery.
// Offset 2 is 0 with the preheater off, it is probably the preheater power (not registered yet).
// Integrating the values over an hour matches the hourly increments of the energy counters in 0x0590.
void Ventilation::process_PowerMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, ventPower_, 0);
    has_update(telegram, ventFanPower_, 4);
    has_update(telegram, heatRecoveryPower_, 6);
}

// message 0x0590, energy counters in Wh, 4-byte values
// offset 24: total consumption, 32: fans, 16: consumption in the last 24 hours (rolling, not reset at midnight),
// 44: recovered heat, 40: recovered heat in the last 24 hours (rolling).
// Offset 28 = 24 - 32 is probably the preheater, 20 is a copy of 16; 0, 12 and 36 are unknown and static.
// Confirmed on the tested unit: hourly differences match the hourly values of the K 40 RF gateway's API exactly.
void Ventilation::process_EnergyMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, nrgCons24h_, 16);
    has_update(telegram, nrgConsTotal_, 24);
    has_update(telegram, nrgConsFans_, 32);
    has_update(telegram, nrgRecovered24h_, 40);
    has_update(telegram, nrgRecovered_, 44);
}

// Operating time in minutes at offset 1, inferred from Bosch 5000c (MV200) logs.
// The preceding byte was always 0 in observed telegrams; it may be part of a 4-byte counter.
// We'll find out after about 31.9 years of operation. :)
void Ventilation::process_OperatingTimeMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, operatingTime_, 1, 3);
    // Fan operating times in minutes at offsets 4 and 20 (4-byte counters, read as 3 bytes like above).
    // Confirmed on the tested unit: with the ventilation set to off (level 0) for an hour, operatingtime rose by 60 and both
    // fan counters only by the minutes until switch-off. Both fans always run together, so which counter belongs to
    // the supply or the extract fan is not known yet (their values differ by 2 minutes). On a V5001C the two fans keep
    // their place and swap roles with the installation variant (A/B), so the assignment may also depend on the variant.
    has_update(telegram, fan1OperatingTime_, 5, 3);
    has_update(telegram, fan2OperatingTime_, 21, 3);
}

// message 0x05D9, data: 03 9C FF
void Ventilation::process_VOCMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, voc_, 0);
    has_update(telegram, humidity_, 2);
}

// message 0x56B
// level 0=0, 1=1, 2=2, 3=3, 4= 4, Auto 0xFF, demand 5, sleep 6, intense 7, bypass-8, party 9, fireplace 0A
void Ventilation::process_ModeMessage(const std::shared_ptr<const Telegram> & telegram) {
    telegram->read_enumvalue(rawMode_, 0, -1); // 0xFF (auto) -> 0
    update_mode();
}

// message 0x0589, data: 01 FF
// auto level: 00=L0, 01=L1, 02=L2, 03=L3, 04=L4, 05=demand (second byte always FF)
void Ventilation::process_AutoLevelMessage(const std::shared_ptr<const Telegram> & telegram) {
    telegram->read_value(autoLevel_, 0);
    update_mode();
}

// combine the mode (0x56B) and the auto level (0x589) into the single ventmode value:
// in auto mode show autoL0..autodemand, otherwise the plain mode
void Ventilation::update_mode() {
    if (rawMode_ == EMS_VALUE_UINT8_NOTSET) {
        return;
    }

    uint8_t m;
    if (rawMode_ == 0) {                                            // auto
        m = (autoLevel_ <= 5) ? (VENTMODE_AUTOL0 + autoLevel_) : 0; // plain auto until the level is known
    } else {
        m = rawMode_;
    }

    has_update(mode_, m);
}

// message 0x0587, data: 00 00 64 00 64 0A 00 01 54 01 00 01 00 00 00 46 00 00 00 02 00 A3 00 A3
// offset 2/4: exhaust/supply fan control voltage (0.1 V), confirmed with multimeter
void Ventilation::process_BypassMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, ventOutVoltage_, 2);
    has_update(telegram, ventInVoltage_, 4);
}

// message 0x0556 - volume flow balance (do not write offset 7: forces L3)
// installer settings, found by switching each one on and off on the UI800 controller, which writes the single byte
// (e.g. 90 51 FF 0F 04 56 01), confirmed by the unit with a broadcast of the same byte:
// 9 hydraulic heater/cooler, 10 external electric preheater, 12 ground heat exchanger (0 no, 1 geothermal, 2 brine),
// 13 electric heater, 15 enthalpy heat exchanger (0 = off, 1 = on, all off on the tested unit)
// They describe the installed accessories and should only be changed to match the hardware.
void Ventilation::process_BalanceMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_update(telegram, ventBalance_, 8);
    has_update(telegram, hydrHeater_, 9);
    has_update(telegram, extElPreheater_, 10);
    has_enumupdate(telegram, groundExchanger_, 12);
    has_update(telegram, elHeater_, 13);
    has_update(telegram, enthalpyExchanger_, 15);
}

// message 0x0561 - control settings and level percentages (L3 is fixed at 100 %)
void Ventilation::process_LevelMessage(const std::shared_ptr<const Telegram> & telegram) {
    has_enumupdate(telegram, humidityControl_, 3);
    has_enumupdate(telegram, airQualityControl_, 10);
    has_update(telegram, level4Pct_, 13);
    has_update(telegram, level1Pct_, 14);
    has_update(telegram, level2Pct_, 15);
    // Fixed ranges of the three levels, lower and upper limit, humidity in %, air quality in ppm. Checked on the tested unit by
    // switching the air quality level from normal to high and back: only offset 10 changed. The operating manual 6721841221
    // gives 600-1200 ppm for the level high, the unit reports 600-1300 ppm.
    has_update(telegram, humNormalMax_, 0);
    has_update(telegram, humNormalMin_, 4);
    has_update(telegram, aqNormalMax_, 6);
    has_update(telegram, aqNormalMin_, 11);
    has_update(telegram, humHumidMax_, 16);
    has_update(telegram, humHumidMin_, 17);
    has_update(telegram, humDryMax_, 22);
    has_update(telegram, humDryMin_, 23);
    has_update(telegram, aqHighMax_, 24);
    has_update(telegram, aqAdequateMax_, 26);
    has_update(telegram, aqHighMin_, 32);
    has_update(telegram, aqAdequateMin_, 34);
}

bool Ventilation::set_ventMode(const char * value, const int8_t id) {
    uint8_t v;
    if (!Helpers::value2enum(value, v, FL_(enum_ventMode))) {
        return false;
    }

    // autoL0..autodemand: select the auto level via 0x0589, switching to auto mode first if needed
    if (v >= VENTMODE_AUTOL0) {
        if (rawMode_ != 0) {
            write_command(0x56B, 0, 0xFF, 0x56B);
        }
        uint8_t data[2] = {static_cast<uint8_t>(v - VENTMODE_AUTOL0), 0xFF};
        write_command(0x589, 0, data, 2, 0x589);
        return true;
    }

    write_command(0x56B, 0, v - 1, 0x56B);
    return true;
}

// confirm a filter change: the UI800 writes 9A to offset 1 of 0x584 (90 51 FF 01 04 84 9A), the unit then sets the
// filter used time in 0x585 to 0 and the remaining time to interval x 30 days. Confirmed twice on the tested unit.
bool Ventilation::set_filterReset(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }
    if (b) {
        write_command(0x584, 1, 0x9A, 0x585);
    }
    return true;
}

bool Ventilation::set_sleepDuration(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55B, 0, v / 5, 0x55B);
    return true;
}

bool Ventilation::set_partyDuration(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55B, 9, v, 0x55B);
    return true;
}

bool Ventilation::set_intensiveDuration(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55B, 11, v / 5, 0x55B);
    return true;
}

bool Ventilation::set_bypassDuration(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55C, 0, v, 0x55C);
    return true;
}

bool Ventilation::set_filterInterval(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55D, 2, v, 0x55D);
    return true;
}

bool Ventilation::set_bypass(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x55C, 1, b ? 1 : 0, 0x587);
    return true;
}

bool Ventilation::set_ventBalance(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x556, 8, v, 0x556);
    return true;
}

bool Ventilation::set_hydrHeater(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x556, 9, b ? 1 : 0, 0x556);
    return true;
}

bool Ventilation::set_extElPreheater(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x556, 10, b ? 1 : 0, 0x556);
    return true;
}

bool Ventilation::set_groundExchanger(const char * value, const int8_t id) {
    uint8_t v;
    if (!Helpers::value2enum(value, v, FL_(enum_ventGroundExchanger))) {
        return false;
    }

    write_command(0x556, 12, v, 0x556);
    return true;
}

bool Ventilation::set_elHeater(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x556, 13, b ? 1 : 0, 0x556);
    return true;
}

bool Ventilation::set_enthalpyExchanger(const char * value, const int8_t id) {
    bool b;
    if (!Helpers::value2bool(value, b)) {
        return false;
    }

    write_command(0x556, 15, b ? 1 : 0, 0x556);
    return true;
}

bool Ventilation::set_humidityControl(const char * value, const int8_t id) {
    uint8_t v;
    if (!Helpers::value2enum(value, v, FL_(enum_ventHumidityControl))) {
        return false;
    }

    write_command(0x561, 3, v, 0x561);
    return true;
}

bool Ventilation::set_airQualityControl(const char * value, const int8_t id) {
    uint8_t v;
    if (!Helpers::value2enum(value, v, FL_(enum_ventAirQualityControl))) {
        return false;
    }

    write_command(0x561, 10, v, 0x561);
    return true;
}

bool Ventilation::set_level1Pct(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x561, 14, v, 0x561);
    return true;
}

bool Ventilation::set_level2Pct(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x561, 15, v, 0x561);
    return true;
}

bool Ventilation::set_level4Pct(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x561, 13, v, 0x561);
    return true;
}

// sets the minimum outdoor temperature for bypass at offset 2 of 0x55C
bool Ventilation::set_bypassMinOutdoorTemp(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55C, 2, static_cast<uint8_t>(v), 0x55C);
    return true;
}

// sets the maximum supply air temperature for bypass at offset 3 of 0x55C
bool Ventilation::set_bypassMaxSupplyTemp(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    write_command(0x55C, 3, static_cast<uint8_t>(v), 0x55C);
    return true;
}

// sets the nominal airflow in m³/h, 16-bit value at offset 1 of 0x0557
bool Ventilation::set_airflowNominal(const char * value, const int8_t id) {
    int v;
    if (!Helpers::value2number(value, v)) {
        return false;
    }

    uint8_t data[2] = {static_cast<uint8_t>(v >> 8), static_cast<uint8_t>(v & 0xFF)};
    write_command(0x557, 1, data, 2, 0x557);
    return true;
}

} // namespace emsesp
