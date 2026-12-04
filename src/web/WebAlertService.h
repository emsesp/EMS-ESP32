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

#include <esp32-psram.h>

#ifndef WebAlertService_h
#define WebAlertService_h

#define EMSESP_ALERTS_FILE "/config/emsespAlerts.json"
#define EMSESP_ALERTS_SERVICE_PATH "/rest/alerts"      // GET and POST
#define EMSESP_ALERTS_TEST_PATH "/rest/alerts/test" // POST

#define MAX_ALERTS 16

namespace emsesp {

enum class AlertState : uint8_t { Idle = 0, Triggered = 1 };

enum class AlertOp : uint8_t { LT = 0, LE, GT, GE, EQ, NE };

enum class AlertNotifyOn : uint8_t { Both = 0, Triggered, Restored };

class AlertChannels {
  public:
    bool email        = false;
    bool mqtt_message = true;
    bool webhook      = false;
};

class AlertItem {
  public:
    char          name[20];
    bool          active = true;
    stringPSRAM   entity;
    AlertOp       op           = AlertOp::LT;
    stringPSRAM   threshold;   // may be an expression
    stringPSRAM   hysteresis;  // default "0"
    uint16_t      cooldown_min = 0;
    AlertNotifyOn notify_on    = AlertNotifyOn::Both;
    AlertChannels channels;
    stringPSRAM   message_trig;
    stringPSRAM   message_rest;

    // RAM-only runtime (not persisted)
    AlertState  state          = AlertState::Idle;
    uint32_t    last_notify_ms = 0;
    stringPSRAM last_value;
};

class WebAlerts {
  public:
    std::list<AlertItem, AllocatorPSRAM<AlertItem>> alertItems;
    stringPSRAM                                     webhook_url;
    bool                                            webhook_enabled = false;

    static void              read(WebAlerts & webAlerts, JsonObject root);
    static StateUpdateResult update(JsonObject root, WebAlerts & webAlerts);
};

class WebAlertService : public StatefulService<WebAlerts> {
  public:
    WebAlertService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);

    void begin();
    void loop();
    void onChange(const char * cmd); // entity path that just changed

    void publish(const bool force = false);
    void publish_single(const char * name, const bool triggered);
    void ha_reset() {
        ha_configdone_ = false;
    }

    bool testAlert(const char * name);      // force notify with current value
    bool testChannel(const char * channel); // "email" | "mqtt_message" | "webhook"

    static AlertOp       parse_op(const char * s);
    static const char *  op_to_string(AlertOp op);
    static AlertNotifyOn parse_notify_on(const char * s);
    static const char *  notify_on_to_string(AlertNotifyOn n);

  private:
    void        evaluate_(AlertItem & alert, bool force_test = false);
    bool        condition_met_(AlertOp op, float value, float threshold, float hysteresis, bool triggered) const;
    bool        condition_met_str_(AlertOp op, const std::string & value, const std::string & threshold) const;
    std::string resolve_entity_(const char * entity) const;
    std::string build_message_(const AlertItem & alert, bool triggered, const std::string & value) const;
    void        notify_(AlertItem & alert, bool triggered, const std::string & value);
    void        send_email_(const std::string & message);
    void        send_mqtt_message_(const std::string & message);
    void        send_webhook_(const AlertItem & alert, bool triggered, const std::string & value);
    void        handleTest(AsyncWebServerRequest * request, JsonVariant json);

    HttpEndpoint<WebAlerts>  _httpEndpoint;
    FSPersistence<WebAlerts> _fsPersistence;
    SecurityManager *        _securityManager;

    bool                                                  ha_configdone_ = false;
    std::list<AlertItem, AllocatorPSRAM<AlertItem>> *     alertItems_       = nullptr;
    stringPSRAM *                                         webhook_url_      = nullptr;
    bool *                                                webhook_enabled_  = nullptr;

    std::list<AlertItem *, AllocatorPSRAM<AlertItem *>> pending_; // onChange queue
};

} // namespace emsesp

#endif
