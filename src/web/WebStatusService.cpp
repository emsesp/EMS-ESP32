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
#include "../core/energy_history.h"
#include "../core/temp_history.h"
#include "../devices/thermostat.h"

#ifndef EMSESP_STANDALONE
#include <esp_ota_ops.h>
#include <CoreDump.h>
#endif
#include "emsesp_http_client.h"

namespace emsesp {

WebStatusService::WebStatusService(AsyncWebServer * server, SecurityManager * securityManager)
    : _securityManager(securityManager) {
    // GET
    securityManager->addEndpoint(server, EMSESP_SYSTEM_STATUS_SERVICE_PATH, AuthenticationPredicates::IS_AUTHENTICATED, [this](AsyncWebServerRequest * request) {
        systemStatus(request);
    });

    // GET /rest/energyHistory?period=day|month|year
    securityManager->addEndpoint(server, EMSESP_ENERGY_HISTORY_PATH, AuthenticationPredicates::IS_AUTHENTICATED, [this](AsyncWebServerRequest * request) {
        energyHistory(request);
    });

    // GET /rest/tempHistory?hours=24
    securityManager->addEndpoint(server, EMSESP_TEMP_HISTORY_PATH, AuthenticationPredicates::IS_AUTHENTICATED, [this](AsyncWebServerRequest * request) {
        tempHistory(request);
    });

    // GET /rest/switchProgram?hc=1 - all 7 RC300 switch days from switchraw_ (read-only)
    securityManager->addEndpoint(server, EMSESP_SWITCH_PROGRAM_PATH, AuthenticationPredicates::IS_AUTHENTICATED, [this](AsyncWebServerRequest * request) {
        switchProgram(request);
    });

    // POST - generic action handler, handles both GET and POST
    securityManager->addEndpoint(
        server,
        EMSESP_ACTION_SERVICE_PATH,
        AuthenticationPredicates::IS_AUTHENTICATED,
        [this](AsyncWebServerRequest * request, JsonVariant json) { action(request, json); },
        HTTP_ANY);

    // GET - the raw crash dump, it holds memory contents so only for admins
    securityManager->addEndpoint(server, EMSESP_COREDUMP_SERVICE_PATH, AuthenticationPredicates::IS_ADMIN, [](AsyncWebServerRequest * request) {
#ifndef EMSESP_STANDALONE
        CoreDump::send(request);
#else
        request->send(404);
#endif
    });
}

// /rest/energyHistory?period=day|month|year|heat&n=14
void WebStatusService::energyHistory(AsyncWebServerRequest * request) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    const AsyncWebParameter *     p      = request->getParam("period");
    const char *                  period = (p && p->value().length()) ? p->value().c_str() : "day";
    uint16_t                      n      = 0;
    if (const AsyncWebParameter * np = request->getParam("n")) {
        if (np->value().length()) {
            const int v = np->value().toInt();
            if (v > 0 && v <= 366) {
                n = static_cast<uint16_t>(v);
            }
        }
    }

    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();
    EnergyHistory::toJson(root, period, n);
    response->setLength();
    request->send(response);
}

// /rest/tempHistory?hours=24|168|744 - temperatures for the Dashboard chart
void WebStatusService::tempHistory(AsyncWebServerRequest * request) {
    uint16_t hours = 24;
    if (const AsyncWebParameter * p = request->getParam("hours")) {
        const int v = p->value().toInt();
        if (v == 24 || v == 168 || v == 744) {
            hours = static_cast<uint16_t>(v);
        }
    }

    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();
    TempHistory::toJson(root, hours);
    response->setLength();
    request->send(response);
}

// /rest/switchProgram?hc=1 - read-only week from thermostat switchraw_ (does not pin switchday_)
void WebStatusService::switchProgram(AsyncWebServerRequest * request) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    int8_t                        hc_id = -1;
    if (const AsyncWebParameter * p = request->getParam("hc")) {
        if (p->value().length()) {
            const int n = p->value().toInt();
            if (n >= 1 && n <= 8) {
                hc_id = static_cast<int8_t>(n);
            }
        }
    }

    // program=1 (A) or 2 (B), without it the selected one
    int8_t program = 0;
    if (const AsyncWebParameter * p = request->getParam("program")) {
        const int n = p->value().toInt();
        if (n == 1 || n == 2) {
            program = static_cast<int8_t>(n);
        }
    }

    // target=dhw (hot water) or target=circ (circulation pump) instead of a heating circuit
    char target[5] = {'\0'};
    if (const AsyncWebParameter * p = request->getParam("target")) {
        if (p->value() == "dhw" || p->value() == "circ") {
            strlcpy(target, p->value().c_str(), sizeof(target));
        }
    }

    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();
    if (!Thermostat::switch_program_find(root, hc_id, program, target[0])) {
        root["hc"]    = 0;
        root["rc300"] = false;
        root["days"]  = JsonArray();
    }
    response->setLength();
    request->send(response);
}

