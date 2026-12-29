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

#ifndef EMSESP_TELEGRAM_H
#define EMSESP_TELEGRAM_H

#include <string>
#include <deque>
#include <mutex>
#include <uuid/log.h>

// UART drivers
#if defined(ESP32)
#include "../uart/emsuart_esp32.h"
#elif defined(EMSESP_STANDALONE)
#include "emsuart_standalone.h"
#endif

#include "helpers.h"
#include <esp32-psram.h>

#define MAX_RX_TELEGRAMS 100 // size of Rx queue
#define MAX_TX_TELEGRAMS 160 // size of Tx queue

// default values for null values
static constexpr uint8_t  EMS_VALUE_BOOL          = 0xFF;       // used to mark that something is a boolean
static constexpr uint8_t  EMS_VALUE_BOOL_OFF      = 0x00;       // boolean false
static constexpr uint8_t  EMS_VALUE_BOOL_ON       = 0x01;       // boolean true. True can be 0x01 or 0xFF sometimes
static constexpr uint8_t  EMS_VALUE_BOOL_NOTSET   = 0xFE;       // random number for booleans, that's not 0, 1 or FF
static constexpr uint8_t  EMS_VALUE_UINT8_NOTSET  = 0xFF;       // for 8-bit unsigned ints/bytes
static constexpr int8_t   EMS_VALUE_INT8_NOTSET   = 0x7F;       // for signed 8-bit ints/bytes
static constexpr uint16_t EMS_VALUE_UINT16_NOTSET = 0x7D00;     // 32000: for 2-byte unsigned shorts
static constexpr int16_t  EMS_VALUE_INT16_NOTSET  = 0x7D00;     // 32000: for 2-byte signed shorts
static constexpr uint32_t EMS_VALUE_UINT24_NOTSET = 0x00FFFFFF; // for 3-byte longs
static constexpr uint32_t EMS_VALUE_UINT32_NOTSET = 0xFFFFFF00; // for 4-byte longs

static constexpr uint8_t EMS_MAX_TELEGRAM_LENGTH         = 32; // max length of a complete EMS telegram
static constexpr uint8_t EMS_MAX_TELEGRAM_MESSAGE_LENGTH = 27; // max length of message block, assuming EMS1.0

#define EMS_VALUE_DEFAULT_INT8 EMS_VALUE_INT8_NOTSET
#define EMS_VALUE_DEFAULT_UINT8 EMS_VALUE_UINT8_NOTSET
#define EMS_VALUE_DEFAULT_INT16 EMS_VALUE_INT16_NOTSET
#define EMS_VALUE_DEFAULT_UINT16 EMS_VALUE_UINT16_NOTSET
#define EMS_VALUE_DEFAULT_UINT24 EMS_VALUE_UINT24_NOTSET
#define EMS_VALUE_DEFAULT_BOOL EMS_VALUE_BOOL_NOTSET
#define EMS_VALUE_DEFAULT_ENUM EMS_VALUE_UINT8_NOTSET

// used when System::test_set_all_active() is set
#define EMS_VALUE_DEFAULT_INT8_DUMMY 11
#define EMS_VALUE_DEFAULT_UINT8_DUMMY -12
#define EMS_VALUE_DEFAULT_INT16_DUMMY -1234
#define EMS_VALUE_DEFAULT_UINT16_DUMMY 1235
#define EMS_VALUE_DEFAULT_UINT24_DUMMY 12456
#define EMS_VALUE_DEFAULT_UINT32_DUMMY 124567
#define EMS_VALUE_DEFAULT_BOOL_DUMMY 1
#define EMS_VALUE_DEFAULT_ENUM_DUMMY 1

namespace emsesp {

class Telegram {
  public:
    Telegram(const uint8_t   operation,
             const uint8_t   src,
             const uint8_t   dest,
             const uint16_t  type_id,
             const uint8_t   offset,
             const uint8_t * message_data,
             const uint8_t   message_length);
    ~Telegram() = default;

    const uint8_t  operation; // is Operation mode
    const uint8_t  src;       // device_id
    const uint8_t  dest;      // device_id
    const uint16_t type_id;
    const uint8_t  offset;
    const uint8_t  message_length;
    uint8_t        message_data[EMS_MAX_TELEGRAM_MESSAGE_LENGTH];

