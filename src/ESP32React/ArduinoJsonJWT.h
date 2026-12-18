#ifndef ArduinoJsonJWT_H
#define ArduinoJsonJWT_H

#include <Arduino.h>
#include <ArduinoJson.h>

class ArduinoJsonJWT {
  public:
    explicit ArduinoJsonJWT(String secret);

    void   setSecret(String secret);
    String getSecret();

    String buildJWT(JsonObject payload);
    void   parseJWT(String jwt, JsonDocument & jsonDocument);

  private:
    String _secret;

    String sign(const String & value);

    static String encode(const uint8_t * data, size_t len);
    static String decode(const String & value);

    static const String & getJWTHeader() {
        static const String JWT_HEADER = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9";
        return JWT_HEADER;
    }
};

#endif
