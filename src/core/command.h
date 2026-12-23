/*
 * EMS-ESP - https://github.com/emsesp/EMS-ESP
 * Copyright 2020-2026  emsesp.org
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

#ifndef EMSESP_COMMAND_H_
#define EMSESP_COMMAND_H_

#include <map>
#include <mutex>

#include "emsesp_console.h"
#include <esp32-psram.h>

using uuid::console::Shell;

namespace emsesp {

#define COMMAND_MAX_LENGTH 50

// mqtt flags for command subscriptions
enum CommandFlag : uint8_t {
    CMD_FLAG_DEFAULT = 0,        // 0 no flags set, always subscribe to MQTT
    CMD_FLAG_HC      = (1 << 0), // 1 TAG_HC1 - TAG_HC8
    CMD_FLAG_DHW     = (1 << 1), // 2 TAG_DHW1 - TAG_DHW4
    CMD_FLAG_AHS     = (1 << 2), // 4 TAG_AHS1
    CMD_FLAG_HS      = (1 << 3), // 8 TAG_HS1 - TAG_HS16
    CMD_FLAG_SRC     = (1 << 4), // 16 TAG_SRC1 - TAG_SRC16
    GUEST            = (1 << 5), // 32 with ADMIN_ONLY, logged-in users may also call it
    HIDDEN           = (1 << 6), // 64 do not show in API or Web
    ADMIN_ONLY       = (1 << 7)  // 128 requires authentication

};

// return status after calling a Command
enum CommandRet : uint8_t {
    FAIL = 0,          // 0 or FALSE
    OK,                // 1 or TRUE
    NOT_FOUND,         // 2
    ERROR,             // 3
    NOT_ALLOWED,       // 4 - needs authentication
    INVALID,           // 5 - invalid (tag)
    NO_VALUE,          // 6 - no value
    PASSWORD_REQUIRED, // 7 - a Web UI session has to enter its password again first
    TOO_MANY_WRITES    // 8 - refused by the write limit
};

using cmd_function_p = std::function<bool(const char * data, const int8_t id, JsonObject output)>;

class Command {
  public:
    struct CmdFunction {
        uint8_t              device_type_; // DeviceType::
        uint8_t              device_id_;
        uint8_t              flags_;           // mqtt flags for command subscriptions
        bool                 has_json_output_; // true if the command writes JSON output; such commands bypass the readonly check
        const char *         cmd_;
        cmd_function_p       cmdfunction_;
        const char * const * description_;

        CmdFunction(const uint8_t          device_type,
                    const uint8_t          device_id,
                    const uint8_t          flags,
                    const bool             has_json_output,
                    const char *           cmd,
                    const cmd_function_p & cmdfunction,
                    const char * const *   description)
            : device_type_(device_type)
            , device_id_(device_id)
            , flags_(flags)
            , has_json_output_(has_json_output)
            , cmd_(cmd)
            , cmdfunction_(cmdfunction)
            , description_(description) {
        }

        inline void add_flags(uint8_t flags) {
            flags_ |= flags;
        }

        inline bool has_flags(uint8_t flags) const {
            return (flags_ & flags) == flags;
        }

        inline void remove_flags(uint8_t flags) {
            flags_ &= ~flags;
        }

        inline uint8_t flags() const {
            return flags_;
        }
    };

    static std::vector<std::string> cmd_names(const uint8_t device_type);

    // is_user: caller is logged in, which allows ADMIN_ONLY commands flagged GUEST
    static uint8_t
    call(const uint8_t device_type, const char * cmd, const char * value, const bool is_admin, const int8_t id, JsonObject output, const bool is_user = false);
    static uint8_t call(const uint8_t device_type, const char * cmd, const char * value, const int8_t id = -1);

    // with normal call back function taking a value and id
    static void add(const uint8_t          device_type,
                    const uint8_t          device_id,
                    const char *           cmd,
                    const cmd_function_p & cb,
                    const char * const *   description,
                    uint8_t                flags = CommandFlag::CMD_FLAG_DEFAULT);

    // same for system/temperature/analog devices
    static void
    add(const uint8_t device_type, const char * cmd, const cmd_function_p & cb, const char * const * description, uint8_t flags = CommandFlag::CMD_FLAG_DEFAULT);
    // command that writes a JSON object as its output; bypasses the readonly check
    static void add_json(const uint8_t          device_type,
                         const char *           cmd,
                         const cmd_function_p & cb,
                         const char * const *   description,
                         uint8_t                flags = CommandFlag::CMD_FLAG_DEFAULT);

    // release any reserved-but-unused capacity once commands have settled
    static void compact() {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        cmdfunctions_.shrink_to_fit();
    }

    static void        show_all(uuid::console::Shell & shell);
    static std::string tagged_cmd(const std::string & cmd, const uint8_t flag);

    static void erase_device_commands(const uint8_t device_type);
    // device_id 0 matches any device of that type
    static void erase_command(const uint8_t device_type, const char * cmd, uint8_t flag = CommandFlag::CMD_FLAG_DEFAULT, const uint8_t device_id = 0);
    static void show(uuid::console::Shell & shell, uint8_t device_type, bool verbose);
    static void show_devices(uuid::console::Shell & shell);
    static bool device_has_commands(const uint8_t device_type);

    static bool list(const uint8_t device_type, JsonObject output);

    // password_confirmed: false for a Web UI session that hasn't entered its password again recently
    static uint8_t
    process(const char * path, const bool is_admin, const JsonObject input, JsonObject output, const bool is_user = false, const bool password_confirmed = true);

    static const char * parse_command_string(const char * command, int8_t & id);
    static const char * get_attribute(const char * cmd);
    static bool         get_attribute(JsonObject output, const char * cmd, const char * attribute);

    static const char * return_code_string(const uint8_t return_code);

    // rights of the caller whose command runs on this task. compute() uses them so text sent by a
    // non-admin can't fetch URLs or read admin-only values. Internal callers (scheduler, MQTT) are admin
    static bool caller_is_admin() {
        return caller_is_admin_;
    }

    static bool caller_password_confirmed() {
        return caller_password_confirmed_;
    }

    static const char * caller_source() {
        return caller_source_;
    }

    // who sent the commands that run on this task, for the log. The text must outlive the object
    class CallerSource {
      public:
        explicit CallerSource(const char * source)
            : prev_(caller_source_) {
            caller_source_ = source;
        }
        ~CallerSource() {
            caller_source_ = prev_;
        }
        CallerSource(const CallerSource &)             = delete;
        CallerSource & operator=(const CallerSource &) = delete;

      private:
        const char * prev_;
    };

    class CallerRights {
      public:
        explicit CallerRights(const bool is_admin, const bool password_confirmed = true)
            : prev_(caller_is_admin_)
            , prev_password_confirmed_(caller_password_confirmed_) {
            caller_is_admin_           = is_admin;
            caller_password_confirmed_ = password_confirmed;
        }
        ~CallerRights() {
            caller_is_admin_           = prev_;
            caller_password_confirmed_ = prev_password_confirmed_;
        }
        CallerRights(const CallerRights &)             = delete;
        CallerRights & operator=(const CallerRights &) = delete;

      private:
        bool prev_;
        bool prev_password_confirmed_;
    };

    // what a caller may do on top of its rights, from most to least
    enum class Access : uint8_t {
        ALL,      // anything its rights allow
        NO_ERASE, // not the factory reset or erasing the crash dump
        VALUES,   // change values and run Commands, but no system commands
        READ      // only read values (a browser's Basic login on /api, MQTT with commands off)
    };

    // pairing with EEBUS can remove the power limit of a grid operator. The Web UI asks first, MQTT and Home Assistant can't
    static bool not_for_mqtt(const uint8_t device_type, const char * cmd);

    static Access caller_access() {
        return caller_access_;
    }

    static const char * caller_access_reason() {
        return caller_access_reason_;
    }

    // reason is the message a refused caller gets back. It must outlive the object
    class CallerAccess {
      public:
        CallerAccess(const Access access, const char * reason)
            : prev_(caller_access_)
            , prev_reason_(caller_access_reason_) {
            caller_access_        = access;
            caller_access_reason_ = reason;
        }
        ~CallerAccess() {
            caller_access_        = prev_;
            caller_access_reason_ = prev_reason_;
        }
        CallerAccess(const CallerAccess &)             = delete;
        CallerAccess & operator=(const CallerAccess &) = delete;

      private:
        Access       prev_;
        const char * prev_reason_;
    };

  private:
    static uuid::log::Logger logger_;

    static thread_local Access       caller_access_;
    static thread_local const char * caller_access_reason_;
    static thread_local bool         caller_is_admin_;
    static thread_local bool         caller_password_confirmed_;
    static thread_local const char * caller_source_;

    static std::vector<CmdFunction, AllocatorPSRAM<CmdFunction>> cmdfunctions_; // the list of commands
    // guards cmdfunctions_: saving a Web UI page re-registers its commands on the web task while
    // the main loop and the command worker look commands up. Never held while a command runs
    static std::recursive_mutex mutex_;

    static CmdFunction * find_command(const uint8_t device_type, const uint8_t device_id, const char * cmd, const uint8_t flag);         // caller holds mutex_
    static std::vector<std::pair<std::string, const CmdFunction *>> sorted_commands(const uint8_t device_type, const bool with_service); // caller holds mutex_

    static uint8_t json_message(uint8_t error_code, const char * message, JsonObject output, const char * object = nullptr);
    static bool    caller_may(const uint8_t device_type, const char * cmd);
    static uint8_t access_refused(const char * dname, const char * cmd, JsonObject output, const char * reason = nullptr);
};

// splits the path of a URL into its folders, the query string is ignored
class SUrlParser {
  private:
    std::vector<std::string> m_folders;

  public:
    bool parse(const char * url);

    std::vector<std::string> & paths() {
        return m_folders;
    };
};

} // namespace emsesp

#endif