    enum Operation : uint8_t {
        NONE = 0,
        RX,
        RX_READ,
        TX_RAW,
        TX_READ,
        TX_WRITE,
    };

    std::string to_string_message() const;
    std::string to_string() const;

    // reads a bit value from a given telegram position
    bool read_bitvalue(uint8_t & value, const uint8_t index, const uint8_t bit) const {
        uint8_t abs_index = (index - this->offset);
        if ((abs_index >= this->message_length) || (abs_index > EMS_MAX_TELEGRAM_MESSAGE_LENGTH)) {
            return false; // out of bounds
        }

        uint8_t val = value;
        value       = (uint8_t)(((this->message_data[abs_index]) >> bit) & 0x01);
        return (val != value);
    }

    // read a value from a telegram if its not out of bounds.
    // Then we update the value, regardless if its garbage
    template <typename Value>
    // assuming negative numbers are stored as 2's-complement
    // https://medium.com/@LeeJulija/how-integers-are-stored-in-memory-using-twos-complement-5ba04d61a56c
    // 2-compliment : https://www.rapidtables.com/convert/number/decimal-to-hex.html
    // https://en.wikipedia.org/wiki/Two%27s_complement
    // s is to override number of bytes read (e.g. use 3 to simulate a uint24_t)
    bool read_value(Value & value, const uint8_t index, uint8_t s = 0) const {
        uint8_t num_bytes = (!s) ? sizeof(Value) : s;
        // check for out of bounds, if so don't modify the value
        auto msg_size = (index - this->offset + num_bytes - 1);

        if ((index < this->offset) || (msg_size >= this->message_length) || (msg_size > EMS_MAX_TELEGRAM_MESSAGE_LENGTH)) {
            return false;
        }

        Value val = value;
        value     = 0;
        for (uint8_t i = 0; i < num_bytes; i++) {
            value = (value << 8) + this->message_data[index - this->offset + i]; // shift by byte
        }

        return (val != value);
    }

    bool read_enumvalue(uint8_t & value, const uint8_t index, int8_t start = 0) const {
        if ((index < this->offset) || ((index - this->offset) >= this->message_length)) {
            return false;
        }

        uint8_t val = value;
        value       = this->message_data[index - this->offset] - start;
        return (val != value);
    }

  private:
};

class EMSbus {
  public:
    static uuid::log::Logger logger_;

    static constexpr uint8_t EMS_MASK_UNSET       = 0xFF; // EMS bus type (budrus/junkers) hasn't been detected yet
    static constexpr uint8_t EMS_MASK_HT3         = 0x80; // EMS bus type Junkers/HT3
    static constexpr uint8_t EMS_MASK_BUDERUS     = 0xFF; // EMS bus type Buderus
    static constexpr uint8_t EMS_TX_ERROR_LIMIT   = 10;   // % limit of failed Tx read/write attempts before showing a warning
    static constexpr uint8_t EMS_POLL_MATCH_LIMIT = 3;    // consecutive poll matches needed before declaring bus connected

    static bool is_ht3() {
        return (ems_mask_ == EMS_MASK_HT3);
    }

    // True once UBAMonitorFastPlus (0xE4) was received - used by Tx mode Auto for EMS+ pacing
    static bool is_ems2() {
        return isEMS2_;
    }

    static void set_ems2() {
        isEMS2_ = true;
    }

    static uint8_t ems_mask() {
        return ems_mask_;
    }

    static void ems_mask(uint8_t ems_mask) {
        ems_mask_ = ems_mask & 0x80; // only keep the MSB (8th bit)
    }

    static uint8_t tx_mode() {
        return tx_mode_;
    }

    static void tx_mode(uint8_t tx_mode) {
        tx_mode_ = tx_mode;
    }

    static uint8_t ems_bus_id() {
        return ems_bus_id_;
    }

    static void ems_bus_id(uint8_t ems_bus_id) {
        ems_bus_id_ = ems_bus_id;
    }

    // live ms clock: uuid::get_uptime() only moves once per main loop, so polls the UART task stamps while the loop hangs
    // would all look 30 seconds old when it resumes, and the bus would be reported lost
    static uint32_t now_ms() {
#if defined(EMSESP_STANDALONE)
        return uuid::get_uptime();
#else
        return static_cast<uint32_t>(esp_timer_get_time() / 1000);
#endif
    }

