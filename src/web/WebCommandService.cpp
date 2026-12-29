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
#include "WebCommandService.h"

#include "shuntingYard.h"
#include "emsesp_http_client.h"

namespace emsesp {

#ifndef EMSESP_STANDALONE
QueueHandle_t WebCommandService::commandQueue_ = nullptr;
#endif
thread_local uint8_t WebCommandService::depth_ = 0;

WebCommandService::WebCommandService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager)
    : _httpEndpoint(WebCommands::read, WebCommands::update, this, server, EMSESP_COMMANDS_SERVICE_PATH, securityManager, AuthenticationPredicates::IS_ADMIN)
    , _fsPersistence(WebCommands::read, WebCommands::update, this, fs, EMSESP_COMMANDS_FILE) {
}

void WebCommandService::begin() {
    _fsPersistence.readFromFS();

    EMSESP::webCommandService.read([&](WebCommands & webCommands) { commandItems_ = &webCommands.commandItems; });

    EMSESP::logger().info("Starting Commands service");
    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    snprintf(topic, sizeof(topic), "%s/#", F_(commands));
    Mqtt::subscribe(EMSdevice::DeviceType::COMMAND, topic);

#ifndef EMSESP_STANDALONE
    // when PSRAM is available, run command execution (potentially blocking, e.g. HTTP) in its own task
    // so it never stalls the main loop. Without PSRAM we execute inline (see queueCommand()).
    // The task and its stack in internal RAM are only created when the first job is sent, see send()
    if (EMSESP::system_.PSram()) {
        commandQueue_ = xQueueCreate(EMSESP_COMMAND_QUEUE_SIZE, sizeof(CommandJob *));
    }
#endif

#if defined(EMSESP_TEST)
    load_test_data();
#endif
}

// enqueue a command for the worker task. Fire-and-forget: returns true when the job was queued
// (or executed inline when no worker exists). It does NOT report the command's success/failure.
bool WebCommandService::queueCommand(const char * name, const char * value) {
#ifndef EMSESP_STANDALONE
    if (commandQueue_ != nullptr) {
        CommandJob * job = new CommandJob();

        job->kind               = CommandJob::Kind::Command;
        job->name               = name ? name : "";
        job->has_value          = (value != nullptr);
        job->value              = value ? value : "";
        job->access             = static_cast<uint8_t>(Command::caller_access());
        job->access_reason      = Command::caller_access_reason();
        job->password_confirmed = Command::caller_password_confirmed();
        job->depth              = depth_;
        if (!send(job)) {
            EMSESP::logger().warning("Command queue full, dropping '%s'", job->name.c_str());
            delete job;
            return false;
        }

        return true;
    }
#endif
    // no worker task available (no PSRAM or standalone build) - run synchronously
    return executeCommand(name, value);
}

bool WebCommandService::queueProfile(const char * name) {
#ifndef EMSESP_STANDALONE
    if (commandQueue_ != nullptr) {
        CommandJob * job = new CommandJob();

        job->kind               = CommandJob::Kind::Profile;
        job->name               = name ? name : "";
        job->has_value          = false;
        job->access             = static_cast<uint8_t>(Command::caller_access());
        job->access_reason      = Command::caller_access_reason();
        job->password_confirmed = Command::caller_password_confirmed();
        job->depth              = depth_;
        if (!send(job)) {
            EMSESP::logger().warning("Command queue full, dropping profile '%s'", job->name.c_str());
            delete job;
            return false;
        }

        return true;
    }
#endif
    return EMSESP::webProfileService.executeProfile(name);
}

bool WebCommandService::queueWebhook(const char * url, const char * body, JsonObjectConst headers) {
#ifndef EMSESP_STANDALONE
    if (commandQueue_ != nullptr) {
        CommandJob * job = new CommandJob();

        job->kind      = CommandJob::Kind::Webhook;
        job->name      = url ? url : "";
        job->value     = body ? body : "";
        job->has_value = true;
        if (headers.size()) {
            serializeJson(headers, job->headers);
        }
        if (!send(job)) {
            EMSESP::logger().warning("Command queue full, dropping webhook"); // sending it here would stall the main loop
            delete job;
        }

        return true;
    }
#endif
    return false; // no worker - caller runs HttpClient inline
}

