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

#include "telegram.h"
#include "emsesp.h"

namespace emsesp {

// a telegram is made and freed for every bus message and up to 160 queue at startup, so keep them in PSRAM where available (M7)
template <typename... Args>
static std::shared_ptr<Telegram> make_telegram(Args &&... args) {
    return std::allocate_shared<Telegram>(AllocatorPSRAM<Telegram>(), std::forward<Args>(args)...);
}

// CRC lookup table with poly 12 for faster checking
const uint8_t ems_crc_table[] = {0x00, 0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0E, 0x10, 0x12, 0x14, 0x16, 0x18, 0x1A, 0x1C, 0x1E, 0x20, 0x22, 0x24, 0x26,
                                 0x28, 0x2A, 0x2C, 0x2E, 0x30, 0x32, 0x34, 0x36, 0x38, 0x3A, 0x3C, 0x3E, 0x40, 0x42, 0x44, 0x46, 0x48, 0x4A, 0x4C, 0x4E,
                                 0x50, 0x52, 0x54, 0x56, 0x58, 0x5A, 0x5C, 0x5E, 0x60, 0x62, 0x64, 0x66, 0x68, 0x6A, 0x6C, 0x6E, 0x70, 0x72, 0x74, 0x76,
                                 0x78, 0x7A, 0x7C, 0x7E, 0x80, 0x82, 0x84, 0x86, 0x88, 0x8A, 0x8C, 0x8E, 0x90, 0x92, 0x94, 0x96, 0x98, 0x9A, 0x9C, 0x9E,
                                 0xA0, 0xA2, 0xA4, 0xA6, 0xA8, 0xAA, 0xAC, 0xAE, 0xB0, 0xB2, 0xB4, 0xB6, 0xB8, 0xBA, 0xBC, 0xBE, 0xC0, 0xC2, 0xC4, 0xC6,
                                 0xC8, 0xCA, 0xCC, 0xCE, 0xD0, 0xD2, 0xD4, 0xD6, 0xD8, 0xDA, 0xDC, 0xDE, 0xE0, 0xE2, 0xE4, 0xE6, 0xE8, 0xEA, 0xEC, 0xEE,
                                 0xF0, 0xF2, 0xF4, 0xF6, 0xF8, 0xFA, 0xFC, 0xFE, 0x19, 0x1B, 0x1D, 0x1F, 0x11, 0x13, 0x15, 0x17, 0x09, 0x0B, 0x0D, 0x0F,
                                 0x01, 0x03, 0x05, 0x07, 0x39, 0x3B, 0x3D, 0x3F, 0x31, 0x33, 0x35, 0x37, 0x29, 0x2B, 0x2D, 0x2F, 0x21, 0x23, 0x25, 0x27,
                                 0x59, 0x5B, 0x5D, 0x5F, 0x51, 0x53, 0x55, 0x57, 0x49, 0x4B, 0x4D, 0x4F, 0x41, 0x43, 0x45, 0x47, 0x79, 0x7B, 0x7D, 0x7F,
                                 0x71, 0x73, 0x75, 0x77, 0x69, 0x6B, 0x6D, 0x6F, 0x61, 0x63, 0x65, 0x67, 0x99, 0x9B, 0x9D, 0x9F, 0x91, 0x93, 0x95, 0x97,
                                 0x89, 0x8B, 0x8D, 0x8F, 0x81, 0x83, 0x85, 0x87, 0xB9, 0xBB, 0xBD, 0xBF, 0xB1, 0xB3, 0xB5, 0xB7, 0xA9, 0xAB, 0xAD, 0xAF,
                                 0xA1, 0xA3, 0xA5, 0xA7, 0xD9, 0xDB, 0xDD, 0xDF, 0xD1, 0xD3, 0xD5, 0xD7, 0xC9, 0xCB, 0xCD, 0xCF, 0xC1, 0xC3, 0xC5, 0xC7,
                                 0xF9, 0xFB, 0xFD, 0xFF, 0xF1, 0xF3, 0xF5, 0xF7, 0xE9, 0xEB, 0xED, 0xEF, 0xE1, 0xE3, 0xE5, 0xE7};

uint32_t EMSbus::last_bus_activity_ = 0;              // timestamp of last time a valid Rx came in
uint8_t  EMSbus::clean_rx_          = 0;              // consecutive valid telegrams since the last corrupt one
uint32_t EMSbus::bus_uptime_start_  = 0;              // timestamp of when the bus was started
bool     EMSbus::bus_connected_     = false;          // start assuming the bus hasn't been connected
uint8_t  EMSbus::ems_mask_          = EMS_MASK_UNSET; // unset so its triggered when booting, the its 0x00=buderus, 0x80=junker/ht3
uint8_t  EMSbus::ems_bus_id_        = EMSESP_DEFAULT_EMS_BUS_ID;
uint8_t  EMSbus::tx_mode_           = EMSESP_DEFAULT_TX_MODE;
uint8_t  EMSbus::tx_state_          = Telegram::Operation::NONE;
bool     EMSbus::isEMS2_            = false;

uuid::log::Logger EMSbus::logger_{F_(telegram), uuid::log::Facility::CONSOLE};

// Calculates CRC checksum using lookup table for speed
// length excludes the last byte (which mainly is the CRC)
uint8_t EMSbus::calculate_crc(const uint8_t * data, const uint8_t length) {
    uint8_t i   = 0;
    uint8_t crc = 0;
    while (i < length) {
        crc = ems_crc_table[crc];
        crc ^= data[i++];
    }

    return crc;
}

// creates a telegram object
// stores header in separate member objects and the rest in the message_data block
Telegram::Telegram(const uint8_t   operation,
                   const uint8_t   src,
                   const uint8_t   dest,
                   const uint16_t  type_id,
                   const uint8_t   offset,
                   const uint8_t * data,
                   const uint8_t   message_length)
    : operation(operation)
    , src(src)
    , dest(dest)
    , type_id(type_id)
    , offset(offset)
    , message_length(message_length) {
    // copy complete telegram data over, preventing buffer overflow
    // faster than using std::move()
    for (uint8_t i = 0; ((i < message_length) && (i < EMS_MAX_TELEGRAM_MESSAGE_LENGTH)); i++) {
        message_data[i] = data[i];
    }
}

// returns telegram as data bytes in hex (excluding CRC)
std::string Telegram::to_string() const {
    uint8_t data[EMS_MAX_TELEGRAM_LENGTH];
    uint8_t length = 0;
    data[0]        = this->src ^ RxService::ems_mask();
    data[3]        = this->offset;
    if (this->operation == Telegram::Operation::TX_READ) {
        data[1] = this->dest | 0x80;
        data[4] = this->message_data[0];
        if (this->type_id > 0xFF) {
            data[2] = 0xFF;
            data[5] = (this->type_id >> 8) - 1;
            data[6] = this->type_id & 0xFF;
            length  = 7;
        } else {
            data[2] = this->type_id;
            length  = 5;
        }
    } else {
        data[1] = this->dest;
        if (this->type_id > 0xFF) {
            data[2] = 0xFF;
            data[4] = (this->type_id >> 8) - 1;
            data[5] = this->type_id & 0xFF;
            length  = 6;
        } else {
            data[2] = this->type_id;
            length  = 4;
        }

        for (uint8_t i = 0; i < this->message_length && length < sizeof(data); i++) {
            data[length++] = this->message_data[i];
        }
    }

    return Helpers::data_to_hex(data, length);
}

// returns telegram's message body only, in hex
std::string Telegram::to_string_message() const {
    if (this->message_length == 0) {
        return "<empty>";
    }

    return Helpers::data_to_hex(this->message_data, this->message_length);
}

// checks if we have an Rx telegram that needs processing
// pop under lock, process outside - process_telegram may log/MQTT/enqueue Tx
void RxService::loop() {
    check_connection();
    check_quality();

    for (;;) {
        std::shared_ptr<const Telegram> telegram;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (rx_telegrams_.empty()) {
                return;
            }
            telegram = rx_telegrams_.front().telegram_;
            rx_telegrams_.pop_front();
        }
        (void)EMSESP::process_telegram(telegram);
        increment_telegram_count();
    }
}

