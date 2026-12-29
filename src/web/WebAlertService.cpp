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
#include "WebAlertService.h"

#include "shuntingYard.h"
#include "emsesp_http_client.h"

#include <cmath>
#ifndef EMSESP_STANDALONE
#include <ctime>
#endif

namespace emsesp {

// a token pasted from BotFather often has a trailing newline, which would split the request line
static void trim_ends(std::string & s) {
    const char * ws = " \t\r\n";
    auto         b  = s.find_first_not_of(ws);
    if (b == std::string::npos) {
        s.clear();
        return;
    }
    s.erase(0, b);
    s.erase(s.find_last_not_of(ws) + 1);
}

WebAlertService::WebAlertService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager)
    : _httpEndpoint(WebAlerts::readForWeb, WebAlerts::updateFromWeb, this, server, EMSESP_ALERTS_SERVICE_PATH, securityManager, AuthenticationPredicates::IS_ADMIN)
    , _fsPersistence(WebAlerts::read, WebAlerts::update, this, fs, EMSESP_ALERTS_FILE) {
    securityManager->addEndpoint(
        server,
        EMSESP_ALERTS_TEST_PATH,
        AuthenticationPredicates::IS_ADMIN,
        [this](AsyncWebServerRequest * request, JsonVariant json) { handleTest(request, json); },
        HTTP_POST);
}

void WebAlertService::begin() {
    _fsPersistence.readFromFS();

    EMSESP::webAlertService.read([&](WebAlerts & webAlerts) { alertItems_ = &webAlerts.alertItems; });

    EMSESP::logger().info("Starting Alerts service");
}

AlertOp WebAlertService::parse_op(const char * s) {
    if (!s) {
        return AlertOp::LT;
    }
    if (!strcmp(s, "<=")) {
        return AlertOp::LE;
    }
    if (!strcmp(s, ">")) {
        return AlertOp::GT;
    }
    if (!strcmp(s, ">=")) {
        return AlertOp::GE;
    }
    if (!strcmp(s, "==") || !strcmp(s, "=")) {
        return AlertOp::EQ;
    }
    if (!strcmp(s, "!=")) {
        return AlertOp::NE;
    }
    return AlertOp::LT;
}

const char * WebAlertService::op_to_string(AlertOp op) {
    switch (op) {
    case AlertOp::LE:
        return "<=";
    case AlertOp::GT:
        return ">";
    case AlertOp::GE:
        return ">=";
    case AlertOp::EQ:
        return "==";
    case AlertOp::NE:
        return "!=";
    case AlertOp::LT:
    default:
        return "<";
    }
}

AlertNotifyOn WebAlertService::parse_notify_on(const char * s) {
    if (s && !strcmp(s, "triggered")) {
        return AlertNotifyOn::Triggered;
    }
    if (s && !strcmp(s, "restored")) {
        return AlertNotifyOn::Restored;
    }
    return AlertNotifyOn::Both;
}

const char * WebAlertService::notify_on_to_string(AlertNotifyOn n) {
    switch (n) {
    case AlertNotifyOn::Triggered:
        return "triggered";
    case AlertNotifyOn::Restored:
        return "restored";
    case AlertNotifyOn::Both:
    default:
        return "both";
    }
}

WebhookType WebAlertService::parse_webhook_type(const char * s) {
    if (s && !strcmp(s, "ntfy")) {
        return WebhookType::Ntfy;
    }
    if (s && !strcmp(s, "pushover")) {
        return WebhookType::Pushover;
    }
    if (s && !strcmp(s, "telegram")) {
        return WebhookType::Telegram;
    }
    return WebhookType::Generic;
}

const char * WebAlertService::webhook_type_to_string(WebhookType t) {
    switch (t) {
    case WebhookType::Ntfy:
        return "ntfy";
    case WebhookType::Pushover:
        return "pushover";
    case WebhookType::Telegram:
        return "telegram";
    case WebhookType::Generic:
    default:
        return "generic";
    }
}

