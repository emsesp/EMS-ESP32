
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

#include "emsesp_console.h"
#include "console_stream.h"
#include "emsesp.h"
#include "password_hash.h"
#include "login_limiter.h"

#ifndef EMSESP_STANDALONE
#endif

#if defined(EMSESP_TEST)
#include "../test/test.h"
#endif

using ::uuid::console::Commands;
using ::uuid::console::Shell;
using LogLevel    = ::uuid::log::Level;
using LogFacility = ::uuid::log::Facility;

namespace emsesp {

static constexpr unsigned long INVALID_PASSWORD_DELAY_MS = 3000;
static constexpr unsigned long LOGIN_TIMEOUT_S           = 60; // telnet, time to enter the login

static inline EMSESPShell & to_shell(Shell & shell) {
    return static_cast<EMSESPShell &>(shell);
}

#define NO_ARGUMENTS                                                                                                                                           \
    std::vector<std::string> {                                                                                                                                 \
    }

// add static functions here....

static void console_log_level(Shell & shell, const std::vector<std::string> & arguments) {
    if (!arguments.empty()) {
        uuid::log::Level level;

        if (uuid::log::parse_level_lowercase(arguments[0], level)) {
            shell.log_level(level);
        } else {
            shell.printfln(F_(invalid_log_level));
            return;
        }
    }

    shell.printfln(F_(log_level_fmt), uuid::log::format_level_uppercase(shell.log_level()));
}

static std::vector<std::string> log_level_autocomplete(Shell & shell, const std::vector<std::string> & current_arguments, const std::string & next_argument) {
    return uuid::log::levels_lowercase();
}

static void setup_commands(std::shared_ptr<Commands> const & commands) {
    // exit, help, log
    commands->add_command(ShellContext::MAIN, CommandFlags::USER, {F_(exit)}, EMSESPShell::main_exit_function);
    commands->add_command(ShellContext::MAIN, CommandFlags::USER, {F_(help)}, EMSESPShell::main_help_function);
    commands->add_command(ShellContext::MAIN, CommandFlags::USER, {F_(log)}, {F_(log_level_optional)}, console_log_level, log_level_autocomplete);

    //
    // Show commands
    //
    commands->add_command(
        ShellContext::MAIN,
        CommandFlags::USER,
        {F_(show)},
        {F_(show_commands)},
        [](Shell & shell, const std::vector<std::string> & arguments) {
            if (arguments.empty()) {
                EMSESP::system_.show_system(shell);
                return;
            }

            auto const & command = arguments.front();
            if (command == F_(commands)) {
                Command::show_all(shell);
            } else if (command == F_(system)) {
                EMSESP::system_.show_system(shell);
            } else if (command == F_(users)) {
                EMSESP::system_.show_users(shell);
            } else if (command == F_(devices)) {
                EMSESP::show_devices(shell);
            } else if (command == F_(log)) {
                EMSESP::webLogService.show(shell);
            } else if (command == F_(ems)) {
                EMSESP::show_ems(shell);
            } else if (command == F_(values)) {
                EMSESP::show_device_values(shell);
                EMSESP::show_sensor_values(shell);
            } else if (command == F_(mqtt)) {
                Mqtt::show_mqtt(shell);
            } else {
                shell.printfln("Unknown show command");
            }
        },
        [](Shell const &, const std::vector<std::string> &, const std::string &) -> std::vector<std::string> {
            return std::vector<std::string>{"system", "users", "devices", "log", "ems", "values", "mqtt", "commands"};
        });

    //
    // System commands
    //
#if defined(EMSESP_TEST)
    // create commands test
    commands->add_command(ShellContext::MAIN,
                          CommandFlags::USER,
                          {"test"},
                          string_vector{F_(name_optional), F_(data_optional), F_(id_optional)},
                          [=](Shell & shell, const std::vector<std::string> & arguments) {
                              if (arguments.empty()) {
                                  Test::run_test(shell, "default");
                              } else if (arguments.size() == 1) {
                                  Test::run_test(shell, arguments.front());
                              } else if (arguments.size() == 2) {
                                  Test::run_test(shell, arguments[0].c_str(), arguments[1].c_str());
                              } else {
                                  Test::run_test(shell, arguments[0].c_str(), arguments[1].c_str(), arguments[2].c_str());
                              }
                          });
    commands->add_command(ShellContext::MAIN, CommandFlags::USER, {"t"}, [=](Shell & shell, const std::vector<std::string> & arguments) {
        Test::run_test(shell, "default");
    });
#endif

    // serial console only (LOCAL); telnet and the web log console hide it from help and get "Command not found"
    commands->add_command(ShellContext::MAIN, CommandFlags::LOCAL, {F_(su)}, [=](Shell & shell, const std::vector<std::string> & arguments) {
        if (shell.has_flags(CommandFlags::ADMIN)) {
            return;
        }
#if defined(EMSESP_DEBUG)
        shell.logger().log(LogLevel::NOTICE, LogFacility::AUTH, F("Admin session opened on console %s"), to_shell(shell).console_name().c_str());
        shell.add_flags(CommandFlags::ADMIN);
#else
        // asks for a Web UI admin user, the same login as telnet
        shell.enter_text("Username: ", [](Shell & shell, bool completed, const std::string & username) {
            if (!completed) {
                return;
            }
            shell.enter_password(F_(password_prompt), [username](Shell & shell, bool completed, const std::string & password) {
                if (!completed) {
                    return;
                }
                auto &                         self   = static_cast<EMSESPShell &>(shell);
                const EMSESPShell::LoginResult result = self.login(username, password);
                if (result == EMSESPShell::LoginResult::LOCKED) {
                    shell.println("su: too many failed attempts, try again later");
                } else if (result == EMSESPShell::LoginResult::FAILED) {
                    shell.delay_until(uuid::get_uptime_ms() + INVALID_PASSWORD_DELAY_MS,
                                      [](Shell & shell) { shell.println("su: incorrect username or password"); });
                } else if (!shell.has_flags(CommandFlags::ADMIN)) {
                    shell.println("su: this user is not an admin");
                }
            });
        });
#endif
    });

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          {F_(restart)},
                          {F_(partitionname_optional)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              // restart from the main loop, as restarting flushes the shells we are running in
                              if (arguments.empty()) {
                                  EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
                              } else if (!EMSESP::system_.set_partition(arguments.front().c_str())) {
                                  shell.printfln("Can't restart from partition %s", arguments.front().c_str());
                              }
                          });