// log when the bus is lost and when it's back. Done here and not in bus_connected(), which also runs in the UART task
void RxService::check_connection() {
    const bool connected = bus_connected();
    if (connected == was_connected_) {
        return;
    }

    // while waiting for a KM200 at the start EMS-ESP doesn't answer its polls, so the master polls it too rarely to judge the bus
    if (!connected && EMSESP::wait_km()) {
        return;
    }

    was_connected_ = connected;
    if (connected) {
        LOG_INFO("EMS bus connected");
    } else {
        LOG_WARNING("EMS bus lost, no poll to EMS-ESP (0x%02X) for %lu seconds", ems_bus_id(), (unsigned long)(EMS_BUS_TIMEOUT / 1000));
    }
}

// a single incomplete telegram is harmless and only logged as trace, so warn when there are too many of them
// looks at the last 10 minutes only, and logs once when the quality drops and once when it's good again
void RxService::check_quality() {
    const uint32_t now = uuid::get_uptime();
    if (now - quality_last_check_ < EMS_BUS_QUALITY_INTERVAL) {
        return;
    }

    const uint32_t errors = telegram_error_count_ - quality_last_errors_;
    const uint32_t total  = telegram_count_ - quality_last_count_ + errors;
    quality_last_check_   = now;
    quality_last_errors_  = telegram_error_count_;
    quality_last_count_   = telegram_count_;

    if (total < EMS_BUS_QUALITY_MIN_TELEGRAMS) {
        return; // not enough telegrams to judge, e.g. bus disconnected
    }

    const bool poor = errors * 100 > total * EMS_BUS_QUALITY_RX_THRESHOLD;
    if (poor && !quality_poor_) {
        LOG_WARNING("Poor EMS bus Rx quality: %lu of the last %lu telegrams were incomplete", (unsigned long)errors, (unsigned long)total);
    } else if (!poor && quality_poor_) {
        LOG_INFO("EMS bus Rx quality is good again");
    }
    quality_poor_ = poor;
}

std::deque<RxService::QueuedRxTelegram, AllocatorPSRAM<RxService::QueuedRxTelegram>> RxService::queue() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return rx_telegrams_;
}

