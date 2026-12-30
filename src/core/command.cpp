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

#include "command.h"
#include "emsdevice.h"
#include "emsesp.h"
#include "write_limiter.h"

namespace emsesp {

uuid::log::Logger Command::logger_{F_(command), uuid::log::Facility::DAEMON};

thread_local Command::Access Command::caller_access_             = Command::Access::ALL;
thread_local const char *    Command::caller_access_reason_      = nullptr;
thread_local bool            Command::caller_is_admin_           = true;
thread_local bool            Command::caller_password_confirmed_ = true;
thread_local const char *    Command::caller_source_             = nullptr;

std::vector<Command::CmdFunction, AllocatorPSRAM<Command::CmdFunction>> Command::cmdfunctions_;
std::recursive_mutex                                                    Command::mutex_;

// takes a URI path and a json body, parses the data and calls the command
// the path is leading so if duplicate keys are in the input JSON it will be ignored
// the entry point will be either via the Web API (api/) or MQTT (<base>/)
// returns a return code and json output
uint8_t Command::process(const char * path, const bool is_admin, const JsonObject input, JsonObject output, const bool is_user, const bool password_confirmed) {
    CallerRights rights(is_admin, password_confirmed);

    // check for MQTT, if so strip the "<base>" from the path
    if (!strncmp(path, Mqtt::base().c_str(), Mqtt::base().length())) {
        path += Mqtt::base().length();
    }

    SUrlParser p; // parse URL for the path names
    p.parse(path);

    // check if it's from API
    if (p.paths().size() && ((p.paths().front() == "api"))) {
        p.paths().erase(p.paths().begin());
    } else if (!p.paths().size()) {
        return json_message(CommandRet::ERROR, "invalid path", output, path); // error
    }

    // re-calculate new path
    // if there is only a path (URL) and no body then error!
    size_t num_paths = p.paths().size();
    if (!num_paths && !input.size()) {
        return json_message(CommandRet::ERROR, "missing command in path", output);
    }

    // check for a device as first item in the path
    const char * device_s = nullptr;
    if (!num_paths) {
        // we must look for the device in the JSON body
        if (input["device"].is<const char *>()) {
            device_s = input["device"];
        }
    } else {
        // extract it from the path
        device_s = p.paths().front().c_str(); // get the device type name (boiler, thermostat, system etc)
    }

    // validate the device, make sure it exists
    uint8_t device_type = EMSdevice::device_name_2_device_type(device_s);
    if (!device_has_commands(device_type)) {
        char err[100];
        snprintf(err, sizeof(err), "unknown device %s", device_s ? device_s : "");
        LOG_WARNING("Command failed: %s", err);
        output["message"] = err;
        return CommandRet::NOT_FOUND;
    }

    // the next value on the path should be the command or entity name
    const char * command_p = nullptr;
    char         command[COMMAND_MAX_LENGTH];
    if (num_paths == 2) {
        command_p = p.paths()[1].c_str();
    } else if (num_paths == 3) {
        // concatenate the path into one string as it could be in the format 'hc/XXX'
        snprintf(command, sizeof(command), "%s/%s", p.paths()[1].c_str(), p.paths()[2].c_str());
        command_p = command;
    } else if (num_paths > 3) {
        // concatenate the path into one string as it could be in the format 'hc/XXX/attribute'
        snprintf(command, sizeof(command), "%s/%s/%s", p.paths()[1].c_str(), p.paths()[2].c_str(), p.paths()[3].c_str());
        command_p = command;
    } else {
        // take it from the JSON
        if (input["entity"].is<const char *>()) {
            command_p = input["entity"];
        } else if (input["cmd"].is<const char *>()) {
            command_p = input["cmd"];
        }
    }

    int8_t id_n = -1; // default hc
    // some commands may be prefixed with hc. dhw. or hc/ or dhw/ so extract these if they exist
    // parse_command_string returns the extracted command
    if (device_type >= EMSdevice::DeviceType::BOILER) {
        command_p = parse_command_string(command_p, id_n);
    }

    if (command_p == nullptr) {
        // handle dead endpoints like api/system or api/boiler
        // default to 'value' for all devices
        if (num_paths < (id_n > 0 ? 4 : 3)) {
            command_p = F_(values);
        } else {
            return json_message(CommandRet::NOT_FOUND, "missing or bad command", output);
        }
    }

    // if we don't have an id/hc/dhw try and get it from the JSON input. It must be a number.
    // it's allowed to have no id, and then keep the default to -1
    if (id_n == -1) {
        // a number outside its range would land on the next kind of circuit, e.g. dhw 0 on hc8. as<int>() also reads "2"
        const auto circuit = [&](const char * key, const int count, const int first_tag) {
            const int n = input[key].as<int>();
            if (n < 1 || n > count) {
                return false;
            }
            id_n = n + first_tag - DeviceValueTAG::TAG_HC1;
            return true;
        };
        bool ok = true;
        if (!input["hc"].isNull()) {
            ok = circuit("hc", 8, DeviceValueTAG::TAG_HC1);
        } else if (!input["dhw"].isNull()) {
            ok = circuit("dhw", 10, DeviceValueTAG::TAG_DHW1); // dhw1 has id 9
        } else if (input["id"].is<int>()) {
            id_n = input["id"];
        } else if (!input["ahs"].isNull()) {
            ok = circuit("ahs", 1, DeviceValueTAG::TAG_AHS1); // ahs1 has id 19
        } else if (!input["hs"].isNull()) {
            ok = circuit("hs", 16, DeviceValueTAG::TAG_HS1); // hs1 has id 20
        } else if (!input["src"].isNull()) {
            ok = circuit("src", 16, DeviceValueTAG::TAG_SRC1); // src1 has id 36
        }
        if (!ok) {
            return json_message(CommandRet::INVALID, "circuit number out of range", output);
        }
    }

    // the value must always come from the input JSON. It's allowed to be empty.
    JsonVariant data;
    if (input["data"].is<JsonVariantConst>()) {
        data = input["data"];
    } else if (input["value"].is<JsonVariantConst>()) {
        data = input["value"];
    }

    // check if data is entity like device/hc/name/value
    // unless the command is system/message, or the value just contains a '/' (e.g. a date format "mm/dd/yyyy")
    if ((strcmp(command_p, "message") != 0) && data.is<const char *>()) {
        const char * d            = data.as<const char *>();
        const char * device_end   = strchr(d, '/');
        char         device_s[20] = {'\0'};
        if (device_end != nullptr) {
            strlcpy(device_s, d, std::min<size_t>(device_end - d + 1, sizeof(device_s)));
        }
        uint8_t device_type1 = device_end ? EMSdevice::device_name_2_device_type(device_s) : static_cast<uint8_t>(EMSdevice::DeviceType::UNKNOWN);
        if (device_has_commands(device_type1)) {
            const char * data_p = device_end + 1;
            int8_t       id_d   = -1;
            if (device_type1 >= EMSdevice::DeviceType::BOILER) {
                data_p = parse_command_string(data_p, id_d);
            }

            if (data_p == nullptr) {
                return CommandRet::INVALID;
            }

            char data_s[COMMAND_MAX_LENGTH];
            strlcpy(data_s, Helpers::toLower(data_p).c_str(), sizeof(data_s) - 6); // room for "/value"
            if (strstr(data_s, "/value") == nullptr) {
                strlcat(data_s, "/value", sizeof(data_s));
            }

            if (Command::call(device_type1, data_s, "", is_admin, id_d, output, is_user) != CommandRet::OK) {
                return CommandRet::INVALID;
            }

            if (output["api_data"].is<std::string>()) {
                std::string api_data = output["api_data"];
                output.clear();
                return Command::call(device_type, command_p, api_data.c_str(), is_admin, id_n, output, is_user);
            }

            return CommandRet::INVALID;
        }
    }

    uint8_t return_code = CommandRet::OK;

    // call the command based on the type
    if (data.is<const char *>()) {
        return_code = Command::call(device_type, command_p, data.as<const char *>(), is_admin, id_n, output, is_user);
    } else if (data.is<int>()) {
        char data_str[12];
        return_code = Command::call(device_type, command_p, Helpers::itoa(data.as<int32_t>(), data_str), is_admin, id_n, output, is_user);
    } else if (data.is<float>()) {
        char data_str[32];
        return_code = Command::call(device_type, command_p, Helpers::render_value(data_str, data.as<double>(), 2), is_admin, id_n, output, is_user);
    } else if (data.is<bool>()) {
        return_code = Command::call(device_type, command_p, data.as<bool>() ? "1" : "0", is_admin, id_n, output, is_user);
    } else if (data.isNull()) {
        return_code = Command::call(device_type, command_p, "", is_admin, id_n, output, is_user); // empty, will do a query instead
    } else {
        return json_message(CommandRet::ERROR, "cannot parse command", output); // can't process
    }

    return return_code;
}

const char * Command::return_code_string(const uint8_t return_code) {
    switch (return_code) {
    case CommandRet::ERROR:
        return "Error";
    case CommandRet::OK:
        return "OK";
    case CommandRet::NOT_FOUND:
        return "Not Found";
    case CommandRet::NOT_ALLOWED:
        return "Not Authorized";
    case CommandRet::FAIL:
        return "Failed";
    case CommandRet::INVALID:
        return "Invalid";
    case CommandRet::PASSWORD_REQUIRED:
        return "Password Required";
    case CommandRet::NO_VALUE:
        return "No Value";
    case CommandRet::TOO_MANY_WRITES:
        return "Too Many Writes";
    default:
        return "Unknown";
    }
}

// takes a string like "hc1/seltemp" or "seltemp" or "dhw2.seltemp" and tries to get the id and cmd
// returns start position of the command string
const char * Command::parse_command_string(const char * command, int8_t & id) {
    if (command == nullptr) {
        return nullptr;
    }

    // remember unchanged command
    const char * cmd_org = command;
    int8_t       id_org  = id;

    char   lowerCmd[64];
    size_t len = strlen(command);
    if (len >= sizeof(lowerCmd)) {
        len = sizeof(lowerCmd) - 1; // truncate if too long (rare case)
    }

    // Convert to lowercase in place using stack buffer
    for (size_t i = 0; i < len; i++) {
        lowerCmd[i] = tolower(command[i]);
    }

    lowerCmd[len] = '\0';

    // check prefix and valid number range, also check 'id'
    if (!strncmp(lowerCmd, "hc", 2) && command[2] >= '1' && command[2] <= '8') {
        id = command[2] - '0';
        command += 3;
    } else if (!strncmp(lowerCmd, "dhw", 3) && command[3] == '1' && command[4] == '0') {
        id = DeviceValueTAG::TAG_DHW10; //18;
        command += 5;
    } else if (!strncmp(lowerCmd, "dhw", 3) && command[3] >= '1' && command[3] <= '9') {
        id = command[3] - '1' + DeviceValueTAG::TAG_DHW1; //9;
        command += 4;
    } else if (!strncmp(lowerCmd, "id", 2) && command[2] == '1' && command[3] >= '0' && command[3] <= '9') {
        id = command[3] - '0' + 10;
        command += 4;
    } else if (!strncmp(lowerCmd, "id", 2) && command[2] >= '1' && command[2] <= '9') {
        id = command[2] - '0';
        command += 3;
    } else if (!strncmp(lowerCmd, "ahs", 3) && command[3] >= '1' && command[3] <= '1') { // only ahs1 for now
        id = command[3] - '1' + DeviceValueTAG::TAG_AHS1;                                // 19;
        command += 4;
    } else if (!strncmp(lowerCmd, "hs", 2) && command[2] == '1' && command[3] >= '0' && command[3] <= '6') {
        id = command[3] - '0' + DeviceValueTAG::TAG_HS10; //29;
        command += 4;
    } else if (!strncmp(lowerCmd, "hs", 2) && command[2] >= '1' && command[2] <= '9') {
        id = command[2] - '1' + DeviceValueTAG::TAG_HS1; //20;
        command += 3;
    } else if (!strncmp(lowerCmd, "src", 3) && command[3] == '1' && command[4] >= '0' && command[4] <= '6') {
        id = command[4] - '0' + DeviceValueTAG::TAG_SRC10; //46;
        command += 5;
    } else if (!strncmp(lowerCmd, "src", 3) && command[3] >= '1' && command[3] <= '9') {
        id = command[3] - '1' + DeviceValueTAG::TAG_SRC1; //36;
        command += 4;
    } else if (!strncmp(lowerCmd, "dhw", 3)) { // no number
        id = DeviceValueTAG::TAG_DHW1;
        command += 3;
    }

    // return original if no seperator
    if (command[0] != '/' && command[0] != '.') {
        id = id_org;
        return cmd_org;
    }

    command++;

    // return null for empty command
    if (command[0] == '\0') {
        return nullptr;
    }

    return command;
}

// check if command string contains an attribute and returns it
const char * Command::get_attribute(const char * cmd) {
    if (cmd == nullptr) {
        return nullptr;
    }

    char * breakp = (char *)strchr(cmd, '/');
    if (breakp) {
        *breakp = '\0';
        return breakp + 1;
    }

    return nullptr;
}

// get the attribute in the given JSON object as a key/value pair called api_data
// or errors if the attribute is not found
bool Command::get_attribute(JsonObject output, const char * cmd, const char * attribute) {
    if (attribute == nullptr) {
        return true;
    }

    if (output[attribute].is<JsonVariantConst>()) {
        std::string data = output[attribute].as<std::string>();
        output.clear();
        output["api_data"] = data; // always as a string
        return true;
    }

    output.clear();

    // attribute isn't found
    // it could be a value command, but the value doesn't exist?
    if (strcmp(attribute, "value") == 0) {
        LOG_DEBUG("%s has no value set", cmd);
        return false; // fail
    }

    char error[100];
    snprintf(error, sizeof(error), "no attribute '%s' in %s", attribute, cmd);
    output["message"] = error;

    return false; // fail
}

// calls a command directly
uint8_t Command::call(const uint8_t device_type, const char * cmd, const char * value, const int8_t id) {
    // create a temporary buffer
    JsonDocument output_doc;
    JsonObject   output = output_doc.to<JsonObject>();

    // authenticated is always true and ID is the default value
    return call(device_type, cmd, value, true, id, output);
}

// false if the write doesn't reach the EMS bus, so isn't limited. An empty entity is a raw telegram.
// The value is normalised so that "45", "45.0" and 45, or "on", "1" and true, are the same write.
static void normalise_write(const int16_t type, const char * value, char * written, size_t written_len) {
    float f;
    bool  b;
    if (type == DeviceValueType::BOOL && Helpers::value2bool(value, b)) {
        snprintf(written, written_len, "%d", b ? 1 : 0);
    } else if (type != DeviceValueType::STRING && Helpers::value2float(value, f)) {
        snprintf(written, written_len, "%.3f", f);
    } else {
        strlcpy(written, Helpers::toLower(value).c_str(), written_len);
    }
}

static bool write_limit_key(const uint8_t device_type,
                            const uint8_t device_id,
                            const char *  cmd,
                            const int8_t  id,
                            const char *  value,
                            char *        entity,
                            size_t        entity_len,
                            char *        written,
                            size_t        written_len,
                            int16_t &     type) {
    entity[0] = '\0';
    type      = -1;
    if (device_type == EMSdevice::DeviceType::SYSTEM) {
        if (strcmp(cmd, F_(send))) {
            return false;
        }
        strlcpy(written, value, written_len);
        return true;
    } else if (device_type == EMSdevice::DeviceType::CUSTOM) {
        if (!EMSESP::webCustomEntityService.writes_to_bus(cmd)) {
            return false;
        }
    } else if (device_type >= EMSdevice::DeviceType::BOILER && device_type < EMSdevice::DeviceType::PROFILE) { // profiles and prices aren't bus writes
        type = EMSESP::cmd_value_type(device_type, device_id, cmd, id);
        if (type == DeviceValueType::CMD) {
            return false;
        }
    } else {
        return false;
    }

    const char * dname = EMSdevice::device_type_2_device_name(device_type);
    if (id >= DeviceValueTAG::TAG_HC1) {
        snprintf(entity, entity_len, "%s/%s/%s", dname, EMSdevice::tag_to_mqtt(id), cmd);
    } else {
        snprintf(entity, entity_len, "%s/%s", dname, cmd);
    }

    normalise_write(type, value, written, written_len);
    return true;
}

// false only when the entity has a value and it differs from the write, e.g. changed on the thermostat itself.
// An enum option can be written by its English or translated name or its number, the device knows them all
static bool
may_skip_repeat(const uint8_t device_type, const uint8_t device_id, const char * cmd, const int8_t id, const int16_t type, const char * value, const char * written) {
    if (type == DeviceValueType::ENUM) {
        return EMSESP::cmd_enum_is(device_type, device_id, cmd, id, value);
    }

    char attribute[COMMAND_MAX_LENGTH];
    snprintf(attribute, sizeof(attribute), "%s/value", cmd);
    JsonDocument doc;
    JsonObject   current = doc.to<JsonObject>();
    if (!EMSESP::get_device_value_info(current, attribute, id, device_type) || !current["api_data"].is<const char *>()) {
        return true;
    }
    char now[24];
    normalise_write(type, current["api_data"], now, sizeof(now));
    return !strcmp(now, written);
}

// calls a command. Takes a json object for output.
// id may be used to represent a heating circuit for example
// returns 0 if the command errored, 1 (TRUE) if ok, 2 if not found, 3 if error or 4 if not allowed
uint8_t
Command::call(const uint8_t device_type, const char * command, const char * value, const bool is_admin, const int8_t id, JsonObject output, const bool is_user) {
    if (command == nullptr) {
        return CommandRet::NOT_FOUND;
    }

    // EMS device commands walk the device and entity lists, which the main loop can change while the web task calls
    std::unique_lock<DevicesMutex> devices_lock(EMSESP::devices_mutex_, std::defer_lock);
    if (device_type >= EMSdevice::DeviceType::BOILER && device_type < EMSdevice::DeviceType::PROFILE) {
        devices_lock.lock();
    }

    char cmd[COMMAND_MAX_LENGTH];
    strlcpy(cmd, Helpers::toLower(command).c_str(), sizeof(cmd));

    auto dname = EMSdevice::device_type_2_device_name(device_type); // device name, not translated

    // check first if there is only a command being called without a value
    // it could be an endpoint like a device's entity or attribute e.g. api/boiler/nrgheat or /api/boiler/nrgheat/value
    // or a special command like 'info', 'values', 'commands', 'entities' etc
    bool single_command = (!value || !strlen(value));
    if (!single_command && !caller_may(device_type, nullptr)) {
        return access_refused(dname, cmd, output);
    }
    if (single_command) {
        if (!strcmp(cmd, F_(commands))) {
            return Command::list(device_type, output);
        }

        // for the Commands and Profiles devices, calling a named command or profile executes it (using its stored values)
        // rather than returning its definition, so skip the value-info lookup and fall through
        // to the registered command function. The list keywords above are still handled.
        bool is_named_command = (device_type == EMSdevice::DeviceType::COMMAND || device_type == EMSdevice::DeviceType::PROFILE) && strcmp(cmd, F_(info))
                                && strcmp(cmd, F_(values)) && strcmp(cmd, F_(entities)) && strcmp(cmd, F_(metrics)) && !strchr(cmd, '/')
                                && (is_admin || is_user);

        // command definitions can hold credentials (URLs, mail settings), so only admins may read them
        if (device_type == EMSdevice::DeviceType::COMMAND && !is_admin && !is_named_command && strcmp(cmd, F_(metrics))) {
            LOG_WARNING("Command failed: authentication failed");
            output["message"] = "authentication failed";
            return CommandRet::NOT_ALLOWED;
        }
        if (!is_named_command && EMSESP::get_device_value_info(output, cmd, id, device_type)) { // entity = cmd
            LOG_DEBUG("Fetched device entity/attributes for %s/%s (id=%d)", dname, cmd, id);
            return CommandRet::OK;
        }
    } else if (device_type == EMSdevice::DeviceType::SYSTEM && strchr(cmd, '/')) {
        // check service commands, if not found continue with command functions
        uint8_t return_code = EMSESP::system_.command_service(cmd, value, is_admin);
        if (return_code == CommandRet::NOT_ALLOWED) {
            LOG_WARNING("Command failed: authentication failed");
            output["message"] = "authentication failed";
            return CommandRet::NOT_ALLOWED;
        }
        if (return_code == CommandRet::OK) {
            return CommandRet::OK;
        }
    }

    uint8_t device_id = EMSESP::device_id_from_cmd(device_type, cmd, id);

    // determine flags based on id (which is the tag)
    uint8_t flag = CommandFlag::CMD_FLAG_DEFAULT;
    if (id >= DeviceValueTAG::TAG_HC1 && id <= DeviceValueTAG::TAG_HC8) {
        flag = CommandFlag::CMD_FLAG_HC;
    } else if (id >= DeviceValueTAG::TAG_DHW1 && id <= DeviceValueTAG::TAG_DHW10) {
        flag = CommandFlag::CMD_FLAG_DHW;
    } else if (id >= DeviceValueTAG::TAG_HS1 && id <= DeviceValueTAG::TAG_HS16) {
        flag = CommandFlag::CMD_FLAG_HS;
    } else if (id >= DeviceValueTAG::TAG_AHS1 && id <= DeviceValueTAG::TAG_AHS1) {
        flag = CommandFlag::CMD_FLAG_AHS;
    } else if (id >= DeviceValueTAG::TAG_SRC1 && id <= DeviceValueTAG::TAG_SRC16) {
        flag = CommandFlag::CMD_FLAG_SRC;
    }

    // see if there is a command registered for this EMS device. A command can register new commands
    // while running (e.g. system/test adds devices) and a web save rebuilds them on another task,
    // so cf is only used while holding the lock and the command runs from a copy
    std::unique_lock<std::recursive_mutex> lock(mutex_);
    auto                                   cf = find_command(device_type, device_id, cmd, flag);
    if (!cf) {
        // if we don't already have a message set, set it to invalid command
        if (output["message"].is<const char *>()) {
            LOG_WARNING("Command failed: %s", output["message"].as<const char *>());
            return CommandRet::ERROR;
        } else {
            // not an error, no test if we're fetching a value, but the value is not set
            // EMS entities, sensors, custom entities and prices can exist without a value yet. A profile or schedule has no value
            auto       attribute_s = Command::get_attribute(cmd);
            const bool may_lack    = (device_type >= EMSdevice::DeviceType::BOILER && device_type < EMSdevice::DeviceType::PROFILE)
                                     || device_type == EMSdevice::DeviceType::TEMPERATURESENSOR || device_type == EMSdevice::DeviceType::CUSTOM
                                     || device_type == EMSdevice::DeviceType::PRICE;
            if (attribute_s && may_lack) {
                if (strcmp(attribute_s, "value") == 0) {
                    return CommandRet::NO_VALUE;
                }
            }

            std::string err   = "no '" + std::string(cmd) + "' in " + dname;
            output["message"] = err;
            LOG_WARNING("Command failed: %s", err.c_str());
        }

        return CommandRet::NOT_FOUND;
    }

    // anything that isn't answered by the value lookup above runs a command
    if (!caller_may(device_type, cf->cmd_)) {
        return access_refused(dname, cmd, output);
    }
    if (caller_access_ != Access::ALL && not_for_mqtt(device_type, cf->cmd_)) {
        return access_refused(dname, cmd, output, "only allowed in the Web UI or the API");
    }

    // before calling the command, check permissions and abort if not authorized
    if (cf->has_flags(CommandFlag::ADMIN_ONLY) && !is_admin && !(is_user && cf->has_flags(CommandFlag::GUEST))) {
        LOG_WARNING("Command failed: authentication failed");
        output["message"] = "authentication failed";
        return CommandRet::NOT_ALLOWED; // command not allowed
    }

    // a factory reset or deleting the energy history from a Web UI session needs the password entered again. API keys, MQTT and the consoles don't
    if (!caller_password_confirmed_ && device_type == EMSdevice::DeviceType::SYSTEM
        && (!strcmp(cf->cmd_, F_(format)) || (!strcmp(cf->cmd_, F_(history)) && value && !strcmp(value, "reset")))) {
        output["message"] = "password required";
        return CommandRet::PASSWORD_REQUIRED;
    }

    // a non-admin may run a guest-allowed custom Command, but only with the value the admin stored
    if (device_type == EMSdevice::DeviceType::COMMAND && !single_command && !is_admin) {
        LOG_WARNING("Command failed: only admins can pass a value to a Command");
        output["message"] = "only admins can pass a value to a Command";
        return CommandRet::NOT_ALLOWED;
    }

    // call the function based on command function type
    // commands return true or false only (bool)
    uint8_t    return_code     = CommandRet::OK;
    char       reason[40]      = "";
    int16_t    min             = 0;
    uint32_t   max             = 0;
    const auto cmd_description = cf->description_;
    const auto cmd_function    = cf->cmdfunction_;
    const bool has_json_output = cf->has_json_output_;
    lock.unlock();
    if (cmd_function) {
        // JSON-output commands bypass the readonly check; for the rest, reject a write to a read-only entity
        if (!has_json_output && !single_command && EMSESP::cmd_is_readonly(device_type, device_id, cmd, id)) {
            return_code = CommandRet::INVALID; // error on readonly or invalid hc
        } else if (!has_json_output && !single_command && !EMSESP::cmd_value_in_range(device_type, device_id, cmd, id, value, min, max)) {
            return_code = CommandRet::INVALID;
            snprintf(reason, sizeof(reason), "out of range %d to %lu", min, static_cast<unsigned long>(max));
        } else {
            char         entity[64]     = "";
            char         written[24]    = "";
            int16_t      type           = -1;
            const bool   limited        = !has_json_output && !single_command
                                          && write_limit_key(device_type, device_id, cmd, id, value, entity, sizeof(entity), written, sizeof(written), type);
            const char * limited_entity = entity[0] ? entity : nullptr;
            if (limited) {
                auto &       limiter = WriteLimiter::instance();
                uint32_t     ms;
                bool         log;
                const char * by = caller_source_ ? caller_source_ : "unknown";
                const bool   skip =
                    !limiter.repeat(limited_entity, written, uuid::get_uptime()) || may_skip_repeat(device_type, device_id, cmd, id, type, value, written);
                const auto   verdict = limiter.check(limited_entity, written, uuid::get_uptime(), ms, log, skip);
                const char * name    = limited_entity ? limited_entity : "system/send";
                if (verdict == WriteLimiter::Verdict::SKIP) {
                    LOG_DEBUG("Write %s %s skipped, same value sent %lus ago (by %s)", name, value, static_cast<unsigned long>(ms / 1000), by);
                    return CommandRet::OK;
                }
                if (verdict == WriteLimiter::Verdict::REFUSE) {
                    if (log) {
                        LOG_WARNING("Too many writes to %s, refusing writes for %lus (by %s)", name, static_cast<unsigned long>((ms + 999) / 1000), by);
                    }
                    char message[100];
                    snprintf(message, sizeof(message), "too many writes to %s, try again in %lus", name, static_cast<unsigned long>((ms + 999) / 1000));
                    output.clear();
                    output["message"] = message;
                    return CommandRet::TOO_MANY_WRITES;
                }
                if (verdict == WriteLimiter::Verdict::OVER_LIMIT && log) {
                    LOG_WARNING("Too many writes to %s in the last minute (by %s)", name, by);
                }
            }

            // call the command (the output object is ignored by non-JSON commands)
            return_code = cmd_function(value, id, output) ? CommandRet::OK : CommandRet::ERROR;
            if (limited && return_code == CommandRet::OK) {
                WriteLimiter::instance().sent(limited_entity, written, uuid::get_uptime());
            }
        }
    }

    // report back. If not OK show output from error, otherwise return the error code
    if (return_code != CommandRet::OK) {
        char error[100];
        // a JSON command may say why it failed in output["message"]
        const char * own = (has_json_output && output["message"].is<const char *>()) ? output["message"].as<const char *>() : nullptr;
        const char * why = reason[0] ? reason : own ? own : return_code_string(return_code);
        if (single_command) {
            snprintf(error, sizeof(error), "Command %s failed (%s)", cmd, why);
        } else {
            snprintf(error, sizeof(error), "Command %s: %.40s failed (%s)", cmd, value, why); // a long value would cut off the reason
        }

        output.clear();
        output["message"] = error;
        LOG_WARNING("%s", error);
    } else {
        // build up the log string for reporting back
        // We send the log message as Warning so it appears in the log (debug is only enabled when compiling with DEBUG)
        std::string ro          = EMSESP::system_.readonly_mode() ? "[readonly] " : "";
        auto        description = Helpers::translated_word(cmd_description);
        char        info_s[100];
        if (strlen(description)) {
            snprintf(info_s, sizeof(info_s), "%s/%s (%s)", dname, cmd, description);
        } else {
            snprintf(info_s, sizeof(info_s), "%s/%s", dname, cmd);
        }

        char by[64] = "";
        if (caller_source_) {
            snprintf(by, sizeof(by), " (by %s)", caller_source_);
        }
        if (single_command) {
            // log as DEBUG (TRACE) regardless if compiled with EMSESP_DEBUG
            logger_.debug("%sCalled command %s%s", ro.c_str(), info_s, by);
        } else {
            if (id > 0) {
                (device_id) ? LOG_INFO(("%sCalled command %s with value %s and id %d on device 0x%02X%s"), ro.c_str(), info_s, value, id, device_id, by)
                            : LOG_INFO(("%sCalled command %s with value %s and id %d%s"), ro.c_str(), info_s, value, id, by);
            } else {
                LOG_INFO(("%sCalled command %s with value %s%s"), ro.c_str(), info_s, value, by);
            }
        }
    }

    return return_code;
}

// cmd is the command about to run, or nullptr when a value is given but the command isn't looked up yet
bool Command::caller_may(const uint8_t device_type, const char * cmd) {
    switch (caller_access_) {
    case Access::READ:
        return false;
    case Access::VALUES:
        return device_type != EMSdevice::DeviceType::SYSTEM;
    case Access::NO_ERASE:
        return !(device_type == EMSdevice::DeviceType::SYSTEM && cmd && (!strcmp(cmd, F_(format)) || !strcmp(cmd, F_(coredump))));
    default:
        return true;
    }
}

bool Command::not_for_mqtt(const uint8_t device_type, const char * cmd) {
    return (device_type == EMSdevice::DeviceType::GATEWAY && !strcmp(cmd, FL_(eebusPairing)[0]))
           || (device_type == EMSdevice::DeviceType::SYSTEM && !strcmp(cmd, F_(gatewaycert)));
}

uint8_t Command::access_refused(const char * dname, const char * cmd, JsonObject output, const char * reason) {
    if (!reason) {
        reason = caller_access_reason_ ? caller_access_reason_ : "not allowed";
    }
    LOG_WARNING("Command %s/%s refused (by %s): %s", dname, cmd, caller_source_ ? caller_source_ : "unknown", reason);
    output["message"] = reason;
    return CommandRet::NOT_ALLOWED;
}

// add a command to the list, which does not return json
void Command::add(const uint8_t device_type, const uint8_t device_id, const char * cmd, const cmd_function_p & cb, const char * const * description, uint8_t flags) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    // if the command already exists for that device type don't add it
    if (find_command(device_type, device_id, cmd, flags) != nullptr) {
        return;
    }

