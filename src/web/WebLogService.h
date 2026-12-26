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

#ifndef WebLogService_h
#define WebLogService_h

#define EMSESP_EVENT_SOURCE_LOG_PATH "/es/log"
#define EMSESP_LOG_SETTINGS_PATH "/rest/logSettings"
#include <esp32-psram.h>
#include <mutex>

using ::uuid::console::Shell;

namespace emsesp {

class WebLogService : public uuid::log::Handler {
  public:
    static constexpr size_t MAX_LOG_MESSAGES = 25;

    WebLogService(AsyncWebServer * server, SecurityManager * securityManager);

    void   begin();
    void   start();
    size_t num_log_messages() const;

    // errors and warnings logged since boot, only counted while the log level shows them.
    // The log buffer keeps only the last messages, so the newest error and warning are kept apart
    uint32_t num_errors() const {
        return num_errors_;
    }
    uint32_t num_warnings() const {
        return num_warnings_;
    }
    // newest error / warning since boot: its text and how long ago (seconds); only added when there was one
    void last_messages(JsonObject root) const {
        last_to_json(last_error_, root, "log_last_error");
        last_to_json(last_warning_, root, "log_last_warning");
    }
    void loop();
    void show(Shell & shell);

    virtual void operator<<(std::shared_ptr<uuid::log::Message> message);

#if defined(EMSESP_UNITY)
    AsyncEventSource & events() {
        return events_;
    }
#endif

  private:
    // on boards without PSRAM, shrink the log buffer below LOW and grow it again above HIGH (max alloc heap, in bytes).
    // The gap between them stops the limit flapping around a single threshold
    static constexpr uint32_t LOG_HEAP_LOW  = 50 * 1024; // 50 KB
    static constexpr uint32_t LOG_HEAP_HIGH = 60 * 1024; // 60 KB

    AsyncEventSource events_;

    class QueuedLogMessage {
      public:
        QueuedLogMessage(unsigned long id, uint64_t uptime, uuid::log::Level level, const char * name, std::string text);

        ~QueuedLogMessage() = default;

        unsigned long    id_; // Sequential identifier for this log message
        uint64_t         uptime_;
        uuid::log::Level level_;
        const char *     name_;
        stringPSRAM      text_;
    };

    static constexpr size_t LAST_MESSAGE_LEN = 120; // enough for the status tile and its tooltip

    // fixed buffer, no allocation: the web task reads it without the logger mutex.
    // text[LAST_MESSAGE_LEN] is never written, so the text always ends within the buffer
    struct LastMessage {
        uint64_t uptime_ms                  = 0;
        char     text[LAST_MESSAGE_LEN + 1] = {};
        bool     set                        = false;
    };

    static void last_to_json(const LastMessage & m, JsonObject root, const char * key);

    void drop_oldest();
    void transmit(const QueuedLogMessage & message);
    void getSetValues(AsyncWebServerRequest * request, JsonVariant json);

    char * messagetime(char * out, const uint64_t t, const size_t bufsize);

    // operator<< runs in whichever task logs (e.g. the UART task); the readers run in the main loop and the web task.
    // Never log while holding it: the logger calls operator<<, which takes it again
    mutable std::mutex mutex_;

    std::deque<QueuedLogMessage, AllocatorPSRAM<QueuedLogMessage>> log_messages_; // Queued log messages, in the order they were received
    size_t           maximum_log_messages_ = MAX_LOG_MESSAGES;                    // Maximum number of log messages to buffer before they are output
    size_t           limit_log_messages_   = 1;                                   // dynamic limit
    unsigned long    log_message_id_       = 0;                                   // The next identifier to use for queued log messages
    unsigned long    log_message_id_tail_  = 0;                                   // last event shown on the screen after fetch
    uint32_t         num_errors_           = 0;
    uint32_t         num_warnings_         = 0;
    LastMessage      last_error_;
    LastMessage      last_warning_;
    bool             compact_ = true;
    uuid::log::Level level_   = uuid::log::Level::INFO;

    // PSRAM-backed scratch buffer reused across every SSE log event
    stringPSRAM scratch_buf_;
};

} // namespace emsesp

#endif