void WebAlerts::read(WebAlerts & webAlerts, JsonObject root) {
    JsonArray items   = root["alerts"].to<JsonArray>();
    uint8_t   counter = 1;
    for (const AlertItem & ai : webAlerts.alertItems) {
        JsonObject obj      = items.add<JsonObject>();
        obj["id"]           = counter++;
        obj["name"]         = (const char *)ai.name;
        obj["active"]       = ai.active;
        obj["entity"]       = ai.entity;
        obj["op"]           = WebAlertService::op_to_string(ai.op);
        obj["threshold"]    = ai.threshold;
        obj["hysteresis"]   = ai.hysteresis;
        obj["cooldown_min"] = ai.cooldown_min;
        obj["notify_on"]    = WebAlertService::notify_on_to_string(ai.notify_on);
        JsonObject ch       = obj["channels"].to<JsonObject>();
        ch["email"]         = ai.channels.email;
        ch["mqtt_message"]  = ai.channels.mqtt_message;
        ch["webhook"]       = ai.channels.webhook;
        obj["message_trig"] = ai.message_trig;
        obj["message_rest"] = ai.message_rest;
        obj["state"]        = (ai.state == AlertState::Triggered) ? "triggered" : "ok";
        obj["last_value"]   = ai.last_value;
        if (ai.last_notify_ms) {
            obj["last_notify"] = ai.last_notify_ms / 1000;
        }
    }

    root["webhook_url"]     = webAlerts.webhook_url;
    root["webhook_enabled"] = webAlerts.webhook_enabled;
    root["webhook_type"]    = WebAlertService::webhook_type_to_string(webAlerts.webhook_type);
    root["webhook_token"]   = webAlerts.webhook_token;
    root["webhook_user"]    = webAlerts.webhook_user;
}

// the web UI never gets the stored webhook token or Pushover user key (a Telegram chat id isn't secret).
// An empty one from it keeps the current value for the same webhook type and URL
void WebAlerts::readForWeb(WebAlerts & webAlerts, JsonObject root) {
    read(webAlerts, root);
    root["webhook_token"] = "";
    if (webAlerts.webhook_type == WebhookType::Pushover) {
        root["webhook_user"] = "";
    }
}

StateUpdateResult WebAlerts::updateFromWeb(JsonObject root, WebAlerts & webAlerts) {
    const bool same = WebAlertService::parse_webhook_type(root["webhook_type"] | "generic") == webAlerts.webhook_type
                      && !strcmp(root["webhook_url"] | "", webAlerts.webhook_url.c_str());
    if (same) {
        const char * token = root["webhook_token"] | "";
        if (!token[0]) {
            root["webhook_token"] = webAlerts.webhook_token.c_str();
        }
        const char * user = root["webhook_user"] | "";
        if (!user[0] && webAlerts.webhook_type == WebhookType::Pushover) {
            root["webhook_user"] = webAlerts.webhook_user.c_str();
        }
    }
    return update(root, webAlerts);
}

