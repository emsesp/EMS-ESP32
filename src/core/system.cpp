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

#include "system.h"

#include <mutex>
#include "emsesp_network.h"
#include "emsesp.h" // for send_raw_telegram() command
#include "write_limiter.h"
#include "energy_history.h"
#include "temp_history.h"

#ifndef EMSESP_STANDALONE
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include <esp_mac.h>
#include "esp_efuse.h"
#include <esp_timer.h>
#include <nvs.h>
#endif

#include <map>
#include <set>

#include "firmwareVersion.h"
#include "gateway_keys.h"
#include "settings_secrets.h"
#include "shuntingYard.h"       // for compute() used by the message and sendmail commands
#include "emsesp_http_client.h" // for the shared TLS client settings
#include "firmware_url.h"
#include "fs_wipe.h"

#if defined(EMSESP_TEST)
#include "../test/test.h"
#endif

#ifndef EMSESP_STANDALONE
#ifndef NO_EMSESP_FEATURE_MAIL
#define ENABLE_SMTP
#endif
#include <ESP_SSLClient.h>
#ifndef NO_EMSESP_FEATURE_MAIL
#include <ReadyMail.h>
#endif
#include <OtaUpdater.h>
#include <CoreDump.h>

#ifndef CONFIG_APP_ROLLBACK_ENABLE
#error "EMS-ESP firmware health check requires CONFIG_APP_ROLLBACK_ENABLE"
#endif

// Keeps new firmware in the bootloader's pending verification state until System::check_firmware_health()
// confirms it, so a crash or restart before then rolls back to the previous image
extern "C" bool verifyRollbackLater() {
    return true;
}
#endif

namespace emsesp {

#ifndef EMSESP_STANDALONE
// survives restarts, panics and watchdog resets but not a power cycle, hence the magic
static constexpr uint32_t       CRASH_COUNT_MAGIC = 0x43524153;
RTC_NOINIT_ATTR static uint32_t crash_count_magic_;
RTC_NOINIT_ATTR static uint32_t crash_count_;

static constexpr uint32_t       LOOP_STALL_MS    = 120000; // well above any blocking call in the loop, below the 5 min device offline timeout
static constexpr uint32_t       LOOP_STALL_MAGIC = 0x53544C4C;
RTC_NOINIT_ATTR static uint32_t loop_stall_magic_;
static volatile uint32_t        loop_alive_ms_ = 0;
static esp_timer_handle_t       loop_watch_    = nullptr;

static uint32_t loop_watch_now_ms() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}

// runs in the esp_timer task, so it must not log: the stuck loop may hold the logger's mutex
static void loop_watch_check(void *) {
    const uint8_t status = EMSESP::system_.systemStatus();
    if (status == SYSTEM_STATUS::SYSTEM_STATUS_PENDING_UPLOAD || status >= SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
        loop_alive_ms_ = loop_watch_now_ms(); // a firmware download from a URL blocks the loop on purpose
        return;
    }
    const uint32_t alive_ms = loop_alive_ms_; // read before now: the loop on the other core can set it 1 ms past a later read of now
    if (loop_watch_now_ms() - alive_ms > LOOP_STALL_MS) {
        loop_stall_magic_ = LOOP_STALL_MAGIC;
        abort();
    }
}
#endif

// Languages supported. Note: the order is important
// and must match locale_translations.h and common.h
#if defined(EMSESP_TEST)
const char * const languages[] = {EMSESP_LOCALE_EN, EMSESP_LOCALE_DE}; // EN + DE

#elif defined(EMSESP_EN_ONLY)
const char * const languages[] = {EMSESP_LOCALE_EN}; // EN only

#elif defined(EMSESP_EN_DE_ONLY)
const char * const languages[] = {EMSESP_LOCALE_EN, EMSESP_LOCALE_DE}; // EN + DE

#else
const char * const languages[] = {EMSESP_LOCALE_EN,
                                  EMSESP_LOCALE_DE,
                                  EMSESP_LOCALE_NL,
                                  EMSESP_LOCALE_SV,
                                  EMSESP_LOCALE_PL,
                                  EMSESP_LOCALE_NO,
                                  EMSESP_LOCALE_FR,
                                  EMSESP_LOCALE_TR,
                                  EMSESP_LOCALE_IT,
                                  EMSESP_LOCALE_SK,
                                  EMSESP_LOCALE_CS,
                                  EMSESP_LOCALE_HU,
                                  EMSESP_LOCALE_ZH,
                                  EMSESP_LOCALE_BG};
#endif

static constexpr uint8_t NUM_LANGUAGES = sizeof(languages) / sizeof(const char *);

#ifndef EMSESP_STANDALONE
uuid::syslog::SyslogService System::syslog_;
#endif

uuid::log::Logger System::logger_{F_(system), uuid::log::Facility::KERN};

// init statics
PButton  System::myPButton_;
bool     System::test_set_all_active_ = false;
uint32_t System::max_alloc_mem_;
uint32_t System::heap_mem_;
uint32_t System::min_free_mem_;

// GPIOs
std::vector<uint8_t, AllocatorPSRAM<uint8_t>>                     System::valid_system_gpios_;
std::vector<System::GpioUsage, AllocatorPSRAM<System::GpioUsage>> System::used_gpios_;
std::recursive_mutex                                              System::gpio_mutex_;

#ifndef EMSESP_STANDALONE
#ifndef NO_EMSESP_FEATURE_MAIL
// TLSHandshakeCallback is a C function pointer, so STARTTLS needs a process-wide client slot.
static ESP_SSLClient * sendmail_ssl_client = nullptr;

static void sendmail_tls_handshake(bool & success) {
    success = sendmail_ssl_client != nullptr && sendmail_ssl_client->connectSSL();
}
#endif

// Print the full set of addresses for an interface. Every DNS server is listed, labelled with its
// own family since the slots are shared, and every IPv6 address with its scope.
static void show_addresses(uuid::console::Shell & shell, NetworkInterface & netif) {
    shell.printfln(" IPv4 address: %s/%s", uuid::printable_to_string(netif.localIP()).c_str(), uuid::printable_to_string(netif.subnetMask()).c_str());
    shell.printfln(" IPv4 gateway: %s", uuid::printable_to_string(netif.gatewayIP()).c_str());
    for (const auto & dns : Network::dns_servers(netif)) {
        shell.printfln(" %s DNS Server: %s", dns.type() == IPv4 ? "IPv4" : "IPv6", uuid::printable_to_string(dns).c_str());
    }

    for (const auto & ipv6 : Network::ipv6_addresses(netif)) {
        shell.printfln(" IPv6 address: %s (%s)", uuid::printable_to_string(ipv6.ip).c_str(), ipv6.scope);
    }

    for (const auto & gateway : Network::ipv6_gateways(netif)) {
        shell.printfln(" IPv6 gateway: %s", uuid::printable_to_string(gateway).c_str());
    }
}

// Add the full set of addresses for an interface to a JSON document, both families.
static void add_addresses(JsonDocument & doc, NetworkInterface & netif) {
    doc["MAC"]          = netif.macAddress();
    doc["IPv4 address"] = uuid::printable_to_string(netif.localIP()) + "/" + uuid::printable_to_string(netif.subnetMask());
    doc["IPv4 gateway"] = uuid::printable_to_string(netif.gatewayIP());

    auto servers = Network::dns_servers(netif);
    if (!servers.empty()) {
        JsonArray dns = doc["DNS Server"].to<JsonArray>();
        for (const auto & ip : servers) {
            dns.add(uuid::printable_to_string(ip));
        }
    }

    auto found = Network::ipv6_addresses(netif);
    if (!found.empty()) {
        JsonArray addresses = doc["IPv6 address"].to<JsonArray>();
        for (const auto & ipv6 : found) {
            addresses.add(uuid::printable_to_string(ipv6.ip));
        }
    }

    auto gateways = Network::ipv6_gateways(netif);
    if (!gateways.empty()) {
        JsonArray routers = doc["IPv6 gateway"].to<JsonArray>();
        for (const auto & ip : gateways) {
            routers.add(uuid::printable_to_string(ip));
        }
    }
}
#endif

// find the index of the language
// 0 = EN, 1 = DE, etc...
uint8_t System::language_index() {
    for (uint8_t i = 0; i < NUM_LANGUAGES; i++) {
        if (languages[i] == locale()) {
            return i;
        }
    }

    return 0; // EN only
}

// send raw to ems
bool System::command_send(const char * value, const int8_t id) {
    return EMSESP::txservice_.send_raw(value); // ignore id
}

#ifndef NO_EMSESP_FEATURE_MAIL
// send email via SMTP
bool System::command_sendmail(const char * value, const int8_t) {
    return sendmail(value, false);
}

// an alert's text is final: computing it again would mangle it. The worker waits for a mail in progress
bool System::send_alert_mail(const char * body) {
    return sendmail(body, true);
}

bool System::sendmail(const char * value, bool alert) {
    bool     enabled = false;
    uint8_t  security;
    uint16_t port;
    String   server, login, pass, sender, recp, subject;
    EMSESP::webSettingsService.read([&](WebSettings & settings) {
        enabled  = settings.email_enabled;
        security = settings.email_security;
        server   = settings.email_server;
        port     = settings.email_port;
        login    = settings.email_login;
        pass     = settings.email_pass;
        sender   = settings.email_sender;
        recp     = settings.email_recp;
        subject  = settings.email_subject;
    });
    if (!enabled) {
        return false;
    }

    LOG_DEBUG("Command sendmail port %d%s called with '%s'",
              port,
              security == EMAIL_SECURITY::SSL        ? " (SSL)"
              : security == EMAIL_SECURITY::STARTTLS ? " (STARTTLS)"
                                                     : " (plain)",
              value);

    // Resolve the message before opening the SMTP session: compute() can do entity lookups and a
    // blocking {url} fetch, which would otherwise leave the connection idle long enough to time out.
    // The value is either a plain body or a JSON envelope overriding the configured subject/to/from.
    JsonDocument doc(PSRAM_DOC);
    String       body = value;
    if (body.length() && !alert) {
        auto error = deserializeJson(doc, (const char *)value);
        if (!error && doc.is<JsonObject>()) {
            subject = doc["subject"] | subject;
            recp    = doc["to"] | recp;
            sender  = doc["from"] | sender;
            body    = doc["body"] | body;
        }
    }

    // keep the original body if the calculator returns nothing, so unquoted literal text still gets sent
    if (!alert) {
        std::string computed_body = compute(body.c_str());
        if (!computed_body.empty()) {
            body = computed_body.c_str();
        } else if (WebCommandService::valueContainsUrl(body.c_str())) {
            LOG_WARNING("send email: the URL in the message could not be read");
            return false; // the original body would show the keys and headers of the URL
        }
    }

    bool success = false;

#ifndef EMSESP_STANDALONE
    // one mail at a time, the STARTTLS client slot above is shared and two at once would also run out of memory
    // the web task (test mail) doesn't wait, it must not stall behind an alert mail on the worker
    static std::mutex            sendmail_mutex;
    std::unique_lock<std::mutex> lock(sendmail_mutex, std::defer_lock);
    if (alert) {
        lock.lock();
    } else if (!lock.try_lock()) {
        LOG_WARNING("send email skipped: another mail is being sent");
        return false;
    }
    // ESP_SSLClient strcpy()s the host into a char[64]
    if (security != EMAIL_SECURITY::NONE && server.length() > HttpClient::MAX_HOSTNAME_LENGTH) {
        LOG_ERROR("send email: server name is too long (max %u characters)", (unsigned)HttpClient::MAX_HOSTNAME_LENGTH);
        return false;
    }

    // Do not use ReadyClient: after the 220 greeting it calls connectSSL() whenever
    // STARTTLS is off, so Security=Off still sends a TLS Client Hello on port 25.
    auto *          basic_client = new WiFiClient;
    ESP_SSLClient * ssl_client   = nullptr;
    SMTPClient *    smtp         = nullptr;

    basic_client->setTimeout(SMTP_TIMEOUT_MS);

    const bool implicit_ssl = (security == EMAIL_SECURITY::SSL);
    const bool start_tls    = (security == EMAIL_SECURITY::STARTTLS);
    const bool tls_enabled  = (security != EMAIL_SECURITY::NONE);

    if (security == EMAIL_SECURITY::NONE) {
        smtp = new SMTPClient(*basic_client);
    } else {
        ssl_client = new ESP_SSLClient;
        ssl_client->setInsecure();
        ssl_client->setBufferSizes(HttpClient::TLS_RX_BUFFER_SIZE, HttpClient::TLS_TX_BUFFER_SIZE);
        ssl_client->setTimeout(HttpClient::TLS_READ_TIMEOUT_S);
        // enableSSL is baked in at setClient() - true only for implicit SSL (port 465)
        ssl_client->setClient(basic_client, implicit_ssl);
        if (start_tls) {
            sendmail_ssl_client = ssl_client;
            smtp                = new SMTPClient(*ssl_client, sendmail_tls_handshake, true);
        } else {
            smtp = new SMTPClient(*ssl_client);
        }
    }

    auto cleanup = [&]() {
        delete smtp;
        sendmail_ssl_client = nullptr;
        delete ssl_client;
        delete basic_client;
    };

    if (!smtp->connect(server, port, String(""), static_cast<SMTPResponseCallback>(nullptr), tls_enabled)) {
        LOG_ERROR("send email connection error: %s", smtp->status().text.c_str());
        cleanup();
        return false;
    }

    if (!smtp->isConnected()) {
        LOG_ERROR("send email connection error: %s", smtp->status().text.c_str());
        cleanup();
        return false;
    }

    // internal/open relays often have no AUTH; empty login means skip it
    if (!login.isEmpty()) {
        smtp->authenticate(login, pass, readymail_auth_password);
        if (!smtp->isAuthenticated()) {
            LOG_ERROR("send email authentication error: %s", smtp->status().text.c_str());
            cleanup();
            return false;
        }
    }

    SMTPMessage & msg = smtp->getMessage();
    msg.headers.add(rfc822_subject, subject);
    msg.headers.add(rfc822_from, sender);
    msg.headers.add(rfc822_to, recp);

    msg.text.body(body);

    // With embedFile function, the html message will send as attachment.
    // if (EMBED_MESSAGE)
    //    msg.html.embedFile(true, "msg.html", embed_message_type_attachment);

    msg.timestamp = time(nullptr);

    success = smtp->send(msg);
    if (!success) {
        LOG_ERROR("send email failed: %s", smtp->status().text.c_str());
    }

    cleanup();
#endif
    return success;
}
#endif

// return string of languages and count
std::string System::languages_string() {
    std::string languages_string = std::to_string(NUM_LANGUAGES) + " languages (";
    for (uint8_t i = 0; i < NUM_LANGUAGES; i++) {
        languages_string += languages[i];
        if (i != NUM_LANGUAGES - 1) {
            languages_string += ",";
        }
    }

    languages_string += ")";
    return languages_string;
}

// add the supported language codes to a JSON array
void System::supported_languages(JsonArray output) {
    for (uint8_t i = 0; i < NUM_LANGUAGES; i++) {
        output.add(languages[i]);
    }
}

// returns last response from MQTT
bool System::command_response(const char * value, const int8_t id, JsonObject output) {
    const auto   response = Mqtt::get_response();
    JsonDocument doc;
    if (DeserializationError::Ok == deserializeJson(doc, response)) {
        for (JsonPair p : doc.as<JsonObject>()) {
            output[p.key()] = p.value();
        }
    } else {
        output["response"] = response;
    }

    return true;
}

// fetch device values
bool System::command_fetch(const char * value, const int8_t id) {
    std::string value_s;
    if (Helpers::value2string(value, value_s)) {
        if (value_s == "all") {
            LOG_INFO("Requesting data from EMS devices");
            EMSESP::fetch_device_values();
        } else if (value_s == F_(boiler)) {
            EMSESP::fetch_device_values_type(EMSdevice::DeviceType::BOILER);
        } else if (value_s == F_(thermostat)) {
            EMSESP::fetch_device_values_type(EMSdevice::DeviceType::THERMOSTAT);
        } else if (value_s == F_(solar)) {
            EMSESP::fetch_device_values_type(EMSdevice::DeviceType::SOLAR);
        } else if (value_s == F_(mixer)) {
            EMSESP::fetch_device_values_type(EMSdevice::DeviceType::MIXER);
        }
    } else {
        EMSESP::fetch_device_values(); // default if no name or id is given
    }

    return true; // always true
}

// mqtt publish
bool System::command_publish(const char * value, const int8_t id) {
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_); // the sensor lists too, Command::call only locks for EMS devices
    std::string                   value_s;
    if (Helpers::value2string(value, value_s)) {
        if (value_s == "ha") {
            EMSESP::publish_all(true); // includes HA
            LOG_INFO("Publishing all data to MQTT, including HA configs");
            return true;
        } else if (value_s == (F_(boiler))) {
            EMSESP::publish_device_values(EMSdevice::DeviceType::BOILER);
            return true;
        } else if (value_s == (F_(thermostat))) {
            EMSESP::publish_device_values(EMSdevice::DeviceType::THERMOSTAT);
            return true;
        } else if (value_s == (F_(solar))) {
            EMSESP::publish_device_values(EMSdevice::DeviceType::SOLAR);
            return true;
        } else if (value_s == (F_(mixer))) {
            EMSESP::publish_device_values(EMSdevice::DeviceType::MIXER);
            return true;
        } else if (value_s == (F_(water))) {
            EMSESP::publish_device_values(EMSdevice::DeviceType::WATER);
            return true;
        } else if (value_s == "other") {
            EMSESP::publish_other_values(); // switch and heat pump
            return true;
        } else if ((value_s == (F_(temperaturesensor))) || (value_s == (F_(analogsensor)))) {
            EMSESP::publish_sensor_values(true);
            return true;
        }
    }

    LOG_INFO("Publishing all data to MQTT");
    EMSESP::publish_all();

    return true;
}

// send message - to system log and MQTT
bool System::command_message(const char * value, const int8_t id, JsonObject output) {
    if (value == nullptr || value[0] == '\0') {
        LOG_WARNING("Message is empty");
        return false; // must have a string value
    }

    // process the message via the Shunting Yard calculator (entity substitution, expressions, optional {url} fetch)
    std::string computed_value = compute(value);
    if (computed_value.empty()) {
        LOG_WARNING("Message result is empty");
        return false;
    }

    LOG_INFO("Message: %s", computed_value.c_str());  // send to log
    Mqtt::queue_publish(F_(message), computed_value); // send to MQTT if enabled
    output["api_data"] = computed_value;              // send to API
    return true;
}

// watch
bool System::command_watch(const char * value, const int8_t id) {
    uint8_t  w = 0xff;
    uint16_t i = Helpers::hextoint(value);
    if (Helpers::value2enum(value, w, FL_(list_watch))) {
        if (w == 0 || EMSESP::watch() == EMSESP::Watch::WATCH_OFF) {
            EMSESP::watch_id(0);
        }

        if (Mqtt::publish_single() && w != EMSESP::watch()) {
            if (Mqtt::publish_single2cmd()) {
                Mqtt::queue_publish("system/watch", EMSESP::system_.enum_format() == ENUM_FORMAT_INDEX ? Helpers::itoa(w) : (FL_(list_watch)[w]));
            } else {
                Mqtt::queue_publish("system_data/watch", EMSESP::system_.enum_format() == ENUM_FORMAT_INDEX ? Helpers::itoa(w) : (FL_(list_watch)[w]));
            }
        }

        EMSESP::watch(w);
        return true;
    } else if (i) {
        if (Mqtt::publish_single() && i != EMSESP::watch_id()) {
            if (Mqtt::publish_single2cmd()) {
                Mqtt::queue_publish("system/watch", Helpers::hextoa(i));
            } else {
                Mqtt::queue_publish("system_data/watch", Helpers::hextoa(i));
            }
        }

        EMSESP::watch_id(i);
        if (EMSESP::watch() == EMSESP::Watch::WATCH_OFF) {
            EMSESP::watch(EMSESP::Watch::WATCH_ON);
        }

        return true;
    }

    return false;
}

void System::store_nvs_values() {
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice) {
            emsdevice->store_nvs();
        }
    }

    EMSESP::analogsensor_.store_counters();
    EMSESP::nvs_.end();
}

// Build up a list of all partitions and their version info
void System::get_partition_info() {
    partition_info_.clear(); // clear existing data

#ifdef EMSESP_STANDALONE
    // dummy data for standalone mode - version, size, install_date in UTC epoch
    partition_info_["app0"]    = {EMSESP_APP_VERSION, 0, 0};
    partition_info_["app1"]    = {"", 0, 0};
    partition_info_["factory"] = {"", 0, 0};
    partition_info_["boot"]    = {"", 0, 0};
#else

    auto current_partition = (const char *)esp_ota_get_running_partition()->label;

    // update the current version and partition name in NVS if not already set
    if (!EMSESP::nvs_.isKey(current_partition) || EMSESP::nvs_.getString(current_partition) != EMSESP_APP_VERSION
        || emsesp::EMSESP::nvs_.getBool(emsesp::EMSESP_NVS_BOOT_NEW_FIRMWARE, true)) {
        EMSESP::nvs_.putBool(emsesp::EMSESP_NVS_BOOT_NEW_FIRMWARE, false);
        EMSESP::nvs_.putString(current_partition, EMSESP_APP_VERSION);
        char c[20];
        snprintf(c, sizeof(c), "d_%s", current_partition);
        auto t = time(nullptr);
        // write timestamp always with new version, if clock is not set, this will be updated with ntp
        EMSESP::nvs_.putULong(c, t);
        LOG_DEBUG("Updated NVS partition due to version found");
    }

    // Loop through all available partitions and update map with the version info pulled from NVS
    // Partitions can be app0, app1, factory, boot
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, nullptr);
    uint64_t                 buffer;

    while (it != nullptr) {
        bool                    is_valid = true;
        const esp_partition_t * part     = esp_partition_get(it);

        if (part->label != nullptr && part->label[0] != '\0') {
            // check if partition is valid and not empty
            esp_partition_read(part, 0, &buffer, 8);
            if (buffer == 0xFFFFFFFFFFFFFFFF) {
                is_valid = false; // skip this partition
            }
        }

#ifdef EMSESP_HAS_RECOVERY
        // the recovery firmware is shown separately
        is_valid = is_valid && !OtaUpdater::isRecoveryPartition(part);
#endif
        // get the version from the NVS store, and add to map
        if (is_valid) {
            PartitionInfo p_info;
            // if there is an entry for this partition in NVS, get it's version from NVS
            if (EMSESP::nvs_.isKey(part->label)) {
                p_info.version = EMSESP::nvs_.getString(part->label).c_str();
            }

            char c[20];
            snprintf(c, sizeof(c), "d_%s", (const char *)part->label);
            time_t d            = EMSESP::nvs_.getULong(c, 0);
            p_info.install_date = d > 1500000000L ? d : 0; // store UTC epoch; formatted to local time at render

            if (!p_info.version.empty()) {
                esp_image_metadata_t meta     = {};
                esp_partition_pos_t  part_pos = {.offset = part->address, .size = part->size};
                if (esp_image_verify(ESP_IMAGE_VERIFY_SILENT, &part_pos, &meta) == ESP_OK) {
                    p_info.size = meta.image_len / 1024; // actual firmware size in KB
                } else {
                    p_info.size = 0;
                }

                partition_info_[part->label] = p_info;
            }
        }

        it = esp_partition_next(it); // loop to next partition
    }

    esp_partition_iterator_release(it);