// /rest/systemStatus
// This contains both system & hardware Status to avoid having multiple costly endpoints
// This is also used for polling during the SystemMonitor to see if EMS-ESP is alive
void WebStatusService::systemStatus(AsyncWebServerRequest * request) {
    EMSESP::system_.refreshHeapMem();           // refresh free heap and max alloc heap
    EMSESP::system_.recovery_installed_apply(); // update the partition info if the recovery firmware was just downloaded

    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();

    //
    // System Status
    //
    root["emsesp_version"] = EMSESP_APP_VERSION;
    root["bus_status"]     = EMSESP::bus_status(); // 0, 1 or 2
    root["bus_uptime"]     = EMSbus::bus_uptime();
    root["bus_id"]         = EMSbus::ems_bus_id();
    root["tx_mode"]        = EMSbus::tx_mode(); // 0 while Tx is paused
    root["num_devices"]    = EMSESP::count_devices();
    root["num_sensors"]    = EMSESP::temperaturesensor_.count_entities();
    root["num_analogs"]    = EMSESP::analogsensor_.count_entities();
    root["free_heap"]      = EMSESP::system_.getHeapMem();
    root["uptime"]         = uuid::get_uptime_sec();
    root["mqtt_status"]    = EMSESP::mqtt_.connected();
    if (!EMSESP::system_.coredump().empty()) {
        root["coredump"] = EMSESP::system_.coredump();
    }

#ifndef EMSESP_STANDALONE
    uint8_t ntp_status = 0; // 0=disabled, 1=enabled, 2=connected
    if (esp_sntp_enabled()) {
        ntp_status = (EMSESP::system_.ntp_connected()) ? 2 : 1;
    }

    root["ntp_status"] = ntp_status;
    if (ntp_status == 2) {
        // send back actual time if NTP enabled and active
        time_t now = time(nullptr);
        if (now > 1500000000L) {
            char t[25];
            tm   tm_buf;
            strftime(t, sizeof(t), "%FT%T", localtime_r(&now, &tm_buf));
            root["ntp_time"] = t; // optional string
        }
    }
#endif

    root["ap_status"] = EMSESP::network_.ap_connected();

    if (EMSESP::network_.ethernet_connected()) {
        root["network_status"] = 10; // custom code #10 - ETHERNET_STATUS_CONNECTED
        root["wifi_rssi"]      = 0;
    } else {
        root["network_status"] = static_cast<uint8_t>(WiFi.status());
#ifndef EMSESP_STANDALONE
        root["wifi_rssi"] = WiFi.RSSI();
#endif
    }
    const std::string network_ip = EMSESP::network_.getIP();
    if (!network_ip.empty()) {
        root["network_ip"] = network_ip;
    }

    EMSESP::esp32React.getMqttSettingsService()->read([&](MqttSettings & settings) {
        if (settings.enabled) {
            root["mqtt_host"] = settings.host;
            root["mqtt_port"] = settings.port;
        }
    });

    root["log_errors"]   = EMSESP::webLogService.num_errors();
    root["log_warnings"] = EMSESP::webLogService.num_warnings();
    // newest error and warning since boot, also when they are no longer in the log buffer
    EMSESP::webLogService.last_messages(root);
    root["reset_reason"] = EMSESP::system_.restart_reason();

#if defined(EMSESP_DEBUG)
#ifdef EMSESP_TEST
    root["build_flags"] = "DEBUG,TEST";
#else
    root["build_flags"] = "DEBUG";
#endif
#elif defined(EMSESP_TEST)
    root["build_flags"] = "TEST";
#endif

    //
    // Hardware Status
    //
    root["esp_platform"] = EMSESP_PLATFORM;
#ifndef EMSESP_STANDALONE
    root["cpu_type"]         = ESP.getChipModel();
    root["cpu_rev"]          = ESP.getChipRevision();
    root["cpu_cores"]        = ESP.getChipCores();
    root["cpu_freq_mhz"]     = ESP.getCpuFreqMHz();
    root["max_alloc_heap"]   = EMSESP::system_.getMaxAllocMem();
    root["heap_size"]        = ESP.getHeapSize() / 1024;
    root["arduino_version"]  = ARDUINO_VERSION;
    root["sdk_version"]      = ESP.getSdkVersion();
    root["partition"]        = (const char *)esp_ota_get_running_partition()->label; // active partition
    root["official_build"]   = EMSESP::system_.official_build();
    root["flash_chip_size"]  = ESP.getFlashChipSize() / 1024;
    root["flash_chip_speed"] = ESP.getFlashChipSpeed();
    root["app_used"]         = EMSESP::system_.appUsed();
    root["app_free"]         = EMSESP::system_.appFree();
    uint32_t FSused          = LittleFS.usedBytes() / 1024;
    root["fs_used"]          = FSused;
    root["fs_free"]          = EMSESP::system_.FStotal() - FSused;
    root["free_caps"]        = heap_caps_get_free_size(MALLOC_CAP_8BIT) / 1024; // includes heap and psram
    root["psram"]            = (EMSESP::system_.PSram() > 0);                   // boolean
    if (EMSESP::system_.PSram()) {
        root["psram_size"] = EMSESP::system_.PSram();
        root["free_psram"] = ESP.getFreePsram() / 1024;
    }

    root["model"]         = EMSESP::system_.getBBQKeesGatewayDetails();
    root["board"]         = EMSESP::system_.getBBQKeesGatewayDetails(FUSE_VALUE::BOARD); // from eFuse, if set
    root["board_profile"] = EMSESP::system_.board_profile();                             // active settings profile
    if (EMSESP::system_.gateway_status()[0]) {                                           // left out if there is nothing to check certificates with
        root["gateway_status"] = EMSESP::system_.gateway_status();
        root["gateway_model"]  = EMSESP::system_.gateway_model(); // from the certificate
        uint8_t mac[6];
        char    gateway_mac[18];
        esp_efuse_mac_get_default(mac); // a certificate is made for the factory MAC, Ethernet uses another one
        snprintf(gateway_mac, sizeof(gateway_mac), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        root["gateway_mac"] = gateway_mac;
    }
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
    root["temperature"] = (int)Helpers::transformNumFloat(EMSESP::system_.temperature(), 0, EMSESP::system_.fahrenheit() ? 2 : 0); // only 2 decimal places
#endif

    // factory partition is only on 16MB boards; recovery_version is empty until a recovery .bin is installed
    const esp_partition_t * partition = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
    if (partition != NULL) {
        const std::string recovery = EMSESP::system_.recovery_version();
        root["recovery_version"]   = recovery;
        if (!recovery.empty()) {
            root["recovery_official"] = EMSESP::system_.recovery_official();
        }
    }

    partition = esp_ota_get_next_update_partition(nullptr);
    if (partition) {
        uint64_t buffer;
        esp_partition_read(partition, 0, &buffer, 8);
        root["has_partition"] = (buffer != 0xFFFFFFFFFFFFFFFF);
    } else {
        root["has_partition"] = false;
    }

    // get the partition info for each partition, including the running one
    // the partition data is gathered once in System::start() and stored in partition_info_
    // install_date is stored as a UTC epoch and formatted to local time here so it honors
    // the current TZ (which may not have been set yet when System::start() ran).
    JsonArray partitions = root["partitions"].to<JsonArray>();
    for (const auto & partition : EMSESP::system_.partition_info_) {
        // Skip partition if it has no version, or it's size is 0
        if (partition.second.version.empty() || partition.second.size == 0) {
            continue;
        }

        JsonObject part   = partitions.add<JsonObject>();
        part["partition"] = partition.first;
        part["version"]   = partition.second.version;
        part["size"]      = partition.second.size;
        if (partition.second.install_date > 0) {
            char   time_string[25];
            time_t d = partition.second.install_date;
            tm     tm_buf;
            strftime(time_string, sizeof(time_string), "%FT%T", localtime_r(&d, &tm_buf));
            part["install_date"] = time_string;
        } else {
            part["install_date"] = "";
        }
    }

    root["developer_mode"] = EMSESP::system_.developer_mode();
    root["disable_reset"]  = EMSESP::system_.disable_reset();
#endif

    System::supported_languages(root["languages"].to<JsonArray>()); // supported entity languages, depends on the build

#ifndef NO_EMSESP_FEATURE_PRICE
    root["feature_price"] = true;
#else
    root["feature_price"] = false;
#endif
#ifndef NO_EMSESP_FEATURE_MAIL
    root["feature_mail"] = true;
#else
    root["feature_mail"] = false;
#endif
#ifndef NO_EMSESP_FEATURE_MODBUS
    root["feature_modbus"] = true;
#else
    root["feature_modbus"] = false;
#endif

#ifndef EMSESP_STANDALONE

    // Also used in SystemMonitor.tsx
    root["status"] = EMSESP::system_.systemStatus(); // send the status. See System.h for status codes
    if (EMSESP::system_.systemStatus() == SYSTEM_STATUS::SYSTEM_STATUS_PENDING_RESTART) {
        // we're ready to do the actual restart ASAP
        EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
    }

    if (EMSESP::system_.systemStatus() == SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD
        || EMSESP::system_.systemStatus() == SYSTEM_STATUS::SYSTEM_STATUS_ERROR_NOT_OFFICIAL) {
        // error is reported, back to normal state
        EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);
    }

#endif

    response->setLength();
    request->send(response);
}