bool WebCommandService::queueMail(const char * body) {
#if !defined(EMSESP_STANDALONE) && !defined(NO_EMSESP_FEATURE_MAIL)
    if (commandQueue_ != nullptr) {
        CommandJob * job = new CommandJob();

        job->kind  = CommandJob::Kind::Mail;
        job->value = body ? body : "";
        if (!send(job)) {
            EMSESP::logger().warning("Command queue full, dropping mail"); // sending it here would stall the main loop
            delete job;
        }

        return true;
    }
#endif
    return false;
}

bool WebCommandService::queuePriceFetch(const char * region) {
#if !defined(EMSESP_STANDALONE) && !defined(NO_EMSESP_FEATURE_PRICE)
    if (commandQueue_ != nullptr) {
        CommandJob * job = new CommandJob();

        job->kind = CommandJob::Kind::PriceFetch;
        job->name = region ? region : "";
        if (!send(job)) {
            delete job;
            return false;
        }

        return true;
    }
#else
    (void)region;
#endif
    return false;
}

bool WebCommandService::queueCondition(const std::string & expr) {
#ifndef EMSESP_STANDALONE
    if (commandQueue_ != nullptr) {
        CommandJob * job = new CommandJob();

        job->kind = CommandJob::Kind::Condition;
        job->name = expr;
        if (!send(job)) {
            delete job;
            return false;
        }

        return true;
    }
#else
    (void)expr;
#endif
    return false;
}

// true if the command definition is a HTTP/URL command (JSON with a http(s):// url),
// i.e. one that will do a blocking TCP/TLS request when executed
bool WebCommandService::isUrlCommand(const std::string & command) {
    JsonDocument doc;
    if (deserializeJson(doc, command) != DeserializationError::Ok) {
        return false;
    }

    std::string url       = doc["url"] | "";
    auto        lower_url = Helpers::toLower(url.c_str());
    return lower_url.starts_with("http://") || lower_url.starts_with("https://");
}

// true if the command runs the shunting-yard on its own argument. Those values must be passed
// through raw: a first pass strips the quotes from literal text, so the command's own pass then
// re-parses that text as an expression and chokes on characters like '!' or drops the spaces.
bool WebCommandService::computesOwnValue(const std::string & cmd) {
    return cmd == "system/message" || cmd == "system/sendmail";
}

// true if a value expression contains an embedded {"url":...} JSON snippet, which compute()
// will resolve with a blocking HTTP request
bool WebCommandService::valueContainsUrl(const std::string & value) {
    std::string text  = value;
    bool        found = false;
    each_json_block(text, [&found](JsonObject block, size_t, std::optional<std::string> &) {
        for (JsonPair p : block) {
            if (Helpers::toLower(p.key().c_str()) == "url") {
                found = true;
            }
        }
        return !found;
    });
    return found;
}

// smart dispatch: commands that will do a blocking HTTP/TLS request - either a URL command or an
// internal command whose value embeds a {url} fetch - are offloaded to the worker task so they
// can't stall the caller (main loop for MQTT, async_tcp task for the web API). Everything else
// runs synchronously, so the caller still gets the command's real success/failure.
// for queued commands the return value only means "dispatched".
bool WebCommandService::dispatchCommand(const char * name, const char * value) {
#ifndef EMSESP_STANDALONE
    if (commandQueue_ != nullptr) {
        std::string item_cmd, item_value;
        if (copy_(name, nullptr, &item_cmd, &item_value)) {
            if (isUrlCommand(item_cmd)) {
                return queueCommand(name, value);
            }

            // internal command whose value embeds a {url} fetch (e.g. system/message) - the value is
            // resolved by compute() at execution time and would block, so offload it to the worker task
            // the effective value is the override if given, else the command's stored default
            if (valueContainsUrl(value ? std::string(value) : item_value)) {
                return queueCommand(name, value);
            }
        }
    }
#endif
    return executeCommand(name, value);
}

