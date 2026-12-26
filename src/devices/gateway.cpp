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

#include "gateway.h"

namespace emsesp {

REGISTER_FACTORY(Gateway, EMSdevice::DeviceType::GATEWAY);

Gateway::Gateway(uint8_t device_type, uint8_t device_id, uint8_t product_id, const char * version, const char * name, uint8_t flags, uint8_t brand)
    : EMSdevice(device_type, device_id, product_id, version, name, flags, brand) {
    if (device_id == EMSdevice::EMS_DEVICE_ID_GATEWAY4) {
        // EEBUS, e.g. K40RF. The values are registered with the first 0x4D6, other gateways don't have it
        register_telegram_type(0x4D6, "EebusStatus", true, MAKE_PF_CB(process_EebusStatus), 2);
        register_telegram_type(0x4D7, "EebusLpc", true, MAKE_PF_CB(process_EebusLpc), 7);
        slow_fetch(0x4D6); // both are also broadcasted on change and every 5 minutes
        slow_fetch(0x4D7);
        register_telegram_type(0x4D5, "EebusPaired", false, MAKE_PF_CB(process_EebusPaired));
        for (uint8_t i = 0; i < EEBUS_FOUND_MAX; i++) {
            register_telegram_type(0x4DF + i, "EebusFound", false, MAKE_PF_CB(process_EebusFound), EEBUS_DEVICE_LEN);
        }
    }
}

void Gateway::register_eebus_values() {
    eebus_   = std::make_unique<Eebus>();
    auto & e = *eebus_;

    static const char * const * const found_ski[EEBUS_FOUND_MAX]  = {FL_(eebusFoundSki1),
                                                                     FL_(eebusFoundSki2),
                                                                     FL_(eebusFoundSki3),
                                                                     FL_(eebusFoundSki4),
                                                                     FL_(eebusFoundSki5)};
    static const char * const * const found_name[EEBUS_FOUND_MAX] = {FL_(eebusFoundName1),
                                                                     FL_(eebusFoundName2),
                                                                     FL_(eebusFoundName3),
                                                                     FL_(eebusFoundName4),
                                                                     FL_(eebusFoundName5)};

    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusStatus_, DeviceValueType::ENUM, FL_(enum_eebusStatus), FL_(eebusStatus), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusPaired_.ski, DeviceValueType::STRING, FL_(eebusSki), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusPaired_.name, DeviceValueType::STRING, FL_(eebusName), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &e.eebusLpcState_,
                          DeviceValueType::ENUM,
                          FL_(enum_eebusLpcState),
                          FL_(eebusLpcState),
                          DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusLpcLimit_, DeviceValueType::UINT24, FL_(eebusLpcLimit), DeviceValueUOM::W);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusLpcSince_, DeviceValueType::STRING, FL_(eebusLpcSince), DeviceValueUOM::NONE);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusFailsafeLimit_, DeviceValueType::UINT16, FL_(eebusFailsafeLimit), DeviceValueUOM::W);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusFailsafeTime_, DeviceValueType::UINT16, FL_(eebusFailsafeTime), DeviceValueUOM::MINUTES);
    register_device_value(DeviceValueTAG::TAG_DEVICE_DATA,
                          &e.eebusPairing_,
                          DeviceValueType::CMD,
                          FL_(enum_eebusPairing),
                          FL_(eebusPairing),
                          DeviceValueUOM::NONE,
                          MAKE_CF_CB(set_eebusPairing));
    for (uint8_t i = 0; i < EEBUS_FOUND_MAX; i++) {
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusFound_[i].ski, DeviceValueType::STRING, found_ski[i], DeviceValueUOM::NONE);
        register_device_value(DeviceValueTAG::TAG_DEVICE_DATA, &e.eebusFound_[i].name, DeviceValueType::STRING, found_name[i], DeviceValueUOM::NONE);
    }
}

