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

#include "settings_secrets.h"
#include "emsesp.h"
#include "shuntingYard.h"

#include <functional>

namespace emsesp {

struct SecretField {
    const char * section;
    const char * field;
};

static constexpr SecretField SECRET_FIELDS[] = {
    {"Network", "password"},
    {"AP", "password"},
    {"MQTT", "password"},
    {"Security", "jwt_secret"},
    {"Settings", "email_pass"},
    {"Alerts", "webhook_url"},
    {"Alerts", "webhook_token"},
    {"Alerts", "webhook_user"},
};

// secrets inside arrays: the array, the field that identifies an entry, and the secret field
struct SecretListField {
    const char * section;
    const char * list;
    const char * id;
    const char * field;
};

static constexpr SecretListField SECRET_LIST_FIELDS[] = {
    {"Security", "users", "username", "password"},
    {"Security", "api_keys", "id", "hash"},
    {"Modules", "modules", "key", "license"},
};

// lists whose string fields may hold {"url":...} lookups with request headers
struct UrlList {
    const char * section;
    const char * list;
    const char * fields[3];
    const char * steps; // the fields are in this list of each entry, matched by position
};

static constexpr UrlList URL_LISTS[] = {
    {"Commands", "commands", {"cmd", "value", nullptr}, nullptr},
    {"Schedule", "schedule", {"time", nullptr, nullptr}, nullptr}, // its commands moved to Commands
    {"Profiles", "profiles", {"cmd", "value", nullptr}, "steps"},
};

// the header key, in any letter case, as compute() accepts
static std::string header_key(JsonObject block) {
    for (JsonPair p : block) {
        if (!strcasecmp(p.key().c_str(), "header")) {
            return p.key().c_str();
        }
    }
    return {};
}

// rewrites a JSON block in place when fn changed it
static bool each_url_block(std::string & text, const std::function<bool(JsonObject, size_t)> & fn) {
    bool changed = false;
    each_json_block(text, [&](JsonObject block, size_t index, std::optional<std::string> & replacement) {
        if (fn(block, index)) {
            replacement.emplace();
            serializeJson(block, *replacement);
            changed = true;
        }
        return true;
    });
    return changed;
}

void SettingsSecrets::redact(const char * section, JsonObject settings) {
    for (const auto & s : SECRET_FIELDS) {
        if (!strcmp(section, s.section)) {
            settings.remove(s.field);
        }
    }

    for (const auto & s : SECRET_LIST_FIELDS) {
        if (!strcmp(section, s.section)) {
            JsonArray list = settings[s.list];
            for (JsonObject entry : list) {
                entry.remove(s.field);
            }
        }
    }

    // URL lookups keep their request headers, often an Authorization token, inside these strings
    for (const auto & l : URL_LISTS) {
        if (strcmp(section, l.section)) {
            continue;
        }
        auto redact_row = [&l](JsonObject row) {
            for (const char * field : l.fields) {
                if (!field) {
                    continue;
                }
                std::string text = row[field] | "";
                if (each_url_block(text, [](JsonObject block, size_t) {
                        const std::string key = header_key(block);
                        block.remove(key);
                        return !key.empty();
                    })) {
                    row[field] = text;
                }
            }
        };
        JsonArray list = settings[l.list];
        for (JsonObject entry : list) {
            if (!l.steps) {
                redact_row(entry);
                continue;
            }
            JsonArray steps = entry[l.steps];
            for (JsonObject step : steps) {
                redact_row(step);
            }
        }
    }
}

void SettingsSecrets::merge(const char * section, JsonObject restored, JsonObjectConst current) {
    for (const auto & s : SECRET_FIELDS) {
        if (!strcmp(section, s.section) && !restored[s.field].is<JsonVariantConst>() && current[s.field].is<JsonVariantConst>()) {
            restored[s.field] = current[s.field];
        }
    }

    for (const auto & s : SECRET_LIST_FIELDS) {
        if (strcmp(section, s.section)) {
            continue;
        }

        JsonArray      list         = restored[s.list];
        JsonArrayConst current_list = current[s.list];
        for (JsonObject entry : list) {
            if (entry[s.field].is<JsonVariantConst>()) {
                continue; // backup made with secrets, or from a version without redaction
            }

            const char * id = entry[s.id] | "";
            for (JsonObjectConst existing : current_list) {
                if (!strcmp(id, existing[s.id] | "") && existing[s.field].is<JsonVariantConst>()) {
                    entry[s.field] = existing[s.field];
                    break;
                }
            }

            if (!entry[s.field].is<JsonVariantConst>()) {
                // an empty password never authenticates, an admin has to set one
                entry[s.field] = "";
                EMSESP::logger().warning("Restore: no %s for '%s' in the backup, set it after restarting", s.field, id);
            }
        }
    }

    // put back the headers of URL lookups, matched by the entry name, the position of the lookup in the string and its URL,
    // so a token is never sent to another server
    struct Header {
        std::string url, key, value;
    };
    for (const auto & l : URL_LISTS) {
        if (strcmp(section, l.section)) {
            continue;
        }
        auto merge_row = [&l](JsonObject entry, JsonObjectConst existing) {
            for (const char * field : l.fields) {
                if (!field) {
                    continue;
                }
                std::vector<Header> headers;
                std::string         current_text = existing[field] | "";
                each_url_block(current_text, [&](JsonObject block, size_t) {
                    Header h{block["url"] | "", header_key(block), {}};
                    if (!h.key.empty()) {
                        serializeJson(block[h.key], h.value);
                    }
                    headers.push_back(h);
                    return false;
                });

                std::string text = entry[field] | "";
                if (each_url_block(text, [&](JsonObject block, size_t i) {
                        if (i >= headers.size() || headers[i].key.empty() || !header_key(block).empty() || headers[i].url != (block["url"] | "")) {
                            return false;
                        }
                        JsonDocument header;
                        deserializeJson(header, headers[i].value);
                        block[headers[i].key] = header;
                        return true;
                    })) {
                    entry[field] = text;
                }
            }
        };
        JsonArray list = restored[l.list];
        for (JsonObject entry : list) {
            const char * name = entry["name"] | "";
            if (!*name) {
                continue;
            }
            for (JsonObjectConst existing : current[l.list].as<JsonArrayConst>()) {
                if (strcmp(name, existing["name"] | "")) {
                    continue;
                }
                if (!l.steps) {
                    merge_row(entry, existing);
                    break;
                }
                JsonArrayConst existing_steps = existing[l.steps];
                size_t         i              = 0;
                JsonArray      steps          = entry[l.steps];
                for (JsonObject step : steps) {
                    if (i >= existing_steps.size()) {
                        break;
                    }
                    merge_row(step, existing_steps[i++]);
                }
                break;
            }
        }
    }
}

bool SettingsSecrets::is_private_nvs_key(const char * key) {
    if (!strcmp(key, EMSESP_NVS_JWT_KEY) || !strcmp(key, EMSESP_NVS_TOKENS_RESET) || !strcmp(key, EMSESP_NVS_GATEWAY_CERT)) {
        return true;
    }
    // the version and install date ("d_" prefix) of each firmware partition describe this board's flash, not the settings
    const char * label = strncmp(key, "d_", 2) ? key : key + 2;
    for (const char * part : {"app0", "app1", "boot", "factory"}) {
        if (!strcmp(label, part)) {
            return true;
        }
    }
    return false;
}

} // namespace emsesp