    // if the description is empty, it's hidden which means it will not show up in Web API or Console as an available command
    if (!description) {
        flags |= CommandFlag::HIDDEN;
    }

    cmdfunctions_.emplace_back(device_type, device_id, flags, false, cmd, cb, description); // not a json-output command
}

// add a command with no json output
// system/temperature/analog devices uses device_id 0
void Command::add(const uint8_t device_type, const char * cmd, const cmd_function_p & cb, const char * const * description, uint8_t flags) {
    add(device_type, 0, cmd, cb, description, flags);
}

// add a command to the list, which does return a json object as output
// these commands bypass the readonly check (they are actions, not entity setters)
void Command::add_json(const uint8_t device_type, const char * cmd, const cmd_function_p & cb, const char * const * description, uint8_t flags) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    // if the command already exists for that device type don't add it
    if (find_command(device_type, 0, cmd, flags) != nullptr) {
        return;
    }

    cmdfunctions_.emplace_back(device_type, 0, flags, true, cmd, cb, description); // json-output command
}

// see if a command exists for that device type
// is not case sensitive
Command::CmdFunction * Command::find_command(const uint8_t device_type, const uint8_t device_id, const char * cmd, const uint8_t flag) {
    if ((cmd == nullptr) || (strlen(cmd) == 0) || (cmdfunctions_.empty())) {
        return nullptr;
    }

    for (auto & cf : cmdfunctions_) {
        if ((cf.device_type_ == device_type) && !strcasecmp(cmd, cf.cmd_) && (!device_id || cf.device_id_ == device_id)
            && (cf.device_type_ < EMSdevice::DeviceType::BOILER || flag == CommandFlag::CMD_FLAG_DEFAULT || (flag & 0x3F) == (cf.flags_ & 0x3F))) {
            return &cf;
        }
    }

    return nullptr; // command not found, could be an attribute?
}