// 0x4D6, byte 0: 1 connected, 6 not paired, 7 paired but not connected,
// 10 paired, but the other device doesn't trust the gateway (text on a BC400)
// gateway(0x4B) -B-> All(0x00), ?(0x04D6), data: 06 00 00 00 00 00 00 00 63 01 01 ..
void Gateway::process_EebusStatus(const std::shared_ptr<const Telegram> & telegram) {
    if (telegram->offset > 0 || telegram->message_length == 0) {
        return;
    }

    if (!eebus_) {
        register_eebus_values();
    }
    auto & e = *eebus_;

    // everything except 6 is a paired device: with an unknown value it must still be shown and can be unpaired
    const uint8_t status = telegram->message_data[0];
    const uint8_t before = e.eebusStatus_;
    has_update(e.eebusStatus_, status == 6 ? EEBUS_NOT_PAIRED : status == 1 ? 1 : status == 10 ? 3 : 2);
    if (e.eebusStatus_ == EEBUS_NOT_PAIRED) {
        if (before != EEBUS_NOT_PAIRED && before != EMS_VALUE_UINT8_NOTSET) {
            e.eebusUnpairTime_ = uuid::get_uptime(); // by us or at the thermostat
        }
        // the gateway doesn't send an empty 0x4D5 after unpairing
        if (e.eebusPaired_.ski[0] != '\0') {
            e.eebusPaired_ = {};
            has_update(e.eebusPaired_.ski);
            has_update(e.eebusPaired_.name);
        }
    } else if (e.eebusPaired_.ski[0] == '\0') {
        // only broadcasted when pairing, read it in the same blocks as the thermostat does
        read_command(0x4D5, 0, EEBUS_SKI_LEN);
        read_command(0x4D5, EEBUS_SKI_LEN, EEBUS_DEVICE_LEN - EEBUS_SKI_LEN);
    }
}

// 0x4D7, limitation of power consumption (LPC). The limit here is the one from the paired device, 0x4D8 can be overwritten.
// Bytes 3-6: limit and minimum duration (minutes) when the connection is lost, the same as the gateway's EEBUS failsafe values
// gateway(0x4B) -B-> All(0x00), ?(0x04D7), data: 02 10 68 10 68 00 78
void Gateway::process_EebusLpc(const std::shared_ptr<const Telegram> & telegram) {
    if (!eebus_) {
        return;
    }
    auto & e = *eebus_;

    const uint8_t before = e.eebusLpcState_;
    has_enumupdate(telegram, e.eebusLpcState_, 0, {0, 1, 2, 3, 4, 99});
    has_update(telegram, e.eebusLpcLimit_, 1, 2);
    has_update(telegram, e.eebusFailsafeLimit_, 3);
    has_update(telegram, e.eebusFailsafeTime_, 5);

    auto limited = [](const uint8_t state) { return state == 2 || state == 3; }; // limited or failsafe
    if (limited(e.eebusLpcState_) == limited(before)) {
        return;
    }

    // the gateway doesn't send how long a limit lasts, so note when it started. Unknown when it was there before our start
    char         since[sizeof(e.eebusLpcSince_)] = "";
    const time_t now                             = time(nullptr);
    tm           tm_buf;
    if (limited(e.eebusLpcState_) && before != EMS_VALUE_UINT8_NOTSET && now > 1700000000 && localtime_r(&now, &tm_buf)) {
        strftime(since, sizeof(since), "%d.%m.%Y %H:%M", &tm_buf);
    }
    has_update(e.eebusLpcSince_, since, sizeof(e.eebusLpcSince_));
}

// 0x4D5
void Gateway::process_EebusPaired(const std::shared_ptr<const Telegram> & telegram) {
    // a late part must not bring back the device after unpairing
    if (eebus_ && eebus_->eebusStatus_ != EEBUS_NOT_PAIRED) {
        update_eebus_device(telegram, eebus_->eebusPaired_);
    }
}

// 0x4DF - 0x4E3, result of the last search
void Gateway::process_EebusFound(const std::shared_ptr<const Telegram> & telegram) {
    if (!eebus_) {
        return;
    }
    auto & e = *eebus_;

    const uint8_t i = telegram->type_id - 0x4DF;
    if ((e.eebusFoundWait_ & (1 << i)) && uuid::get_uptime() - e.eebusSearchTime_ < EEBUS_SEARCH_MS) {
        return; // still from the search before
    }

    update_eebus_device(telegram, e.eebusFound_[i]);

    if (telegram->offset + telegram->message_length >= EEBUS_DEVICE_LEN) {
        e.eebusFoundWait_ &= ~(1 << i); // complete
    }
}