#endif
}

void System::recovery_installed() {
#ifdef EMSESP_HAS_RECOVERY
    // drop the version info of an EMS-ESP firmware that was in the factory partition before. The recovery reports its
    // own version, but the install date is only known here, as it's not set when flashed over serial
    const esp_partition_t * factory = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
    if (factory != nullptr) {
        char c[20];
        snprintf(c, sizeof(c), "d_%s", factory->label);
        if (EMSESP::nvs_.isKey(factory->label)) {
            EMSESP::nvs_.remove(factory->label);
        }

        const time_t now = time(nullptr);
        if (now > 1500000000L) {
            EMSESP::nvs_.putULong(c, now); // UTC epoch, read by the recovery app. Only if the clock is set (NTP)
        } else if (EMSESP::nvs_.isKey(c)) {
            EMSESP::nvs_.remove(c); // clock not set, the date of the previous firmware is wrong
        }

        partition_info_.erase(factory->label); // on the AsyncTCP task, same as the web handlers reading it
    }
    recovery_official_ = -1;

    LOG_INFO("Recovery firmware v%s installed", recovery_version().c_str());
#endif
}

// the partition info is read by the web handlers on the AsyncTCP task, so the update after a recovery firmware
// download (which runs on the main loop) is deferred to be done there, on the next systemStatus request
void System::recovery_installed_deferred() {
    recovery_installed_pending_ = true;
}

void System::recovery_installed_apply() {
    if (recovery_installed_pending_) {
        recovery_installed_pending_ = false;
        recovery_installed();
    }
}

std::string System::recovery_version() const {
#ifdef EMSESP_HAS_RECOVERY
    esp_app_desc_t desc;
    if (OtaUpdater::isRecoveryPartition(esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr), &desc)) {
        return desc.version;
    }
#endif
    return "";
}

bool System::recovery_official() {
#ifdef EMSESP_HAS_RECOVERY
    // reads the whole image
    if (recovery_official_ < 0) {
        const esp_partition_t * factory = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
        recovery_official_              = OtaUpdater::isOfficialFirmware(factory) ? 1 : 0;
    }
    return recovery_official_ == 1;
#else
    return false;
#endif
}

// set install time/date for the current partition, in UTC
// assumes NTP is connected and working
void System::set_partition_install_date() {
#ifndef EMSESP_STANDALONE
    auto current_partition = (const char *)esp_ota_get_running_partition()->label;
    if (current_partition == nullptr) {
        return; // fail-safe
    }

    char c[20];
    snprintf(c, sizeof(c), "d_%s", current_partition);
    time_t d = EMSESP::nvs_.getULong(c, 0);
    if (d < 1500000000L) {
        LOG_DEBUG("Setting the NTP install date in partition %s", current_partition);
        time_t t = uuid::get_wall_offset_ms() / 1000;
        EMSESP::nvs_.putULong(c, t);
    }
#endif
}

// sets the partition to use on the next restart
bool System::set_partition([[maybe_unused]] const char * partitionname) {
#ifdef EMSESP_STANDALONE
    return true;
#else
    if (partitionname == nullptr) {
        return false;
    }

    // Find the partition by label
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, partitionname);
    if (it == nullptr) {
        LOG_ERROR("Partition '%s' not found", partitionname);
        return false;
    }

    const esp_partition_t * partition = esp_partition_get(it);
    esp_partition_iterator_release(it);

    if (partition == nullptr) {
        LOG_ERROR("Partition '%s' not found", partitionname);
        return false;
    }

    // fails with ESP_ERR_OTA_VALIDATE_FAILED if the image in the partition doesn't pass verification
    esp_err_t err = esp_ota_set_boot_partition(partition);
    if (err != ESP_OK) {
        LOG_ERROR("Can't boot from partition '%s': %s", partitionname, esp_err_to_name(err));
        return false;
    }

#ifdef EMSESP_HAS_RECOVERY
    if (partition->subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY) {
        EMSESP::nvs_.putString(EMSESP_NVS_RECOVERY_REASON, "request");
    }
#endif

    // initiate the restart
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
    return true;
#endif
}

// restart EMS-ESP
void System::system_restart() {
#ifndef EMSESP_STANDALONE
    // a requested restart means the firmware works, so a new one isn't rolled back by restarting within the health check time
    OtaUpdater::confirmRunningApp();
#endif

    LOG_INFO("Restarting EMS-ESP...");

    store_nvs_values(); // save any NVS values

    // flush all the log
    EMSESP::webLogService.loop(); // dump all to web log
    for (int i = 0; i < 10; i++) {
        Shell::loop_all();
        delay(10); // give telnet TCP stack time to transmit
    }

    Serial.flush(); // wait for hardware TX buffer to drain

    Mqtt::disconnect(); // gracefully disconnect MQTT (flushes the DISCONNECT before reboot, needed for QOS1)
    EMSuart::stop();    // stop UART so there is no interference
#ifndef EMSESP_STANDALONE
    if (wipe_fs_) {
        Serial.println(fs_wipe() ? "Filesystem erased" : "Filesystem erase failed");
        Serial.flush();
    }
    delay(500);    // wait 1/2 second
    ESP.restart(); // ka-boom! - this is the only place where the ESP32 restart is called
#endif
}

void System::syslog_init() {
    EMSESP::webSettingsService.read([&](WebSettings & settings) {
        syslog_enabled_       = settings.syslog_enabled;
        syslog_level_         = settings.syslog_level;
        syslog_mark_interval_ = settings.syslog_mark_interval;
        syslog_host_          = settings.syslog_host;
        syslog_port_          = settings.syslog_port;
    });
#ifndef EMSESP_STANDALONE
    if (syslog_enabled_) {
        // start & configure syslog
        // 10 is smaller than one DEBUG/ALL bus burst (about 30 telegrams, two lines each).
        // The queue is PSRAM-backed and drains at one UDP packet per 10 ms at most, so 100 holds
        // the burst until the next quiet period.
        syslog_.maximum_log_messages(100);
        syslog_.log_level((uuid::log::Level)syslog_level_);
        syslog_.mark_interval(syslog_mark_interval_);
        syslog_.destination(syslog_host_.c_str(), syslog_port_);
        syslog_.hostname(hostname());
        EMSESP::logger().info("Starting Syslog service");
    } else {
        if (syslog_.started()) {
            // https://github.com/emsesp/EMS-ESP/issues/496
            EMSESP::logger().info("Stopping Syslog");
            syslog_.loop(); // sends this message, if nothing else is queued
        }
        // also when nothing was ever sent, or it keeps collecting messages
        syslog_.log_level(uuid::log::Level::OFF);
        syslog_.destination(""); // drops the queue
        syslog_.mark_interval(0);
    }

    if (Mqtt::publish_single()) {
        if (Mqtt::publish_single2cmd()) {
            Mqtt::queue_publish("system/syslog", syslog_enabled_ ? (FL_(list_syslog_level)[syslog_level_ + 1]) : "off");
            if (EMSESP::watch_id() == 0 || EMSESP::watch() == 0) {
                Mqtt::queue_publish("system/watch",
                                    EMSESP::system_.enum_format() == ENUM_FORMAT_INDEX ? Helpers::itoa(EMSESP::watch()) : (FL_(list_watch)[EMSESP::watch()]));
            } else {
                Mqtt::queue_publish("system/watch", Helpers::hextoa(EMSESP::watch_id()));
            }

        } else {
            Mqtt::queue_publish("system_data/syslog", syslog_enabled_ ? (FL_(list_syslog_level)[syslog_level_ + 1]) : "off");
            if (EMSESP::watch_id() == 0 || EMSESP::watch() == 0) {
                Mqtt::queue_publish("system_data/watch",
                                    EMSESP::system_.enum_format() == ENUM_FORMAT_INDEX ? Helpers::itoa(EMSESP::watch()) : (FL_(list_watch)[EMSESP::watch()]));
            } else {
                Mqtt::queue_publish("system_data/watch", Helpers::hextoa(EMSESP::watch_id()));
            }
        }
    }
#endif
}

// start or reconfigure modbus
void System::modbus_init() {
    EMSESP::webSettingsService.read([&](WebSettings & settings) {
#ifndef NO_EMSESP_FEATURE_MODBUS
        if (settings.modbus_enabled) {
            if (EMSESP::modbus_ == nullptr) {
                EMSESP::modbus_ = new Modbus;
                EMSESP::modbus_->start(1, settings.modbus_port, settings.modbus_max_clients, settings.modbus_timeout * 1000);
            } else if (settings.modbus_port != modbus_port_ || settings.modbus_max_clients != modbus_max_clients_ || settings.modbus_timeout != modbus_timeout_) {
                EMSESP::modbus_->stop();
                EMSESP::modbus_->start(1, settings.modbus_port, settings.modbus_max_clients, settings.modbus_timeout * 1000);
            }
        } else if (EMSESP::modbus_ != nullptr) {
            EMSESP::modbus_->stop();
            delete EMSESP::modbus_;
            EMSESP::modbus_ = nullptr;
        }
        modbus_enabled_ = settings.modbus_enabled;
#else
        modbus_enabled_ = false; // not in this build
#endif

        modbus_port_        = settings.modbus_port;
        modbus_max_clients_ = settings.modbus_max_clients;
        modbus_timeout_     = settings.modbus_timeout;
    });
}

// read specific major system settings to store locally for faster access
void System::store_settings(WebSettings & settings) {
    rx_gpio_      = settings.rx_gpio;
    tx_gpio_      = settings.tx_gpio;
    pbutton_gpio_ = settings.pbutton_gpio;

    low_clock_      = settings.low_clock;
    board_profile_  = settings.board_profile;
    telnet_enabled_ = settings.telnet_enabled;

    tx_mode_              = settings.tx_mode;
    syslog_enabled_       = settings.syslog_enabled;
    syslog_level_         = settings.syslog_level;
    syslog_mark_interval_ = settings.syslog_mark_interval;
    syslog_host_          = settings.syslog_host;
    syslog_port_          = settings.syslog_port;

    fahrenheit_     = settings.fahrenheit;
    bool_format_    = settings.bool_format;
    bool_dashboard_ = settings.bool_dashboard;
    enum_format_    = settings.enum_format;
    readonly_mode_  = settings.readonly_mode;
    locale_         = settings.locale;
    system_name_    = settings.system_name;
    developer_mode_ = settings.developer_mode;
    disable_reset_  = settings.disable_reset;
    auto_fw_check_  = settings.auto_fw_check;
}

// counts consecutive crashes and falls back to the recovery firmware in the factory partition (16MB boards)
void System::check_crash_loop() {
#ifndef EMSESP_STANDALONE
    if (crash_count_magic_ != CRASH_COUNT_MAGIC) {
        crash_count_magic_ = CRASH_COUNT_MAGIC;
        crash_count_       = 0;
    }

    switch (esp_reset_reason()) {
    case ESP_RST_PANIC:
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
        crash_count_++;
        break;
    default:
        crash_count_ = 0;
        return;
    }

#ifdef EMSESP_HAS_RECOVERY
    Serial.printf("Restarted after a crash (%lu in a row)\n", static_cast<unsigned long>(crash_count_));
    if (crash_count_ < CRASH_LOOP_LIMIT) {
        return;
    }

    const esp_partition_t * factory = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
    if (factory == nullptr) {
        Serial.println("No factory partition, can't fall back to the recovery firmware");
        return;
    }
    if (factory == esp_ota_get_running_partition()) {
        return;
    }

    // fails if the factory partition doesn't hold a valid image, then keep trying the current one
    const esp_err_t err = esp_ota_set_boot_partition(factory);
    if (err == ESP_OK) {
        crash_count_ = 0;
        EMSESP::nvs_.putString(EMSESP_NVS_RECOVERY_REASON, "crash");
        Serial.printf("Crashed %d times in a row, restarting into the %s partition\n", CRASH_LOOP_LIMIT, factory->label);
        Serial.flush();
        esp_restart();
    }
    Serial.printf("Can't fall back to the recovery firmware in the %s partition: %s\n", factory->label, esp_err_to_name(err));
#endif
#endif
}

void System::start_loop_watch() {
#ifndef EMSESP_STANDALONE
    if (loop_stall_magic_ == LOOP_STALL_MAGIC && esp_reset_reason() == ESP_RST_PANIC) {
        LOG_ERROR("Restarted because the main loop was stuck for %lu seconds, see the crash dump", (unsigned long)(LOOP_STALL_MS / 1000));
    }
    loop_stall_magic_ = 0;
    loop_alive_ms_    = loop_watch_now_ms();
    if (loop_watch_) {
        return;
    }

    esp_timer_create_args_t args = {};
    args.callback                = loop_watch_check;
    args.name                    = "loop_watch";
    args.skip_unhandled_events   = true;
    if (esp_timer_create(&args, &loop_watch_) != ESP_OK || esp_timer_start_periodic(loop_watch_, 10 * 1000000ULL) != ESP_OK) {
        LOG_WARNING("Main loop check not started");
    }
#endif
}

void System::loop_alive() {
#ifndef EMSESP_STANDALONE
    loop_alive_ms_ = loop_watch_now_ms();
#endif
}

// once the firmware has run long enough, confirm it to the bootloader so it isn't rolled back
void System::check_firmware_health() {
#ifndef EMSESP_STANDALONE
    if (firmware_healthy_ || uuid::get_uptime_sec() < FIRMWARE_HEALTHY_UPTIME) {
        return;
    }

    firmware_healthy_ = true;
    crash_count_      = 0;
    if (OtaUpdater::confirmRunningApp()) {
        LOG_INFO("New firmware confirmed as working");
    }
#endif
}

// summarises the core dump left in flash by the last crash, see docs/Crash-Dumps.md for decoding it
void System::read_coredump() {
#ifndef EMSESP_STANDALONE
    coredump_ = CoreDump::summary();
    if (!coredump_.empty()) {
        LOG_INFO("Crash dump found: %s", coredump_.c_str());
    }
#endif
}

// Starts up core services
void System::start() {
    get_partition_info(); // get the partition info

#ifndef EMSESP_STANDALONE
    if (crash_count_) {
        LOG_WARNING("Restarted after a crash (%u in a row)", static_cast<unsigned int>(crash_count_));
    }

    const esp_partition_t * invalid = esp_ota_get_last_invalid_partition();
    if (invalid != nullptr) {
        LOG_WARNING("Firmware in partition %s failed to start and was rolled back", invalid->label);
    }

    esp_ota_img_states_t ota_state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &ota_state) == ESP_OK && ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
        LOG_INFO("New firmware, it will be confirmed after running for %u seconds", static_cast<unsigned int>(FIRMWARE_HEALTHY_UPTIME));
    }

    read_coredump();

    if (low_clock_) {
#if CONFIG_IDF_TARGET_ESP32C3
        setCpuFrequencyMhz(80);
#else
        setCpuFrequencyMhz(160);
#endif
    }

    // get current memory values
    fstotal_ = LittleFS.totalBytes() / 1024; // read only once, it takes 500 ms to read
    appused_ = ESP.getSketchSize() / 1024;
    appfree_ = esp_ota_get_running_partition()->size / 1024 - appused_;
    refreshHeapMem(); // refresh free heap and max alloc heap
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
    temperature_sensor_config_t temp_sensor_config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    temperature_sensor_install(&temp_sensor_config, &temperature_handle_);
    temperature_sensor_enable(temperature_handle_);
    temperature_sensor_get_celsius(temperature_handle_, &temperature_);
#endif
#endif

    commands_init();     // console & api commands
    EMSESP::led_.init(); // init LED
    button_init();       // button
    uart_init();         // start UART
    modbus_init();       // start modbus

    EnergyHistory::start(); // LittleFS day/month energy ring (needs FS already mounted)
}

// button single click - does nothing in normal operation
// in debug mode, it will trigger a special healthcheck to test the LED monitoring and sequence_led
void System::button_OnClick(PButton & b) {
    LOG_NOTICE("Button pressed - single click");

#ifdef EMSESP_DEBUG
#ifndef EMSESP_STANDALONE
    listDir("/", 3); // show filesystem
#endif
    // used to test LED monitoring and sequence_led. See system_check() for more details.
    EMSESP::system_.healthcheck(99); // 99 = special trigger
#endif
}

// button double click
// reconnect to AP by removing the SSID from the network settings
// note: in v3.9 this is normal behaviour to fallback to AP if the Wifi or Ethernet connection fails
void System::button_OnDblClick(PButton & b) {
    LOG_NOTICE("Button pressed - double click - reset network");
#ifndef EMSESP_STANDALONE
    // set AP mode to always so will join AP if wifi ssid fails to connect
    EMSESP::esp32React.getAPSettingsService()->update([&](APSettings & apSettings) {
        apSettings.provisionMode = AP_MODE_DISCONNECTED;
        return StateUpdateResult::CHANGED;
    });
    // remove SSID from network settings
    EMSESP::esp32React.getNetworkSettingsService()->update([&](NetworkSettings & networkSettings) {
        networkSettings.ssid = "";
        return StateUpdateResult::CHANGED;
    });
    EMSESP::network_.reconnect(); // reconnect to the network
#endif
}

// button long press, held for BUTTON_LongPressDelay (3000 ms, 3 seconds)
// restart EMS-ESP
void System::button_OnLongPress(PButton & b) {
    if (EMSESP::system_.disable_reset()) {
        LOG_NOTICE("reset disabled, can't boot");
        return;
    }

    LOG_NOTICE("Button pressed - long press - restart EMS-ESP");
    EMSESP::system_.system_restart();
}

// button very long press, held for BUTTON_VLongPressDelay (9500 ms, 9.5 seconds)
// do a factory reset - https://github.com/emsesp/EMS-ESP32/discussions/3427#discussioncomment-19589477
void System::button_OnVLongPress(PButton & b) {
    if (EMSESP::system_.disable_reset()) {
        LOG_NOTICE("reset disabled");
        return;
    }

    LOG_NOTICE("Button pressed - very long press - perform factory reset");
    EMSESP::led_.start_led_fast_flash(5); // Start LED flash timer for 5 seconds, this will automatically restart the device after 5 seconds
}

// push button, debounced by BUTTON_Debounce (40 ms)
void System::button_init() {
#ifndef EMSESP_STANDALONE
    if (!gpio_used_by(pbutton_gpio_, "Button")) {
        LOG_ERROR("Button not started, invalid GPIO %d", pbutton_gpio_);
        return;
    }
    if (!myPButton_.init(pbutton_gpio_, HIGH)) {
        LOG_WARNING("Multi-functional button not detected");
        return;
    }

    LOG_DEBUG("Multi-functional button enabled");

    myPButton_.onClick(BUTTON_Debounce, button_OnClick);
    myPButton_.onDblClick(BUTTON_DblClickDelay, button_OnDblClick);
    myPButton_.onLongPress(BUTTON_LongPressDelay, button_OnLongPress);
    myPButton_.onVLongPress(BUTTON_VLongPressDelay, button_OnVLongPress);
#endif
}

// init UART
void System::uart_init() {
    EMSuart::stop();
    if (!gpio_used_by(rx_gpio_, "UART Rx") || !gpio_used_by(tx_gpio_, "UART Tx")) {
        LOG_ERROR("UART not started, invalid Rx %d or Tx GPIO %d", rx_gpio_, tx_gpio_);
        return;
    }
    LOG_INFO("Starting EMS UART service (Rx GPIO %d, Tx GPIO %d, Tx mode %d)", rx_gpio_, tx_gpio_, tx_mode_);
    EMSuart::start(tx_mode_, rx_gpio_, tx_gpio_); // start UART, GPIOs have already been checked
    EMSESP::txservice_.start();                   // reset counters and send devices request
}

// checks system health and handles LED flashing wizardry
// returns true if the LED flash is active
bool System::loop() {
    // a restart requested from the WebUI is first set to pending, so the WebUI's SystemMonitor can pick it up
    // and show the restart screen before the connection drops. Don't depend on the browser tab staying open though:
    // if nothing has polled the status after a short grace period, go ahead and restart anyway
    if (systemStatus() == SYSTEM_STATUS::SYSTEM_STATUS_PENDING_RESTART) {
        if (pending_restart_start_ == 0) {
            pending_restart_start_ = uuid::get_uptime_ms();
        } else if (uuid::get_uptime_ms() - pending_restart_start_ > PENDING_RESTART_TIMEOUT) {
            LOG_INFO("No WebUI response to pending restart, restarting now");
            systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
        }
    } else {
        pending_restart_start_ = 0;
    }

    // check if we're supposed to do a reset/restart
    if (systemStatus() == SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED) {
        system_restart();
    }

    myPButton_.check(); // check button press
    system_check();     // System health check

    // handle the LED
    if (EMSESP::led_.loop(healthcheck_, myPButton_.button_busy())) {
        return true; // restart is pending, skip the rest of the loop
    }

#ifndef EMSESP_STANDALONE
    // syslog service
    if (syslog_enabled_) {
        syslog_.loop();
    }
#endif

    send_info_mqtt();

    EnergyHistory::loop(); // midnight snapshot of heat-pump energy counters
    TempHistory::loop();   // temperatures for the Dashboard chart

    return false;
}

