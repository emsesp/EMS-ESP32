#ifndef MqttSettingsService_h
#define MqttSettingsService_h

#include "StatefulService.h"
#include "HttpEndpoint.h"
#include "FSPersistence.h"
#include "JsonUtils.h"

#include <espMqttClient.h>
#include <esp32-psram.h>
#include <deque>
#include <mutex>
#include <string>

#include <uuid/common.h>
#include "../core/mqtt_pieces.h"
#include <default_settings.h>

#define MQTT_RECONNECTION_DELAY 2000 // 2 seconds

#define MQTT_SETTINGS_FILE "/config/mqttSettings.json"
#define MQTT_SETTINGS_SERVICE_PATH "/rest/mqttSettings"

#ifndef FACTORY_MQTT_ENABLED
#define FACTORY_MQTT_ENABLED false
#endif

#ifndef FACTORY_MQTT_HOST
#define FACTORY_MQTT_HOST "" // is blank
#endif

#ifndef FACTORY_MQTT_PORT
#define FACTORY_MQTT_PORT 1883
#endif

#ifndef FACTORY_MQTT_BASE
#define FACTORY_MQTT_BASE "ems-esp"
#endif

#ifndef FACTORY_MQTT_USERNAME
#define FACTORY_MQTT_USERNAME ""
#endif

#ifndef FACTORY_MQTT_PASSWORD
#define FACTORY_MQTT_PASSWORD ""
#endif

#ifndef FACTORY_MQTT_KEEP_ALIVE
#define FACTORY_MQTT_KEEP_ALIVE 60
#endif

#ifndef FACTORY_MQTT_CLEAN_SESSION
#define FACTORY_MQTT_CLEAN_SESSION false
#endif

#ifndef FACTORY_MQTT_MAX_TOPIC_LENGTH
#define FACTORY_MQTT_MAX_TOPIC_LENGTH 128
#endif

#ifndef EMSESP_MQTT_RUNNING_CORE
#define EMSESP_MQTT_RUNNING_CORE 1
#endif

#ifdef EMSESP_MQTT_STACKSIZE
#undef EMC_TASK_STACK_SIZE
#define EMC_TASK_STACK_SIZE EMSESP_MQTT_STACKSIZE
#endif

// MQTT task stack when TLS verifies the broker against a CA. BearSSL needs ~6 KB to verify an EC (P-384, P-521) chain
#ifndef EMSESP_MQTT_STACKSIZE_CA
#define EMSESP_MQTT_STACKSIZE_CA 8192
#endif

#ifndef EMSESP_MQTT_PRIORITY
#define EMSESP_MQTT_PRIORITY 1
#endif

class MqttSettings {
  public:
    bool     enabled   = FACTORY_MQTT_ENABLED;
    String   host      = FACTORY_MQTT_HOST;
    uint16_t port      = FACTORY_MQTT_PORT;
    String   rootCA    = "";
    bool     enableTLS = false;
    String   username  = FACTORY_MQTT_USERNAME;
    String   password  = FACTORY_MQTT_PASSWORD;
    String   clientId;
    uint16_t keepAlive    = FACTORY_MQTT_KEEP_ALIVE;
    bool     cleanSession = FACTORY_MQTT_CLEAN_SESSION;

    // EMS-ESP specific
    String   base                    = FACTORY_MQTT_BASE;
    uint16_t publish_time_boiler     = EMSESP_DEFAULT_PUBLISH_TIME;
    uint16_t publish_time_thermostat = EMSESP_DEFAULT_PUBLISH_TIME;
    uint16_t publish_time_solar      = EMSESP_DEFAULT_PUBLISH_TIME;
    uint16_t publish_time_mixer      = EMSESP_DEFAULT_PUBLISH_TIME;
    uint16_t publish_time_water      = EMSESP_DEFAULT_PUBLISH_TIME;
    uint16_t publish_time_other      = EMSESP_DEFAULT_PUBLISH_TIME_OTHER;
    uint16_t publish_time_sensor     = EMSESP_DEFAULT_PUBLISH_TIME;
    uint16_t publish_time_heartbeat  = EMSESP_DEFAULT_PUBLISH_HEARTBEAT;
    uint8_t  mqtt_qos                = EMSESP_DEFAULT_MQTT_QOS;
    bool     mqtt_retain             = EMSESP_DEFAULT_MQTT_RETAIN;
    bool     ha_enabled              = EMSESP_DEFAULT_HA_ENABLED;
    uint8_t  nested_format           = EMSESP_DEFAULT_NESTED_FORMAT;
    String   discovery_prefix        = EMSESP_DEFAULT_DISCOVERY_PREFIX;
    uint8_t  discovery_type          = EMSESP_DEFAULT_DISCOVERY_TYPE;
    uint8_t  ha_number_mode          = EMSESP_DEFAULT_HA_NUMBER_MODE;
    bool     publish_single          = EMSESP_DEFAULT_PUBLISH_SINGLE;
    bool     publish_single2cmd      = EMSESP_DEFAULT_PUBLISH_SINGLE2CMD;
    bool     send_response           = EMSESP_DEFAULT_SEND_RESPONSE;
    uint8_t  entity_format           = EMSESP_DEFAULT_ENTITY_FORMAT;
    uint8_t  mqtt_commands           = EMSESP_DEFAULT_MQTT_COMMANDS; // Mqtt::Commands