// add a new rx telegram object
// data is the whole telegram, assuming last byte holds the CRC
// length includes the CRC
// for EMS+ the type_id has the value + 256. We look for these type of telegrams with F7, F9 and FF in 3rd byte
void RxService::add(uint8_t * data, uint8_t length) {
    if (length < 5) {
        return;
    }

    uint8_t crc = calculate_crc(data, length - 1);

    // until a trusted poll has confirmed the bus, assume it's just noise on an unconnected line and ignore it
    // a noise frame can pass the CRC by chance, so even valid looking telegrams are dropped
    const bool connected = bus_connected();
    if (!connected) {
        if (data[length - 1] != crc || !(data[0] & 0x7F)) {
            rx_error();
            return;
        }
        rx_valid();
    }

    if (!rx_trusted(connected)) {
        return;
    }

    // ignore src==0, https://github.com/emsesp/EMS-ESP32/issues/2378
    if (!(data[0] & 0x7F)) {
        rx_error();
        telegram_error_count_++;
        LOG_TRACE("Invalid source: %s", Helpers::data_to_hex(data, length).c_str()); // include CRC
        return;
    }

    // validate the CRC. if it fails then increment the number of corrupt/incomplete telegrams and only report to console/syslog
    if (data[length - 1] != crc) {
        if (data[0] != EMSuart::last_tx_src()) { // do not count echos as errors
            rx_error();
            telegram_error_count_++;
            LOG_TRACE("Incomplete Rx: %s (crc: %02X)", Helpers::data_to_hex(data, length).c_str(), crc); // include CRC
        } else {
            LOG_TRACE("Incomplete Tx echo: %s (crc: %02X)", Helpers::data_to_hex(data, length).c_str(), crc); // include CRC
        }

        return;
    }

    rx_valid();

    // since it's a valid telegram, work out the ems mask
    // we check the 1st byte, which assumed is the src ID and see if the MSB (8th bit) is set
    // this is used to identify if the protocol should be Junkers/HT3 or Buderus
    // this only happens once with the first valid rx telegram is processed
    if (ems_mask() == EMS_MASK_UNSET) {
        ems_mask(data[0]);
    }

    // src, dest and offset are always in fixed positions
    uint8_t src       = data[0] & 0x7F; // strip MSB (HT3 adds it)
    uint8_t dest      = data[1] & 0x7F; // strip MSB, don't care if its read or write for processing
    uint8_t offset    = data[3];        // offset is always 4th byte
    uint8_t operation = (data[1] & 0x80) ? Telegram::Operation::RX_READ : Telegram::Operation::RX;

    uint16_t  type_id;
    uint8_t * message_data;   // where the message block starts
    uint8_t   message_length; // length of the message block, excluding CRC

    // work out depending on the type, where the data message block starts and the message length
    // EMS 1 has type_id always in data[2], if it gets a ems+ inquiry it will reply with FF but short length
    // i.e. sending 0B A1 FF 00 01 D8 20 CRC to a MM10 Mixer (ems1.0), the reply is 21 0B FF 00 CRC
    // see: https://github.com/emsesp/EMS-ESP/issues/380#issuecomment-633663007
    if (data[2] != 0xFF || length < 6) {
        // EMS 1.0
        // also handle F7, F9 as EMS 1.0, see https://github.com/emsesp/EMS-ESP/issues/109#issuecomment-492781044
        type_id        = data[2];
        message_data   = data + 4;
        message_length = length - 5;
    } else if (data[1] & 0x80) {
        // EMS 2.0 read request: src dst FF offset length typeH typeL CRC
        if (length < 8) {
            return;
        }
        type_id        = (data[5] << 8) + data[6] + 256;
        message_data   = data + 4; // only data is the requested length
        message_length = 1;
    } else {
        // EMS 2.0 / EMS+: src dst FF offset typeH typeL [data] CRC
        if (length < 7) {
            return;
        }
        type_id        = (data[4] << 8) + data[5] + 256;
        message_data   = data + 6;
        message_length = length - 7;
    }

    // EMS+ boilers broadcast UBAMonitorFastPlus (0xE4); EMS/HT3 use 0x18.
    // Extended telegrams alone are not enough: Junkers HT3 also uses them (e.g. 0x16F).
    if (type_id == 0xE4) {
        set_ems2();
    }

    // if we're watching and "raw" print out actual telegram as bytes to the console
    // including the CRC at the end
    if (EMSESP::watch() == EMSESP::Watch::WATCH_RAW) {
        uint16_t trace_watch_id = EMSESP::watch_id();
        if ((trace_watch_id == WATCH_ID_NONE) || (type_id == trace_watch_id)
            || ((trace_watch_id < 0x80) && ((src == trace_watch_id) || (dest == trace_watch_id)))) {
            LOG_NOTICE("Rx: %s", Helpers::data_to_hex(data, length).c_str());
        } else if (EMSESP::trace_raw()) {
            LOG_TRACE("Rx: %s", Helpers::data_to_hex(data, length).c_str());
        }
    } else if (EMSESP::trace_raw()) {
        LOG_TRACE("Rx: %s", Helpers::data_to_hex(data, length).c_str());
    }

    // if we don't have a type_id exit
    // do not exit on empty message, it is checked later for toggle fetch
    if (type_id == 0) {
        return;
    }

    LOG_DEBUG("New Rx telegram, message length %d", message_length);

    // create the telegram outside the lock (allocates)
    auto telegram = make_telegram(operation, src, dest, type_id, offset, message_data, message_length);

    std::lock_guard<std::mutex> lock(mutex_);
// check if queue is full, if so remove top item to make space, except if we're in standalone mode
#ifndef EMSESP_STANDALONE
    if (rx_telegrams_.size() >= MAX_RX_TELEGRAMS) {
        rx_telegrams_.pop_front();
    }
#endif

    rx_telegrams_.emplace_back(rx_telegram_id_++, std::move(telegram)); // add to queue
}

