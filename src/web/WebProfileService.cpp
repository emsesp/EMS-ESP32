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
#include "WebProfileService.h"

namespace emsesp {

WebProfileService::WebProfileService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager)
    : _httpEndpoint(WebProfiles::read, WebProfiles::update, this, server, EMSESP_PROFILES_SERVICE_PATH, securityManager, AuthenticationPredicates::IS_ADMIN)
    , _fsPersistence(WebProfiles::read, WebProfiles::update, this, fs, EMSESP_PROFILES_FILE) {
}

void WebProfileService::begin() {
    _fsPersistence.readFromFS();

    EMSESP::webProfileService.read([&](WebProfiles & webProfiles) { profileItems_ = &webProfiles.profileItems; });

    EMSESP::logger().info("Starting Profiles service");
    char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
    snprintf(topic, sizeof(topic), "%s/#", F_(profiles));
    Mqtt::subscribe(EMSdevice::DeviceType::PROFILE, topic);

#if defined(EMSESP_TEST)
    load_test_data();
#endif
}

void WebProfiles::read(WebProfiles & webProfiles, JsonObject root) {
    JsonArray items   = root["profiles"].to<JsonArray>();
    uint8_t   counter = 1;
    for (const ProfileItem & pi : webProfiles.profileItems) {
        JsonObject obj  = items.add<JsonObject>();
        obj["id"]       = counter++;
        obj["name"]     = (const char *)pi.name;
        obj["guest"]    = pi.guest;
        JsonArray steps = obj["steps"].to<JsonArray>();
        for (const ProfileStep & step : pi.steps) {
            JsonObject s = steps.add<JsonObject>();
            s["cmd"]     = step.cmd;
            s["value"]   = step.value;
        }
    }
}

StateUpdateResult WebProfiles::update(JsonObject root, WebProfiles & webProfiles) {
    Command::erase_device_commands(EMSdevice::DeviceType::PROFILE);
    webProfiles.profileItems.clear();

    auto items = root["profiles"].as<JsonArray>();
    for (const JsonObject item : items) {
        if (webProfiles.profileItems.size() >= MAX_PROFILES) {
            break;
        }

        auto pi = ProfileItem();
        strlcpy(pi.name, item["name"] | "", sizeof(pi.name));
        if (pi.name[0] == '\0') {
            continue;
        }

        pi.guest = item["guest"] | false;

        auto steps = item["steps"].as<JsonArray>();
        for (const JsonObject step : steps) {
            if (pi.steps.size() >= MAX_PROFILE_STEPS) {
                break;
            }

            auto ps  = ProfileStep();
            ps.cmd   = step["cmd"].as<std::string>();
            ps.value = step["value"].as<std::string>();
            if (ps.cmd.empty()) {
                continue;
            }

            pi.steps.push_back(ps);
        }

        if (pi.steps.empty()) {
            continue;
        }

        webProfiles.profileItems.push_back(pi);
        Command::add(
            EMSdevice::DeviceType::PROFILE,
            webProfiles.profileItems.back().name,
            [name = std::string(webProfiles.profileItems.back().name)](const char *, const int8_t, JsonObject) {
                return EMSESP::webProfileService.dispatchProfile(name.c_str());
            },
            FL_(profile_cmd),
            CommandFlag::ADMIN_ONLY | (pi.guest ? CommandFlag::GUEST : CommandFlag::CMD_FLAG_DEFAULT));
    }

    return StateUpdateResult::CHANGED;
}

const ProfileItem * WebProfileService::find(const char * name) {
    if (name == nullptr || name[0] == '\0' || profileItems_ == nullptr) {
        return nullptr;
    }

    auto lower_name = Helpers::toLower(name);
    for (const ProfileItem & pi : *profileItems_) {
        if (pi.name[0] != '\0' && Helpers::toLower(pi.name) == lower_name) {
            return &pi;
        }
    }

    return nullptr;
}

// copies a profile while holding the lock, a web save may rebuild the list at any time
bool WebProfileService::copy_(const char * name, ProfileItem & out) {
    bool found = false;
    read([&](WebProfiles &) {
        const ProfileItem * pi = find(name);
        if (pi != nullptr) {
            out   = *pi;
            found = true;
        }
    });
    return found;
}

bool WebProfileService::exists(const char * name) {
    ProfileItem pi;
    return copy_(name, pi);
}

bool WebProfileService::guest_allowed(const char * name) {
    ProfileItem pi;
    return copy_(name, pi) && pi.guest;
}

bool WebProfileService::needs_worker_(const ProfileItem & pi) const {
    for (const ProfileStep & step : pi.steps) {
        if (WebCommandService::isUrlCommand(step.cmd.c_str()) || WebCommandService::valueContainsUrl(step.value.c_str())) {
            return true;
        }
    }

    return false;
}

