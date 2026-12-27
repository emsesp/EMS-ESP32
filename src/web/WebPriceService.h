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

#include <atomic>
#include <mutex>

#ifndef WebPriceService_h
#define WebPriceService_h

#define EMSESP_PRICE_SETTINGS_FILE "/config/emsespPrice.json"
#define EMSESP_SCENARIOS_FILE "/config/emsespScenarios.json"
#define EMSESP_PRICE_CACHE_FILE "/config/emsespPriceCache.json"

#define EMSESP_PRICE_SETTINGS_PATH "/rest/priceSettings"
#define EMSESP_SCENARIOS_PATH "/rest/scenarios"
#define EMSESP_PRICE_PATH "/rest/price"
#define EMSESP_PRICE_FETCH_PATH "/rest/price/fetch"
#define EMSESP_SCENARIOS_PREVIEW_PATH "/rest/scenarios/preview"
#define EMSESP_SCENARIOS_RUN_PATH "/rest/scenarios/run"

#ifndef NO_EMSESP_FEATURE_PRICE

#define MAX_SCENARIOS 10
#define MAX_SCENARIO_CONDITIONS 4
#define PRICE_HOURS 24

namespace emsesp {

enum class PriceStatus : uint8_t { Disabled = 0, Ok, Stale, Error };

enum class ScenarioDays : uint8_t { Always = 0, Weekdays, Weekend };

enum class ScenarioOnMatch : uint8_t { Stop = 0, Continue };

class ScenarioCondition {
  public:
    stringPSRAM entity;
    stringPSRAM op;
    stringPSRAM value;
};

class ScenarioItem {
  public:
    char            name[20];
    bool            active             = true;
    uint8_t         priority           = 0;
    ScenarioOnMatch on_match           = ScenarioOnMatch::Stop;
    ScenarioDays    days               = ScenarioDays::Always;
    bool            hours_all          = true;
    bool            hours[PRICE_HOURS] = {};

    // empty string = criterion disabled
    stringPSRAM price_under;
    stringPSRAM price_over;
    stringPSRAM pct_over_avg;
    stringPSRAM pct_under_avg;
    stringPSRAM among_lowest_n;
    stringPSRAM among_highest_n;

    std::list<ScenarioCondition, AllocatorPSRAM<ScenarioCondition>> conditions;
    char                                                            profile[20] = {};
};

using ScenarioList = std::list<ScenarioItem, AllocatorPSRAM<ScenarioItem>>;

class WebPriceSettings {
  public:
    bool  enabled      = false;
    char  region[16]   = "NL";
    float vat_percent  = 0;
    float markup       = 0;
    char  provider[24] = "energy-charts";
    bool  shadow       = false;
    char  currency[8]  = "EUR";

    static void              read(WebPriceSettings & settings, JsonObject root);
    static StateUpdateResult update(JsonObject root, WebPriceSettings & settings);
};

class PriceDay {
  public:
    char     date[12]               = {}; // YYYY-MM-DD local
    char     region[16]             = {}; // bidding zone the prices belong to
    char     unit[16]               = "EUR/MWh";
    uint32_t fetched_at             = 0;
    float    hours_mwh[PRICE_HOURS] = {};
    bool     valid                  = false;
    char     error[96]              = {}; // why the download failed, for the Web UI
};

class WebPriceService : public StatefulService<WebPriceSettings> {
  public:
    WebPriceService(AsyncWebServer * server, FS * fs, SecurityManager * securityManager);

    void begin();
    void loop();
    void publish(const bool force = false);
    bool get_value_info(JsonObject output, const char * cmd);

    float        display_price(uint8_t hour) const;
    float        average_display() const;
    float        min_display() const;
    float        max_display() const;
    uint8_t      rank_of_hour(uint8_t hour) const; // 1 = cheapest
    PriceStatus  status() const;
    const char * status_string() const;

    bool evaluate_now(bool force_apply);
    void preview(JsonObject out) const;

