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
#include "WebPriceService.h"

#ifndef NO_EMSESP_FEATURE_PRICE

#include "shuntingYard.h"
#include "emsesp_http_client.h"

#include <cmath>
#include <ctime>

namespace emsesp {

// day-ahead prices; attribution: energy-charts.info / Fraunhofer ISE
#ifndef EMSESP_STANDALONE
static constexpr char PRICE_API_HOST[] = "https://api.energy-charts.info";

// the server's certificate is from Let's Encrypt: ISRG Root X1 (valid to 2035) and X2 (to 2040),
// both, so the chain is still accepted once Let's Encrypt stops cross-signing X2 with X1
static constexpr char PRICE_API_ROOT_CA[] = R"(-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIICGzCCAaGgAwIBAgIQQdKd0XLq7qeAwSxs6S+HUjAKBggqhkjOPQQDAzBPMQsw
CQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJuZXQgU2VjdXJpdHkgUmVzZWFyY2gg
R3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBYMjAeFw0yMDA5MDQwMDAwMDBaFw00
MDA5MTcxNjAwMDBaME8xCzAJBgNVBAYTAlVTMSkwJwYDVQQKEyBJbnRlcm5ldCBT
ZWN1cml0eSBSZXNlYXJjaCBHcm91cDEVMBMGA1UEAxMMSVNSRyBSb290IFgyMHYw
EAYHKoZIzj0CAQYFK4EEACIDYgAEzZvVn4CDCuwJSvMWSj5cz3es3mcFDR0HttwW
+1qLFNvicWDEukWVEYmO6gbf9yoWHKS5xcUy4APgHoIYOIvXRdgKam7mAHf7AlF9
ItgKbppbd9/w+kHsOdx1ymgHDB/qo0IwQDAOBgNVHQ8BAf8EBAMCAQYwDwYDVR0T
AQH/BAUwAwEB/zAdBgNVHQ4EFgQUfEKWrt5LSDv6kviejM9ti6lyN5UwCgYIKoZI
zj0EAwMDaAAwZQIwe3lORlCEwkSHRhtFcP9Ymd70/aTSVaYgLXTWNLxBo1BfASdW
tL4ndQavEi51mI38AjEAi/V3bNTIZargCyzuFJ0nN6T5U6VR5CmD1/iQMVtCnwr1
/q4AaOeMSQ+2b1tbFfLn
-----END CERTIFICATE-----)";
#endif
static constexpr uint32_t PRICE_RETRY_INTERVAL = 900000; // 15 min, after a failed fetch
static constexpr uint32_t PRICE_BOOT_DELAY_MS  = 60000;
static constexpr uint32_t PRICE_QUEUE_RETRY_MS = 10000;

WebPriceService::WebPriceService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager)
    : _httpEndpoint(WebPriceSettings::read, WebPriceSettings::update, this, server, EMSESP_PRICE_SETTINGS_PATH, securityManager, AuthenticationPredicates::IS_ADMIN)
    , _fsPersistence(WebPriceSettings::read, WebPriceSettings::update, this, fs, EMSESP_PRICE_SETTINGS_FILE)
#ifndef EMSESP_STANDALONE
    , _fs(fs)
#endif
{
    // register leaf paths before /rest/scenarios (prefix match would steal preview/run otherwise)
    securityManager->addEndpoint(
        server,
        EMSESP_SCENARIOS_PREVIEW_PATH,
        AuthenticationPredicates::IS_ADMIN,
        [this](AsyncWebServerRequest * request, JsonVariant json) { handlePreview(request, json); },
        HTTP_POST);

    securityManager->addEndpoint(
        server,
        EMSESP_SCENARIOS_RUN_PATH,
        AuthenticationPredicates::IS_ADMIN,
        [this](AsyncWebServerRequest * request, JsonVariant json) { handleRun(request, json); },
        HTTP_POST);

    securityManager->addEndpoint(
        server,
        EMSESP_SCENARIOS_PATH,
        AuthenticationPredicates::IS_ADMIN,
        [this](AsyncWebServerRequest * request, JsonVariant json) { handleScenarios(request, json); },
        HTTP_ANY,
        true); // exact: do not match /rest/scenarios/preview|/run

    securityManager->addEndpoint(server, EMSESP_PRICE_PATH, AuthenticationPredicates::IS_ADMIN, [this](AsyncWebServerRequest * request) {
        handlePriceGet(request);
    });

    securityManager->addEndpoint(
        server,
        EMSESP_PRICE_FETCH_PATH,
        AuthenticationPredicates::IS_ADMIN,
        [this](AsyncWebServerRequest * request, JsonVariant json) { handleFetch(request, json); },
        HTTP_POST);
}

void WebPriceService::begin() {
    _fsPersistence.readFromFS();

    EMSESP::webPriceService.read([&](WebPriceSettings & s) { settings_ = &s; });

    load_scenarios_();
    load_cache_();

    seen_enabled_ = settings_->enabled;
    strlcpy(seen_region_, settings_->region, sizeof(seen_region_));

    EMSESP::logger().info("Starting Spot Price service");
    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    snprintf(topic, sizeof(topic), "%s/#", F_(price));
    Mqtt::subscribe(EMSdevice::DeviceType::PRICE, topic);

    next_auto_fetch_ms_ = uuid::get_uptime() + PRICE_BOOT_DELAY_MS;
}