// generic action handler - as a POST
void WebStatusService::action(AsyncWebServerRequest * request, JsonVariant json) {
    auto *     response = new PsramAsyncJsonResponse();
    JsonObject root     = response->getRoot();

    // param is optional - https://arduinojson.org/news/2024/09/18/arduinojson-7-2/
    std::string param;
    bool        has_param      = false;
    JsonVariant param_optional = json["param"];
    if (json["param"].is<const char *>()) {
        param     = param_optional.as<std::string>();
        has_param = true;
    } else {
        has_param = false;
    }

    Authentication authentication = _securityManager->authenticateRequest(request);
    bool           is_admin       = AuthenticationPredicates::IS_ADMIN(authentication);

    // call action command
    bool        ok     = true;
    std::string action = json["action"];

    // admin only, unless explicitly allowed for all logged-in users
    bool user_action = (action == "getVersions") || (action == "getCustomSupport") || (action == "executeCommand") || (action == "executeProfile");
    if (!user_action && !is_admin) {
        EMSESP::logger().warning("Action '%s' not allowed", action.c_str());
        request->send(403);
        delete response;
        return;
    }

    // these need the password entered again, see SecurityManager::PASSWORD_REQUIRED
    const bool needs_password = (action == "setPartition") || (action == "uploadURL") || (action == "export" && (json["secrets"] | false));
    if (needs_password && !authentication.password_confirmed) {
        request->send(SecurityManager::PASSWORD_REQUIRED);
        delete response;
        return;
    }

    if (action == "getVersions") {
        getVersions(root);
        if (is_admin && EMSESP::nvs_.isKey(EMSESP_NVS_TOKENS_RESET)) {
            root["tokens_reset"] = true; // the WebUI asks the admin to regenerate API access tokens
        }
        if (is_admin && EMSESP::system_.telnet_enabled()) {
            root["telnet_enabled"] = true; // the WebUI warns that the unencrypted telnet console is on
        }
    } else if (action == "dismissTokensReset") {
        EMSESP::nvs_.remove(EMSESP_NVS_TOKENS_RESET);
    } else if (action == "setPartition") {
        ok = EMSESP::system_.set_partition(param.c_str());
    } else if (action == "export") {
        if (has_param) {
            ok = exportData(root, param, json["secrets"] | false); // include passwords and keys, only if asked for
        }
    } else if (action == "getCustomSupport") {
        ok = getCustomSupport(root);
    } else if (action == "uploadURL") {
        ok = uploadURL(param.c_str(), json["custom"] | false);
    } else if (action == "systemStatus") {
        ok = setSystemStatus(param.c_str());
    } else if (action == "resetMQTT") {
        Mqtt::schedule_reset(); // from loop(), reset_mqtt() must not interrupt the main loop's publishes
    } else if (action == "upgradeImportantMessages") {
        root["upgradeImportantMessageType"] = upgradeImportantMessages(param);
    } else if (action == "executeCommand") {
        if (!is_admin && !EMSESP::webCommandService.guest_allowed(param.c_str())) {
            EMSESP::logger().warning("Command '%s' not allowed for this user", param.c_str());
            request->send(403);
            delete response;
            return;
        }
        ok = EMSESP::webCommandService.dispatchCommand(param.c_str()); // command worker task (ok = dispatched); fast internal commands run inline (ok = real result)
    } else if (action == "executeProfile") {
        if (!is_admin && !EMSESP::webProfileService.guest_allowed(param.c_str())) {
            EMSESP::logger().warning("Profile '%s' not allowed for this user", param.c_str());
            request->send(403);
            delete response;
            return;
        }
        ok = EMSESP::webProfileService.dispatchProfile(param.c_str());
    }

#if defined(EMSESP_STANDALONE) && !defined(EMSESP_UNITY)
    Serial.printf("%sweb output: %s[%s]", COLOR_WHITE, COLOR_BRIGHT_CYAN, request->url().c_str());
    Serial.printf(" %s(%d)%s ", ok ? COLOR_BRIGHT_GREEN : COLOR_BRIGHT_RED, ok ? 200 : 400, COLOR_YELLOW);
    serializeJson(root, Serial);
    Serial.println(COLOR_RESET);
#endif

    // check for error
    if (!ok) {
        EMSESP::logger().err("Action '%s' failed", action.c_str());
        request->send(400); // bad request
        delete response;
        return;
    }

    // send response
    response->setLength();
    request->send(response);
}