// send MQTT info topic appended with the version information as JSON, as a retained flag
// this is only done once when the connection is established
void System::send_info_mqtt() {
    static uint8_t  _connection   = 0;
    static uint16_t _mqtt_connect = 0;
    uint8_t         connection    = (EMSESP::network_.ethernet_connected() ? 1 : 0) + (EMSESP::network_.wifi_connected() ? 2 : 0) + (ntp_connected_ ? 4 : 0)
                                    + (EMSESP::network_.has_ipv6() ? 8 : 0);
    // check if connection status has changed, or the broker was reconnected (it may have lost the retained topic)
    if (!Mqtt::connected() || (connection == _connection && Mqtt::connect_count() == _mqtt_connect)) {
        return;
    }

    _connection   = connection;
    _mqtt_connect = Mqtt::connect_count();
    JsonDocument doc;

    doc["version"]          = EMSESP_APP_VERSION;
    doc["recovery_version"] = recovery_version();
    doc["systemName"]       = system_name_.isEmpty() ? "EMS-ESP" : system_name_;

    // if NTP is enabled send the boot_time in local time in ISO 8601 format (eg: 2022-11-15 20:46:38)
    // https://github.com/emsesp/EMS-ESP32/issues/751
    if (time(nullptr) > 1500000000L) {
        char   time_string[25];
        time_t now = uuid::get_wall_offset_ms() / 1000;
        tm     tm_buf;
        strftime(time_string, 25, "%FT%T%z", localtime_r(&now, &tm_buf));
        doc["bootTime"] = time_string;
    }

#ifndef EMSESP_STANDALONE
    if (EMSESP::network_.ethernet_connected()) {
        doc["network"]  = "ethernet";
        doc["hostname"] = ETH.getHostname();
        add_addresses(doc, ETH);
    } else if (EMSESP::network_.wifi_connected()) {
        doc["network"]  = "wifi";
        doc["hostname"] = WiFi.getHostname();
        doc["SSID"]     = WiFi.SSID();
        doc["BSSID"]    = WiFi.BSSIDstr();
        add_addresses(doc, WiFi.STA);
    }
#endif
    Mqtt::queue_publish_retain(F_(info), doc.as<JsonObject>()); // topic called "info" and it's Retained
}

// create the json for heartbeat
void System::heartbeat_json(JsonObject output) {
    switch (EMSESP::bus_status()) {
    case EMSESP::BUS_STATUS_OFFLINE:
        output["bus_status"] = "connecting"; // EMS-ESP is booting...
        break;
    case EMSESP::BUS_STATUS_TX_ERRORS:
        output["bus_status"] = "txerror";
        break;
    case EMSESP::BUS_STATUS_CONNECTED:
        output["bus_status"] = "connected";
        break;
    default:
        output["bus_status"] = "disconnected";
        break;
    }

    output["uptime"]     = uuid::log::format_timestamp_ms(uuid::get_uptime_ms(), 3);
    output["uptime_sec"] = uuid::get_uptime_sec();

    output["rxreceived"] = EMSESP::rxservice_.telegram_count();
    output["rxfails"]    = EMSESP::rxservice_.telegram_error_count();
    output["txreads"]    = EMSESP::txservice_.telegram_read_count();
    output["txwrites"]   = EMSESP::txservice_.telegram_write_count();
    output["txfails"]    = EMSESP::txservice_.telegram_read_fail_count() + EMSESP::txservice_.telegram_write_fail_count();

    if (Mqtt::enabled()) {
        output["mqttcount"]      = Mqtt::publish_count();
        output["mqttfails"]      = Mqtt::publish_fails();
        output["mqttreconnects"] = Mqtt::connect_count();
    }
#ifndef EMSESP_STANDALONE
    if (syslog_enabled_) {
        output["syslogcount"] = syslog_count();
        output["syslogfails"] = syslog_fails();
    }
#endif
    output["apicalls"] = WebAPIService::api_count(); // + WebAPIService::api_fails();
    output["apifails"] = WebAPIService::api_fails();
    if (WriteLimiter::instance().skipped() || WriteLimiter::instance().limited()) {
        output["writesskipped"] = WriteLimiter::instance().skipped();
        output["writeslimited"] = WriteLimiter::instance().limited();
    }

    if (EMSESP::sensor_enabled() || EMSESP::analog_enabled()) {
        output["sensorreads"] = EMSESP::temperaturesensor_.reads() + EMSESP::analogsensor_.reads();
        output["sensorfails"] = EMSESP::temperaturesensor_.fails() + EMSESP::analogsensor_.fails();
    }

#ifndef EMSESP_STANDALONE
    output["freemem"]   = getHeapMem();
    output["max_alloc"] = getMaxAllocMem();
    // All-time low watermark of free internal heap (KB). Unlike freemem
    // (sampled now), this captures the worst transient dip since boot -
    // the actual metric to watch when measuring the effect of transient
    // allocation optimisations (e.g. JsonDocument on PSRAM).
    output["min_free"] = getMinFreeMem();
#endif
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
    output["temperature"] = (int)temperature_;
#endif

#ifndef EMSESP_STANDALONE
    if (!EMSESP::network_.ethernet_connected()) {
        int8_t rssi              = WiFi.RSSI();
        output["rssi"]           = rssi;
        output["wifistrength"]   = wifi_quality(rssi);
        output["wifireconnects"] = EMSESP::network_.getNetworkReconnects();
    }
#endif

    // see if there is a newer version available
    if (EMSESP::webStatusService.versions_cache_valid()) {
        output["upgradeable"] = EMSESP::webStatusService.current_upgradeable();
    }
}

// send periodic MQTT message with system information
void System::send_heartbeat() {
    refreshHeapMem(); // refresh free heap and max alloc heap

    JsonDocument doc;
    JsonObject   json = doc.to<JsonObject>();

    heartbeat_json(json);
    Mqtt::queue_publish(F_(heartbeat), json); // send to MQTT with retain off. This will add to MQTT queue.
}

// check health of system, done every 5 seconds
void System::system_check() {
    uint32_t current_uptime = uuid::get_uptime();
    if (!last_system_check_ || ((uint32_t)(current_uptime - last_system_check_) >= SYSTEM_CHECK_FREQUENCY)) {
        last_system_check_ = current_uptime;

        check_firmware_health();

#ifndef EMSESP_STANDALONE
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
        temperature_sensor_get_celsius(temperature_handle_, &temperature_);
#endif
#endif

#ifdef EMSESP_PINGTEST
        static uint64_t ping_count = 0;
        LOG_NOTICE("Ping test, #%d", ping_count++);
#endif

        if (healthcheck_ != 99) { // skip if we're testing
            // check if we have a valid network connection
            healthcheck_ = (healthcheck_ & ~HEALTHCHECK_NO_NETWORK) | (EMSESP::network_.network_connected() ? 0 : HEALTHCHECK_NO_NETWORK);

            // check if we have a bus connection
            healthcheck_ = (healthcheck_ & ~HEALTHCHECK_NO_BUS) | (EMSbus::bus_connected() ? 0 : HEALTHCHECK_NO_BUS);
        } else {
            LOG_DEBUG("Healthcheck: testing mode");
            healthcheck_ = 0; // make it all look healthy - this is temporary for one cycle
        }

        // see if the healthcheck state has changed, if so send out the new heartbeat
        static uint8_t last_healthcheck_ = 0;
        if (healthcheck_ != last_healthcheck_) {
            last_healthcheck_ = healthcheck_;
            EMSESP::system_.send_heartbeat();
        }
    }
}

// commands - takes static function pointers
// can be called via Console using 'call system <cmd>'
void System::commands_init() {
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(read), MAKE_CF_CB_STATIC(System::command_read), FL_(read_cmd), CommandFlag::ADMIN_ONLY);
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(send), MAKE_CF_CB_STATIC(System::command_send), FL_(send_cmd), CommandFlag::ADMIN_ONLY);
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(fetch), MAKE_CF_CB_STATIC(System::command_fetch), FL_(fetch_cmd), CommandFlag::ADMIN_ONLY);
#ifndef NO_EMSESP_FEATURE_MAIL
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(sendmail), MAKE_CF_CB_STATIC(System::command_sendmail), FL_(sendmail_cmd), CommandFlag::ADMIN_ONLY);
#endif
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(restart), MAKE_CF_CB_STATIC(System::command_restart), FL_(restart_cmd), CommandFlag::ADMIN_ONLY);
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(format), MAKE_CF_CB_STATIC(System::command_format), FL_(format_cmd), CommandFlag::ADMIN_ONLY);
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(coredump), MAKE_CF_CB_STATIC(System::command_coredump), FL_(coredump_cmd), CommandFlag::ADMIN_ONLY);
    if (GATEWAY_PUBLIC_KEYS.size()) {
        Command::add_json(EMSdevice::DeviceType::SYSTEM, F_(gatewaycert), System::command_gatewaycert, FL_(gatewaycert_cmd), CommandFlag::ADMIN_ONLY);
    }
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(txpause), MAKE_CF_CB_STATIC(System::command_txpause), FL_(txpause_cmd), CommandFlag::ADMIN_ONLY);
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(led), MAKE_CF_CB_STATIC(System::command_led), FL_(led_cmd), CommandFlag::ADMIN_ONLY);
    Command::add(EMSdevice::DeviceType::SYSTEM, F_(watch), MAKE_CF_CB_STATIC(System::command_watch), FL_(watch_cmd));
    Command::add_json(EMSdevice::DeviceType::SYSTEM, F_(message), System::command_message, FL_(message_cmd));
    // read is open (MQTT/API); reset is gated inside EnergyHistory::command with caller_is_admin()
    Command::add_json(EMSdevice::DeviceType::SYSTEM, F_(history), EnergyHistory::command, FL_(history_cmd));
#if defined(EMSESP_TEST)
    Command::add(EMSdevice::DeviceType::SYSTEM, ("test"), MAKE_CF_CB_STATIC(System::command_test), FL_(test_cmd));
#endif

    // these commands will return data in JSON format
    Command::add_json(EMSdevice::DeviceType::SYSTEM, F("response"), System::command_response, FL_(commands_response));

    // MQTT subscribe "ems-esp/system/#"
    Mqtt::subscribe(EMSdevice::DeviceType::SYSTEM, "system/#");
}

// Return the quality (Received Signal Strength Indicator) of the WiFi network as a %
//  High quality: 90% ~= -55dBm
//  Medium quality: 50% ~= -75dBm
//  Low quality: 30% ~= -85dBm
//  Unusable quality: 8% ~= -96dBm
int8_t System::wifi_quality(int8_t dBm) {
    if (dBm <= -100) {
        return 0;
    }

    if (dBm >= -50) {
        return 100;
    }

    return 2 * (dBm + 100);
}

// print users to console
void System::show_users(uuid::console::Shell & shell) {
    if (!shell.has_flags(CommandFlags::ADMIN)) {
        shell.printfln("Unauthorized. You need to be an admin to view users.");
        return;
    }

    shell.printfln("Users:");

#ifndef EMSESP_STANDALONE
    EMSESP::esp32React.getSecuritySettingsService()->read([&](SecuritySettings & securitySettings) {
        for (const User & user : securitySettings.users) {
            shell.printfln(" username: %s, is_admin: %s", user.username.c_str(), user.admin ? ("yes") : ("no"));
        }
    });
#endif

    shell.println();
}

#ifndef EMSESP_STANDALONE
// tasks with a fixed stack in internal RAM, besides the loop task, whose high-water mark is shown to size them
static constexpr const char * STACK_TASKS[] = {"async_tcp", "mqttclient", "uart_event_task", "command_task"};
#endif

// shell command 'show system'
void System::show_system(uuid::console::Shell & shell) {
    refreshHeapMem(); // refresh free heap and max alloc heap

    shell.println();
    shell.println("System:");
    shell.printfln(" Version: %s", EMSESP_APP_VERSION);
    shell.printfln(" Build: %s", official_build() ? "official" : "custom");
    shell.printfln(" System name: %s", system_name().c_str());
#ifndef EMSESP_STANDALONE
    shell.printfln(" Platform: %s (%s)", EMSESP_PLATFORM, ESP.getChipModel());
    shell.printfln(" Model: %s", getBBQKeesGatewayDetails().c_str());
    if (gateway_status()[0]) {
        shell.printfln(" Gateway: %s %s", gateway_status(), gateway_model());
    }
#endif
    shell.printfln(" Language: %s", locale().c_str());
    shell.printfln(" Board profile: %s", board_profile().c_str());
    shell.printfln(" Uptime: %s", uuid::log::format_timestamp_ms(uuid::get_uptime_ms(), 3).c_str());
#ifndef EMSESP_STANDALONE
    // https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/misc_system_api.html
    unsigned char mac_base[6] = {0};
    esp_efuse_mac_get_default(mac_base);
    esp_read_mac(mac_base, ESP_MAC_WIFI_STA);
    shell.printfln(" Base MAC Address: %02X:%02X:%02X:%02X:%02X:%02X", mac_base[0], mac_base[1], mac_base[2], mac_base[3], mac_base[4], mac_base[5]);

    shell.printfln(" SDK version: %s", ESP.getSdkVersion());
    shell.printfln(" CPU frequency: %lu MHz", ESP.getCpuFreqMHz());
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
    shell.printfln(" CPU temperature: %d °C", (int)temperature());
#endif

    // Memory
    shell.println(" Memory:");
#ifndef EMSESP_STANDALONE
    // Free heap = current; Min free = all-time low watermark (lowest free
    // heap has ever been since boot). Min free is the actual metric that
    // reflects optimisations targeting transient peaks (publishes, /api/system,
    // TLS handshakes). If transient peaks are reduced, min_free goes up.
    shell.printfln("  Free heap/Max alloc/Min free: %lu KB / %lu KB / %lu KB", getHeapMem(), getMaxAllocMem(), getMinFreeMem());
    // Largest contiguous free block of *internal* SRAM. Network stack
    // (LwIP/mbedTLS/AsyncTCP) and JSON output allocations need this to be
    // healthy - total free heap can look fine while this collapses due to
    // fragmentation. Compare before and after a big API call or MQTT publish.
    shell.printfln("  Internal heap free/largest block: %u KB / %u KB",
                   heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024,
                   heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024);
    // Lowest the loop task's stack has ever been since boot. EMSESP::loop() runs the blocking HTTP
    // client and all the JSON work on this task, and a TLS handshake alone can want several KB
    TaskHandle_t loop_task = xTaskGetHandle("loopTask");
    if (loop_task != nullptr) {
        shell.printfln("  Loop task stack min free/total: %u / %u bytes",
                       (unsigned)uxTaskGetStackHighWaterMark(loop_task),
                       (unsigned)getArduinoLoopTaskStackSize());
    }
    // the same for the other tasks with a fixed stack in internal RAM, to see which can be made smaller
    std::string stacks;
    for (const char * name : STACK_TASKS) {
        TaskHandle_t task = xTaskGetHandle(name);
        if (task != nullptr) {
            stacks += std::string("  ") + name + " " + std::to_string(uxTaskGetStackHighWaterMark(task));
        }
    }
    if (!stacks.empty()) {
        shell.printfln("  Task stack min free (bytes):%s", stacks.c_str());
    }
#endif
    shell.printfln("  App used/free: %lu KB / %lu KB", appUsed(), appFree());
    uint32_t FSused = LittleFS.usedBytes() / 1024;
    shell.printfln("  FS used/free: %lu KB / %lu KB", FSused, FStotal() - FSused);
    shell.printfln("  Flash size: %lu KB", ESP.getFlashChipSize() / 1024);
    if (PSram()) {
#ifndef EMSESP_STANDALONE
        shell.printfln("  PSRAM size/free/largest block: %lu KB / %lu KB / %u KB",
                       PSram(),
                       ESP.getFreePsram() / 1024,
                       heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) / 1024);
#else
        shell.printfln("  PSRAM size/free: %lu KB / %lu KB", PSram(), ESP.getFreePsram() / 1024);
#endif
    } else {
        shell.printfln("  PSRAM: not available");
    }

    // GPIOs
    shell.println(" GPIOs:");
    const auto gpios = snapshot_gpios();
    shell.printf("  allowed:");
    for (const auto & gpio : gpios.valid) {
        shell.printf(" %d", gpio);
    }

    shell.printfln(" [total %d]", gpios.valid.size());
    shell.printf("  in use:");
    auto sorted_gpios = gpios.used;
    std::sort(sorted_gpios.begin(), sorted_gpios.end(), [](const GpioUsage & a, const GpioUsage & b) { return a.pin < b.pin; });
    for (const auto & gpio : sorted_gpios) {
        shell.printf(" %d(%s)", gpio.pin, gpio.source.c_str());
    }

    shell.printfln(" [total %d]", gpios.used.size());
    auto available = available_gpios();
    shell.printf("  available:");
    for (const auto & gpio : available) {
        shell.printf(" %d", gpio);
    }

    shell.printfln(" [total %d]", available.size());
    // List all partitions and their version info
    shell.println(" Partitions:");
#ifndef EMSESP_STANDALONE
    const esp_partition_t * running       = esp_ota_get_running_partition();
    const esp_partition_t * boot          = esp_ota_get_boot_partition();
    const char *            running_label = running ? running->label : "";
    const char *            boot_label    = boot ? boot->label : "";
#else
    const char * running_label = "";
    const char * boot_label    = "";
#endif
    bool boot_listed = false;
    for (const auto & partition : partition_info_) {
        if (partition.second.version.empty()) {
            continue; // no version, empty string
        }

        std::string installed;
        if (partition.second.install_date > 0) {
            char   time_string[25];
            time_t d = partition.second.install_date;
            tm     tm_buf;
            strftime(time_string, sizeof(time_string), "%FT%T", localtime_r(&d, &tm_buf));
            installed = std::string(", installed on ") + time_string;
        }

        const bool is_running = strcmp(running_label, partition.first.c_str()) == 0;
        const bool is_boot    = strcmp(boot_label, partition.first.c_str()) == 0;
        if (is_boot) {
            boot_listed = true;
        }

        const char * mark = is_running && is_boot ? "** active, boot **" : is_running ? "** active **" : is_boot ? "** boot **" : "";
        shell.printfln("  %s: v%s (%d KB%s) %s", partition.first.c_str(), partition.second.version.c_str(), partition.second.size, installed.c_str(), mark);
    }
#ifndef EMSESP_STANDALONE
#ifdef EMSESP_HAS_RECOVERY
    // 16MB boards: factory ("boot") holds the recovery app and is omitted from partition_info_
    {
        const esp_partition_t * factory = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
        esp_app_desc_t          desc;
        if (OtaUpdater::isRecoveryPartition(factory, &desc)) {
            const bool is_running = running && factory == running;
            const bool is_boot    = boot && factory == boot;
            if (is_boot) {
                boot_listed = true;
            }

            int                  size_kb  = 0;
            esp_image_metadata_t meta     = {};
            esp_partition_pos_t  part_pos = {.offset = factory->address, .size = factory->size};
            if (esp_image_verify(ESP_IMAGE_VERIFY_SILENT, &part_pos, &meta) == ESP_OK) {
                size_kb = static_cast<int>(meta.image_len / 1024);
            }

            const char * mark = is_running && is_boot ? "** active, boot **" : is_running ? "** active **" : is_boot ? "** boot **" : "";
            shell.printfln("  %s: Recovery v%s (%d KB) %s", factory->label, desc.version, size_kb, mark);
        }
    }
#endif
    // recovery/factory is omitted from partition_info_, still show it if it's the boot target
    if (!boot_listed && boot_label[0] != '\0') {
        shell.printfln("  %s: ** boot **", boot_label);
    }
#endif
// List all NVS values
#ifndef EMSESP_STANDALONE
    shell.println(" NVS values:");
    const char *   nvs_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, "nvs1") ? "nvs1" : "nvs"; // nvs1 is on 16MBs
    nvs_iterator_t it       = nullptr;
    esp_err_t      err      = nvs_entry_find(nvs_part, "ems-esp", NVS_TYPE_ANY, &it);
    while (err == ESP_OK) {
        nvs_entry_info_t info;
        nvs_entry_info(it, &info);
        shell.printf("  %s", info.key);
        // also print the value depending on the type
        switch (info.type) {
        case NVS_TYPE_I8:
            shell.printfln(" = %d", (int)EMSESP::nvs_.getChar(info.key));
            break;
        case NVS_TYPE_U8:
            shell.printfln(" = %u", (unsigned int)EMSESP::nvs_.getUChar(info.key));
            break;
        case NVS_TYPE_I32:
            shell.printfln(" = %d", (int)EMSESP::nvs_.getInt(info.key));
            break;
        case NVS_TYPE_U32:
            shell.printfln(" = %u", (unsigned int)EMSESP::nvs_.getUInt(info.key));
            break;
        case NVS_TYPE_I64:
            shell.printfln(" = %lld", (long long)EMSESP::nvs_.getLong64(info.key));
            break;
        case NVS_TYPE_U64:
            shell.printfln(" = %llu", (unsigned long long)EMSESP::nvs_.getULong64(info.key));
            break;
        case NVS_TYPE_BLOB:
            shell.printfln(" = %f", EMSESP::nvs_.getDouble(info.key)); // bytes used for double values
            break;
        case NVS_TYPE_STR:
            shell.printfln(" = %s", EMSESP::nvs_.getString(info.key).c_str());
            break;
        default:
            shell.printfln(" = unknown");
            break;
        }

        err = nvs_entry_next(&it);
    }

    if (it != nullptr) {
        nvs_release_iterator(it); // just in case
    }

    if (err == ESP_OK) {
        shell.println();
    }