    commands->add_command(ShellContext::MAIN, CommandFlags::ADMIN, string_vector{F_(wifi), F_(reconnect)}, [](Shell &, const std::vector<std::string> &) {
        EMSESP::network_.schedule_reconnect();
    });

    //
    // SET commands
    //
    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          string_vector{F_(set), F_(admin), F_(password)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              shell.enter_password(F_(new_password_prompt1), [](Shell & shell, bool completed, const std::string & password1) {
                                  if (completed) {
                                      shell.enter_password(F_(new_password_prompt2), [password1](Shell & shell, bool completed, const std::string & password2) {
                                          if (completed) {
                                              if (password1 == password2) {
#ifndef EMSESP_STANDALONE
                                                  EMSESP::esp32React.getSecuritySettingsService()->update([&](SecuritySettings & securitySettings) {
                                                      // find the username 'admin' and update its password
                                                      for (auto & user : securitySettings.users) {
                                                          if (user.username == "admin") {
                                                              user.password = PasswordHash::hash(password2.c_str()).c_str();
                                                              user.ver++; // signs the admin out everywhere
                                                              return StateUpdateResult::CHANGED;
                                                          }
                                                      }

                                                      // otherwise add a new admin user
                                                      securitySettings.users.emplace_back(F_(admin), PasswordHash::hash(password2.c_str()), true);
                                                      return StateUpdateResult::CHANGED;
                                                  });
#endif
                                                  shell.println("Admin user's password updated.");
                                              } else {
                                                  shell.println("Passwords do not match");
                                              }
                                          }
                                      });
                                  }
                              });
                          });

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          string_vector{F_(set), F_(wifi), F_(password)},
                          [](Shell & shell, const std::vector<std::string> &) {
                              shell.enter_password(F_(new_password_prompt1), [](Shell & shell, bool completed, const std::string & password1) {
                                  if (completed) {
                                      shell.enter_password(F_(new_password_prompt2), [password1](Shell & shell, bool completed, const std::string & password2) {
                                          if (completed) {
                                              if (password1 == password2) {
                                                  EMSESP::esp32React.getNetworkSettingsService()->update([&](NetworkSettings & networkSettings) {
                                                      networkSettings.password = password2.c_str();
                                                      return StateUpdateResult::CHANGED;
                                                  });
                                                  shell.println("WiFi password updated. Reconnecting...");
                                                  EMSESP::network_.schedule_reconnect();
                                              } else {
                                                  shell.println("Passwords do not match");
                                              }
                                          }
                                      });
                                  }
                              });
                          });

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          string_vector{F_(set), F_(hostname)},
                          {F_(name_mandatory)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              shell.println("The network connection will be reset...");
                              EMSESP::esp32React.getNetworkSettingsService()->update([&](NetworkSettings & networkSettings) {
                                  networkSettings.hostname = arguments.front().c_str();
                                  return StateUpdateResult::CHANGED;
                              });
                              EMSESP::system_.hostname(arguments.front()); // the reconnect takes the name from here
                              EMSESP::network_.schedule_reconnect();
                          });

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          string_vector{F_(set), F_(wifi), F_(ssid)},
                          {F_(name_mandatory)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              shell.println("The network connection will be reset...");
                              EMSESP::esp32React.getNetworkSettingsService()->update([&](NetworkSettings & networkSettings) {
                                  networkSettings.ssid = arguments.front().c_str();
                                  return StateUpdateResult::CHANGED;
                              });
                              EMSESP::network_.schedule_reconnect();
                          });

    // serial console only and without su: a certificate is only accepted when it's signed for this gateway. The web installer
    // reads the answer, so keep docs/Gateway-Certificate.md up to date
    if (EMSESP::system_.gateway_status()[0]) {
        commands->add_command(ShellContext::MAIN,
                              CommandFlags::LOCAL,
                              string_vector{F_(set), F_(gatewaycert)},
                              {F_(certificate_mandatory)},
                              [](Shell & shell, const std::vector<std::string> & arguments) {
                                  JsonDocument doc;
                                  JsonObject   output = doc.to<JsonObject>();
                                  if (System::command_gatewaycert(arguments.front().c_str(), -1, output)) {
                                      shell.printfln(" Gateway: %s %s", EMSESP::system_.gateway_status(), EMSESP::system_.gateway_model());
                                  } else {
                                      shell.printfln("Certificate refused: %s", output["message"].as<const char *>());
                                  }
                              });
    }

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          string_vector{F_(set), F_(board_profile)},
                          {F_(name_mandatory)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              std::vector<int8_t> data;
                              std::string         board_profile = Helpers::toUpper(arguments.front());
                              if (!EMSESP::system_.load_board_profile(data, board_profile, false)) {
                                  shell.println("Invalid board profile (S32, E32, E32V2, E32V2_2, MH-ET, NODEMCU, LOLIN, OLIMEX, OLIMEXPOE, OLIMEXPOEW, "
                                                "C3MINI, S2MINI, S3MINI, S32S3)");
                                  return;
                              }

                              // the GPIOs of the profile are set when the settings are loaded after the restart
                              EMSESP::webSettingsService.update([&](WebSettings & settings) {
                                  settings.board_profile = board_profile.c_str();
                                  return StateUpdateResult::CHANGED;
                              });
                              shell.printfln("Set board profile to %s. Restarting...", board_profile.c_str());
                              EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
                          });

    commands->add_command(
        ShellContext::MAIN,
        CommandFlags::ADMIN,
        string_vector{F_(set), F_(bus_id)},
        {F_(deviceid_mandatory)},
        [](Shell & shell, const std::vector<std::string> & arguments) {
            uint8_t device_id = Helpers::hextoint(arguments.front().c_str());
            if (System::valid_bus_id(device_id)) {
                EMSESP::webSettingsService.update([&](WebSettings & settings) {
                    settings.ems_bus_id = device_id;
                    shell.printfln(F_(bus_id_fmt), settings.ems_bus_id);
                    EMSESP::system_.store_settings(settings);
                    WebSettings::add_flags(WebSettings::ChangeFlags::UART); // Tx takes the bus ID when the UART starts
                    return StateUpdateResult::CHANGED;
                });
            } else {
                shell.println("Must be 0A, 0B, 0D, 0E, 0F or 49-4D");
            }
        },
        [](Shell & shell, const std::vector<std::string> & current_arguments, const std::string & next_argument) -> std::vector<std::string> {
            return std::vector<std::string>{"0A", "0B", "0D", "0E", "0F", "49", "4A", "4B", "4C", "4D"};
        });

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          string_vector{F_(set), F_(tx_mode)},
                          {F_(n_mandatory)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              int tx_mode;
                              if (!Helpers::value2number(arguments[0].c_str(), tx_mode, EMS_TXMODE_OFF, EMS_TXMODE_AUTO)) {
                                  shell.println("Invalid Tx mode, use 0 to 5");
                                  return;
                              }
                              // save the tx_mode
                              EMSESP::webSettingsService.update([&](WebSettings & settings) {
                                  settings.tx_mode = tx_mode;
                                  shell.printfln(F_(tx_mode_fmt), settings.tx_mode);
                                  EMSESP::system_.store_settings(settings); // uart_init() reads the copy in System
                                  WebSettings::add_flags(WebSettings::ChangeFlags::UART);
                                  return StateUpdateResult::CHANGED;
                              });
                          });

    //
    // EMS device commands
    //

    commands->add_command(ShellContext::MAIN, CommandFlags::ADMIN, {F_(scan)}, [](Shell &, const std::vector<std::string> &) { EMSESP::scan_devices(); });

    // read <deviceID> <type ID> [offset] [length]
    commands->add_command(ShellContext::MAIN,
                          CommandFlags::ADMIN,
                          {F_(read)},
                          string_vector{F_(deviceid_mandatory), F_(typeid_mandatory), F_(offset_optional), F_(length_optional)},
                          [=](Shell & shell, const std::vector<std::string> & arguments) {
                              // loop through arguments and add to data as text, separated by a space
                              std::string data;
                              for (const auto & arg : arguments) {
                                  if (!data.empty()) {
                                      data += " ";
                                  }

                                  data += arg;
                              }

                              if (!System::readCommand(data.c_str())) {
                                  shell.printfln("Invalid deviceID");
                                  return;
                              }
                          });

    commands->add_command(ShellContext::MAIN,
                          CommandFlags::USER,
                          {F_(watch)},
                          string_vector{F_(watch_format_optional), F_(watchid_optional)},
                          [](Shell & shell, const std::vector<std::string> & arguments) {
                              uint16_t watch_id = WATCH_ID_NONE;

                              // only use english commands, not the translations
                              if (!arguments.empty()) {
                                  // get raw/pretty
                                  if (arguments[0] == F_(raw)) {
                                      EMSESP::watch(EMSESP::WATCH_RAW); // raw
                                  } else if (arguments[0] == (FL_(on)[0])) {
                                      EMSESP::watch(EMSESP::WATCH_ON); // on
                                  } else if (arguments[0] == (FL_(off)[0])) {
                                      EMSESP::watch(EMSESP::WATCH_OFF); // off
                                  } else if (arguments[0] == (FL_(unknown)[0])) {
                                      EMSESP::watch(EMSESP::WATCH_UNKNOWN); // unknown
                                      watch_id = WATCH_ID_NONE;
                                  } else {
                                      watch_id = Helpers::hextoint(arguments[0].c_str());
                                      if (watch_id > 0 && ((EMSESP::watch() == EMSESP::WATCH_OFF) || (EMSESP::watch() == EMSESP::WATCH_UNKNOWN))) {
                                          EMSESP::watch(EMSESP::WATCH_ON); // on
                                      } else if (watch_id == 0) {
                                          EMSESP::watch(EMSESP::WATCH_OFF); // off
                                          return;
                                      }
                                  }

                                  if (arguments.size() == 2) {
                                      // get the watch_id if its set
                                      watch_id = Helpers::hextoint(arguments[1].c_str());
                                  }

                                  EMSESP::watch_id(watch_id);
                              } else {
                                  shell.printfln("Invalid: use watch raw|on|off|unknown|id [id]");
                                  return;
                              }

                              uint8_t watch = EMSESP::watch();
                              if (watch == EMSESP::WATCH_OFF) {
                                  shell.printfln("Watching telegrams is off");
                                  return;
                              }

                              // if logging is off, the watch won't show anything, show force it back to NOTICE
                              if (shell.log_level() < Level::NOTICE) {
                                  shell.log_level(Level::NOTICE);
                                  shell.printfln("Setting log level to Notice");
                              }

                              if (watch == EMSESP::WATCH_ON) {
                                  shell.printfln("Watching incoming telegrams, displayed in decoded format");
                              } else if (watch == EMSESP::WATCH_RAW) {
                                  shell.printfln("Watching incoming telegrams, displayed as raw bytes"); // WATCH_RAW
                              } else {
                                  shell.printfln("Watching unknown telegrams"); // WATCH_UNKNOWN
                              }

                              watch_id = EMSESP::watch_id();
                              if (watch_id > 0x80) {
                                  shell.printfln("Filtering only telegrams that match a telegram type of 0x%02X", watch_id);
                              } else if (watch_id != WATCH_ID_NONE) {
                                  shell.printfln("Filtering only telegrams that match a deviceID or telegram type of 0x%02X", watch_id);
                              }
                          });

    commands->add_command(
        ShellContext::MAIN,
        CommandFlags::ADMIN,
        {F_(call)},
        string_vector{F_(device_type_optional), F_(cmd_optional), F_(data_optional), F_(id_optional)},
        [&](Shell & shell, const std::vector<std::string> & arguments) {
            if (arguments.empty()) {
                Command::show_all(shell); // list options
                return;
            }

            // validate the device_type
            uint8_t device_type = EMSdevice::device_name_2_device_type(arguments[0].c_str());
            if (!Command::device_has_commands(device_type)) {
                shell.print("Invalid device. Available devices are: ");
                Command::show_devices(shell);
                return;
            }

            // validate that a command is present
            if (arguments.size() < 2) {
                shell.print("Missing command. Available commands are: ");
                Command::show(shell, device_type, false); // non-verbose mode
                return;
            }

            JsonDocument doc;
            int8_t       id          = -1;
            auto         arg         = Helpers::toLower(arguments[1]);
            const char * cmd         = arg.c_str(); // prevent loosing pointer after object destruction
            uint8_t      return_code = CommandRet::OK;
            JsonObject   json        = doc.to<JsonObject>();
            bool         has_data    = false;

            if (device_type >= EMSdevice::DeviceType::BOILER) {
                cmd = Command::parse_command_string(cmd, id); // extract hc or dhw
            }

            if (cmd == nullptr) {
                cmd = F_(values);
            }

            const std::string     source = "console " + to_shell(shell).console_name();
            Command::CallerSource caller(source.c_str());

            if (arguments.size() == 2) {
                // no value specified, just the cmd
                return_code = Command::call(device_type, cmd, nullptr, true, id, json);
            } else if (arguments.size() == 3) {
                if (!strcmp(cmd, F_(info)) || !strcmp(cmd, F_(values))) {
                    // info has a id but no value
                    return_code = Command::call(device_type, cmd, nullptr, true, atoi(arguments.back().c_str()), json);
                } else if (arguments[2] == "?") {
                    return_code = Command::call(device_type, cmd, nullptr, true, id, json);
                } else {
                    has_data = true;
                    // has a value but no id so use -1
                    return_code = Command::call(device_type, cmd, arguments.back().c_str(), true, id, json);
                }
            } else {
                // use value, which could be an id or hc
                if (arguments[2] == "?") {
                    return_code = Command::call(device_type, cmd, nullptr, true, atoi(arguments[3].c_str()), json);
                } else {
                    has_data    = true;
                    return_code = Command::call(device_type, cmd, arguments[2].c_str(), true, atoi(arguments[3].c_str()), json);
                }
            }

            if (return_code == CommandRet::OK) {
                if (json.size()) {
                    if (json["api_data"].is<std::string>()) {
                        std::string data = json["api_data"];
                        shell.println(data.c_str());
                        return;
                    }

                    serializeJsonPretty(doc, shell);
                    shell.println();
                    return;
                } else if (!has_data) {
                    // show message if no data returned (e.g. for analogsensor, temperaturesensor, custom)
                    shell.println("Command executed");
                    return;
                } else {
                    return;
                }
            } else if (return_code == CommandRet::NOT_FOUND) {
                shell.println("Unknown command");
                shell.print("Available commands are: ");
                Command::show(shell, device_type, false); // non-verbose mode
            } else if ((return_code == CommandRet::ERROR) || (return_code == CommandRet::FAIL)) {
                shell.printfln("Bad syntax. Check arguments.");
            } else {
                shell.printfln("Command failed with error code %d", return_code);
            }
        },
        [](Shell & shell, const std::vector<std::string> & current_arguments, const std::string & next_argument) -> std::vector<std::string> {
            if (current_arguments.empty()) {
                std::vector<std::string> devices_list;
                devices_list.emplace_back(EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::SYSTEM));
                devices_list.emplace_back(EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::TEMPERATURESENSOR));
                devices_list.emplace_back(EMSdevice::device_type_2_device_name(EMSdevice::DeviceType::ANALOGSENSOR));
                for (const auto & device_class : EMSFactory::device_handlers()) {
                    if (Command::device_has_commands(device_class.first)) {
                        devices_list.emplace_back(EMSdevice::device_type_2_device_name(device_class.first));
                    }
                }

                return devices_list;
            } else if (current_arguments.size() == 1) {
                uint8_t device_type = EMSdevice::device_name_2_device_type(current_arguments[0].c_str());
                if (Command::device_has_commands(device_type)) {
                    return Command::cmd_names(device_type);
                }
            }

            return {};
        });
}