bool WebProfileService::executeProfile(const char * name) {
    ProfileItem pi;
    if (!copy_(name, pi)) {
        EMSESP::logger().warning("Profile '%s' not found", name ? name : "");
        return false;
    }

    uint8_t step_no = 0;
    for (const ProfileStep & step : pi.steps) {
        step_no++;
        if (!EMSESP::webCommandService.executeCommand(pi.name, std::string(step.cmd.c_str()), std::string(step.value.c_str()), "profile")) {
            EMSESP::logger().warning("Profile '%s': stopped at step %u", pi.name, step_no);
            return false;
        }
    }

#if defined(EMSESP_DEBUG)
    EMSESP::logger().debug("Profile '%s': %u steps completed", pi.name, step_no);
#endif
    return true;
}

bool WebProfileService::dispatchProfile(const char * name) {
#ifndef EMSESP_STANDALONE
    ProfileItem pi;
    if (copy_(name, pi) && needs_worker_(pi)) {
        return EMSESP::webCommandService.queueProfile(name);
    }
#endif
    return executeProfile(name);
}

bool WebProfileService::get_value_info(JsonObject output, const char * cmd) {
    Lock lock(*this);
    if (profileItems_ == nullptr || profileItems_->empty()) {
        return true;
    }

    if (!strlen(cmd) || !strcmp(cmd, F_(values))) {
        for (const ProfileItem & pi : *profileItems_) {
            if (pi.name[0] != '\0') {
                output[(const char *)pi.name] = static_cast<uint8_t>(pi.steps.size());
            }
        }

        return true;
    }

    if (!strcmp(cmd, F_(info)) || !strcmp(cmd, F_(entities))) {
        for (const ProfileItem & pi : *profileItems_) {
            if (pi.name[0] != '\0') {
                get_value_json(output[pi.name].to<JsonObject>(), pi);
            }
        }

        return true;
    }

    const char * attribute_s = Command::get_attribute(cmd);
    for (const ProfileItem & pi : *profileItems_) {
        if (Helpers::toLower(pi.name) == cmd) {
            get_value_json(output, pi);
            return Command::get_attribute(output, cmd, attribute_s);
        }
    }

    return false;
}

void WebProfileService::get_value_json(JsonObject output, const ProfileItem & pi) {
    output["name"]      = (const char *)pi.name;
    output["fullname"]  = (const char *)pi.name;
    output["type"]      = "command";
    output["readable"]  = true;
    output["writeable"] = true;
    output["visible"]   = true;
    output["guest"]     = pi.guest;
    output["steps"]     = static_cast<uint8_t>(pi.steps.size());
}

void WebProfileService::publish(const bool force) {
    Lock lock(*this);
    if (!Mqtt::enabled() || profileItems_ == nullptr || profileItems_->empty()) {
        return;
    }

    if (force && !EMSESP::mqtt_.get_publish_onchange(EMSdevice::DeviceType::SYSTEM)) {
        return;
    }

    JsonDocument doc(PSRAM_DOC);
    JsonObject   output = doc.to<JsonObject>();
    for (const ProfileItem & pi : *profileItems_) {
        if (pi.name[0] != '\0' && !output[pi.name].is<JsonVariantConst>()) {
            output[(const char *)pi.name] = static_cast<uint8_t>(pi.steps.size());
        }
    }

    if (!doc.isNull()) {
        char topic[Mqtt::MQTT_TOPIC_MAX_SIZE];
        snprintf(topic, sizeof(topic), "%s_data", F_(profiles));
        Mqtt::queue_publish(topic, output);
    }
}

uint8_t WebProfileService::count_entities() {
    return static_cast<uint8_t>(profileItems_ ? profileItems_->size() : 0);
}

#if defined(EMSESP_TEST)
void WebProfileService::load_test_data() {
    Command::erase_device_commands(EMSdevice::DeviceType::PROFILE);
    update([&](WebProfiles & webProfiles) {
        webProfiles.profileItems.clear();

        auto pi = ProfileItem();
        strcpy(pi.name, "eco_high_price");
        pi.guest = false;

        auto s1  = ProfileStep();
        s1.cmd   = "system/message";
        s1.value = "eco";
        pi.steps.push_back(s1);

        auto s2  = ProfileStep();
        s2.cmd   = "system/fetch";
        s2.value = "10";
        pi.steps.push_back(s2);

        webProfiles.profileItems.push_back(pi);

        for (const auto & item : webProfiles.profileItems) {
            Command::add(
                EMSdevice::DeviceType::PROFILE,
                item.name,
                [name = std::string(item.name)](const char *, const int8_t, JsonObject) { return EMSESP::webProfileService.dispatchProfile(name.c_str()); },
                FL_(profile_cmd),
                CommandFlag::ADMIN_ONLY | (item.guest ? CommandFlag::GUEST : CommandFlag::CMD_FLAG_DEFAULT));
        }

        return StateUpdateResult::CHANGED;
    });
}
#endif

} // namespace emsesp