#endif

    shell.println();
    shell.println("Network:");
    switch (WiFi.status()) {
    case WL_IDLE_STATUS:
        shell.printfln(" WiFi Status: Idle");
        break;

    case WL_NO_SSID_AVAIL:
        shell.printfln(" WiFi Status: Network not found");
        break;

    case WL_SCAN_COMPLETED:
        shell.printfln(" WiFi Status: Network scan complete");
        break;

    case WL_CONNECTED:
        shell.printfln(" WiFi Status: Connected");
        shell.printfln(" SSID: %s", WiFi.SSID().c_str());
        shell.printfln(" BSSID: %s", WiFi.BSSIDstr().c_str());
        shell.printfln(" RSSI: %d dBm (%d %%)", WiFi.RSSI(), wifi_quality(WiFi.RSSI()));
        char result[10];
        shell.printfln(" TxPower: %s dBm", Helpers::render_value(result, static_cast<int>(WiFi.getTxPower()) / 4.0, 1));
        shell.printfln(" MAC address: %s", WiFi.macAddress().c_str());
        shell.printfln(" Hostname: %s", WiFi.getHostname());
        show_addresses(shell, WiFi.STA);
        break;

    case WL_CONNECT_FAILED:
        shell.printfln(" WiFi Network: Connection failed");
        break;

    case WL_CONNECTION_LOST:
        shell.printfln(" WiFi Network: Connection lost");
        break;

    case WL_DISCONNECTED:
        shell.printfln(" WiFi Network: Disconnected");
        break;

    // case WL_NO_SHIELD:
    default:
        shell.printfln(" WiFi MAC address: %s", WiFi.macAddress().c_str());
        shell.printfln(" WiFi Network: not connected");
        break;
    }

    // show the Ethernet state, and the details when it's actually up
    const char * ethernet_status = EMSESP::network_.ethernet_status();
    if (ethernet_status != nullptr) {
        shell.printfln(" Ethernet Status: %s", ethernet_status);
    }

    if (EMSESP::network_.ethernet_connected()) {
        shell.printfln(" Ethernet MAC address: %s", ETH.macAddress().c_str());
        shell.printfln(" Hostname: %s", ETH.getHostname());
        show_addresses(shell, ETH);
    }

    // show AP is connected
    if (EMSESP::network_.ap_connected()) {
        shell.printfln(" AP Status: connected");
    }

    shell.println();
    shell.println("Syslog:");
    if (!syslog_enabled_) {
        shell.printfln(" Syslog: disabled");
    } else {
        shell.printfln(" Syslog: %s", syslog_.started() ? "started" : "stopped");
        shell.print(" ");
        shell.printfln(F_(host_fmt), !syslog_host_.isEmpty() ? syslog_host_.c_str() : F_(unset));
        shell.printfln(" IP: %s", uuid::printable_to_string(syslog_.ip()).c_str());
        shell.print(" ");
        shell.printfln(F_(port_fmt), syslog_port_);
        shell.print(" ");
        shell.printfln(F_(log_level_fmt), uuid::log::format_level_lowercase(static_cast<uuid::log::Level>(syslog_level_)));
        shell.print(" ");
        shell.printfln(F_(mark_interval_fmt), syslog_mark_interval_);
        shell.printfln(" Queued: %d", syslog_.queued());
    }

    shell.println();
#endif
}

// see if there is a restore of an older settings file that needs to be applied
// note there can be only one file at a time
// called at boot before any services load their settings, returns true if system settings files were restored
bool System::check_restore() {
    bool settings_restored = false; // true if system settings files were restored

#ifndef EMSESP_STANDALONE
    File new_file = LittleFS.open(TEMP_FILENAME_PATH);
    if (new_file) {
        JsonDocument         jsonDocument(PSRAM_DOC);
        DeserializationError error = deserializeJson(jsonDocument, new_file);
        if (error == DeserializationError::Ok && jsonDocument.is<JsonObject>()) {
            JsonObject input = jsonDocument.as<JsonObject>();
            // see what type of file it is, either settings or customization. anything else is ignored
            std::string settings_type = input["type"];
            LOG_INFO("Restoring '%s' settings...", settings_type.c_str());

            // system backup, which is a consolidated json object with all the settings files
            if (settings_type == "systembackup") {
                settings_restored  = true;
                JsonArray sections = input["systembackup"].as<JsonArray>();
                for (JsonObject section : sections) {
                    std::string section_type = section["type"];
                    LOG_DEBUG("Restoring '%s' section...", section_type.c_str());
                    if (section_type == "settings") {
                        saveSettings(NETWORK_SETTINGS_FILE, section);
                        saveSettings(AP_SETTINGS_FILE, section);
                        saveSettings(MQTT_SETTINGS_FILE, section);
                        saveSettings(NTP_SETTINGS_FILE, section);
                        saveSettings(SECURITY_SETTINGS_FILE, section);

                        // keeps its version, so check_upgrade() migrates it after the restart
                        saveSettings(EMSESP_SETTINGS_FILE, section);
                    }

                    if (section_type == "commands") {
                        saveSettings(EMSESP_COMMANDS_FILE, section);
                    }

                    if (section_type == "profiles") {
                        saveSettings(EMSESP_PROFILES_FILE, section);
                    }

                    if (section_type == "alerts") {
                        saveSettings(EMSESP_ALERTS_FILE, section);
                    }

#ifndef NO_EMSESP_FEATURE_PRICE
                    if (section_type == "price") {
                        saveSettings(EMSESP_PRICE_SETTINGS_FILE, section);
                    }

                    if (section_type == "scenarios") {
                        saveSettings(EMSESP_SCENARIOS_FILE, section);
                    }
#endif

                    if (section_type == "schedule") {
                        saveSettings(EMSESP_SCHEDULER_FILE, section);
                    }

                    if (section_type == "customizations") {
                        saveSettings(EMSESP_CUSTOMIZATION_FILE, section);
                    }

                    if (section_type == "entities") {
                        saveSettings(EMSESP_CUSTOMENTITY_FILE, section);
                    }

                    if (section_type == "modules") {
                        saveSettings(EMSESP_MODULES_FILE, section);
                    }

                    if (section_type == "viewlevels") {
                        // replaced, not merged: merged places could put two sensors at one pipe
                        if (section["ViewLevels"].is<JsonObject>() && JsonFile::write(LittleFS, EMSESP_VIEWLEVELS_FILE, section["ViewLevels"])) {
                            LOG_INFO("View levels restored");
                        } else {
                            LOG_ERROR("Failed to restore the view levels");
                        }
                    }

                    if (section_type == "customSupport") {
                        // it's a custom support, extract json and write to /config/customSupport.json file
                        if (JsonFile::write(LittleFS, EMSESP_CUSTOMSUPPORT_FILE, section["data"])) {
                            LOG_INFO("Custom support file updated");
                        } else {
                            LOG_ERROR("Failed to save custom support file");
                        }
                    }

                    if (section_type == "nvs") {
                        // Restore NVS values
                        JsonArray nvs_entries = section["nvs"].as<JsonArray>();
                        for (JsonObject entry : nvs_entries) {
                            std::string key  = entry["key"] | "";
                            int         type = entry["type"] | NVS_TYPE_ANY;
                            if (SettingsSecrets::is_private_nvs_key(key.c_str())) {
                                continue;
                            }

                            switch (type) {
                            case NVS_TYPE_I8:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    int8_t v = entry["value"];
                                    EMSESP::nvs_.putChar(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %d", key.c_str(), v);
                                }

                                break;
                            case NVS_TYPE_U8:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    uint8_t v = entry["value"];
                                    EMSESP::nvs_.putUChar(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %d", key.c_str(), v);
                                }

                                break;
                            case NVS_TYPE_I32:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    int32_t v = entry["value"];
                                    EMSESP::nvs_.putInt(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %ld", key.c_str(), (long)v);
                                }

                                break;
                            case NVS_TYPE_U32:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    uint32_t v = entry["value"];
                                    EMSESP::nvs_.putUInt(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %lu", key.c_str(), (unsigned long)v);
                                }

                                break;
                            case NVS_TYPE_I64:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    int64_t v = entry["value"];
                                    EMSESP::nvs_.putLong64(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %lld", key.c_str(), (long long)v);
                                }

                                break;
                            case NVS_TYPE_U64:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    uint64_t v = entry["value"];
                                    EMSESP::nvs_.putULong64(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %llu", key.c_str(), (unsigned long long)v);
                                }

                                break;
                            case NVS_TYPE_BLOB:
                                // used for double values
                                if (entry["value"].is<JsonVariantConst>()) {
                                    double v = entry["value"];
                                    EMSESP::nvs_.putDouble(key.c_str(), v);
                                    LOG_DEBUG("Restored NVS value: %s = %f", key.c_str(), v);
                                }

                                break;
                            case NVS_TYPE_STR:
                            case NVS_TYPE_ANY:
                            default:
                                if (entry["value"].is<JsonVariantConst>()) {
                                    std::string v = entry["value"];
                                    EMSESP::nvs_.putString(key.c_str(), v.c_str());
                                    LOG_DEBUG("Restored NVS value: %s = %s", key.c_str(), v.c_str());
                                }

                                break;
                            }
                        }
                    }
                }
            }

            // It's a single settings file. Parse each section separately
            else if (settings_type == "settings") {
                settings_restored = saveSettings(NETWORK_SETTINGS_FILE, input);
                settings_restored |= saveSettings(AP_SETTINGS_FILE, input);
                settings_restored |= saveSettings(MQTT_SETTINGS_FILE, input);
                settings_restored |= saveSettings(NTP_SETTINGS_FILE, input);
                settings_restored |= saveSettings(SECURITY_SETTINGS_FILE, input);
                settings_restored |= saveSettings(EMSESP_SETTINGS_FILE, input);
            } else if (settings_type == "customizations") {
                saveSettings(EMSESP_CUSTOMIZATION_FILE, input);
            } else if (settings_type == "schedule") {
                saveSettings(EMSESP_SCHEDULER_FILE, input);
            } else if (settings_type == "entities") {
                saveSettings(EMSESP_CUSTOMENTITY_FILE, input);
            } else if (settings_type == "customSupport") {
                // it's a custom support file - save it to /config
                new_file.close();
                if (LittleFS.rename(TEMP_FILENAME_PATH, EMSESP_CUSTOMSUPPORT_FILE)) {
                    LOG_INFO("Custom support file stored");
                    return false;
                } else {
                    LOG_ERROR("Failed to save custom support file");
                }
            } else {
                LOG_ERROR("Unrecognized file uploaded");
            }
        } else {
            LOG_ERROR("Unrecognized file uploaded, not json.");
        }

        // close (just in case) and remove the temp file
        new_file.close();
        LittleFS.remove(TEMP_FILENAME_PATH);
    }
#endif

    return settings_restored;
}

// handle upgrades from previous versions
// this function will not be called on a clean install, with no settings files yet created
// returns true if we need a reboot
bool System::check_upgrade() {
    bool        missing_version = true;
    std::string settingsVersion;

    // fetch current version from settings file
    EMSESP::webSettingsService.read([&](WebSettings const & settings) { settingsVersion = settings.version.c_str(); });

    // see if we're missing a version, will be < 3.5.0b13 from Dec 23 2022
    missing_version = (settingsVersion.empty() || (settingsVersion.length() < 5));
    if (missing_version) {
        LOG_WARNING("No version information found. Assuming version 3.5.0");
        settingsVersion = "3.5.0"; // this was the last stable version without version info
    }

    FirmwareVersion settings_version(settingsVersion);
    FirmwareVersion this_version(EMSESP_APP_VERSION);

    std::string settings_version_type = settings_version.prerelease().empty() ? "" : ("-" + settings_version.prerelease());
    std::string this_version_type     = this_version.prerelease().empty() ? "" : ("-" + this_version.prerelease());
    bool        save_version          = true;
    bool        reboot_required       = false;

    LOG_DEBUG("Checking for version upgrades from v%d.%d.%d%s",
              settings_version.major(),
              settings_version.minor(),
              settings_version.patch(),
              settings_version_type.c_str());

    // compare versions
    if (this_version > settings_version) {
        // we need to do an upgrade
        if (missing_version) {
            LOG_NOTICE("Upgrading to version %d.%d.%d%s", this_version.major(), this_version.minor(), this_version.patch(), this_version_type.c_str());
        } else {
            LOG_NOTICE("Upgrading from version %d.%d.%d%s to %d.%d.%d%s",
                       settings_version.major(),
                       settings_version.minor(),
                       settings_version.patch(),
                       settings_version_type.c_str(),
                       this_version.major(),
                       this_version.minor(),
                       this_version.patch(),
                       this_version_type.c_str());
        }

        // if we're coming from 3.4.4 or 3.5.0b14 which had no version stored then we need to apply new settings
        if (missing_version) {
            LOG_INFO("Upgrade: setting MQTT Entity ID format to older v3.4 format (0)");
            EMSESP::esp32React.getMqttSettingsService()->update([&](MqttSettings & mqttSettings) {
                mqttSettings.entity_format = Mqtt::entityFormat::SINGLE_LONG; // use old Entity ID format from v3.4
                return StateUpdateResult::CHANGED;
            });
        } else if (settings_version.major() == 3 && settings_version.minor() <= 6) {
            EMSESP::esp32React.getMqttSettingsService()->update([&](MqttSettings & mqttSettings) {
                if (mqttSettings.entity_format == 1) {
                    mqttSettings.entity_format = Mqtt::entityFormat::SINGLE_OLD; // use old Entity ID format from v3.6
                    LOG_INFO("Upgrade: setting MQTT Entity ID format to v3.6 format (3)");
                    return StateUpdateResult::CHANGED;
                } else if (mqttSettings.entity_format == 2) {
                    mqttSettings.entity_format = Mqtt::entityFormat::MULTI_OLD; // use old Entity ID format from v3.6
                    LOG_INFO("Upgrade: setting MQTT Entity ID format to v3.6 format (4)");
                    return StateUpdateResult::CHANGED;
                }

                return StateUpdateResult::UNCHANGED;
            });
        }

        // changes pre < v3.7.0
        if (settings_version.major() == 3 && settings_version.minor() < 7) {
            // network changes
            // 1) WiFi Tx Power is now using the value * 4 (was 20)
            // 2) WiFi sleep is now off by default (was on)
            EMSESP::esp32React.getNetworkSettingsService()->update([&](NetworkSettings & networkSettings) {
                auto changed = StateUpdateResult::UNCHANGED;
                if (networkSettings.tx_power == 20) {
                    networkSettings.tx_power = WIFI_POWER_19_5dBm; // use 19.5 as we don't have 20 anymore
                    LOG_INFO("Upgrade: setting WiFi TX Power to Auto");
                    changed = StateUpdateResult::CHANGED;
                }

                if (networkSettings.nosleep != true) {
                    networkSettings.nosleep = true;
                    LOG_INFO("Upgrade: disabling WiFi nosleep");
                    changed = StateUpdateResult::CHANGED;
                }

                return changed;
            });
            EMSESP::network_.reconnect();
        }

        // capture the raw Scheduler file now, before any upgrade step below rewrites it in the new format.
        // it's needed further down to migrate the pre-v3.9.0-dev.12 inline command format into the Commands Service
#ifndef EMSESP_STANDALONE
        JsonDocument oldScheduleDoc(PSRAM_DOC);
        {
            File schedulerFile = LittleFS.open(EMSESP_SCHEDULER_FILE);
            if (schedulerFile) {
                deserializeJson(oldScheduleDoc, schedulerFile);
                schedulerFile.close();
            }
        }
#endif

        // changes going to v3.9+ from an 3.8.x or earlier
        if (settings_version.major() == 3 && settings_version.minor() < 9) {
#ifndef EMSESP_STANDALONE
            // Scheduler name is now mandatory, update FS if name is empty
            uint8_t i                = 0;
            bool    schedule_changed = false;
            EMSESP::webSchedulerService.update([&](WebScheduler & scheduler) {
                for (ScheduleItem & scheduleItem : scheduler.scheduleItems) {
                    if (scheduleItem.name[0] == '\0') {
                        snprintf(scheduleItem.name, sizeof(scheduleItem.name), "schedule_%d", i++);
                        schedule_changed = true;
                    }
                }
                return schedule_changed ? StateUpdateResult::CHANGED : StateUpdateResult::UNCHANGED;
            });
#endif
        }

        // Core3 3.9.0-dev.12 implements the new Commands Service.
        // versions before that stored the command (cmd) and value inline within each Scheduler entry
#ifndef EMSESP_STANDALONE
        {
            JsonArray oldScheduleItems = oldScheduleDoc["schedule"].as<JsonArray>();

            // only migrate if at least one entry still uses the old inline format (has "cmd" but no "cmd_name")
            bool old_format = false;
            for (JsonObject item : oldScheduleItems) {
                if (!item["cmd"].isNull() && item["cmd_name"].isNull()) {
                    old_format = true;
                    break;
                }
            }

            if (old_format) {
                LOG_INFO("Upgrade: migrating %d Scheduler entries to the new Commands Service", (int)oldScheduleItems.size());

                // create a Command for each Scheduler entry, reusing the entry's name (generating one if empty)
                EMSESP::webCommandService.update([&](WebCommands & commands) {
                    commands.commandItems.clear();
                    uint8_t idx = 0;
                    for (JsonObject item : oldScheduleItems) {
                        auto ci         = CommandItem();
                        ci.cmd          = item["cmd"].as<std::string>();
                        ci.value        = item["value"].as<std::string>();
                        const char * nm = item["name"];
                        // name could still be empty
                        if (nm != nullptr && nm[0] != '\0') {
                            strlcpy(ci.name, nm, sizeof(ci.name));
                        } else {
                            snprintf(ci.name, sizeof(ci.name), "schedule_%d", idx);
                        }

                        commands.commandItems.push_back(ci);
                        idx++;
                    }

                    return StateUpdateResult::CHANGED;
                });

                // point each Scheduler entry at its new Command via cmd_name
                EMSESP::webSchedulerService.update([&](WebScheduler & scheduler) {
                    uint8_t idx = 0;
                    auto    it  = scheduler.scheduleItems.begin();
                    for (JsonObject item : oldScheduleItems) {
                        if (it == scheduler.scheduleItems.end()) {
                            break;
                        }

                        // flag 132 (0x84) is the old IMMEDIATE format which has no command - erase the entry
                        if (item["flags"].as<uint8_t>() == 0x84) {
                            it = scheduler.scheduleItems.erase(it);
                            idx++;
                            continue;
                        }

                        const char * nm = item["name"];
                        char         cmd_name[sizeof(it->name)];
                        if (nm != nullptr && nm[0] != '\0') {
                            strlcpy(cmd_name, nm, sizeof(cmd_name));
                        } else {
                            snprintf(cmd_name, sizeof(cmd_name), "schedule_%d", idx);
                            strlcpy(it->name, cmd_name, sizeof(it->name)); // keep entry name consistent with its command
                        }

                        it->cmd_name = cmd_name;
                        ++it;
                        idx++;
                    }

                    return StateUpdateResult::CHANGED;
                });

                // reboot so both services reload cleanly in the new format and re-register their commands
                reboot_required = true;
            }
        }
#endif

        // changes to application settings
        EMSESP::webSettingsService.update([&](WebSettings & settings) {
            // force web buffer to 25 for those boards without psram
            bool changed = false;
            if ((EMSESP::system_.PSram() == 0) && (settings.weblog_buffer != 25)) {
                settings.weblog_buffer = 25;
                changed                = true;
            }

            // the default was the service key (0x0B) until 3.8.2-dev.22, from 3.9.0-dev on it was chosen by the user
            if (settings.ems_bus_id == 0x0B && settings_version < FirmwareVersion("3.9.0-dev.0")) {
                settings.ems_bus_id = EMSESP_DEFAULT_EMS_BUS_ID;
                changed             = true;
            }

            // Migrate language from cz to cs
            if (settings.locale == "cz") {
                settings.locale = "cs";
                changed         = true;
            }

            return changed ? StateUpdateResult::CHANGED : StateUpdateResult::UNCHANGED;
        });
    } else if (this_version < settings_version) {
        // downgrading
        LOG_NOTICE("Upgrade: downgrading from version %d.%d.%d%s to version %d.%d.%d%s",
                   settings_version.major(),
                   settings_version.minor(),
                   settings_version.patch(),
                   settings_version_type.c_str(),
                   this_version.major(),
                   this_version.minor(),
                   this_version.patch(),
                   this_version_type.c_str());
    } else {
        save_version = false; // same version, do nothing
    }

    // if we did a change, set the new version and save it, no need to reboot
    if (save_version) {
        EMSESP::webSettingsService.update([&](WebSettings & settings) {
            settings.version = EMSESP_APP_VERSION;
            LOG_DEBUG("Upgrade: setting version to %s", EMSESP_APP_VERSION);
            return StateUpdateResult::CHANGED;
        });
    }

    if (reboot_required) {
#ifndef EMSESP_STANDALONE
        // otherwise the bootloader treats this restart as a failed start and rolls back to the
        // previous firmware, which then runs on the already migrated settings
        if (OtaUpdater::confirmRunningApp()) {
            LOG_INFO("New firmware confirmed as working");
        }
#endif
        LOG_INFO("Upgrade: rebooting to apply changes");
        return true; // need reboot
    }

    return false; // no reboot required
}

#ifndef EMSESP_STANDALONE
// map each config filename to its human-readable section key
static const std::pair<const char *, const char *> SECTION_MAP[] = {
    {NETWORK_SETTINGS_FILE, "Network"},
    {AP_SETTINGS_FILE, "AP"},
    {MQTT_SETTINGS_FILE, "MQTT"},
    {NTP_SETTINGS_FILE, "NTP"},
    {SECURITY_SETTINGS_FILE, "Security"},
    {EMSESP_SETTINGS_FILE, "Settings"},
    {EMSESP_COMMANDS_FILE, "Commands"},
    {EMSESP_PROFILES_FILE, "Profiles"},
    {EMSESP_ALERTS_FILE, "Alerts"},
#ifndef NO_EMSESP_FEATURE_PRICE
    {EMSESP_PRICE_SETTINGS_FILE, "Price"},
    {EMSESP_SCENARIOS_FILE, "Scenarios"},
#endif
    {EMSESP_SCHEDULER_FILE, "Schedule"},
    {EMSESP_CUSTOMIZATION_FILE, "Customizations"},
    {EMSESP_CUSTOMENTITY_FILE, "Entities"},
    {EMSESP_MODULES_FILE, "Modules"},
    {EMSESP_VIEWLEVELS_FILE, "ViewLevels"},
};
#endif

// convert a single config file into a section of the output json object
void System::exportSettings(const std::string & type, [[maybe_unused]] const char * filename, JsonObject output, [[maybe_unused]] const bool include_secrets) {
    if (type != "settings") {
        output["type"] = type; // add the type to the output, not for settings as it's already added because its grouped
    }

#ifndef EMSESP_STANDALONE
    const char * section = nullptr;
    for (const auto & [f, label] : SECTION_MAP) {
        if (strcmp(f, filename) == 0) {
            section = label;
            break;
        }
    }

    if (!section) {
        return;
    }

    File settingsFile = LittleFS.open(filename);
    if (settingsFile) {
        {
            JsonDocument         jsonDocument(PSRAM_DOC);
            DeserializationError error = deserializeJson(jsonDocument, settingsFile);
            settingsFile.close(); // close early, we no longer need the file
            if (error || !jsonDocument.is<JsonObject>()) {
                LOG_ERROR("Failed to deserialize settings file %s", filename);
                return;
            }

            output[section].set(jsonDocument.as<JsonObject>());
            if (!include_secrets) {
                SettingsSecrets::redact(section, output[section]);
            }
        }

        LOG_DEBUG("Exported %s settings from file %s", section, filename);
    } else {
        LOG_ERROR("No settings file for %s found", filename);
    }
#endif
}

