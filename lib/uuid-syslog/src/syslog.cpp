/*
 * uuid-syslog - Syslog service
 * Copyright 2019  Simon Arlott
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

#include "uuid/syslog.h"
#include "../../src/core/emsesp.h"

#include <sys/time.h>

#include <algorithm>
#include <list>
#include <memory>
#include <mutex>
#include <string>

#include <uuid/common.h>
#include <uuid/log.h>
#include <uuid/utc_offset.h>

static constexpr uint64_t MESSAGE_DELAY_MS      = 10;      // between two messages
static constexpr uint64_t MESSAGE_DELAY_COLD_MS = 100;     // after a failure or a quiet period: lwIP holds few packets while it looks up the MAC address
static constexpr uint64_t QUIET_PERIOD_MS       = 60000;   // no message sent for this long is a quiet period
static constexpr uint64_t DNS_RETRY_MS          = 30000;   // a lookup blocks the main loop
static constexpr uint64_t DNS_REFRESH_MS        = 3600000; // the server may get another address

static const char __pstr__logger_name[] = "syslog";

namespace uuid {

namespace syslog {

bool SyslogService::QueuedLogMessage::time_good_ = false;

uuid::log::Level SyslogService::log_level() const {
    return uuid::log::Logger::get_log_level(this);
}

void SyslogService::remove_queued_messages(uuid::log::Level level) {
    std::lock_guard<std::mutex> lock{mutex_};
    unsigned long               offset = 0;

    for (auto it = log_messages_.begin(); it != log_messages_.end();) {
        if (it->content_->level > level) {
            offset++;
            it = log_messages_.erase(it);
        } else {
            it->id_ -= offset;
            it++;
        }
    }

    log_message_id_ -= offset;
}

void SyslogService::log_level(uuid::log::Level level) {
    if (!started_) {
        remove_queued_messages(level);
    }

    uuid::log::Logger::register_handler(this, level);
}

void SyslogService::maximum_log_messages(size_t count) {
    std::lock_guard<std::mutex> lock{mutex_};
    maximum_log_messages_ = std::max((size_t)1, count);

    while (log_messages_.size() > maximum_log_messages_) {
        log_messages_.pop_front();
    }
}

size_t SyslogService::queued() const {
    std::lock_guard<std::mutex> lock{mutex_};
    return log_messages_.size();
}

void SyslogService::destination(const char * host, uint16_t port) {
    udp_.stop(); // an open socket only sends to its own address type, IPv4 or IPv6
    host_.clear();
    port_        = port;
    last_lookup_ = 0;

    const bool has_host = host != nullptr && host[0] != '\0';
    if (!has_host || !ip_.fromString(host)) {
        ip_ = IPAddress();
        if (has_host) {
            host_ = host; // can_transmit() looks it up
            return;
        }
    }

    if (ip_ == IPAddress()) {
        started_ = false;
        remove_queued_messages(log_level());
    }
}

void SyslogService::hostname(std::string hostname) {
    if (hostname.empty() || hostname.find(' ') != std::string::npos) {
        hostname_ = '-';
    } else {
        hostname_ = std::move(hostname);
    }
}

void SyslogService::mark_interval(unsigned long interval) {
    mark_interval_ = (uint64_t)interval * 1000;
}

SyslogService::QueuedLogMessage::QueuedLogMessage(unsigned long id, std::shared_ptr<uuid::log::Message> && content)
    : id_(id)
    , content_(std::move(content)) {
    // Added for EMS-ESP
    if (time_good_ || emsesp::EMSESP::network_.network_connected()) {
        if (gettimeofday(&time_, nullptr) != 0) {
            time_.tv_sec = (time_t)-1;
        }
        if (time_.tv_sec >= 0 && time_.tv_sec < 18140 * 86400) {
            time_.tv_sec = (time_t)-1;
        }

        if (time_.tv_sec != (time_t)-1) {
            time_good_ = true;
        }
    } else {
        time_.tv_sec = (time_t)-1;
    }
}

/* Mutex already locked by caller. */
void SyslogService::add_message(std::shared_ptr<uuid::log::Message> & message) {
    if (log_messages_.size() >= maximum_log_messages_) {
        log_messages_.pop_front();
        log_message_fails_++;
    }

    log_messages_.emplace_back(log_message_id_++, std::move(message));
}

void SyslogService::operator<<(std::shared_ptr<uuid::log::Message> message) {
    std::lock_guard<std::mutex> lock{mutex_};

    add_message(message);
}