StateUpdateResult WebAlerts::update(JsonObject root, WebAlerts & webAlerts) {
    decltype(webAlerts.alertItems) previous;
    previous.swap(webAlerts.alertItems);
    EMSESP::webAlertService.ha_reset();
    webAlerts.webhook_url     = root["webhook_url"] | "";
    webAlerts.webhook_enabled = root["webhook_enabled"] | false;
    webAlerts.webhook_type    = WebAlertService::parse_webhook_type(root["webhook_type"] | "generic");
    webAlerts.webhook_token   = root["webhook_token"] | "";
    webAlerts.webhook_user    = root["webhook_user"] | "";

    auto items = root["alerts"].as<JsonArray>();
    for (const JsonObject item : items) {
        if (webAlerts.alertItems.size() >= MAX_ALERTS) {
            break;
        }

        auto ai = AlertItem();
        strlcpy(ai.name, item["name"] | "", sizeof(ai.name));
        if (ai.name[0] == '\0') {
            continue;
        }

        ai.active       = item["active"] | true;
        ai.entity       = item["entity"].as<std::string>();
        ai.op           = WebAlertService::parse_op(item["op"] | "<");
        ai.threshold    = item["threshold"].as<std::string>();
        ai.hysteresis   = item["hysteresis"] | "0";
        ai.cooldown_min = item["cooldown_min"] | 0;
        ai.notify_on    = WebAlertService::parse_notify_on(item["notify_on"] | "both");

        JsonObjectConst ch = item["channels"].as<JsonObjectConst>();
        if (!ch.isNull()) {
            ai.channels.email        = ch["email"] | false;
            ai.channels.mqtt_message = ch["mqtt_message"] | false;
            ai.channels.webhook      = ch["webhook"] | false;
        }

        ai.message_trig = item["message_trig"].as<std::string>();
        ai.message_rest = item["message_rest"].as<std::string>();

        if (ai.entity.empty()) {
            continue;
        }

        // compute() would resolve a {"url": ...} value with a blocking request on every check
        if (ai.entity.find('{') != std::string::npos || ai.threshold.find('{') != std::string::npos || ai.message_trig.find('{') != std::string::npos
            || ai.message_rest.find('{') != std::string::npos) {
            EMSESP::logger().warning("Alert %s dropped: web requests ({...}) aren't allowed in alerts", ai.name);
            continue;
        }

        // an unchanged alert keeps its state, so a save doesn't send the notification again
        for (const AlertItem & old : previous) {
            if (ai.active && old.active && !strcmp(old.name, ai.name) && old.entity == ai.entity && old.op == ai.op && old.threshold == ai.threshold) {
                ai.state          = old.state;
                ai.last_notify_ms = old.last_notify_ms;
                ai.trigger_sent   = old.trigger_sent;
                ai.last_value     = old.last_value;
                break;
            }
        }

        webAlerts.alertItems.push_back(ai);
    }

    return StateUpdateResult::CHANGED;
}

std::string WebAlertService::resolve_entity(const char * entity) {
    if (!entity || !entity[0]) {
        return {};
    }

    std::string computed = compute(entity);
    if (!computed.empty()) {
        return computed == NO_VALUE_TEXT ? "" : computed;
    }

    // plain substitution for values compute() can't evaluate
    std::string expr = entity;
    commands(expr, false);
    if (Helpers::toLower(expr) == Helpers::toLower(entity) || expr.find(NO_VALUE_TEXT) != std::string::npos) {
        return {};
    }

    return expr;
}

bool WebAlertService::condition_met_(AlertOp op, float value, float threshold, float hysteresis, bool triggered) const {
    // when already triggered, apply hysteresis to decide restore (return true = still triggered)
    float t = threshold;
    switch (op) {
    case AlertOp::LT:
        return triggered ? (value < t + hysteresis) : (value < t);
    case AlertOp::LE:
        return triggered ? (value <= t + hysteresis) : (value <= t);
    case AlertOp::GT:
        return triggered ? (value > t - hysteresis) : (value > t);
    case AlertOp::GE:
        return triggered ? (value >= t - hysteresis) : (value >= t);
    case AlertOp::EQ:
        // equal: use a small band; once triggered, stay until outside hysteresis
        return triggered ? (fabsf(value - t) <= (hysteresis > 0 ? hysteresis : 0.01f)) : (fabsf(value - t) <= 0.01f);
    case AlertOp::NE:
        return triggered ? (fabsf(value - t) > hysteresis) : (fabsf(value - t) > 0.01f);
    }
    return false;
}

bool WebAlertService::condition_met_str_(AlertOp op, const std::string & value, const std::string & threshold) const {
    auto lv = Helpers::toLower(value.c_str());
    auto lt = Helpers::toLower(threshold.c_str());
    switch (op) {
    case AlertOp::EQ:
        return lv == lt;
    case AlertOp::NE:
        return lv != lt;
    default:
        // relational ops without numbers: treat as not met
        return false;
    }
}

std::string WebAlertService::build_message_(const AlertItem & alert, bool triggered, const std::string & value) const {
    const std::string & custom = triggered ? alert.message_trig.c_str() : alert.message_rest.c_str();
    if (!custom.empty()) {
        std::string msg = custom;
        // allow simple entity substitution in custom messages
        std::string computed = compute(msg);
        return computed.empty() ? msg : computed;
    }

    char buf[192];
    snprintf(buf,
             sizeof(buf),
             "EMS-ESP alert %s: %s: %s is %s %s (%s)",
             triggered ? "triggered" : "restored",
             alert.name,
             alert.entity.c_str(),
             op_to_string(alert.op),
             alert.threshold.c_str(),
             value.c_str());
    return buf;
}

