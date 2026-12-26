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

namespace emsesp {

WebCustomEntityService::WebCustomEntityService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager)
    : _httpEndpoint(WebCustomEntity::read, WebCustomEntity::update, this, server, EMSESP_CUSTOMENTITY_SERVICE_PATH, securityManager, AuthenticationPredicates::IS_ADMIN)
    , _fsPersistence(WebCustomEntity::read, WebCustomEntity::update, this, fs, EMSESP_CUSTOMENTITY_FILE) {
}

// load the settings when the service starts
void WebCustomEntityService::begin() {
    _fsPersistence.readFromFS();
    // save a local pointer to the item list
    EMSESP::webCustomEntityService.read([&](WebCustomEntity & webEntity) { customEntityItems_ = &webEntity.customEntityItems; });
    EMSESP::logger().info("Starting Custom Entity service");
    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    snprintf(topic, sizeof(topic), "%s/#", F_(custom));
    Mqtt::subscribe(EMSdevice::DeviceType::CUSTOM, topic);
}

// this creates the entity file, saving it to the FS
// and also calls when the Custom Entity web page is refreshed
void WebCustomEntity::read(WebCustomEntity & webEntity, JsonObject root) {
    JsonArray entity  = root["entities"].to<JsonArray>();
    uint8_t   counter = 0;
    for (CustomEntityItem & entityItem : webEntity.customEntityItems) {
        JsonObject ei    = entity.add<JsonObject>();
        ei["id"]         = counter++; // id is only used to render the table and must be unique
        ei["ram"]        = entityItem.ram;
        ei["device_id"]  = entityItem.device_id;
        ei["type_id"]    = entityItem.type_id;
        ei["offset"]     = entityItem.offset;
        ei["factor"]     = entityItem.factor;
        ei["name"]       = (const char *)entityItem.name;
        ei["uom"]        = entityItem.value_type == DeviceValueType::BOOL ? 0 : entityItem.uom;
        ei["value_type"] = entityItem.value_type;
        ei["writeable"]  = entityItem.writeable;
        ei["hide"]       = entityItem.hide;
        EMSESP::webCustomEntityService.render_value(ei, entityItem, true, true);
    }
}

// call on initialization and also when the Entity web page is updated/saved
// this loads the data into the internal class
StateUpdateResult WebCustomEntity::update(JsonObject root, WebCustomEntity & webCustomEntity) {
    // reset everything to start fresh
    Command::erase_device_commands(EMSdevice::DeviceType::CUSTOM);
    for (CustomEntityItem & entityItem : webCustomEntity.customEntityItems) {
        if (entityItem.raw) {
            delete[] entityItem.raw;
        }

        if (entityItem.ram == 2) { // NVS
            const auto key = Helpers::nvs_key('c', entityItem.name);
            if (EMSESP::nvs_.isKey(key.c_str())) {
                EMSESP::nvs_.remove(key.c_str());
            }
        }
    }

    const auto old_items = std::move(webCustomEntity.customEntityItems);
    webCustomEntity.customEntityItems.clear();
    EMSESP::webCustomEntityService.ha_reset();

    // rebuild the list
    if (root["entities"].is<JsonArray>()) {
        auto entities = root["entities"].as<JsonArray>();
        for (const JsonObject ei : entities) {
            auto entityItem       = CustomEntityItem();
            entityItem.ram        = ei["ram"];
            entityItem.device_id  = ei["device_id"]; // send as numeric, will be converted to string in web
            entityItem.type_id    = ei["type_id"];
            entityItem.offset     = ei["offset"];
            entityItem.factor     = ei["factor"];
            entityItem.uom        = ei["uom"];
            entityItem.value_type = ei["value_type"];
            entityItem.writeable  = ei["writeable"];
            entityItem.hide       = ei["hide"] | false;
            strlcpy(entityItem.name, ei["name"] | "", sizeof(entityItem.name));
            if (!ei["value"].isNull()) {
                entityItem.data = ei["value"].as<std::string>().c_str();
            } else if (entityItem.ram > 0) {
                // no value means unchanged, it may be newer than what the sender has seen
                for (const auto & old : old_items) {
                    if (old.ram > 0 && !strcmp(old.name, entityItem.name)) {
                        entityItem.data = old.data;
                    }
                }
            }
            if (entityItem.ram > 0) {
                entityItem.device_id  = 0;
                entityItem.type_id    = 0;
                entityItem.value_type = DeviceValueType::STRING;
                entityItem.writeable  = true;
            }

            entityItem.raw = nullptr;
            if (entityItem.ram == 0 && entityItem.value_type == DeviceValueType::STRING) {
                // the length in bytes, the Web UI's limit isn't checked by the API or a restored backup
                entityItem.factor = std::min(std::max(std::round(entityItem.factor), 1.0), 255.0);
                entityItem.raw    = new uint8_t[(size_t)entityItem.factor + 1](); // zeroed, the value can arrive in parts
                entityItem.data   = "";
                entityItem.uom    = 0;
            } else if (entityItem.value_type == DeviceValueType::BOOL) {
                entityItem.value = EMS_VALUE_DEFAULT_BOOL;
                entityItem.uom   = 0;
            } else if (entityItem.value_type == DeviceValueType::INT8) {
                entityItem.value = EMS_VALUE_DEFAULT_INT8;
            } else if (entityItem.value_type == DeviceValueType::UINT8) {
                entityItem.value = EMS_VALUE_DEFAULT_UINT8;
            } else if (entityItem.value_type == DeviceValueType::INT16) {
                entityItem.value = EMS_VALUE_DEFAULT_INT16;
            } else if (entityItem.value_type == DeviceValueType::UINT16) {
                entityItem.value = EMS_VALUE_DEFAULT_UINT16;
            } else if (entityItem.value_type == DeviceValueType::UINT24 || entityItem.value_type == DeviceValueType::TIME
                       || entityItem.value_type == DeviceValueType::UINT32) {
                entityItem.value = EMS_VALUE_DEFAULT_UINT24;
            }

            if (entityItem.factor == 0) {
                entityItem.factor = 1;
            }

            if (entityItem.ram == 2) { // NVS
                const auto key = Helpers::nvs_key('c', entityItem.name);
                if (EMSESP::nvs_.isKey(key.c_str())) {
                    entityItem.data = EMSESP::nvs_.getString(key.c_str()).c_str();
                }
            }

            webCustomEntity.customEntityItems.push_back(entityItem); // add to list

            if (entityItem.writeable && entityItem.name[0] != '\0') {
                Command::add(
                    EMSdevice::DeviceType::CUSTOM,
                    webCustomEntity.customEntityItems.back().name,
                    [name = std::string(webCustomEntity.customEntityItems.back().name)](const char * value, const int8_t id, JsonObject) {
                        return EMSESP::webCustomEntityService.command_setvalue(value, id, name.c_str());
                    },
                    FL_(entity_cmd),
                    CommandFlag::ADMIN_ONLY);
            }
        }
    }

    return StateUpdateResult::CHANGED;
}