// action = upgradeImportantMessages
// returns the type of upgrade important message to display in the UI
//  0 = no message (if just a minor version upgrade)
//  1 = don't reuse, 3.8.x firmware shows it as "requires a factory reset" for upgrades to 3.9.x
//  2 = major version upgrade
//  3 = upgrade to 3.10.x or later from an older version, which has breaking security changes
// version can be like 3.8.2 or a filename like EMS-ESP-3_8_2-dev_13-ESP32-16MB+.bin
uint8_t WebStatusService::upgradeImportantMessages(std::string & version) {
    if (version.empty()) {
        return 0;
    }

    // it's a filename with a .bin or .md extension, try and extract the version from it
    // e.g. EMS-ESP-3_8_2-dev_13-ESP32-16MB+.bin -> major=3 minor=8 patch=2
    FirmwareVersion latest_version;
    if ((version.find(".bin") != std::string::npos) || (version.find(".md") != std::string::npos)) {
        std::string filename = version;
        auto        pos      = filename.find("EMS-ESP-");
        if (pos == std::string::npos) {
            EMSESP::logger().err("Invalid version string: %s", version.c_str());
            return 0;
        }

        pos += 8; // skip past "EMS-ESP-"
        auto underscore1 = filename.find('_', pos);
        auto underscore2 = filename.find('_', underscore1 + 1);
        auto dash        = filename.find('-', underscore2 + 1);
        if (underscore1 == std::string::npos || underscore2 == std::string::npos || dash == std::string::npos) {
            EMSESP::logger().err("Invalid version string: %s", version.c_str());
            return 0;
        }

        std::string major_version = filename.substr(pos, underscore1 - pos);
        std::string minor_version = filename.substr(underscore1 + 1, underscore2 - underscore1 - 1);
        std::string patch_version = filename.substr(underscore2 + 1, dash - underscore2 - 1);
        latest_version            = FirmwareVersion(major_version + "." + minor_version + "." + patch_version);
    } else {
        // if it's .json file exit
        if (version.find(".json") != std::string::npos) {
            return 0;
        } else {
            // treat it like a version string like "3.9.0"
            latest_version = FirmwareVersion(version);
        }
    }

    FirmwareVersion current_version(current_version_s); // get current version

    if (!(latest_version > current_version)) {
        return 0; // no upgrade (same version or downgrade)
    }

    if (current_version.major() < latest_version.major()) {
        return 2; // major version upgrade
    }

    const FirmwareVersion security_version("3.10.0-dev.0");
    if (current_version < security_version && latest_version >= security_version) {
        return 3;
    }

    return 0; // minor or patch upgrade, no special message
}