static const char * fmt_float_(char * buf, size_t len, float v, int decimals) {
    snprintf(buf, len, "%.*f", decimals, static_cast<double>(v));
    return buf;
}

void WebPriceSettings::read(WebPriceSettings & settings, JsonObject root) {
    char buf[24];
    root["enabled"]     = settings.enabled;
    root["region"]      = (const char *)settings.region;
    root["vat_percent"] = serialized(fmt_float_(buf, sizeof(buf), settings.vat_percent, 2));
    root["markup"]      = serialized(fmt_float_(buf, sizeof(buf), settings.markup, 4));
    root["provider"]    = (const char *)settings.provider;
    root["shadow"]      = settings.shadow;
    root["currency"]    = (const char *)settings.currency;
}

StateUpdateResult WebPriceSettings::update(JsonObject root, WebPriceSettings & settings) {
    settings.enabled = root["enabled"] | false;
    strlcpy(settings.region, root["region"] | "NL", sizeof(settings.region));
    settings.vat_percent = root["vat_percent"] | 0.0f;
    settings.markup      = root["markup"] | 0.0f;
    strlcpy(settings.provider, root["provider"] | "energy-charts", sizeof(settings.provider));
    if (!strcmp(settings.provider, "energy_charts")) {
        strlcpy(settings.provider, "energy-charts", sizeof(settings.provider)); // rename from older builds
    }
    settings.shadow = root["shadow"] | false;
    strlcpy(settings.currency, root["currency"] | "EUR", sizeof(settings.currency));
    return StateUpdateResult::CHANGED;
}

ScenarioDays WebPriceService::parse_days_(const char * s) {
    if (s && !strcmp(s, "weekdays")) {
        return ScenarioDays::Weekdays;
    }
    if (s && !strcmp(s, "weekend")) {
        return ScenarioDays::Weekend;
    }
    return ScenarioDays::Always;
}

const char * WebPriceService::days_to_string_(ScenarioDays d) {
    switch (d) {
    case ScenarioDays::Weekdays:
        return "weekdays";
    case ScenarioDays::Weekend:
        return "weekend";
    case ScenarioDays::Always:
    default:
        return "always";
    }
}

ScenarioOnMatch WebPriceService::parse_on_match_(const char * s) {
    if (s && !strcmp(s, "continue")) {
        return ScenarioOnMatch::Continue;
    }
    return ScenarioOnMatch::Stop;
}

const char * WebPriceService::on_match_to_string_(ScenarioOnMatch m) {
    return m == ScenarioOnMatch::Continue ? "continue" : "stop";
}

ScenarioList WebPriceService::scenarios_copy_() const {
    std::lock_guard<std::mutex> lock(scenarios_mutex_);
    return scenarioItems_;
}

void WebPriceService::scenarios_to_json_(JsonObject root) const {
    std::lock_guard<std::mutex> lock(scenarios_mutex_);
    JsonArray                   items   = root["scenarios"].to<JsonArray>();
    uint8_t                     counter = 1;
    for (const ScenarioItem & sc : scenarioItems_) {
        JsonObject obj  = items.add<JsonObject>();
        obj["id"]       = counter++;
        obj["name"]     = (const char *)sc.name;
        obj["active"]   = sc.active;
        obj["priority"] = sc.priority;
        obj["on_match"] = on_match_to_string_(sc.on_match);
        obj["days"]     = days_to_string_(sc.days);

        JsonArray hours = obj["hours"].to<JsonArray>();
        if (!sc.hours_all) {
            for (uint8_t h = 0; h < PRICE_HOURS; h++) {
                if (sc.hours[h]) {
                    hours.add(h);
                }
            }
        }

        auto put_opt = [&](const char * key, const stringPSRAM & val) {
            if (val.empty()) {
                obj[key] = nullptr;
            } else {
                obj[key] = val.c_str();
            }
        };
        put_opt("price_under", sc.price_under);
        put_opt("price_over", sc.price_over);
        put_opt("pct_over_avg", sc.pct_over_avg);
        put_opt("pct_under_avg", sc.pct_under_avg);
        put_opt("among_lowest_n", sc.among_lowest_n);
        put_opt("among_highest_n", sc.among_highest_n);

        JsonArray conds = obj["conditions"].to<JsonArray>();
        for (const ScenarioCondition & c : sc.conditions) {
            JsonObject co = conds.add<JsonObject>();
            co["entity"]  = c.entity;
            co["op"]      = c.op;
            co["value"]   = c.value;
        }
        obj["profile"] = (const char *)sc.profile;
    }
}