#ifndef EMSESP_STANDALONE
// queues a job, starting the worker task with the first one. Called from the loop, async_tcp and mqtt tasks
bool WebCommandService::send(CommandJob * job) {
    static std::atomic<bool> started{false};
    if (!started.exchange(true)) {
#if defined(CONFIG_FREERTOS_UNICORE) || (EMSESP_COMMAND_RUNNING_CORE < 0)
        BaseType_t ok = xTaskCreate((TaskFunction_t)command_task, "command_task", EMSESP_COMMAND_STACKSIZE, NULL, EMSESP_COMMAND_PRIORITY, NULL);
#else
        BaseType_t ok = xTaskCreatePinnedToCore(
            (TaskFunction_t)command_task, "command_task", EMSESP_COMMAND_STACKSIZE, NULL, EMSESP_COMMAND_PRIORITY, NULL, EMSESP_COMMAND_RUNNING_CORE);
#endif
        if (ok != pdPASS) {
            started = false; // no memory for the stack, try again with the next job
            return false;
        }
    }
    return xQueueSend(commandQueue_, &job, 0) == pdPASS;
}

// worker task: blocks on the queue and executes each command/profile in turn, off the main loop
void WebCommandService::command_task(void * pvParameters) {
    CommandJob * job = nullptr;
    while (1) {
        if (xQueueReceive(commandQueue_, &job, portMAX_DELAY) == pdPASS && job != nullptr) {
            Command::CallerAccess access(static_cast<Command::Access>(job->access), job->access_reason);
            Command::CallerRights rights(true, job->password_confirmed);
            depth_ = job->depth;
            if (job->kind == CommandJob::Kind::Profile) {
                EMSESP::webProfileService.executeProfile(job->name.c_str());
#ifndef NO_EMSESP_FEATURE_MAIL
            } else if (job->kind == CommandJob::Kind::Mail) {
                System::send_alert_mail(job->value.c_str());
#endif
            } else if (job->kind == CommandJob::Kind::Condition) {
                EMSESP::webSchedulerService.runUrlCheck(job->name);
            } else if (job->kind == CommandJob::Kind::Webhook) {
                std::string  result;
                JsonDocument headers;
                if (!job->headers.empty()) {
                    deserializeJson(headers, job->headers);
                }
                int code = HttpClient::request(job->name, "POST", job->value, headers.as<JsonObjectConst>(), result);
                if (!HttpClient::is_success(code)) {
                    EMSESP::logger().warning("Alert webhook failed with http code %d", code);
                }
#ifndef NO_EMSESP_FEATURE_PRICE
            } else if (job->kind == CommandJob::Kind::PriceFetch) {
                EMSESP::webPriceService.download(job->name.c_str());
#endif
            } else {
                EMSESP::webCommandService.executeCommand(job->name.c_str(), job->has_value ? job->value.c_str() : nullptr);
            }
            delete job;
            job = nullptr;
        }
    }
}
#endif

void WebCommands::read(WebCommands & webCommands, JsonObject root) {
    JsonArray items   = root["commands"].to<JsonArray>();
    uint8_t   counter = 1;
    for (const CommandItem & ci : webCommands.commandItems) {
        JsonObject obj = items.add<JsonObject>();
        obj["id"]      = counter++;
        obj["cmd"]     = ci.cmd;
        obj["value"]   = ci.value;
        obj["name"]    = (const char *)ci.name;
        obj["guest"]   = ci.guest;
    }
}