    // checks every 30 seconds if the EMS bus is still alive
    static bool bus_connected() {
#if defined(EMSESP_STANDALONE)
        return true;
#else
        // signed: the UART task on the other core can stamp a poll just after now_ms() was read, which must not wrap to "ages ago"
        if (static_cast<int32_t>(now_ms() - last_bus_activity_) > static_cast<int32_t>(EMS_BUS_TIMEOUT)) {
            bus_connected_ = false;
        }

        return bus_connected_;
#endif
    }

    // sets the flag for EMS bus connected
    static void last_bus_activity(uint32_t timestamp) {
        // record the first time we connected to the BUS, as this will be our uptime
        if (!last_bus_activity_) {
            bus_uptime_start_ = timestamp;
        }

        last_bus_activity_ = timestamp;
        bus_connected_     = true;
    }

    // a single poll byte is easily faked by noise on an unconnected Rx line, so it's only trusted
    // when the last few telegrams before it all had a valid CRC, which noise practically never manages
    // once connected, one valid telegram before the poll is enough, so a single corrupt telegram on a busy bus doesn't drop the connection
    static bool poll_trusted(bool connected) {
        return clean_rx_ >= (connected ? 1 : EMS_BUS_MIN_CLEAN_RX);
    }

    // true once a trusted poll has connected the bus since the start
    static bool bus_was_connected() {
        return last_bus_activity_ != 0;
    }

    // noise can pass the CRC by chance, so while the bus is not connected a valid telegram is only kept when the bus
    // was connected before and the last few telegrams were all valid. Missing polls to EMS-ESP don't mean the bus is gone #3576
    static bool rx_trusted(bool connected) {
        return connected || (bus_was_connected() && clean_rx_ >= EMS_BUS_MIN_CLEAN_RX);
    }

    // a poll to our bus id was received, mask is the bus type the poll implies
    static void poll_received(uint32_t timestamp, uint8_t mask) {
        if (!poll_trusted(bus_connected())) {
            return;
        }

        if (ems_mask_ == EMS_MASK_UNSET) {
            ems_mask(mask);
        }
        last_bus_activity(timestamp);
    }

    // a telegram with a valid CRC was received
    static void rx_valid() {
        if (clean_rx_ < EMS_BUS_MIN_CLEAN_RX) {
            clean_rx_++;
        }
    }

    // a corrupt telegram was received, polls are not trusted until enough valid telegrams follow
    static void rx_error() {
        clean_rx_ = 0;
    }

    // return bus uptime in seconds
    static uint32_t bus_uptime() {
        if (!bus_uptime_start_) {
            return 0; // not yet initialized
        }

        return (now_ms() - bus_uptime_start_) / 1000;
    }

    static uint8_t tx_state() {
        return tx_state_;
    }

    static void tx_state(uint8_t tx_state) {
        tx_state_ = tx_state;
    }

    static uint8_t calculate_crc(const uint8_t * data, const uint8_t length);

  protected:
    static constexpr uint32_t EMS_BUS_TIMEOUT      = 30000; // timeout in ms before recognizing the ems bus is offline (30 seconds)
    static constexpr uint8_t  EMS_BUS_MIN_CLEAN_RX = 3;     // consecutive valid telegrams needed before a poll to our id is trusted

    static uint32_t last_bus_activity_; // timestamp of last time a valid Rx came in
    static uint8_t  clean_rx_;          // consecutive valid telegrams since the last corrupt one
    static uint32_t bus_uptime_start_;  // timestamp of first time we connected to the bus
    static bool     bus_connected_;     // start assuming the bus hasn't been connected
    static uint8_t  ems_mask_;          // unset=0xFF, buderus=0x00, junkers/ht3=0x80
    static uint8_t  ems_bus_id_;        // the EMS Bus id, which configurable and stored in settings
    static uint8_t  tx_mode_;           // local copy of the tx mode
    static uint8_t  tx_state_;          // state of the Tx line (NONE or waiting on a TX_READ or TX_WRITE)
    static bool     isEMS2_;
};

class RxService : public EMSbus {
  public:
    RxService()  = default;
    ~RxService() = default;

    void loop();
    void add(uint8_t * data, uint8_t length);
    void add_empty(const uint8_t src, const uint8_t dst, const uint16_t type_id, uint8_t offset);