// action = getVersions
// returns the device's current version for dev and stable, plus the system name
// The remote fetch runs from the main loop task via WebStatusService::loop() so that we never block the AsyncTCP callback
void WebStatusService::getVersions(JsonObject root) {
    FirmwareVersion current_version(current_version_s);
    bool            is_dev = current_version.prerelease().find("dev") != std::string::npos;

    // the WebUI shows this in the menu drawer. It's included here because this action is called once after login
    root["system_name"] = EMSESP::system_.system_name();

    JsonObject current     = root["current"].to<JsonObject>();
    current["version"]     = current_version_s;
    current["type"]        = is_dev ? "dev" : "stable";
    current["date"]        = "";
    current["upgradeable"] = current_upgradeable(); // false if cache not valid yet

#ifndef EMSESP_STANDALONE
    // pull the install_date for the running partition (if known)
    const esp_partition_t * running = esp_ota_get_running_partition();
    if (running != nullptr) {
        const auto & info = EMSESP::system_.partition_info_;
        auto         it   = info.find(running->label);
        if (it != info.end() && it->second.install_date > 0) {
            char   time_string[25];
            time_t d = it->second.install_date;
            tm     tm_buf;
            strftime(time_string, sizeof(time_string), "%FT%T", localtime_r(&d, &tm_buf));
            current["date"] = time_string;
        }
    }

    // the WebUI compares it with the recovery app in the online releases, for the update dot in the menu
    const std::string recovery = EMSESP::system_.recovery_version();
    if (!recovery.empty()) {
        current["recovery"] = recovery;
    }

    // take a snapshot, since the loop task can be rewriting the cache while we run on AsyncTCP
    VersionInfo stable;
    VersionInfo dev;
    bool        cache_valid;
    {
        std::lock_guard<std::mutex> lock{versions_mutex_};
        cache_valid = versions_cache_valid_;
        stable      = versions_stable_;
        dev         = versions_dev_;
    }

    versions_fetch_requested_ = true;

    if (!cache_valid) {
        // no successful fetch yet (no network, fetch pending, or parse error)
        return;
    }

    // copies a cached entry into root[key]
    auto add_section = [&](const char * key, const VersionInfo & info) {
        if (info.version.empty()) {
            return;
        }

        JsonObject out     = root[key].to<JsonObject>();
        out["version"]     = info.version;
        out["date"]        = info.date;
        out["upgradeable"] = info.upgradeable;
        if (!info.recovery.empty()) {
            out["recovery"] = info.recovery;
        }
    };

    add_section("stable", stable);
    add_section("dev", dev);
#else
    // standalone/test build: provide deterministic dummy data
    JsonObject stable_out     = root["stable"].to<JsonObject>();
    stable_out["version"]     = "3.8.3";
    stable_out["date"]        = "2026-08-01";
    stable_out["upgradeable"] = FirmwareVersion("3.8.3") > current_version;
    stable_out["recovery"]    = "1.1.0";

    JsonObject dev_out     = root["dev"].to<JsonObject>();
    dev_out["version"]     = "3.9.0-dev.1";
    dev_out["date"]        = "2026-08-02";
    dev_out["upgradeable"] = FirmwareVersion("3.9.0-dev.1") > current_version;
    dev_out["recovery"]    = "1.1.0";
#endif
}