void Command::erase_device_commands(const uint8_t device_type) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    cmdfunctions_.erase(std::remove_if(cmdfunctions_.begin(),
                                       cmdfunctions_.end(),
                                       [device_type](const CmdFunction & cf) { return cf.device_type_ == device_type; }),
                        cmdfunctions_.end());
}

void Command::erase_command(const uint8_t device_type, const char * cmd, uint8_t flag, const uint8_t device_id) {
    if ((cmd == nullptr) || (strlen(cmd) == 0)) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(mutex_);

    auto it = cmdfunctions_.begin();
    for (auto const & cf : cmdfunctions_) {
        if ((cf.device_type_ == device_type) && !strcasecmp(cmd, cf.cmd_) && ((flag & 0x3F) == (cf.flags_ & 0x3F))
            && (device_id == 0 || cf.device_id_ == device_id)) {
            cmdfunctions_.erase(it);
            return;
        }

        it++;
    }
}

// get the tagged command
std::string Command::tagged_cmd(const std::string & cmd, const uint8_t flag) {
    switch (flag & 0x3F) {
    case CommandFlag::CMD_FLAG_HC:
        return "[hc<n>.]" + cmd;
    case CommandFlag::CMD_FLAG_DHW:
        return "dhw[n]." + cmd;
    case CommandFlag::CMD_FLAG_HS:
        return "hs<n>." + cmd;
    case CommandFlag::CMD_FLAG_AHS:
        return "ahs<n>." + cmd;
    case CommandFlag::CMD_FLAG_SRC:
        return "src<n>." + cmd;
    default:
        return cmd;
    }
}

