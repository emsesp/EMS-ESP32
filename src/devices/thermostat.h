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

#ifndef EMSESP_THERMOSTAT_H
#define EMSESP_THERMOSTAT_H

#include "emsesp.h"

namespace emsesp {

class Thermostat : public EMSdevice {
  public:
    Thermostat(uint8_t device_type, uint8_t device_id, uint8_t product_id, const char * version, const char * name, uint8_t flags, uint8_t brand);
    class HeatingCircuit {
      public:
        // -1.0 °C stored as *10: keeps the HA number entity active while remote emulation is off
        static constexpr int16_t REMOTETEMP_OFF = -10;

        HeatingCircuit(const uint8_t hc_num, const uint8_t model)
            : remotetemp(REMOTETEMP_OFF)
            , hc_num_(hc_num)
            , model_(model) {
            memset(switchraw_, 0xFE, sizeof(switchraw_)); // 0xFE = byte not received yet; 0xFF time = unused point
            memset(switchrawAlt_, 0xFE, sizeof(switchrawAlt_));
        }

        ~HeatingCircuit() = default;

        int16_t  selTemp;
        int16_t  roomTemp;
        int16_t  remotetemp; // *10 °C, REMOTETEMP_OFF when remote emulation is off
        uint8_t  remotehum;  // for readback
        uint8_t  tempautotemp;
        int8_t   cooltemp;
        uint8_t  mode;
        uint8_t  mode_new;
        uint8_t  modetype;
        uint8_t  summermode;
        uint8_t  holidaymode;
        uint8_t  daytemp;
        uint8_t  daylowtemp;
        uint8_t  daymidtemp;
        uint8_t  nighttemp;
        uint8_t  holidaytemp;
        uint8_t  heatingtype; // type of heating: 1 radiator, 2 convectors, 3 floor, 4 room supply
        uint8_t  targetflowtemp;
        uint8_t  summertemp;
        int8_t   nofrosttemp; // signed -20°C to +10°C
        uint8_t  designtemp;  // heating curve design temp at MinExtTemp
        int8_t   offsettemp;  // heating curve offset temp at roomtemp signed!
        uint8_t  manualtemp;
        uint8_t  summersetmode;
        uint8_t  hpoperatingmode;
        uint8_t  hpoperatingstate;
        uint8_t  roominfluence;
        uint8_t  roominfl_factor;
        uint8_t  adaptfactor; // FR100/FR120 Anpassungsfaktor I, byte * 5 = %
        uint8_t  gainfactor;  // FR100/FR120 Verstärkungsfaktor V, byte * 5 = %
        int16_t  curroominfl;
        uint8_t  flowtempoffset;
        uint8_t  minflowtemp;
        uint8_t  baseflowtemp;
        uint8_t  maxflowtemp;
        uint8_t  reducemode;
        uint8_t  nofrostmode;
        uint8_t  program;
        uint8_t  controlmode;
        uint8_t  control;
        uint8_t  pause;
        uint8_t  party;
        int8_t   noreducetemp; // signed -20°C to +10°C
        int8_t   reducetemp;
        int8_t   vacreducetemp;
        uint8_t  vacreducemode;
        uint8_t  vacationmode;
        uint8_t  wwprio;
        uint8_t  fastHeatup;
        char     holiday[22];
        char     vacation[22];
        char     switchtime1[64]; // one day of the RC300/UI800 program, or one RC35 point
        char     switchtime2[16];
        uint8_t  switchraw_[84];       // 7 days * 6 points * (mode, time). Time 0xFE until that byte arrives
        uint8_t  switchday_       = 7; // 0-6 pinned day, 7 = today (Monday if the clock is not set)
        uint16_t switch_type_     = 0; // telegram of the program currently fetched
        bool     switch_absolute_ = false;
        // the program that is not selected (A when B is selected and the other way round), kept so that it can be shown and edited
        uint8_t  switchrawAlt_[84];
        uint16_t switch_type_alt_ = 0;
        uint32_t switch_try_      = 0; // uptime (ms) of the last read we asked for on our own, per program, see load_tick()
        uint32_t switch_try_alt_  = 0;
        uint8_t  climate;
        uint8_t  switchonoptimization;
        uint8_t  statusbyte = EMS_VALUE_UINT8_NOTSET; // from RC300monitor, #3471
        uint8_t  switchProgMode;
        int8_t   redThreshold;
        // BC400
        int8_t  comfortPointTemp;   // -5-15° C - in BC400
        uint8_t comfortPointOffset; // 0-10° K - in BC400
        // RC 10
        uint8_t  reducehours;   // night reduce duration
        uint16_t reduceminutes; // remaining minutes to night->day
        // FW100 temperature
        uint8_t roomsensor; // 1-intern, 2-extern, 3-autoselect the lower value
        // hp
        uint8_t dewoffset;
        uint8_t roomtempdiff;
        uint8_t hpminflowtemp;
        uint8_t hpminflowwith;    // 0x467/0, cooling min flow with humidity sensor, #3504
        uint8_t hpminflowwithout; // 0x467/1, cooling min flow without humidity sensor
        uint8_t dewpointcontrol;  // 0x467/5, 0=off, 0xFF=on
        uint8_t hpmode;
        uint8_t cooling;
        uint8_t coolingon;
        uint8_t coolstart;    // starttemperature 20-35°C
        uint8_t coolondelay;  // 1-48 hours
        uint8_t cooloffdelay; // 1-48 hours
        // RC300
        uint8_t heatoffdelay; // 1-48h
        uint8_t heatondelay;  // 1-48h
        uint8_t instantstart; // 1-10K
        uint8_t boost;
        uint8_t boosttime; // hours
        int8_t  currSolarInfl;
        int8_t  solarInfl;