// full system backup of all settings files
void System::exportSystemBackup(JsonObject output, const bool include_secrets) {
    output["type"]    = "systembackup";     // add the type to the output
    output["version"] = EMSESP_APP_VERSION; // add the version to the output

#ifndef EMSESP_STANDALONE
    // add date/time if NTP enabled and active
    if ((esp_sntp_enabled()) && (EMSESP::system_.ntp_connected())) {
        time_t now = time(nullptr);
        if (now > 1500000000L) {
            char t[25];
            tm   tm_buf;
            strftime(t, sizeof(t), "%FT%T", localtime_r(&now, &tm_buf));
            output["date"] = t;
        }
    }
#endif

    // create an array of objects for each settings file
    JsonArray nodes = output["systembackup"].to<JsonArray>();

    // start with settings by grouping them together
    JsonObject node = nodes.add<JsonObject>();
    node["type"]    = "settings"; // add type once for this group
    exportSettings("settings", NETWORK_SETTINGS_FILE, node, include_secrets);
    exportSettings("settings", AP_SETTINGS_FILE, node, include_secrets);
    exportSettings("settings", MQTT_SETTINGS_FILE, node, include_secrets);
    exportSettings("settings", NTP_SETTINGS_FILE, node, include_secrets);
    exportSettings("settings", SECURITY_SETTINGS_FILE, node, include_secrets);
    exportSettings("settings", EMSESP_SETTINGS_FILE, node, include_secrets);

    node = nodes.add<JsonObject>();
    exportSettings("commands", EMSESP_COMMANDS_FILE, node, include_secrets);
    node = nodes.add<JsonObject>();
    exportSettings("profiles", EMSESP_PROFILES_FILE, node, include_secrets);
    node = nodes.add<JsonObject>();
    exportSettings("alerts", EMSESP_ALERTS_FILE, node, include_secrets);
#ifndef NO_EMSESP_FEATURE_PRICE
    node = nodes.add<JsonObject>();
    exportSettings("price", EMSESP_PRICE_SETTINGS_FILE, node, include_secrets);
    node = nodes.add<JsonObject>();
    exportSettings("scenarios", EMSESP_SCENARIOS_FILE, node, include_secrets);
#endif
    node = nodes.add<JsonObject>();
    exportSettings("schedule", EMSESP_SCHEDULER_FILE, node, include_secrets);
    node = nodes.add<JsonObject>();
    exportSettings("customizations", EMSESP_CUSTOMIZATION_FILE, node, include_secrets);
    node = nodes.add<JsonObject>();
    exportSettings("entities", EMSESP_CUSTOMENTITY_FILE, node, include_secrets);
    node = nodes.add<JsonObject>();
    exportSettings("modules", EMSESP_MODULES_FILE, node, include_secrets);

#ifndef EMSESP_STANDALONE
    // most gateways have none: only what the user chose in the Dashboard is stored
    if (LittleFS.exists(EMSESP_VIEWLEVELS_FILE)) {
        node = nodes.add<JsonObject>();
        exportSettings("viewlevels", EMSESP_VIEWLEVELS_FILE, node, include_secrets);
    }

    // special case for custom support
    File file = LittleFS.open(EMSESP_CUSTOMSUPPORT_FILE, "r");
    if (file) {
        JsonDocument         jsonDocument(PSRAM_DOC);
        DeserializationError error = deserializeJson(jsonDocument, file);
        file.close(); // close early, we no longer need the file
        if (!error && jsonDocument.is<JsonObject>()) {
            JsonObject support_node = nodes.add<JsonObject>();
            support_node["type"]    = "customSupport";
            support_node["data"].set(jsonDocument.as<JsonObject>());
            LOG_DEBUG("Exported custom support file %s", EMSESP_CUSTOMSUPPORT_FILE);
        } else {
            LOG_ERROR("Failed to deserialize custom support file");
        }
    }

    // Backup NVS values
    node         = nodes.add<JsonObject>();
    node["type"] = "nvs";

    const char *   nvs_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, "nvs1") ? "nvs1" : "nvs"; // nvs1 is on 16MBs
    nvs_iterator_t it       = nullptr;
    esp_err_t      err      = nvs_entry_find(nvs_part, "ems-esp", NVS_TYPE_ANY, &it);
    if (err != ESP_OK) {
        LOG_ERROR("Failed to find NVS entry for %s", nvs_part);
        return;
    }

    JsonArray entries = node["nvs"].to<JsonArray>();
    while (err == ESP_OK) {
        nvs_entry_info_t info;
        nvs_entry_info(it, &info);
        if (SettingsSecrets::is_private_nvs_key(info.key)) {
            err = nvs_entry_next(&it);
            continue;
        }

        JsonObject entry = entries.add<JsonObject>();
        entry["type"]    = info.type;
        entry["key"]     = info.key;

        LOG_DEBUG("Exporting NVS value: %s = %d", info.key, info.type);

        switch (info.type) {
        case NVS_TYPE_I8:
            entry["value"] = EMSESP::nvs_.getChar(info.key);
            break;
        case NVS_TYPE_U8:
            entry["value"] = EMSESP::nvs_.getUChar(info.key);
            break;
        case NVS_TYPE_I32:
            entry["value"] = EMSESP::nvs_.getInt(info.key);
            break;
        case NVS_TYPE_U32:
            entry["value"] = EMSESP::nvs_.getUInt(info.key);
            break;
        case NVS_TYPE_I64:
            entry["value"] = EMSESP::nvs_.getLong64(info.key);
            break;
        case NVS_TYPE_U64:
            entry["value"] = EMSESP::nvs_.getULong64(info.key);
            break;
        case NVS_TYPE_BLOB:
            entry["value"] = EMSESP::nvs_.getDouble(info.key); // bytes used for double values
            break;
        case NVS_TYPE_STR:
        case NVS_TYPE_ANY:
        default:
            entry["value"] = EMSESP::nvs_.getString(info.key);
            break;
        }

        err = nvs_entry_next(&it);
    }

    if (it != nullptr) {
        nvs_release_iterator(it);
    }
#endif
}

#ifndef EMSESP_STANDALONE
// overlay src onto dst, recursing into objects present in both. arrays and values are replaced
static void merge_json(JsonObject dst, JsonObjectConst src) {
    for (JsonPairConst kv : src) {
        JsonVariant target = dst[kv.key()];
        if (kv.value().is<JsonObjectConst>() && target.is<JsonObject>()) {
            merge_json(target.as<JsonObject>(), kv.value().as<JsonObjectConst>());
        } else {
            dst[kv.key()] = kv.value();
        }
    }
}
#endif

// write a settings file using input from a json object, called from upload/restore
// the input is merged over the existing file, so a partial upload only changes the keys it contains
bool System::saveSettings([[maybe_unused]] const char * filename, [[maybe_unused]] JsonObject input) {
#ifndef EMSESP_STANDALONE
    const char * section = nullptr;
    for (const auto & [f, label] : SECTION_MAP) {
        if (strcmp(f, filename) == 0) {
            section = label;
            break;
        }
    }

    if (!section) {
        return false;
    }

    JsonObject section_json = input[section];
    if (section_json) {
        JsonDocument current(PSRAM_DOC);
        bool         has_current = false;
        JsonFile::recover(LittleFS, filename); // without it a power cut in a restore would lose the device's own secrets
        File current_file = LittleFS.open(filename);
        if (current_file) {
            has_current = !deserializeJson(current, current_file) && current.is<JsonObject>();
            current_file.close();
        }

        if (has_current) {
            // keep the device's own secrets for any the backup left out
            SettingsSecrets::merge(section, section_json, current.as<JsonObjectConst>());
            merge_json(current.as<JsonObject>(), section_json);
        }

        LOG_DEBUG("Applying new uploaded %s data", section);
        if (JsonFile::write(LittleFS, filename, has_current ? current.as<JsonVariantConst>() : JsonVariantConst(section_json))) {
            return true; // reboot required
        }
        LOG_ERROR("Failed to restore %s, the current file is kept", filename);
    }
#endif

    return false; // not found, or not written
}

// set a entity of services 'network', 'settings', 'mqtt', etc.
// returns NOT_FOUND if cmd is not a service command so the caller can try the command functions
uint8_t System::command_service(const char * cmd, const char * value, const bool is_admin) {
    bool found = false;
    for (const char * service_command : SERVICE_COMMANDS) {
        if (!strcmp(cmd, service_command)) {
            found = true;
            break;
        }
    }
    if (!found) {
        return CommandRet::NOT_FOUND;
    }

    if (!is_admin) {
        return CommandRet::NOT_ALLOWED;
    }

    bool ok = false;
    bool b;
    if (Helpers::value2bool(value, b)) {
        if (!strcmp(cmd, "settings/showertimer")) {
            EMSESP::webSettingsService.update([&](WebSettings & settings) {
                settings.shower_timer = b;
                return StateUpdateResult::CHANGED;
            });
            EMSESP::shower_.shower_timer(b);
            ok = true;
        } else if (!strcmp(cmd, "settings/showeralert")) {
            EMSESP::webSettingsService.update([&](WebSettings & settings) {
                settings.shower_alert = b;
                return StateUpdateResult::CHANGED;
            });
            EMSESP::shower_.shower_alert(b);
            ok = true;
        } else if (!strcmp(cmd, "settings/hideled")) {
            EMSESP::webSettingsService.update([&](WebSettings & settings) {
                settings.hide_led = b;
                WebSettings::add_flags(WebSettings::ChangeFlags::LED);
                return StateUpdateResult::CHANGED;
            });
            ok = true;
        } else if (!strcmp(cmd, "settings/analogenabled")) {
            EMSESP::webSettingsService.update([&](WebSettings & settings) {
                settings.analog_enabled = b;
                WebSettings::add_flags(WebSettings::ChangeFlags::ANALOG_SENSOR);
                return StateUpdateResult::CHANGED;
            });
            ok = true;
        } else if (!strcmp(cmd, "mqtt/enabled")) {
            EMSESP::esp32React.getMqttSettingsService()->update([&](MqttSettings & Settings) {
                Settings.enabled = b;
                return StateUpdateResult::CHANGED;
            });
            ok = true;
        } else if (!strcmp(cmd, "ap/enabled")) {
            EMSESP::esp32React.getAPSettingsService()->update([&](APSettings & Settings) {
                const uint8_t mode = b ? AP_MODE_DISCONNECTED : AP_MODE_NEVER;
                if (Settings.provisionMode == mode) {
                    return StateUpdateResult::UNCHANGED;
                }
                Settings.provisionMode = mode;
                EMSESP::network_.schedule_reconnect();
                return StateUpdateResult::CHANGED;
            });
            ok = true;
        } else if (!strcmp(cmd, "ntp/enabled")) {
            EMSESP::esp32React.getNTPSettingsService()->update([&](NTPSettings & Settings) {
                Settings.enabled = b;
                return StateUpdateResult::CHANGED;
            });
            ok = true;
        } else if (!strcmp(cmd, "syslog/enabled")) {
            EMSESP::webSettingsService.update([&](WebSettings & settings) {
                settings.syslog_enabled = b;
                WebSettings::add_flags(WebSettings::ChangeFlags::SYSLOG);
                return StateUpdateResult::CHANGED;
            });
            ok = true;
        }
    }

    if (ok) {
        LOG_INFO("System command '%s' with value '%s'", cmd, value);
        return CommandRet::OK;
    }

    return CommandRet::NOT_FOUND;
}

// return back a system value
bool System::get_value_info(JsonObject output, const char * cmd) {
    if (cmd == nullptr || strlen(cmd) == 0) {
        LOG_ERROR("empty system command");
        return false;
    }

    if (!strcmp(cmd, "restart")) { // restart is a command, not an entity
        return false;
    }

    // check for hardcoded "info"/"value"
    if (!strcmp(cmd, F_(info)) || !strcmp(cmd, F_(values))) {
        return command_info("", 0, output);
    }

    // check for metrics
    if (!strcmp(cmd, F_(metrics))) {
        std::string metrics = get_metrics_prometheus();
        if (!metrics.empty()) {
            output["api_data"] = metrics;
            return true;
        }

        return false;
    }

    // fetch all the data from the system in a different json
    JsonDocument doc(PSRAM_DOC);
    JsonObject   root = doc.to<JsonObject>();
    (void)command_info("", 0, root);

    // list all entities
    if (!strcmp(cmd, F_(entities))) {
        for (JsonPair p : root) {
            if (p.value().is<JsonObject>()) {
                const char * p_key = p.key().c_str(); // Cache the key
                for (JsonPair p1 : p.value().as<JsonObject>()) {
                    const char * p1_key = p1.key().c_str(); // Cache the key
                    JsonObject   entity = output[std::string(p_key) + "." + p1_key].to<JsonObject>();
                    get_value_json(entity, p_key, p1_key, p1.value());
                }
            }
        }

        return true;
    }

    char * val = (char *)strstr(cmd, "/value");
    if (val) {
        *val = '\0';
    }

    char * slash = (char *)strchr(cmd, '/');
    if (slash) {
        *slash = '\0';
        slash++;
    }

    // list values for a jsonObject in system, e.g. /api/system/network
    if (!slash || !strcmp(slash, F_(info)) || !strcmp(slash, F_(values))) {
        for (JsonPair p : root) {
            if (Helpers::toLower(p.key().c_str()) == cmd && p.value().is<JsonObject>()) {
                for (JsonPair p1 : p.value().as<JsonObject>()) {
                    output[p1.key().c_str()] = p1.value().as<std::string>();
                }

                return true;
            }
        }

        return false;
    }

    // value info or api_data for a single value
    // Loop through all the key-value pairs in root to find the key, case independent
    if (slash) { // search the top level first
        for (JsonPair p : root) {
            const char * p_key = p.key().c_str(); // Cache the key
            if (p.value().is<JsonObject>() && Helpers::toLower(p_key) == cmd) {
                for (JsonPair p1 : p.value().as<JsonObject>()) {
                    const char * p1_key = p1.key().c_str(); // Cache the key
                    if (Helpers::toLower(p1_key) == slash && !p1.value().is<JsonObject>()) {
                        if (val) {
                            output["api_data"] = p1.value().as<std::string>();
                            return true;
                        }

                        get_value_json(output, p_key, p1_key, p1.value());
                        return true;
                    }
                }
            } // else skip, but we don't have value pairs in system root
        }
    }

    return false;
}

void System::get_value_json(JsonObject output, const std::string & circuit, const std::string & name, JsonVariant val) {
    output["name"] = name;
    if (circuit.length()) {
        output["circuit"] = circuit;
    }

    output["readable"] = true;
    output["writeable"] =
        (name == "txpause" || name == "showerTimer" || name == "showerAlert" || name == "enabled" || name == "hideLed" || name == "analogEnabled");
    output["visible"] = true;
    if (val.is<bool>()) {
        output["value"] = val.as<bool>();
        output["type"]  = "boolean";
    } else if (val.is<float>() || val.is<int>()) {
        output["value"] = val.as<float>();
        output["type"]  = "number";
    } else {
        output["value"] = val.as<std::string>();
        output["type"]  = "string";
    }
}

// generate Prometheus metrics format from system values
std::string System::get_metrics_prometheus() {
    std::string                                                     result;
    std::set<stringPSRAM, std::less<>, AllocatorPSRAM<stringPSRAM>> seen_metrics; // many small strings, keep them out of internal RAM

    result.reserve(16000);

    // get system data
    JsonDocument doc(PSRAM_DOC);
    JsonObject   root = doc.to<JsonObject>();
    (void)command_info("", 0, root);

    // helper function to escape Prometheus label values
    auto escape_label = [](const std::string & str) -> std::string {
        std::string escaped;
        for (char c : str) {
            if (c == '\\') {
                escaped += "\\\\";
            } else if (c == '"') {
                escaped += "\\\"";
            } else if (c == '\n') {
                escaped += "\\n";
            } else {
                escaped += c;
            }
        }

        return escaped;
    };

    // helper function to sanitize metric name (convert to lowercase and replace dots with underscores)
    auto sanitize_name = [](const std::string & name) -> std::string {
        std::string sanitized = name;
        for (char & c : sanitized) {
            if (c == '.') {
                c = '_';
            } else if (isupper(c)) {
                c = tolower(c);
            } else if (!isalnum(c) && c != '_') {
                c = '_';
            }
        }

        return sanitized;
    };

    // helper function to convert label name to lowercase
    auto to_lowercase = [](const std::string & str) -> std::string {
        std::string result = str;
        for (char & c : result) {
            if (isupper(c)) {
                c = tolower(c);
            }
        }

        return result;
    };

    // helper function to check if a field should be ignored
    auto should_ignore = [](const std::string & path, const std::string & key) -> bool {
        if (path == "system" && key == "uptime") {
            return true;
        }

        if (path == "ntp" && key == "timestamp") {
            return true;
        }

        if (path.find("devices[") != std::string::npos) {
            if (key == "handlersReceived" || key == "handlersFetched" || key == "handlersPending" || key == "handlersIgnored") {
                return true;
            }
        }

        return false;
    };

    // helper function to process a JSON object recursively
    std::function<void(const JsonObject, const std::string &)> process_object = [&](const JsonObject obj, const std::string & prefix) {
        std::vector<std::pair<std::string, std::string>> local_info_labels;
        bool                                             has_nested_objects = false;

        for (JsonPair p : obj) {
            std::string key         = p.key().c_str();
            std::string metric_name = prefix.empty() ? key : prefix + "_" + key;

            if (should_ignore(prefix, key)) {
                continue;
            }

            if (p.value().is<JsonObject>()) {
                // recursive call for nested objects
                has_nested_objects = true;
                process_object(p.value().as<JsonObject>(), metric_name);
            } else if (p.value().is<JsonArray>()) {
                // handle arrays (devices)
                if (key == "devices") {
                    JsonArray devices = p.value().as<JsonArray>();
                    for (JsonObject device : devices) {
                        std::vector<std::pair<std::string, std::string>> device_labels;

                        // collect labels from device object
                        for (JsonPair dp : device) {
                            std::string dkey = dp.key().c_str();
                            if (dkey == "type" || dkey == "name" || dkey == "deviceID" || dkey == "brand" || dkey == "version") {
                                if (dp.value().is<const char *>()) {
                                    std::string val = dp.value().as<const char *>();
                                    if (!val.empty()) {
                                        device_labels.push_back({to_lowercase(dkey), val});
                                    }
                                }
                            }
                        }

                        // create productID metric
                        if (device["productID"].is<int>()) {
                            std::string metric = "emsesp_device_productid";
                            if (seen_metrics.insert(metric.c_str()).second) {
                                result += "# HELP emsesp_device_productid productID\n";
                                result += "# TYPE emsesp_device_productid gauge\n";
                            }

                            result += metric;
                            if (!device_labels.empty()) {
                                result += "{";
                                bool first = true;
                                for (const auto & label : device_labels) {
                                    if (!first) {
                                        result += ", ";
                                    }

                                    result += label.first + "=\"" + escape_label(label.second) + "\"";
                                    first = false;
                                }

                                result += "}";
                            }

                            result += " " + std::to_string(device["productID"].as<int>()) + "\n";
                        }

                        // create entities metric
                        if (device["entities"].is<int>()) {
                            std::string metric = "emsesp_device_entities";
                            if (seen_metrics.insert(metric.c_str()).second) {
                                result += "# HELP emsesp_device_entities entities\n";
                                result += "# TYPE emsesp_device_entities gauge\n";
                            }

                            result += metric;
                            if (!device_labels.empty()) {
                                result += "{";
                                bool first = true;
                                for (const auto & label : device_labels) {
                                    if (!first) {
                                        result += ", ";
                                    }

                                    result += label.first + "=\"" + escape_label(label.second) + "\"";
                                    first = false;
                                }

                                result += "}";
                            }

                            result += " " + std::to_string(device["entities"].as<int>()) + "\n";
                        }
                    }
                }
            } else {
                // handle primitive values
                bool is_number = p.value().is<int>() || p.value().is<float>();
                bool is_bool   = p.value().is<bool>();
                bool is_string = p.value().is<const char *>();

                if (is_number || is_bool) {
                    // add metric
                    std::string full_metric_name = "emsesp_" + sanitize_name(metric_name);
                    if (seen_metrics.insert(full_metric_name.c_str()).second) {
                        result += "# HELP emsesp_" + sanitize_name(metric_name) + " " + key + "\n";
                        result += "# TYPE emsesp_" + sanitize_name(metric_name) + " gauge\n";
                    }

                    result += full_metric_name + " ";
                    if (is_bool) {
                        result += p.value().as<bool>() ? "1" : "0";
                    } else if (p.value().is<int>()) {
                        result += std::to_string(p.value().as<int>());
                    } else {
                        char val_str[30];
                        snprintf(val_str, sizeof(val_str), "%.2f", p.value().as<float>());
                        result += val_str;
                    }

                    result += "\n";
                } else if (is_string) {
                    // collect string for info metric (skip dynamic strings like uptime and timestamp)
                    std::string val = p.value().as<const char *>();
                    if (!val.empty() && key != "uptime" && key != "timestamp") {
                        std::string lower_key = to_lowercase(key);
                        // check if key already exists in local_info_labels
                        bool key_exists = false;
                        for (const auto & label : local_info_labels) {
                            if (label.first == lower_key) {
                                key_exists = true;
                                break;
                            }
                        }

                        if (!key_exists) {
                            local_info_labels.push_back({lower_key, val});
                        }
                    }
                }
            }
        }

        // create _info metric for this object level if we have labels and this is a leaf node (no nested objects)
        if (!local_info_labels.empty() && !prefix.empty() && !has_nested_objects) {
            std::string info_metric = "emsesp_" + sanitize_name(prefix) + "_info";
            if (seen_metrics.insert(info_metric.c_str()).second) {
                result += "# HELP " + info_metric + " info\n";
                result += "# TYPE " + info_metric + " gauge\n";
            }

            result += info_metric;
            if (!local_info_labels.empty()) {
                result += "{";
                bool first = true;
                for (const auto & label : local_info_labels) {
                    if (!first) {
                        result += ", ";
                    }

                    result += label.first + "=\"" + escape_label(label.second) + "\"";
                    first = false;
                }

                result += "}";
            }

            result += " 1\n";
        }
    };

    // process root object
    process_object(root, "");

    result.shrink_to_fit();

    return result;
}

