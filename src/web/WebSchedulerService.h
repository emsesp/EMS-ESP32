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

#include <esp32-psram.h>

#ifndef WebSchedulerService_h
#define WebSchedulerService_h

#define EMSESP_SCHEDULER_FILE "/config/emsespScheduler.json"
#define EMSESP_SCHEDULER_SERVICE_PATH "/rest/schedule" // GET and POST

// bit flags for the schedule items. Matches those in interface/src/app/main/SchedulerDialog.tsx
// 0-127 (0->0x7F) is day schedule
// 128 (0x80) is timer
// 129 (0x81) is on change
// 130 (0x82) is on condition
#define SCHEDULEFLAG_SCHEDULE_TIMER 0x80     // 7th bit for Timer
#define SCHEDULEFLAG_SCHEDULE_ONCHANGE 0x81  // 7th+1st bit for OnChange
#define SCHEDULEFLAG_SCHEDULE_CONDITION 0x82 // 7th+2nd bit for Condition

#define MAX_STARTUP_RETRIES 3 // retry the start-up commands x times
#define MAX_CONDITION_TRIES 6 // a failing condition command is run x times, every 10 seconds

namespace emsesp {

class ScheduleItem {
  public:
    boolean     active;             // on or off
    uint8_t     flags;              // bit flags, see SCHEDULEFLAG_* defines
    uint16_t    elapsed_min;        // total mins from 00:00
    uint16_t    months = 0;         // day schedule only: bit 0 = January .. bit 11 = December, 0 = every month
    uint8_t     mday   = 0;         // day schedule only: day of the month 1-31, 0 = every day
    stringPSRAM time;               // HH:MM
    stringPSRAM cmd_name;           // references a named Command or Profile
    bool        is_profile = false; // true = Profile, false = Command
    char        name[20];
    uint8_t     retry_cnt; // 0xFF = not run yet. Conditions count down from there on each failure, 1 = has run
};

// a condition with a {"url":...}, computed outside the check of the conditions as the web server may be slow
class UrlCheck {
  public:
    std::string expr;
    std::string result;
    bool        done = false;
};

class WebScheduler {
  public:
    std::list<ScheduleItem, AllocatorPSRAM<ScheduleItem>> scheduleItems;
    uint32_t                                              version = 0; // bumped each time the list is rebuilt

    static void              read(WebScheduler & webScheduler, JsonObject root);
    static StateUpdateResult update(JsonObject root, WebScheduler & webScheduler);
};

class WebSchedulerService : public StatefulService<WebScheduler> {
  public:
    WebSchedulerService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);

    void begin();
    void loop();
    void publish_single(const char * name, const bool state);
    void publish(const bool force = false);
    bool command_setvalue(const char * value, const int8_t id, const char * name);
    bool get_value_info(JsonObject output, const char * cmd);
    void get_value_json(JsonObject output, const ScheduleItem & scheduleItem);
    void ha_reset() {
        ha_configdone_ = false;
    }

    uint8_t count_entities();
    bool    onChange(const char * cmd);
    void    runUrlCheck(const std::string & expr); // blocks, called from the command worker task when there is one

    std::string get_metrics_prometheus();

#if defined(EMSESP_TEST)
    void load_test_data();
#endif

// make all functions public so we can test in the debug and standalone mode
#ifndef EMSESP_STANDALONE
  private:
#endif
    bool                  runScheduleCommand(const ScheduleItem & si);
    void                  runCondition(ScheduleItem & si, const std::string & match);
    void                  requestUrlCheck(const std::string & expr);
    std::vector<UrlCheck> takeUrlChecks();

    static constexpr uint32_t URL_CHECK_BUDGET_MS = 30000; // for all URLs of one condition, far below the 2 minutes of the stuck loop check

    HttpEndpoint<WebScheduler>  _httpEndpoint;
    FSPersistence<WebScheduler> _fsPersistence;
    bool                        ha_configdone_ = false;

    std::list<ScheduleItem, AllocatorPSRAM<ScheduleItem>> * scheduleItems_; // pointer to the list of schedule events
    std::vector<std::string>                                cmd_changed_;   // lower-case entity paths that changed, guarded by the lock
    std::vector<UrlCheck>                                   url_checks_;    // waiting or done, guarded by url_checks_mutex_
    std::mutex                                              url_checks_mutex_;
};

} // namespace emsesp

#endif
