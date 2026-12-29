// web services: spot prices on the days the clocks change, and the secrets the Web UI never gets back

#include "../../src/core/emsesp_http_client.h"
#include "../../src/core/mqtt_pieces.h"
#include "../../src/ESP32React/JsonFile.h"
#include "ESP_SSLClient.h"
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>

// a profile called without a value runs, it doesn't return its details. Lists and attributes still only read
void profile_empty_call_test() {
    JsonDocument in;
    JsonObject   no_value = in.to<JsonObject>();

    JsonDocument run;
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::process("/api/profiles/eco_high_price", true, no_value, run.to<JsonObject>()));
    TEST_ASSERT_FALSE(run["steps"].is<int>());

    // not marked "Guests may run"
    JsonDocument guest;
    TEST_ASSERT_EQUAL(CommandRet::NOT_ALLOWED, Command::process("/api/profiles/eco_high_price", false, no_value, guest.to<JsonObject>(), true));

    JsonDocument list;
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::process("/api/profiles", false, no_value, list.to<JsonObject>(), true));
    TEST_ASSERT_EQUAL(2, list["eco_high_price"].as<int>());

    JsonDocument steps;
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::process("/api/profiles/eco_high_price/steps", false, no_value, steps.to<JsonObject>(), true));
    TEST_ASSERT_EQUAL_STRING("2", steps["api_data"]);
}

// a Profile or Command that calls itself, directly or through another, is stopped. Calls that end still work
void command_calls_itself_test() {
    JsonDocument profiles;
    JsonArray    list       = profiles["profiles"].to<JsonArray>();
    const char * steps[][2] = {{"self", "profiles/self"},
                               {"ping", "profiles/pong"},
                               {"pong", "profiles/ping"},
                               {"outer", "profiles/inner"},
                               {"inner", "commands/set"}};
    for (const auto & step : steps) {
        JsonObject item           = list.add<JsonObject>();
        item["name"]              = step[0];
        item["steps"][0]["cmd"]   = step[1];
        item["steps"][0]["value"] = "";
    }
    EMSESP::webProfileService.update([&](WebProfiles & p) { return WebProfiles::update(profiles.as<JsonObject>(), p); });

    JsonDocument commands;
    commands["commands"][0]["name"]  = "self";
    commands["commands"][0]["cmd"]   = "commands/self";
    commands["commands"][0]["value"] = "";
    commands["commands"][1]["name"]  = "set";
    commands["commands"][1]["cmd"]   = "custom/test_ram";
    commands["commands"][1]["value"] = "15";
    EMSESP::webCommandService.update([&](WebCommands & c) { return WebCommands::update(commands.as<JsonObject>(), c); });

    TEST_ASSERT_FALSE(EMSESP::webProfileService.dispatchProfile("self"));
    TEST_ASSERT_FALSE(EMSESP::webProfileService.dispatchProfile("ping"));
    TEST_ASSERT_FALSE(EMSESP::webCommandService.dispatchCommand("self"));
    TEST_ASSERT_TRUE(EMSESP::webProfileService.dispatchProfile("outer")); // three levels

    EMSESP::webCustomEntityService.command_setvalue("14", -1, "test_ram");
    EMSESP::webProfileService.load_test_data();
    EMSESP::webCommandService.load_test_data();
}

// reading a profile's value doesn't run it, and a lookup with a string in flash doesn't write into it
void profile_value_read_test() {
    JsonDocument doc;
    TEST_ASSERT_NOT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::PROFILE, "eco_high_price/value", nullptr, true, -1, doc.to<JsonObject>()));
    JsonDocument info;
    TEST_ASSERT_TRUE(EMSESP::get_device_value_info(info.to<JsonObject>(), "eco_high_price/fullname", -1, EMSdevice::DeviceType::PROFILE));
    TEST_ASSERT_EQUAL_STRING("eco_high_price", info["api_data"] | "");
}

// an MQTT payload handed over in pieces is put back together, one too long is dropped
void mqtt_pieces_test() {
    MqttPieces pieces(8);
    TEST_ASSERT_TRUE(pieces.add("ab", 2, 0, 4) == MqttPieces::Result::MORE);
    TEST_ASSERT_TRUE(pieces.add("cd", 2, 2, 4) == MqttPieces::Result::DONE);
    TEST_ASSERT_EQUAL_STRING("abcd", pieces.take().c_str());
    TEST_ASSERT_TRUE(pieces.add("12345", 5, 0, 10) == MqttPieces::Result::MORE);
    TEST_ASSERT_TRUE(pieces.add("67890", 5, 5, 10) == MqttPieces::Result::TOO_BIG);
    // a payload cut off by a disconnect is dropped by the next one
    TEST_ASSERT_TRUE(pieces.add("xy", 2, 0, 6) == MqttPieces::Result::MORE);
    TEST_ASSERT_TRUE(pieces.add("ef", 2, 0, 4) == MqttPieces::Result::MORE);
    TEST_ASSERT_TRUE(pieces.add("gh", 2, 2, 4) == MqttPieces::Result::DONE);
    TEST_ASSERT_EQUAL_STRING("efgh", pieces.take().c_str());
    // a missing piece drops the payload
    TEST_ASSERT_TRUE(pieces.add("ab", 2, 0, 6) == MqttPieces::Result::MORE);
    TEST_ASSERT_TRUE(pieces.add("ef", 2, 4, 6) == MqttPieces::Result::MORE);
}