// schedule the next versions.json fetch a few seconds out so the network stack has time to settle
// (DHCP completion, default-netif assignment and DNS server propagation through lwip)
void WebStatusService::schedule_versions_refresh() {
    versions_failures_ = 0; // a fresh link is a fresh chance, so start again from the short retry delay
    uint32_t next      = uuid::get_uptime() + VERSIONS_INITIAL_FETCH_DELAY_MS;
    if (next == 0) {
        next = 1; // 0 is the "idle" sentinel - never let the wrap land there
    }

    versions_next_fetch_ms_ = next;
}

// refresh of the cached versions.json
void WebStatusService::loop() {
#ifndef EMSESP_STANDALONE

    // need a network
    if (!EMSESP::network_.network_connected()) {
        return;
    }

    // a request from getVersions() bypasses the schedule and any backoff. But the WebUI asks on every page load
    // and a fetch blocks this loop, so not again within the hour once there is a result to show, or within a minute
    // after a failure. The failures are reset when the network comes back, then a request is served right away
    static uint32_t last_fetch = 0;
    const uint32_t  min_wait   = versions_cache_valid_ ? VERSIONS_REQUEST_INTERVAL_MS : versions_failures_ ? VERSIONS_REQUEST_RETRY_MS : 0;
    const bool      requested  = versions_fetch_requested_.exchange(false) && (!min_wait || uuid::get_uptime() - last_fetch > min_wait);
    if (!requested) {
        // with auto_fw_check off we only reach out to emsesp.org when the WebUI asks for version
        // information, so an unattended system never contacts it at all
        if (!EMSESP::system_.auto_fw_check()) {
            return;
        }

        // 0 = idle, nothing scheduled
        if (versions_next_fetch_ms_ == 0) {
            return;
        }

        // not time yet (signed difference handles uint32 wrap)
        if ((int32_t)(uuid::get_uptime() - versions_next_fetch_ms_) < 0) {
            return;
        }
    }

    last_fetch = uuid::get_uptime();

    uint32_t interval;
    if (refresh_versions_cache()) {
        versions_failures_ = 0;
        interval           = VERSIONS_REFRESH_INTERVAL_MS;
    } else {
        if (versions_failures_ < VERSIONS_MAX_BACKOFF_STEPS) {
            versions_failures_++;
        }

        interval = VERSIONS_RETRY_INTERVAL_MS << (versions_failures_ - 1);
    }

    uint32_t next = uuid::get_uptime() + interval;
    if (next == 0) {
        next = 1;
    }

    versions_next_fetch_ms_ = next;
#endif
}