// built the first time a console starts instead of at boot, as most gateways never open one (M8)
std::shared_ptr<Commands> & EMSESPShell::commands() {
    static std::shared_ptr<Commands> commands = [] {
        auto c = std::make_shared<Commands>();
        setup_commands(c);
        return c;
    }();
    return commands;
}

EMSESPShell::EMSESPShell(EMSESP & emsesp, Stream & stream, unsigned int context, unsigned int flags)
    : Shell(stream, commands(), context, flags)
    , emsesp_(emsesp) {
}

void EMSESPShell::started() {
    logger().log(LogLevel::INFO, LogFacility::CONSOLE, F("User session opened on console %s"), console_name().c_str());
}

void EMSESPShell::stopped() {
    if (has_flags(CommandFlags::ADMIN)) {
        logger().log(LogLevel::INFO, LogFacility::AUTH, F("Admin session closed on console %s"), console_name().c_str());
    }

    logger().log(LogLevel::INFO, LogFacility::CONSOLE, F("User session closed on console %s"), console_name().c_str());
}

// show welcome banner
void EMSESPShell::display_banner() {
    println();
    printfln("┌─────────────────────────────────────┐");
    printfln("│  EMS-ESP version %-18s │", EMSESP_APP_VERSION);
    printfln("│                                     │");
    printfln("│  %shelp%s to show available commands    │", COLOR_UNDERLINE, COLOR_RESET);
    if (login_required_) {
        printfln("│  log in with a Web UI user          │");
    } else {
        printfln("│  %ssu%s to access admin commands        │", COLOR_UNDERLINE, COLOR_RESET);
    }
    printfln("│                                     │");
    printfln("│  %s%shttps://emsesp.org%s                 │", COLOR_GREEN, COLOR_UNDERLINE, COLOR_RESET);
    printfln("│                                     │");
    printfln("└─────────────────────────────────────┘");
    println();

    if (login_required_) {
        start_login();
    }

    // set console name
    EMSESP::esp32React.getNetworkSettingsService()->read([&](NetworkSettings & networkSettings) { console_hostname_ = networkSettings.hostname.c_str(); });
    if (console_hostname_.empty()) {
        console_hostname_ = "ems-esp";
    }
}