// an entity without a value never makes a condition true, but a text may still contain it
void no_value_condition_test() {
    for (const char * expr :
         {"boiler/storagetemp2 > 60", "60 < boiler/storagetemp2", "boiler/storagetemp2 != 60", "boiler/storagetemp2 + 5 > 60", "boiler/nosuch > 60"}) {
        TEST_ASSERT_EQUAL_STRING_MESSAGE("", compute(expr).c_str(), expr);
    }
    TEST_ASSERT_EQUAL_STRING("Temp: {}", compute("\"Temp: \" + boiler/storagetemp2").c_str());
    TEST_ASSERT_EQUAL_STRING("", WebAlertService::resolve_entity("boiler/storagetemp2").c_str());
    TEST_ASSERT_EQUAL_STRING("", WebAlertService::resolve_entity("boiler/storagetemp2 - boiler/storagetemp1").c_str());
    // alerts and Spot Price conditions calculate
    TEST_ASSERT_EQUAL_STRING("58.8", WebAlertService::resolve_entity("boiler/storagetemp1 + 5").c_str());
}

// any 2xx answer is a success, a value that isn't a text is sent as JSON, and a failed lookup leaves nothing behind
void url_command_test() {
    auto run = [](const char * reply, const char * cmd) {
        ESP_SSLClient::test_reply = reply;
        return EMSESP::webCommandService.executeCommand("t", std::string(cmd), std::string(), "command");
    };
    const char * ok = "HTTP/1.1 200 OK\r\n\r\n42";
    TEST_ASSERT_TRUE(run("HTTP/1.1 204 No Content\r\n\r\n", "{\"url\":\"http://h/a\",\"value\":\"21\"}"));
    TEST_ASSERT_FALSE(run("HTTP/1.1 404 Not Found\r\n\r\n", "{\"url\":\"http://h/a\",\"value\":\"21\"}"));
    TEST_ASSERT_TRUE(run(ok, "{\"url\":\"http://h/a\",\"value\":21}"));
    TEST_ASSERT_TRUE(ESP_SSLClient::test_request.starts_with("POST ") && ESP_SSLClient::test_request.ends_with("\r\n\r\n21"));
    TEST_ASSERT_TRUE(run(ok, "{\"url\":\"http://h/a\",\"value\":{\"on\":true}}"));
    TEST_ASSERT_TRUE(ESP_SSLClient::test_request.ends_with("\r\n\r\n{\"on\":true}"));

    const std::string lookup  = "\"Price: \" + {\"url\":\"http://h/a?key=SECRET\",\"value\":7}";
    ESP_SSLClient::test_reply = ok;
    TEST_ASSERT_EQUAL_STRING("Price: 42", compute(lookup).c_str());
    TEST_ASSERT_TRUE(ESP_SSLClient::test_request.ends_with("\r\n\r\n7"));
    ESP_SSLClient::test_reply = "HTTP/1.1 500 Error\r\n\r\n";
    TEST_ASSERT_EQUAL_STRING("", compute(lookup).c_str());
    ESP_SSLClient::test_reply = "";
    TEST_ASSERT_EQUAL_STRING("", compute(lookup).c_str());
}

// saving the schedules keeps the state of the unchanged ones, so a condition that is still true doesn't run again
void schedule_save_keeps_state_test() {
    JsonDocument doc;
    JsonArray    list = doc["schedule"].to<JsonArray>();
    for (const char * name : {"same", "edited"}) {
        JsonObject item  = list.add<JsonObject>();
        item["name"]     = name;
        item["active"]   = true;
        item["flags"]    = SCHEDULEFLAG_SCHEDULE_CONDITION;
        item["time"]     = "1 == 1";
        item["cmd_name"] = "x";
    }
    WebScheduler scheduler;
    WebScheduler::update(doc.as<JsonObject>(), scheduler);
    for (ScheduleItem & item : scheduler.scheduleItems) {
        TEST_ASSERT_EQUAL(0xFF, item.retry_cnt);
        item.retry_cnt = 1; // has run
    }
    list[1]["time"] = "2 == 2";
    WebScheduler::update(doc.as<JsonObject>(), scheduler);
    TEST_ASSERT_EQUAL(1, scheduler.scheduleItems.front().retry_cnt);
    TEST_ASSERT_EQUAL(0xFF, scheduler.scheduleItems.back().retry_cnt);
    EMSESP::webSchedulerService.load_test_data(); // update() replaced the registered commands
}

// a condition whose command fails is given up after a few tries, until the condition has been false
void schedule_condition_retries_test() {
    ScheduleItem item;
    item.active    = true;
    item.flags     = SCHEDULEFLAG_SCHEDULE_CONDITION;
    item.retry_cnt = 0xFF;
    strcpy(item.name, "test_condition"); // it has no command, so running it fails
    for (uint8_t i = 1; i <= MAX_CONDITION_TRIES; i++) {
        EMSESP::webSchedulerService.runCondition(item, "1");
        TEST_ASSERT_EQUAL(0xFF - i, item.retry_cnt);
    }
    EMSESP::webSchedulerService.runCondition(item, "1");
    EMSESP::webSchedulerService.runCondition(item, ""); // no value, that isn't false
    TEST_ASSERT_EQUAL(0xFF - MAX_CONDITION_TRIES, item.retry_cnt);
    EMSESP::webSchedulerService.runCondition(item, "0");
    TEST_ASSERT_EQUAL(0xFF, item.retry_cnt);

    item.retry_cnt = 1; // has run
    EMSESP::webSchedulerService.runCondition(item, "1");
    TEST_ASSERT_EQUAL(1, item.retry_cnt);
}