// runs on the main loop task - never call this from an AsyncWebServer handler
bool WebStatusService::refresh_versions_cache() {
#ifdef EMSESP_STANDALONE
    return false;
#else
    std::string  result;
    JsonDocument doc;
    auto         http_code = HttpClient::request(VERSIONS_URL, "GET", "", doc.as<JsonObjectConst>(), result);
    if (http_code != 200) {
        EMSESP::logger().warning("Unable to retrieve online version information (HTTP error code %d)", http_code);
        return false;
    }

    DeserializationError err = deserializeJson(doc, result);
    if (err) {
#if defined(EMSESP_DEBUG)
        EMSESP::logger().debug("refresh_versions_cache() parse error");
#endif
        return false;
    }

    FirmwareVersion current_version(current_version_s);

    auto read_section = [&doc, &current_version](const char * key, VersionInfo & out) {
        JsonObjectConst section = doc[key];
        if (section.isNull()) {
            out = {};
            return;
        }

        out.version     = section["version"] | "";
        out.date        = section["date"] | "";
        out.recovery    = section["recovery"] | "";
        out.upgradeable = !out.version.empty() && FirmwareVersion(out.version) > current_version;
    };

    // parse into locals first, then publish in one go so the AsyncTCP task never sees a half-written cache
    VersionInfo stable;
    VersionInfo dev;
    read_section("stable", stable);
    read_section("dev", dev);

    {
        std::lock_guard<std::mutex> lock{versions_mutex_};
        versions_stable_      = stable;
        versions_dev_         = dev;
        versions_cache_valid_ = true;
    }

#if defined(EMSESP_DEBUG)
    EMSESP::logger().debug("Fetched from %s: stable=%s, dev=%s, current=%s", VERSIONS_URL, stable.version.c_str(), dev.version.c_str(), current_version_s.c_str());
#endif

    // refresh the Home Assistant MQTT Update entity (and firmware topic) with the new versions
    Mqtt::publish_firmware_update();

    return true;
#endif
}

// returns if current dev/stable is upgradeable
bool WebStatusService::current_upgradeable() const {
    FirmwareVersion             current_version(current_version_s);
    bool                        is_dev = current_version.prerelease().find("dev") != std::string::npos;
    std::lock_guard<std::mutex> lock{versions_mutex_};
    if (!versions_cache_valid_) {
        return false;
    }

    return is_dev ? versions_dev_.upgradeable : versions_stable_.upgradeable;
}

// latest version for the channel matching the installed build (dev vs stable)
std::string WebStatusService::current_latest_version() const {
    FirmwareVersion             current_version(current_version_s);
    bool                        is_dev = current_version.prerelease().find("dev") != std::string::npos;
    std::lock_guard<std::mutex> lock{versions_mutex_};
    if (!versions_cache_valid_) {
        return {};
    }

    return is_dev ? versions_dev_.version : versions_stable_.version;
}

// action = allvalues
// output all the devices and their values, including custom entities, scheduler and sensors
void WebStatusService::allvalues(JsonObject output) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    JsonObject                    device_output;
    auto                          value = F_(values);

    // EMS-Device Entities
    for (const auto & emsdevice : EMSESP::emsdevices) {
        std::string title = emsdevice->device_type_2_device_name_translated() + std::string(" ") + emsdevice->to_string();
        device_output     = output[title].to<JsonObject>();
        emsdevice->get_value_info(device_output, value, DeviceValueTAG::TAG_NONE);
    }

    // Custom Entities
    device_output = output["Custom Entities"].to<JsonObject>();
    EMSESP::webCustomEntityService.get_value_info(device_output, value);

    // Scheduler
    device_output = output["Scheduler"].to<JsonObject>();
    EMSESP::webSchedulerService.get_value_info(device_output, value);

    // Sensors
    device_output = output["Analog Sensors"].to<JsonObject>();
    EMSESP::analogsensor_.get_value_info(device_output, value);
    device_output = output["Temperature Sensors"].to<JsonObject>();
    EMSESP::temperaturesensor_.get_value_info(device_output, value);
}