// nothing is shown or accepted until the login succeeds, start() leaves the log off
void EMSESPShell::start_login() {
    idle_timeout_after_login_ = idle_timeout();
    idle_timeout(LOGIN_TIMEOUT_S);

    enter_text("Username: ", [](Shell & shell, bool completed, const std::string & username) {
        if (!completed) {
            shell.stop();
            return;
        }
        shell.enter_password("Password: ", [username](Shell & shell, bool completed, const std::string & password) {
            if (!completed) {
                shell.stop();
                return;
            }

            auto &            self   = static_cast<EMSESPShell &>(shell);
            const LoginResult result = self.login(username, password);
            if (result == LoginResult::OK) {
                self.idle_timeout(self.idle_timeout_after_login_);
#if defined(EMSESP_DEBUG)
                self.log_level(uuid::log::Level::DEBUG);
#else
                self.log_level(uuid::log::Level::INFO);
#endif
            } else if (result == LoginResult::LOCKED) {
                shell.println("Too many failed logins, try again later");
                shell.stop();
            } else {
                shell.delay_until(uuid::get_uptime_ms() + INVALID_PASSWORD_DELAY_MS, [](Shell & shell) {
                    shell.println("Login incorrect");
                    shell.stop();
                });
            }
        });
    });
}

EMSESPShell::LoginResult EMSESPShell::login(const std::string & username, const std::string & password) {
    auto &            limiter = LoginLimiter::instance();
    const std::string source  = login_source();
    const uint64_t    now     = uuid::get_uptime_ms();

    if (limiter.retry_after(source.c_str(), now)) {
        logger().log(LogLevel::NOTICE,
                     LogFacility::AUTH,
                     F("Login refused on console %s from %s, too many failed attempts"),
                     console_name().c_str(),
                     source.c_str());
        return LoginResult::LOCKED;
    }

    Authentication authentication = EMSESP::esp32React.getSecurityManager()->authenticate(username.c_str(), password.c_str());
    if (!authentication.authenticated) {
        limiter.failed(source.c_str(), now);
        logger().log(LogLevel::NOTICE,
                     LogFacility::AUTH,
                     F("Failed login for user '%s' on console %s from %s"),
                     username.c_str(),
                     console_name().c_str(),
                     source.c_str());
        return LoginResult::FAILED;
    }

    limiter.succeeded(source.c_str());
    if (authentication.user->admin) {
        add_flags(CommandFlags::ADMIN);
    }
    logger().log(LogLevel::NOTICE,
                 LogFacility::AUTH,
                 F("User '%s' logged in on console %s%s"),
                 username.c_str(),
                 console_name().c_str(),
                 authentication.user->admin ? " as admin" : "");
    return LoginResult::OK;
}