// return IP or hostname of the EMS-ESP device
String System::get_ip_or_hostname() {
    String result = "ems-esp";
#ifndef EMSESP_STANDALONE
    EMSESP::esp32React.getNetworkSettingsService()->read([&](NetworkSettings & settings) {
        if (settings.enableMDNS) {
            if (EMSESP::network_.ethernet_connected()) {
                result = ETH.getHostname();
            } else if (WiFi.status() == WL_CONNECTED) {
                result = WiFi.getHostname();
            }
        } else {
            // no DNS, use the IP
            if (EMSESP::network_.ethernet_connected()) {
                result = ETH.localIP().toString();
            } else if (WiFi.status() == WL_CONNECTED) {
                result = WiFi.localIP().toString();
            }
        }
    });
#endif
    return result;
}

// export status information including the device information
// http://ems-esp/api/system/info
bool System::command_info(const char * value, const int8_t id, JsonObject output) {
    JsonObject node;

    // System
    node = output["system"].to<JsonObject>();
// prevent false-negatives in Unity tests every time the version changes
#if defined(EMSESP_UNITY)
    node["version"] = "dev";
#else
    node["version"] = EMSESP_APP_VERSION;
#endif
    node["uptime"]      = uuid::log::format_timestamp_ms(uuid::get_uptime_ms(), 3);
    node["uptimeSec"]   = uuid::get_uptime_sec();
    node["resetReason"] = EMSESP::system_.reset_reason(0) + " / " + EMSESP::system_.reset_reason(1);
#ifndef EMSESP_STANDALONE
    node["platform"]        = EMSESP_PLATFORM;
    node["emsesp_platform"] = EMSESP::system_.platform_name();
    node["cpuType"]         = ESP.getChipModel();
    node["arduino"]         = ARDUINO_VERSION;
    node["sdk"]             = ESP.getSdkVersion();
    node["freeMem"]         = getHeapMem();
    node["maxAlloc"]        = getMaxAllocMem();
    node["minFree"]         = getMinFreeMem();                                      // all-time low watermark of internal heap
    node["freeCaps"]        = heap_caps_get_free_size(MALLOC_CAP_8BIT) / 1024;      // includes heap and psram
    node["usedApp"]         = EMSESP::system_.appUsed();                            // kilobytes
    node["freeApp"]         = EMSESP::system_.appFree();                            // kilobytes
    node["partition"]       = (const char *)esp_ota_get_running_partition()->label; // active partition
    node["build"]           = official_build() ? "official" : "custom";
    node["flash_chip_size"] = ESP.getFlashChipSize() / 1024; // kilobytes
    node["psram"]           = (EMSESP::system_.PSram() > 0); // make boolean
    if (EMSESP::system_.PSram()) {
        node["psramSize"] = EMSESP::system_.PSram();
        node["freePsram"] = ESP.getFreePsram() / 1024;
    }
    node["freeInternal"]     = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024;          // kilobytes
    node["maxAllocInternal"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024; // kilobytes
    // lowest free stack since boot in bytes, per task (tasks not running are left out), to measure without a console
    JsonObject stacks  = node["stackMinFree"].to<JsonObject>();
    stacks["loopTask"] = uxTaskGetStackHighWaterMark(xTaskGetHandle("loopTask"));
    for (const char * name : STACK_TASKS) {
        TaskHandle_t task = xTaskGetHandle(name);
        if (task != nullptr) {
            stacks[name] = uxTaskGetStackHighWaterMark(task);
        }
    }

    node["model"] = EMSESP::system_.getBBQKeesGatewayDetails();
    if (EMSESP::system_.gateway_status()[0]) { // left out if there is nothing to check certificates with
        node["gateway_status"] = EMSESP::system_.gateway_status();
        node["gateway_model"]  = EMSESP::system_.gateway_model(); // from the certificate
    }
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
    node["temperature"] = EMSESP::system_.temperature();
#endif
    if (!EMSESP::system_.coredump_.empty()) {
        node["coredump"] = EMSESP::system_.coredump_;
    }
#endif
    node["txpause"] = EMSbus::tx_mode() == EMS_TXMODE_OFF;

    // GPIO information
    auto join = [](const auto & list, auto pin) {
        std::string s;
        for (const auto & item : list) {
            s += (s.empty() ? "" : ", ") + Helpers::itoa(pin(item));
        }
        return s;
    };
    const auto gpios        = snapshot_gpios();
    auto       sorted_gpios = gpios.used;
    std::sort(sorted_gpios.begin(), sorted_gpios.end(), [](const GpioUsage & a, const GpioUsage & b) { return a.pin < b.pin; });
    node["gpios_allowed"]   = join(gpios.valid, [](uint8_t p) { return p; });
    node["gpios_in_use"]    = join(sorted_gpios, [](const GpioUsage & g) { return g.pin; });
    node["gpios_available"] = join(available_gpios(), [](uint8_t p) { return p; });

    // Network Status
    node = output["network"].to<JsonObject>();
#ifndef EMSESP_STANDALONE
    if (EMSESP::network_.ethernet_connected()) {
        node["network"]  = "Ethernet";
        node["hostname"] = ETH.getHostname();
    } else if (WiFi.status() == WL_CONNECTED) {
        node["network"]        = "WiFi";
        node["hostname"]       = WiFi.getHostname();
        node["RSSI"]           = WiFi.RSSI();
        node["WIFIReconnects"] = EMSESP::network_.getNetworkReconnects();
    }
#else
    // for testing
    node["network"]  = "WiFi";
    node["hostname"] = "ems-esp";
    node["RSSI"]     = -23;
#endif
    EMSESP::esp32React.getNetworkSettingsService()->read([&](NetworkSettings & settings) {
        if (WiFi.status() == WL_CONNECTED && !settings.bssid.isEmpty()) {
            node["BSSID"] = "set"; // we don't disclose the name
        }

        node["TxPowerSetting"] = settings.tx_power;
        node["staticIP"]       = settings.staticIPConfig;
        node["lowBandwidth"]   = settings.bandwidth20;
        node["disableSleep"]   = settings.nosleep;
        node["enableMDNS"]     = settings.enableMDNS;
        node["enableCORS"]     = settings.enableCORS;
        if (settings.enableCORS) {
            node["CORSOrigin"] = settings.CORSOrigin;
        }
    });

    // NTP status
    node              = output["ntp"].to<JsonObject>();
    node["NTPstatus"] = EMSESP::system_.ntp_connected() ? "connected" : "disconnected";
    EMSESP::esp32React.getNTPSettingsService()->read([&](const NTPSettings & settings) {
#ifndef EMSESP_STANDALONE
        node["enabled"] = settings.enabled;
#else
        node["enabled"] = true;
#endif
        node["server"]  = settings.server;
        node["tzLabel"] = settings.tzLabel;
    });
#ifndef EMSESP_STANDALONE
    node["timestamp"] = time(nullptr);
#endif
    node["NTPStatus"] = EMSESP::system_.ntp_connected() ? "connected" : "disconnected";

    // AP Status
    node = output["ap"].to<JsonObject>();
    EMSESP::esp32React.getAPSettingsService()->read([&](const APSettings & settings) {
        const char * pM[]     = {"always", "disconnected", "never"};
        node["provisionMode"] = pM[settings.provisionMode];
        node["ssid"]          = settings.ssid;
#ifndef EMSESP_STANDALONE
        node["security"]   = settings.password.length() ? "wpa2" : "open";
        node["channel"]    = settings.channel;
        node["ssidHidden"] = settings.ssidHidden;
        node["maxClients"] = settings.maxClients;
        node["localIP"]    = settings.localIP.toString();
        node["gatewayIP"]  = settings.gatewayIP.toString();
        node["subnetMask"] = settings.subnetMask.toString();
#endif
    });

    // MQTT Status
    node               = output["mqtt"].to<JsonObject>();
    node["MQTTStatus"] = Mqtt::connected() ? F_(connected) : F_(disconnected);
    if (Mqtt::enabled()) {
        node["MQTTPublishes"]    = Mqtt::publish_count();
        node["MQTTQueued"]       = Mqtt::publish_queued();
        node["MQTTPublishFails"] = Mqtt::publish_fails();
        node["MQTTReconnects"]   = Mqtt::connect_count();
    }

    EMSESP::esp32React.getMqttSettingsService()->read([&](const MqttSettings & settings) {
        node["enabled"]               = settings.enabled;
        node["clientID"]              = settings.clientId;
        node["keepAlive"]             = settings.keepAlive;
        node["cleanSession"]          = settings.cleanSession;
        node["entityFormat"]          = settings.entity_format;
        node["base"]                  = settings.base;
        node["enableTLS"]             = settings.enableTLS;
        node["discoveryPrefix"]       = settings.discovery_prefix;
        node["discoveryType"]         = settings.discovery_type;
        node["nestedFormat"]          = settings.nested_format;
        node["haEnabled"]             = settings.ha_enabled;
        node["haNumberMode"]          = settings.ha_number_mode;
        node["mqttQos"]               = settings.mqtt_qos;
        node["mqttRetain"]            = settings.mqtt_retain;
        node["publishTimeHeartbeat"]  = settings.publish_time_heartbeat;
        node["publishTimeBoiler"]     = settings.publish_time_boiler;
        node["publishTimeThermostat"] = settings.publish_time_thermostat;
        node["publishTimeSolar"]      = settings.publish_time_solar;
        node["publishTimeMixer"]      = settings.publish_time_mixer;
        node["publishTimeWater"]      = settings.publish_time_water;
        node["publishTimeOther"]      = settings.publish_time_other;
        node["publishTimeSensor"]     = settings.publish_time_sensor;
        node["publishSingle"]         = settings.publish_single;
        node["publish2command"]       = settings.publish_single2cmd;
        node["sendResponse"]          = settings.send_response;
        node["mqttCommands"]          = settings.mqtt_commands;
    });

    // Syslog Status
    node            = output["syslog"].to<JsonObject>();
    node["enabled"] = EMSESP::system_.syslog_enabled_;
#ifndef EMSESP_STANDALONE
    if (EMSESP::system_.syslog_enabled_) {
        node["syslogStarted"] = syslog_.started();
        node["syslogLevel"]   = FL_(list_syslog_level)[syslog_.log_level() + 1];
        node["syslogIP"]      = syslog_.ip();
        node["syslogQueue"]   = syslog_.queued();
    }
#endif

    // Modbus Status
    node            = output["modbus"].to<JsonObject>();
    node["enabled"] = EMSESP::system_.modbus_enabled_;
    if (EMSESP::system_.modbus_enabled_) {
        node["maxClients"] = EMSESP::system_.modbus_max_clients_;
        node["port"]       = EMSESP::system_.modbus_port_;
        node["timeout"]    = EMSESP::system_.modbus_timeout_;
    }

    // Sensor Status
    node = output["sensor"].to<JsonObject>();
    if (EMSESP::sensor_enabled()) {
        node["temperatureSensors"]     = EMSESP::temperaturesensor_.count_entities();
        node["temperatureSensorReads"] = EMSESP::temperaturesensor_.reads();
        node["temperatureSensorFails"] = EMSESP::temperaturesensor_.fails();
    }

    // Analog Status
    node            = output["analog"].to<JsonObject>();
    node["enabled"] = EMSESP::analog_enabled();
    if (EMSESP::analog_enabled()) {
        node["analogSensors"]     = EMSESP::analogsensor_.count_entities();
        node["analogSensorReads"] = EMSESP::analogsensor_.reads();
        node["analogSensorFails"] = EMSESP::analogsensor_.fails();
    }

    // API Status
    node = output["api"].to<JsonObject>();

// if we're generating test data for Unit Tests we dont want to count these API calls as it will pollute the data response
#if defined(EMSESP_UNITY)
    node["APICalls"] = 0;
    node["APIFails"] = 0;
#else
    node["APICalls"] = WebAPIService::api_count();
    node["APIFails"] = WebAPIService::api_fails();
#endif
    node["writesSkipped"] = WriteLimiter::instance().skipped();
    node["writesLimited"] = WriteLimiter::instance().limited();

    // EMS Bus Status
    node = output["bus"].to<JsonObject>();
    switch (EMSESP::bus_status()) {
    case EMSESP::BUS_STATUS_OFFLINE:
        node["busStatus"] = "disconnected";
        break;
    case EMSESP::BUS_STATUS_TX_ERRORS:
        node["busStatus"] = "connected, tx issues - try a different Tx Mode";
        break;
    case EMSESP::BUS_STATUS_CONNECTED:
        node["busStatus"] = "connected";
        break;
    default:
        node["busStatus"] = "unknown";
        break;
    }

    node["busProtocol"]            = EMSbus::is_ht3() ? "HT3" : "Buderus";
    node["busTelegramsReceived"]   = EMSESP::rxservice_.telegram_count();
    node["busReads"]               = EMSESP::txservice_.telegram_read_count();
    node["busWrites"]              = EMSESP::txservice_.telegram_write_count();
    node["busIncompleteTelegrams"] = EMSESP::rxservice_.telegram_error_count();
    node["busReadsFailed"]         = EMSESP::txservice_.telegram_read_fail_count();
    node["busWritesFailed"]        = EMSESP::txservice_.telegram_write_fail_count();
    node["busRxLineQuality"]       = EMSESP::rxservice_.quality();
    node["busTxLineQuality"]       = (EMSESP::txservice_.read_quality() + EMSESP::txservice_.write_quality()) / 2;

    // Settings
    node = output["settings"].to<JsonObject>();
    EMSESP::webSettingsService.read([&](const WebSettings & settings) {
        node["boardProfile"]      = settings.board_profile;
        node["locale"]            = settings.locale;
        node["txMode"]            = settings.tx_mode;
        node["emsBusID"]          = settings.ems_bus_id;
        node["showerTimer"]       = settings.shower_timer;
        node["showerMinDuration"] = settings.shower_min_duration; // seconds
        node["showerAlert"]       = settings.shower_alert;
        if (settings.shower_alert) {
            node["showerAlertColdshot"] = settings.shower_alert_coldshot; // seconds
            node["showerAlertTrigger"]  = settings.shower_alert_trigger;  // minutes
        }

        if (settings.board_profile == "CUSTOM") {
            node["phyType"] = settings.phy_type;
            if (settings.phy_type != PHY_type::PHY_TYPE_NONE) {
                node["ethPower"]      = settings.eth_power;
                node["ethPhyAddr"]    = settings.eth_phy_addr;
                node["ethClockMmode"] = settings.eth_clock_mode;
            }

            node["rxGPIO"]      = settings.rx_gpio;
            node["txGPIO"]      = settings.tx_gpio;
            node["dallasGPIO"]  = settings.dallas_gpio;
            node["pbuttonGPIO"] = settings.pbutton_gpio;
            node["ledGPIO"]     = settings.led_gpio;
            node["ledType"]     = settings.led_type;
        }

        node["hideLed"]          = settings.hide_led;
        node["readonlyMode"]     = settings.readonly_mode;
        node["writeProtection"]  = settings.write_protection;
        node["writeLimit"]       = settings.write_limit;
        node["writeLimitRefuse"] = settings.write_limit_refuse;
        node["fahrenheit"]       = settings.fahrenheit;
        node["dallasParasite"]   = settings.dallas_parasite;
        node["boolFormat"]       = settings.bool_format;
        node["boolDashboard"]    = settings.bool_dashboard;
        node["enumFormat"]       = settings.enum_format;
        node["analogEnabled"]    = settings.analog_enabled;
        node["telnetEnabled"]    = settings.telnet_enabled;
        node["maxWebLogBuffer"]  = settings.weblog_buffer;

        /*
 #if defined(EMSESP_UNITY)
         node["webLogBuffer"] = 0;
 #else
         node["webLogBuffer"] = EMSESP::webLogService.num_log_messages();
 #endif
 */
        node["modbusEnabled"]   = settings.modbus_enabled;
        node["forceHeatingOff"] = settings.boiler_heatingoff;
        node["developerMode"]   = settings.developer_mode;
        node["disableReset"]    = settings.disable_reset;
        node["autoFwCheck"]     = settings.auto_fw_check;
    });

    // Devices - show EMS devices if we have any
    JsonArray                     devices = output["devices"].to<JsonArray>();
    std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
    if (!EMSESP::emsdevices.empty()) {
        for (const auto & device_class : EMSFactory::device_handlers()) {
            for (const auto & emsdevice : EMSESP::emsdevices) {
                if (emsdevice && (emsdevice->device_type() == device_class.first)) {
                    JsonObject obj   = devices.add<JsonObject>();
                    obj["type"]      = emsdevice->device_type_name(); // non translated name
                    obj["name"]      = emsdevice->name();             // custom name
                    obj["deviceID"]  = Helpers::hextoa(emsdevice->device_id());
                    obj["productID"] = emsdevice->product_id();
                    obj["brand"]     = emsdevice->brand_to_char();
                    obj["version"]   = emsdevice->version();
                    obj["entities"]  = emsdevice->count_entities();
                    obj["online"]    = emsdevice->is_online();
                    obj["lastSeen"]  = emsdevice->last_seen_sec();
                    char result[1000];
                    (void)emsdevice->show_telegram_handlers(result, sizeof(result), EMSdevice::Handlers::RECEIVED);
                    if (result[0] != '\0') {
                        obj["handlersReceived"] = result; // don't show handlers if there aren't any
                    }

                    (void)emsdevice->show_telegram_handlers(result, sizeof(result), EMSdevice::Handlers::FETCHED);
                    if (result[0] != '\0') {
                        obj["handlersFetched"] = result;
                    }

                    (void)emsdevice->show_telegram_handlers(result, sizeof(result), EMSdevice::Handlers::PENDING);
                    if (result[0] != '\0') {
                        obj["handlersPending"] = result;
                    }

                    (void)emsdevice->show_telegram_handlers(result, sizeof(result), EMSdevice::Handlers::IGNORED);
                    if (result[0] != '\0') {
                        obj["handlersIgnored"] = result;
                    }
                }
            }
        }
    }

    // Also show EMSESP devices if we have any
    if (EMSESP::temperaturesensor_.count_entities()) {
        JsonObject obj  = devices.add<JsonObject>();
        obj["type"]     = F_(temperaturesensor);
        obj["name"]     = F_(temperaturesensor);
        obj["entities"] = EMSESP::temperaturesensor_.count_entities();
    }

    if (EMSESP::analogsensor_.count_entities()) {
        JsonObject obj  = devices.add<JsonObject>();
        obj["type"]     = F_(analogsensor);
        obj["name"]     = F_(analogsensor);
        obj["entities"] = EMSESP::analogsensor_.count_entities();
    }

    if (EMSESP::webSchedulerService.count_entities()) {
        JsonObject obj  = devices.add<JsonObject>();
        obj["type"]     = F_(scheduler);
        obj["name"]     = F_(scheduler);
        obj["entities"] = EMSESP::webSchedulerService.count_entities();
    }

    if (EMSESP::webCommandService.count_entities()) {
        JsonObject obj  = devices.add<JsonObject>();
        obj["type"]     = F_(commands);
        obj["name"]     = F_(commands);
        obj["entities"] = EMSESP::webCommandService.count_entities();
    }

    if (EMSESP::webProfileService.count_entities()) {
        JsonObject obj  = devices.add<JsonObject>();
        obj["type"]     = F_(profiles);
        obj["name"]     = F_(profiles);
        obj["entities"] = EMSESP::webProfileService.count_entities();
    }

    if (EMSESP::webCustomEntityService.count_entities()) {
        JsonObject obj  = devices.add<JsonObject>();
        obj["type"]     = F_(custom);
        obj["name"]     = F_(custom);
        obj["entities"] = EMSESP::webCustomEntityService.count_entities();
    }

    return true; // this function always returns true!
}

#if defined(EMSESP_TEST)
// run a test, e.g. http://ems-esp/api?device=system&cmd=test&data=boiler
bool System::command_test(const char * value, const int8_t id) {
    if (value) {
        return Test::test(value, id);
    } else {
        return false;
    }
}
#endif

// takes a board profile and populates a data array with GPIO configurations
// returns false if profile is unknown
//
// 0=led, 1=dallas, 2=rx, 3=tx, 4=button, 5=phy_type, 6=eth_power, 7=eth_phy_addr, 8=eth_clock_mode, 9=led_type
//
bool System::load_board_profile(std::vector<int8_t> & data, const std::string & board_profile, const bool apply_gpios) {
    decltype(valid_system_gpios_) gpios;
    bool                          board_gpios = false; // the S2/S3 boards take their list from the chip
    if (board_profile == "default") {
        return false; // unknown, return false
    } else if (board_profile == "S32") {
        data  = {2, 18, 23, 5, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // BBQKees Gateway S32
        gpios = {0, 2, 5, 18, 23};
    } else if (board_profile == "E32") {
        data  = {2, 4, 5, 17, 33, PHY_type::PHY_TYPE_LAN8720, 16, 1, 0, 0}; // BBQKees Gateway E32
        gpios = {0, 2, 4, 5, 16, 17, 33};
    } else if (board_profile == "E32V2") {
        data  = {2, 14, 4, 5, 34, PHY_type::PHY_TYPE_LAN8720, 15, 0, 1, 0}; // BBQKees Gateway E32 V2
        gpios = {0, 2, 4, 5, 14, 15, 34};
    } else if (board_profile == "E32V2_2") {
        data  = {32, 14, 4, 5, 34, PHY_type::PHY_TYPE_LAN8720, 15, 0, 1, 1}; // BBQKees Gateway E32 V2.2, rgb led
        gpios = {0, 2, 4, 5, 14, 15, 32, 34, 36, 39};                        // system analogs 36, 39, led 2
    } else if (board_profile == "MH-ET") {
        data = {2, 18, 23, 5, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // MH-ET Live D1 Mini
        // allow only pins that are marked as `can always be used`
        gpios = {0, 2, 5, 18, 23, 12, 13, 14, 15, 16, 17, 26, 27, 33};
        // can always be used: 12, 13 ,14, 15, 16, 17, 26, 27, 33
        // can be used if no other function 2, 4, 5, 9, 10, 18, 19, 21, 22, 23, 25, 34, 35, 36, 39
    } else if (board_profile == "NODEMCU") {
        data = {2, 18, 23, 5, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // NodeMCU 32S
        // https://blog.berrybase.de/esp32-node-mcu-module-anfaenger-guide/
        // all available pins, exclude uart0
        gpios = {0, 2, 5, 18, 23, 4, 12, 13, 14, 15, 16, 17, 21, 22, 25, 26, 27, 32, 33, 34, 35, 36, 39};
    } else if (board_profile == "LOLIN") {
        data = {2, 18, 17, 16, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // Lolin D32
        // https://www.wemos.cc/en/latest/d32/d32.html
        gpios = {2, 18, 17, 16, 0, 4, 5, 12, 13, 14, 15, 21, 22, 25, 26, 27, 32, 33, 34, 35, 36, 39};
    } else if (board_profile == "OLIMEX") {
        data = {0, 0, 36, 4, 34, PHY_type::PHY_TYPE_LAN8720, -1, 0, 0, 0}; // Olimex ESP32-EVB (uses U1TXD/U1RXD/BUTTON, no LED or Temperature sensor)
        // https://github.com/OLIMEX/ESP32-EVB/blob/master/HARDWARE/REV-K1/ESP32-EVB_Rev_K1.pdf
        // uart0 = 1, 3; CAN = 5, 35; relais = 32, 33; ir = 12(tx), 39(rx); SD-card = 2, 14, 15, button = 34
        // relais and ir can be configured as analog sensor
        gpios = {4, 34, 36, 12, 13, 21, 22, 25, 26, 27, 32, 33, 39};
    } else if (board_profile == "OLIMEXPOE") {
        data = {0, 0, 36, 4, 34, PHY_type::PHY_TYPE_LAN8720, 12, 0, 3, 0}; // Olimex ESP32-POE
        // https://github.com/OLIMEX/ESP32-POE/blob/master/HARDWARE/ESP32-PoE-hardware-revision-L1/ESP32-PoE_Rev_L1.pdf
        // uart0 = 1, 3; SD-card = 2, 14, 15; button = 34;
        gpios = {4, 34, 36, 12, 13, 21, 22, 25, 26, 27, 32, 33, 39};
    } else if (board_profile == "OLIMEXPOEW") {
        data  = {0, 0, 36, 4, 34, PHY_type::PHY_TYPE_LAN8720, 12, 0, 1, 0}; // Olimex ESP32-POE-ISO WROVER (PSRAM)
        gpios = {4, 34, 36, 12, 13, 21, 22, 25, 26, 27, 32, 33, 39};
    } else if (board_profile == "C3MINI") {
#if defined(BOARD_C3_MINI_V1)
        data = {7, 1, 4, 5, 9, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // Lolin C3 Mini V1
#else
        data = {7, 1, 4, 5, 9, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 1}; // Lolin C3 Mini with RGB Led
#endif
        // https://www.wemos.cc/en/latest/c3/c3_mini.html
        gpios = {0, 1, 3, 4, 5, 6, 7, 9, 10, 20, 21};
    } else if (board_profile == "S2MINI") {
        data = {15, 7, 11, 12, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // Lolin S2 Mini
        // https://www.wemos.cc/en/latest/s2/s2_mini.html
        board_gpios = true;
    } else if (board_profile == "S3MINI") {
        data = {17, 18, 8, 5, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // Liligo S3
        // https://lilygo.cc/products/t7-s3
        board_gpios = true;
    } else if (board_profile == "S32S3") {
        data  = {2, 18, 5, 17, 0, PHY_type::PHY_TYPE_NONE, 0, 0, 0, 0}; // BBQKees Gateway S3
        gpios = {0, 2, 5, 17, 18};
    } else {
        return false; // unknown, return false
    }

    // the Web UI previews a profile without choosing it, so only replace the GPIO lists when asked
    if (apply_gpios) {
        std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
        if (board_gpios) {
            set_valid_system_gpios();
        } else {
            valid_system_gpios_ = gpios;
        }
    }

    return true;
}

// led command
// https://github.com/emsesp/EMS-ESP32/issues/3063
// /api//system/led command that takes an argument in the form [color]:[pattern]
// color is red, green, blue, yellow, white
// color is optional
// pattern is
//  blink1 for 1 time
//  blink2 for 2 times
//  blink3 for 3 times
//  rgb for RGB
//  cpc for CPC
// For example: /api/system/led?data=red:blink1
// For older non-RGB models, the colour would default to just being on.
bool System::command_led(const char * value, const int8_t) {
    if (!value) {
        return false; // no argument
    }

    std::string arg = value;
    std::string color;
    std::string pattern;
    auto        sep = arg.find(':');
    if (sep == std::string::npos) {
        pattern = arg; // no color given, only a pattern
    } else {
        color   = arg.substr(0, sep);
        pattern = arg.substr(sep + 1);
    }

    // set and validate the color and pattern
    if (!EMSESP::led_.set_custom_led_routine(color, pattern)) {
        LOG_ERROR("Invalid color or pattern");
        return false;
    }

    return true;
}

// txpause command - temporarily pause the TX, by setting Txmode to 0 (disabled)
bool System::command_txpause(const char * value, const int8_t) {
    bool arg;
    if (!Helpers::value2bool(value, arg)) {
        return false; // argument not recognized
    }

    if (!arg) {
        // false resumes: restore the Tx mode from the settings
        if (EMSbus::tx_mode() == EMS_TXMODE_OFF) {
            EMSESP::webSettingsService.read([&](WebSettings & settings) {
                EMSbus::tx_mode(settings.tx_mode);
#ifdef EMSESP_DEBUG
                LOG_INFO("TX mode restored (value %d)", settings.tx_mode);
#else
                LOG_INFO("TX active");
#endif
            });
        }
    } else {
        // true pauses: Tx mode 0 (off)
        if (EMSbus::tx_mode() != EMS_TXMODE_OFF) {
            EMSbus::tx_mode(EMS_TXMODE_OFF);
#ifdef EMSESP_DEBUG
            LOG_INFO("TX mode set to OFF (value %d)", EMS_TXMODE_OFF);
#else
            LOG_INFO("TX paused");
#endif
        }
    }

    return true;
}

// format command - factory reset, removing all settings files
bool System::command_format(const char * value, const int8_t id) {
    if (EMSESP::system_.disable_reset()) {
        LOG_NOTICE("Factory reset disabled");
        return false;
    }

#if !defined(EMSESP_STANDALONE) && !defined(EMSESP_TEST)
    // don't really format the filesystem in test or standalone mode
    if (LittleFS.format()) {
        LOG_INFO("Filesystem formatted successfully. All settings files removed.");
    } else {
        LOG_ERROR("Format failed");
    }
    if (!CoreDump::erase()) {
        LOG_ERROR("Failed to erase the crash dump");
    }
    EMSESP::system_.coredump_.clear();
    EMSESP::system_.wipe_fs_ = true;
#else
    LOG_ERROR("Format command not available in standalone or test mode");
#endif

    EMSESP::nvs_.remove(EMSESP_NVS_JWT_KEY);
    EMSESP::nvs_.remove(EMSESP_NVS_TOKENS_RESET);
    Roomctrl::forget();

// in debug we also remove all the NVS keys
#ifdef EMSESP_DEBUG
    LOG_DEBUG("Setting NVS fresh firmware flag");
    EMSESP::nvs_.putBool(EMSESP_NVS_BOOT_NEW_FIRMWARE, true);
#endif

    // restart will be handled by the main loop
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
    return true;
}

// erases the core dump from the last crash, so the next one shows up as new
bool System::command_coredump(const char * value, const int8_t id) {
#if !defined(EMSESP_STANDALONE)
    if (!CoreDump::erase()) {
        LOG_ERROR("Failed to erase the crash dump");
        return false;
    }
    EMSESP::system_.coredump_.clear();
    LOG_INFO("Crash dump erased");
#endif
    return true;
}

// restart command - perform a hard reset (system reboot)
bool System::command_restart(const char * value, const int8_t id) {
    if (id == 0) {
        // if it has an id then it's a web call and we need to queue the restart
        // default id is -1 when calling /api/system/restart directly for example
        LOG_INFO("Preparing to restart system");
        EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_PENDING_RESTART);
        return true;
    }

    // LOG_INFO("Restarting system...");
    // restart will be handled by the main loop
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_RESTART_REQUESTED);
    return true;
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wswitch"

std::string System::reset_reason(uint8_t cpu) const {
#ifndef EMSESP_STANDALONE
    switch (esp_rom_get_reset_reason(cpu)) {
    case RESET_REASON_CHIP_POWER_ON:
        return ("Power on reset");
    case 2: // not on esp32
        return ("reset pin");
    case RESET_REASON_CORE_SW:
        return ("Software reset");
    case 4: // not on S2, C3
        return ("Legacy watch dog reset");
    case RESET_REASON_CORE_DEEP_SLEEP:
        return ("Deep sleep reset");
    case 6: // RESET_REASON_CORE_SDIO: // not on S2, S3, C3
        return ("Reset by SDIO");
    case RESET_REASON_CORE_MWDT0:
        return ("Timer group0 watch dog reset");
    case RESET_REASON_CORE_MWDT1:
        return ("Timer group1 watch dog reset");
    case RESET_REASON_CORE_RTC_WDT:
        return ("RTC watch dog reset");
    case 10:
        return ("Intrusion reset CPU");
    case RESET_REASON_CPU0_MWDT0:
        return ("Timer group reset CPU");
    case RESET_REASON_CPU0_SW:
        return ("Software reset CPU");
    case RESET_REASON_CPU0_RTC_WDT:
        return ("RTC watch dog reset: CPU");
    case 14: // RESET_REASON_CPU1_CPU0: // not on S2, S3, C3
        return ("APP CPU reset by PRO CPU");
    case RESET_REASON_SYS_BROWN_OUT:
        return ("Brownout reset");
    case RESET_REASON_SYS_RTC_WDT:
        return ("RTC watch dog reset: CPU+RTC");
    default:
        break;
    }
#endif
    return "Unknown";
}

// unlike the ROM reason per CPU, this tells a crash or watchdog apart from a normal software restart
const char * System::restart_reason() const {
#ifndef EMSESP_STANDALONE
    switch (esp_reset_reason()) {
    case ESP_RST_POWERON:
        return "Power on";
    case ESP_RST_EXT:
        return "Reset pin";
    case ESP_RST_SW:
        return "Software restart";
    case ESP_RST_PANIC:
        return "Crash";
    case ESP_RST_INT_WDT:
        return "Interrupt watchdog";
    case ESP_RST_TASK_WDT:
        return "Task watchdog";
    case ESP_RST_WDT:
        return "Watchdog";
    case ESP_RST_DEEPSLEEP:
        return "Deep sleep wake-up";
    case ESP_RST_BROWNOUT:
        return "Brownout";
    case ESP_RST_SDIO:
        return "SDIO reset";
    case ESP_RST_USB:
        return "USB reset";
    case ESP_RST_JTAG:
        return "JTAG reset";
    default:
        break;
    }
#endif
    return "Unknown";
}
#pragma GCC diagnostic pop

// set NTP status
void System::ntp_connected(bool b) {
    if (b != ntp_connected_) {
        if (b) {
            LOG_INFO("NTP connected");
            set_partition_install_date();
        } else {
            LOG_WARNING("NTP disconnected"); // if turned off report it
        }
    }

    ntp_connected_  = b;
    ntp_last_check_ = b ? uuid::get_uptime_sec() : 0;
}

// get NTP status
bool System::ntp_connected() {
    if ((uuid::get_uptime_sec() - ntp_last_check_ > NTP_TIMEOUT_SEC) && ntp_connected_) {
        ntp_connected(false);
    }

    return ntp_connected_;
}

// see if its a BBQKees Gateway by checking the eFuse values
String System::getBBQKeesGatewayDetails([[maybe_unused]] uint8_t detail) {
#ifndef EMSESP_STANDALONE
    union {
        struct {
            uint32_t no : 4;
            uint32_t month : 4;
            uint32_t year : 8;
            uint32_t rev_minor : 4;
            uint32_t rev_major : 4;
            uint32_t model : 4;
            uint32_t mfg : 4;
        };

        uint32_t reg;
    } gw;

    for (uint8_t reg = 0; reg < 8; reg++) {
        gw.reg = esp_efuse_read_reg(EFUSE_BLK3, reg);
        if (reg == 7 || esp_efuse_read_reg(EFUSE_BLK3, reg + 1) == 0)
            break;
    }

    const char * mfg[]   = {"unknown", "BBQKees Electronics", "", "", "", "", "", ""};
    const char * model[] = {"unknown", "S3", "E32V2", "E32V2.2", "S32", "E32", "", ""};
    const char * board[] = {"CUSTOM", "S32S3", "E32V2", "E32V2_2", "S32", "E32", "", ""};

    switch (detail) {
    case FUSE_VALUE::MFG:
        return gw.mfg < 2 ? String(mfg[gw.mfg]) : "unknown";
    case FUSE_VALUE::MODEL:
        return gw.model < 6 ? String(model[gw.model]) : "unknown";
    case FUSE_VALUE::BOARD:
        return gw.model < 6 ? String(board[gw.model]) : board_profile_;
    case FUSE_VALUE::REV:
        return String(gw.rev_major) + "." + String(gw.rev_minor);
    case FUSE_VALUE::BATCH:
        return String(2000 + gw.year) + (gw.month < 10 ? "0" : "") + String(gw.month) + String(gw.no);
    case FUSE_VALUE::FUSE:
        return "0x" + String(gw.reg, 16);
    case FUSE_VALUE::ALL:
    default:
        break;
    }

    if (!gw.reg || gw.mfg > 1 || gw.model > 5) {
        return "";
    }

    return String(mfg[gw.mfg]) + " " + String(model[gw.model]) + " rev." + String(gw.rev_major) + "." + String(gw.rev_minor) + "/" + String(2000 + gw.year)
           + (gw.month < 10 ? "0" : "") + String(gw.month) + String(gw.no);
#else
    return "";
#endif
}

static GatewayCertificate::Result verify_gateway_certificate(const char * certificate, char (&model)[GatewayCertificate::MAX_MODEL_LENGTH + 1]) {
    uint8_t mac[6] = {0};
#ifndef EMSESP_STANDALONE
    esp_efuse_mac_get_default(mac); // the factory MAC, the others can be changed
#endif
    return GatewayCertificate::verify(certificate, mac, GATEWAY_PUBLIC_KEYS, model);
}

void System::check_gateway_certificate() {
    if (!GATEWAY_PUBLIC_KEYS.size() || !EMSESP::nvs_.isKey(EMSESP_NVS_GATEWAY_CERT)) {
        return;
    }
    const auto result = verify_gateway_certificate(EMSESP::nvs_.getString(EMSESP_NVS_GATEWAY_CERT).c_str(), gateway_model_);
    if (result != GatewayCertificate::Result::OK) {
        LOG_WARNING("Gateway certificate ignored: %s", GatewayCertificate::reason(result));
    }
}

const char * System::gateway_status() {
    if (!GATEWAY_PUBLIC_KEYS.size()) {
        return "";
    }
    if (gateway_model_[0]) {
        return "verified";
    }
    // temporary, for gateways sold before there were certificates. The eFuse ID can be copied
    return getBBQKeesGatewayDetails(FUSE_VALUE::MFG).startsWith("BBQKees") ? "unregistered" : "unverified";
}

// saves the certificate of this gateway, a refused one leaves the saved one as it is
bool System::command_gatewaycert(const char * value, const int8_t id, JsonObject output) {
    char       model[GatewayCertificate::MAX_MODEL_LENGTH + 1];
    const auto result = verify_gateway_certificate(value ? value : "", model);
    if (result != GatewayCertificate::Result::OK) {
        output["message"] = GatewayCertificate::reason(result);
        return false;
    }
    if (!EMSESP::nvs_.putString(EMSESP_NVS_GATEWAY_CERT, value)) {
        output["message"] = "could not be saved";
        return false;
    }
    strlcpy(EMSESP::system_.gateway_model_, model, sizeof(EMSESP::system_.gateway_model_));
    output["gateway_status"] = EMSESP::system_.gateway_status();
    output["gateway_model"]  = EMSESP::system_.gateway_model();
    return true;
}

// Stream from an URL and send straight to OTA uploader service.
//
// This function needs to be called twice, 1st pass once with a url to persist it, 2nd pass with no arguments to start the upload
// This is to avoid timeouts in callback functions, like calling from a web hook.
bool System::uploadFirmwareURL(const char * url, bool allow_custom) {
#ifndef EMSESP_STANDALONE
    static String saved_url;
    static bool   saved_allow_custom = false; // the user agreed to install a custom build

    if (url && strlen(url) > 0) {
        // if the passed URL is "reset" abort the current upload. This is called when an error happens during OTA
        if (strncmp(url, "reset", 5) == 0) {
            LOG_DEBUG("Firmware upload - resetting");
            saved_url.clear();
            return true;
        }

        const auto status = EMSESP::system_.systemStatus();
        if (status == SYSTEM_STATUS::SYSTEM_STATUS_PENDING_UPLOAD || status >= SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
            LOG_ERROR("Firmware upload already in progress");
            return false; // the running download keeps its URL
        }

        if (!FirmwareURL::allowed(url)) {
            LOG_ERROR("Only EMS-ESP releases can be installed from a URL, upload the file instead");
            saved_url.clear();
            return false;
        }

        // given a URL to download from, save it ready for the 2nd pass
        saved_url          = url;
        saved_allow_custom = allow_custom;
        LOG_INFO("Firmware location: %s", saved_url.c_str());
        EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_PENDING_UPLOAD); // we're ready to start the upload
        return true;
    }

    // check we have a valid URL from the 1st pass
    if (saved_url.isEmpty()) {
        LOG_ERROR("Firmware upload failed - invalid URL");
        return false; // error
    }

    Shell::loop_all(); // flush log buffers so latest messages are shown in console

    if (!FirmwareURL::allowed(saved_url.c_str())) {
        LOG_ERROR("Only EMS-ESP releases can be installed from a URL, upload the file instead");
        saved_url.clear();
        return false;
    }

    const int scheme_len = 8; // "https://"

    WiFiClient    basic_client;
    ESP_SSLClient ssl_client;

    Stream * stream        = nullptr;
    int      firmware_size = 0;

    ssl_client.setInsecure(); // no CA validation, matches the rest of the project. The firmware signature and version are checked instead
    // a small (e.g. 1 KB) RX buffer makes the body unreadable: the headers still fit one small
    // record, hence Content-Length looks fine, but the first body record cannot be decoded
    ssl_client.setBufferSizes(HttpClient::TLS_RX_BUFFER_SIZE, HttpClient::TLS_TX_BUFFER_SIZE);
    ssl_client.setSessionTimeout(HttpClient::TLS_SESSION_TIMEOUT_S);

    basic_client.setConnectionTimeout(FIRMWARE_UPLOAD_READ_TIMEOUT_S * 1000); // TCP connect, the core defaults to 3s
    ssl_client.setTimeout(FIRMWARE_UPLOAD_READ_TIMEOUT_S);                    // Stream::readBytes timeout
    ssl_client.setClient(&basic_client, true);

    const uint16_t port           = 443;
    String         url_remain     = saved_url.substring(scheme_len);
    int            redirect_count = 0;

    while (true) {
        // split url_remain into host and path
        String host;
        String path;
        int    s = url_remain.indexOf('/');
        if (s < 0) {
            host = url_remain;
            path = "/";
        } else {
            host = url_remain.substring(0, s);
            path = url_remain.substring(s);
        }

        LOG_DEBUG("Connecting to %s", host.c_str());
        if (!ssl_client.connect(host.c_str(), port)) {
            LOG_ERROR("Firmware upload failed - connection failed");
            return false;
        }

        // send a minimal HTTP/1.0 GET so we don't have to deal with chunked encoding
        ssl_client.print("GET ");
        ssl_client.print(path);
        ssl_client.println(" HTTP/1.0");
        ssl_client.print("Host: ");
        ssl_client.println(host);
        ssl_client.println("User-Agent: EMS-ESP");
        ssl_client.println("Connection: close");
        ssl_client.print("\r\n");

        // wait for the first byte (matching the previous HTTP timeout)
        uint32_t ms = millis();
        while (ssl_client.connected() && !ssl_client.available() && millis() - ms < FIRMWARE_UPLOAD_RESPONSE_TIMEOUT) {
            delay(1);
        }

        // parse status line: "HTTP/1.x CODE TEXT"
        String status_line = ssl_client.readStringUntil('\n');
        int    sp          = status_line.indexOf(' ');
        int    http_code   = (sp >= 0) ? status_line.substring(sp + 1, sp + 4).toInt() : 0;

        // parse response headers, looking for Content-Length and Location
        int    content_length = -1;
        String location;
        while (ssl_client.connected() || ssl_client.available()) {
            String line = ssl_client.readStringUntil('\n');
            line.trim();
            if (line.isEmpty()) {
                break; // end of headers
            }

            int colon = line.indexOf(':');
            if (colon < 0) {
                continue;
            }

            String name = line.substring(0, colon);
            name.toLowerCase();
            String val = line.substring(colon + 1);
            val.trim();
            if (name == "content-length") {
                content_length = val.toInt();
            } else if (name == "location") {
                location = val;
            }
        }

        // follow redirects manually (GitHub releases redirect to release-assets.githubusercontent.com)
        if (http_code == 301 || http_code == 302 || http_code == 303 || http_code == 307 || http_code == 308) {
            ssl_client.stop();
            if (location.isEmpty() || ++redirect_count > 5) {
                LOG_ERROR("Firmware upload failed - too many redirects");
                return false;
            }

            String next;
            if (location.startsWith("/")) {
                next = "https://" + host + location; // relative redirect, same host
            } else {
                next = location;
            }
            if (!FirmwareURL::redirect_allowed(next.c_str())) {
                LOG_ERROR("Firmware upload failed - unsupported redirect to %s", location.c_str());
                return false;
            }
            url_remain = next.substring(scheme_len);

            LOG_DEBUG("Following redirect to %s", url_remain.c_str());
            continue;
        }

        if (http_code != 200) {
            ssl_client.stop();
            LOG_ERROR("Firmware upload failed - HTTP code %d", http_code);
            return false;
        }

        if (content_length <= 0) {
            ssl_client.stop();
            LOG_ERROR("Firmware upload failed - missing Content-Length");
            return false;
        }

        // wait for the first byte of the body so the read loop sees real data
        // (headers and body may arrive in separate TLS records)
        uint32_t body_wait = millis();
        while (ssl_client.connected() && !ssl_client.available() && millis() - body_wait < FIRMWARE_UPLOAD_RESPONSE_TIMEOUT) {
            delay(1);
        }

        if (!ssl_client.available()) {
            ssl_client.stop();
            LOG_ERROR("Firmware upload failed - no body received");
            return false;
        }

        stream        = &ssl_client;
        firmware_size = content_length;
        break;
    }

    // the recovery firmware is recognized by its filename. It's written to the factory partition and
    // EMS-ESP keeps running, there is no restart
#ifdef EMSESP_HAS_RECOVERY
    String file_name = saved_url.substring(saved_url.lastIndexOf('/') + 1);
    file_name.toLowerCase();
    const bool is_recovery = file_name.indexOf("recovery") >= 0;
#else
    const bool is_recovery = false;
#endif
    // on the heap, the loop task's stack is small
    auto ota = std::make_unique<OtaUpdater>();
    ota->allowCustom(saved_allow_custom);

    // check we have a valid size
    if (firmware_size < (int)(is_recovery ? ota_file::MIN_RECOVERY_FIRMWARE_SIZE : MIN_FIRMWARE_SIZE)) {
        LOG_ERROR("Firmware upload failed - invalid size");
        return false; // error
    }

    const esp_partition_t * target = nullptr;
#ifdef EMSESP_HAS_RECOVERY
    if (is_recovery) {
        target = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
        if (target == nullptr || target == esp_ota_get_running_partition()) {
            LOG_ERROR("The recovery firmware can't be installed on this board");
            return false; // error
        }
    }
#endif

    if (!ota->beginFirmware(firmware_size, target)) {
        LOG_ERROR("%s upload failed - %s", is_recovery ? "Recovery firmware" : "Firmware", ota->errorString());
        return false; // error
    }

    LOG_INFO("%s uploading (size: %dKB) over HTTPS. Please wait...", is_recovery ? "Recovery firmware" : "Firmware", firmware_size / 1024);

    Shell::loop_all(); // flush log buffers so latest messages are shown in console

    // we're about to start the upload, set the status so the Web System Monitor spots it
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING);

    // explicit chunked read loop instead of a stream copy:
    uint8_t buf[FIRMWARE_UPLOAD_CHUNK_SIZE];
    size_t  total_read = 0;
    bool    magic_ok   = false;
    int     last_pct   = -1;

    while (total_read < (size_t)firmware_size) {
        // a cancel is signalled by the WebUI dropping the status below UPLOADING (back to NORMAL)
        // via the systemStatus action, which runs on the AsyncTCP task while we're blocked here
        if (EMSESP::system_.systemStatus() < SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
            LOG_WARNING("Firmware upload cancelled at %u of %d bytes", (unsigned)total_read, firmware_size);
            ota->abort(); // release the OTA partition handle so a later attempt can start cleanly

            ssl_client.stop(); // drop the connection
            saved_url.clear(); // prevent it from downloading again
            EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);
            Shell::loop_all(); // flush log buffers so the cancel message shows in the console
            return true;       // not an error - don't trigger the failure/reset path in emsesp.cpp
        }

        // wait for some data or for the connection to drop
        uint32_t wait_start = millis();
        while (!stream->available()) {
            if (!ssl_client.connected()) {
                break;
            }

            if (millis() - wait_start > FIRMWARE_UPLOAD_STALL_TIMEOUT) {
                break;
            }

            // also bail out promptly if a cancel arrives mid-stall
            if (EMSESP::system_.systemStatus() < SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
                break;
            }

            delay(1);
        }

        if (!stream->available()) {
            // if the inner wait broke because of a cancel, loop back so the top-of-loop handler runs
            if (EMSESP::system_.systemStatus() < SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
                continue;
            }

            LOG_ERROR("Firmware upload failed - read stalled at %u of %d bytes", (unsigned)total_read, firmware_size);
            ota->abort();

            EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD);
            return false;
        }

        size_t want = (size_t)firmware_size - total_read;
        if (want > FIRMWARE_UPLOAD_CHUNK_SIZE) {
            want = FIRMWARE_UPLOAD_CHUNK_SIZE;
        }

        size_t n = stream->readBytes(buf, want);
        if (n == 0) {
            LOG_ERROR("Firmware upload failed - read returned 0 at %u of %d bytes", (unsigned)total_read, firmware_size);
            ota->abort();

            EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD);
            return false;
        }

        // verify the ESP image magic byte the very first time so we fail fast with a
        // clear message if the URL points at the wrong asset (HTML, archive, ...)
        if (!magic_ok) {
            if (buf[0] != 0xE9) {
                LOG_ERROR("Firmware upload failed - bad magic byte 0x%02X (expected 0xE9, not an ESP32 firmware image?)", buf[0]);
                ota->abort();

                EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD);
                return false;
            }

            // the recovery firmware must be for this chip, and really be the recovery
            if (is_recovery && !(OtaUpdater::isCompatibleFirmware(buf, n) && OtaUpdater::isRecoveryFirmware(buf, n))) {
                LOG_ERROR("Recovery firmware upload failed - not a recovery firmware image for this chip");
                ota->abort();

                EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD);
                return false;
            }

            // the signature proves who built it, not which version it is. Without this an older official build could
            // be sent instead, as the server isn't verified. Builds up to 3.10.0-dev.36 have no version in the image
            esp_app_desc_t desc;
            if (!saved_allow_custom && !(OtaUpdater::readAppDesc(buf, n, desc) && FirmwareURL::names_image(saved_url.c_str(), desc.project_name, desc.version))) {
                LOG_ERROR("Firmware upload failed - the version in the file doesn't match its name");
                ota->abort();

                EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_ERROR_NOT_OFFICIAL); // the user can still agree to install it
                return false;
            }

            magic_ok = true;
        }

        if (!ota->write(buf, n)) {
            LOG_ERROR("Firmware upload failed - flash write error at %u of %d bytes: %s", (unsigned)total_read, firmware_size, ota->errorString());
            ota->abort();

            EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD);
            return false;
        }

        total_read += n;

        // update the WebUI status, but only when the percentage actually changes
        int pct = (int)(total_read * 100 / (size_t)firmware_size);
        if (pct != last_pct) {
            EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING + pct);
            last_pct = pct;
        }

        yield();
    }

    if (!ota->end()) {
        LOG_ERROR("Firmware upload failed - %s", ota->errorString());
        EMSESP::system_.systemStatus(ota->notOfficial() ? SYSTEM_STATUS::SYSTEM_STATUS_ERROR_NOT_OFFICIAL : SYSTEM_STATUS::SYSTEM_STATUS_ERROR_UPLOAD);
        return false; // error
    }

    saved_url.clear(); // prevent from downloading again

    if (ota->isOfficial()) {
        LOG_INFO("Official EMS-ESP build, signature verified");
    } else {
        LOG_WARNING("Custom build installed, it isn't signed by EMS-ESP");
    }

    if (is_recovery) {
        // no restart. The partition info is updated later on the AsyncTCP task, see recovery_installed_apply()
        EMSESP::system_.recovery_installed_deferred();
        LOG_INFO("Recovery firmware uploaded successfully");
        EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);
        return true;
    }

    LOG_INFO("Firmware uploaded successfully. Restarting...");
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_PENDING_RESTART);
#endif

    return true; // OK
}