// list all commands for a specific device, output as json
bool Command::list(const uint8_t device_type, JsonObject output) {
    // common commands
    output[F_(info)]     = Helpers::translated_word(FL_(info_cmd));
    output[F_(values)]   = Helpers::translated_word(FL_(values_cmd));
    output[F_(commands)] = Helpers::translated_word(FL_(commands_cmd));
    output[F_(entities)] = Helpers::translated_word(FL_(entities_cmd));

    if (device_type == EMSdevice::DeviceType::SYSTEM) {
        for (const char * name : System::SERVICE_COMMANDS) {
            output[name] = Helpers::translated_word(FL_(system_cmd));
        }
    }

    std::lock_guard<std::recursive_mutex> lock(mutex_);
    for (const auto & cmd : sorted_commands(device_type, false)) {
        if (cmd.second && cmd.second->description_) {
            output[cmd.first] = Helpers::translated_word(cmd.second->description_);
        }
    }

    return true;
}

// the visible commands of a device type with their tagged names, sorted by name. Call with mutex_ held
// with_service adds the system service commands, which have no CmdFunction
std::vector<std::pair<std::string, const Command::CmdFunction *>> Command::sorted_commands(const uint8_t device_type, const bool with_service) {
    std::vector<std::pair<std::string, const CmdFunction *>> cmds;
    for (const auto & cf : cmdfunctions_) {
        if ((cf.device_type_ == device_type) && !cf.has_flags(CommandFlag::HIDDEN)) {
            cmds.emplace_back(tagged_cmd(cf.cmd_, cf.flags_), &cf);
        }
    }
    if (with_service && device_type == EMSdevice::DeviceType::SYSTEM) {
        for (const char * name : System::SERVICE_COMMANDS) {
            cmds.emplace_back(name, nullptr);
        }
    }
    std::sort(cmds.begin(), cmds.end(), [](const auto & a, const auto & b) { return a.first < b.first; });
    return cmds;
}