// a condition with a URL is computed once at a time, and its result is used once
void schedule_url_check_test() {
    auto & scheduler = EMSESP::webSchedulerService;
    scheduler.requestUrlCheck("2 > 1");
    scheduler.requestUrlCheck("2 > 1"); // still waiting
    scheduler.requestUrlCheck("1 > 2");
    TEST_ASSERT_EQUAL(2, scheduler.url_checks_.size());
    TEST_ASSERT_EQUAL(0, scheduler.takeUrlChecks().size());
    scheduler.runUrlCheck("2 > 1");
    const auto done = scheduler.takeUrlChecks();
    TEST_ASSERT_EQUAL(1, done.size());
    TEST_ASSERT_EQUAL_STRING("2 > 1", done.front().expr.c_str());
    TEST_ASSERT_EQUAL_STRING("1", done.front().result.c_str());
    TEST_ASSERT_EQUAL(1, scheduler.url_checks_.size());
    scheduler.runUrlCheck("2 > 1"); // no longer asked for
    TEST_ASSERT_EQUAL(0, scheduler.takeUrlChecks().size());
    scheduler.runUrlCheck("1 > 2");
    TEST_ASSERT_EQUAL_STRING("0", scheduler.takeUrlChecks().front().result.c_str());
}

// switching a schedule off and on forgets that its condition has run, so it runs again if it is true
void schedule_toggle_resets_state_test() {
    ScheduleItem & item = EMSESP::webSchedulerService.scheduleItems_->front();
    item.retry_cnt      = 1;                                                             // has run
    TEST_ASSERT_TRUE(EMSESP::webSchedulerService.command_setvalue("on", -1, item.name)); // already on
    TEST_ASSERT_EQUAL(1, item.retry_cnt);
    TEST_ASSERT_TRUE(EMSESP::webSchedulerService.command_setvalue("off", -1, item.name));
    TEST_ASSERT_TRUE(EMSESP::webSchedulerService.command_setvalue("on", -1, item.name));
    TEST_ASSERT_EQUAL(0xFF, item.retry_cnt);
}

// a division by zero has no result, and a date or a version isn't a number
void calculator_not_a_number_test() {
    for (const char * expr : {"5/0", "0/0 > 3", "5/0 > 3", "0/0 == 0/0", "log(0) < 3", "sqrt(-1)"}) {
        TEST_ASSERT_EQUAL_STRING_MESSAGE("", compute(expr).c_str(), expr);
    }
    TEST_ASSERT_EQUAL_STRING("1", compute("6/2 == 3.0").c_str());
    TEST_ASSERT_EQUAL_STRING("nan", compute("\"nan\"").c_str()); // text stays text
    TEST_ASSERT_EQUAL_STRING("0", compute("\"01.07.2026\" == \"01.07.2025\"").c_str());
    TEST_ASSERT_EQUAL_STRING("0", compute("\"3.10.0\" == \"3.10.1\"").c_str());
    TEST_ASSERT_EQUAL_STRING("1", compute("\"3.10.0\" == \"3.10.0\"").c_str());
}

#ifndef NO_EMSESP_FEATURE_PRICE
// a scenario that stops matching applies its profile again the next time it matches, but not while it keeps matching
void price_scenario_matches_again_test() {
    auto & price  = EMSESP::webPriceService;
    auto   enable = [&](bool on) {
        price.update([on](WebPriceSettings & s) {
            s.enabled = on;
            s.shadow  = false;
            strlcpy(s.region, "NL", sizeof(s.region));
            return StateUpdateResult::CHANGED;
        });
        price.loop();
    };
    auto set = [](const char * name, const char * value) { EMSESP::webCustomEntityService.command_setvalue(value, -1, name); };
    auto ram = []() { return compute("custom/test_ram"); };

    JsonDocument profiles;
    profiles["profiles"][0]["name"]              = "boost";
    profiles["profiles"][0]["steps"][0]["cmd"]   = "custom/test_ram";
    profiles["profiles"][0]["steps"][0]["value"] = "99";
    EMSESP::webProfileService.update([&](WebProfiles & p) { return WebProfiles::update(profiles.as<JsonObject>(), p); });
    JsonDocument scenarios;
    JsonObject   item               = scenarios["scenarios"].to<JsonArray>().add<JsonObject>();
    item["name"]                    = "cheap";
    item["profile"]                 = "boost";
    item["conditions"][0]["entity"] = "custom/test_seltemp";
    item["conditions"][0]["op"]     = ">";
    item["conditions"][0]["value"]  = "10";

    enable(true);
    price.test_scenarios(scenarios.as<JsonObject>());
    set("test_seltemp", "14");
    price.evaluate_now(false);
    TEST_ASSERT_EQUAL_STRING("99", ram().c_str());
    set("test_ram", "0");
    price.evaluate_now(false); // still the same scenario
    TEST_ASSERT_EQUAL_STRING("0", ram().c_str());
    set("test_seltemp", "5");
    price.evaluate_now(false); // nothing matches
    set("test_seltemp", "14");
    price.evaluate_now(false);
    TEST_ASSERT_EQUAL_STRING("99", ram().c_str());

    JsonDocument none;
    none["scenarios"].to<JsonArray>();
    price.test_scenarios(none.as<JsonObject>());
    enable(false);
    set("test_ram", "14");
    EMSESP::webProfileService.load_test_data();
}
#endif