        uint8_t heatingpid;
        uint8_t pumpopt;
        uint8_t inttimefloor;
        uint8_t inttime;

        uint8_t hc_num() const {
            return hc_num_;
        }

        // returns heating circuit number 0..9
        uint8_t hc() const {
            return hc_num_ - 1;
        }

        uint8_t get_model() const {
            return model_;
        }

        // determines if the heating circuit is actually present and has data
        bool is_active() const {
            return Helpers::hasValue(selTemp);
        }

        uint8_t get_mode() const;
        uint8_t get_mode_type() const;

        enum Mode : uint8_t {
            OFF,
            MANUAL,
            AUTO,
            DAY,
            NIGHT,
            HEAT,
            NOFROST,
            ECO,
            HOLIDAY,
            COMFORT,
            OFFSET,
            DESIGN,
            SUMMER,
            FLOWOFFSET,
            MINFLOW,
            MAXFLOW,
            ROOMINFLUENCE,
            TEMPAUTO,
            NOREDUCE,
            REDUCE,
            VACREDUCE,
            ON,
            DAYLOW,
            DAYMID,
            COOLTEMP,
            COOLSTART,
            BASEFLOW,
            UNKNOWN

        };

        // for sorting based on hc number
        friend inline bool operator<(const std::shared_ptr<HeatingCircuit> & a, const std::shared_ptr<HeatingCircuit> & b) {
            return (a->hc_num_ < b->hc_num_);
        }

      private:
        uint8_t hc_num_; // heating circuit number 1..10
        uint8_t model_;  // the model type
    };

    class DhwCircuit {
      public:
        explicit DhwCircuit(const uint8_t offset)
            : dhw_num_(offset) {
            memset(wwSwitchRaw_, 0xFE, sizeof(wwSwitchRaw_));
            memset(wwCircRaw_, 0xFE, sizeof(wwCircRaw_));
        }

        ~DhwCircuit() = default;
        uint8_t  wwExtra_;
        uint8_t  wwMode_;
        uint8_t  wwModeType_;
        uint8_t  wwCircPump_;
        uint8_t  wwCircMode_;
        uint8_t  wwSetTemp_;
        uint8_t  wwSetTempLow_;
        uint8_t  wwCharge_;
        uint8_t  wwChargeDuration_;
        uint8_t  wwDisinfecting_;
        uint8_t  wwDisinfectDay_;
        uint8_t  wwDisinfectHour_;
        uint8_t  wwMaxTemp_;
        uint8_t  wwOneTimeKey_;
        uint8_t  wwProgMode_;
        uint8_t  wwCircProg_;
        char     wwSwitchTime_[64];
        char     wwCircSwitchTime_[64];
        uint8_t  wwSwitchRaw_[84];
        uint8_t  wwCircRaw_[84];
        uint32_t wwTry_           = 0; // uptime (ms) of the last read we asked for on our own, see load_tick()
        uint32_t wwCircTry_       = 0;
        uint8_t  wwSwitchDay_     = 7; // 0-6 pinned day, 7 = today
        uint8_t  wwCircSwitchDay_ = 7;
        uint8_t  wwDailyHeating_;
        uint8_t  wwDailyHeatTime_;
        uint8_t  wwWhenModeOff_;
        char     wwHoliday_[22];
        char     wwVacation_[22];

        uint8_t id() const { // returns TAG(id)
            return DeviceValueTAG::TAG_DHW1 + dhw_num_;
        }

        uint8_t offset() const { // returns telegram offset
            return dhw_num_;
        }

      private:
        uint8_t dhw_num_; // dhw circuit number 0..10
    };

    // read-only week view of the RC300/UI800 switch program from switchraw_
    // (does not change switchday_ / MQTT). hc_id = -1 picks the first circuit with data.
    bool switch_program_toJson(JsonObject output, int8_t hc_id = -1, int8_t program = 0) const;
    bool switch_program_dhw_toJson(JsonObject output, bool circ);
    void switch_days_toJson(JsonObject output, const uint8_t * raw, bool absolute, bool ww = false) const;
    // the program of the first RC300-family thermostat that has it. target: 0 heating circuit, 'd' hot water, 'c' circulation. Caller holds devices_mutex_
    static bool switch_program_find(JsonObject output, int8_t hc_id, int8_t program, char target);
    // api/thermostat/hc<n>/switchprogram, dhw/switchprogram and dhw/circswitchprogram: the whole week, read-only. #3623
    static bool command_switchprogram(const char * value, const int8_t id, JsonObject output);
    static bool command_dhwswitchprogram(const char * value, const int8_t id, JsonObject output);
    static bool command_circswitchprogram(const char * value, const int8_t id, JsonObject output);

