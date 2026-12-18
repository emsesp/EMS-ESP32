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
#include "../core/telegram.h"
#include <esp32-psram.h>

#ifndef WebCustomEntityService_h
#define WebCustomEntityService_h

#define EMSESP_CUSTOMENTITY_FILE "/config/emsespEntity.json"
#define EMSESP_CUSTOMENTITY_SERVICE_PATH "/rest/customEntities" // GET and POST

namespace emsesp {

class CustomEntityItem {
  public:
    uint8_t     id;
    uint8_t     device_id;
    uint16_t    type_id;
    uint8_t     offset;
    int8_t      value_type;
    uint8_t     uom; // DeviceValueUOM
    char        name[20];
    double      factor;
    bool        writeable;
    uint32_t    value;
    stringPSRAM data;
    uint8_t     ram;
    uint8_t *   raw;
    bool        hide;
};

class WebCustomEntity {
  public:
    std::list<CustomEntityItem, AllocatorPSRAM<CustomEntityItem>> customEntityItems;

    static void              read(WebCustomEntity & webEntity, JsonObject root);
    static StateUpdateResult update(JsonObject root, WebCustomEntity & webEntity);
};

class WebCustomEntityService : public StatefulService<WebCustomEntity> {
  public:
    WebCustomEntityService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);

    void begin();
    void publish_single(CustomEntityItem & entity);
    void publish(const bool force = false);
    bool command_setvalue(const char * value, const int8_t id, const char * name);
    bool get_value_info(JsonObject output, const char * cmd);
    bool writes_to_bus(const char * name);
    void get_value_json(JsonObject output, CustomEntityItem const & entity);
    bool get_value(const std::shared_ptr<const Telegram> & telegram, const bool is_validate = false);
    void fetch();
    void render_value(JsonObject output, CustomEntityItem const & entity, const bool useVal = false, const bool web = false, const bool add_uom = false);
    void show_values(JsonObject output);
    void generate_value_web(JsonObject output, const bool is_dashboard = false);

    std::string get_metrics_prometheus();

    uint8_t count_entities();
    void    ha_reset() {
        ha_configdone_ = false;
    }

#if defined(EMSESP_TEST)
    void load_test_data();
#endif

  private:
    HttpEndpoint<WebCustomEntity>  _httpEndpoint;
    FSPersistence<WebCustomEntity> _fsPersistence;

    void getEntities(AsyncWebServerRequest * request);
    bool setvalue_(WebCustomEntity & webEntity, const char * value, const char * name, char * changed, size_t changed_len);

    static bool get_raw_min_max(CustomEntityItem const & entity, int32_t & min, int32_t & max);
    static bool get_min_max(CustomEntityItem const & entity, double & min, double & max);

    std::list<CustomEntityItem, AllocatorPSRAM<CustomEntityItem>> * customEntityItems_; // pointer to the list of entity items

    bool ha_configdone_ = false;
};

} // namespace emsesp

#endif