// reads the result of a search, and cleans up after unpairing
void Gateway::load_tick() {
    if (!eebus_) {
        return;
    }
    auto & e = *eebus_;
    if (e.eebusUnpairTime_ && uuid::get_uptime() - e.eebusUnpairTime_ > EEBUS_EM_RESET_MS) {
        e.eebusUnpairTime_ = 0;
        // the thermostat turns this on with the connection but never off, and reports the fault A11/1183 an hour later.
        // Only known for the BC400/UI800, other thermostats at 0x10 can use this byte for something else
        for (const auto & emsdevice : EMSESP::emsdevices) {
            const uint8_t model = emsdevice->is_device_id(0x10) ? emsdevice->flags() & EMS_DEVICE_FLAG_THERMOSTAT_MODEL : 0;
            if (e.eebusStatus_ == EEBUS_NOT_PAIRED && (model == EMS_DEVICE_FLAG_BC400 || model == EMS_DEVICE_FLAG_UI800)) {
                EMSESP::send_write_request(0x240, 0x10, 24, 0, 0);
            }
        }
    }

    if (!e.eebusFoundWait_) {
        return;
    }

    const uint32_t age = uuid::get_uptime() - e.eebusSearchTime_;
    if (age > EEBUS_READ_MS) {
        e.eebusFoundWait_ = 0;
        return;
    }

    if (age < EEBUS_SEARCH_MS) {
        return;
    }

    // the reads of the last round are still waiting
    const auto queue = EMSESP::txservice_.queue();
    if (std::any_of(queue.begin(), queue.end(), [](const auto & item) {
            return item.telegram_->type_id >= 0x4DF && item.telegram_->type_id < 0x4DF + EEBUS_FOUND_MAX;
        })) {
        return;
    }

    // someone is waiting for the list, so to the front of the queue: it is hardly ever empty in the first minutes after a start
    for (uint8_t i = EEBUS_FOUND_MAX; i-- > 0;) {
        if (e.eebusFoundWait_ & (1 << i)) {
            EMSESP::send_read_request(0x4DF + i, device_id(), 0, EEBUS_DEVICE_LEN, true);
        }
    }
}

// SKI (20 bytes) and name (64 bytes, zero padded) come in several telegrams, in any order
void Gateway::update_eebus_device(const std::shared_ptr<const Telegram> & telegram, EebusDevice & device) {
    EebusDevice updated = device;
    bool        empty   = true; // an all zero SKI is an unused place

    for (uint8_t i = 0; i < telegram->message_length && telegram->offset + i < EEBUS_DEVICE_LEN; i++) {
        const uint8_t pos = telegram->offset + i;
        const uint8_t c   = telegram->message_data[i];
        if (pos < EEBUS_SKI_LEN) {
            empty &= (c == 0);
            Helpers::hextoa(&updated.ski[pos * 2], c);
        } else {
            updated.name[pos - EEBUS_SKI_LEN] = c < 0x20 ? '\0' : c > 0x7E ? '?' : c;
        }
    }

    if (telegram->offset == 0 && empty) {
        updated.ski[0] = '\0';
    }

    if (strcmp(device.ski, updated.ski) != 0) {
        strlcpy(device.ski, updated.ski, sizeof(device.ski));
        has_update(device.ski);
    }

    if (memcmp(device.name, updated.name, sizeof(device.name)) != 0) {
        memcpy(device.name, updated.name, sizeof(device.name));
        has_update(device.name);
    }
}

// 0x4DA, the same telegrams the thermostat BC400 sends:
// offset 0: FF starts the search, offset 1: SKI (20 bytes) to pair, offset 21: 55 unpairs
bool Gateway::set_eebusPairing(const char * value, const int8_t id) {
    uint8_t num;
    if (!Helpers::value2enum(value, num, FL_(enum_eebusPairing))) {
        return false;
    }

    if (num == 0) {
        return true; // dash
    }

    auto & e = *eebus_; // the command is registered with eebus_

    if (num == EEBUS_FOUND_MAX + 1) { // search
        write_command(0x4DA, 0, 0xFF);
        // the old list is no longer valid, load_tick() reads the new one
        for (auto & device : e.eebusFound_) {
            device = {};
            has_update(device.ski);
            has_update(device.name);
        }
        e.eebusSearchTime_ = uuid::get_uptime();
        e.eebusFoundWait_  = (1 << EEBUS_FOUND_MAX) - 1;

        return true;
    }

    if (num == EEBUS_FOUND_MAX + 2) { // unpair
        if (e.eebusStatus_ == EEBUS_NOT_PAIRED) {
            return false;
        }

        write_command(0x4DA, 21, 0x55, 0x4D6);
        return true;
    }

    // pair, only with a device from the search and when nothing is paired
    const char * ski = e.eebusFound_[num - 1].ski;
    if (e.eebusStatus_ != EEBUS_NOT_PAIRED || strlen(ski) != EEBUS_SKI_LEN * 2) {
        return false;
    }

    uint8_t data[EEBUS_SKI_LEN];
    for (uint8_t i = 0; i < EEBUS_SKI_LEN; i++) {
        const char hex[3] = {ski[i * 2], ski[i * 2 + 1], '\0'};
        data[i]           = Helpers::hextoint(hex);
    }

    write_command(0x4DA, 1, data, sizeof(data), 0x4D6);
    return true;
}

} // namespace emsesp