// Home Assistant's thermostat mode, with the mode published as text or as a number
void ha_climate_mode_template_test() {
    const auto old_format = EMSESP::system_.enum_format();
    EMSESP::system_.enum_format(ENUM_FORMAT_VALUE);
    TEST_ASSERT_EQUAL_STRING("{%if c%}None{%elif m=='manual'%}heat{%elif m=='day'%}heat{%elif m=='heat'%}heat{%elif m=='night'%}off{%elif m=='eco'%}off"
                             "{%elif m=='nofrost'%}off{%elif m=='off'%}off{%else%}auto{%endif%}",
                             Mqtt::ha_climate_mode_template("m", "c", FL_(enum_mode2)).c_str());
    EMSESP::system_.enum_format(ENUM_FORMAT_INDEX);
    TEST_ASSERT_EQUAL_STRING("{%if c%}None{%elif m==1%}heat{%elif m==0%}off{%else%}auto{%endif%}",
                             Mqtt::ha_climate_mode_template("m", "c", FL_(enum_mode2)).c_str());
    EMSESP::system_.enum_format(old_format);
}

// the device lock taken inside a settings lock aborts, in a child process so the tests go on
void lock_order_check_test() {
    {
        std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_); // the right order is fine
        EMSESP::webSettingsService.read([](WebSettings &) { std::lock_guard<DevicesMutex> again(EMSESP::devices_mutex_); });
    }
    fflush(nullptr);
    const pid_t pid = fork();
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stderr)) {
            _exit(1);
        }
        EMSESP::webSettingsService.read([](WebSettings &) { std::lock_guard<DevicesMutex> lock(EMSESP::devices_mutex_); });
        _exit(0);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    TEST_ASSERT_TRUE(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT);
}

#ifndef NO_EMSESP_FEATURE_PRICE
// the preview checks a scenario condition that reads a price without holding the price lock, in a child process so a hang fails
void price_preview_condition_test() {
    auto set_enabled = [](bool on) {
        EMSESP::webPriceService.update([on](WebPriceSettings & s) {
            s.enabled = on;
            strlcpy(s.region, "NL", sizeof(s.region));
            return StateUpdateResult::CHANGED;
        });
    };
    set_enabled(true);
    EMSESP::webPriceService.loop(); // the native download is a fixture
    JsonDocument sc;
    JsonObject   item = sc["scenarios"].to<JsonArray>().add<JsonObject>();
    item["name"]      = "cheap";
    item["profile"]   = "eco";
    JsonObject cond   = item["conditions"].to<JsonArray>().add<JsonObject>();
    cond["entity"]    = "price/current";
    cond["op"]        = ">";
    cond["value"]     = "-1000";
    EMSESP::webPriceService.test_scenarios(sc.as<JsonObject>());

    fflush(nullptr);
    const pid_t pid = fork();
    if (pid == 0) {
        alarm(5);
        JsonDocument out;
        EMSESP::webPriceService.preview(out.to<JsonObject>());
        _exit(out["hours"][0]["scenario"].is<const char *>() ? 0 : 1);
    }
    int status = 0;
    waitpid(pid, &status, 0);

    JsonDocument none;
    none["scenarios"].to<JsonArray>();
    EMSESP::webPriceService.test_scenarios(none.as<JsonObject>());
    set_enabled(false);
    EMSESP::webPriceService.loop();
    TEST_ASSERT_TRUE(WIFEXITED(status));
    TEST_ASSERT_EQUAL_INT(0, WEXITSTATUS(status));
}

// set TZ for one test, put the host zone back with ws_restore_tz
static std::string ws_old_tz;
static bool        ws_had_tz = false;

static void ws_set_tz(const char * zone) {
    const char * tz = getenv("TZ");
    ws_had_tz       = tz != nullptr;
    ws_old_tz       = tz ? tz : "";
    setenv("TZ", zone, 1);
    tzset();
}

static void ws_restore_tz() {
    if (ws_had_tz) {
        setenv("TZ", ws_old_tz.c_str(), 1);
    } else {
        unsetenv("TZ");
    }
    tzset();
}

static time_t ws_local(int year, int month, int day) {
    struct tm t = {};
    t.tm_year   = year - 1900;
    t.tm_mon    = month - 1;
    t.tm_mday   = day;
    t.tm_isdst  = -1;
    return mktime(&t);
}

// hourly prices from local midnight, the price of the n-th hour is n * 10
static bool ws_fold(time_t start, int count, int skip_from, int skip_to, float * hours) {
    JsonDocument doc;
    JsonArray    prices = doc["price"].to<JsonArray>();
    JsonArray    times  = doc["unix_seconds"].to<JsonArray>();
    for (int i = 0; i < count; i++) {
        if (i >= skip_from && i <= skip_to) {
            continue;
        }
        prices.add(i * 10);
        times.add(static_cast<long>(start + i * 3600));
    }
    return WebPriceService::fold_hours(prices, times, hours);
}

void price_fold_clock_change_test() {
    ws_set_tz("CET-1CEST,M3.5.0,M10.5.0/3"); // clocks go forward 28 Mar 2027 and back 31 Oct 2027
    float hours[PRICE_HOURS] = {};

    // 23 hours, local 02:00 doesn't exist and takes the price of 01:00
    TEST_ASSERT_TRUE(ws_fold(ws_local(2027, 3, 28), 23, -1, -1, hours));
    TEST_ASSERT_EQUAL_FLOAT(10, hours[1]);
    TEST_ASSERT_EQUAL_FLOAT(10, hours[2]);
    TEST_ASSERT_EQUAL_FLOAT(20, hours[3]);
    TEST_ASSERT_EQUAL_FLOAT(220, hours[23]);

    // 25 hours, local 02:00 happens twice and is averaged
    TEST_ASSERT_TRUE(ws_fold(ws_local(2027, 10, 31), 25, -1, -1, hours));
    TEST_ASSERT_EQUAL_FLOAT(25, hours[2]);
    TEST_ASSERT_EQUAL_FLOAT(40, hours[3]);
    TEST_ASSERT_EQUAL_FLOAT(240, hours[23]);

    // a normal day with two hours missing is no good
    TEST_ASSERT_FALSE(ws_fold(ws_local(2027, 6, 1), 24, 5, 6, hours));

    ws_restore_tz();
}
#endif