    static uint8_t           commands(JsonObject root);
    static void              read(MqttSettings & settings, JsonObject root);
    static StateUpdateResult update(JsonObject root, MqttSettings & settings);

    static void readForWeb(MqttSettings & settings, JsonObject root) {
        read(settings, root);
        root["password"] = "";
    }

    static StateUpdateResult updateFromWeb(JsonObject root, MqttSettings & settings) {
        const bool same = String(root["host"] | "") == settings.host && String(root["username"] | "") == settings.username;
        JsonUtils::keepPassword(root, settings.password, same);
        return update(root, settings);
    }
};

class MqttSettingsService : public StatefulService<MqttSettings> {
  public:
    MqttSettingsService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);
    ~MqttSettingsService();

    void                                 begin();
    bool                                 startClient();
    void                                 loop();
    bool                                 isEnabled();
    bool                                 isConnected();
    const char *                         getClientId();
    espMqttClientTypes::DisconnectReason getDisconnectReason();
    MqttClient *                         getMqttClient();

    // uptime in seconds of the current connection and of the last lost connection, 0 if none
    uint32_t                             getConnectedAt();
    uint32_t                             getLastDisconnectAt();
    espMqttClientTypes::DisconnectReason getLastDisconnectReason();

  protected:
    void onConfigUpdated();

  private:
    HttpEndpoint<MqttSettings>  _httpEndpoint;
    FSPersistence<MqttSettings> _fsPersistence;

    // variable to help manage connection
    volatile bool          _reconfigureMqtt;
    volatile bool          _restartClient;      // settings changed, startClient() and Mqtt::start() run in loop()
    bool                   _stopping   = false; // the old client is being stopped before it is replaced
    uint32_t               _stoppingAt = 0;
    volatile unsigned long _disconnectedAt;

    // connection status
    volatile espMqttClientTypes::DisconnectReason _disconnectReason;
    volatile uint32_t                             _connectedAt;
    volatile uint32_t                             _lastDisconnectAt;
    volatile espMqttClientTypes::DisconnectReason _lastDisconnectReason;

    // the MQTT client instance
    MqttClient * _mqttClient;

    // on boards with PSRAM the client calls back from its own task: the events wait here for loop(),
    // because Mqtt and the commands it runs share their lists with the main loop
    enum class EventKind : uint8_t { CONNECT, DISCONNECT, MESSAGE };
    struct Event {
        EventKind                            kind;
        espMqttClientTypes::DisconnectReason reason;
        bool                                 retain;
        stringPSRAM                          topic; // up to 200 can wait, keep them out of internal RAM
        std::string                          payload;
    };
    static constexpr size_t MAX_QUEUED_MESSAGES = 50;
    static constexpr size_t MAX_QUEUED_RETAINED = 200;  // topic only, see onMqttMessage()
    static constexpr size_t MAX_MESSAGE_SIZE    = 4096; // a longer command is dropped
    emsesp::MqttPieces      _pieces{MAX_MESSAGE_SIZE};
    size_t                  _tooBigMessages = 0;
    std::mutex              _eventsMutex;
    std::deque<Event>       _events;
    size_t                  _queuedMessages  = 0;
    size_t                  _droppedMessages = 0;
    void                    processEvents();

    void onMqttConnect(bool sessionPresent);
    void onMqttDisconnect(espMqttClientTypes::DisconnectReason reason);
    void
    onMqttMessage(const espMqttClientTypes::MessageProperties & properties, const char * topic, const uint8_t * payload, size_t len, size_t index, size_t total);

    bool configureMqtt();
};

#endif