StateUpdateResult WebCommands::update(JsonObject root, WebCommands & webCommands) {
    Command::erase_device_commands(EMSdevice::DeviceType::COMMAND);
    webCommands.commandItems.clear();

    auto items = root["commands"].as<JsonArray>();
    for (const JsonObject item : items) {
        auto ci  = CommandItem();
        ci.cmd   = item["cmd"].as<std::string>();
        ci.value = item["value"].as<std::string>();
        strlcpy(ci.name, item["name"] | "", sizeof(ci.name));
        ci.guest = item["guest"] | true; // commands saved before the flag existed stay available to guests

        webCommands.commandItems.push_back(ci);
        Command::add(
            EMSdevice::DeviceType::COMMAND,
            webCommands.commandItems.back().name,
            [name = std::string(webCommands.commandItems.back().name)](const char * value, const int8_t, JsonObject) {
                return EMSESP::webCommandService.dispatchCommand(name.c_str(), value); // value is optional
            },
            FL_(command_cmd),
            CommandFlag::ADMIN_ONLY | (ci.guest ? CommandFlag::GUEST : CommandFlag::CMD_FLAG_DEFAULT));
    }

    return StateUpdateResult::CHANGED;
}

// find a command item by name (case-insensitive)
const CommandItem * WebCommandService::find(const char * name) {
    if (name == nullptr || name[0] == '\0') {
        return nullptr;
    }

    auto lower_name = Helpers::toLower(name);
    for (const CommandItem & ci : *commandItems_) {
        if (ci.name[0] != '\0' && Helpers::toLower(ci.name) == lower_name) {
            return &ci;
        }
    }

    return nullptr;
}

// copies a command's fields while holding the lock, a web save may rebuild the list at any time
bool WebCommandService::copy_(const char * name, std::string * item_name, std::string * item_cmd, std::string * item_value, bool * guest) {
    bool found = false;
    read([&](WebCommands &) {
        const CommandItem * ci = find(name);
        if (ci == nullptr) {
            return;
        }
        found = true;
        if (item_name) {
            *item_name = ci->name;
        }
        if (item_cmd) {
            *item_cmd = ci->cmd.c_str();
        }
        if (item_value) {
            *item_value = ci->value.c_str();
        }
        if (guest) {
            *guest = ci->guest;
        }
    });
    return found;
}

bool WebCommandService::guest_allowed(const char * name) {
    bool guest = false;
    return copy_(name, nullptr, nullptr, nullptr, &guest) && guest;
}

// execute a named command - looks up by name and runs it
bool WebCommandService::executeCommand(const char * name, const char * value) {
    std::string item_name, item_cmd, item_value;
    if (!copy_(name, &item_name, &item_cmd, &item_value)) {
        EMSESP::logger().warning("Command '%s' not found", name ? name : "");
        return false;
    }

    // if there is a value use it, otherwise use the command's default value
    return executeCommand(item_name.c_str(), item_cmd, value ? std::string(value) : item_value);
}

