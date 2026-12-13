// web services: spot prices on the days the clocks change, and the secrets the Web UI never gets back

#ifndef NO_EMSESP_FEATURE_PRICE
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

void run_web_services_tests() {
#ifndef NO_EMSESP_FEATURE_PRICE
    RUN_TEST(price_fold_clock_change_test);
#endif
    RUN_TEST(settings_keep_email_pass_test);
    RUN_TEST(alerts_keep_webhook_token_test);
}
