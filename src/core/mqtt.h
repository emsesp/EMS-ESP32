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

#ifndef EMSESP_MQTT_H_
#define EMSESP_MQTT_H_

#include <espMqttClient.h>

#include "helpers.h"
#include "system.h"
#include "emsesp_console.h"
#include "command.h"
#include "emsdevicevalue.h"
#include <esp32-psram.h>

#include <atomic>
#include <mutex>

using uuid::console::Shell;

namespace emsesp {

class Mqtt {
  public:
    enum discoveryType : uint8_t { HOMEASSISTANT = 0, DOMOTICZ, DOMOTICZ_LATEST };

    // SINGLE_SHORT (1) and MULTI_SHORT (2) are the latest. Default is SINGLE_SHORT.
    // SINGLE_LONG (0) is v3.4 only
    // SINGLE_OLD (3) and MULTI_OLD (4) are for backwards compatibility with the older v3.6 style. https://github.com/emsesp/EMS-ESP32/issues/1714
    enum entityFormat : uint8_t { SINGLE_LONG = 0, SINGLE_SHORT, MULTI_SHORT, SINGLE_OLD, MULTI_OLD };

    void loop();
    void start();

    static void load_settings();

    bool get_publish_onchange(uint8_t device_type);

    enum Operation : uint8_t { PUBLISH, SUBSCRIBE, UNSUBSCRIBE };
    enum NestedFormat : uint8_t { NESTED = 1, SINGLE };
    // what commands received over MQTT may do, the mqtt_commands setting
    enum Commands : uint8_t { COMMANDS_OFF, COMMANDS_VALUES, COMMANDS_ALL };

    static constexpr uint8_t  MQTT_TOPIC_MAX_SIZE     = 128; // fixed, not a user setting anymore
    static constexpr uint16_t MQTT_QUEUE_MAX_SIZE     = 300;
    static constexpr uint32_t MQTT_DISCONNECT_TIMEOUT = 1000;      // max ms to flush a graceful disconnect on non-PSRAM boards
    static constexpr uint32_t MQTT_MIN_FREE_HEAP      = 60 * 1024; // don't queue any MQTT message below this much free heap+PSRAM (in bytes) - 60 KB

    static void on_connect();
    static void on_disconnect(espMqttClientTypes::DisconnectReason reason);
    static void on_message(const char * topic, const uint8_t * payload, size_t len, const bool retain = false);
    static bool own_echo(const char * topic, const char * payload, size_t len); // from any task, consumes the match
    static void note_own_publish(const char * topic, const char * payload, size_t len);
    static void subscribe(const uint8_t device_type, const std::string & topic);
    static void resubscribe();

    static bool queue_publish(const std::string & topic, const std::string & payload);
    static bool queue_publish(const char * topic, const char * payload);
    static bool queue_publish(const char * topic, const JsonObjectConst payload, const bool retain);
    static bool queue_publish(const std::string & topic, const JsonObjectConst payload);
    static bool queue_publish(const char * topic, const JsonObjectConst payload);
    static bool queue_publish(const char * topic, const std::string & payload);

    static bool queue_publish_retain(const std::string & topic, const JsonObjectConst payload);
    static bool queue_publish_retain(const char * topic, const std::string & payload);
    static bool queue_publish_retain(const char * topic, const JsonObjectConst payload);
    static bool queue_publish_retain(const char * topic, const char * payload);

    static bool queue_ha(const char * topic, const JsonObjectConst payload);
    static bool queue_remove_topic(const char * topic);

    static bool publish_ha_sensor_config_dv(DeviceValue & dv,
                                            const char *  model,
                                            const char *  brand,
                                            const char *  version,
                                            const bool    remove,
                                            const bool    create_device_config = false,
                                            const char *  status_topic         = nullptr,
                                            const bool    is_heatpump          = false);

    static bool publish_ha_sensor_config(uint8_t               type,
                                         int8_t                tag,
                                         const char * const    fullname,
                                         const char * const    en_name,
                                         const uint8_t         device_type,
                                         const char * const    entity,
                                         const uint8_t         uom,
                                         const bool            remove,
                                         const bool            has_cmd,
                                         const char * const ** options,
                                         uint8_t               options_size,
                                         const int16_t         dv_set_min,
                                         const uint32_t        dv_set_max,
                                         const int8_t          num_op,
                                         const char * const    model                = nullptr,
                                         const char * const    brand                = nullptr,
                                         const char * const    version              = nullptr,
                                         const bool            create_device_config = false,
                                         const char * const    status_topic         = nullptr,
                                         const bool            is_heatpump          = false);