// output list of all commands to console for a specific DeviceType
void Command::show(uuid::console::Shell & shell, uint8_t device_type, bool verbose) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    auto                                  cmds = sorted_commands(device_type, true);

    // if not in verbose mode, just print them on a single line and exit
    if (!verbose) {
        shell.printf("%s %s %s %s ", F_(entities), F_(values), F_(commands), F_(info));
        for (const auto & cmd : cmds) {
            shell.print(cmd.first);
            shell.print(" ");
        }

        shell.println();
        return;
    }

    // verbose mode
    shell.printfln("\n%s%s %s:%s", COLOR_BOLD_ON, COLOR_YELLOW, EMSdevice::device_type_2_device_name(device_type), COLOR_RESET);

    for (const auto & cmd : cmds) {
        if (!cmd.second || !cmd.second->description_) {
            continue;
        }
        const auto & cf = *cmd.second;
        uint8_t      i  = cmd.first.length();
        shell.print("  ");
        shell.print(cmd.first);
        // pad with spaces
        while (i++ < 30) {
            shell.print(' ');
        }

        shell.print(COLOR_BRIGHT_CYAN);
        if (cf.has_flags(CommandFlag::CMD_FLAG_HC)) {
            shell.print(Helpers::translated_word(FL_(tag_hcx)));
            shell.print(' ');
        } else if (cf.has_flags(CommandFlag::CMD_FLAG_DHW)) {
            shell.print(Helpers::translated_word(FL_(tag_dhwx)));
            shell.print(' ');
        } else if (cf.has_flags(CommandFlag::CMD_FLAG_AHS)) {
            shell.print(Helpers::translated_word(FL_(tag_ahsx)));
            shell.print(' ');
        } else if (cf.has_flags(CommandFlag::CMD_FLAG_HS)) {
            shell.print(Helpers::translated_word(FL_(tag_hsx)));
            shell.print(' ');
        } else if (cf.has_flags(CommandFlag::CMD_FLAG_SRC)) {
            shell.print(Helpers::translated_word(FL_(tag_srcx)));
            shell.print(' ');
        }

        shell.print(Helpers::translated_word(cf.description_));
        if (!cf.has_flags(CommandFlag::ADMIN_ONLY)) {
            shell.print(' ');
            shell.print(COLOR_BRIGHT_GREEN);
            shell.print('*');
        }

        shell.print(COLOR_RESET);
        shell.println();
    }
}