static std::string ws_email_pass() {
    std::string pass;
    EMSESP::webSettingsService.read([&](WebSettings & settings) { pass = settings.email_pass.c_str(); });
    return pass;
}

void settings_keep_email_pass_test() {
    JsonDocument original;
    EMSESP::webSettingsService.read(original.to<JsonObject>(), WebSettings::read);

    JsonDocument stored;
    stored.set(original);
    stored["email_server"] = "smtp.example.com";
    stored["email_login"]  = "me";
    stored["email_pass"]   = "secret";
    EMSESP::webSettingsService.updateWithoutPropagation(stored.as<JsonObject>(), WebSettings::update);
    TEST_ASSERT_EQUAL_STRING("secret", ws_email_pass().c_str());

    JsonDocument web;
    EMSESP::webSettingsService.read(web.to<JsonObject>(), WebSettings::readForWeb);
    TEST_ASSERT_EQUAL_STRING("", web["email_pass"].as<const char *>());

    // the page saves with the empty password it got
    EMSESP::webSettingsService.updateWithoutPropagation(web.as<JsonObject>(), WebSettings::updateFromWeb);
    TEST_ASSERT_EQUAL_STRING("secret", ws_email_pass().c_str());

    // another login without a password doesn't get the old one
    web["email_login"] = "other";
    web["email_pass"]  = "";
    EMSESP::webSettingsService.updateWithoutPropagation(web.as<JsonObject>(), WebSettings::updateFromWeb);
    TEST_ASSERT_EQUAL_STRING("", ws_email_pass().c_str());

    EMSESP::webSettingsService.updateWithoutPropagation(original.as<JsonObject>(), WebSettings::update);
}

// a save refused for an invalid GPIO changes nothing in the running system, and leaves no change behind for the next save
void settings_rejected_gpio_test() {
    JsonDocument original;
    EMSESP::webSettingsService.read(original.to<JsonObject>(), WebSettings::read);
    JsonDocument custom; // other profiles set their own GPIOs
    custom.set(original);
    custom["board_profile"] = "CUSTOM";
    EMSESP::webSettingsService.updateWithoutPropagation(custom.as<JsonObject>(), WebSettings::update);
    WebSettings::reset_flags();
    const bool readonly = EMSESP::system_.readonly_mode();

    JsonDocument bad;
    bad.set(custom);
    bad["led_gpio"]      = 200;
    bad["readonly_mode"] = !readonly;
    bad["tx_mode"]       = (original["tx_mode"] | 1) + 1;
    EMSESP::webSettingsService.updateWithoutPropagation(bad.as<JsonObject>(), WebSettings::update);
    TEST_ASSERT_EQUAL(readonly, EMSESP::system_.readonly_mode());
    TEST_ASSERT_EQUAL(0, WebSettings::get_flags());
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);

    // the bus ID of another device is refused, the old 0x48 becomes the service key
    JsonDocument bus;
    bus.set(original);
    bus["ems_bus_id"] = 0x08;
    EMSESP::webSettingsService.updateWithoutPropagation(bus.as<JsonObject>(), WebSettings::update);
    uint8_t id = 0;
    EMSESP::webSettingsService.read([&](WebSettings & settings) { id = settings.ems_bus_id; });
    TEST_ASSERT_EQUAL_HEX8(EMSESP_DEFAULT_EMS_BUS_ID, id);
    bus["ems_bus_id"] = 0x48;
    EMSESP::webSettingsService.updateWithoutPropagation(bus.as<JsonObject>(), WebSettings::update);
    EMSESP::webSettingsService.read([&](WebSettings & settings) { id = settings.ems_bus_id; });
    TEST_ASSERT_EQUAL_HEX8(0x0B, id);

    EMSESP::webSettingsService.updateWithoutPropagation(original.as<JsonObject>(), WebSettings::update);
    WebSettings::reset_flags();
}

// at boot a refused GPIO keeps its number but isn't registered, the other settings still apply
void settings_first_load_gpio_test() {
    JsonDocument current;
    EMSESP::webSettingsService.read(current.to<JsonObject>(), WebSettings::read);
    const auto gpios = System::snapshot_gpios();

    JsonDocument boot;
    boot.set(current);
    boot["board_profile"] = "CUSTOM";
    boot["led_gpio"]      = 200;
    boot["syslog_level"]  = 5;
    WebSettings fresh{}; // nothing loaded yet, zeroed like the global one on the device
    TEST_ASSERT_TRUE(WebSettings::update(boot.as<JsonObject>(), fresh) != StateUpdateResult::ERROR);
    TEST_ASSERT_EQUAL(200, fresh.led_gpio);
    TEST_ASSERT_EQUAL(5, fresh.syslog_level);
    TEST_ASSERT_FALSE(System::gpio_used_by(200, "LED"));
    TEST_ASSERT_EQUAL(SYSTEM_STATUS::SYSTEM_STATUS_INVALID_GPIO, EMSESP::system_.systemStatus());

    System::restore_gpios(gpios);
    EMSESP::webSettingsService.read([](WebSettings & settings) { EMSESP::system_.store_settings(settings); });
    EMSESP::system_.systemStatus(SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);
    WebSettings::reset_flags();
}