    static bool publish_system_ha_sensor_config(uint8_t type, const char * name, const char * entity, const uint8_t uom);
    static bool publish_ha_climate_config(const DeviceValue &   dv,
                                          const bool            has_roomtemp,
                                          const char * const ** mode_options,
                                          const bool            remove       = false,
                                          const char *          icon         = nullptr,
                                          const char *          status_topic = nullptr);
    static bool publish_ha_device_status_config(const uint8_t device_type, const uint8_t device_id, const char * name);

    static std::string ha_climate_mode_template(const char * mode, const char * undefined_cond, const char * const ** mode_options);
    static std::string device_status_topic(const uint8_t device_type, const uint8_t device_id);

    static void show_mqtt(uuid::console::Shell & shell);

    static void ha_status();

    // Home Assistant MQTT Update entity (notify-only): discovery config + retained state on "firmware"
    static bool publish_ha_firmware_update_config();
    static void publish_firmware_update();

#if defined(EMSESP_TEST)
    void incoming(const char * topic, const char * payload = ""); // for testing only
#endif

    static bool connected() {
        MqttClient * c = mqttClient_; // read once, the main loop clears it while the client is replaced
        return c ? c->connected() : false;
    }

    static bool session_open() { // on_connect() ran and on_disconnect() not yet
        return connected_;
    }
    static void forget_client() { // before the client is replaced, Mqtt::start() sets the new one
        mqttClient_ = nullptr;
    }

    static void disconnect();

    static bool enabled() {
        return mqtt_enabled_;
    }

    static void enabled(bool mqtt_enabled) {
        mqtt_enabled_ = mqtt_enabled;
    }

    static const std::string & base() {
        return mqtt_base_;
    }

    static const std::string & basename() {
        return mqtt_basename_;
    }

    // create basename from the mqtt base
    // and replacing all / with underscores, in case it's a path
    static void basename(const std::string & base) {
        mqtt_basename_ = base;
        std::replace(mqtt_basename_.begin(), mqtt_basename_.end(), '/', '_');
    }

    // returns the discovery MQTT topic prefix and adds a /
    static std::string discovery_prefix() {
        if (discovery_prefix_.empty()) {
            return std::string{};
        }

        return discovery_prefix_ + "/";
    }

    static uint32_t publish_count() {
        return mqtt_message_id_;
    }

    static uint32_t publish_fails() {
        return mqtt_publish_fails_;
    }

    static uint32_t publish_queued() {
        return queuecount_;
    }

    static uint16_t connect_count() {
        return connectcount_;
    }

    static void reset_mqtt();
    static void schedule_reset() {
        reset_pending_ = true;
    }

    static bool is_nested() {
        return nested_format_ == NestedFormat::NESTED;
    }

    static uint8_t entity_format() {
        return entity_format_;
    }

    static void entity_format(uint8_t n) {
        entity_format_ = n;
    }

    static uint8_t discovery_type() {
        return discovery_type_;
    }

    static void nested_format(uint8_t nested_format) {
        nested_format_ = nested_format;
    }

    static bool publish_single() {
        return mqtt_enabled_ && publish_single_;
    }

    static bool publish_single2cmd() {
        return publish_single2cmd_;
    }

    static bool ha_enabled() {
        return mqtt_enabled_ && ha_enabled_;
    }

    static void ha_enabled(bool ha_enabled) {
        ha_enabled_ = ha_enabled;
    }

    static void mqtt_commands(uint8_t mqtt_commands) {
        mqtt_commands_ = mqtt_commands;
    }

    // a copy, the response is written from the web, MQTT and main tasks
    static std::string get_response() {
        std::lock_guard<std::mutex> lock(response_mutex_);
        return lastresponse_;
    }

    static void clear_response() {
        std::lock_guard<std::mutex> lock(response_mutex_);
        lastresponse_.clear();
    }

    static std::string tag_to_topic(uint8_t device_type, int8_t tag);

