#include "MqttSettingsService.h"

#include <emsesp.h>

#include "../core/mqtt_tls.h"
#include "../core/emsesp_http_client.h"

MqttSettingsService::MqttSettingsService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager)
    : _httpEndpoint(MqttSettings::readForWeb, MqttSettings::updateFromWeb, this, server, MQTT_SETTINGS_SERVICE_PATH, securityManager)
    , _fsPersistence(MqttSettings::read, MqttSettings::update, this, fs, MQTT_SETTINGS_FILE)
    , _reconfigureMqtt(false)
    , _restartClient(false)
    , _disconnectedAt(0)
    , _disconnectReason(espMqttClientTypes::DisconnectReason::USER_OK)
    , _connectedAt(0)
    , _lastDisconnectAt(0)
    , _lastDisconnectReason(espMqttClientTypes::DisconnectReason::USER_OK)
    , _mqttClient(nullptr) {
    addUpdateHandler([this] { onConfigUpdated(); });

    // letting MQTT do more
    _httpEndpoint.requirePassword([](JsonObject json, MqttSettings & current) { return MqttSettings::commands(json) > current.mqtt_commands; });
}

uint8_t MqttSettings::commands(JsonObject root) {
    const uint8_t commands = root["mqtt_commands"] | EMSESP_DEFAULT_MQTT_COMMANDS;
    return commands <= emsesp::Mqtt::Commands::COMMANDS_ALL ? commands : EMSESP_DEFAULT_MQTT_COMMANDS;
}

static String generateClientId() {
#ifdef EMSESP_STANDALONE
    return "ems-esp";
#else
    return "esp32-" + String(static_cast<uint32_t>(ESP.getEfuseMac()), HEX);
#endif
}

MqttSettingsService::~MqttSettingsService() {
    delete _mqttClient;
    _mqttClient = nullptr;
}

void MqttSettingsService::begin() {
    _fsPersistence.readFromFS();
    startClient();
    _reconfigureMqtt = true;
}

// false while the old client is still stopping, loop() calls again
bool MqttSettingsService::startClient() {
    static bool     isSecure  = false;
    static uint32_t stackSize = EMC_TASK_STACK_SIZE;
    // only verifying a CA chain needs the larger stack, a fingerprint, insecure TLS and plain MQTT fit in the default
    const uint32_t wantStack = (_state.enableTLS && MqttTls::check(_state.rootCA.c_str()) == MqttTls::Check::CA) ? EMSESP_MQTT_STACKSIZE_CA : EMC_TASK_STACK_SIZE;
    if (_mqttClient) {
        // do we need to change the client?
        if (!_stopping && isSecure == _state.enableTLS && stackSize == wantStack) {
            return true;
        }

        // the client's own task may be in a blocking connect or in a callback holding our locks, it must stop before it is deleted.
        // It is done once it is disconnected and onMqttDisconnect() has set _disconnectedAt, its last write
        if (!_stopping && !_mqttClient->disconnected()) {
            _stopping       = true;
            _stoppingAt     = millis();
            _disconnectedAt = 0;
        }
        if (_stopping) {
            // one step per call, a blocking connect in the client's task can take seconds
            _mqttClient->disconnect(true); // again each time, a connect that returns overwrites the state
            if (emsesp::EMSESP::system_.PSram() == 0) {
                _mqttClient->loop();
            }
            if (!_mqttClient->disconnected() || !_disconnectedAt) {
                if (millis() - _stoppingAt > 30000) {
                    emsesp::EMSESP::logger().warning("MQTT: old client still stopping");
                    _stoppingAt = millis();
                }
                return false;
            }
            _stopping = false;
        }
        // clear the pointers first, the web task reads them for the status pages
        MqttClient * old = _mqttClient;
        _mqttClient      = nullptr;
        emsesp::Mqtt::forget_client();
        {
            // the old client's events mean nothing for the new one (a late CONNECT would skip its subscriptions),
            // and its task may still be in a callback that takes this lock, it must not be deleted there
            std::lock_guard<std::mutex> lock(_eventsMutex);
            _events.clear();
            _queuedMessages = 0;
            delete old;
        }
        _connectedAt = 0;
        // whatever events were lost, Mqtt must start the next session afresh
        if (emsesp::Mqtt::session_open()) {
            emsesp::Mqtt::on_disconnect(espMqttClientTypes::DisconnectReason::USER_OK);
        }
    }

    stackSize = wantStack;

    if (_state.enableTLS) {
        isSecure = true;
        if (emsesp::EMSESP::system_.PSram() == 0) {
            _mqttClient = new espMqttClientSecure(espMqttClientTypes::UseInternalTask::NO);
        } else {
            _mqttClient = new espMqttClientSecure(EMSESP_MQTT_PRIORITY, EMSESP_MQTT_RUNNING_CORE, wantStack);
        }

        static_cast<espMqttClientSecure *>(_mqttClient)->onConnect([this](bool sessionPresent) { onMqttConnect(sessionPresent); });
        static_cast<espMqttClientSecure *>(_mqttClient)->onDisconnect([this](espMqttClientTypes::DisconnectReason reason) { onMqttDisconnect(reason); });
        static_cast<espMqttClientSecure *>(_mqttClient)
            ->onMessage(
                [this](const espMqttClientTypes::MessageProperties & properties, const char * topic, const uint8_t * payload, size_t len, size_t index, size_t total) {
                    onMqttMessage(properties, topic, payload, len, index, total);
                });
        return true;
    }

    isSecure = false;
    if (emsesp::EMSESP::system_.PSram() == 0) {
        _mqttClient = new espMqttClient(espMqttClientTypes::UseInternalTask::NO);
    } else {
        _mqttClient = new espMqttClient(EMSESP_MQTT_PRIORITY, EMSESP_MQTT_RUNNING_CORE);
    }

    static_cast<espMqttClient *>(_mqttClient)->onConnect([this](bool sessionPresent) { onMqttConnect(sessionPresent); });
    static_cast<espMqttClient *>(_mqttClient)->onDisconnect([this](espMqttClientTypes::DisconnectReason reason) { onMqttDisconnect(reason); });
    static_cast<espMqttClient *>(_mqttClient)
        ->onMessage(
            [this](const espMqttClientTypes::MessageProperties & properties, const char * topic, const uint8_t * payload, size_t len, size_t index, size_t total) {
                onMqttMessage(properties, topic, payload, len, index, total);
            });
    return true;
}