// two saves before the changes are applied keep the changes of both
void settings_two_saves_test() {
    JsonDocument original;
    EMSESP::webSettingsService.read(original.to<JsonObject>(), WebSettings::read);
    WebSettings::reset_flags();

    JsonDocument first;
    first.set(original);
    first["tx_mode"] = (original["tx_mode"] | 1) + 1;
    EMSESP::webSettingsService.updateWithoutPropagation(first.as<JsonObject>(), WebSettings::update);
    JsonDocument second;
    second.set(first);
    second["syslog_enabled"] = !(original["syslog_enabled"] | false);
    EMSESP::webSettingsService.updateWithoutPropagation(second.as<JsonObject>(), WebSettings::update);
    TEST_ASSERT_TRUE(WebSettings::has_flags(WebSettings::ChangeFlags::UART));
    TEST_ASSERT_TRUE(WebSettings::has_flags(WebSettings::ChangeFlags::SYSLOG));

    EMSESP::webSettingsService.updateWithoutPropagation(original.as<JsonObject>(), WebSettings::update);
    WebSettings::reset_flags();
}

// Home Assistant gets the unit only when MQTT restarts. Saving without a change restarts nothing
void settings_fahrenheit_restarts_mqtt_test() {
    JsonDocument original;
    EMSESP::webSettingsService.read(original.to<JsonObject>(), WebSettings::read);
    TEST_ASSERT_TRUE(Mqtt::ha_enabled());
    WebSettings::reset_flags();
    EMSESP::webSettingsService.updateWithoutPropagation(original.as<JsonObject>(), WebSettings::update);
    TEST_ASSERT_EQUAL(WebSettings::ChangeFlags::NONE, WebSettings::take_flags());

    JsonDocument changed;
    changed.set(original);
    changed["fahrenheit"] = true;
    EMSESP::webSettingsService.updateWithoutPropagation(changed.as<JsonObject>(), WebSettings::update);
    TEST_ASSERT_EQUAL(WebSettings::ChangeFlags::MQTT, WebSettings::take_flags());

    EMSESP::webSettingsService.updateWithoutPropagation(original.as<JsonObject>(), WebSettings::update);
    WebSettings::reset_flags();
}

static double analog_value(uint8_t gpio) {
    for (const auto & sensor : EMSESP::analogsensor_.sensors()) {
        if (sensor.gpio() == gpio) {
            return sensor.value();
        }
    }
    return -1;
}

// editing one analog sensor keeps a counter set by command, and a refused edit keeps the other sensors' commands
void analog_edit_keeps_values_test() {
    if (analog_value(33) < 0) {
        TEST_IGNORE_MESSAGE("no test counter on GPIO 33");
    }
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::ANALOGSENSOR, "test_analogsensor4", "1200"));
    TEST_ASSERT_TRUE(EMSESP::analogsensor_.update(37, "test_analogsensor2", 0, 1, 0, AnalogSensor::AnalogType::DIGITAL_IN, false, false));
    EMSESP::analogsensor_.loop();
    TEST_ASSERT_EQUAL(1200, (int)analog_value(33));

    TEST_ASSERT_FALSE(EMSESP::analogsensor_.update(5, "", 0, 1, 0, -1, true, false)); // not there
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::ANALOGSENSOR, "test_analogsensor4", "1300"));
    TEST_ASSERT_EQUAL(1300, (int)analog_value(33));
}

// a sensor changed to a counter starts at its start value, editing a pulse output doesn't fire it
void analog_type_change_test() {
    if (analog_value(37) < 0) {
        TEST_IGNORE_MESSAGE("no test sensor on GPIO 37");
    }
    TEST_ASSERT_TRUE(EMSESP::analogsensor_.update(37, "test_analogsensor2", 50, 1, 0, AnalogSensor::AnalogType::COUNTER, false, false));
    EMSESP::analogsensor_.loop();
    TEST_ASSERT_EQUAL(50, (int)analog_value(37));

    TEST_ASSERT_TRUE(EMSESP::analogsensor_.update(37, "test_analogsensor2", 1, 10, 0, AnalogSensor::AnalogType::PULSE, false, false));
    EMSESP::analogsensor_.loop();
    TEST_ASSERT_EQUAL(0, (int)analog_value(37));

    TEST_ASSERT_TRUE(EMSESP::analogsensor_.update(37, "test_analogsensor2", 0, 1, 0, AnalogSensor::AnalogType::DIGITAL_IN, false, false));
    EMSESP::analogsensor_.loop();
}

static void ws_webhook(std::string & token, std::string & user) {
    EMSESP::webAlertService.read([&](WebAlerts & alerts) {
        token = alerts.webhook_token.c_str();
        user  = alerts.webhook_user.c_str();
    });
}

void alerts_keep_webhook_token_test() {
    JsonDocument original;
    EMSESP::webAlertService.read(original.to<JsonObject>(), WebAlerts::read);

    JsonDocument stored;
    stored.set(original);
    stored["webhook_type"]  = "pushover";
    stored["webhook_url"]   = "";
    stored["webhook_token"] = "apptoken";
    stored["webhook_user"]  = "userkey";
    EMSESP::webAlertService.updateWithoutPropagation(stored.as<JsonObject>(), WebAlerts::update);

    JsonDocument web;
    EMSESP::webAlertService.read(web.to<JsonObject>(), WebAlerts::readForWeb);
    TEST_ASSERT_EQUAL_STRING("", web["webhook_token"].as<const char *>());
    TEST_ASSERT_EQUAL_STRING("", web["webhook_user"].as<const char *>());

    // the page saves with the empty token and user key it got
    std::string token, user;
    EMSESP::webAlertService.updateWithoutPropagation(web.as<JsonObject>(), WebAlerts::updateFromWeb);
    ws_webhook(token, user);
    TEST_ASSERT_EQUAL_STRING("apptoken", token.c_str());
    TEST_ASSERT_EQUAL_STRING("userkey", user.c_str());

    // another webhook type without a token doesn't get the old one
    web["webhook_type"]  = "ntfy";
    web["webhook_token"] = "";
    web["webhook_user"]  = "";
    EMSESP::webAlertService.updateWithoutPropagation(web.as<JsonObject>(), WebAlerts::updateFromWeb);
    ws_webhook(token, user);
    TEST_ASSERT_EQUAL_STRING("", token.c_str());
    TEST_ASSERT_EQUAL_STRING("", user.c_str());

    EMSESP::webAlertService.updateWithoutPropagation(original.as<JsonObject>(), WebAlerts::update);
}