std::string EMSESPShell::hostname_text() {
    return console_hostname_;
}

std::string EMSESPShell::context_text() {
    return std::string{};
}

// when in su (admin) show # as the prompt suffix
std::string EMSESPShell::prompt_suffix() {
#ifndef EMSESP_UNITY
    if (has_flags(CommandFlags::ADMIN)) {
        return std::string{'#'};
    } else {
        return std::string{'$'};
    }
#else
    // don't bother with prompt suffix if we're testing Unity output
    return "";
#endif
}

void EMSESPShell::end_of_transmission() {
    invoke_command(F_(exit));
}

void EMSESPShell::main_help_function(Shell & shell, const std::vector<std::string> & arguments) {
    shell.println();
#if defined(EMSESP_DEBUG)
    shell.printfln("%s%sEMS-ESP version %s%s (DEBUG)", COLOR_BRIGHT_GREEN, COLOR_BOLD_ON, EMSESP_APP_VERSION, COLOR_RESET);
#else
    shell.printfln("%s%sEMS-ESP version %s%s", COLOR_BRIGHT_GREEN, COLOR_BOLD_ON, EMSESP_APP_VERSION, COLOR_RESET);
#endif
    shell.println();
    shell.print_all_available_commands();
}

void EMSESPShell::main_exit_function(Shell & shell, const std::vector<std::string> & arguments) {
    shell.stop();
}