bool WebPriceService::scenarios_from_json_(JsonObject root) {
    ScenarioList scenarios;
    auto         items = root["scenarios"].as<JsonArray>();
    for (const JsonObject item : items) {
        if (scenarios.size() >= MAX_SCENARIOS) {
            break;
        }

        ScenarioItem sc;
        strlcpy(sc.name, item["name"] | "", sizeof(sc.name));
        if (sc.name[0] == '\0') {
            continue;
        }

        sc.active   = item["active"] | true;
        sc.priority = item["priority"] | 0;
        sc.on_match = parse_on_match_(item["on_match"] | "stop");
        sc.days     = parse_days_(item["days"] | "always");

        sc.hours_all = true;
        for (uint8_t h = 0; h < PRICE_HOURS; h++) {
            sc.hours[h] = false;
        }
        auto hours = item["hours"].as<JsonArray>();
        if (!hours.isNull() && hours.size() > 0) {
            sc.hours_all = false;
            for (JsonVariantConst h : hours) {
                int hv = h.as<int>();
                if (hv >= 0 && hv < PRICE_HOURS) {
                    sc.hours[hv] = true;
                }
            }
        }

        auto take_opt_any = [](JsonVariantConst v) -> stringPSRAM {
            if (v.isNull()) {
                return {};
            }
            if (v.is<const char *>()) {
                return v.as<const char *>();
            }
            if (v.is<float>() || v.is<int>() || v.is<double>()) {
                char buf[24];
                snprintf(buf, sizeof(buf), "%g", v.as<float>());
                return buf;
            }
            return {};
        };

        sc.price_under     = take_opt_any(item["price_under"]);
        sc.price_over      = take_opt_any(item["price_over"]);
        sc.pct_over_avg    = take_opt_any(item["pct_over_avg"]);
        sc.pct_under_avg   = take_opt_any(item["pct_under_avg"]);
        sc.among_lowest_n  = take_opt_any(item["among_lowest_n"]);
        sc.among_highest_n = take_opt_any(item["among_highest_n"]);

        auto conds = item["conditions"].as<JsonArray>();
        for (const JsonObject c : conds) {
            if (sc.conditions.size() >= MAX_SCENARIO_CONDITIONS) {
                break;
            }
            ScenarioCondition cond;
            cond.entity = c["entity"] | "";
            cond.op     = c["op"] | ">=";
            cond.value  = c["value"] | "";
            if (cond.entity.empty()) {
                continue;
            }
            // compute() would resolve a {"url": ...} entity with a blocking request on every check
            if (cond.entity.find('{') != std::string::npos) {
                EMSESP::logger().warning("Scenario %s: condition dropped, web requests ({...}) aren't allowed in scenarios", sc.name);
                continue;
            }
            sc.conditions.push_back(cond);
        }

        strlcpy(sc.profile, item["profile"] | "", sizeof(sc.profile));
        scenarios.push_back(sc);
    }

    // keep priority order
    scenarios.sort([](const ScenarioItem & a, const ScenarioItem & b) { return a.priority < b.priority; });

    std::lock_guard<std::mutex> lock(scenarios_mutex_);
    scenarioItems_.swap(scenarios);
    return true;
}

void WebPriceService::load_scenarios_() {
#ifndef EMSESP_STANDALONE
    if (!_fs) {
        return;
    }
    JsonFile::recover(*_fs, EMSESP_SCENARIOS_FILE);
    File f = _fs->open(EMSESP_SCENARIOS_FILE, "r");
    if (!f) {
        return;
    }
    JsonDocument doc(PSRAM_DOC);
    if (deserializeJson(doc, f)) {
        f.close();
        return;
    }
    f.close();
    scenarios_from_json_(doc.as<JsonObject>());
#endif
}

void WebPriceService::save_scenarios_() {
#ifndef EMSESP_STANDALONE
    if (!_fs) {
        return;
    }
    JsonDocument doc(PSRAM_DOC);
    JsonObject   root = doc.to<JsonObject>();
    scenarios_to_json_(root);

    if (!JsonFile::write(*_fs, EMSESP_SCENARIOS_FILE, doc)) {
        EMSESP::logger().err("Failed to store the scenarios");
    }
#endif
}

void WebPriceService::load_cache_() {
#ifndef EMSESP_STANDALONE
    if (!_fs) {
        return;
    }
    File f = _fs->open(EMSESP_PRICE_CACHE_FILE, "r");
    if (!f) {
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, f)) {
        f.close();
        return;
    }
    f.close();

    strlcpy(cache_.date, doc["date"] | "", sizeof(cache_.date));
    strlcpy(cache_.region, doc["region"] | "", sizeof(cache_.region));
    if (cache_.region[0] == '\0') {
        // written by a version that didn't store the region, so keep the prices until the first fetch
        strlcpy(cache_.region, settings_->region, sizeof(cache_.region));
    }
    strlcpy(cache_.unit, doc["unit"] | "EUR/MWh", sizeof(cache_.unit));
    cache_.fetched_at = doc["fetched_at"] | 0;
    auto    hours     = doc["hours"].as<JsonArray>();
    uint8_t i         = 0;
    for (JsonVariantConst v : hours) {
        if (i >= PRICE_HOURS) {
            break;
        }
        cache_.hours_mwh[i++] = v.as<float>();
    }
    cache_.valid = (i == PRICE_HOURS && cache_.date[0] != '\0');
#endif
}