void WebAlertService::send_email_(const std::string & message) {
#ifndef NO_EMSESP_FEATURE_MAIL
    // an SMTP session takes seconds, the worker sends it off the main loop
    if (!EMSESP::webCommandService.queueMail(message.c_str())) {
        EMSESP::system_.send_alert_mail(message.c_str());
    }
#else
    (void)message;
#endif
}

void WebAlertService::send_mqtt_message_(const std::string & message) {
    Mqtt::queue_publish(F_(message), message); // already computed and logged, command_message() would compute it again
}

void WebAlertService::send_webhook_(const AlertItem & alert, bool triggered, const std::string & value, const std::string & message) {
    bool        enabled = false;
    WebhookType type    = WebhookType::Generic;
    std::string webhook_url, webhook_token, webhook_user;
    read([&](WebAlerts & webAlerts) {
        enabled       = webAlerts.webhook_enabled;
        type          = webAlerts.webhook_type;
        webhook_url   = webAlerts.webhook_url.c_str();
        webhook_token = webAlerts.webhook_token.c_str();
        webhook_user  = webAlerts.webhook_user.c_str();
    });
    if (!enabled) {
        return;
    }

    // the bot token lives in the path; built here so it is not stored next to the URL
    std::string  telegram_url;
    std::string  telegram_chat;
    const char * url = webhook_url.c_str();
    if (type == WebhookType::Pushover) {
        url = "https://api.pushover.net/1/messages.json";
    } else if (type == WebhookType::Telegram) {
        std::string token = webhook_token;
        telegram_chat     = webhook_user;
        trim_ends(token);
        trim_ends(telegram_chat);
        if (token.empty() || telegram_chat.empty() || token.find_first_of("\r\n") != std::string::npos) {
            EMSESP::logger().warning("Telegram webhook skipped: bot token or chat id is missing");
            return;
        }
        telegram_url = "https://api.telegram.org/bot" + token + "/sendMessage";
        url          = telegram_url.c_str();
    }
    if (!url[0]) {
        return;
    }

    JsonDocument headers;
    std::string  payload;
    std::string  title = EMSESP::system_.hostname(); // tells gateways apart; a hostname is plain ASCII, so it fits a header
    if (title.empty()) {
        title = "EMS-ESP";
    }

    if (type == WebhookType::Ntfy) {
        // header values must be ASCII, so the alert name stays in the body
        payload                 = message;
        headers["Content-Type"] = "text/plain; charset=utf-8";
        headers["Title"]        = title;
        headers["Priority"]     = triggered ? "high" : "default";
        headers["Tags"]         = triggered ? "warning" : "white_check_mark";
        if (!webhook_token.empty()) {
            headers["Authorization"] = "Bearer " + webhook_token;
        }
    } else {
        JsonDocument body;
        if (type == WebhookType::Pushover) {
            body["token"]    = webhook_token;
            body["user"]     = webhook_user;
            body["title"]    = title;
            body["message"]  = message;
            body["priority"] = triggered ? 1 : 0;
        } else if (type == WebhookType::Telegram) {
            // no separate title: the hostname is the first line so several gateways can be told apart.
            // a restored alert is silent; a triggered one notifies
            body["chat_id"]              = telegram_chat;
            body["text"]                 = title + "\n" + message;
            body["disable_notification"] = !triggered;
        } else {
            body["event"]     = triggered ? "triggered" : "restored";
            body["name"]      = (const char *)alert.name;
            body["entity"]    = alert.entity;
            body["op"]        = op_to_string(alert.op);
            body["threshold"] = alert.threshold;
            body["value"]     = value;
            body["device"]    = "ems-esp";
#ifndef EMSESP_STANDALONE
            body["ts"] = (uint32_t)time(nullptr);
#else
            body["ts"] = uuid::get_uptime_sec();
#endif
        }
        serializeJson(body, payload);
    }

    // offload blocking HTTP to the command worker when available
    if (!EMSESP::webCommandService.queueWebhook(url, payload.c_str(), headers.as<JsonObjectConst>())) {
        std::string result;
        const int   code = HttpClient::request(url, "POST", payload, headers.as<JsonObjectConst>(), result);
        if (!HttpClient::is_success(code)) {
            EMSESP::logger().warning("Alert webhook failed with http code %d", code);
        }
    }
}