// set value by api command
// false for entities that only live in RAM or NVS
bool WebCustomEntityService::writes_to_bus(const char * name) {
    bool to_bus = false;
    read([&](WebCustomEntity & webEntity) {
        for (const CustomEntityItem & entityItem : webEntity.customEntityItems) {
            if (Helpers::toLower(entityItem.name) == Helpers::toLower(name)) {
                to_bus = entityItem.ram == 0;
                return;
            }
        }
    });
    return to_bus;
}

// false until a number or bool has been received
static bool has_number(const CustomEntityItem & entity) {
    switch (entity.value_type) {
    case DeviceValueType::BOOL:
        return (uint8_t)entity.value != EMS_VALUE_BOOL_NOTSET;
    case DeviceValueType::INT8:
        return (int8_t)entity.value != EMS_VALUE_INT8_NOTSET;
    case DeviceValueType::UINT8:
        return (uint8_t)entity.value != EMS_VALUE_UINT8_NOTSET;
    case DeviceValueType::INT16:
        return (int16_t)entity.value != EMS_VALUE_INT16_NOTSET;
    case DeviceValueType::UINT16:
        return (uint16_t)entity.value != EMS_VALUE_UINT16_NOTSET;
    case DeviceValueType::UINT24:
    case DeviceValueType::TIME:
    case DeviceValueType::UINT32:
        return entity.value != EMS_VALUE_UINT24_NOTSET;
    default:
        return false;
    }
}

// RAM and NVS entities are stored as text, true if that text is one number
static bool is_numeric_text(const CustomEntityItem & entity) {
    char * end = nullptr;
    strtod(entity.data.c_str(), &end);
    return entity.ram > 0 && end != entity.data.c_str() && *end == '\0';
}

// bytes the entity takes in its telegram: BOOL, INT8, UINT8, INT16, UINT16, UINT24, TIME, UINT32, and a raw string its factor
static uint8_t value_length(const CustomEntityItem & entity) {
    static constexpr uint8_t len[] = {1, 1, 1, 2, 2, 3, 3, 4};
    if (entity.value_type == DeviceValueType::STRING) {
        return static_cast<uint8_t>(entity.factor);
    }
    const auto type = static_cast<uint8_t>(entity.value_type); // a negative type falls back to 1
    return type < sizeof(len) ? len[type] : 1;
}

// unscaled range of a numeric bus entity, limited to what command_setvalue can write (max 3 bytes)
bool WebCustomEntityService::get_raw_min_max(CustomEntityItem const & entity, int32_t & min, int32_t & max) {
    if (entity.ram > 0) {
        return false;
    }

    switch (entity.value_type) {
    case DeviceValueType::INT8:
        min = INT8_MIN;
        max = INT8_MAX;
        return true;
    case DeviceValueType::UINT8:
        min = 0;
        max = UINT8_MAX;
        return true;
    case DeviceValueType::INT16:
        min = INT16_MIN;
        max = INT16_MAX;
        return true;
    case DeviceValueType::UINT16:
        min = 0;
        max = UINT16_MAX;
        return true;
    case DeviceValueType::UINT24:
    case DeviceValueType::TIME:
    case DeviceValueType::UINT32:
        min = 0;
        max = 0xFFFFFF;
        return true;
    default:
        return false;
    }
}