    // remote room temperature emulation timed out, show remotetemp as off (bit per hc from Roomctrl::take_timeouts)
    void remote_timeout(const uint8_t hc_mask);

    // "dd.mm.yyyy-dd.mm.yyyy" ('+' also between the dates) to day, month, year - 2000 of the first date, then the second
    static bool parse_holiday(const char * value, uint8_t (&data)[6]);

  private:
    static uuid::log::Logger logger_;

    void register_device_values();
    void register_device_values(uint8_t hc_num);

    // specific thermostat characteristics, stripping the top 2 bits
    inline uint8_t model() const {
        return (flags() & EMSdevice::EMS_DEVICE_FLAG_THERMOSTAT_MODEL);
    }

    // check to see if the thermostat is a hybrid of the R300
    inline bool isRC300() const {
        return (model() == EMSdevice::EMS_DEVICE_FLAG_RC300 || model() == EMSdevice::EMS_DEVICE_FLAG_R3000 || model() == EMSdevice::EMS_DEVICE_FLAG_BC400
                || model() == EMSdevice::EMS_DEVICE_FLAG_CR120 || model() == EMSdevice::EMS_DEVICE_FLAG_HMC310 || model() == EMSdevice::EMS_DEVICE_FLAG_UI800
                || model() == EMSdevice::EMS_DEVICE_FLAG_RC300V11);
    }

    // RC300 weekly switch program (0x02C3...). RC100 (CR50, CW100) has a fixed heating/setback pattern, there only the times can be written. #3623
    inline bool hasSwitchProg() const {
        return isRC300() || model() == EMSdevice::EMS_DEVICE_FLAG_RC100;
    }

    // RC30 (product 67) and Moduline 400 store only one own program; the RC30 answers RC35Timer2 with an empty payload, see #3573
    inline bool hasOwn2() const {
        return !(model() == EMSdevice::EMS_DEVICE_FLAG_RC30 || (model() == EMSdevice::EMS_DEVICE_FLAG_RC30_N && product_id() == 67));
    }

    inline uint8_t id2dhw(const int8_t id) const { // returns telegram offset for TAG(id)
        return id - DeviceValueTAG::TAG_DHW1;
    }

    // each thermostat has a list of heating controller type IDs for reading and writing
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> monitor_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> set_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> set2_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> timer_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> timer2_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> summer_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> summer2_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> curve_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> hp_typeids;
    std::vector<uint16_t, AllocatorPSRAM<uint16_t>> hpmode_typeids;

    // standard for all thermostats
    char     status_[20];           // online or offline
    char     dateTime_[30];         // date and time stamp
    char     errorCode_[15];        // code from 0xA2/0xBF as string i.e. "A22(816)"
    uint16_t errorNumber_;          // used internally to build error code
    char     lastCode_[50];         // error log
    uint32_t lastCodeDate_ = 0;     // last code date for ranking
    uint16_t lastCodeNo_   = 0;     // code number of lastCode_
    bool     lastCodeOpen_ = false; // lastCode_ is an open (active) fault

    // 0xBF fault number at the last fault history read, and the uptime of that read
    uint16_t historyCodeNo_  = EMS_VALUE_UINT16_NOTSET;
    uint32_t historyReadSec_ = 0;

    // Installation parameters
    uint8_t ibaMainDisplay_; // display on Thermostat: 0 int temp, 1 int setpoint, 2 ext temp, 3 burner temp, 4 ww temp, 5 functioning mode, 6 time, 7 data, 9 smoke temp
    uint8_t ibaLanguage_;          // language on Thermostat: 0 german, 1 dutch, 2 french, 3 italian
    uint8_t ibaDateFormat_;        // Junkers: date format: 0 DD.MM.YYYY, 1 MM/DD/YYYY
    uint8_t ibaContrast_;          // Junkers: display contrast in % * 2, 50..150 (raw value 10..30, factor 2.5)
    int8_t  ibaCalIntTemperature_; // offset int. temperature sensor, by * 0.1 Kelvin (-5.0 to 5.0K)
    int8_t  ibaMinExtTemperature_; // min ext temp for heating curve, in deg., 0xF6=-10, 0x0 = 0, 0xFF=-1
    uint8_t ibaBuildingType_;      // building type: 0 = light, 1 = medium, 2 = heavy
    int8_t  ibaClockOffset_;       // offset (in sec) to clock, 0xff = -1 s, 0x02 = 2 s
    uint8_t ibaDamping_;           // damping 0-off, 0xff-on
    uint8_t backlight_;
    uint8_t heatingpid_;
    int8_t  brightness_;   // Screen brightness 0F=dark F1=light
    uint8_t preheating_;   // Preheating in the clock program: (0x00 = off, 0xFF = on)
    uint8_t autodst_;      // Automatic change Daylight Saving time: (0x00 = off, 0xFF = on)
    uint8_t mixingvalves_; // Number of Mixing Valves: (0x00=0, 0x01=1, 0x02=2)

    int8_t  dampedoutdoortemp_;
    int16_t tempsensor1_;
    int16_t tempsensor2_;
    int16_t dampedoutdoortemp2_;
    uint8_t floordrystatus_;
    uint8_t floordrytemp_;
    int16_t dewtemperature_;
    uint8_t humidity_;
    uint8_t battery_;

