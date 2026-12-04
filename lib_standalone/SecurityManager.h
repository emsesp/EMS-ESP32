#ifndef SecurityManager_h
#define SecurityManager_h

#include "Arduino.h"
#include "ESPAsyncWebServer.h"
#include "AsyncJson.h"

#include <memory>
#include <vector>

#define AUTHORIZATION_HEADER "Authorization"
#define AUTHORIZATION_HEADER_PREFIX "Bearer "
#define AUTHORIZATION_HEADER_PREFIX_LEN 7

#define MAX_JWT_SIZE 128

class User {
  public:
    String   username;
    String   password;
    bool     admin;
    uint32_t ver;

  public:
    User(String username, String password, bool admin, uint32_t ver = 0)
        : username(username)
        , password(password)
        , admin(admin)
        , ver(ver) {
    }
};

class Authentication {
  public:
    std::unique_ptr<User> user;
    boolean               authenticated      = false;
    bool                  session            = false;
    bool                  password_confirmed = false;
    bool                  basic              = false;

  public:
    explicit Authentication(const User & u)
        : user(std::make_unique<User>(u))
        , authenticated(true) {
    }
    Authentication() = default;
};

typedef std::function<boolean(Authentication & authentication)> AuthenticationPredicate;

class AuthenticationPredicates {
  public:
    static bool NONE_REQUIRED(Authentication & authentication) {
        return true;
    };
    static bool IS_AUTHENTICATED(Authentication & authentication) {
        return authentication.authenticated;
    };
    static bool IS_ADMIN(Authentication & authentication) {
        return authentication.authenticated && authentication.user->admin;
    };
};

// a registered endpoint, kept so unit tests can check its permissions and call its handler
struct StandaloneRoute {
    String                       path;
    WebRequestMethodComposite    method;
    AuthenticationPredicate      predicate;
    ArRequestHandlerFunction     plainHandler;
    ArJsonRequestHandlerFunction jsonHandler;
};

class SecurityManager {
  public:
    static constexpr int PASSWORD_REQUIRED = 428;

    virtual Authentication authenticateRequest(AsyncWebServerRequest * request) = 0;
    virtual Authentication authenticate(const String & username, const String & password) = 0;
    virtual Authentication authenticateApiRequest(AsyncWebServerRequest * request) {
        return authenticateRequest(request);
    }

    // Json endpoints - default POST. Registered with the shared dispatcher.
    // exact is accepted for API parity with the firmware SecurityManager (standalone already matches exact paths).
    void addEndpoint(AsyncWebServer *             server,
                     const String &               path,
                     AuthenticationPredicate      predicate,
                     ArJsonRequestHandlerFunction function,
                     WebRequestMethodComposite    method = HTTP_POST,
                     bool                         exact  = false) {
        (void)exact;
        routes().push_back({path, method, predicate, nullptr, function});
    }

    // non-Json endpoints - default GET
    void addEndpoint(AsyncWebServer *          server,
                     const String &            path,
                     AuthenticationPredicate   predicate,
                     ArRequestHandlerFunction  function,
                     WebRequestMethodComposite method = HTTP_GET,
                     bool                      exact  = false) {
        (void)exact;
        routes().push_back({path, method, predicate, function, nullptr});
    }

    // function-local static, services register from static constructors
    static std::vector<StandaloneRoute> & routes() {
        static std::vector<StandaloneRoute> routes_;
        return routes_;
    }

    static const StandaloneRoute * findRoute(const String & path, WebRequestMethod method) {
        for (const auto & route : routes()) {
            if ((route.method & method) && route.path == path.c_str()) {
                return &route;
            }
        }
        return nullptr;
    }
};

#endif