void MqttSettingsService::loop() {
    if (_restartClient) {
        if (!startClient()) {
            return; // the old client is still stopping
        }
        _restartClient   = false;
        _reconfigureMqtt = true;
        emsesp::EMSESP::mqtt_.start(); // reload EMS-ESP MQTT settings
    }

    if (_state.enabled && _mqttClient && _mqttClient->connected() && !emsesp::EMSESP::network_.network_connected()) {
        // emsesp::EMSESP::logger().info("Network connection dropped, stopping MQTT client");
        _mqttClient->disconnect(true);
    }

    if (_reconfigureMqtt || (_disconnectedAt && static_cast<uint32_t>(uuid::get_uptime() - _disconnectedAt) >= MQTT_RECONNECTION_DELAY)) {
        // configure MQTT client
        if (_reconfigureMqtt && _state.enabled) {
            emsesp::EMSESP::logger().info("Starting MQTT service");
            if (_state.enableTLS && MqttTls::check(_state.rootCA.c_str()) == MqttTls::Check::NONE) {
                emsesp::EMSESP::logger().warning("MQTT over TLS doesn't check the broker's certificate");
            }
        }

        _disconnectedAt  = configureMqtt() ? 0 : uuid::get_uptime();
        _reconfigureMqtt = false;
    }

    if (emsesp::EMSESP::system_.PSram() == 0) {
        _mqttClient->loop();
    }

    processEvents();
}