    char    vacation[8][22]; // RC30, R3000 only, only one hc
    uint8_t absent_;
    uint8_t hasSolar_;

    // BC400/UI800 telegram 0x470
    uint8_t hpoperatingmode;
    uint8_t summertemp;
    uint8_t heatondelay;
    uint8_t heatoffdelay;
    uint8_t instantstart;
    uint8_t coolstart;
    uint8_t coolondelay;
    uint8_t cooloffdelay;

    // HybridHP
    uint8_t hybridStrategy_;  // co2 = 1, cost = 2, temperature = 3, mix = 4
    int8_t  switchOverTemp_;  // degrees
    uint8_t energyCostRatio_; // is *10
    uint8_t fossileFactor_;   // is * 10
    uint8_t electricFactor_;  // is * 10
    uint8_t delayBoiler_;     // minutes
    uint8_t tempDiffBoiler_;  // relative temperature degrees

    // PV
    uint8_t pvEnableWw_;
    uint8_t pvRaiseHeat_;
    uint8_t pvLowerCool_;

    // auxheater
    uint8_t auxHeaterMode_;

    // pool circuit (MM100)
    uint8_t poolMode_;
    uint8_t poolFlowTemp_;

    std::vector<std::shared_ptr<HeatingCircuit>, AllocatorPSRAM<std::shared_ptr<HeatingCircuit>>> heating_circuits_; // each thermostat can have multiple heating circuits
    std::vector<std::shared_ptr<DhwCircuit>, AllocatorPSRAM<std::shared_ptr<DhwCircuit>>> dhw_circuits_; // each thermostat can have multiple dhw circuits

    // Generic Types
    static constexpr uint16_t EMS_TYPE_RCTime        = 0x06; // time
    static constexpr uint16_t EMS_TYPE_RCOutdoorTemp = 0xA3; // is an automatic thermostat broadcast, outdoor external temp

    // Type offsets
    static constexpr uint8_t EMS_OFFSET_RC10StatusMessage_setpoint = 1; // setpoint temp
    static constexpr uint8_t EMS_OFFSET_RC10StatusMessage_curr     = 2; // current temp
    static constexpr uint8_t EMS_OFFSET_RC10Set_temp               = 4; // position of thermostat setpoint temperature

    static constexpr uint8_t EMS_OFFSET_RC20StatusMessage_setpoint = 1;  // setpoint temp
    static constexpr uint8_t EMS_OFFSET_RC20StatusMessage_curr     = 2;  // current temp
    static constexpr uint8_t EMS_OFFSET_RC20Set_mode               = 23; // position of thermostat mode
    static constexpr uint8_t EMS_OFFSET_RC20Set_temp_off           = 24; // position of thermostat setpoint mode:off
    static constexpr uint8_t EMS_OFFSET_RC20Set_temp_auto          = 28; // position of thermostat setpoint temperature
    static constexpr uint8_t EMS_OFFSET_RC20Set_temp_manual        = 29; // position of thermostat setpoint manual

    static constexpr uint8_t EMS_OFFSET_RC20_2_Set_mode       = 3; // ES72 - see https://github.com/emsesp/EMS-ESP/issues/334
    static constexpr uint8_t EMS_OFFSET_RC20_2_Set_temp_night = 1; // ES72
    static constexpr uint8_t EMS_OFFSET_RC20_2_Set_temp_day   = 2; // ES72

    static constexpr uint8_t EMS_OFFSET_RC30StatusMessage_setpoint = 1;  // setpoint temp
    static constexpr uint8_t EMS_OFFSET_RC30StatusMessage_curr     = 2;  // current temp
    static constexpr uint8_t EMS_OFFSET_RC30Set_mode               = 23; // position of thermostat mode
    static constexpr uint8_t EMS_OFFSET_RC30Set_temp_off           = 24; // position of thermostat setpoint mode:off
    static constexpr uint8_t EMS_OFFSET_RC30Set_temp_auto          = 28; // position of thermostat setpoint temperature
    static constexpr uint8_t EMS_OFFSET_RC30Set_temp_manual        = 29; // position of thermostat setpoint temperature for manual mode
    static constexpr uint8_t EMS_OFFSET_RC30Temp_temp_night        = 3;  // position of thermostat setpoint temperature for night time (T1)
    static constexpr uint8_t EMS_OFFSET_RC30Temp_temp_daylow       = 4;  // position of thermostat setpoint temperature for daylow time (T2)
    static constexpr uint8_t EMS_OFFSET_RC30Temp_temp_daymid       = 5;  // position of thermostat setpoint temperature for daymid time (T3)
    static constexpr uint8_t EMS_OFFSET_RC30Temp_temp_day          = 6;  // position of thermostat setpoint temperature for day time (T4)
    static constexpr uint8_t EMS_OFFSET_RC30Temp_temp_holiday      = 7;  // temp during holiday mode