// action = heatingbackup
// the settings stored in the EMS devices (all writeable entities), so they can be written back with API commands
void WebStatusService::heatingbackup(JsonObject output) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    output["type"]       = "heatingbackup";
    output["version"]    = current_version_s;
    output["fahrenheit"] = EMSESP::system_.fahrenheit();

    JsonArray devices = output["devices"].to<JsonArray>();
    for (const auto & emsdevice : EMSESP::emsdevices) {
        JsonDocument values(PSRAM_DOC);
        if (!emsdevice->generate_values_backup(values.to<JsonObject>())) {
            continue;
        }

        JsonObject device   = devices.add<JsonObject>();
        device["type"]      = emsdevice->device_type_name();
        device["name"]      = emsdevice->name();
        device["deviceId"]  = emsdevice->device_id();
        device["productId"] = emsdevice->product_id();
        device["version"]   = emsdevice->version();
        device["values"]    = values;
    }
}

// action = export
// returns data for a specific feature/settings as a json object
bool WebStatusService::exportData(JsonObject root, std::string & type, const bool include_secrets) {
    if (type == "settings") {
        root["type"] = type; // add settings as a group
        System::exportSettings(type, NETWORK_SETTINGS_FILE, root, include_secrets);
        System::exportSettings(type, AP_SETTINGS_FILE, root, include_secrets);
        System::exportSettings(type, MQTT_SETTINGS_FILE, root, include_secrets);
        System::exportSettings(type, NTP_SETTINGS_FILE, root, include_secrets);
        System::exportSettings(type, SECURITY_SETTINGS_FILE, root, include_secrets);
        System::exportSettings(type, EMSESP_SETTINGS_FILE, root, include_secrets);
    } else if (type == "schedule") {
        System::exportSettings(type, EMSESP_SCHEDULER_FILE, root);
    } else if (type == "customizations") {
        System::exportSettings(type, EMSESP_CUSTOMIZATION_FILE, root);
    } else if (type == "entities") {
        System::exportSettings(type, EMSESP_CUSTOMENTITY_FILE, root);
    } else if (type == "allvalues") {
        allvalues(root);
    } else if (type == "heatingbackup") {
        heatingbackup(root);
    } else if (type == "systembackup") {
        System::exportSystemBackup(root, include_secrets);
    } else {
        return false; // error
    }

    return true;
}

// action = getCustomSupport
// reads any upload customSupport.json file and sends to to Help page to be shown as Guest
bool WebStatusService::getCustomSupport(JsonObject root) {
    JsonDocument doc(PSRAM_DOC);

#if defined(EMSESP_STANDALONE)
    // dummy test data for "test api3"
    deserializeJson(doc, "{\"type\":\"customSupport\",\"Support\":{\"html\":[\"html code\",\"here\"], \"img_url\": \"https://emsesp.org/media/images/designer.png\"}");
#else
    // check if we have custom support file uploaded
    File file = LittleFS.open(EMSESP_CUSTOMSUPPORT_FILE, "r");
    if (!file) {
        // there is no custom file, return empty object
#if defined(EMSESP_DEBUG)
        EMSESP::logger().debug("No custom support file found");
#endif
        return true;
    }

    // read the contents of the file into a json doc. We can't do this direct to object since 7.2.1
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    if (error) {
        EMSESP::logger().err("Failed to read custom support file");
        return false;
    }
#endif

#if defined(EMSESP_DEBUG)
    EMSESP::logger().debug("Sending custom support page");
#endif

    root.set(doc.as<JsonObject>()); // add to web response root object

    return true;
}

// action = uploadURL
// uploads a firmware file from a URL
bool WebStatusService::uploadURL(const char * url, bool allow_custom) {
    // this will keep a copy of the URL, but won't initiate the download yet
    return EMSESP::system_.uploadFirmwareURL(url, allow_custom);
}

// action = systemStatus
// sets the system status
bool WebStatusService::setSystemStatus(const char * status) {
    EMSESP::system_.systemStatus(Helpers::atoint(status));
    return true;
}

} // namespace emsesp
