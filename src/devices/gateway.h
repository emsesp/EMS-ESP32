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

#ifndef EMSESP_GATEWAY_H
#define EMSESP_GATEWAY_H

#include "emsesp.h"

namespace emsesp {

class Gateway : public EMSdevice {
  public:
    Gateway(uint8_t device_type, uint8_t device_id, uint8_t product_id, const char * version, const char * name, uint8_t flags, uint8_t brand);

    void load_tick() override;

  private:
    static constexpr uint8_t EEBUS_SKI_LEN    = 20;                                   // binary, shown as 40 hex digits
    static constexpr uint8_t EEBUS_DEVICE_LEN = 84;                                   // SKI, then the name (64) padded with zeros
    static constexpr uint8_t EEBUS_FOUND_MAX  = 5;                                    // 0x4DF - 0x4E3
    static constexpr uint8_t EEBUS_NAME_LEN   = EEBUS_DEVICE_LEN - EEBUS_SKI_LEN + 1; // with terminator
    static constexpr uint8_t EEBUS_NOT_PAIRED = 0;                                    // index in enum_eebusStatus

    static constexpr uint32_t EEBUS_SEARCH_MS = 5000;  // the search takes about 2 seconds, until then the list is the old one
    static constexpr uint32_t EEBUS_READ_MS   = 60000; // give up reading the list

    // the heat pump drops the energy manager 4 to 5 minutes after unpairing, only then the thermostat's flag can stay off
    static constexpr uint32_t EEBUS_EM_RESET_MS = 6 * 60000;

    struct EebusDevice {
        char ski[EEBUS_SKI_LEN * 2 + 1];
        char name[EEBUS_NAME_LEN];
    };

    // only a gateway that sends 0x4D6 gets these, the others save the ~680 bytes
    struct Eebus {
        uint8_t     eebusStatus_ = EMS_VALUE_UINT8_NOTSET;
        uint8_t     eebusLpcState_;
        uint32_t    eebusLpcLimit_; // uint16 on the bus, 65535 (no limit) is above the uint16 notset
        uint16_t    eebusFailsafeLimit_;
        uint16_t    eebusFailsafeTime_; // minutes
        char        eebusLpcSince_[17]; // dd.mm.yyyy hh:mm, start of the limitation
        uint8_t     eebusPairing_;
        EebusDevice eebusPaired_{};
        EebusDevice eebusFound_[EEBUS_FOUND_MAX]{};
        uint8_t     eebusFoundWait_  = 0; // bit per found device that is still to be read after a search
        uint32_t    eebusSearchTime_ = 0; // uptime (ms)
        uint32_t    eebusUnpairTime_ = 0; // uptime (ms) of the unpairing, 0 when done
    };
    std::unique_ptr<Eebus> eebus_; // set with the first 0x4D6, together with the values

    void register_eebus_values();
    void update_eebus_device(const std::shared_ptr<const Telegram> & telegram, EebusDevice & device);

    void process_EebusStatus(const std::shared_ptr<const Telegram> & telegram);
    void process_EebusLpc(const std::shared_ptr<const Telegram> & telegram);
    void process_EebusPaired(const std::shared_ptr<const Telegram> & telegram);
    void process_EebusFound(const std::shared_ptr<const Telegram> & telegram);

    bool set_eebusPairing(const char * value, const int8_t id);
};

} // namespace emsesp

#endif