//  **** EMSESPConsole Class *****

#ifndef EMSESP_STANDALONE
std::vector<bool> EMSESPConsole::ptys_;
#endif

EMSESPConsole::EMSESPConsole(EMSESP & emsesp, Stream & stream, bool local)
    : EMSESPShell(emsesp, stream, ShellContext::MAIN, local ? (CommandFlags::USER | CommandFlags::LOCAL) : CommandFlags::USER)
    , name_("ttyS0")
#ifndef EMSESP_STANDALONE
    , pty_(std::numeric_limits<size_t>::max())
    , addr_()
    , port_(0)
#endif
{
}

#ifndef EMSESP_STANDALONE
EMSESPConsole::EMSESPConsole(EMSESP & emsesp, Stream & stream, const IPAddress & addr, uint16_t port)
    : EMSESPShell(emsesp, stream, ShellContext::MAIN, CommandFlags::USER)
    , addr_(addr)
    , port_(port) {
    std::array<char, 16> text;

    login_required_ = true;

    pty_ = 0;
    while (pty_ < ptys_.size() && ptys_[pty_])
        pty_++;
    if (pty_ == ptys_.size()) {
        ptys_.push_back(true);
    } else {
        ptys_[pty_] = true;
    }

    snprintf(text.data(), text.size(), "pty%u", pty_);
    name_ = text.data();

    logger().info("Allocated console %s for connection from [%s]:%u", name_.c_str(), uuid::printable_to_string(addr_).c_str(), port_);
}
#endif