// add empty telegram to rx-queue
void RxService::add_empty(const uint8_t src, const uint8_t dest, const uint16_t type_id, uint8_t offset) {
    auto                        telegram = make_telegram(Telegram::Operation::RX, src, dest, type_id, offset, nullptr, 0);
    std::lock_guard<std::mutex> lock(mutex_);
    // only if queue is not full
    if (rx_telegrams_.size() < MAX_RX_TELEGRAMS) {
        rx_telegrams_.emplace_back(rx_telegram_id_++, std::move(telegram)); // add to queue
    }
}

// start and initialize Tx
// send out request to EMS bus for all devices
void TxService::start() {
    // grab the EMS Bus ID and tx_mode
    EMSESP::webSettingsService.read([&](WebSettings const & settings) {
        ems_bus_id(settings.ems_bus_id);
        tx_mode(settings.tx_mode);
    });

    // reset counters
    telegram_read_count(0);
    telegram_write_count(0);
    telegram_fail_count(0);

    // send first Tx request to bus master (boiler) for its registered devices
    // this will be added to the queue and sent during the first tx loop()
    read_request(EMSdevice::EMS_TYPE_UBADevices, EMSdevice::EMS_DEVICE_ID_BOILER);
}

// sends a 1 byte poll which is our own deviceID
void TxService::send_poll() const {
    if (tx_mode() != EMS_TXMODE_OFF) {
        uint8_t poll = ems_bus_id() ^ ems_mask();
        EMSuart::transmit(&poll, 1);
    }
}

// get src id from next telegram to check poll in incoming_telegram() in emsesp.cpp
uint8_t TxService::get_send_id() {
    static uint32_t             count = 0;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!tx_telegrams_.empty() && tx_telegrams_.front().telegram_->src != ems_bus_id()) {
        if (++count > MAX_POLLS_WITHOUT_MASTER) {
            tx_telegrams_.pop_front();
            count = 0;
            return tx_telegrams_.empty() ? ems_bus_id() : tx_telegrams_.front().telegram_->src;
        }

        return tx_telegrams_.front().telegram_->src;
    }

    count = 0;
    return ems_bus_id();
}

std::deque<TxService::QueuedTxTelegram, AllocatorPSRAM<TxService::QueuedTxTelegram>> TxService::queue() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return tx_telegrams_;
}

bool TxService::tx_queue_empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return tx_telegrams_.empty();
}

// Process the next telegram on the Tx queue
// This is sent when we receive a poll request
// dequeue under lock, UART transmit outside - never hold the mutex across EMSuart::transmit
void TxService::send() {
    // don't process if we don't have a connection to the EMS bus
    if (!bus_connected()) {
        return;
    }

    std::shared_ptr<const Telegram> telegram;
    uint16_t                        id         = 0;
    uint16_t                        validateid = 0;
    bool                            have       = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        // if there's nothing in the queue to transmit or sending should be delayed, send back a poll and quit
        if (!(tx_telegrams_.empty() || (delayed_send_ && uuid::get_uptime_ms() < delayed_send_))) {
            delayed_send_      = 0;
            const auto & front = tx_telegrams_.front();
            telegram           = front.telegram_;
            id                 = front.id_;
            validateid         = front.validateid_;
            tx_telegrams_.pop_front();
            have = true;
        }
    }

    if (!have) {
        send_poll();
        return;
    }

    // if we're in read-only mode (tx_mode 0) forget the Tx call
    if (tx_mode() != EMS_TXMODE_OFF) {
        send_telegram(telegram, id, validateid);
    }
}

