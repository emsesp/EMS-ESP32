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

#ifndef EMSESP_VENTILATION_H
#define EMSESP_VENTILATION_H

#include "emsesp.h"

namespace emsesp {

class Ventilation : public EMSdevice {
  public:
    Ventilation(uint8_t device_type, uint8_t device_id, uint8_t product_id, const char * version, const char * name, uint8_t flags, uint8_t brand);

  private:
    // index of autoL0 in enum_ventMode, the auto level entries (autoL0..autodemand) are appended at the end
    static constexpr uint8_t VENTMODE_AUTOL0 = 12;

    uint8_t  mode_      = EMS_VALUE_UINT8_NOTSET; // combined mode (0x56B + 0x589) shown in the ventmode entity
    uint8_t  rawMode_   = EMS_VALUE_UINT8_NOTSET; // raw mode from 0x56B (enum index, 0=auto)
    uint8_t  autoLevel_ = EMS_VALUE_UINT8_NOTSET; // raw auto level from 0x589 (0=L0..4=L4, 5=demand)
    int16_t  outFresh_;
    int16_t  inFresh_;
    int16_t  inEx_;
    int16_t  outEx_;
    uint16_t voc_;
    uint8_t  humidity_;
    uint8_t  bypass_;
    uint8_t  ventInSpeed_;
    uint8_t  ventOutSpeed_;
    uint16_t ventOutRpm_;
    uint16_t ventInRpm_;
    uint8_t  ventOutVoltage_;
    uint8_t  ventInVoltage_;
    uint8_t  ventBalance_;
    uint8_t  level1Pct_;
    uint8_t  level2Pct_;
    uint8_t  level4Pct_;
    uint8_t  humidityControl_      = EMS_VALUE_UINT8_NOTSET;
    uint8_t  airQualityControl_    = EMS_VALUE_UINT8_NOTSET;
    uint8_t  hydrHeater_           = EMS_VALUE_UINT8_NOTSET; // installer settings (0x556)
    uint8_t  extElPreheater_       = EMS_VALUE_UINT8_NOTSET;
    uint8_t  groundExchanger_      = EMS_VALUE_UINT8_NOTSET;
    uint8_t  elHeater_             = EMS_VALUE_UINT8_NOTSET;
    uint8_t  enthalpyExchanger_    = EMS_VALUE_UINT8_NOTSET;
    uint8_t  sleepDuration_        = EMS_VALUE_UINT8_NOTSET; // durations (0x55B), sleep and intensive in 5 min steps, party in hours
    uint8_t  partyDuration_        = EMS_VALUE_UINT8_NOTSET;
    uint8_t  intensiveDuration_    = EMS_VALUE_UINT8_NOTSET;
    uint8_t  bypassDuration_       = EMS_VALUE_UINT8_NOTSET; // manual bypass duration in hours (0x55C)
    uint8_t  filterInterval_       = EMS_VALUE_UINT8_NOTSET; // filter interval in months (0x55D)
    uint8_t  filterReset_          = 0;                      // command only, confirm a filter change (0x584)
    uint8_t  bypassMinOutdoorTemp_ = EMS_VALUE_UINT8_NOTSET;
    uint8_t  bypassMaxSupplyTemp_  = EMS_VALUE_UINT8_NOTSET;
    uint16_t airflowNominal_       = EMS_VALUE_UINT16_NOTSET; // nominal airflow in m³/h (0x557)
    uint32_t operatingTime_        = EMS_VALUE_UINT24_NOTSET;
    uint32_t fan1OperatingTime_    = EMS_VALUE_UINT24_NOTSET; // fan operating times in minutes (0x58D), not yet assigned to supply/extract
    uint32_t fan2OperatingTime_    = EMS_VALUE_UINT24_NOTSET;
    uint32_t filterRemainingTime_  = EMS_VALUE_UINT24_NOTSET;
    uint32_t filterUsedTime_       = EMS_VALUE_UINT24_NOTSET; // filter time since last change in minutes (0x585)
    uint16_t ventInFlow_           = EMS_VALUE_UINT16_NOTSET; // supply airflow in m³/h (0x583)
    uint16_t ventOutFlow_          = EMS_VALUE_UINT16_NOTSET; // extract airflow in m³/h (0x583)
    uint8_t  outFreshHumidity_     = EMS_VALUE_UINT8_NOTSET;  // relative humidity outdoor air in % (0x583)
    uint8_t  inFreshHumidity_      = EMS_VALUE_UINT8_NOTSET;  // relative humidity supply air in % (0x583)
    uint8_t  outExHumidity_        = EMS_VALUE_UINT8_NOTSET;  // relative humidity exhaust air in % (0x583)
    uint8_t  inExHumidity_         = EMS_VALUE_UINT8_NOTSET;  // relative humidity extract air, unit's own sensor, in % (0x583)
    uint16_t inExAirQuality_       = EMS_VALUE_UINT16_NOTSET; // air quality extract air, unit's own sensor, in ppm (0x583)
    uint16_t ventPower_            = EMS_VALUE_UINT16_NOTSET; // electrical power total in W (0x58F)
    uint16_t ventFanPower_         = EMS_VALUE_UINT16_NOTSET; // electrical power fans in W (0x58F)
    uint16_t heatRecoveryPower_    = EMS_VALUE_UINT16_NOTSET; // heat recovery power in W (0x58F)
    uint32_t nrgConsTotal_         = EMS_VALUE_UINT32_NOTSET; // energy counters in Wh (0x590)
    uint32_t nrgConsFans_          = EMS_VALUE_UINT32_NOTSET;
    uint32_t nrgCons24h_           = EMS_VALUE_UINT32_NOTSET;
    uint32_t nrgRecovered_         = EMS_VALUE_UINT32_NOTSET;
    uint32_t nrgRecovered24h_      = EMS_VALUE_UINT32_NOTSET;