    static constexpr uint8_t EMS_OFFSET_RC35StatusMessage_setpoint = 2;  // desired temp
    static constexpr uint8_t EMS_OFFSET_RC35StatusMessage_curr     = 3;  // current temp
    static constexpr uint8_t EMS_OFFSET_RC35StatusMessage_mode     = 1;  // day mode, also summer on RC3's
    static constexpr uint8_t EMS_OFFSET_RC35StatusMessage_mode1    = 0;  // for holiday mode
    static constexpr uint8_t EMS_OFFSET_RC35Set_mode               = 7;  // position of thermostat mode
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_day           = 2;  // position of thermostat setpoint temperature for day time
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_night         = 1;  // position of thermostat setpoint temperature for night time
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_holiday       = 3;  // temp during holiday mode
    static constexpr uint8_t EMS_OFFSET_RC35Set_heatingtype        = 0;  // e.g. floor heating = 3
    static constexpr uint8_t EMS_OFFSET_RC35Set_targetflowtemp     = 14; // target flow temperature
    static constexpr uint8_t EMS_OFFSET_RC35Set_seltemp            = 37; // selected temp
    static constexpr uint8_t EMS_OFFSET_RC35Set_noreducetemp       = 38; // temp to stop reducing
    static constexpr uint8_t EMS_OFFSET_RC35Set_reducetemp         = 39; // temp reducing/hold
    static constexpr uint8_t EMS_OFFSET_RC35Set_vacreducetemp      = 40; // temp reducing/hold in vacations
    static constexpr uint8_t EMS_OFFSET_RC35Set_vacreducemode      = 41; // reduce mode in vacations
    static constexpr uint8_t EMS_OFFSET_RC35Set_reducemode         = 25; // reduce mode in normal operation
    static constexpr uint8_t EMS_OFFSET_RC35Set_nofrostmode        = 28; // 0-off, 1-room, 2-outdoor
    static constexpr uint8_t EMS_OFFSET_RC35Set_control            = 26; // 0-off, 1-RC20, 2-RC3x
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_offset        = 6;
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_flowoffset    = 24;
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_design        = 17;
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_design_floor  = 36;
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_summer        = 22;
    static constexpr uint8_t EMS_OFFSET_RC35Set_temp_nofrost       = 23;

    static constexpr uint8_t EMS_OFFSET_EasyStatusMessage_setpoint = 10; // setpoint temp
    static constexpr uint8_t EMS_OFFSET_EasyStatusMessage_curr     = 8;  // current temp

    static constexpr uint8_t EMS_OFFSET_RCPLUSStatusMessage_mode         = 10; // thermostat mode (auto, manual)
    static constexpr uint8_t EMS_OFFSET_RCPLUSStatusMessage_setpoint     = 3;  // setpoint temp
    static constexpr uint8_t EMS_OFFSET_RCPLUSStatusMessage_curr         = 0;  // current temp
    static constexpr uint8_t EMS_OFFSET_RCPLUSStatusMessage_currsetpoint = 6;  // target setpoint temp
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_mode                   = 0;  // operation mode(Auto=0xFF, Manual=0x00)
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_mode_new               = 21; // operation mode(0-off, 1-manual, 2-auto)
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_temp_comfort3          = 1;  // comfort3 level
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_temp_comfort2          = 2;  // comfort2 level
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_temp_comfort1          = 3;  // comfort1 level
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_temp_eco               = 4;  // eco level
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_temp_setpoint          = 8;  // temp setpoint, when changing of templevel (in auto) value is reset to FF
    static constexpr uint8_t EMS_OFFSET_RCPLUSSet_manual_setpoint        = 10; // manual setpoint

    static constexpr uint8_t EMS_OFFSET_JunkersStatusMessage_daymode     = 0;  // 3 = day, 2 = night, 1 = nofrost
    static constexpr uint8_t EMS_OFFSET_JunkersStatusMessage_mode        = 1;  // current mode, 1 = manual, 2 = auto
    static constexpr uint8_t EMS_OFFSET_JunkersStatusMessage_setpoint    = 2;  // setpoint temp
    static constexpr uint8_t EMS_OFFSET_JunkersStatusMessage_curr        = 4;  // current temp
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage_day_temp       = 17; // EMS offset to set temperature on thermostat for day mode
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage_night_temp     = 16; // EMS offset to set temperature on thermostat for night mode
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage_no_frost_temp  = 15; // EMS offset to set temperature on thermostat for no frost mode
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage_set_mode       = 14; // EMS offset to set mode on thermostat
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage2_set_mode      = 4;  // EMS offset to set mode on thermostat
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage2_no_frost_temp = 5;
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage2_eco_temp      = 6;
    static constexpr uint8_t EMS_OFFSET_JunkersSetMessage2_heat_temp     = 7;

    static constexpr int8_t AUTO_HEATING_CIRCUIT = -1; // id

    // Installation settings
    static constexpr uint8_t EMS_TYPE_IBASettings    = 0xA5; // installation settings
    static constexpr uint8_t EMS_TYPE_RC30Settings   = 0xA7; // RC30 settings
    static constexpr uint8_t EMS_TYPE_wwSettings     = 0x37; // ww settings
    static constexpr uint8_t EMS_TYPE_RC30wwSettings = 0x3A; // RC30 ww settings
    static constexpr uint8_t EMS_TYPE_time           = 0x06; // time