// range scaled with the factor, as shown in the web and HA
bool WebCustomEntityService::get_min_max(CustomEntityItem const & entity, double & min, double & max) {
    int32_t raw_min, raw_max;
    if (!get_raw_min_max(entity, raw_min, raw_max)) {
        return false;
    }

    min = Helpers::transformNumFloat(entity.factor * raw_min);
    max = Helpers::transformNumFloat(entity.factor * raw_max);
    if (min > max) {
        std::swap(min, max);
    }

    return true;
}

bool WebCustomEntityService::command_setvalue(const char * value, const int8_t id, const char * name) {
    // don't write if there is no value, to prevent setting an empty value by mistake when parsing attributes
    if (value == nullptr || !strlen(value)) {
#if defined(EMSESP_DEBUG)
        EMSESP::logger().debug("can't set empty value!");
#endif
        return false;
    }

    // the scheduler is told after the lock is released, so the locks are never taken in opposite orders
    char changed[COMMAND_MAX_LENGTH] = "";
    bool ok                          = false;
    read([&](WebCustomEntity & webEntity) { ok = setvalue_(webEntity, value, name, changed, sizeof(changed)); });
    if (changed[0]) {
        EMSESP::webSchedulerService.onChange(changed);
    }
    return ok;
}

bool WebCustomEntityService::setvalue_(WebCustomEntity & webEntity, const char * value, const char * name, char * changed, size_t changed_len) {
    for (CustomEntityItem & entityItem : webEntity.customEntityItems) {
        if (Helpers::toLower(entityItem.name) == Helpers::toLower(name)) {
            // data only holds the current value for RAM/NVS entities, bus entities must always be written
            if (entityItem.ram > 0 && entityItem.data == value) {
                return true; // no change
            }

            if (entityItem.ram == 1) {
                entityItem.data = value;
            } else if (entityItem.ram == 2) { // NVS
                entityItem.data = value;
                const auto key  = Helpers::nvs_key('c', entityItem.name);
                if (!EMSESP::nvs_.isKey(key.c_str()) || EMSESP::nvs_.getString(key.c_str()) != entityItem.data.c_str()) {
                    EMSESP::nvs_.putString(key.c_str(), entityItem.data.c_str());
                }
            } else if (entityItem.value_type == DeviceValueType::STRING) {
                // hex bytes separated by spaces or commas, e.g. "01 2a,ff". Nothing is sent if any of them isn't one
                std::vector<uint8_t> data;
                std::string          telegram(value);
                char *               save;
                for (char * p = strtok_r(&telegram[0], " ,", &save); p != nullptr; p = strtok_r(nullptr, " ,", &save)) {
                    char *     end;
                    const long hex = strtol(p, &end, 16);
                    if (*end != '\0' || hex < 0 || hex > 0xFF) {
                        return false;
                    }
                    data.push_back(static_cast<uint8_t>(hex));
                }
                if (data.empty() || data.size() > entityItem.factor) {
                    return false; // more bytes would overwrite the values next to the entity
                }

                uint8_t offset = entityItem.offset;
                for (size_t sent = 0; sent < data.size();) {
                    const uint8_t len = std::min<size_t>(data.size() - sent, 25);
                    EMSESP::send_write_request(entityItem.type_id, entityItem.device_id, offset, &data[sent], len, 0);
                    offset += len;
                    sent += len;
                }

                // validate telegram
                EMSESP::send_read_request(entityItem.type_id, entityItem.device_id, entityItem.offset, static_cast<uint8_t>(data.size()));
                return true;
            } else if (entityItem.value_type == DeviceValueType::BOOL) {
                bool v;
                if (!Helpers::value2bool(value, v)) {
                    return false;
                }

                EMSESP::send_write_request(entityItem.type_id, entityItem.device_id, entityItem.offset, v ? (uint8_t)entityItem.factor : 0, entityItem.type_id);
            } else {
                float f;
                if (!Helpers::value2float(value, f)) {
                    return false;
                }

                const double r       = f / entityItem.factor + (f >= 0 ? 0.5 : -0.5);
                int32_t      raw_min = INT32_MIN;
                int32_t      raw_max = INT32_MAX;
                get_raw_min_max(entityItem, raw_min, raw_max);
                // check before the cast: a value outside int is undefined behaviour, and NaN fails both tests
                if (!(r > raw_min - 1.0 && r < raw_max + 1.0)) {
                    return false;
                }
                const int v = static_cast<int>(r);

                if (entityItem.value_type == DeviceValueType::UINT8 || entityItem.value_type == DeviceValueType::INT8) {
                    EMSESP::send_write_request(entityItem.type_id, entityItem.device_id, entityItem.offset, v, entityItem.type_id);
                } else if (entityItem.value_type == DeviceValueType::UINT16 || entityItem.value_type == DeviceValueType::INT16) {
                    uint8_t v1[2] = {(uint8_t)(v >> 8), (uint8_t)(v & 0xFF)};
                    EMSESP::send_write_request(entityItem.type_id, entityItem.device_id, entityItem.offset, v1, 2, entityItem.type_id);
                } else {
                    // big-endian over all the bytes the entity is read from, 3 for UINT24 and TIME, 4 for UINT32
                    uint8_t       v1[4];
                    const uint8_t n = value_length(entityItem);
                    for (uint8_t i = 0; i < n; i++) {
                        v1[i] = static_cast<uint8_t>(static_cast<uint32_t>(v) >> (8 * (n - 1 - i)));
                    }
                    EMSESP::send_write_request(entityItem.type_id, entityItem.device_id, entityItem.offset, v1, n, entityItem.type_id);
                }
            }

            // a bus entity is published from the read-back, which carries the value the device stored.
            // publishing or running an on-change schedule here would use the previous value. RAM and NVS have no read-back.
            if (entityItem.ram > 0) {
                publish_single(entityItem);
                if (EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM)) {
                    publish();
                }

                snprintf(changed, changed_len, "%s/%s", F_(custom), entityItem.name);
            }

            return true;
        }
    }

    return false;
}