    void download(const char * region); // runs in the command worker task
#if defined(EMSESP_TEST)
    bool test_scenarios(JsonObject root) {
        return scenarios_from_json_(root);
    }
#endif
    static bool fold_hours(JsonArrayConst prices, JsonArrayConst times, float * hours_mwh);

  private:
    void handleScenarios(AsyncWebServerRequest * request, JsonVariant json);
    void handlePriceGet(AsyncWebServerRequest * request);
    void handleFetch(AsyncWebServerRequest * request, JsonVariant json);
    void handlePreview(AsyncWebServerRequest * request, JsonVariant json);
    void handleRun(AsyncWebServerRequest * request, JsonVariant json);

    void scenarios_to_json_(JsonObject root) const;
    bool scenarios_from_json_(JsonObject root);
    void load_scenarios_();
    void save_scenarios_();
    void load_cache_();
    void save_cache_();

    void                 start_fetch_(uint32_t now);
    void                 finish_fetch_(bool ok, const PriceDay & day, uint32_t now);
    static bool          download_(const char * region, PriceDay & day);
    ScenarioList         scenarios_copy_() const;
    bool                 cache_usable_() const;
    bool                 settings_changed_() const;
    bool                 fetch_expected_() const;
    void                 fill_price_json_(JsonObject out) const;
    bool                 match_scenario_(const ScenarioItem & sc, uint8_t hour, float price_kwh, float avg_kwh, uint8_t rank) const;
    bool                 conditions_ok_(const ScenarioItem & sc) const;
    bool                 day_ok_(ScenarioDays days, int wday) const;
    bool                 hour_ok_(const ScenarioItem & sc, uint8_t hour) const;
    const ScenarioItem * pick_winner_(const ScenarioList & scenarios, uint8_t hour, float price_kwh, float avg_kwh, uint8_t rank, int wday) const;

    static bool            parse_optional_float_(const stringPSRAM & s, float & out);
    static bool            parse_optional_int_(const stringPSRAM & s, int & out);
    static ScenarioDays    parse_days_(const char * s);
    static const char *    days_to_string_(ScenarioDays d);
    static ScenarioOnMatch parse_on_match_(const char * s);
    static const char *    on_match_to_string_(ScenarioOnMatch m);
    static void            today_local_(char * buf, size_t len, struct tm * out_tm);

    HttpEndpoint<WebPriceSettings>  _httpEndpoint;
    FSPersistence<WebPriceSettings> _fsPersistence;
#ifndef EMSESP_STANDALONE
    FS * _fs;
#endif

    WebPriceSettings * settings_ = nullptr;
    ScenarioList       scenarioItems_;
    mutable std::mutex scenarios_mutex_; // saved on the web task, used by the main loop

    // a download in the command worker hands its result to the main loop
    std::mutex download_mutex_;
    bool       download_done_ = false;
    bool       download_ok_   = false;
    PriceDay   download_day_;

    mutable std::mutex   state_mutex_; // the main loop writes cache_ and the last scenario, the API reads them on the web task
    PriceDay             cache_;
    PriceStatus          last_status_       = PriceStatus::Disabled;
    char                 last_scenario_[20] = {};
    char                 last_profile_[20]  = {};
    char                 last_error_[96]    = {}; // why the last fetch failed, empty when it worked
    int8_t               last_eval_hour_    = -1;
    bool                 fetch_pending_     = false;
    std::atomic<uint8_t> run_pending_{0}; // "run now" from the web, 2 = force
    bool                 fetching_           = false;
    bool                 seen_enabled_       = false; // settings the last loop ran with, to notice a change
    char                 seen_region_[16]    = {};
    char                 fetch_date_[12]     = {}; // local day of the last fetch attempt
    uint32_t             next_auto_fetch_ms_ = 0;
};

} // namespace emsesp

#endif // !NO_EMSESP_FEATURE_PRICE

#endif