    uint32_t telegram_count() const {
        return telegram_count_;
    }

    void increment_telegram_count() {
        telegram_count_++;
    }

    uint32_t telegram_error_count() const {
        return telegram_error_count_;
    }

    // returns a %
    uint8_t quality() const {
        if (telegram_error_count_ == 0) {
            return 100; // all good, 100%
        }

        uint8_t q = (telegram_error_count_ * 100 / (telegram_count_ + telegram_error_count_));
        return (q <= EMS_BUS_QUALITY_RX_THRESHOLD ? 100 : 100 - q);
    }

    struct QueuedRxTelegram {
      public:
        const uint16_t                        id_;
        const std::shared_ptr<const Telegram> telegram_;

        ~QueuedRxTelegram() = default;
        // removed && from telegram in 3.7.0-dev.43
        QueuedRxTelegram(uint16_t id, std::shared_ptr<Telegram> telegram)
            : id_(id)
            , telegram_(std::move(telegram)) {
        }
    };

    // copy under lock - UART task and loop() both mutate the queue
    std::deque<QueuedRxTelegram, AllocatorPSRAM<QueuedRxTelegram>> queue() const;

  private:
    static constexpr uint8_t  EMS_BUS_QUALITY_RX_THRESHOLD  = 5;      // % threshold before reporting quality issues
    static constexpr uint32_t EMS_BUS_QUALITY_INTERVAL      = 600000; // check the Rx quality every 10 minutes
    static constexpr uint32_t EMS_BUS_QUALITY_MIN_TELEGRAMS = 50;     // telegrams needed in an interval to judge the quality

    void check_quality();
    void check_connection();

    bool     was_connected_       = false; // bus state at the last check_connection()
    uint32_t quality_last_check_  = 0;     // uptime of the last quality check
    uint32_t quality_last_count_  = 0;     // telegram_count_ at the last quality check
    uint32_t quality_last_errors_ = 0;     // telegram_error_count_ at the last quality check
    bool     quality_poor_        = false; // true if the last quality check was above the threshold

    uint8_t  rx_telegram_id_       = 0; // queue counter
    uint32_t telegram_count_       = 0; // # Rx received
    uint32_t telegram_error_count_ = 0; // # Rx CRC errors

    std::deque<QueuedRxTelegram, AllocatorPSRAM<QueuedRxTelegram>> rx_telegrams_; // the Rx Queue
    mutable std::mutex                                             mutex_;        // guards rx_telegrams_ / rx_telegram_id_
};

class TxService : public EMSbus {
  public:
    static constexpr uint8_t TX_WRITE_FAIL    = 4; // EMS return code for fail
    static constexpr uint8_t TX_WRITE_SUCCESS = 1; // EMS return code for success

    TxService()  = default;
    ~TxService() = default;

    void     start();
    void     send();
    uint8_t  get_send_id();
    void     add(const uint8_t  operation,
                 const uint8_t  dest,
                 const uint16_t type_id,
                 const uint8_t  offset,
                 uint8_t *      message_data,
                 const uint8_t  message_length,
                 const uint16_t validateid,
                 const bool     front = false);
    void     add(const uint8_t operation, const uint8_t * data, const uint8_t length, const uint16_t validateid, const bool front = false);
    void     read_request(const uint16_t type_id, const uint8_t dest, const uint8_t offset = 0, const uint8_t length = 0, const bool readId = false);
    bool     send_raw(const char * telegram_data);
    void     send_poll() const;
    void     retry_tx(const uint8_t operation, const uint8_t * data, const uint8_t length);
    bool     is_last_tx(const uint8_t src, const uint8_t dest) const;
    void     empty_ems1_reply() const;
    uint16_t post_send_query();
    uint16_t read_next_tx(const uint8_t offset, const uint8_t length);

    uint8_t retry_count() const {
        return retry_count_;
    }

    void reset_retry_count() {
        retry_count_ = 0;
    }

    void set_post_send_query(uint16_t type_id) {
        telegram_last_post_send_query_ = type_id;
    }

    uint16_t get_post_send_query() const {
        return telegram_last_post_send_query_;
    }

    uint32_t telegram_read_count() const {
        return telegram_read_count_;
    }

    uint32_t telegram_write_count() const {
        return telegram_write_count_;
    }