    static void add_ha_classes(JsonObject    doc,
                               const uint8_t device_type,
                               const uint8_t type,
                               const uint8_t uom,
                               const char *  entity       = nullptr,
                               bool          display_only = false,
                               bool          is_heatpump  = false);
    static void add_ha_dev_section(JsonObject   doc,
                                   const char * name         = nullptr,
                                   const bool   create_model = false,
                                   const char * model        = nullptr,
                                   const char * brand        = nullptr,
                                   const char * version      = nullptr);
    static void add_ha_avty_section(JsonObject doc, const char * status_topic = nullptr);
    static void add_ha_climate_action(JsonObject doc);
    static void add_ha_bool(JsonObject doc);
    static void add_value_bool(JsonObject doc, const char * name, bool value);

  private:
    static uuid::log::Logger logger_;

    static MqttClient * mqttClient_;
    static uint32_t     mqtt_message_id_;

    static bool queue_message(const uint8_t operation, const std::string & topic, const std::string & payload, const bool retain);
    static bool queue_publish_message(const std::string & topic, const std::string & payload, const bool retain);
    static void queue_subscribe_message(const std::string & topic);
    static void queue_unsubscribe_message(const std::string & topic);

    // function handlers for MQTT subscriptions
    struct MQTTSubFunction {
        uint8_t           device_type_; // which device type, from DeviceType::
        const stringPSRAM topic_;       // short topic name

        MQTTSubFunction(uint8_t device_type, const std::string & topic)
            : device_type_(device_type)
            , topic_(topic.c_str()) {
        }
    };

    static std::vector<MQTTSubFunction, AllocatorPSRAM<MQTTSubFunction>> mqtt_subfunctions_; // list of mqtt subscribe callbacks for all devices

    uint32_t last_publish_boiler_     = 0;
    uint32_t last_publish_thermostat_ = 0;
    uint32_t last_publish_solar_      = 0;
    uint32_t last_publish_mixer_      = 0;
    uint32_t last_publish_water_      = 0;
    uint32_t last_publish_other_      = 0;
    uint32_t last_publish_sensor_     = 0;
    uint32_t last_publish_heartbeat_  = 0;
    // uint32_t last_publish_queue_      = 0;

    static bool     connected_;
    static bool     initialized_;
    static uint32_t mqtt_publish_fails_;
    static uint16_t queuecount_;
    static uint16_t connectcount_;

    static std::atomic<bool> reset_pending_;
    static std::string       lastresponse_;
    static std::mutex        response_mutex_;

    // settings, copied over
    static std::string mqtt_base_;
    static std::string mqtt_basename_; // base name for MQTT topics with / replaced with _
    static uint8_t     mqtt_qos_;
    static bool        mqtt_retain_;
    static uint32_t    publish_time_boiler_;
    static uint32_t    publish_time_thermostat_;
    static uint32_t    publish_time_solar_;
    static uint32_t    publish_time_mixer_;
    static uint32_t    publish_time_water_;
    static uint32_t    publish_time_other_;
    static uint32_t    publish_time_sensor_;
    static uint32_t    publish_time_heartbeat_;
    static bool        mqtt_enabled_;
    static bool        ha_enabled_;
    static uint8_t     nested_format_;
    static uint8_t     entity_format_;
    static std::string discovery_prefix_;
    static uint8_t     discovery_type_;
    static uint8_t     ha_number_mode_;
    static bool        publish_single_;
    static bool        publish_single2cmd_;

    static constexpr uint16_t OWN_PUBLISHES       = MQTT_QUEUE_MAX_SIZE; // publishes not yet echoed back, see own_echo()
    static constexpr uint32_t OWN_PUBLISH_TIMEOUT = 5000;                // ms
    struct OwnPublish {
        uint32_t hash;
        uint32_t time;
    };
    static std::vector<OwnPublish, AllocatorPSRAM<OwnPublish>> own_publishes_; // allocated only while publish_single2cmd_ is on
    static uint16_t                                            own_publish_pos_;
    static std::mutex                                          own_publishes_mutex_; // published from the main and web tasks, checked on the MQTT task
    static bool                                                send_response_;
    static uint8_t                                             mqtt_commands_;
};

} // namespace emsesp

#endif