// a value moving around its threshold must not send a message each time
bool WebAlertService::may_notify(const AlertItem & alert, bool triggered, uint32_t now) {
    if (!alert.cooldown_min) {
        return true;
    }
    if (!triggered && alert.notify_on == AlertNotifyOn::Both) {
        return alert.trigger_sent; // restored is sent right away, but only if the triggered message was sent
    }
    return !alert.last_notify_ms || now - alert.last_notify_ms >= static_cast<uint32_t>(alert.cooldown_min) * 60000UL;
}

void WebAlertService::notify_(AlertItem & alert, bool triggered, const std::string & value, std::vector<AlertNotice> & notices) {
    if (triggered && (alert.notify_on == AlertNotifyOn::Restored)) {
        return;
    }
    if (!triggered && (alert.notify_on == AlertNotifyOn::Triggered)) {
        return;
    }

    const uint32_t now = uuid::get_uptime();
    if (!may_notify(alert, triggered, now)) {
        return;
    }

    alert.last_notify_ms = now;
    alert.trigger_sent   = triggered;
    notices.push_back({alert, triggered, value});
}

// mail texts are collected, one mail per check: a burst of alerts would fill the worker's queue
void WebAlertService::send_(const AlertNotice & notice, std::string & mail) {
    const AlertItem & alert   = notice.alert;
    std::string       message = build_message_(alert, notice.triggered, notice.value);
    EMSESP::logger().info("%s", message.c_str());

    if (alert.channels.email) {
        mail += mail.empty() ? message : "\r\n" + message; // SMTP lines end with CRLF
    }
    if (alert.channels.mqtt_message) {
        send_mqtt_message_(message);
    }
    if (alert.channels.webhook) {
        send_webhook_(alert, notice.triggered, notice.value, message);
    }
}

void WebAlertService::evaluate_(AlertItem & alert, std::vector<AlertNotice> & notices, bool force_test) {
    if (!alert.active && !force_test) {
        return;
    }

    std::string value_s = resolve_entity(alert.entity.c_str());
    if (value_s.empty() && !force_test) {
        return;
    }

    alert.last_value = value_s;

    std::string thresh_s = alert.threshold.c_str();
    if (!thresh_s.empty()) {
        std::string computed = compute(thresh_s);
        if (computed.empty()) {
            // keep literal text, but there is nothing to compare with when an entity in it has no value
            std::string expr = thresh_s;
            if (commands(expr, false).empty() || expr.find(NO_VALUE_TEXT) != std::string::npos) {
                computed = NO_VALUE_TEXT;
            }
        }
        if (computed == NO_VALUE_TEXT && !force_test) {
            return;
        }
        if (!computed.empty()) {
            thresh_s = computed;
        }
    }

    float value_f  = 0;
    float thresh_f = 0;
    float hyst_f   = 0;
    bool  numeric  = Helpers::value2float(value_s.c_str(), value_f) && Helpers::value2float(thresh_s.c_str(), thresh_f);
    Helpers::value2float(alert.hysteresis.c_str(), hyst_f);
    if (hyst_f < 0) {
        hyst_f = 0;
    }

    bool was_triggered = (alert.state == AlertState::Triggered);
    bool now_triggered;

    if (force_test) {
        if (alert.notify_on != AlertNotifyOn::Restored) {
            notices.push_back({alert, true, value_s}); // not notify_(), a test must not start the cooldown
        }
        return;
    }

    if (numeric) {
        now_triggered = condition_met_(alert.op, value_f, thresh_f, hyst_f, was_triggered);
    } else {
        now_triggered = condition_met_str_(alert.op, value_s, thresh_s);
    }

    if (now_triggered && !was_triggered) {
        alert.state = AlertState::Triggered;
        publish_single(alert.name, true);
        if (!Mqtt::publish_single()) {
            publish();
        }
        notify_(alert, true, value_s, notices);
    } else if (!now_triggered && was_triggered) {
        alert.state = AlertState::Idle;
        publish_single(alert.name, false);
        if (!Mqtt::publish_single()) {
            publish();
        }
        notify_(alert, false, value_s, notices);
    } else if (now_triggered && was_triggered && alert.cooldown_min > 0) {
        notify_(alert, true, value_s, notices); // still triggered: repeated after each cooldown
    }
}