// output of a single value
// if add_uom is true it will add the UOM string to the value
void WebCustomEntityService::render_value(JsonObject output, CustomEntityItem const & entity, const bool useVal, const bool web, const bool add_uom) {
    char         payload[32];
    const char * name = useVal ? "value" : (const char *)entity.name;

    switch (entity.value_type) {
    case DeviceValueType::BOOL:
        if ((uint8_t)entity.value != EMS_VALUE_BOOL_NOTSET) {
            if (web) {
                output[name] = Helpers::render_boolean(payload, (uint8_t)entity.value, true);
            } else {
                Mqtt::add_value_bool(output, name, (uint8_t)entity.value != 0);
            }
        }

        break;
    case DeviceValueType::INT8:
        if ((int8_t)entity.value != EMS_VALUE_INT8_NOTSET) {
            std::string v = Helpers::render_value(payload, entity.factor * (int8_t)entity.value, 2);
            output[name]  = add_uom ? serialized(v + ' ' + EMSdevice::uom_to_string(entity.uom)) : serialized(v);
        }

        break;
    case DeviceValueType::UINT8:
        if ((uint8_t)entity.value != EMS_VALUE_UINT8_NOTSET) {
            std::string v = Helpers::render_value(payload, entity.factor * (uint8_t)entity.value, 2);
            output[name]  = add_uom ? serialized(v + ' ' + EMSdevice::uom_to_string(entity.uom)) : serialized(v);
        }

        break;
    case DeviceValueType::INT16:
        if ((int16_t)entity.value != EMS_VALUE_INT16_NOTSET) {
            std::string v = Helpers::render_value(payload, entity.factor * (int16_t)entity.value, 2);
            output[name]  = add_uom ? serialized(v + ' ' + EMSdevice::uom_to_string(entity.uom)) : serialized(v);
        }

        break;
    case DeviceValueType::UINT16:
        if ((uint16_t)entity.value != EMS_VALUE_UINT16_NOTSET) {
            std::string v = Helpers::render_value(payload, entity.factor * (uint16_t)entity.value, 2);
            output[name]  = add_uom ? serialized(v + ' ' + EMSdevice::uom_to_string(entity.uom)) : serialized(v);
        }

        break;
    case DeviceValueType::UINT24:
    case DeviceValueType::TIME:
    case DeviceValueType::UINT32:
        if (entity.value != EMS_VALUE_UINT24_NOTSET) {
            std::string v = Helpers::render_value(payload, entity.factor * entity.value, 2);
            output[name]  = add_uom ? serialized(v + ' ' + EMSdevice::uom_to_string(entity.uom)) : serialized(v);
        }

        break;
    // case DeviceValueType::STRING:
    default:
        // if no type treat it as a string
        if (entity.data.length() > 0) {
            output[name] = add_uom ? entity.data + ' ' + EMSdevice::uom_to_string(entity.uom) : entity.data;
        }

        break;
    }
}

// display all custom entities
// adding each one, with UOM to a json object string
void WebCustomEntityService::show_values(JsonObject output) {
    Lock lock(*this);
    for (CustomEntityItem & entity : *customEntityItems_) {
        render_value(output, entity, false, false, true); // with add_uom
    }
}

// process json output for info/commands and value_info
bool WebCustomEntityService::get_value_info(JsonObject output, const char * cmd) {
    Lock lock(*this);
    if (cmd == nullptr || strlen(cmd) == 0) {
        return false;
    }

    // if no custom entries, return empty json
    // even if we're looking for a specific entity
    // https://github.com/emsesp/EMS-ESP32/issues/1297
    if (customEntityItems_->empty()) {
        return true;
    }

    // if it's info or values...
    if (!strlen(cmd) || !strcmp(cmd, F_(values)) || !strcmp(cmd, F_(info))) {
        // list all names
        for (CustomEntityItem & entity : *customEntityItems_) {
            if (!entity.hide) {
                render_value(output, entity);
            }
        }

        return true;
    }

    // list all entities
    if (!strcmp(cmd, F_(entities))) {
        for (auto & entity : *customEntityItems_) {
            auto nest = output[entity.name].to<JsonObject>();
            get_value_json(nest, entity);
        }

        return true;
    }

    if (!strcmp(cmd, F_(metrics))) {
        std::string metrics = get_metrics_prometheus();
        if (!metrics.empty()) {
            output["api_data"] = metrics;
            return true;
        }

        return false;
    }

    // specific value info
    const char * attribute_s = Command::get_attribute(cmd);
    for (auto const & entity : *customEntityItems_) {
        if (Helpers::toLower(entity.name) == cmd) {
            get_value_json(output, entity);
            return Command::get_attribute(output, cmd, attribute_s);
        }
    }

    return false; // not found
}

