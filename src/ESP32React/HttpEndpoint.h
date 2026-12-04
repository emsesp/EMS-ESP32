#ifndef HttpEndpoint_h
#define HttpEndpoint_h

#include <functional>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

#include "SecurityManager.h"
#include "StatefulService.h"
#include "../core/psram_async_json_response.h"

#define HTTP_ENDPOINT_ORIGIN_ID "http"

template <class T>
class HttpEndpoint {
  public:
    using PasswordCheck = bool (*)(JsonObject json, T & current);

  protected:
    JsonStateReader<T>   _stateReader;
    JsonStateUpdater<T>  _stateUpdater;
    StatefulService<T> * _statefulService;
    SecurityManager *    _securityManager;
    PasswordCheck        _needsPassword = nullptr;

  public:
    HttpEndpoint(JsonStateReader<T>      stateReader,
                 JsonStateUpdater<T>     stateUpdater,
                 StatefulService<T> *    statefulService,
                 AsyncWebServer *        server,
                 const String &          servicePath,
                 SecurityManager *       securityManager,
                 AuthenticationPredicate authenticationPredicate = AuthenticationPredicates::IS_ADMIN)
        : _stateReader(stateReader)
        , _stateUpdater(stateUpdater)
        , _statefulService(statefulService)
        , _securityManager(securityManager) {
        // exact match so parents with sub-routes (e.g. /rest/alerts/test) are not swallowed
        securityManager->addEndpoint(
            server,
            servicePath,
            authenticationPredicate,
            [this](AsyncWebServerRequest * request, JsonVariant json) { handleRequest(request, json); },
            HTTP_ANY,
            true);
    }

    // a change for which the user must have entered their password again in the last few minutes
    void requirePassword(PasswordCheck when) {
        _needsPassword = when;
    }

  protected:
    // for POST
    void handleRequest(AsyncWebServerRequest * request, JsonVariant json) {
        if (request->method() == HTTP_POST) {
            // Handle POST
            if (!json.is<JsonObject>()) {
                request->send(400); // error, bad request
                return;
            }

            if (_needsPassword && !_securityManager->authenticateRequest(request).password_confirmed) {
                bool needed = false;
                _statefulService->read([&](T & current) { needed = _needsPassword(json.as<JsonObject>(), current); });
                if (needed) {
                    request->send(SecurityManager::PASSWORD_REQUIRED);
                    return;
                }
            }

            StateUpdateResult outcome = _statefulService->updateWithoutPropagation(json.as<JsonObject>(), _stateUpdater);

            if (outcome == StateUpdateResult::ERROR) {
                request->send(400); // error, bad request
                return;
            } else if (outcome == StateUpdateResult::CHANGED || outcome == StateUpdateResult::CHANGED_RESTART) {
                // persist changes
                request->onDisconnect([this] { _statefulService->callUpdateHandlers(); });
                if (outcome == StateUpdateResult::CHANGED_RESTART) {
                    request->send(205); // reboot required
                    return;
                }
            }
        }

        auto *     response   = new emsesp::PsramAsyncJsonResponse(false);
        JsonObject jsonObject = response->getRoot().to<JsonObject>();
        _statefulService->read(jsonObject, _stateReader);
        response->setLength();
        request->send(response);
    }
};

#endif