// execute a command with explicit cmd and value strings
// handles both HTTP URLs (JSON format) and internal API commands
// kind is the log label ("command" or "profile")
bool WebCommandService::executeCommand(const char * name, const std::string & command, const std::string & data, const char * kind) {
    // one that calls itself, directly or through another, would never end
    if (depth_ >= MAX_COMMAND_DEPTH) {
        EMSESP::logger().warning("'%s' not run: Commands or Profiles call each other more than %d levels deep", name, MAX_COMMAND_DEPTH);
        return false;
    }
    struct Level {
        Level() {
            depth_++;
        }
        ~Level() {
            depth_--;
        }
    } level;

    // the command was saved by an admin, but the caller's limits still apply: what MQTT may run, and a Web UI
    // session that must enter its password again before a factory reset
    Command::CallerRights admin(true, Command::caller_password_confirmed());
    const char *          kind_s = (kind && kind[0]) ? kind : "command";
    std::string           source = std::string(kind_s) + " '" + name + "'";
    if (Command::caller_source()) {
        source += std::string(", ") + Command::caller_source();
    }
    Command::CallerSource caller(source.c_str());

    std::string cmd = Helpers::toLower(command);

    // run the value through the shunting-yard calculator so expressions like "custom/heatcnt + 1"
    // are resolved (entity references replaced by their values, then computed). Plain values pass
    // through unchanged. Applies to both URL and internal commands, like the old scheduler code
    // which computed the value before executing. Commands that compute their own argument are
    // skipped here so the value is only ever evaluated once.
    std::string computed_data = data;
    if (!data.empty() && !computesOwnValue(cmd)) {
        computed_data = compute(data);
        if (computed_data.empty()) {
            if (valueContainsUrl(data)) {
                EMSESP::logger().warning("Command '%s': cannot compute its value", name); // it may hold keys or tokens
            } else {
                EMSESP::logger().warning("Command '%s': cannot compute value '%s'. Literal text must be quoted", name, data.c_str());
            }
            return false;
        }
    }

    // handle HTTP commands (JSON with url/method/value), not lowercased: paths and tokens are case-sensitive
    JsonDocument doc;
    if (deserializeJson(doc, command) == DeserializationError::Ok) {
        std::string url = doc["url"] | "";
        auto        q   = url.find_first_of('?');
        if (q != std::string::npos) {
            auto s = url.substr(q + 1);
            auto l = s.length();
            commands(s, false);
            url.replace(q + 1, l, s);
        }

        // the cmd's embedded value only gets entity substitution (commands), the passed value is fully computed
        std::string value  = doc["value"].isNull() ? computed_data : doc["value"].as<std::string>(); // a number or object as JSON
        std::string method = doc["method"] | "GET";
        commands(value, false);
        auto lower_url = Helpers::toLower(url.c_str());
        if (lower_url.starts_with("http://") || lower_url.starts_with("https://")) {
            std::string result;
            int         httpResult = HttpClient::request(url, method, value, doc["header"].as<JsonObjectConst>(), result);
            if (!HttpClient::is_success(httpResult)) {
                EMSESP::logger().warning("Command '%s': URL command failed with http code %d", name, httpResult);
                return false;
            }
#if defined(EMSESP_DEBUG)
            EMSESP::logger().debug("Command '%s': URL '%s' successful with http code %d", name, url.c_str(), httpResult);
#endif
            return true;
        }
    }

    // handle internal API commands
    doc.clear();
    JsonObject input = doc.to<JsonObject>();
    if (!computed_data.empty()) {
        input["data"] = computed_data;
    }

    JsonDocument doc_output;
    JsonObject   output = doc_output.to<JsonObject>();

    char command_str[COMMAND_MAX_LENGTH];
    snprintf(command_str, sizeof(command_str), "/api/%s", cmd.c_str());

    uint8_t return_code = Command::process(command_str, true, input, output);
    if (return_code == CommandRet::OK) {
#if defined(EMSESP_DEBUG)
        EMSESP::logger().debug("Command '%s' (%s with data '%s') was successful", name, cmd.c_str(), data.c_str());
#endif
        if (data.empty() && output.size()) {
            Mqtt::queue_publish("response", output);
        }

        return true;
    }

    char error[100];
    if (output.size()) {
        snprintf(error, sizeof(error), "Command '%s': %s", name ? name : "", (const char *)output["message"]);
    } else {
        snprintf(error, sizeof(error), "Command '%s': %s failed with error %s", name, cmd.c_str(), Command::return_code_string(return_code));
    }

    EMSESP::logger().warning("%s", error);
    return false;
}

bool WebCommandService::get_value_info(JsonObject output, const char * cmd) {
    Lock lock(*this);
    if (commandItems_->empty()) {
        return true;
    }

    if (!strlen(cmd) || !strcmp(cmd, F_(values))) {
        for (const CommandItem & ci : *commandItems_) {
            if (ci.name[0] != '\0') {
                output[(const char *)ci.name] = ci.value.c_str();
            }
        }

        return true;
    }

    if (!strcmp(cmd, F_(info))) {
        for (const CommandItem & ci : *commandItems_) {
            if (ci.name[0] != '\0') {
                output[(const char *)ci.name] = std::string(ci.cmd + ": " + ci.value);
            }
        }

        return true;
    }

    if (!strcmp(cmd, F_(entities))) {
        for (const CommandItem & ci : *commandItems_) {
            if (ci.name[0] != '\0') {
                get_value_json(output[ci.name].to<JsonObject>(), ci);
            }
        }

        return true;
    }

    if (!strcmp(cmd, F_(metrics))) {
        std::string metrics = get_metrics_prometheus();
        if (!metrics.empty()) {
            output["api_data"] = metrics;
            return true;
        }

        return false;
    }

    // look up specific command by name
    const char * attribute_s = Command::get_attribute(cmd);
    for (const CommandItem & ci : *commandItems_) {
        if (Helpers::toLower(ci.name) == cmd) {
            get_value_json(output, ci);
            return Command::get_attribute(output, cmd, attribute_s);
        }
    }

    return false;
}