// generate Prometheus metrics format from custom entities
std::string WebCustomEntityService::get_metrics_prometheus() {
    Lock        lock(*this);
    std::string result;
    result.reserve(customEntityItems_->size() * 140);
    char val[32];
    for (CustomEntityItem & entity : *customEntityItems_) {
        if (entity.hide || entity.name[0] == '\0' || !(has_number(entity) || is_numeric_text(entity))) {
            continue; // Prometheus only accepts numbers
        }

        result += (std::string) "# HELP emsesp_" + entity.name + " " + entity.name;
        if (entity.uom != 0) {
            result += (std::string) ", " + EMSdevice::uom_to_string(entity.uom);
        }

        result += (std::string) ", readable, visible" + (entity.writeable ? ", writable\n" : "\n");
        result += (std::string) "# TYPE emsesp_" + entity.name + " gauge\n";
        result += (std::string) "emsesp_" + entity.name + " ";
        switch (entity.value_type) {
        case DeviceValueType::BOOL:
            result += (std::string)(entity.value == 0 ? "0" : "1");
            break;
        case DeviceValueType::INT8:
            result += (std::string)Helpers::render_value(val, entity.factor * (int8_t)entity.value, 2);
            break;
        case DeviceValueType::UINT8:
            result += (std::string)Helpers::render_value(val, entity.factor * (uint8_t)entity.value, 2);
            break;
        case DeviceValueType::INT16:
            result += (std::string)Helpers::render_value(val, entity.factor * (int16_t)entity.value, 2);
            break;
        case DeviceValueType::UINT16:
            result += (std::string)Helpers::render_value(val, entity.factor * (uint16_t)entity.value, 2);
            break;
        case DeviceValueType::UINT24:
        case DeviceValueType::TIME:
        case DeviceValueType::UINT32:
            result += (std::string)Helpers::render_value(val, entity.factor * entity.value, 2);
            break;
        default:
            result += entity.data;
            break;
        }

        result += (std::string) "\n";
    }

    return result;
}

// build the json for specific entity
void WebCustomEntityService::get_value_json(JsonObject output, CustomEntityItem const & entity) {
    output["name"]      = (const char *)entity.name;
    output["fullname"]  = (const char *)entity.name;
    output["storage"]   = entity.ram == 1 ? "ram" : entity.ram == 2 ? "nvs" : "ems";
    output["type"]      = entity.value_type == DeviceValueType::BOOL ? "boolean" : entity.value_type == DeviceValueType::STRING ? "string" : F_(number);
    output["readable"]  = true;
    output["writeable"] = entity.writeable;
    output["visible"]   = true;

    if (entity.ram == 0) {
        output["device_id"] = Helpers::hextoa(entity.device_id);
        output["type_id"]   = Helpers::hextoa(entity.type_id);
        output["offset"]    = entity.offset;
        if (entity.value_type != DeviceValueType::BOOL && entity.value_type != DeviceValueType::STRING) {
            output["factor"] = entity.factor;
            double min, max;
            if (entity.writeable && get_min_max(entity, min, max)) {
                output["min"] = min;
                output["max"] = max;
            }
        } else if (entity.value_type == DeviceValueType::STRING) {
            output["bytes"] = (uint8_t)entity.factor;
        }
    }

    // add uom state class and device class to output json, excluding icon
    Mqtt::add_ha_classes(output, EMSdevice::DeviceType::SYSTEM, entity.value_type, entity.uom, nullptr, true); // display only

    render_value(output, entity, true); // create the "value" field
}