bool System::official_build() {
#ifndef EMSESP_STANDALONE
    static int8_t official = -1; // reads the whole image, so only once
    if (official < 0) {
        official = OtaUpdater::isOfficialFirmware(esp_ota_get_running_partition()) ? 1 : 0;
    }
    return official == 1;
#else
    return false;
#endif
}

std::string System::platform_name() {
#ifndef EMSESP_STANDALONE
    const uint32_t flash_kb = ESP.getFlashChipSize() / 1024;
    return std::string(EMSESP_PLATFORM) + (flash_kb >= 32768 ? "-32MB" : flash_kb >= 16384 ? "-16MB" : "-4MB") + (psram_ ? "+" : "");
#else
    return EMSESP_PLATFORM;
#endif
}

// read command, e.g. read <deviceID> <type ID> [offset] [length] from console or API
// from Console use quotes so: call system read "<deviceID> <type ID> [offset] [length]"
bool System::readCommand(const char * data) {
    if (!data) {
        return false;
    }

    // extract <deviceID> <type ID> [offset] [length] from string
    char * p;
    char * save;
    char   value[11];

    // make a copy so we can iterate, e.g. "0x08 0x01A5 0x00 0x19"
    char data_args[32];
    strlcpy(data_args, data, sizeof(data_args));

    uint8_t  device_id = 0; // is in hex
    uint16_t type_id   = 0; // is in hex
    uint8_t  length    = 0;
    uint8_t  offset    = 0;

    // first check deviceID
    if ((p = strtok_r(data_args, " ,", &save))) {      // delimiter comma or space
        strlcpy(value, p, sizeof(value));              // get string
        device_id = (uint8_t)Helpers::hextoint(value); // convert hex to int
        if (!EMSESP::valid_device(device_id)) {
            LOG_ERROR("Invalid device ID (0x%02X) in read command", device_id);
            return false; // invalid device
        }
    }

    // iterate until end
    uint8_t num_args = 0;
    while (p != nullptr) {
        if ((p = strtok_r(nullptr, " ,", &save))) { // delimiter comma or space
            strlcpy(value, p, sizeof(value));       // get string
            if (num_args == 0) {
                type_id = (uint16_t)Helpers::hextoint(value); // convert hex to int
            } else if (num_args == 1) {
                offset = Helpers::atoint(value); // decimal
            } else if (num_args == 2) {
                length = Helpers::atoint(value); // decimal
            }

            num_args++;
        }
    }

    if (num_args == 0) {
        return false; // invalid number of arguments
    }

    EMSESP::send_read_request(type_id, device_id, offset, length, true);
    EMSESP::set_read_id(type_id);

    return true;
}

