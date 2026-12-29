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

#ifndef EMSESP_STANDALONE
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#endif

#ifndef WebCommandService_h
#define WebCommandService_h

#define EMSESP_COMMANDS_FILE "/config/emsespCommands.json"
#define EMSESP_COMMANDS_SERVICE_PATH "/rest/commands" // GET and POST

#ifndef EMSESP_COMMAND_RUNNING_CORE
#define EMSESP_COMMAND_RUNNING_CORE 1
#endif
#ifndef EMSESP_COMMAND_STACKSIZE
#define EMSESP_COMMAND_STACKSIZE 10240 // a TLS price fetch left 900 of 8192 bytes, webhooks to EC certificate chains need more
#endif
#ifndef EMSESP_COMMAND_PRIORITY
#define EMSESP_COMMAND_PRIORITY 1
#endif
#ifndef EMSESP_COMMAND_QUEUE_SIZE
#define EMSESP_COMMAND_QUEUE_SIZE 10
#endif

#define MAX_COMMAND_DEPTH 3 // Commands and Profiles calling each other, each level takes stack

namespace emsesp {

class CommandItem {
  public:
    stringPSRAM cmd;
    stringPSRAM value;
    char        name[20];
    bool        guest = true; // logged-in non-admin users may run it
};

// a single unit of work handed to the command worker task
class CommandJob {
  public:
    enum class Kind : uint8_t { Command, Profile, Webhook, PriceFetch, Mail, Condition };

    Kind        kind = Kind::Command;
    std::string name;    // command/profile name, webhook URL, price region, or schedule condition
    std::string value;   // command value, webhook or mail body
    std::string headers; // webhook headers as a JSON object, empty if none
    bool        has_value = false;

    // the limits of whoever queued a Command or profile, as the worker task runs it later. A Command::Access
    uint8_t      access             = 0;
    const char * access_reason      = nullptr; // a string literal
    bool         password_confirmed = true;
    uint8_t      depth              = 0; // see WebCommandService::depth_
};

class WebCommands {
  public:
    std::list<CommandItem, AllocatorPSRAM<CommandItem>> commandItems;

    static void              read(WebCommands & webCommands, JsonObject root);
    static StateUpdateResult update(JsonObject root, WebCommands & webCommands);
};

class WebCommandService : public StatefulService<WebCommands> {
  public:
    WebCommandService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);

    void begin();
    void publish(const bool force = false);
    bool get_value_info(JsonObject output, const char * cmd);
    void get_value_json(JsonObject output, const CommandItem & commandItem);

    bool executeCommand(const char * name, const char * value = nullptr);
    bool executeCommand(const char * name, const std::string & cmd, const std::string & value, const char * kind = "command");

    bool queueCommand(const char * name, const char * value = nullptr);
    bool queueProfile(const char * name);
    bool queueWebhook(const char * url, const char * body, JsonObjectConst headers); // returns false if no worker (caller should run inline)
    bool queuePriceFetch(const char * region);                                       // returns false if no worker or the queue is full
    bool queueMail(const char * body);                                               // returns false if no worker (caller should run inline)
    bool queueCondition(const std::string & expr);                                   // returns false if no worker or the queue is full
    bool dispatchCommand(const char * name, const char * value = nullptr);

    static bool hasWorker() {
#ifndef EMSESP_STANDALONE
        return commandQueue_ != nullptr;
#else
        return false;
#endif
    }

    static bool isUrlCommand(const std::string & command);   // true if the command definition is a HTTP/URL command
    static bool valueContainsUrl(const std::string & value); // true if a value embeds a {"url":...} compute() will fetch
    static bool computesOwnValue(const std::string & cmd);   // true if the command runs the shunting-yard itself

    bool guest_allowed(const char * name);

    uint8_t count_entities();

    std::string get_metrics_prometheus();

#if defined(EMSESP_TEST)
    void load_test_data();
#endif

  private:
    static thread_local uint8_t depth_; // Commands and Profiles running inside each other, also counted through the queue

    const CommandItem * find(const char * name); // caller must hold the lock
    bool                copy_(const char * name, std::string * item_name, std::string * item_cmd, std::string * item_value, bool * guest = nullptr);

#ifndef EMSESP_STANDALONE
    static void          command_task(void * pvParameters);
    static bool          send(CommandJob * job);
    static QueueHandle_t commandQueue_;
#endif

    HttpEndpoint<WebCommands>  _httpEndpoint;
    FSPersistence<WebCommands> _fsPersistence;

    std::list<CommandItem, AllocatorPSRAM<CommandItem>> * commandItems_;
};

} // namespace emsesp

#endif