// publish single value
void WebCustomEntityService::publish_single(CustomEntityItem & entity) {
    if (!Mqtt::enabled() || !Mqtt::publish_single() || entity.hide) {
        return;
    }

    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    if (Mqtt::publish_single2cmd()) {
        snprintf(topic, sizeof(topic), "%s/%s", F_(custom), entity.name);
    } else {
        snprintf(topic, sizeof(topic), "%s_data/%s", F_(custom), entity.name);
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output = doc.to<JsonObject>();
    render_value(output, entity, true);
    Mqtt::queue_publish(topic, output["value"].as<std::string>());
}

// publish to Mqtt
void WebCustomEntityService::publish(const bool force) {
    Lock lock(*this);
    if (!Mqtt::enabled() || customEntityItems_->empty()) {
        return;
    }

    if (force) {
        if (Mqtt::publish_single()) {
            for (CustomEntityItem & entityItem : *customEntityItems_) {
                publish_single(entityItem);
            }

            return;
        } else if (!EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM)) {
            return; // wait for first time period
        }
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output     = doc.to<JsonObject>();
    bool         ha_created = ha_configdone_;

    for (CustomEntityItem & entityItem : *customEntityItems_) {
        if (entityItem.hide) {
            continue;
        }

        render_value(output, entityItem);
        // create HA config
        if (Mqtt::ha_enabled() && !ha_configdone_) {
            JsonDocument config(PSRAM_DOC);
            config["~"] = Mqtt::base();

            char stat_t[50];
            snprintf(stat_t, sizeof(stat_t), "~/%s_data", F_(custom));
            config["stat_t"] = stat_t;

            char val_obj[50];
            char val_cond[65];
            snprintf(val_obj, sizeof(val_obj), "value_json['%s']", entityItem.name);
            snprintf(val_cond, sizeof(val_cond), "%s is defined", val_obj);
            // don't bother with value template conditions if using Domoticz which doesn't fully support MQTT Discovery
            if (Mqtt::discovery_type() == Mqtt::discoveryType::HOMEASSISTANT) {
                config["val_tpl"] = (std::string) "{{" + val_obj + " if " + val_cond + " else 'None'}}";
            } else {
                config["val_tpl"] = (std::string) "{{" + val_obj + "}}";
            }

            char uniq_s[70];
            snprintf(uniq_s, sizeof(uniq_s), "%s_%s", F_(custom), entityItem.name);

            config["uniq_id"] = uniq_s;
            config["name"]    = (const char *)entityItem.name;

            char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];

            if (entityItem.writeable) {
                if (entityItem.value_type == DeviceValueType::BOOL) {
                    snprintf(topic, sizeof(topic), "switch/%s/%s_%s/config", Mqtt::basename().c_str(), F_(custom), entityItem.name);
                } else if (entityItem.value_type == DeviceValueType::STRING) {
                    snprintf(topic, sizeof(topic), "sensor/%s/%s_%s/config", Mqtt::basename().c_str(), F_(custom), entityItem.name);
                } else if (Mqtt::discovery_type() == Mqtt::discoveryType::HOMEASSISTANT || Mqtt::discovery_type() == Mqtt::discoveryType::DOMOTICZ_LATEST) {
                    snprintf(topic, sizeof(topic), "number/%s/%s_%s/config", Mqtt::basename().c_str(), F_(custom), entityItem.name);
                    double min, max;
                    if (get_min_max(entityItem, min, max)) {
                        config["min"]  = min;
                        config["max"]  = max;
                        config["step"] = entityItem.factor;
                        config["mode"] = "box";
                    }
                } else {
                    snprintf(topic, sizeof(topic), "sensor/%s/%s_%s/config", Mqtt::basename().c_str(), F_(custom), entityItem.name);
                }

                char command_topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
                snprintf(command_topic, sizeof(command_topic), "~/%s/%s", F_(custom), entityItem.name);
                config["cmd_t"] = command_topic;
            } else {
                if (entityItem.value_type == DeviceValueType::BOOL) {
                    snprintf(topic, sizeof(topic), "binary_sensor/%s/%s_%s/config", Mqtt::basename().c_str(), F_(custom), entityItem.name);
                } else {
                    snprintf(topic, sizeof(topic), "sensor/%s/%s_%s/config", Mqtt::basename().c_str(), F_(custom), entityItem.name);
                }
            }

            if (entityItem.value_type == DeviceValueType::BOOL) {
                // applies to both Binary Sensor (read only) and a Switch (for a command)
                Mqtt::add_ha_bool(config.as<JsonObject>());
            }

            // add default_entity_id
            std::string topic_str(topic);
            config["def_ent_id"] = topic_str.substr(0, topic_str.find("/")) + "." + uniq_s;

            Mqtt::add_ha_classes(config.as<JsonObject>(), EMSdevice::DeviceType::SYSTEM, entityItem.value_type, entityItem.uom);
            Mqtt::add_ha_dev_section(config.as<JsonObject>(), "Custom Entities", !ha_created);
            Mqtt::add_ha_avty_section(config.as<JsonObject>());

            ha_created |= Mqtt::queue_ha(topic, config.as<JsonObject>());
        }
    }

    ha_configdone_ = ha_created;

    if (output.size() > 0) {
        char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
        snprintf(topic, sizeof(topic), "%s_data", F_(custom));
        Mqtt::queue_publish(topic, output);
    }
}

