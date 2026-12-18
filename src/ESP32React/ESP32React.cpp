#include "ESP32React.h"

// include auto-generated static web resources
#ifdef EMSESP_EN_DE_ONLY
#include "WWWData_en_de.h" // only the English and German UI translations, like the entities
#else
#include "WWWData.h"
#endif
#include "../core/host_check.h"

#include <string.h>

static constexpr const char CACHE_CONTROL[] = "public,max-age=60";
// files under /assets/ have a content hash in their name, so a new build never reuses a URL
static constexpr const char CACHE_CONTROL_IMMUTABLE[] = "public,max-age=31536000,immutable";
static constexpr const char HASHED_ASSETS_PREFIX[]    = "/assets/";

// MUI adds <style> elements at runtime, so styles need 'unsafe-inline'. No frame-ancestors, the WebUI can be embedded in Home Assistant
static constexpr const char CONTENT_SECURITY_POLICY[] =
    "default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; font-src 'self' data:; "
    "connect-src 'self' https://api.github.com; object-src 'none'; base-uri 'self'; form-action 'self'";

// Single static-content handler serving all assets embedded in WWWData.h
class StaticContentHandler : public AsyncWebHandler {
  public:
    bool canHandle(AsyncWebServerRequest * request) const override {
        const auto method = request->method();
        return method == HTTP_GET || method == HTTP_HEAD || method == HTTP_OPTIONS;
    }

    void handleRequest(AsyncWebServerRequest * request) override {
        // OPTIONS is handled generically - the server-level CORS headers are attached via DefaultHeaders in ESP32React::begin().
        if (request->method() == HTTP_OPTIONS) {
            request->send(200);
            return;
        }

        const char *     url   = request->url().c_str();
        const WWWAsset * found = lookup(url);
        const WWWAsset * asset = found ? found : index_asset();

        if (asset == nullptr) {
            request->send(404);
            return;
        }

        // If the client already has this exact ETag, respond 304 Not Modified without sending the body.
        const String & inm = request->header(asyncsrv::T_INM);
        if (inm.length() != 0 && strcmp(inm.c_str(), asset->etag) == 0) {
            request->send(304);
            return;
        }

        AsyncWebServerResponse * response = request->beginResponse(200, asset->contentType, asset->content, asset->len);
        response->addHeader(asyncsrv::T_Content_Encoding, asyncsrv::T_gzip, false);
        response->addHeader(asyncsrv::T_ETag, asset->etag, false);
        const bool hashed = strncmp(asset->uri, HASHED_ASSETS_PREFIX, sizeof(HASHED_ASSETS_PREFIX) - 1) == 0;
        response->addHeader(asyncsrv::T_Cache_Control, hashed ? CACHE_CONTROL_IMMUTABLE : CACHE_CONTROL, false);
        response->addHeader("X-Content-Type-Options", "nosniff", false);
        if (asset == index_asset()) {
            response->addHeader("Content-Security-Policy", CONTENT_SECURITY_POLICY, false);
            response->addHeader("Referrer-Policy", "no-referrer", false);
        }
        request->send(response);
    }

  private:
    // Exact-match lookup in the asset table
    static const WWWAsset * lookup(const char * url) {
        for (size_t i = 0; i < WWW_ASSETS_COUNT; i++) {
            if (strcmp(WWW_ASSETS[i].uri, url) == 0) {
                return &WWW_ASSETS[i];
            }
        }

        return nullptr;
    }

    // Returns the /index.html asset, used as the SPA fallback for any GET
    // that didn't match an embedded asset (React Router handles routing on the client side).
    static const WWWAsset * index_asset() {
        static const WWWAsset * cached = nullptr;
        if (cached == nullptr) {
            cached = lookup("/index.html");
        }

        return cached;
    }
};

ESP32React::ESP32React(AsyncWebServer * server, FS * fs)
    : _server(server)
    , _securitySettingsService(server, fs)
    , _networkSettingsService(server, fs, &_securitySettingsService)
    , _wifiScanner(server, &_securitySettingsService)
    , _networkStatus(server, &_securitySettingsService)
    , _apSettingsService(server, fs, &_securitySettingsService)
    , _apStatus(server, &_securitySettingsService, &_apSettingsService)
    , _ntpSettingsService(server, fs, &_securitySettingsService)
    , _ntpStatus(server, &_securitySettingsService)
    , _uploadFileService(server, &_securitySettingsService)
    , _mqttSettingsService(server, fs, &_securitySettingsService)
    , _mqttStatus(server, &_mqttSettingsService, &_securitySettingsService)
    , _authenticationService(server, &_securitySettingsService)
    , _setupService(server, &_securitySettingsService, &_apSettingsService, &_networkSettingsService) {
}

void ESP32React::begin() {
    _networkSettingsService.begin();
    _networkSettingsService.read([&](NetworkSettings & networkSettings) {
        DefaultHeaders & defaultHeaders = DefaultHeaders::Instance();
        // no Access-Control-Allow-Credentials: tokens are sent in the Authorization header, never as cookies
        if (networkSettings.enableCORS && !networkSettings.CORSOrigin.isEmpty()) {
            defaultHeaders.addHeader(asyncsrv::T_CORS_ACAO, networkSettings.CORSOrigin);
            defaultHeaders.addHeader(asyncsrv::T_CORS_ACAH, "Accept, Content-Type, Authorization");
        }

        defaultHeaders.addHeader(asyncsrv::T_Server, networkSettings.hostname);
    });

    // DNS rebinding only works through a browser, so requests without browser headers (Home Assistant, scripts) aren't checked.
    // The captive portal on the access point answers every name, so requests through it aren't checked either
    _server->addMiddleware([this](AsyncWebServerRequest * request, ArMiddlewareNext next) {
        const bool browser = request->hasHeader("Sec-Fetch-Mode") || request->hasHeader("Sec-Fetch-Site") || request->hasHeader("Origin");
        if (!browser || !request->hasHeader("Host") || ((WiFi.getMode() & WIFI_AP) && request->client()->localIP() == WiFi.softAPIP())) {
            next();
            return;
        }
        const String host    = request->header("Host");
        bool         allowed = true;
        _networkSettingsService.read(
            [&](NetworkSettings & settings) { allowed = emsesp::host_allowed(host.c_str(), settings.hostname.c_str(), settings.allowedHosts.c_str()); });
        if (allowed) {
            next();
            return;
        }
        request->send(403,
                      "text/plain",
                      "EMS-ESP can't be opened as " + host + ". Open it by its IP address and add this name under Network Settings > Allowed host names.");
    });
    _apSettingsService.begin();
    _ntpSettingsService.begin();
    _mqttSettingsService.begin();
    _securitySettingsService.begin();
    _server->addHandler(new StaticContentHandler());
}

void ESP32React::loop() {
    _mqttSettingsService.loop();
    _ntpSettingsService.loop();
}