EMSESPConsole::~EMSESPConsole() {
#ifndef EMSESP_STANDALONE
    if (pty_ != SIZE_MAX) {
        logger().info("Shutdown console %s for connection from [%s]:%u", name_.c_str(), uuid::printable_to_string(addr_).c_str(), port_);

        ptys_[pty_] = false;
        ptys_.shrink_to_fit();
    }
#endif
}

std::string EMSESPConsole::console_name() {
    return name_;
}

//  **** EMSESPWebShell Class *****

EMSESPWebShell::EMSESPWebShell(EMSESP & emsesp, Stream & stream)
    : EMSESPShell(emsesp, stream, ShellContext::MAIN, CommandFlags::USER | CommandFlags::ADMIN) {
}

std::string EMSESPWebShell::console_name() {
    return "web";
}

// exit would log a closed session that was never opened
void EMSESPWebShell::stopped() {
    // nothing to do
}

void EMSESPWebShell::run(const std::string & line) {
    size_t start = 0;
    while (start <= line.length() && running()) {
        const size_t end = uuid::console::CommandLine::find_separator(line, start);

        uuid::console::CommandLine command_line{line.substr(start, end - start)};
        if (!command_line->empty()) {
            auto execution = commands()->execute_command(*this, std::move(command_line));
            if (execution.error != nullptr) {
                println(execution.error);
            }
        }

        // the shell is thrown away after this request, so anything asking for more input can't finish
        if (waiting()) {
            println("This command needs interactive input, use telnet or the serial console");
            return;
        }

        start = end + 1;
    }
}

#ifndef EMSESP_STANDALONE
std::string EMSESPConsole::login_source() {
    return pty_ == SIZE_MAX ? name_ : uuid::printable_to_string(addr_);
}
#endif

} // namespace emsesp