// process a Tx telegram
void TxService::send_telegram(const std::shared_ptr<const Telegram> & telegram, const uint16_t id, const uint16_t validateid) {
    static uint8_t telegram_raw[EMS_MAX_TELEGRAM_LENGTH];

    // src - set MSB if it's Junkers/HT3
    uint8_t src = telegram->src;
    if (ems_mask() != EMS_MASK_UNSET) {
        src ^= ems_mask();
    }

    telegram_raw[0] = src;

    // dest - for READ the MSB must be set
    // fix the READ or WRITE depending on the operation
    uint8_t dest = telegram->dest;

    // a raw telegram here is a read (raw writes are TX_WRITE), and its retry is a copy without the read bit
    if (telegram->operation == Telegram::Operation::TX_READ || telegram->operation == Telegram::Operation::TX_RAW) {
        dest |= 0x80; // read has 8th bit set for the destination
    }

    telegram_raw[1] = dest;

    uint8_t message_p = 0;    // this is the position in the telegram where we want to put our message data
    bool    copy_data = true; // true if we want to copy over the data message block to the end of the telegram header

    if (telegram->type_id > 0xFF) {
        // it's EMS 2.0/+
        telegram_raw[2] = 0xFF; // fixed value indicating an extended message
        telegram_raw[3] = telegram->offset;

        // EMS+ has different format for read and write, a raw read for another source id is sent as NONE
        if (!(dest & 0x80)) {
            // WRITE/NONE
            telegram_raw[4] = (telegram->type_id >> 8) - 1; // type, 1st byte, high-byte, subtract 0x100
            telegram_raw[5] = telegram->type_id & 0xFF;     // type, 2nd byte, low-byte
            message_p       = 6;
        } else {
            // READ
            telegram_raw[4] =
                telegram->message_data[0] > 25 ? 25 : telegram->message_data[0]; // #bytes to return, which we assume is the only byte in the message block
            telegram_raw[5] = (telegram->type_id >> 8) - 1;                      // type, 1st byte, high-byte, subtract 0x100
            telegram_raw[6] = telegram->type_id & 0xFF;                          // type, 2nd byte, low-byte
            message_p       = 7;
            copy_data       = false; // there are no more data values after the type_id when reading on EMS+
        }
    } else {
        // EMS 1.0
        telegram_raw[2] = telegram->type_id;
        telegram_raw[3] = telegram->offset;
        message_p       = 4;
        if (telegram->operation == Telegram::Operation::TX_READ) {
            telegram_raw[4] = telegram->message_data[0] > 27 ? 27 : telegram->message_data[0];
            message_p       = 5;
            copy_data       = false; // there are no more data value
        }
    }

    if (copy_data) {
        if (message_p + telegram->message_length >= EMS_MAX_TELEGRAM_LENGTH) {
            return; // too big, the CRC must still fit
        }

        // add the data to send to to the end of the header
        for (uint8_t i = 0; i < telegram->message_length; i++) {
            telegram_raw[message_p++] = telegram->message_data[i];
        }
    }

    uint8_t length       = message_p;
    telegram_raw[length] = calculate_crc(telegram_raw, length); // generate and append CRC to the end
    length++;                                                   // add one since we want to now include the CRC

    // if we're in simulation mode, don't send anything, just quit
    if (EMSESP::system_.readonly_mode() && (telegram->operation == Telegram::Operation::TX_WRITE)) {
        LOG_INFO("[readonly] Sending write Tx telegram: %s", Helpers::data_to_hex(telegram_raw, length - 1).c_str());
        EMSESP::wait_validate(0); // no write, so nothing to validate
        tx_state(Telegram::Operation::NONE);
        return;
    }

    set_post_send_query(validateid);

    // everything the reply handler needs is set before sending: the reply is received by the UART task and can arrive
    // while this task is still logging (#3549)
    // make a copy of the telegram with new dest (without read-flag)
    telegram_last_ =
        make_telegram(telegram->operation, telegram->src, dest & 0x7F, telegram->type_id, telegram->offset, telegram->message_data, telegram->message_length);

    const bool raw          = (telegram->operation == Telegram::Operation::TX_RAW);
    const bool new_response = raw && EMSESP::response_id() == 0;
    if (new_response) {
        Mqtt::clear_response();
        EMSESP::set_response_id(telegram->type_id);
        if (telegram->message_data[0] >= (telegram->type_id > 0xFF ? 25 : 27)) {
            EMSESP::set_read_id(telegram->type_id);
        }
    }

    tx_state(raw ? static_cast<uint8_t>(Telegram::Operation::TX_READ) : telegram->operation); // tx now in a wait state

    //
    // this is the core send command to the UART
    //
    uint16_t status = EMSuart::transmit(telegram_raw, length);

    LOG_DEBUG("Sending %s Tx [#%d], telegram: %s",
              (telegram->operation != Telegram::Operation::TX_READ) ? "write" : "read",
              id,
              Helpers::data_to_hex(telegram_raw, length - 1).c_str()); // exclude the last CRC byte

    // the master didn't echo what we sent, so no reply will come: retry it now, as after a missing reply
    if (status == EMS_TX_STATUS_ERR) {
        const uint8_t operation = tx_state();
        tx_state(Telegram::Operation::NONE);
        retry_tx(operation, nullptr, 0);
    }
}