void WebPriceService::save_cache_() {
#ifndef EMSESP_STANDALONE
    if (!_fs || !cache_.valid) {
        return;
    }
    JsonDocument doc;
    doc["date"]       = (const char *)cache_.date;
    doc["region"]     = (const char *)cache_.region;
    doc["unit"]       = (const char *)cache_.unit;
    doc["fetched_at"] = cache_.fetched_at;
    JsonArray hours   = doc["hours"].to<JsonArray>();
    char      buf[24];
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        hours.add(serialized(fmt_float_(buf, sizeof(buf), cache_.hours_mwh[h], 3)));
    }
    File f = _fs->open(EMSESP_PRICE_CACHE_FILE, "w");
    if (!f) {
        return;
    }
    serializeJson(doc, f);
    f.close();
#endif
}

void WebPriceService::today_local_(char * buf, size_t len, struct tm * out_tm) {
    time_t    now = time(nullptr);
    struct tm tm_buf;
#ifdef EMSESP_STANDALONE
    gmtime_r(&now, &tm_buf);
#else
    localtime_r(&now, &tm_buf);
#endif
    if (out_tm) {
        *out_tm = tm_buf;
    }
    strftime(buf, len, "%Y-%m-%d", &tm_buf);
}

// prices of another region are never shown or used for the scenarios
bool WebPriceService::cache_usable_() const {
    return cache_.valid && settings_ && !strcmp(cache_.region, settings_->region);
}

bool WebPriceService::settings_changed_() const {
    return settings_ && (settings_->enabled != seen_enabled_ || strcmp(settings_->region, seen_region_) != 0);
}

// a fetch is queued or running, or there are no prices yet because the first fetch after a restart is still to come.
// A saved change counts before the next loop has seen it
bool WebPriceService::fetch_expected_() const {
    if (!settings_ || !settings_->enabled) {
        return false;
    }
    return fetch_pending_ || fetching_ || (settings_changed_() && status() != PriceStatus::Ok) || (!cache_usable_() && last_status_ != PriceStatus::Error);
}

float WebPriceService::display_price(uint8_t hour) const {
    if (!cache_usable_() || hour >= PRICE_HOURS) {
        return NAN;
    }
    float kwh = cache_.hours_mwh[hour] / 1000.0f;
    return kwh * (1.0f + settings_->vat_percent / 100.0f) + settings_->markup;
}

float WebPriceService::average_display() const {
    if (!cache_usable_()) {
        return NAN;
    }
    float sum = 0;
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        sum += display_price(h);
    }
    return sum / PRICE_HOURS;
}

float WebPriceService::min_display() const {
    float m = NAN;
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        float p = display_price(h);
        if (std::isnan(m) || p < m) {
            m = p;
        }
    }
    return m;
}

float WebPriceService::max_display() const {
    float m = NAN;
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        float p = display_price(h);
        if (std::isnan(m) || p > m) {
            m = p;
        }
    }
    return m;
}

uint8_t WebPriceService::rank_of_hour(uint8_t hour) const {
    if (!cache_usable_() || hour >= PRICE_HOURS) {
        return 0;
    }
    float   mine = display_price(hour);
    uint8_t rank = 1;
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        if (h == hour) {
            continue;
        }
        float p = display_price(h);
        if (p < mine || (p == mine && h < hour)) {
            rank++;
        }
    }
    return rank;
}

PriceStatus WebPriceService::status() const {
    if (!settings_ || !settings_->enabled) {
        return PriceStatus::Disabled;
    }
    if (!cache_usable_()) {
        return last_status_ == PriceStatus::Error ? PriceStatus::Error : PriceStatus::Stale;
    }
    char today[12];
    today_local_(today, sizeof(today), nullptr);
    if (strcmp(cache_.date, today) != 0) {
        return PriceStatus::Stale;
    }
    return PriceStatus::Ok;
}

const char * WebPriceService::status_string() const {
    switch (status()) {
    case PriceStatus::Ok:
        return "ok";
    case PriceStatus::Stale:
        return "stale";
    case PriceStatus::Error:
        return "error";
    case PriceStatus::Disabled:
    default:
        return "disabled";
    }
}

bool WebPriceService::parse_optional_float_(const stringPSRAM & s, float & out) {
    if (s.empty()) {
        return false;
    }
    char * end = nullptr;
    out        = strtof(s.c_str(), &end);
    return end != s.c_str();
}

bool WebPriceService::parse_optional_int_(const stringPSRAM & s, int & out) {
    if (s.empty()) {
        return false;
    }
    char * end = nullptr;
    long   v   = strtol(s.c_str(), &end, 10);
    if (end == s.c_str()) {
        return false;
    }
    out = static_cast<int>(v);
    return true;
}

bool WebPriceService::day_ok_(ScenarioDays days, int wday) const {
    // wday: 0=Sun .. 6=Sat
    const bool weekend = (wday == 0 || wday == 6);
    switch (days) {
    case ScenarioDays::Weekdays:
        return !weekend;
    case ScenarioDays::Weekend:
        return weekend;
    case ScenarioDays::Always:
    default:
        return true;
    }
}