// names of the commands registered for a device type
std::vector<std::string> Command::cmd_names(const uint8_t device_type) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    std::vector<std::string>              names;
    for (const auto & cf : cmdfunctions_) {
        if (cf.device_type_ == device_type) {
            names.emplace_back(cf.cmd_);
        }
    }
    return names;
}

// see if a device_type is active and has associated commands
// returns false if the device has no commands
bool Command::device_has_commands(const uint8_t device_type) {
    if (device_type == EMSdevice::DeviceType::UNKNOWN) {
        return false;
    }

    if (device_type == EMSdevice::DeviceType::SYSTEM) {
        return true; // we always have System
    }

    if (device_type == EMSdevice::DeviceType::SCHEDULER) {
        return true;
    }

    if (device_type == EMSdevice::DeviceType::COMMAND) {
        return true;
    }

    if (device_type == EMSdevice::DeviceType::CUSTOM || device_type == EMSdevice::DeviceType::PROFILE) {
        return true;
    }

#ifndef NO_EMSESP_FEATURE_PRICE
    if (device_type == EMSdevice::DeviceType::PRICE) {
        return true;
    }
#endif

    if (device_type == EMSdevice::DeviceType::TEMPERATURESENSOR) {
        return EMSESP::sensor_enabled();
    }

    if (device_type == EMSdevice::DeviceType::ANALOGSENSOR) {
        return EMSESP::analog_enabled();
    }

    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice && (emsdevice->device_type() == device_type)) {
            return true;
        }
    }

    return false;
}