void MqttSettingsService::processEvents() {
    std::deque<Event> events;
    size_t            dropped;
    size_t            too_big;
    {
        std::lock_guard<std::mutex> lock(_eventsMutex);
        events.swap(_events);
        _queuedMessages  = 0;
        dropped          = _droppedMessages;
        _droppedMessages = 0;
        too_big          = _tooBigMessages;
        _tooBigMessages  = 0;
    }

    if (dropped) {
        emsesp::EMSESP::logger().warning("MQTT: %u incoming messages dropped, too many at once", (unsigned)dropped);
    }
    if (too_big) {
        emsesp::EMSESP::logger().warning("MQTT: %u incoming messages over %u bytes dropped", (unsigned)too_big, (unsigned)MAX_MESSAGE_SIZE);
    }

    for (const auto & e : events) {
        switch (e.kind) {
        case EventKind::CONNECT:
            emsesp::EMSESP::mqtt_.on_connect();
            break;
        case EventKind::DISCONNECT:
            emsesp::EMSESP::mqtt_.on_disconnect(e.reason);
            break;
        case EventKind::MESSAGE:
            emsesp::EMSESP::mqtt_.on_message(e.topic.c_str(), reinterpret_cast<const uint8_t *>(e.payload.data()), e.payload.size(), e.retain);
            break;
        }
    }
}

bool MqttSettingsService::isEnabled() {
    return _state.enabled;
}

bool MqttSettingsService::isConnected() {
    return _mqttClient ? _mqttClient->connected() : false;
}

const char * MqttSettingsService::getClientId() {
    return _mqttClient ? _mqttClient->getClientId() : "";
}

void MqttSettingsService::onMqttMessage(const espMqttClientTypes::MessageProperties & properties,
                                        const char *                                  topic,
                                        const uint8_t *                               payload,
                                        size_t                                        len,
                                        size_t                                        index,
                                        size_t                                        total) {
    const char * data = reinterpret_cast<const char *>(payload);
    std::string  whole;
    // the client hands over a payload larger than its buffer in pieces, each must not run as a message of its own
    if (total > len && properties.retain && index) {
        return; // the first piece is all a retained message needs
    }
    if (total > len && !properties.retain) {
        switch (_pieces.add(data, len, index, total)) {
        case emsesp::MqttPieces::Result::MORE:
            return;
        case emsesp::MqttPieces::Result::TOO_BIG: {
            std::lock_guard<std::mutex> lock(_eventsMutex);
            _tooBigMessages++;
            return;
        }
        case emsesp::MqttPieces::Result::DONE:
            whole = _pieces.take();
            data  = whole.data();
            len   = whole.size();
            break;
        }
    }
    if (emsesp::Mqtt::own_echo(topic, data, len)) {
        return; // our own echoes must not fill the queue
    }
    std::lock_guard<std::mutex> lock(_eventsMutex);
    // the broker sends all retained messages after a reconnect: they're never run, only an empty one matters for the discovery
    // cleanup, so they keep one byte and don't take the place of commands
    if (properties.retain) {
        if (_events.size() >= MAX_QUEUED_RETAINED) {
            _droppedMessages++;
            return;
        }
        _events.push_back({EventKind::MESSAGE, espMqttClientTypes::DisconnectReason::USER_OK, true, topic, std::string(data, len ? 1 : 0)});
        return;
    }
    if (_queuedMessages >= MAX_QUEUED_MESSAGES) {
        _droppedMessages++;
        return;
    }
    _queuedMessages++;
    _events.push_back({EventKind::MESSAGE, espMqttClientTypes::DisconnectReason::USER_OK, false, topic, whole.empty() ? std::string(data, len) : std::move(whole)});
}

espMqttClientTypes::DisconnectReason MqttSettingsService::getDisconnectReason() {
    return _disconnectReason;
}

uint32_t MqttSettingsService::getConnectedAt() {
    return _connectedAt;
}

uint32_t MqttSettingsService::getLastDisconnectAt() {
    return _lastDisconnectAt;
}

espMqttClientTypes::DisconnectReason MqttSettingsService::getLastDisconnectReason() {
    return _lastDisconnectReason;
}

MqttClient * MqttSettingsService::getMqttClient() {
    return _mqttClient;
}

void MqttSettingsService::onMqttConnect(bool sessionPresent) {
    (void)sessionPresent;
    {
        std::lock_guard<std::mutex> lock(_eventsMutex);
        _events.push_back({EventKind::CONNECT, espMqttClientTypes::DisconnectReason::USER_OK, false, {}, {}});
    }
    _disconnectReason = espMqttClientTypes::DisconnectReason::USER_OK;
    _connectedAt      = uuid::get_uptime_sec() | 1; // never 0
}