bool WebPriceService::hour_ok_(const ScenarioItem & sc, uint8_t hour) const {
    if (sc.hours_all) {
        return true;
    }
    return hour < PRICE_HOURS && sc.hours[hour];
}

bool WebPriceService::conditions_ok_(const ScenarioItem & sc) const {
    for (const ScenarioCondition & c : sc.conditions) {
        std::string val = WebAlertService::resolve_entity(c.entity.c_str());
        if (val.empty()) {
            return false;
        }
        char *  endv = nullptr;
        char *  endt = nullptr;
        float   fv   = strtof(val.c_str(), &endv);
        float   tv   = strtof(c.value.c_str(), &endt);
        bool    vn   = endv && endv != val.c_str();
        bool    tn   = endt && endt != c.value.c_str();
        AlertOp op   = WebAlertService::parse_op(c.op.c_str());
        if (vn && tn) {
            switch (op) {
            case AlertOp::LT:
                if (!(fv < tv))
                    return false;
                break;
            case AlertOp::LE:
                if (!(fv <= tv))
                    return false;
                break;
            case AlertOp::GT:
                if (!(fv > tv))
                    return false;
                break;
            case AlertOp::GE:
                if (!(fv >= tv))
                    return false;
                break;
            case AlertOp::EQ:
                if (fabsf(fv - tv) > 0.01f)
                    return false;
                break;
            case AlertOp::NE:
                if (fabsf(fv - tv) <= 0.01f)
                    return false;
                break;
            }
        } else {
            auto lv = Helpers::toLower(val.c_str());
            auto lt = Helpers::toLower(c.value.c_str());
            if (op == AlertOp::EQ) {
                if (lv != lt)
                    return false;
            } else if (op == AlertOp::NE) {
                if (lv == lt)
                    return false;
            } else {
                return false;
            }
        }
    }
    return true;
}

bool WebPriceService::match_scenario_(const ScenarioItem & sc, uint8_t hour, float price_kwh, float avg_kwh, uint8_t rank) const {
    float f;
    int   n;
    if (parse_optional_float_(sc.price_under, f) && !(price_kwh < f)) {
        return false;
    }
    if (parse_optional_float_(sc.price_over, f) && !(price_kwh > f)) {
        return false;
    }
    if (parse_optional_float_(sc.pct_over_avg, f) && !(price_kwh > avg_kwh * (1.0f + f / 100.0f))) {
        return false;
    }
    if (parse_optional_float_(sc.pct_under_avg, f) && !(price_kwh < avg_kwh * (1.0f - f / 100.0f))) {
        return false;
    }
    if (parse_optional_int_(sc.among_lowest_n, n) && !(rank >= 1 && rank <= static_cast<uint8_t>(n))) {
        return false;
    }
    if (parse_optional_int_(sc.among_highest_n, n) && !(rank >= (PRICE_HOURS - n + 1))) {
        return false;
    }
    return conditions_ok_(sc);
}

const ScenarioItem * WebPriceService::pick_winner_(const ScenarioList & scenarios, uint8_t hour, float price_kwh, float avg_kwh, uint8_t rank, int wday) const {
    const ScenarioItem * winner = nullptr;
    for (const ScenarioItem & sc : scenarios) {
        if (!sc.active) {
            continue;
        }
        if (!day_ok_(sc.days, wday) || !hour_ok_(sc, hour)) {
            continue;
        }
        if (!match_scenario_(sc, hour, price_kwh, avg_kwh, rank)) {
            continue;
        }
        winner = &sc;
        if (sc.on_match == ScenarioOnMatch::Stop) {
            break;
        }
    }
    return winner;
}

// 24 hourly averages by local hour, so 15-min markets work too. The day the clocks go forward has no
// prices for one hour, which then takes the price of the hour before
bool WebPriceService::fold_hours(JsonArrayConst prices, JsonArrayConst times, float * hours_mwh) {
    float   sums[PRICE_HOURS]   = {};
    uint8_t counts[PRICE_HOURS] = {};
    size_t  n                   = prices.size();
    for (size_t i = 0; i < n; i++) {
        int hour = -1;
        if (!times.isNull() && i < times.size()) {
            time_t    ts = times[i].as<long>();
            struct tm tm_buf;
            localtime_r(&ts, &tm_buf);
            hour = tm_buf.tm_hour;
        } else {
            // evenly spaced across the day
            hour = static_cast<int>((i * PRICE_HOURS) / n);
        }
        if (hour < 0 || hour >= PRICE_HOURS) {
            continue;
        }
        sums[hour] += prices[i].as<float>();
        counts[hour]++;
    }

    int missing = -1;
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        if (counts[h] == 0) {
            if (missing >= 0) {
                return false;
            }
            missing = h;
            continue;
        }
        hours_mwh[h] = sums[h] / counts[h];
    }
    if (missing >= 0) {
        hours_mwh[missing] = hours_mwh[missing > 0 ? missing - 1 : 1];
    }
    return true;
}