// count only entities with valid value or command to show in dashboard
uint8_t WebCustomEntityService::count_entities() {
    Lock lock(*this);
    if (customEntityItems_->empty()) {
        return 0;
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output = doc.to<JsonObject>();
    uint8_t      count  = 0;

    for (CustomEntityItem & entity : *customEntityItems_) {
        render_value(output, entity);
        if (!entity.hide && (output[entity.name].is<JsonVariantConst>() || entity.writeable)) {
            count++;
        }
    }

    return count;
}

// values for the Devices page, msgpack don't like serialized, use number
void WebCustomEntityService::generate_value_web(JsonObject output) {
    Lock      lock(*this);
    JsonArray nodes = output["nodes"].to<JsonArray>();
    uint8_t   index = 0;

    for (const CustomEntityItem & entity : *customEntityItems_) {
        if (entity.hide) {
            continue;
        }

        bool       include = false;
        JsonObject obj     = nodes.add<JsonObject>(); // create the object, we know there is a value

        obj["id"] = std::string("00") + entity.name;
        if (entity.value_type != DeviceValueType::BOOL) {
            obj["u"] = entity.uom;
        }

        if (entity.writeable) {
            obj["c"] = entity.name;
            include  = true;
            if (entity.value_type != DeviceValueType::BOOL && entity.value_type != DeviceValueType::STRING) {
                char s[20];
                obj["s"] = Helpers::render_value(s, entity.factor, 2);
            }

            double min, max;
            if (get_min_max(entity, min, max)) {
                obj["m"] = min;
                obj["x"] = max;
            }
        }

        switch (entity.value_type) {
        case DeviceValueType::BOOL: {
            char s[12];
            if (has_number(entity)) {
                obj["v"] = Helpers::render_boolean(s, (uint8_t)entity.value, true);
                include  = true;
            }

            JsonArray l = obj["l"].to<JsonArray>();
            l.add(Helpers::render_boolean(s, false, true));
            l.add(Helpers::render_boolean(s, true, true));
            break;
        }

        case DeviceValueType::INT8:
            if ((int8_t)entity.value != EMS_VALUE_INT8_NOTSET) {
                obj["v"] = Helpers::transformNumFloat(entity.factor * (int8_t)entity.value);
                include  = true;
            }

            break;
        case DeviceValueType::UINT8:
            if ((uint8_t)entity.value != EMS_VALUE_UINT8_NOTSET) {
                obj["v"] = Helpers::transformNumFloat(entity.factor * (uint8_t)entity.value);
                include  = true;
            }

            break;
        case DeviceValueType::INT16:
            if ((int16_t)entity.value != EMS_VALUE_INT16_NOTSET) {
                obj["v"] = Helpers::transformNumFloat(entity.factor * (int16_t)entity.value);
                include  = true;
            }

            break;
        case DeviceValueType::UINT16:
            if ((uint16_t)entity.value != EMS_VALUE_UINT16_NOTSET) {
                obj["v"] = Helpers::transformNumFloat(entity.factor * (uint16_t)entity.value);
                include  = true;
            }

            break;
        case DeviceValueType::UINT24:
        case DeviceValueType::TIME:
        case DeviceValueType::UINT32:
            if (entity.value != EMS_VALUE_UINT24_NOTSET) {
                obj["v"] = Helpers::transformNumFloat(entity.factor * entity.value);
                include  = true;
            }

            break;
        case DeviceValueType::STRING:
            if (entity.data.length() > 0) {
                obj["v"] = entity.data;
                include  = true;
            }

            break;
        default:
            break;
        }

        // show only entities with value or command
        if (include) {
            index++;
        } else {
            nodes.remove(index);
        }
    }
}

// fetch telegram, called from emsesp::fetch
void WebCustomEntityService::fetch() {
    Lock lock(*this);

    for (auto const & entity : *customEntityItems_) {
        if (entity.device_id > 0 && entity.type_id > 0) { // this excludes also RAM type
            bool          needFetch  = true;
            uint8_t       fetchblock = entity.type_id > 0x0FF ? 25 : 27;
            uint8_t       start      = entity.offset % fetchblock;
            const uint8_t length     = value_length(entity);
            bool          is_fetched = start + length <= fetchblock; // the complete value is in one fetched block
            for (const auto & emsdevice : EMSESP::emsdevices) {
                if (emsdevice->is_device_id(entity.device_id) && emsdevice->is_fetch(entity.type_id, entity.offset + length)
                    && (is_fetched || entity.value_type == DeviceValueType::STRING)) {
                    needFetch = false;
                    break;
                }
            }

            if (needFetch) {
                EMSESP::send_read_request(entity.type_id, entity.device_id, entity.offset, length);
            }
        }
    }
}

// called on process telegram, read from telegram
// is_validate is set when the telegram is the read-back after a write, and then changes are published immediately
bool WebCustomEntityService::get_value(const std::shared_ptr<const Telegram> & telegram, const bool is_validate) {
    bool       has_change     = false;
    const bool publish_change = is_validate || EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM);
    // the scheduler is told after the lock is released, so the locks are never taken in opposite orders
    std::vector<std::string> changed;
    auto                     add_changed = [&changed](const CustomEntityItem & entity) {
        char cmd[COMMAND_MAX_LENGTH];
        snprintf(cmd, sizeof(cmd), "%s/%s", F_(custom), entity.name);
        changed.emplace_back(cmd);
    };

    beginTransaction();
    for (auto & entity : _state.customEntityItems) {
        if (entity.value_type == DeviceValueType::STRING && entity.raw && telegram->type_id == entity.type_id && telegram->src == entity.device_id
            && (telegram->offset >= entity.offset || entity.offset < telegram->offset + telegram->message_length)) {
            auto message_length = telegram->message_length;
            auto message_data   = telegram->message_data;
            auto offset         = telegram->offset - entity.offset;
            if (telegram->offset < entity.offset) {
                message_data = &telegram->message_data[entity.offset - telegram->offset];
                message_length -= entity.offset - telegram->offset;
                offset = 0;
            }

            auto length = std::min(offset + message_length, (int)entity.factor);
            auto rest   = std::min((int)entity.factor - offset, (int)message_length);
            if (rest > 0) {
                memcpy(&entity.raw[offset], message_data, rest);
                auto data = Helpers::data_to_hex(entity.raw, (uint8_t)length);
                if (entity.data != data.c_str() && length == (int)entity.factor) {
                    entity.data = data.c_str();
                    if (Mqtt::publish_single()) {
                        publish_single(entity);
                    } else if (publish_change) {
                        has_change = true;
                    }

                    add_changed(entity);
                }
            }
        } else if (entity.value_type != DeviceValueType::STRING && telegram->type_id == entity.type_id && telegram->src == entity.device_id
                   && telegram->offset <= entity.offset && (telegram->offset + telegram->message_length) >= (entity.offset + value_length(entity))) {
            uint32_t value = 0;
            for (uint8_t i = 0; i < value_length(entity); i++) {
                value = (value << 8) + telegram->message_data[i + entity.offset - telegram->offset];
            }

            // mask bits for bool values
            if (entity.value_type == DeviceValueType::BOOL && entity.factor > 0) {
                value = (value & (uint8_t)entity.factor) ? 1 : 0;
            }

            if (value != entity.value) {
                entity.value = value;
                if (Mqtt::publish_single()) {
                    publish_single(entity);
                } else if (publish_change) {
                    has_change = true;
                }

                add_changed(entity);
            }
        }
    }

    if (has_change) {
        publish();
    }
    endTransaction();

    for (const std::string & cmd : changed) {
        EMSESP::webSchedulerService.onChange(cmd.c_str());
    }

    return has_change;
}