void MqttSettingsService::onMqttDisconnect(espMqttClientTypes::DisconnectReason reason) {
    // failed reconnect attempts also end up here, only a lost connection counts as a disconnect
    if (_connectedAt) {
        _lastDisconnectAt     = uuid::get_uptime_sec() | 1;
        _lastDisconnectReason = reason;
        _connectedAt          = 0;
    }

    if (reason != _disconnectReason) {
        {
            std::lock_guard<std::mutex> lock(_eventsMutex);
            _events.push_back({EventKind::DISCONNECT, reason, false, {}, {}});
        }
        _disconnectReason = reason;
    }

    if (!_disconnectedAt) {
        _disconnectedAt = uuid::get_uptime();
    }
}

// runs on the web server task, so the client is replaced in loop(), where Mqtt uses it
void MqttSettingsService::onConfigUpdated() {
    _restartClient = true;
}

bool MqttSettingsService::configureMqtt() {
    // disconnect if already connected
    if (_mqttClient->connected()) {
#if defined(EMSESP_DEBUG)
        emsesp::EMSESP::logger().debug("Disconnecting to configure");
#endif
        _mqttClient->disconnect(true);
        if (!_state.enabled) {
            emsesp::EMSESP::logger().info("Stopping MQTT client");
        }
    }

    // only connect if WiFi is connected and MQTT is enabled
    if (_state.enabled && emsesp::EMSESP::network_.network_connected() && !_state.host.isEmpty()) {
        // create the Last Will Testament topic (LWT) with the base prefixed. It has to be static because the client destroys the reference
        static char will_topic[FACTORY_MQTT_MAX_TOPIC_LENGTH];
        if (_state.base.isEmpty()) {
            snprintf(will_topic, sizeof(will_topic), "status");
        } else {
            snprintf(will_topic, sizeof(will_topic), "%s/status", _state.base.c_str());
        }

        _reconfigureMqtt = false;
        if (_state.enableTLS) {
            const MqttTls::Check check = MqttTls::check(_state.rootCA.c_str());
            if (check == MqttTls::Check::NONE) {
#if defined(EMSESP_DEBUG)
                emsesp::EMSESP::logger().debug("Start insecure MQTT %s:%u", _state.host.c_str(), _state.port);
#endif
                static_cast<espMqttClientSecure *>(_mqttClient)->setInsecure();
            } else if (check == MqttTls::Check::FINGERPRINT) {
#if defined(EMSESP_DEBUG)
                emsesp::EMSESP::logger().debug("Start secure MQTT with certificate fingerprint %s:%u", _state.host.c_str(), _state.port);
#endif
                static_cast<espMqttClientSecure *>(_mqttClient)->setFingerprint(_state.rootCA.c_str());
            } else {
#if defined(EMSESP_DEBUG)
                emsesp::EMSESP::logger().debug("Start secure MQTT with rootCA %s:%u", _state.host.c_str(), _state.port);
#endif
                String certificate = "-----BEGIN CERTIFICATE-----\n" + _state.rootCA + "\n-----END CERTIFICATE-----\n";
                static_cast<espMqttClientSecure *>(_mqttClient)->setCACert(certificate.c_str());
            }

            static_cast<espMqttClientSecure *>(_mqttClient)->setServer(_state.host.c_str(), _state.port);
            if (_state.username.length() > 0) {
                static_cast<espMqttClientSecure *>(_mqttClient)
                    ->setCredentials(_state.username.c_str(), _state.password.length() > 0 ? _state.password.c_str() : nullptr);
            }

            static_cast<espMqttClientSecure *>(_mqttClient)->setClientId(_state.clientId.c_str());
            static_cast<espMqttClientSecure *>(_mqttClient)->setKeepAlive(_state.keepAlive);
            static_cast<espMqttClientSecure *>(_mqttClient)->setCleanSession(_state.cleanSession);
            static_cast<espMqttClientSecure *>(_mqttClient)->setWill(will_topic, 1, true, "offline"); // QOS 1, retain
            return (_mqttClient->connect());
        }

        static_cast<espMqttClient *>(_mqttClient)->setServer(_state.host.c_str(), _state.port);
        if (_state.username.length() > 0) {
            static_cast<espMqttClient *>(_mqttClient)->setCredentials(_state.username.c_str(), _state.password.length() > 0 ? _state.password.c_str() : nullptr);
        }

        static_cast<espMqttClient *>(_mqttClient)->setClientId(_state.clientId.c_str());
        static_cast<espMqttClient *>(_mqttClient)->setKeepAlive(_state.keepAlive);
        static_cast<espMqttClient *>(_mqttClient)->setCleanSession(_state.cleanSession);
        static_cast<espMqttClient *>(_mqttClient)->setWill(will_topic, 1, true, "offline"); // QOS 1, retain
        return (_mqttClient->connect());
    }

    return false;
}