// gets today's prices for the region into day. Writes nothing else, so it can run in the command worker task
bool WebPriceService::download_(const char * region, PriceDay & day) {
    char today[12];
    today_local_(today, sizeof(today), nullptr);
    strlcpy(day.region, region, sizeof(day.region)); // also when it fails, finish_fetch_() needs it

#ifdef EMSESP_STANDALONE
    // deterministic fixture for native builds
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        day.hours_mwh[h] = 20.0f + static_cast<float>((h * 7) % 40);
    }
    strlcpy(day.unit, "EUR/MWh", sizeof(day.unit));
#else
    char url[160];
    snprintf(url, sizeof(url), "%s/price?bzn=%s&start=%s&end=%s", PRICE_API_HOST, region, today, today);

    std::string  result;
    JsonDocument hdr;
    std::string  reason;
    auto         http_code = HttpClient::request(url, "GET", "", hdr.as<JsonObjectConst>(), result, PRICE_API_ROOT_CA, &reason);

    // the Web UI names the server, so an outage there isn't taken for a problem of the gateway
    const char * host = PRICE_API_HOST + strlen("https://");
    if (http_code == 404) {
        // energy-charts answers 404 when the day's prices for the zone aren't published yet
        snprintf(day.error, sizeof(day.error), "no prices for %s on %s yet (%s)", region, today, host);
        return false;
    }
    if (http_code != 200) {
        if (http_code == 0) {
            snprintf(day.error, sizeof(day.error), "no connection or no answer (%s)", host);
        } else {
            snprintf(day.error, sizeof(day.error), "HTTP %d%s%.40s (%s)", http_code, reason.empty() ? "" : " ", reason.c_str(), host);
        }
        return false;
    }

    JsonDocument doc(PSRAM_DOC);
    if (deserializeJson(doc, result)) {
        snprintf(day.error, sizeof(day.error), "JSON parse error (%s)", host);
        return false;
    }

    JsonArrayConst prices = doc["price"].as<JsonArrayConst>();
    if (prices.isNull() || prices.size() == 0) {
        snprintf(day.error, sizeof(day.error), "empty price array (%s)", host);
        return false;
    }

    if (!fold_hours(prices, doc["unix_seconds"].as<JsonArrayConst>(), day.hours_mwh)) {
        snprintf(day.error, sizeof(day.error), "hours are missing (%s)", host);
        return false;
    }
    strlcpy(day.unit, doc["unit"] | "EUR/MWh", sizeof(day.unit));
#endif
    strlcpy(day.date, today, sizeof(day.date));
    day.fetched_at = static_cast<uint32_t>(time(nullptr));
    day.valid      = true;
    return true;
}

void WebPriceService::download(const char * region) {
    PriceDay day;
    bool     ok = download_(region, day);

    std::lock_guard<std::mutex> lock(download_mutex_);
    download_day_  = day;
    download_ok_   = ok;
    download_done_ = true;
}

// the download blocks for up to the HTTP timeouts, so it runs in the command worker task when there is one
void WebPriceService::start_fetch_(uint32_t now) {
    // the region can be changed from the Web UI while the request runs
    char region[sizeof(cache_.region)];
    strlcpy(region, settings_->region, sizeof(region));
    today_local_(fetch_date_, sizeof(fetch_date_), nullptr);

    if (!WebCommandService::hasWorker()) {
        PriceDay day;
        bool     ok = download_(region, day);
        finish_fetch_(ok, day, now);
        return;
    }

    if (EMSESP::webCommandService.queuePriceFetch(region)) {
        fetching_ = true;
    } else {
        next_auto_fetch_ms_ = now + PRICE_QUEUE_RETRY_MS; // the worker's queue is full
    }
}

void WebPriceService::finish_fetch_(bool ok, const PriceDay & day, uint32_t now) {
    next_auto_fetch_ms_ = ok ? 0 : now + PRICE_RETRY_INTERVAL; // the prices of a day don't change, loop() sees the next day
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        // the region can have changed during the download, its error says nothing about the new one
        strlcpy(last_error_, strcmp(day.region, settings_->region) ? "" : day.error, sizeof(last_error_));
        if (ok) {
            cache_ = day;
        }
    }
    fetching_ = false; // after the result is stored, as the Web UI stops asking then
    if (!ok) {
        last_status_ = PriceStatus::Error;
        EMSESP::logger().warning("Spot Price fetch failed: %s", day.error);
        return;
    }
    last_status_ = PriceStatus::Ok;
    save_cache_();
    EMSESP::logger().info("Spot Price: fetched %s (%s)", cache_.date, cache_.region);
    evaluate_now(false);
    publish();
}