// hard coded tests
// add the entity and also add the command for writeable entities
#ifdef EMSESP_TEST
void WebCustomEntityService::load_test_data() {
    update([&](WebCustomEntity & webCustomEntity) {
        webCustomEntity.customEntityItems.clear(); // delete all existing entities

        auto entityItem = CustomEntityItem();

        // test 1
        entityItem.id        = 1;
        entityItem.ram       = 0;
        entityItem.device_id = 8;
        entityItem.type_id   = 24;
        entityItem.offset    = 0;
        entityItem.factor    = 1;
        strcpy(entityItem.name, "test_custom");
        entityItem.uom        = 1;
        entityItem.value_type = 1;
        entityItem.writeable  = true;
        entityItem.data       = "70";
        entityItem.value      = 70;
        webCustomEntity.customEntityItems.push_back(entityItem);
        Command::add(
            EMSdevice::DeviceType::CUSTOM,
            webCustomEntity.customEntityItems.back().name,
            [name = std::string(webCustomEntity.customEntityItems.back().name)](const char * value, const int8_t id, JsonObject) {
                return EMSESP::webCustomEntityService.command_setvalue(value, id, name.c_str());
            },
            FL_(entity_cmd),
            CommandFlag::ADMIN_ONLY);

        // test 2
        entityItem.id        = 2;
        entityItem.ram       = 0;
        entityItem.device_id = 24;
        entityItem.type_id   = 677;
        entityItem.offset    = 3;
        entityItem.factor    = 1;
        strcpy(entityItem.name, "test_read_only");
        entityItem.uom        = 0;
        entityItem.value_type = 2;
        entityItem.writeable  = false;
        entityItem.data       = "48";
        webCustomEntity.customEntityItems.push_back(entityItem);

        // test 3
        entityItem.id        = 3;
        entityItem.ram       = 1;
        entityItem.device_id = 0;
        entityItem.type_id   = 0;
        entityItem.offset    = 0;
        entityItem.factor    = 1;
        strcpy(entityItem.name, "test_ram");
        entityItem.uom        = 0;
        entityItem.value_type = 8;
        entityItem.writeable  = true;
        entityItem.data       = "14";
        webCustomEntity.customEntityItems.push_back(entityItem);
        Command::add(
            EMSdevice::DeviceType::CUSTOM,
            webCustomEntity.customEntityItems.back().name,
            [name = std::string(webCustomEntity.customEntityItems.back().name)](const char * value, const int8_t id, JsonObject) {
                return EMSESP::webCustomEntityService.command_setvalue(value, id, name.c_str());
            },
            FL_(entity_cmd),
            CommandFlag::ADMIN_ONLY);

        // test 4
        entityItem.id        = 4;
        entityItem.ram       = 1;
        entityItem.device_id = 0;
        entityItem.type_id   = 0;
        entityItem.offset    = 0;
        entityItem.factor    = 1;
        strcpy(entityItem.name, "test_seltemp");
        entityItem.uom        = 0;
        entityItem.value_type = 8;
        entityItem.writeable  = true;
        entityItem.data       = "14";
        entityItem.value      = 14;
        webCustomEntity.customEntityItems.push_back(entityItem);
        Command::add(
            EMSdevice::DeviceType::CUSTOM,
            webCustomEntity.customEntityItems.back().name,
            [name = std::string(webCustomEntity.customEntityItems.back().name)](const char * value, const int8_t id, JsonObject) {
                return EMSESP::webCustomEntityService.command_setvalue(value, id, name.c_str());
            },
            FL_(entity_cmd),
            CommandFlag::ADMIN_ONLY);

        return StateUpdateResult::CHANGED; // persist the changes
    });
}
#endif

} // namespace emsesp