// add a telegram to the Tx queue.
// retries and priority reads go to the very front.
// a priority write still jumps ahead of background reads, but stays behind writes already waiting
// (and behind retries), so several commands leave in the order they were received.
// QueuedTxTelegram can't be move-assigned (its members are const), so inserting behind
// an earlier write rebuilds the queue. One write on an empty priority section still goes to the front.
// see https://github.com/emsesp/EMS-ESP32/issues/3464
void TxService::queue_telegram(std::shared_ptr<Telegram> telegram, const bool retry, const uint16_t validateid, const bool front) {
    const uint16_t id = tx_telegram_id_++;

    if (retry || (front && telegram->operation != Telegram::Operation::TX_WRITE)) {
        tx_telegrams_.emplace_front(id, std::move(telegram), retry, validateid, true);
        return;
    }

    if (!front) {
        tx_telegrams_.emplace_back(id, std::move(telegram), false, validateid, false);
        return;
    }

    size_t insert_index = 0;
    size_t index        = 0;
    for (const auto & item : tx_telegrams_) {
        ++index;
        if (item.retry_ || (item.priority_ && item.telegram_->operation == Telegram::Operation::TX_WRITE)) {
            insert_index = index;
        }
    }

    if (insert_index == 0) {
        tx_telegrams_.emplace_front(id, std::move(telegram), false, validateid, true);
        return;
    }

    std::deque<QueuedTxTelegram, AllocatorPSRAM<QueuedTxTelegram>> rebuilt;
    index = 0;
    for (const auto & item : tx_telegrams_) {
        if (index == insert_index) {
            rebuilt.emplace_back(id, std::move(telegram), false, validateid, true);
        }

        rebuilt.push_back(item);
        ++index;
    }

    if (index == insert_index) {
        rebuilt.emplace_back(id, std::move(telegram), false, validateid, true);
    }

    tx_telegrams_.swap(rebuilt);
}

// when the queue is full drop the newest entry at the back, a background read: writes, retries and
// validations wait at the front and must not be lost
bool TxService::make_room(uint8_t & dropped_op) {
    if (tx_telegrams_.size() < MAX_TX_TELEGRAMS) {
        return false;
    }
    dropped_op = tx_telegrams_.back().telegram_->operation;
    tx_telegrams_.pop_back();
    return true;
}

void TxService::add(const uint8_t  operation,
                    const uint8_t  dest,
                    const uint16_t type_id,
                    const uint8_t  offset,
                    uint8_t *      message_data,
                    const uint8_t  message_length,
                    const uint16_t validateid,
                    const bool     front) {
    auto telegram = make_telegram(operation, ems_bus_id(), dest, type_id, offset, message_data, message_length);

#ifndef EMSESP_STANDALONE
    bool    overflow    = false;
    uint8_t overflow_op = 0;
#endif

    {
        std::lock_guard<std::mutex> lock(mutex_);
#ifndef EMSESP_STANDALONE
        overflow = make_room(overflow_op);
#endif

        LOG_DEBUG("New Tx [#%d] telegram, length %d", tx_telegram_id_, message_length);
        queue_telegram(std::move(telegram), false, validateid, front);
    }

#ifndef EMSESP_STANDALONE
    if (overflow) {
        LOG_WARNING("Tx queue overflow, skip one message");
        if (overflow_op == Telegram::Operation::TX_WRITE) {
            telegram_write_fail_count_++;
        } else {
            telegram_read_fail_count_++;
        }
    }
#endif

    if (validateid != 0) {
        EMSESP::wait_validate(validateid);
    }
}

// builds a Tx telegram and adds to queue
// this is used by the retry() function to put the last failed Tx back into the queue
// format is EMS 1.0 (src, dest, type_id, offset, data)
// length is the length of the whole telegram data, excluding the CRC
void TxService::add(uint8_t operation, const uint8_t * data, const uint8_t length, const uint16_t validateid, const bool front) {
    // check length
    if (length < 5) {
        return;
    }

    // build header. src, dest and offset have fixed positions
    uint8_t src    = operation == Telegram::Operation::TX_RAW && data[0] ? data[0] : ems_bus_id();
    uint8_t dest   = data[1];
    uint8_t offset = data[3];

    uint16_t        validate_id = validateid;
    uint16_t        type_id;
    const uint8_t * message_data;   // where the message block starts
    uint8_t         message_length; // length of the message block, excluding CRC

    // work out depending on the type, where the data message block starts and the message length
    // same logic as in RxService::add(), but adjusted for no appended CRC
    if (data[2] != 0xFF) {
        // EMS 1.0
        type_id        = data[2];
        message_data   = data + 4;
        message_length = length - 4;
    } else if (data[1] & 0x80) {
        if (length < 7) {
            return;
        }
        type_id        = (data[5] << 8) + data[6] + 256;
        message_data   = data + 4;
        message_length = 1;
    } else {
        // EMS 2.0 / EMS+
        if (length < 7) {
            return; // no data after the header
        }
        type_id        = (data[4] << 8) + data[5] + 256;
        message_data   = data + 6;
        message_length = length - 6;
    }

    // if we don't have a type_id or empty data block, exit
    if ((type_id == 0) || (message_length == 0)) {
        LOG_DEBUG("Tx telegram type %d failed, length %d", type_id, message_length);
        return;
    }

    if (operation == Telegram::Operation::TX_RAW) {
        if (src != ems_bus_id() || dest == 0) {
            operation = Telegram::Operation::NONE; // do not check reply/ack for other ids and broadcasts
        } else if (dest & 0x80) {
            // keep operation RAW to set the response when sending
        } else {
            operation   = Telegram::Operation::TX_WRITE;
            validate_id = type_id;
        }
    }

    auto telegram = make_telegram(operation, src, dest, type_id, offset, message_data, message_length); // operation is TX_WRITE or TX_READ

    // a raw read waits behind an unanswered or a waiting raw read; everything else requested at the front still jumps the queue
    bool to_front = front && (operation != Telegram::Operation::TX_RAW || EMSESP::response_id() == 0);

    bool    overflow    = false;
    uint8_t overflow_op = 0;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (to_front && operation == Telegram::Operation::TX_RAW) {
            to_front = std::none_of(tx_telegrams_.begin(), tx_telegrams_.end(), [](const QueuedTxTelegram & q) {
                return q.telegram_->operation == Telegram::Operation::TX_RAW;
            });
        }
        overflow = make_room(overflow_op);

        LOG_DEBUG("New Tx [#%d] telegram, length %d", tx_telegram_id_, message_length);
        queue_telegram(std::move(telegram), false, validate_id, to_front);
    }

    if (overflow) {
        LOG_WARNING("Tx queue overflow, skip one message");
        if (overflow_op == Telegram::Operation::TX_WRITE) {
            telegram_write_fail_count_++;
        } else {
            telegram_read_fail_count_++;
        }
    }

    if (validate_id != 0) {
        EMSESP::wait_validate(validate_id);
    }
}