void MqttSettings::read(MqttSettings & settings, JsonObject root) {
    root["enableTLS"]     = settings.enableTLS;
    root["rootCA"]        = settings.rootCA;
    root["enabled"]       = settings.enabled;
    root["host"]          = settings.host;
    root["port"]          = settings.port;
    root["base"]          = settings.base;
    root["username"]      = settings.username;
    root["password"]      = settings.password;
    root["client_id"]     = settings.clientId;
    root["keep_alive"]    = settings.keepAlive;
    root["clean_session"] = settings.cleanSession;
    root["entity_format"] = settings.entity_format;

    root["publish_time_boiler"]     = settings.publish_time_boiler;
    root["publish_time_thermostat"] = settings.publish_time_thermostat;
    root["publish_time_solar"]      = settings.publish_time_solar;
    root["publish_time_mixer"]      = settings.publish_time_mixer;
    root["publish_time_water"]      = settings.publish_time_water;
    root["publish_time_other"]      = settings.publish_time_other;
    root["publish_time_sensor"]     = settings.publish_time_sensor;
    root["publish_time_heartbeat"]  = settings.publish_time_heartbeat;
    root["mqtt_qos"]                = settings.mqtt_qos;
    root["mqtt_retain"]             = settings.mqtt_retain;
    root["ha_enabled"]              = settings.ha_enabled;
    root["nested_format"]           = settings.nested_format;
    root["discovery_prefix"]        = settings.discovery_prefix;
    root["discovery_type"]          = settings.discovery_type;
    root["ha_number_mode"]          = settings.ha_number_mode;
    root["publish_single"]          = settings.publish_single;
    root["publish_single2cmd"]      = settings.publish_single2cmd;
    root["send_response"]           = settings.send_response;
    root["mqtt_commands"]           = settings.mqtt_commands;
}