// the cooldown also holds back an alert that triggers again, not only the repeats
void alerts_cooldown_test() {
    AlertItem alert;
    alert.last_notify_ms = 100000;                                      // triggered and restored were sent
    TEST_ASSERT_TRUE(WebAlertService::may_notify(alert, true, 100001)); // no cooldown set
    alert.cooldown_min = 1;
    TEST_ASSERT_FALSE(WebAlertService::may_notify(alert, true, 159999));
    TEST_ASSERT_FALSE(WebAlertService::may_notify(alert, false, 159999)); // its trigger wasn't sent
    TEST_ASSERT_TRUE(WebAlertService::may_notify(alert, true, 160000));
    alert.trigger_sent = true;
    TEST_ASSERT_TRUE(WebAlertService::may_notify(alert, false, 100001)); // restored follows its trigger at once
    alert.trigger_sent = false;
    alert.notify_on    = AlertNotifyOn::Restored;
    TEST_ASSERT_FALSE(WebAlertService::may_notify(alert, false, 159999));
    TEST_ASSERT_TRUE(WebAlertService::may_notify(alert, false, 160000));
    alert.last_notify_ms = 0; // nothing sent yet
    TEST_ASSERT_TRUE(WebAlertService::may_notify(alert, false, 1));
}

// a save doesn't forget which alerts are triggered, unless the condition changed
void alerts_keep_state_test() {
    JsonDocument original;
    EMSESP::webAlertService.read(original.to<JsonObject>(), WebAlerts::read);

    JsonDocument doc;
    JsonObject   item = doc["alerts"].to<JsonArray>().add<JsonObject>();
    item["name"]      = "cold";
    item["entity"]    = "boiler/outdoortemp";
    item["threshold"] = "5";
    auto save         = [&] {
        AlertState state = AlertState::Idle;
        EMSESP::webAlertService.updateWithoutPropagation(doc.as<JsonObject>(), WebAlerts::update);
        EMSESP::webAlertService.read([&](WebAlerts & alerts) { state = alerts.alertItems.front().state; });
        return state;
    };

    TEST_ASSERT_TRUE(save() == AlertState::Idle);
    EMSESP::webAlertService.read([](WebAlerts & alerts) { alerts.alertItems.front().state = AlertState::Triggered; });
    item["message_trig"] = "it is cold";
    TEST_ASSERT_TRUE(save() == AlertState::Triggered);
    item["threshold"] = "3";
    TEST_ASSERT_TRUE(save() == AlertState::Idle);

    EMSESP::webAlertService.updateWithoutPropagation(original.as<JsonObject>(), WebAlerts::update);
}

// a filesystem in memory with room for a number of bytes, which like the real one doesn't rename over an existing file
class FakeFS {
  public:
    std::map<std::string, std::string> files;
    size_t                             room         = 1000;
    bool                               rename_fails = false;

    class FakeFile {
      public:
        FakeFS *    fs;
        std::string path;
        size_t      write(uint8_t c) {
            return write(&c, 1);
        }
        size_t write(const uint8_t * data, size_t len) {
            const size_t n = std::min(len, fs->room);
            fs->room -= n;
            fs->files[path].append(reinterpret_cast<const char *>(data), n);
            return len; // buffered, a full filesystem isn't noticed here
        }
        size_t size() {
            return fs->files[path].size();
        }
        void close() {
        }
        operator bool() const {
            return true;
        }
    };

    FakeFile open(const String & path, const char * mode) {
        if (*mode == 'w') {
            files[path.c_str()] = "";
        }
        return {this, path.c_str()};
    }
    bool exists(const String & path) {
        return files.count(path.c_str()) > 0;
    }
    bool remove(const String & path) {
        return files.erase(path.c_str()) > 0;
    }
    bool rename(const String & from, const String & to) {
        if (rename_fails || exists(to) || !exists(from)) {
            return false;
        }
        files[to.c_str()] = files[from.c_str()];
        return remove(from);
    }
};

// settings survive a full filesystem and a power cut
void json_file_test() {
    FakeFS       fs;
    JsonDocument doc;
    doc["a"] = 1;
    TEST_ASSERT_TRUE(JsonFile::write(fs, "/x.json", doc));
    TEST_ASSERT_EQUAL_STRING("{\"a\":1}", fs.files["/x.json"].c_str());

    // full: the old file stays, without a leftover
    doc["a"] = 22222;
    fs.room  = 4;
    TEST_ASSERT_FALSE(JsonFile::write(fs, "/x.json", doc));
    TEST_ASSERT_EQUAL_STRING("{\"a\":1}", fs.files["/x.json"].c_str());
    TEST_ASSERT_EQUAL(1, fs.files.size());

    // cut off before the rename: the copy is picked up
    fs.room         = 1000;
    fs.rename_fails = true;
    TEST_ASSERT_FALSE(JsonFile::write(fs, "/x.json", doc));
    fs.rename_fails = false;
    JsonFile::recover(fs, "/x.json");
    TEST_ASSERT_EQUAL_STRING("{\"a\":22222}", fs.files["/x.json"].c_str());

    // an old leftover never replaces the file
    fs.files["/x.json.tmp"] = "old";
    JsonFile::recover(fs, "/x.json");
    TEST_ASSERT_EQUAL_STRING("{\"a\":22222}", fs.files["/x.json"].c_str());
}