// send a Tx telegram to request data from an EMS device
void TxService::read_request(const uint16_t type_id, const uint8_t dest, const uint8_t offset, const uint8_t length, const bool front) {
    LOG_DEBUG("Tx read request to deviceID 0x%02X for typeID 0x%02X", dest, type_id);

    uint8_t message_data = 0xFF;
    if (length > 0 && length < message_data) {
        message_data = length;
    }

    add(Telegram::Operation::TX_READ, dest, type_id, offset, &message_data, 1, 0, front);
}

// Send a raw telegram to the bus, telegram is a text string of hex values
bool TxService::send_raw(const char * telegram_data) {
    if (telegram_data == nullptr) {
        return false;
    }

    // since the telegram data is a const, make a copy
    char * telegram = strdup(telegram_data);

    uint8_t count = 0;
    uint8_t data[EMS_MAX_TELEGRAM_LENGTH];

    // get values
    char * save;
    char * p = strtok_r(telegram, " ,", &save); // delimiter
    while (p != nullptr && count < EMS_MAX_TELEGRAM_LENGTH) {
        data[count++] = (uint8_t)strtol(p, nullptr, 16);
        p             = strtok_r(nullptr, " ,", &save);
    }

    free(telegram);
    // check valid length, add() drops anything shorter or longer
    if (count < 5 || count >= EMS_MAX_TELEGRAM_LENGTH) {
        return false;
    }

    // a read has the top bit of the destination set
    if (EMSESP::system_.readonly_mode() && !(data[1] & 0x80)) {
        LOG_WARNING("[readonly] Raw write telegram not sent");
        return false;
    }

    add(Telegram::Operation::TX_RAW, data, count, 0, true); // add to top/front of Tx queue
    return true;
}

// add last Tx to tx queue and increment count
// returns retry count, or 0 if all done
void TxService::retry_tx(const uint8_t operation, const uint8_t * data, const uint8_t length) {
    // have we reached the limit? if so, reset count and give up
    if (++retry_count_ > MAXIMUM_TX_RETRIES) {
        // a failed write, a read asked for by the user (read command, raw send) or a read that validates a write is an error
        // a failed background fetch is not, it's read again with the next fetch
        const uint16_t type_id = telegram_last_->type_id;
        const bool is_error = (operation != Telegram::Operation::TX_READ) || EMSESP::wait_validate()
                              || (EMSESP::response_id() != 0 && EMSESP::response_id() == type_id) || (EMSESP::read_id() != 0 && EMSESP::read_id() == type_id);

        reset_retry_count();      // give up
        EMSESP::wait_validate(0); // do not wait for validation
        if (operation == Telegram::Operation::TX_READ) {
            if (telegram_last_->offset > 0) { // ignore errors for higher offsets
                LOG_TRACE("Last Tx Read operation failed after %d retries. Ignoring request: %s", MAXIMUM_TX_RETRIES, telegram_last_->to_string().c_str());
                if (EMSESP::response_id()) {
                    // an empty last part publishes the parts already received
                    EMSESP::set_read_id(0);
                    EMSESP::rxservice_.add_empty(telegram_last_->dest, telegram_last_->src, telegram_last_->type_id, telegram_last_->offset);
                }

                return;
            }

            increment_telegram_read_fail_count(); // another Tx fail
        } else {
            increment_telegram_write_fail_count(); // another Tx fail
        }

        if (is_error) {
            LOG_ERROR("Last Tx %s operation failed after %d retries. Ignoring request: %s",
                      (operation == Telegram::Operation::TX_WRITE) ? "Write" : "Read",
                      MAXIMUM_TX_RETRIES,
                      telegram_last_->to_string().c_str());
        } else {
            LOG_TRACE("Last Tx Read operation failed after %d retries. Ignoring request: %s", MAXIMUM_TX_RETRIES, telegram_last_->to_string().c_str());
        }

        if (operation == Telegram::Operation::TX_READ) {
            // add_empty takes the Rx mutex - never hold the Tx mutex here
            EMSESP::rxservice_.add_empty(telegram_last_->dest, telegram_last_->src, telegram_last_->type_id, telegram_last_->offset);
        }

        return;
    }

    LOG_TRACE("Last Tx %s operation failed. Retry #%d. sent message: %s, received: %s",
              (operation == Telegram::Operation::TX_WRITE) ? "Write" : "Read",
              retry_count_,
              telegram_last_->to_string().c_str(),
              Helpers::data_to_hex(data, length > 1 ? length - 1 : length).c_str()); // a single byte (e.g. a poll) has no CRC

    bool skip_retry = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        // add to the top of the queue
        if (tx_telegrams_.size() >= MAX_TX_TELEGRAMS) {
            skip_retry = true;
        } else {
            // for the last try, or when the device rejected the write, wait 2 sec before sending.
            const bool rejected = (operation == Telegram::Operation::TX_WRITE) && (length == 1) && (data[0] == TX_WRITE_FAIL);
            delayed_send_       = (retry_count_ < MAXIMUM_TX_RETRIES && !rejected) ? 0 : (uuid::get_uptime_ms() + POST_SEND_DELAY);
            queue_telegram(std::move(telegram_last_), true, get_post_send_query(), true); // retry goes out before anything else
        }
    }

    if (skip_retry) {
        LOG_WARNING("Tx queue overflow, skip retry");
        reset_retry_count();      // give up
        EMSESP::wait_validate(0); // do not wait for validation
    }
}