void SyslogService::loop() {
    std::unique_lock<std::mutex> lock{mutex_};

    // one message per call, the main loop has other work to do
    if (!log_messages_.empty()) {
        lock.unlock();

        if (!can_transmit()) {
            return;
        }

        lock.lock();

        if (log_messages_.empty()) {
            return;
        }

        auto message = log_messages_.front();

        lock.unlock();

        started_      = true;
        const bool ok = transmit(message);

        ::yield();

        lock.lock();

        const bool quiet = last_message_ == 0 || last_transmit_ - last_message_ > QUIET_PERIOD_MS;
        message_delay_   = (ok && !quiet) ? MESSAGE_DELAY_MS : MESSAGE_DELAY_COLD_MS;

        if (ok) {
            last_message_ = last_transmit_;
            if (!log_messages_.empty() && log_messages_.front().content_ == message.content_) {
                log_messages_.pop_front();
            }
        }
    }

    if (started_ && mark_interval_ != 0 && log_messages_.empty()) {
        if (uuid::get_uptime_ms() - last_message_ >= mark_interval_) {
            // This is generated manually because the log level may not
            // be high enough to receive INFO messages.
            auto message = std::allocate_shared<uuid::log::Message>(AllocatorPSRAM<uuid::log::Message>(),
                                                                    uuid::get_uptime_ms(),
                                                                    uuid::log::Level::INFO,
                                                                    uuid::log::Facility::SYSLOG,
                                                                    (__pstr__logger_name),
                                                                    "-- MARK --");
            add_message(message);
        }
    }
}

bool SyslogService::can_transmit() {
    const uint64_t now = uuid::get_uptime_ms();

    if (!host_.empty() && emsesp::EMSESP::network_.network_connected()) {
        const uint64_t interval = ip_ == IPAddress() ? DNS_RETRY_MS : DNS_REFRESH_MS;
        if (last_lookup_ == 0 || now - last_lookup_ >= interval) {
            IPAddress ip; // a failed lookup keeps the last known address
            if (WiFi.hostByName(host_.c_str(), ip) == 1 && ip != IPAddress()) {
                if (ip.type() != ip_.type()) {
                    udp_.stop();
                }
                ip_ = ip;
            }
            last_lookup_ = uuid::get_uptime_ms(); // after the lookup, it can take seconds
        }
    }

    return ip_ != IPAddress() && now - last_transmit_ >= message_delay_;
}

bool SyslogService::transmit(const QueuedLogMessage & message) {
    struct tm tm;
    int       offset = 0; // minutes from UTC

    tm.tm_year = 0;
    if (message.time_.tv_sec != (time_t)-1) {
        localtime_r(&message.time_.tv_sec, &tm);
        offset = uuid::syslog::utc_offset_minutes(message.time_.tv_sec);
    }

    if (udp_.beginPacket(ip_, port_) != 1) {
        last_transmit_ = uuid::get_uptime_ms();
        return false;
    }

    /*
	 * The level is constrained to 0-7 by design in RFC 5424 because higher
	 * severity values would be a different severity in another facility. The
	 * TRACE level and all other invalid values (because of the conversion to
	 * unsigned) are converted to DEBUG.
	 *
	 * RFC 5424 requires that the facility MUST be 0-23. Values here are allowed
	 * to go up to 31 because there is no obvious candidate to convert them to
	 * and because the multiplication by a factor of 256 means that (with the
	 * cast back to uint8_t) higher values just overflow into other facilities
	 * (which is easier than doing it by modulo 24). The enum doesn't allow
	 * values that are out of range of the RFC.
	 *
	 * The maximum possible priority value does not exceed the requirement that
	 * the PRI part MUST be 3-5 characters.
	 */
    udp_.printf("<%u>1 ", (uint8_t)(message.content_->facility * 8U) + std::min(7U, (unsigned int)message.content_->level));

    if (tm.tm_year != 0) {
        udp_.printf("%04u-%02u-%02uT%02u:%02u:%02u.%06lu%c%02d:%02d",
                    tm.tm_year + 1900,
                    tm.tm_mon + 1,
                    tm.tm_mday,
                    tm.tm_hour,
                    tm.tm_min,
                    tm.tm_sec,
                    (unsigned long)message.time_.tv_usec,
                    offset < 0 ? '-' : '+',
                    abs(offset) / 60,
                    abs(offset) % 60);
    } else {
        udp_.print('-');
    }

    udp_.printf(" %s %s - - - ", hostname_.c_str(), message.content_->name ? message.content_->name : "emsesp");

    char id_c_str[15];
    snprintf(id_c_str, sizeof(id_c_str), " %lu: ", message.id_);
    std::string msgstr = uuid::log::format_timestamp_ms(message.content_->uptime_ms, 3) + ' ' + uuid::log::format_level_char(message.content_->level) + id_c_str
                         + message.content_->text.c_str();
    for (uint16_t i = 0; i < msgstr.length(); i++) {
        if (msgstr.at(i) & 0x80) {
            udp_.print("\xEF\xBB\xBF");
            // udp_.print("<BOM>"); // marker for testing if BOM is created for udf-8
            break;
        }
    }
    udp_.print(msgstr.c_str());
    bool ok = (udp_.endPacket() == 1);

    last_transmit_ = uuid::get_uptime_ms();
    return ok;
}

} // namespace syslog

} // namespace uuid