    void telegram_read_count(uint32_t telegram_read_count) {
        telegram_read_count_ = telegram_read_count;
    }

    void telegram_write_count(uint32_t telegram_write_count) {
        telegram_write_count_ = telegram_write_count;
    }

    void increment_telegram_read_count() {
        telegram_read_count_++;
    }

    void increment_telegram_write_count() {
        telegram_write_count_++;
    }

    uint32_t telegram_read_fail_count() const {
        return telegram_read_fail_count_;
    }

    uint32_t telegram_write_fail_count() const {
        return telegram_write_fail_count_;
    }

    void telegram_fail_count(uint32_t telegram_fail_count) {
        telegram_read_fail_count_  = telegram_fail_count;
        telegram_write_fail_count_ = telegram_fail_count;
    }

    uint8_t read_quality() const {
        if (telegram_read_fail_count_ == 0) {
            return 100; // all good, 100%
        }

        return (100 - (uint8_t)(telegram_read_fail_count_ * 100 / (telegram_read_fail_count_ + telegram_read_count_)));
    }

    uint8_t write_quality() const {
        if (telegram_write_fail_count_ == 0) {
            return 100; // all good, 100%
        }

        return (100 - (uint8_t)(telegram_write_fail_count_ * 100 / (telegram_write_fail_count_ + telegram_write_count_)));
    }

    void increment_telegram_read_fail_count() {
        telegram_read_fail_count_++;
    }

    void increment_telegram_write_fail_count() {
        telegram_write_fail_count_++;
    }

    struct QueuedTxTelegram {
        const uint16_t                        id_;
        const std::shared_ptr<const Telegram> telegram_;
        const bool                            retry_; // true if its a retry
        const uint16_t                        validateid_;
        const bool                            priority_; // true if this jumps ahead of background reads

        ~QueuedTxTelegram() = default;
        // replaced && im std::shared_ptr<Telegram> telegram in 3.7.0-dev.43
        QueuedTxTelegram(uint16_t id, std::shared_ptr<Telegram> telegram, bool retry, uint16_t validateid, bool priority = false)
            : id_(id)
            , telegram_(std::move(telegram))
            , retry_(retry)
            , validateid_(validateid)
            , priority_(priority) {
        }
    };

    // copy under lock - UART task and the main loop / API both mutate the queue
    std::deque<QueuedTxTelegram, AllocatorPSRAM<QueuedTxTelegram>> queue() const;

    bool tx_queue_empty() const;

    static constexpr uint8_t  MAXIMUM_TX_RETRIES     = 3;
    static constexpr uint8_t  MAXIMUM_REJECT_RETRIES = 2; // a write the device refused, it may be refused for good
    static constexpr uint32_t POST_SEND_DELAY        = 2000;

    // drop a queued Tx telegram sent from another id if the master hasn't polled that id after this many polls (~3-10 seconds)
    static constexpr uint32_t MAX_POLLS_WITHOUT_MASTER = 500;

  private:
    std::deque<QueuedTxTelegram, AllocatorPSRAM<QueuedTxTelegram>> tx_telegrams_; // the Tx queue
    mutable std::mutex                                             mutex_;        // guards tx_telegrams_ / tx_telegram_id_ / delayed_send_

    uint32_t telegram_read_count_       = 0; // # Tx successful reads
    uint32_t telegram_write_count_      = 0; // # Tx successful writes
    uint32_t telegram_read_fail_count_  = 0; // # Tx unsuccessful transmits
    uint32_t telegram_write_fail_count_ = 0; // # Tx unsuccessful transmits

    std::shared_ptr<Telegram> telegram_last_;
    uint16_t                  telegram_last_post_send_query_; // which type ID to query after a successful send, to read back the values just written
    uint8_t                   retry_count_  = 0;              // count for # Tx retries
    uint64_t                  delayed_send_ = 0;              // manage delay for post send query

    uint8_t tx_telegram_id_ = 0; // queue counter

    void send_telegram(const std::shared_ptr<const Telegram> & telegram, const uint16_t id, const uint16_t validateid);
    // caller must hold mutex_
    void queue_telegram(std::shared_ptr<Telegram> telegram, const bool retry, const uint16_t validateid, const bool front);
    bool make_room(uint8_t & dropped_op); // call with mutex_ held
};

} // namespace emsesp

#endif