void WebAlertService::publish_single(const char * name, const bool triggered) {
    if (!Mqtt::enabled() || !Mqtt::publish_single() || name == nullptr || name[0] == '\0') {
        return;
    }

    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    if (Mqtt::publish_single2cmd()) {
        snprintf(topic, sizeof(topic), "%s/%s", F_(alerts), name);
    } else {
        snprintf(topic, sizeof(topic), "%s_data/%s", F_(alerts), name);
    }

    char payload[12];
    Mqtt::queue_publish(topic, Helpers::render_boolean(payload, triggered));
}

void WebAlertService::publish(const bool force) {
    Lock lock(*this);
    if (!Mqtt::enabled() || !alertItems_ || alertItems_->empty()) {
        return;
    }

    if (force) {
        if (Mqtt::publish_single()) {
            for (const AlertItem & alert : *alertItems_) {
                if (alert.name[0] != '\0') {
                    publish_single(alert.name, alert.state == AlertState::Triggered);
                }
            }
            return;
        } else if (!EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM)) {
            return; // wait for first time period
        }
        ha_reset();
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output     = doc.to<JsonObject>();
    bool         ha_created = ha_configdone_;

    for (const AlertItem & alert : *alertItems_) {
        if (alert.name[0] == '\0' || output[alert.name].is<JsonVariantConst>()) {
            continue;
        }

        const bool triggered = (alert.state == AlertState::Triggered);
        Mqtt::add_value_bool(output, (const char *)alert.name, triggered);

        // binary_sensor per alert (triggered = on); topic prefix "alerts" avoids EM10 DeviceType::ALERT
        if (Mqtt::ha_enabled() && !ha_configdone_) {
            JsonDocument config(PSRAM_DOC);
            config["~"] = Mqtt::base();

            char stat_t[50];
            snprintf(stat_t, sizeof(stat_t), "~/%s_data", F_(alerts));
            config["stat_t"] = stat_t;

            char val_obj[50];
            char val_cond[65];
            snprintf(val_obj, sizeof(val_obj), "value_json['%s']", alert.name);
            snprintf(val_cond, sizeof(val_cond), "%s is defined", val_obj);

            char val_tpl[150];
            if (Mqtt::discovery_type() == Mqtt::discoveryType::HOMEASSISTANT) {
                snprintf(val_tpl, sizeof(val_tpl), "{{%s if %s else 'None'}}", val_obj, val_cond);
            } else {
                snprintf(val_tpl, sizeof(val_tpl), "{{%s}}", val_obj);
            }
            config["val_tpl"] = val_tpl;

            char uniq_s[70];
            snprintf(uniq_s, sizeof(uniq_s), "%s_%s", F_(alerts), alert.name);
            config["uniq_id"] = uniq_s;
            config["name"]    = (const char *)alert.name;

            char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
            snprintf(topic, sizeof(topic), "binary_sensor/%s/%s_%s/config", Mqtt::basename().c_str(), F_(alerts), alert.name);

            char def_ent_id[80];
            snprintf(def_ent_id, sizeof(def_ent_id), "binary_sensor.%s", uniq_s);
            config["def_ent_id"] = def_ent_id;

            Mqtt::add_ha_bool(config.as<JsonObject>());
            Mqtt::add_ha_dev_section(config.as<JsonObject>(), F_(alerts), !ha_created);
            Mqtt::add_ha_avty_section(config.as<JsonObject>());

            ha_created |= Mqtt::queue_ha(topic, config.as<JsonObject>());
        }
    }

    ha_configdone_ = ha_created;

    if (!doc.isNull()) {
        char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
        snprintf(topic, sizeof(topic), "%s_data", F_(alerts));
        Mqtt::queue_publish(topic, output);
    }
}