std::string WebCommandService::get_metrics_prometheus() {
    Lock        lock(*this);
    std::string result;
    result.reserve(commandItems_->size() * 100);
    for (const CommandItem & ci : *commandItems_) {
        if (ci.name[0] == '\0') {
            continue;
        }

        result += (std::string) "# HELP emsesp_cmd_" + ci.name + " " + ci.name + ", readable, writable, visible\n";
        result += (std::string) "# TYPE emsesp_cmd_" + ci.name + " gauge\n";
        result += (std::string) "emsesp_cmd_" + ci.name + " 1\n";
    }

    return result;
}

void WebCommandService::get_value_json(JsonObject output, const CommandItem & ci) {
    output["name"]      = (const char *)ci.name;
    output["fullname"]  = (const char *)ci.name;
    output["type"]      = "string";
    output["command"]   = ci.cmd;
    output["value"]     = ci.value;
    output["readable"]  = true;
    output["writeable"] = true;
    output["visible"]   = true;
}

void WebCommandService::publish(const bool force) {
    Lock lock(*this);
    if (!Mqtt::enabled() || commandItems_->empty()) {
        return;
    }

    if (force && !EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM)) {
        return;
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output = doc.to<JsonObject>();
    for (const CommandItem & ci : *commandItems_) {
        if (ci.name[0] != '\0' && !output[ci.name].is<JsonVariantConst>()) {
            output[(const char *)ci.name] = ci.value.c_str();
        }
    }

    if (!doc.isNull()) {
        char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
        snprintf(topic, sizeof(topic), "%s_data", F_(commands));
        Mqtt::queue_publish(topic, output);
    }
}

uint8_t WebCommandService::count_entities() {
    return static_cast<uint8_t>(commandItems_ ? commandItems_->size() : 0);
}

#if defined(EMSESP_TEST)
void WebCommandService::load_test_data() {
    Command::erase_device_commands(EMSdevice::DeviceType::COMMAND);
    update([&](WebCommands & webCommands) {
        webCommands.commandItems.clear();

        auto ci  = CommandItem();
        ci.cmd   = "system/fetch";
        ci.value = "10";
        strcpy(ci.name, "fetch_values");
        ci.guest = false;
        webCommands.commandItems.push_back(ci);

        ci       = CommandItem();
        ci.cmd   = "system/message";
        ci.value = "hello";
        strcpy(ci.name, "send_message");
        webCommands.commandItems.push_back(ci);

        ci       = CommandItem();
        ci.cmd   = "system/message";
        ci.value = "{\"url\":\"http://emsesp.org/versions.json\"}";
        strcpy(ci.name, "get_versions");
        webCommands.commandItems.push_back(ci);

        // manually add the commands
        for (const auto & item : webCommands.commandItems) {
            if (item.name[0] != '\0') {
                Command::add(
                    EMSdevice::DeviceType::COMMAND,
                    item.name,
                    [name = std::string(item.name)](const char * value, const int8_t, JsonObject) {
                        return EMSESP::webCommandService.dispatchCommand(name.c_str(), value);
                    },
                    FL_(command_cmd),
                    CommandFlag::ADMIN_ONLY | (item.guest ? CommandFlag::GUEST : CommandFlag::CMD_FLAG_DEFAULT));
            }
        }

        return StateUpdateResult::CHANGED;
    });
}
#endif

} // namespace emsesp