bool WebPriceService::evaluate_now(bool force_apply) {
    if (!settings_ || !settings_->enabled) {
        return false;
    }
    if (status() != PriceStatus::Ok) {
        return false;
    }

    struct tm tm_now;
    char      today[12];
    today_local_(today, sizeof(today), &tm_now);
    uint8_t hour  = static_cast<uint8_t>(tm_now.tm_hour);
    float   price = display_price(hour);
    float   avg   = average_display();
    uint8_t rank  = rank_of_hour(hour);

    // a copy, as the conditions may resolve entities slowly and the web task may save the scenarios meanwhile
    const ScenarioList   scenarios = scenarios_copy_();
    const ScenarioItem * winner    = pick_winner_(scenarios, hour, price, avg, rank, tm_now.tm_wday);
    if (!winner) {
        // nothing matched: the check itself succeeded, there is nothing to apply. The next match applies its profile again
        std::lock_guard<std::mutex> lock(state_mutex_);
        last_scenario_[0] = '\0';
        last_profile_[0]  = '\0';
        return true;
    }

    bool same = (strcmp(last_scenario_, winner->name) == 0 && strcmp(last_profile_, winner->profile) == 0);
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        strlcpy(last_scenario_, winner->name, sizeof(last_scenario_));
        strlcpy(last_profile_, winner->profile, sizeof(last_profile_));
    }
    last_eval_hour_ = static_cast<int8_t>(hour);

    if (same && !force_apply) {
        return true;
    }

    bool apply = force_apply || !settings_->shadow;
    if (settings_->shadow && !force_apply) {
        EMSESP::logger().info("Spot Price shadow: hour %u → scenario '%s' profile '%s'", hour, winner->name, winner->profile);
        return true;
    }

    if (apply && winner->profile[0]) {
        if (!EMSESP::webProfileService.exists(winner->profile)) {
            EMSESP::logger().warning("Spot Price: scenario '%s' profile '%s' not found", winner->name, winner->profile);
            return true;
        }
        EMSESP::logger().info("Spot Price: hour %u → scenario '%s' applying profile '%s'", hour, winner->name, winner->profile);
        return EMSESP::webProfileService.dispatchProfile(winner->profile);
    }
    return true;
}

void WebPriceService::preview(JsonObject out) const {
    char      date[sizeof(cache_.date)];
    struct tm tm_now;
    today_local_(date, sizeof(date), &tm_now);

    // conditions are checked without the lock, they may read price/... (which locks) or wait for the device lock
    bool    usable = false;
    float   avg    = 0;
    float   prices[PRICE_HOURS];
    uint8_t ranks[PRICE_HOURS];
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        usable = cache_usable_();
        if (usable) {
            strlcpy(date, cache_.date, sizeof(date));
            avg = average_display();
            for (uint8_t h = 0; h < PRICE_HOURS; h++) {
                prices[h] = display_price(h);
                ranks[h]  = rank_of_hour(h);
            }
        }
    }
    out["date"] = date;

    JsonArray hours = out["hours"].to<JsonArray>();
    if (!usable) {
        return;
    }

    const ScenarioList scenarios = scenarios_copy_();
    for (uint8_t h = 0; h < PRICE_HOURS; h++) {
        float                price  = prices[h];
        uint8_t              rank   = ranks[h];
        const ScenarioItem * winner = pick_winner_(scenarios, h, price, avg, rank, tm_now.tm_wday);
        JsonObject           row    = hours.add<JsonObject>();
        char                 buf[24];
        row["hour"]  = h;
        row["price"] = serialized(fmt_float_(buf, sizeof(buf), price, 4));
        if (winner) {
            row["scenario"] = (const char *)winner->name;
            row["profile"]  = (const char *)winner->profile;
        } else {
            row["scenario"] = nullptr;
            row["profile"]  = nullptr;
        }
    }
}

void WebPriceService::fill_price_json_(JsonObject out) const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    out["enabled"]       = settings_ ? settings_->enabled : false;
    out["status"]        = status_string();
    out["region"]        = settings_ ? (const char *)settings_->region : "";
    out["currency"]      = settings_ ? (const char *)settings_->currency : "EUR";
    out["provider"]      = settings_ ? (const char *)settings_->provider : "energy-charts";
    out["shadow"]        = settings_ ? settings_->shadow : false;
    out["date"]          = cache_usable_() ? (const char *)cache_.date : "";
    out["unit"]          = "per_kWh";
    out["fetched_at"]    = cache_usable_() ? cache_.fetched_at : 0;
    out["last_scenario"] = (const char *)last_scenario_;
    out["last_profile"]  = (const char *)last_profile_;

    if (cache_usable_()) {
        struct tm tm_now;
        char      today[12];
        char      buf[24];
        today_local_(today, sizeof(today), &tm_now);
        uint8_t hour   = static_cast<uint8_t>(tm_now.tm_hour);
        out["current"] = serialized(fmt_float_(buf, sizeof(buf), display_price(hour), 4));
        out["average"] = serialized(fmt_float_(buf, sizeof(buf), average_display(), 4));
        out["min"]     = serialized(fmt_float_(buf, sizeof(buf), min_display(), 4));
        out["max"]     = serialized(fmt_float_(buf, sizeof(buf), max_display(), 4));
        out["rank"]    = rank_of_hour(hour);
        if (hour + 1 < PRICE_HOURS) {
            out["next"] = serialized(fmt_float_(buf, sizeof(buf), display_price(hour + 1), 4));
        } else {
            out["next"] = nullptr;
        }
        JsonArray hours = out["hours"].to<JsonArray>();
        for (uint8_t h = 0; h < PRICE_HOURS; h++) {
            hours.add(serialized(fmt_float_(buf, sizeof(buf), display_price(h), 4)));
        }
    }
}