// NVS keys are max 15 characters, names max 19
void nvs_key_test() {
    TEST_ASSERT_EQUAL_STRING("s:thirteenchars", Helpers::nvs_key('s', "thirteenchars").c_str()); // as stored by older versions
    const auto night = Helpers::nvs_key('s', "heating_off_night_1");
    TEST_ASSERT_TRUE(night.length() <= 15);
    TEST_ASSERT_TRUE(night != Helpers::nvs_key('s', "heating_off_night_2"));
    TEST_ASSERT_TRUE(night != Helpers::nvs_key('c', "heating_off_night_1"));
}

// the server's own words from the status line, never a part of the headers or the body
void http_reason_phrase_test() {
    TEST_ASSERT_EQUAL_STRING("Service Unavailable", HttpClient::reason_phrase("HTTP/1.1 503 Service Unavailable\r\nServer: x\r\n\r\nbody").c_str());
    TEST_ASSERT_EQUAL_STRING("", HttpClient::reason_phrase("HTTP/1.1 503 \r\nServer: x\r\n\r\n").c_str());
    TEST_ASSERT_EQUAL_STRING("", HttpClient::reason_phrase("HTTP/1.1 503\r\nServer: x\r\n\r\n").c_str());
    TEST_ASSERT_EQUAL_STRING("", HttpClient::reason_phrase("HTTP/1.1 503\nServer: x\n\n").c_str());
    TEST_ASSERT_EQUAL_STRING("", HttpClient::reason_phrase("HTTP/1.1 503").c_str());
    TEST_ASSERT_EQUAL_STRING("Bad Gateway", HttpClient::reason_phrase("HTTP/1.1 502 Bad\x01\xC3 Gateway\r\n\r\n").c_str());
}

// the reply to a single write has the written value, that to a multiple write the number of registers
void modbus_write_reply_test() {
    const uint16_t reg = Modbus::REGISTER_BLOCK_SIZE * DeviceValueTAG::TAG_HC1; // thermostat hc1/seltemp
    const uint8_t  hi = reg >> 8, lo = reg & 0xFF, id = EMSdevice::DeviceType::THERMOSTAT;

    const auto single = Modbus::handleWrite(ModbusMessage({id, 0x06, hi, lo, 0, 42}))._data;
    TEST_ASSERT_TRUE(single == std::vector<uint8_t>({id, 0x06, hi, lo, 0, 42}));
    const auto multiple = Modbus::handleWrite(ModbusMessage({id, 0x10, hi, lo, 0, 1, 2, 0, 42}))._data;
    TEST_ASSERT_TRUE(multiple == std::vector<uint8_t>({id, 0x10, hi, lo, 0, 1}));

    // registers are in °C (here * 10), also when the unit is °F. The thermostat takes half degrees
    const auto write = [&](uint16_t value) -> int {
        const auto reply = Modbus::handleWrite(ModbusMessage({id, 0x06, hi, lo, (uint8_t)(value >> 8), (uint8_t)(value & 0xFF)}))._data;
        int        sent  = -1;
        for (const auto & tx : EMSESP::txservice_.queue()) {
            if (reply[1] == 0x06 && tx.telegram_->operation == Telegram::Operation::TX_WRITE) {
                sent = tx.telegram_->message_data[0]; // the last one
            }
        }
        return sent;
    };
    TEST_ASSERT_EQUAL(42, write(210));
    EMSESP::system_.fahrenheit(true);
    const int normal = write(205), highest = write(300), too_high = write(500);
    EMSESP::system_.fahrenheit(false);
    TEST_ASSERT_EQUAL(41, normal);
    TEST_ASSERT_EQUAL(60, highest);
    TEST_ASSERT_EQUAL(-1, too_high);
}

void run_web_services_tests() {
#ifndef NO_EMSESP_FEATURE_PRICE
    RUN_TEST(price_fold_clock_change_test);
    RUN_TEST(price_preview_condition_test);
    RUN_TEST(price_scenario_matches_again_test);
#endif
    RUN_TEST(http_reason_phrase_test);
    RUN_TEST(no_value_condition_test);
    RUN_TEST(calculator_not_a_number_test);
    RUN_TEST(url_command_test);
    RUN_TEST(schedule_save_keeps_state_test);
    RUN_TEST(schedule_toggle_resets_state_test);
    RUN_TEST(schedule_condition_retries_test);
    RUN_TEST(schedule_url_check_test);
    RUN_TEST(ha_climate_mode_template_test);
    RUN_TEST(settings_keep_email_pass_test);
    RUN_TEST(settings_rejected_gpio_test);
    RUN_TEST(lock_order_check_test);
    RUN_TEST(profile_empty_call_test);
    RUN_TEST(command_calls_itself_test);
    RUN_TEST(profile_value_read_test);
    RUN_TEST(mqtt_pieces_test);
    RUN_TEST(settings_first_load_gpio_test);
    RUN_TEST(settings_two_saves_test);
    RUN_TEST(settings_fahrenheit_restarts_mqtt_test);
    RUN_TEST(analog_edit_keeps_values_test);
    RUN_TEST(analog_type_change_test);
    RUN_TEST(alerts_keep_webhook_token_test);
    RUN_TEST(alerts_keep_state_test);
    RUN_TEST(alerts_cooldown_test);
    RUN_TEST(json_file_test);
    RUN_TEST(nvs_key_test);
    RUN_TEST(modbus_write_reply_test);
}