void WebAlertService::onChange(const char * cmd) {
    if (!alertItems_ || !cmd || !cmd[0]) {
        return;
    }

    auto lower = Helpers::toLower(cmd);
    read([&](WebAlerts & webAlerts) {
        for (const AlertItem & alert : webAlerts.alertItems) {
            if (alert.active && Helpers::toLower(alert.entity.c_str()) == lower) {
                if (std::find(pending_.begin(), pending_.end(), lower) == pending_.end()) {
                    pending_.push_back(lower);
                }
                return;
            }
        }
    });
}

void WebAlertService::loop() {
    if (!alertItems_ || uuid::get_uptime_sec() < 60) {
        return;
    }

    static uint32_t last_sec10 = 0;
    uint32_t        sec10      = uuid::get_uptime_sec() / 10;
    const bool      sweep      = sec10 != last_sec10 && sec10 > 5; // periodic sweep every 10 seconds
    if (sweep) {
        last_sec10 = sec10;
    }

    std::vector<AlertNotice> notices;
    {
        std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_); // before this service's lock, see testAlert()
        read([&](WebAlerts & webAlerts) {
            for (const std::string & entity : pending_) {
                for (AlertItem & alert : webAlerts.alertItems) {
                    if (alert.active && Helpers::toLower(alert.entity.c_str()) == entity) {
                        evaluate_(alert, notices);
                    }
                }
            }
            pending_.clear();

            if (sweep) {
                for (AlertItem & alert : webAlerts.alertItems) {
                    if (alert.active) {
                        evaluate_(alert, notices);
                    }
                }
            }
        });
    }

    std::string mail;
    for (const AlertNotice & notice : notices) {
        send_(notice, mail);
    }
    if (!mail.empty()) {
        send_email_(mail);
    }
}

bool WebAlertService::testAlert(const char * name) {
    if (!alertItems_ || !name) {
        return false;
    }

    auto                     lower = Helpers::toLower(name);
    bool                     found = false;
    std::vector<AlertNotice> notices;
    {
        // evaluating takes devices_mutex_, which must come before this service's lock
        std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_);
        read([&](WebAlerts & webAlerts) {
            for (AlertItem & alert : webAlerts.alertItems) {
                if (Helpers::toLower(alert.name) == lower) {
                    evaluate_(alert, notices, true);
                    found = true;
                    return;
                }
            }
        });
    }

    std::string mail;
    for (const AlertNotice & notice : notices) {
        send_(notice, mail);
    }
    if (!mail.empty()) {
        send_email_(mail);
    }

    return found;
}

bool WebAlertService::testChannel(const char * channel) {
    if (!channel) {
        return false;
    }

    const char * msg = "EMS-ESP alert test";
#ifndef NO_EMSESP_FEATURE_MAIL
    if (!strcmp(channel, "email")) {
        send_email_(msg);
        return true;
    }
#endif
    if (!strcmp(channel, "mqtt_message")) {
        send_mqtt_message_(msg);
        return true;
    }
    if (!strcmp(channel, "webhook")) {
        AlertItem dummy;
        strlcpy(dummy.name, "test", sizeof(dummy.name));
        dummy.entity           = "test";
        dummy.threshold        = "0";
        dummy.channels.webhook = true;
        send_webhook_(dummy, true, "0", msg);
        return true;
    }

    return false;
}

void WebAlertService::handleTest(AsyncWebServerRequest * request, JsonVariant json) {
    if (!json.is<JsonObject>()) {
        request->send(400);
        return;
    }

    JsonObjectConst obj = json.as<JsonObjectConst>();
    bool            ok  = false;
    if (obj["name"].is<const char *>()) {
        ok = testAlert(obj["name"]);
    } else if (obj["channel"].is<const char *>()) {
        ok = testChannel(obj["channel"]);
    }

    request->send(ok ? 200 : 404);
}

} // namespace emsesp