    std::shared_ptr<Thermostat::HeatingCircuit> heating_circuit(const std::shared_ptr<const Telegram> & telegram);
    std::shared_ptr<Thermostat::HeatingCircuit> heating_circuit(const int8_t id);
    std::shared_ptr<Thermostat::DhwCircuit>     dhw_circuit(const uint8_t offset, const bool create = false);

    void register_device_values_hc(std::shared_ptr<Thermostat::HeatingCircuit> hc);
    void register_device_values_dhw(std::shared_ptr<Thermostat::DhwCircuit> dhw);

    void add_ha_climate(std::shared_ptr<HeatingCircuit> hc) const;

    void process_RCOutdoorTemp(const std::shared_ptr<const Telegram> & telegram);
    void process_IBASettings(const std::shared_ptr<const Telegram> & telegram);
    void process_RCTime(const std::shared_ptr<const Telegram> & telegram);
    void process_RCError(const std::shared_ptr<const Telegram> & telegram);
    void process_RCErrorMessage(const std::shared_ptr<const Telegram> & telegram);
    void process_RCErrorMessage2(const std::shared_ptr<const Telegram> & telegram);
    void process_ErrorMessageBF(const std::shared_ptr<const Telegram> & telegram);
    bool update_lastCode(const char * code, uint16_t codeNo, uint32_t date, bool is_open);
    void process_RC35wwSettings(const std::shared_ptr<const Telegram> & telegram);
    void process_RC35wwTimer(const std::shared_ptr<const Telegram> & telegram);
    void process_RC35Monitor(const std::shared_ptr<const Telegram> & telegram);
    void process_RC35Set(const std::shared_ptr<const Telegram> & telegram);
    void process_RC35Timer(const std::shared_ptr<const Telegram> & telegram);
    void process_RC30Vacation(const std::shared_ptr<const Telegram> & telegram);
    void process_RC30Monitor(const std::shared_ptr<const Telegram> & telegram);
    void process_RC30Set(const std::shared_ptr<const Telegram> & telegram);
    void process_RC30Temp(const std::shared_ptr<const Telegram> & telegram);
    void process_RC30wwSettings(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Monitor(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Set(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Temp(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Timer(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Remote(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Monitor_2(const std::shared_ptr<const Telegram> & telegram);
    void process_RC20Set_2(const std::shared_ptr<const Telegram> & telegram);
    void process_RC10Monitor(const std::shared_ptr<const Telegram> & telegram);
    void process_RC10Set(const std::shared_ptr<const Telegram> & telegram);
    void process_CRFMonitor(const std::shared_ptr<const Telegram> & telegram);
    void process_CR11Monitor(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Monitor(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Set(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Timer(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300wwTimer(const std::shared_ptr<const Telegram> & telegram);

    void process_RC300Summer(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Summer2(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Summer3(const std::shared_ptr<const Telegram> & telegram);
    bool has_summer3() const;
    bool has_hpoperatingstate() const;

    void process_RC300WWmode(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300WWmode2(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300WWtemp(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300OutdoorTemp(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Settings(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Floordry(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Holiday(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Curve(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersMonitor(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersSet(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersSet2(const std::shared_ptr<const Telegram> & telegram);
    void process_EasyMonitor(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersRemoteMonitor(const std::shared_ptr<const Telegram> & telegram);
    void process_HybridSettings(const std::shared_ptr<const Telegram> & telegram);
    void process_PVSettings(const std::shared_ptr<const Telegram> & telegram);
    void process_Absent(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersSetMixer(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersWW(const std::shared_ptr<const Telegram> & telegram);
    void process_JunkersDisp(const std::shared_ptr<const Telegram> & telegram);
    void process_RemoteTemp(const std::shared_ptr<const Telegram> & telegram);
    void process_RemoteHumidity(const std::shared_ptr<const Telegram> & telegram);
    void process_RemoteCorrection(const std::shared_ptr<const Telegram> & telegram);
    void process_RemoteBattery(const std::shared_ptr<const Telegram> & telegram);
    void process_HPSet(const std::shared_ptr<const Telegram> & telegram);
    void process_HPMode(const std::shared_ptr<const Telegram> & telegram);
    void process_PID(const std::shared_ptr<const Telegram> & telegram);
    void process_auxHeaterMode(const std::shared_ptr<const Telegram> & telegram);
    void process_RC300Pool(const std::shared_ptr<const Telegram> & telegram);

    // internal helper functions
    bool set_mode_n(const uint8_t mode, const int8_t id);

    bool     set_temperature_value(const char * value, const int8_t id, const uint8_t mode, bool relative = false);
    bool     set_temperature(const float temperature, const uint8_t mode, const int8_t id);
    bool     set_switchtime(const char * value, const uint16_t type_id, char * out, size_t len);
    bool     set_rc300_switchtime(const char * value, uint8_t * raw, char * text, size_t text_len, uint8_t & day_sel, bool absolute, uint16_t type_id);
    bool     switchraw_fixed(const uint8_t * raw) const;
    void     select_switchprog(const std::shared_ptr<HeatingCircuit> & hc);
    uint16_t switchprog_typeid(uint8_t hc, uint8_t program, uint8_t mode) const;
    bool     switchprog_hc(uint16_t type_id, uint8_t & hc_num, bool & absolute) const;
    uint8_t  switch_day(uint8_t selected) const;
    bool     store_switchraw(uint8_t * raw, const std::shared_ptr<const Telegram> & telegram) const;
    bool     switchraw_complete(const uint8_t * raw) const;
    uint8_t  switchraw_days(const uint8_t * raw) const;
    bool     switchraw_ask(uint16_t type_id, const uint8_t * raw, uint32_t & last_try);
    void     refresh_switchdays();
    void     load_tick() override;
    bool     render_switchday(char * out, size_t len, const uint8_t * raw, uint8_t day, bool absolute, bool ww = false) const;
    bool     parse_switch_day(const char * s, uint8_t & day) const;
    bool     parse_switch_time(const char * s, uint8_t & tim) const;
    bool     parse_switch_mode(const char * s, bool absolute, uint8_t & mode, bool & clear, bool ww = false) const;

    // set functions - these use the id/hc
    bool        set_mode(const char * value, const int8_t id);
    bool        set_control(const char * value, const int8_t id);
    bool        apply_remote(const std::shared_ptr<HeatingCircuit> & hc);
    bool        set_holiday(const char * value, const int8_t id, const bool vacation = false);
    inline bool set_vacation(const char * value, const int8_t id) {
        return set_holiday(value, id, true);
    }

    bool        set_pause(const char * value, const int8_t id);
    bool        set_party(const char * value, const int8_t id);
    bool        set_holidaymode(const char * value, const int8_t id);
    bool        set_heatup(const char * value, const int8_t id);
    bool        set_summermode(const char * value, const int8_t id);
    bool        set_vacreducemode(const char * value, const int8_t id);
    bool        set_nofrostmode(const char * value, const int8_t id);
    bool        set_remotetemp(const char * value, const int8_t id);
    bool        set_remotehum(const char * value, const int8_t id);
    bool        set_roominfl_factor(const char * value, const int8_t id);
    bool        set_roominfl_mode(const char * value, const int8_t id);
    bool        set_junkers_factor(const char * value, const int8_t id, const uint8_t offset, const int min_percent);
    inline bool set_adaptfactor(const char * value, const int8_t id) {
        return set_junkers_factor(value, id, 1, 0); // Anpassungsfaktor I, 0..100%
    }
    inline bool set_gainfactor(const char * value, const int8_t id) {
        return set_junkers_factor(value, id, 2, 40); // Verstärkungsfaktor V, 40..100%
    }
    bool set_reducemode(const char * value, const int8_t id);
    bool set_switchtime1(const char * value, const int8_t id);
    bool set_switchtime2(const char * value, const int8_t id);
    bool set_program(const char * value, const int8_t id);
    bool set_controlmode(const char * value, const int8_t id);
    bool set_wwprio(const char * value, const int8_t id);
    bool set_fastheatup(const char * value, const int8_t id);
    bool set_comfortPointTemp(const char * value, const int8_t id);
    bool set_comfortPointOffset(const char * value, const int8_t id);
    bool set_switchonoptimization(const char * value, const int8_t id);
    bool set_heatondelay(const char * value, const int8_t id);
    bool set_heatoffdelay(const char * value, const int8_t id);
    bool set_instantstart(const char * value, const int8_t id);
    bool set_boost(const char * value, const int8_t id);
    bool set_boosttime(const char * value, const int8_t id);

    inline bool set_temp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::AUTO);
    }

    inline bool set_nighttemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::NIGHT);
    }

    inline bool set_daytemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::DAY);
    }

    inline bool set_daylowtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::DAYLOW);
    }

    inline bool set_daymidtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::DAYMID);
    }

    inline bool set_comforttemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::COMFORT);
    }

    inline bool set_nofrosttemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::NOFROST);
    }

    inline bool set_ecotemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::ECO);
    }

    inline bool set_heattemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::HEAT);
    }

    inline bool set_summertemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::SUMMER);
    }

    inline bool set_designtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::DESIGN);
    }

    inline bool set_offsettemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::OFFSET, true);
    }

    inline bool set_holidaytemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::HOLIDAY);
    }