    // handlers: 0x0556 0x055B 0x055C 0x055D 0x0561 0x056B 0x0575 0x0583 0x0585 0x0586 0x0587 0x0588 0x058D 0x058E 0x058F 0x0590 0x05CF 0x05D9 0x05E3
    void process_SetMessage(const std::shared_ptr<const Telegram> & telegram);           // 0x55C
    void process_DurationMessage(const std::shared_ptr<const Telegram> & telegram);      // 0x55B
    void process_FilterMessage(const std::shared_ptr<const Telegram> & telegram);        // 0x55D
    void process_MonitorMessage(const std::shared_ptr<const Telegram> & telegram);       // 0x583
    void process_ModeMessage(const std::shared_ptr<const Telegram> & telegram);          // 0x56B
    void process_BlowerMessage(const std::shared_ptr<const Telegram> & telegram);        // 0x585
    void process_OperatingTimeMessage(const std::shared_ptr<const Telegram> & telegram); // 0x58D
    void process_VOCMessage(const std::shared_ptr<const Telegram> & telegram);           // 0x5D9
    void process_BypassMessage(const std::shared_ptr<const Telegram> & telegram);        // 0x587
    void process_BalanceMessage(const std::shared_ptr<const Telegram> & telegram);       // 0x556
    void process_LevelMessage(const std::shared_ptr<const Telegram> & telegram);         // 0x561
    void process_AutoLevelMessage(const std::shared_ptr<const Telegram> & telegram);     // 0x589
    void process_AirflowMessage(const std::shared_ptr<const Telegram> & telegram);       // 0x557
    void process_PowerMessage(const std::shared_ptr<const Telegram> & telegram);         // 0x58F
    void process_EnergyMessage(const std::shared_ptr<const Telegram> & telegram);        // 0x590

    bool set_ventMode(const char * value, const int8_t id);
    bool set_bypass(const char * value, const int8_t id);
    bool set_bypassMinOutdoorTemp(const char * value, const int8_t id) {
        return write_temperature(value, 0x55C, 2);
    }
    bool set_bypassMaxSupplyTemp(const char * value, const int8_t id) {
        return write_temperature(value, 0x55C, 3);
    }
    bool set_filterReset(const char * value, const int8_t id);
    bool set_sleepDuration(const char * value, const int8_t id) {
        return write_number(value, 0x55B, 0, 5);
    }
    bool set_partyDuration(const char * value, const int8_t id) {
        return write_number(value, 0x55B, 9);
    }
    bool set_intensiveDuration(const char * value, const int8_t id) {
        return write_number(value, 0x55B, 11, 5);
    }
    bool set_bypassDuration(const char * value, const int8_t id) {
        return write_number(value, 0x55C, 0);
    }
    bool set_filterInterval(const char * value, const int8_t id) {
        return write_number(value, 0x55D, 2);
    }
    bool set_ventBalance(const char * value, const int8_t id) {
        return write_number(value, 0x556, 8);
    }
    bool set_humidityControl(const char * value, const int8_t id) {
        return write_enum(value, FL_(enum_ventHumidityControl), 0x561, 3);
    }
    bool set_airQualityControl(const char * value, const int8_t id) {
        return write_enum(value, FL_(enum_ventAirQualityControl), 0x561, 10);
    }
    bool set_level1Pct(const char * value, const int8_t id) {
        return write_number(value, 0x561, 14);
    }
    bool set_level2Pct(const char * value, const int8_t id) {
        return write_number(value, 0x561, 15);
    }
    bool set_level4Pct(const char * value, const int8_t id) {
        return write_number(value, 0x561, 13);
    }
    bool set_airflowNominal(const char * value, const int8_t id);
    bool write_enum(const char * value, const char * const ** options, const uint16_t type_id, const uint8_t offset);
    bool write_temperature(const char * value, const uint16_t type_id, const uint8_t offset);
    bool write_number(const char * value, const uint16_t type_id, const uint8_t offset, const uint8_t step = 1);

    void update_mode(); // combines 0x56B and 0x589 into mode_
};

} // namespace emsesp

#endif