void WebPriceService::loop() {
    if (!settings_) {
        return;
    }

    uint32_t now = uuid::get_uptime();

    // get the prices right away when Spot Price was turned on or the region changed, unless today's prices are cached
    if (settings_changed_()) {
        seen_enabled_ = settings_->enabled;
        strlcpy(seen_region_, settings_->region, sizeof(seen_region_));
        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            last_error_[0] = '\0'; // it was about the old settings
        }
        if (status() == PriceStatus::Ok) {
            last_eval_hour_     = -1; // evaluate the scenarios now
            next_auto_fetch_ms_ = 0;
        } else {
            fetch_pending_ = settings_->enabled;
        }
    }

    // a download in the command worker has finished
    bool     done = false, ok = false;
    PriceDay day;
    {
        std::lock_guard<std::mutex> lock(download_mutex_);
        if (download_done_) {
            done           = true;
            ok             = download_ok_;
            day            = download_day_;
            download_done_ = false;
        }
    }
    if (done) {
        finish_fetch_(ok, day, now);
    }

    // a new day: get its prices now as nothing else fetches after a successful download
    struct tm tm_now;
    char      today[12];
    today_local_(today, sizeof(today), &tm_now);
    if (settings_->enabled && cache_usable_() && strcmp(cache_.date, today) != 0 && strcmp(fetch_date_, today) != 0 && now >= PRICE_BOOT_DELAY_MS) {
        fetch_pending_ = true;
    }

    if (settings_->enabled && !fetching_ && (fetch_pending_ || (next_auto_fetch_ms_ && (int32_t)(now - next_auto_fetch_ms_) >= 0))) {
        fetch_pending_ = false;
        start_fetch_(now);
    }

    const uint8_t run = run_pending_.exchange(0); // a run that can't happen now is dropped, not applied hours later
    if (!settings_->enabled || status() != PriceStatus::Ok) {
        return;
    }

    if (tm_now.tm_hour != last_eval_hour_ || run) {
        last_eval_hour_ = static_cast<int8_t>(tm_now.tm_hour); // gate before evaluate so a miss doesn't re-publish every loop
        evaluate_now(run == 2);
        publish();
    }
}

void WebPriceService::publish(const bool force) {
    if (!Mqtt::enabled() || !settings_ || !settings_->enabled) {
        return;
    }
    if (force && !EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM)) {
        return;
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output = doc.to<JsonObject>();
    fill_price_json_(output);
    output.remove("hours");

    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    snprintf(topic, sizeof(topic), "%s_data", F_(price));
    Mqtt::queue_publish(topic, output);
}

bool WebPriceService::get_value_info(JsonObject output, const char * cmd) {
    if (!strlen(cmd) || !strcmp(cmd, F_(values))) {
        fill_price_json_(output);
        output.remove("hours");
        return true;
    }
    if (!strcmp(cmd, F_(info)) || !strcmp(cmd, F_(entities))) {
        fill_price_json_(output);
        return true;
    }
    // single field, optionally with an attribute like price/current/value from compute()
    const char * attribute_s = Command::get_attribute(cmd);
    JsonDocument tmp(PSRAM_DOC);
    JsonObject   all = tmp.to<JsonObject>();
    fill_price_json_(all);
    if (all[cmd].is<JsonVariantConst>()) {
        output["value"] = all[cmd];
        return Command::get_attribute(output, cmd, attribute_s);
    }
    return false;
}

void WebPriceService::handleScenarios(AsyncWebServerRequest * request, JsonVariant json) {
    if (request->method() == HTTP_POST) {
        if (!json.is<JsonObject>()) {
            request->send(400);
            return;
        }
        scenarios_from_json_(json.as<JsonObject>());
        save_scenarios_();
    }

    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();
    scenarios_to_json_(root);
    response->setLength();
    request->send(response);
}

void WebPriceService::handlePriceGet(AsyncWebServerRequest * request) {
    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();
    fill_price_json_(root);
    root["fetching"] = fetch_expected_(); // the Web UI waits for this
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        if (settings_ && settings_->enabled && last_error_[0]) {
            root["error"] = last_error_; // copied, as it can change while the response is sent
        }
    }
    response->setLength();
    request->send(response);
}

void WebPriceService::handleFetch(AsyncWebServerRequest * request, JsonVariant) {
    fetch_pending_ = true;
    request->send(200);
}

void WebPriceService::handlePreview(AsyncWebServerRequest * request, JsonVariant) {
    auto *     response = new PsramAsyncJsonResponse(false);
    JsonObject root     = response->getRoot();
    preview(root);
    response->setLength();
    request->send(response);
}

void WebPriceService::handleRun(AsyncWebServerRequest * request, JsonVariant json) {
    bool force = false;
    if (json.is<JsonObject>()) {
        force = json.as<JsonObjectConst>()["force"] | false;
    }
    // scenarios apply profiles and read devices, the main loop runs them
    bool ok = settings_ && settings_->enabled && status() == PriceStatus::Ok;
    if (ok) {
        run_pending_ = force ? 2 : 1;
    }
    request->send(ok ? 200 : 409);
}

} // namespace emsesp

#endif // !NO_EMSESP_FEATURE_PRICE