    inline bool set_offtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::OFF);
    }

    inline bool set_manualtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::MANUAL);
    }

    inline bool set_tempautotemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::TEMPAUTO);
    }

    inline bool set_noreducetemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::NOREDUCE);
    }

    inline bool set_reducetemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::REDUCE);
    }

    inline bool set_vacreducetemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::VACREDUCE);
    }

    inline bool set_flowtempoffset(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::FLOWOFFSET, true);
    }

    inline bool set_maxflowtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::MAXFLOW);
    }

    inline bool set_minflowtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::MINFLOW);
    }

    inline bool set_baseflowtemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::BASEFLOW);
    }

    inline bool set_roominfluence(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::ROOMINFLUENCE, true);
    }

    inline bool set_cooltemp(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::COOLTEMP);
    }

    inline bool set_coolstart(const char * value, const int8_t id) {
        return set_temperature_value(value, id, HeatingCircuit::Mode::COOLSTART);
    }

    // set functions - these don't use the id/hc, the parameters are ignored
    bool        set_wwmode(const char * value, const int8_t id);
    bool        set_wwtemp(const char * value, const int8_t id);
    bool        set_wwtemplow(const char * value, const int8_t id);
    bool        set_wwcircmode(const char * value, const int8_t id);
    bool        set_wwcharge(const char * value, const int8_t id);
    bool        set_wwchargeduration(const char * value, const int8_t id);
    bool        set_wwDisinfect(const char * value, const int8_t id);
    bool        set_wwDisinfectDay(const char * value, const int8_t id);
    bool        set_wwDisinfectHour(const char * value, const int8_t id);
    bool        set_wwMaxTemp(const char * value, const int8_t id);
    bool        set_wwOneTimeKey(const char * value, const int8_t id);
    bool        set_wwProgMode(const char * value, const int8_t id);
    bool        set_wwCircProg(const char * value, const int8_t id);
    bool        set_wwSwitchTime(const char * value, const int8_t id);
    bool        set_wwCircSwitchTime(const char * value, const int8_t id);
    bool        set_wwDailyHeating(const char * value, const int8_t id);
    bool        set_wwDailyHeatTime(const char * value, const int8_t id);
    bool        set_wwwhenmodeoff(const char * value, const int8_t id);
    bool        set_R3000Holiday(const char * value, const int8_t id);
    inline bool set_wwVacation(const char * value, const int8_t id) {
        return set_holiday(value, DeviceValueTAG::TAG_DHW1, true);
    }

    inline bool set_wwHoliday(const char * value, const int8_t id) {
        return set_holiday(value, DeviceValueTAG::TAG_DHW1);
    }

    bool        set_RC30Vacation(const char * value, const int8_t id);
    inline bool set_RC30Vacation1(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 1);
    }

    inline bool set_RC30Vacation2(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 2);
    }

    inline bool set_RC30Vacation3(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 3);
    }

    inline bool set_RC30Vacation4(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 4);
    }

    inline bool set_RC30Vacation5(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 5);
    }

    inline bool set_RC30Vacation6(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 6);
    }

    inline bool set_RC30Vacation7(const char * value, const int8_t id) {
        return set_RC30Vacation(value, 7);
    }

    bool set_datetime(const char * value, const int8_t id);
    bool set_minexttemp(const char * value, const int8_t id);
    bool set_clockoffset(const char * value, const int8_t id);
    bool set_calinttemp(const char * value, const int8_t id);
    bool set_display(const char * value, const int8_t id);
    bool set_dateformat(const char * value, const int8_t id);
    bool set_contrast(const char * value, const int8_t id);
    bool set_building(const char * value, const int8_t id);
    bool set_damping(const char * value, const int8_t id);
    bool set_solar(const char * value, const int8_t id);
    bool set_language(const char * value, const int8_t id);
    bool set_heatingtype(const char * value, const int8_t id);
    bool set_reducehours(const char * value, const int8_t id);
    bool set_backlight(const char * value, const int8_t id);
    bool set_heatingpid(const char * value, const int8_t id);
    bool set_pumpopt(const char * value, const int8_t id);
    bool set_inttime(const char * value, const int8_t id);
    bool set_inttimefloor(const char * value, const int8_t id);
    bool set_brightness(const char * value, const int8_t id);
    bool set_autodst(const char * value, const int8_t id);
    bool set_preheating(const char * value, const int8_t id);
    bool set_mixingvalves(const char * value, const int8_t id);

    bool set_hybridStrategy(const char * value, const int8_t id);
    bool set_switchOverTemp(const char * value, const int8_t id);
    bool set_energyCostRatio(const char * value, const int8_t id);
    bool set_fossileFactor(const char * value, const int8_t id);
    bool set_electricFactor(const char * value, const int8_t id);
    bool set_delayBoiler(const char * value, const int8_t id);
    bool set_tempDiffBoiler(const char * value, const int8_t id);
    bool set_roomsensor(const char * value, const int8_t id);

    bool set_pvEnableWw(const char * value, const int8_t id);
    bool set_pvRaiseHeat(const char * value, const int8_t id);
    bool set_pvLowerCool(const char * value, const int8_t id);

    bool set_roomtempdiff(const char * value, const int8_t id);
    bool set_dewoffset(const char * value, const int8_t id);
    bool set_hpminflowtemp(const char * value, const int8_t id);
    bool set_hpminflow(const char * value, const int8_t id, const uint8_t offset);
    bool set_hpminflowwith(const char * value, const int8_t id);
    bool set_hpminflowwithout(const char * value, const int8_t id);
    bool set_dewpointcontrol(const char * value, const int8_t id);
    bool set_hpmode(const char * value, const int8_t id);
    bool set_cooling(const char * value, const int8_t id);
    bool set_coolondelay(const char * value, const int8_t id);
    bool set_cooloffdelay(const char * value, const int8_t id);
    bool set_switchProgMode(const char * value, const int8_t id);
    bool set_absent(const char * value, const int8_t id);
    bool set_redthreshold(const char * value, const int8_t id);
    bool set_solarinfl(const char * value, const int8_t id);
    bool set_auxHeaterMode(const char * value, const int8_t id);
    bool set_poolMode(const char * value, const int8_t id);
    bool set_poolFlowTemp(const char * value, const int8_t id);
};

} // namespace emsesp

#endif