// system read command
bool System::command_read(const char * value, const int8_t) {
    return readCommand(value);
}

// set the system status code - SYSTEM_STATUS in system.h
// this is also used in the SystemMonitor.tsx WebUI to show the progress of the firmware upload, start at 100
void System::systemStatus(uint8_t status_code) {
    if (systemStatus_ != status_code) {
        systemStatus_ = status_code;
#ifdef EMSESP_DEBUG
        if (status_code < SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
            LOG_DEBUG("Setting System status code %d", status_code);
        }
#endif
    }
}

uint8_t System::systemStatus() {
    return systemStatus_;
}

// takes two arguments:
//  the first is the full range of pins to consider
//  the second is a string range of GPIOs to exclude, like "6-11, 1, 23, 24-48"
// returns a vector array of GPIOs that are valid for use
std::vector<uint8_t, AllocatorPSRAM<uint8_t>> System::string_range_to_vector(const std::string & range, const std::string & exclude) {
    // parses a list like "6-11, 1, 23" into out
    auto parse = [](const std::string & list, std::vector<uint8_t, AllocatorPSRAM<uint8_t>> & out) {
        std::string::size_type prev = 0;
        while (prev <= list.size()) {
            auto pos = list.find(',', prev);
            if (pos == std::string::npos) {
                pos = list.size();
            }
            const std::string part = list.substr(prev, pos - prev);
            prev                   = pos + 1;
            if (part.find_first_of("0123456789") == std::string::npos) {
                continue;
            }
            const auto dash  = part.find('-');
            const long start = strtol(part.c_str(), nullptr, 10);
            const long end   = dash == std::string::npos ? start : strtol(part.c_str() + dash + 1, nullptr, 10);
            for (long i = start; i <= end; i++) {
                out.push_back(static_cast<uint8_t>(i));
            }
        }
    };

    std::vector<uint8_t, AllocatorPSRAM<uint8_t>> gpios;
    parse(range, gpios);

    if (!exclude.empty()) {
        std::vector<uint8_t, AllocatorPSRAM<uint8_t>> exclude_gpios;
        parse(exclude, exclude_gpios);
        gpios.erase(std::remove_if(gpios.begin(),
                                   gpios.end(),
                                   [&exclude_gpios](uint8_t gpio) { return std::find(exclude_gpios.begin(), exclude_gpios.end(), gpio) != exclude_gpios.end(); }),
                    gpios.end());
    }

    return gpios;
}

// initialize a list of valid GPIOs based on the ESP32 board
// string_to_vector() take two strings, the first is the range of GPIOs to use, the second is a list of GPIOs to exclude
// notes:
//   we always allow 0 (which is usually a strapping pin), because it's used to indicate whether EMS-ESP Dallas or the LED is disabled
//   we allow UART0, 1 and 2 as they are configurable
//   strapping pins are disabled as they can affect boot behaviour
//   we accept GPIOs that are fixed on BBQKees boards
//
void System::set_valid_system_gpios() {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    valid_system_gpios_.clear(); // reset system list
    used_gpios_.clear();         // reset used list

    // get free gpios based on board/platform type
#if CONFIG_IDF_TARGET_ESP32C3
    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/gpio.html
    // excluded:
    // GPIO2, GPIO8 - GPIO9 = strapping pins
    // GPIO12 - GPIO17 = used for SPI flash and PSRAM
    // GPIO18 - GPIO19 = USB-JTAG
    //
    // notes on what is allowed:
    // GPIO09 = button on BOARD_C3_MINI_V1
    // GPIO20 - GPIO21 = UART0, , no chip connected because native USB
    valid_system_gpios_ = string_range_to_vector("0-21", "2, 8, 12-17, 18-19");

#elif CONFIG_IDF_TARGET_ESP32S2
    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32s2/api-reference/peripherals/gpio.html
    // excluded:
    // GPIO26 - GPIO32 = SPI flash and PSRAM
    // GPIO45 - GPIO46 = strapping pins
    // GPIO39 - GPIO42 = USB-JTAG
    // GPIO22 - GPIO25 = don't exist
    // GPIO19 - GPIO20 = USB
    //
    // notes on what is allowed:
    // GPIO43, GPIO44 = UART0, no chip connected because native USB
    valid_system_gpios_ = string_range_to_vector("0-46", "19, 20, 26-32, 45-46, 39-42, 22-25");

#elif CONFIG_IDF_TARGET_ESP32S3
    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html
    // excluded:
    // GPIO3, GPIO45 - GPIO46 = strapping pins
    // GPIO26 - GPIO32 = SPI flash and PSRAM and not recommended
    // GPIO19 - GPIO20 = USB-JTAG
    // GPIO22 - GPIO25 = don't exist
    //
    // notes on what is allowed:
    // GPIO11 - GPIO19 = ADC analog input only pins
    // GPIO47 - GPIO48 = valid on a Wemos S3
    // GPIO8 = used by Liligo S3 board profile for Rx
    if (ESP.getPsramSize() > 0) {
        // GPIO33 - GPIO37 = Octal flash/PSRAM
        valid_system_gpios_ = string_range_to_vector("0-48", "3, 45-46, 26-32, 33-37, 19-20, 22-25");
    } else {
        valid_system_gpios_ = string_range_to_vector("0-48", "3, 45-46, 26-32, 19-20, 22-25");
    }

#elif CONFIG_IDF_TARGET_ESP32
    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html
    // excluded:
    // GPIO6 - GPIO11, GPIO16 - GPIO17 = used for SPI flash and PSRAM (dio mode only GPIO06-GPIO08, GPIO11)
    // GPIO20, GPIO24, GPIO28 - GPIO31 = don't exist
    // GPIO01, GPIO03 = UART0, normal connected to UART/USB chip
    //
    // notes on known boards:
    // boards have valid gpios depending on pinout and internal used gpios, see: `load_board_profile()`
    //
    // notes on BBQKees boards:
    // *** We block all free GPIOS in load_board_profile() ***
    // GPIO2, GPIO4, GPIO5, GPIO14 = used on BBQKees boards for either LED, Dallas or Rx
    // GPIO12, GPIO13, GPIO35 = BBQKees E32V2_2 internal system pins
    // GPIO33 = BBQKees E32V_2 unused internal NTC system sensor
    // GPIO36 = used on BBQKees boards for supply_voltage (E32V2.2)
    // GPIO39 = used on BBQKees boards for core_voltage (E32V2.2)
    //
    // notes on what is allowed with special functions:
    // GPIO01, GPIO03 = UART0, not always connected to uart/usb chip
    // GPIO12 - GPIO15 = JTAG, normally not used
    // GPIO00, GPIO05, GPIO12, GPIO15 = strapping pins, can be used with care
    // GPIO34, GPIO35, GPIO37 = input only
    // GPIO23 and GPIO18 are used by Ethernet, excluded later by eth config
    // GPIO00, GPIO02, GPIO04, GPIO12 - GPIO15, GPIO25 - GPIO27 = ADC2 (10 ch), used by WiFI-driver
    // GPIO32 - GPIO39 = ADC1 (8 ch), can always be used
    if (ESP.getPsramSize() > 0) {
        // remove SPI0/1 PSRAM pins GPIO16 (CS) and GPIO17 (CLK) from the list
        valid_system_gpios_ = string_range_to_vector("0-39", "6-11, 16, 17, 20, 24, 28-31");
    } else {
        valid_system_gpios_ = string_range_to_vector("0-39", "6-11, 20, 24, 28-31");
    }
#elif CONFIG_IDF_TARGET_ESP32C6
    // https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32c6/api-reference/peripherals/gpio.html
    // 24-30 used for flash, 12-13 USB, 16-17 uart0
    valid_system_gpios_ = string_range_to_vector("0-30", "12-13, 16-17, 24-30");
#elif defined(EMSESP_STANDALONE)
    valid_system_gpios_ = string_range_to_vector("0-39");
#endif
    valid_system_gpios_.shrink_to_fit();
}

// check if a pin is valid ESP32 pin and if not already used, add to the used gpio list
// return false if not allowed or already used
bool System::add_gpio(uint8_t pin, const char * source_name) {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    // check if this is a valid user GPIO
    if (std::find(valid_system_gpios_.begin(), valid_system_gpios_.end(), pin) != valid_system_gpios_.end()) {
        // It's valid now check if it's already in the used list
        auto it = std::find_if(used_gpios_.begin(), used_gpios_.end(), [pin](const GpioUsage & usage) { return usage.pin == pin; });
        if (it != used_gpios_.end()) {
            LOG_WARNING("GPIO %d for %s is already in use by %s", pin, source_name, it->source.c_str());
            return false; // Pin is already used
        }
    } else {
        // not valid
        LOG_WARNING("GPIO %d for %s is not valid", pin, source_name);
        return false;
    }

    LOG_DEBUG("Adding GPIO %d for %s to used gpio list", pin, source_name);
    used_gpios_.push_back({pin, source_name}); // add to used list

    return true;
}

bool System::gpio_used_by(uint8_t pin, const char * source_name) {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    return std::any_of(used_gpios_.begin(), used_gpios_.end(), [&](const GpioUsage & usage) { return usage.pin == pin && usage.source == source_name; });
}

// remove a gpio from both valid and used lists
void System::remove_gpio(uint8_t pin, bool also_system) {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    auto it = std::find_if(used_gpios_.begin(), used_gpios_.end(), [pin](const GpioUsage & usage) { return usage.pin == pin; });
    if (it != used_gpios_.end()) {
        LOG_DEBUG("GPIO %d removed from used gpio list", pin);
        used_gpios_.erase(it);
    }

    if (also_system) {
        auto it_sys = std::find(valid_system_gpios_.begin(), valid_system_gpios_.end(), pin);
        if (it_sys != valid_system_gpios_.end()) {
            LOG_DEBUG("GPIO %d removed from valid gpio list", pin);
            valid_system_gpios_.erase(it_sys);
        }
    }
}

// remove a gpio that has 0 for disable
void System::remove_optional_gpio(uint8_t pin) {
    if (pin) {
        remove_gpio(pin, false);
    }
}

// set unused gpios to default state input high-Z
void System::reset_unused_gpios(int8_t keep) {
#if CONFIG_IDF_TARGET_ESP32
    constexpr uint8_t tx0 = 1; // don't change tx0 pin
#else
    constexpr uint8_t tx0 = 255; // no valid pin, chips have native USB, tx0 not connected to transceiver
#endif
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    for (const auto & pin : valid_system_gpios_) {
        auto it = std::find_if(used_gpios_.begin(), used_gpios_.end(), [pin](const GpioUsage & usage) { return usage.pin == pin; });
        if (it == used_gpios_.end() && pin != tx0 && pin != keep) {
            LOG_DEBUG("reset pin %d", pin);
            pinMode(pin, INPUT);
        }
    }
}

// return a list of GPIO's available for use
std::vector<uint8_t> System::available_gpios() {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    std::vector<uint8_t>                  gpios;
    for (const auto & gpio : valid_system_gpios_) {
        if (std::find_if(used_gpios_.begin(), used_gpios_.end(), [gpio](const GpioUsage & usage) { return usage.pin == gpio; }) == used_gpios_.end()) {
            gpios.push_back(gpio); // didn't find it in used_gpios_, so it's available
        }
    }

    return gpios;
}

// a copy of the GPIO lists, to restore after a rejected change or to show
System::GpioSnapshot System::snapshot_gpios() {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    return {valid_system_gpios_, used_gpios_};
}

void System::restore_gpios(const GpioSnapshot & snapshot) {
    std::lock_guard<std::recursive_mutex> lock(gpio_mutex_);
    valid_system_gpios_ = snapshot.valid;
    used_gpios_         = snapshot.used;
}

// show the contents of a directory in the LittleFS filesystem
void System::listDir([[maybe_unused]] const char * dirname, [[maybe_unused]] uint8_t levels) {
#if defined(EMSESP_DEBUG)
#ifndef EMSESP_STANDALONE

    File root = LittleFS.open(dirname);
    if (!root) {
        LOG_DEBUG("Failed to open directory %s", dirname);
        return;
    }

    if (!root.isDirectory()) {
        LOG_DEBUG("%s is not a directory", dirname);
        return;
    }

    LOG_DEBUG("(directory) %s", dirname);

    File file = root.openNextFile();
    while (file) {
        if (file.isDirectory()) {
            std::string line = std::string(file.name()) + "/";
            if (levels) {
                // prefix a / to the name to make it a full path
                listDir(("/" + String(file.name())).c_str(), levels - 1);
            }
        } else {
            std::string line = "  (file) " + std::string(file.name()) + " (" + std::to_string(file.size()) + " bytes)";
            LOG_DEBUG("%s", line.c_str());
        }

        file = root.openNextFile();
    }
#endif
#endif
}

} // namespace emsesp
