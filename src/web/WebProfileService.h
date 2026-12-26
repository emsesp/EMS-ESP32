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

#include <esp32-psram.h>

#ifndef WebProfileService_h
#define WebProfileService_h

#define EMSESP_PROFILES_FILE "/config/emsespProfiles.json"
#define EMSESP_PROFILES_SERVICE_PATH "/rest/profiles" // GET and POST

#define MAX_PROFILE_STEPS 8
#define MAX_PROFILES 20

namespace emsesp {

class ProfileStep {
  public:
    stringPSRAM cmd;
    stringPSRAM value;
};

class ProfileItem {
  public:
    char                                                name[20];
    bool                                                guest = false;
    std::list<ProfileStep, AllocatorPSRAM<ProfileStep>> steps;
};

class WebProfiles {
  public:
    std::list<ProfileItem, AllocatorPSRAM<ProfileItem>> profileItems;

    static void              read(WebProfiles & webProfiles, JsonObject root);
    static StateUpdateResult update(JsonObject root, WebProfiles & webProfiles);
};

class WebProfileService : public StatefulService<WebProfiles> {
  public:
    WebProfileService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);

    void begin();
    void publish(const bool force = false);
    bool get_value_info(JsonObject output, const char * cmd);
    void get_value_json(JsonObject output, const ProfileItem & profileItem);

    bool executeProfile(const char * name);
    bool dispatchProfile(const char * name);

    bool exists(const char * name);
    bool guest_allowed(const char * name);

    uint8_t count_entities();

#if defined(EMSESP_TEST)
    void load_test_data();
#endif

  private:
    const ProfileItem * find(const char * name); // caller must hold the lock
    bool                copy_(const char * name, ProfileItem & out);
    bool                needs_worker_(const ProfileItem & pi) const;

    HttpEndpoint<WebProfiles>  _httpEndpoint;
    FSPersistence<WebProfiles> _fsPersistence;

    std::list<ProfileItem, AllocatorPSRAM<ProfileItem>> * profileItems_;
};

} // namespace emsesp

#endif
