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

#include "emsesp.h"

using ::uuid::console::Shell;

namespace emsesp {

WebLogService::WebLogService(AsyncWebServer * server, SecurityManager * securityManager)
    : events_(EMSESP_EVENT_SOURCE_LOG_PATH) {
    // there is a GET and a POST for LogSettings endpoint, in one function
    securityManager->addEndpoint(
        server,
        EMSESP_LOG_SETTINGS_PATH,
        AuthenticationPredicates::IS_AUTHENTICATED,
        [this, securityManager](AsyncWebServerRequest * request, JsonVariant json) {
            // reading is for all logged-in users, changing the settings needs admin
            if (request->method() != HTTP_GET && json.is<JsonObject>()) {
                Authentication authentication = securityManager->authenticateRequest(request);
                if (!AuthenticationPredicates::IS_ADMIN(authentication)) {
                    request->send(403);
                    return;
                }
            }
            getSetValues(request, json);
        },
        HTTP_ANY);

    events_.authorizeConnect([securityManager](AsyncWebServerRequest * request) { return securityManager->authenticateRequest(request).authenticated; });
    server->addHandler(&events_);
}

// start the log service with INFO level
void WebLogService::begin() {
    level_ = uuid::log::Level::INFO;
    uuid::log::Logger::register_handler(this, level_);
}

// apply the user settings
void WebLogService::start() {
    EMSESP::webSettingsService.read([&](WebSettings & settings) {
        // a stored value of 0 would make limit_log_messages_ 0, see the guard in operator<<
        if (settings.weblog_buffer) {
            maximum_log_messages_ = settings.weblog_buffer;
        }

        limit_log_messages_ = maximum_log_messages_;
        compact_            = settings.weblog_compact;
        level_              = (uuid::log::Level)settings.weblog_level;
    });
    uuid::log::Logger::register_handler(this, level_);
    if (level_ == uuid::log::Level::OFF) {
        std::lock_guard<std::mutex> lock(mutex_);
        log_messages_.clear();
    }
}

void WebLogService::last_to_json(const LastMessage & m, JsonObject root, const char * key) {
    if (!m.set) {
        return;
    }
    JsonObject     out = root[key].to<JsonObject>();
    const uint64_t now = uuid::get_uptime_ms();
    out["age"]         = (uint32_t)((now > m.uptime_ms ? now - m.uptime_ms : 0) / 1000);
    out["text"]        = static_cast<const char *>(m.text); // a char array would be stored as a literal: by pointer, full length
}

// drop the oldest message that is not an error, so errors stay in the buffer longer.
// Only when the buffer holds nothing but errors is the oldest error dropped. Caller holds mutex_
void WebLogService::drop_oldest() {
    for (auto it = log_messages_.begin(); it != log_messages_.end(); ++it) {
        if (it->level_ > uuid::log::Level::ERR) {
            log_messages_.erase(it);
            return;
        }
    }
    log_messages_.pop_front();
}

size_t WebLogService::num_log_messages() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return log_messages_.size();
}

WebLogService::QueuedLogMessage::QueuedLogMessage(unsigned long id, uint64_t uptime, uuid::log::Level level, const char * name, std::string text)
    : id_(id)
    , uptime_(uptime)
    , level_(level)
    , name_(name)
    , text_(text.c_str()) {
}

void WebLogService::operator<<(std::shared_ptr<uuid::log::Message> message) {
    if (message->level <= uuid::log::Level::ERR || message->level == uuid::log::Level::WARNING) {
        const bool    err  = message->level <= uuid::log::Level::ERR;
        LastMessage & last = err ? last_error_ : last_warning_;
        ++(err ? num_errors_ : num_warnings_);
        last.uptime_ms = message->uptime_ms;
        size_t len     = std::min(message->text.size(), LAST_MESSAGE_LEN);
        // don't cut a multi-byte UTF-8 character in half
        while (len > 0 && len < message->text.size() && (static_cast<uint8_t>(message->text[len]) & 0xC0) == 0x80) {
            --len;
        }
        memcpy(last.text, message->text.data(), len);
        last.text[len] = '\0';
        last.set       = true;
    }

#ifndef EMSESP_STANDALONE
    if (emsesp::EMSESP::system_.PSram()) {
        limit_log_messages_ = maximum_log_messages_;
    } else {
        uint32_t maxAlloc = ESP.getMaxAllocHeap();
        if (limit_log_messages_ > 5 && maxAlloc < LOG_HEAP_LOW) {
            --limit_log_messages_;
        } else if (limit_log_messages_ < maximum_log_messages_ && maxAlloc > LOG_HEAP_HIGH) {
            ++limit_log_messages_;
        }
    }
#endif
    std::lock_guard<std::mutex> lock(mutex_);
    // size() is unsigned, so with limit_log_messages_ == 0 this condition is always true
    // and pop_front() would run on an empty deque (undefined behaviour)
    while (!log_messages_.empty() && log_messages_.size() >= limit_log_messages_) {
        drop_oldest();
    }

    log_messages_.emplace_back(++log_message_id_, message->uptime_ms, message->level, message->name, message->text.c_str());
}