// list sensors and EMS devices
void Command::show_devices(uuid::console::Shell & shell) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    shell.printf("%s ", EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::SYSTEM));
    shell.printf("%s ", EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::CUSTOM));
    shell.printf("%s ", EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::COMMAND));
    shell.printf("%s ", EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::SCHEDULER));
    if (EMSESP::sensor_enabled()) {
        shell.printf("%s ", EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::TEMPERATURESENSOR));
    }

    if (EMSESP::analog_enabled()) {
        shell.printf("%s ", EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::ANALOGSENSOR));
    }

    for (const auto & device_class : EMSFactory::device_handlers()) {
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (emsdevice && (emsdevice->device_type() == device_class.first) && (device_has_commands(device_class.first))) {
                shell.printf("%s ", EMSdevice::device_type_2_device_name(device_class.first));
                break; // we only want to show one (not multiple of the same device types)
            }
        }
    }

    shell.println();
}

// 'show commands' : output list of all commands to console
// calls show with verbose mode set
void Command::show_all(uuid::console::Shell & shell) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    shell.printfln("Showing all available commands (%s*%s=authentication not required).", COLOR_BRIGHT_GREEN, COLOR_RESET);
    shell.println("Note, each listed device includes these additional commands:");
    shell.printf("  info \t\t\t\t%slist all values with description%s*", COLOR_BRIGHT_CYAN, COLOR_BRIGHT_GREEN);
    shell.println(COLOR_RESET);
    shell.printf("  commands \t\t\t%slist all commands %s*", COLOR_BRIGHT_CYAN, COLOR_BRIGHT_GREEN);
    shell.println(COLOR_RESET);
    shell.printf("  values \t\t\t%slist all values %s*", COLOR_BRIGHT_CYAN, COLOR_BRIGHT_GREEN);
    shell.println(COLOR_RESET);
    shell.printf("  entities \t\t\t%slist all entities %s*", COLOR_BRIGHT_CYAN, COLOR_BRIGHT_GREEN);
    shell.println(COLOR_RESET);
    shell.printf("  metrics \t\t\t%slist all prometheus metrics %s*", COLOR_BRIGHT_CYAN, COLOR_BRIGHT_GREEN);
    shell.println(COLOR_RESET);

    // show system ones first
    show(shell, EMSdevice::DeviceType::SYSTEM, true);
    show(shell, EMSdevice::DeviceType::CUSTOM, true);
    show(shell, EMSdevice::DeviceType::COMMAND, true);
    show(shell, EMSdevice::DeviceType::SCHEDULER, true);

    // then sensors
    if (EMSESP::sensor_enabled()) {
        show(shell, EMSdevice::DeviceType::TEMPERATURESENSOR, true);
    }

    if (EMSESP::analog_enabled()) {
        show(shell, EMSdevice::DeviceType::ANALOGSENSOR, true);
    }

    // now EMS devices, do this in the order of factory classes to keep a consistent order when displaying
    for (const auto & device_class : EMSFactory::device_handlers()) {
        if (Command::device_has_commands(device_class.first)) {
            show(shell, device_class.first, true);
        }
    }

    shell.println();
}

// creates a single json document with an error message
// object is optional
uint8_t Command::json_message(uint8_t error_code, const char * message, const JsonObject output, const char * object) {
    output.clear();
    if (object) {
        output["message"] = std::string(message) + " " + object;
    } else {
        output["message"] = message;
    }

    return error_code;
}

// **************************
// **** SUrlParser class ****
// **************************

bool SUrlParser::parse(const char * uri) {
    if (uri == nullptr || *uri == '\0') {
        return false;
    }

    m_folders.clear();
    std::string s;
    for (const char * c = uri;; c++) {
        if (*c == '/' || *c == '?' || *c == '\0') {
            if (!s.empty()) {
                m_folders.push_back(s);
                s.clear();
            }
            if (*c != '/') {
                break;
            }
        } else {
            s += *c;
        }
    }

    return true;
}

} // namespace emsesp