// send a request to read the next block of data from longer telegrams
uint16_t TxService::read_next_tx(const uint8_t offset, const uint8_t length) {
    uint8_t old_length  = telegram_last_->type_id > 0xFF ? length - 7 : length - 5;
    uint8_t max_length  = telegram_last_->type_id > 0xFF ? EMS_MAX_TELEGRAM_MESSAGE_LENGTH - 2 : EMS_MAX_TELEGRAM_MESSAGE_LENGTH;
    uint8_t next_length = telegram_last_->message_data[0] > old_length ? telegram_last_->message_data[0] - old_length - offset + telegram_last_->offset : 0;
    uint8_t next_offset = offset + old_length;

    // check telegram, length, offset and overflow
    // some telegrams only reply with one byte less, but have higher offsets (boiler 0x10)
    // some reply with higher offset than requests and have not_set values intermediate (boiler 0xEA)

    // We have the last byte received
    if (offset + old_length >= telegram_last_->offset + telegram_last_->message_data[0]) {
        return 0;
    }

    // we request all and get a short telegram with requested offset
    if ((next_length + next_offset) == 0xFF && old_length < max_length - 4 && offset <= telegram_last_->offset) {
        return 0;
    }

    if (offset >= telegram_last_->offset && old_length > 0 && next_length > 0) {
        add(Telegram::Operation::TX_READ, telegram_last_->dest, telegram_last_->type_id, next_offset, &next_length, 1, 0, true);
        return telegram_last_->type_id;
    }

    return 0;
}

// An EMS 1.0 device answers an EMS+ read of a telegram it doesn't know with "src dest FF offset", without the type.
// Pass it on as an empty reply to the telegram asked for, so its fetch is turned off like any unknown telegram (#3549)
void TxService::empty_ems1_reply() const {
    if (telegram_last_->type_id > 0xFF) {
        EMSESP::rxservice_.add_empty(telegram_last_->dest, telegram_last_->src, telegram_last_->type_id, telegram_last_->offset);
    }
}

// checks if a telegram is sent to us matches the last Tx request
// incoming Rx src must match the last Tx dest
// and incoming Rx dest must be us (our ems_bus_id)
// for both src and dest we strip the MSB 8th bit
// returns true if the src/dest match the last Tx sent
bool TxService::is_last_tx(const uint8_t src, const uint8_t dest) const {
    return (((telegram_last_->dest & 0x7F) == (src & 0x7F)) && ((dest & 0x7F) == ems_bus_id()));
}

// sends a type_id read request to fetch values after a successful Tx write operation
// unless the post_send_query has a type_id of 0
uint16_t TxService::post_send_query() {
    uint16_t post_typeid = this->get_post_send_query();

    if (post_typeid) {
        uint8_t dest = (this->telegram_last_->dest & 0x7F);
        // when set a value with large offset before and validate on same type and offset, or complete telegram
        uint8_t  length      = (this->telegram_last_->type_id == post_typeid) ? this->telegram_last_->message_length : 0xFF;
        uint8_t  offset      = (this->telegram_last_->type_id == post_typeid) ? this->telegram_last_->offset : 0;
        uint64_t delay_until = (this->telegram_last_->type_id == post_typeid) ? 0 : (uuid::get_uptime_ms() + POST_SEND_DELAY);
        this->add(Telegram::Operation::TX_READ, dest, post_typeid, offset, &length, 1, 0, true); // add to top/front of queue
        LOG_DEBUG("Sending post validate read, type ID 0x%02X to dest 0x%02X", post_typeid, dest);
        set_post_send_query(0); // reset
        // delay the request if we have a different type_id for post_send_query
        std::lock_guard<std::mutex> lock(mutex_);
        delayed_send_ = delay_until;
    }

    return post_typeid;
}

} // namespace emsesp