// dumps out the contents of log buffer to shell console. Printing can take a while on the serial console,
// so the lock is only held to copy the next message: the UART task logs, and mustn't wait for it
void WebLogService::show(Shell & shell) {
    size_t        count;
    unsigned long last_id;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (log_messages_.empty()) {
            return;
        }
        count   = log_messages_.size();
        last_id = log_messages_.back().id_;
    }

    shell.println();
    shell.printfln("Last %u messages:", static_cast<unsigned int>(count));
    shell.println();

    unsigned long shown = 0;
    while (shown < last_id) {
        std::unique_lock<std::mutex> lock(mutex_);
        auto it = std::find_if(log_messages_.begin(), log_messages_.end(), [shown](const QueuedLogMessage & m) { return m.id_ > shown; });
        if (it == log_messages_.end() || it->id_ > last_id) {
            break;
        }
        const QueuedLogMessage message = *it;
        lock.unlock();
        shown = message.id_;

        char time_string[26];
        shell.print(messagetime(time_string, message.uptime_, sizeof(time_string)));
        shell.printf(" %c %lu: [%s] ", uuid::log::format_level_char(message.level_), message.id_, message.name_);

        if ((message.level_ == uuid::log::Level::ERR) || (message.level_ == uuid::log::Level::WARNING)) {
            shell.print(COLOR_RED);
            shell.println(message.text_.c_str());
            shell.print(COLOR_RESET);
        } else if (message.level_ == uuid::log::Level::INFO) {
            shell.print(COLOR_YELLOW);
            shell.println(message.text_.c_str());
            shell.print(COLOR_RESET);
        } else if (message.level_ == uuid::log::Level::DEBUG) {
            shell.print(COLOR_CYAN);
            shell.println(message.text_.c_str());
            shell.print(COLOR_RESET);
        } else {
            shell.println(message.text_.c_str());
        }
    }

    shell.println();
}

void WebLogService::loop() {
    if (!events_.count() || events_.avgPacketsWaiting() >= SSE_MAX_QUEUED_MESSAGES) {
        return;
    }

    std::unique_lock<std::mutex> lock(mutex_);
    // see if we've advanced
    if (log_messages_.empty() || log_messages_.back().id_ <= log_message_id_tail_) {
        return;
    }

    // flush
    for (const auto & message : log_messages_) {
        if (message.id_ > log_message_id_tail_) {
            const QueuedLogMessage next = message;
            lock.unlock();
            transmit(next);
            return;
        }
    }
}

// convert time to real offset
char * WebLogService::messagetime(char * out, const uint64_t t, const size_t bufsize) {
    int64_t offset_ms = uuid::get_wall_offset_ms();
    if (offset_ms < 1500000000000LL) {
        strlcpy(out, uuid::log::format_timestamp_ms(t, 3).c_str(), bufsize);
    } else {
        int64_t wall_ms = offset_ms + (int64_t)t;
        time_t  t1      = (time_t)(wall_ms / 1000);
        char    timestr[25];
        tm      tm_buf;
        strftime(timestr, 25, "%FT%T", localtime_r(&t1, &tm_buf));
        snprintf(out, bufsize, "%s.%03d", timestr, (int)(wall_ms % 1000));
    }

    return out;
}

// send to web eventsource
void WebLogService::transmit(const QueuedLogMessage & message) {
    // JsonDocument is PSRAM-backed so its internal node/string pool is on PSRAM
    JsonDocument jsonDocument(PSRAM_DOC);

    JsonObject logEvent = jsonDocument.to<JsonObject>();
    char       time_string[25];

    logEvent["t"] = messagetime(time_string, message.uptime_, sizeof(time_string));
    logEvent["l"] = message.level_;
    logEvent["i"] = message.id_;
    logEvent["n"] = message.name_;
    logEvent["m"] = message.text_;

    // Reuse a PSRAM-backed scratch buffer
    const size_t len = measureJson(jsonDocument);
    if (scratch_buf_.capacity() < len + 1) {
        scratch_buf_.reserve(len + 1);
    }

    scratch_buf_.resize(len);
    serializeJson(jsonDocument, scratch_buf_.data(), len + 1);
    events_.send(scratch_buf_.c_str(), "message", message.id_);
    log_message_id_tail_ = message.id_;
}

// sets the values after a POST
void WebLogService::getSetValues(AsyncWebServerRequest * request, JsonVariant json) {
    if ((request->method() == HTTP_GET) || (!json.is<JsonObject>())) {
        // GET - return the values
        auto *     response    = new PsramAsyncJsonResponse(false);
        JsonObject root        = response->getRoot();
        root["level"]          = level_;
        root["max_messages"]   = maximum_log_messages_;
        root["compact"]        = compact_;
        root["psram"]          = (EMSESP::system_.PSram() > 0);
        root["developer_mode"] = EMSESP::system_.developer_mode();

        response->setLength();
        request->send(response);

        // reset the tail pointer so complete log is sent
        log_message_id_tail_ = 0;

        return;
    }

    // POST {"clear":true} - empty the buffer so a page reload doesn't bring old messages back
    if (json["clear"] | false) {
        std::lock_guard<std::mutex> lock(mutex_);
        log_messages_.clear();
        request->send(200);
        return;
    }

    // POST - write the settings
    level_ = json["level"];
    // keep the current size if the key is missing or 0 - a 0 would be stored and make
    // limit_log_messages_ 0 on the next boot
    const size_t max_messages = json["max_messages"] | maximum_log_messages_;
    if (max_messages) {
        maximum_log_messages_ = max_messages;
    }

    compact_ = json["compact"];

    uuid::log::Logger::register_handler(this, level_);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (level_ == uuid::log::Level::OFF) {
            log_messages_.clear();
        }

        if (limit_log_messages_ > maximum_log_messages_) {
            limit_log_messages_ = maximum_log_messages_;
            while (log_messages_.size() > limit_log_messages_) {
                drop_oldest();
            }
        }
    }

    EMSESP::webSettingsService.update([&](WebSettings & settings) {
        settings.weblog_compact = compact_;
        settings.weblog_level   = level_;
        settings.weblog_buffer  = maximum_log_messages_;
        return StateUpdateResult::CHANGED;
    });

    request->send(200); // OK
}

} // namespace emsesp