StateUpdateResult MqttSettings::update(JsonObject root, MqttSettings & settings) {
    MqttSettings newSettings;

    newSettings.enableTLS = root["enableTLS"];
    newSettings.rootCA    = root["rootCA"] | "";
    newSettings.enabled   = root["enabled"] | FACTORY_MQTT_ENABLED;
    newSettings.host      = root["host"] | FACTORY_MQTT_HOST;
    if (newSettings.enableTLS && newSettings.host.length() > emsesp::HttpClient::MAX_HOSTNAME_LENGTH) {
        return StateUpdateResult::ERROR; // ESP_SSLClient strcpy()s the host into a char[64]
    }
    newSettings.port      = static_cast<uint16_t>(root["port"] | FACTORY_MQTT_PORT);
    newSettings.base      = root["base"] | FACTORY_MQTT_BASE;
    newSettings.username  = root["username"] | FACTORY_MQTT_USERNAME;
    newSettings.password  = root["password"] | FACTORY_MQTT_PASSWORD;
    newSettings.clientId  = root["client_id"] | "";
    if (newSettings.clientId.isEmpty()) {
        newSettings.clientId = generateClientId();
    }
    newSettings.keepAlive    = static_cast<uint16_t>(root["keep_alive"] | FACTORY_MQTT_KEEP_ALIVE);
    newSettings.cleanSession = root["clean_session"] | FACTORY_MQTT_CLEAN_SESSION;
    newSettings.mqtt_qos     = static_cast<uint8_t>(root["mqtt_qos"] | EMSESP_DEFAULT_MQTT_QOS);
    newSettings.mqtt_retain  = root["mqtt_retain"] | EMSESP_DEFAULT_MQTT_RETAIN;

    newSettings.publish_time_boiler     = static_cast<uint16_t>(root["publish_time_boiler"] | EMSESP_DEFAULT_PUBLISH_TIME);
    newSettings.publish_time_thermostat = static_cast<uint16_t>(root["publish_time_thermostat"] | EMSESP_DEFAULT_PUBLISH_TIME);
    newSettings.publish_time_solar      = static_cast<uint16_t>(root["publish_time_solar"] | EMSESP_DEFAULT_PUBLISH_TIME);
    newSettings.publish_time_mixer      = static_cast<uint16_t>(root["publish_time_mixer"] | EMSESP_DEFAULT_PUBLISH_TIME);
    newSettings.publish_time_water      = static_cast<uint16_t>(root["publish_time_water"] | EMSESP_DEFAULT_PUBLISH_TIME);
    newSettings.publish_time_other      = static_cast<uint16_t>(root["publish_time_other"] | EMSESP_DEFAULT_PUBLISH_TIME_OTHER);
    newSettings.publish_time_sensor     = static_cast<uint16_t>(root["publish_time_sensor"] | EMSESP_DEFAULT_PUBLISH_TIME);
    newSettings.publish_time_heartbeat  = static_cast<uint16_t>(root["publish_time_heartbeat"] | EMSESP_DEFAULT_PUBLISH_HEARTBEAT);
    if (newSettings.publish_time_heartbeat < 10) {
        newSettings.publish_time_heartbeat = 10; // as the Web UI, 0 would publish on every loop
    }

    newSettings.ha_enabled         = root["ha_enabled"] | EMSESP_DEFAULT_HA_ENABLED;
    newSettings.nested_format      = static_cast<uint8_t>(root["nested_format"] | EMSESP_DEFAULT_NESTED_FORMAT);
    newSettings.discovery_prefix   = root["discovery_prefix"] | EMSESP_DEFAULT_DISCOVERY_PREFIX;
    if (newSettings.discovery_prefix.isEmpty()) {
        newSettings.discovery_prefix = EMSESP_DEFAULT_DISCOVERY_PREFIX; // an empty prefix matches every topic
    }
    newSettings.discovery_type     = static_cast<uint8_t>(root["discovery_type"] | EMSESP_DEFAULT_DISCOVERY_TYPE);
    newSettings.ha_number_mode     = static_cast<uint8_t>(root["ha_number_mode"] | EMSESP_DEFAULT_HA_NUMBER_MODE);
    newSettings.publish_single     = root["publish_single"] | EMSESP_DEFAULT_PUBLISH_SINGLE;
    newSettings.publish_single2cmd = root["publish_single2cmd"] | EMSESP_DEFAULT_PUBLISH_SINGLE2CMD;
    newSettings.send_response      = root["send_response"] | EMSESP_DEFAULT_SEND_RESPONSE;
    newSettings.mqtt_commands      = MqttSettings::commands(root);
    newSettings.entity_format      = static_cast<uint8_t>(root["entity_format"] | EMSESP_DEFAULT_ENTITY_FORMAT);

    //  if both settings are stored from older version, HA has priority
    if (newSettings.ha_enabled && newSettings.publish_single) {
        newSettings.publish_single = false;
    }

    if (newSettings.publish_single != settings.publish_single && newSettings.publish_single) {
        newSettings.ha_enabled = false;
    }

    if (newSettings.ha_enabled != settings.ha_enabled && newSettings.ha_enabled) {
        newSettings.publish_single = false;
    }

    // strip down to certificate only
    newSettings.rootCA.replace("\r", "");
    newSettings.rootCA.replace("\n", "");
    newSettings.rootCA.replace("-----BEGIN CERTIFICATE-----", "");
    newSettings.rootCA.replace("-----END CERTIFICATE-----", "");
    newSettings.rootCA.replace(" ", "");
    char fingerprint[MqttTls::FINGERPRINT_LEN + 1];
    if (MqttTls::parse_fingerprint(newSettings.rootCA.c_str(), fingerprint)) {
        newSettings.rootCA = fingerprint;
    }
    if (newSettings.rootCA.length() == 0 && newSettings.enableTLS) {
        newSettings.rootCA = "insecure";
    }

    // save the new settings, the update handler restarts the client and reloads Mqtt's settings from the main loop
    settings = newSettings;

    return StateUpdateResult::CHANGED;
}
