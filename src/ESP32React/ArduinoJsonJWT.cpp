#include "ArduinoJsonJWT.h"

#include "../core/password_hash.h"

#include <string>

static constexpr char BASE64URL[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

ArduinoJsonJWT::ArduinoJsonJWT(String secret)
    : _secret(std::move(secret)) {
}

void ArduinoJsonJWT::setSecret(String secret) {
    _secret = std::move(secret);
}

String ArduinoJsonJWT::getSecret() {
    return _secret;
}

String ArduinoJsonJWT::buildJWT(JsonObject payload) {
    std::string json;
    serializeJson(payload, json);

    std::string jwt = getJWTHeader().c_str();
    jwt += '.';
    jwt += encode(reinterpret_cast<const uint8_t *>(json.data()), json.size()).c_str();
    const String signature = sign(String(jwt.c_str()));
    jwt += '.';
    jwt += signature.c_str();
    return String(jwt.c_str());
}

// jsonDocument is null unless the token has our header, a valid signature and a JSON object as payload
void ArduinoJsonJWT::parseJWT(String jwt, JsonDocument & jsonDocument) {
    jsonDocument.clear();

    const std::string token  = jwt.c_str();
    const std::string header = getJWTHeader().c_str();
    if (token.compare(0, header.size(), header) != 0 || token.find('.') != header.size()) {
        return;
    }

    const size_t signatureDelimiter = token.rfind('.');
    if (signatureDelimiter == header.size()) {
        return;
    }

    const std::string signed_part = token.substr(0, signatureDelimiter);
    const std::string signature   = token.substr(signatureDelimiter + 1);
    const String      expected    = sign(String(signed_part.c_str()));
    if (signature.size() != expected.length()
        || !PasswordHash::equal(reinterpret_cast<const uint8_t *>(signature.data()), reinterpret_cast<const uint8_t *>(expected.c_str()), signature.size())) {
        return;
    }

    const String payload = decode(String(signed_part.substr(header.size() + 1).c_str()));
    if (deserializeJson(jsonDocument, payload.c_str()) != DeserializationError::Ok || !jsonDocument.is<JsonObject>()) {
        jsonDocument.clear();
    }
}

String ArduinoJsonJWT::sign(const String & payload) {
    const auto mac = PasswordHash::hmac(reinterpret_cast<const uint8_t *>(_secret.c_str()),
                                        _secret.length(),
                                        reinterpret_cast<const uint8_t *>(payload.c_str()),
                                        payload.length());
    return encode(mac.data(), mac.size());
}

// base64url without padding
String ArduinoJsonJWT::encode(const uint8_t * data, size_t len) {
    std::string out;
    out.reserve((len + 2) / 3 * 4);
    uint32_t bits  = 0;
    int      nbits = 0;
    for (size_t i = 0; i < len; i++) {
        bits = (bits << 8) | data[i];
        nbits += 8;
        while (nbits >= 6) {
            nbits -= 6;
            out += BASE64URL[(bits >> nbits) & 0x3F];
        }
    }
    if (nbits > 0) {
        out += BASE64URL[(bits << (6 - nbits)) & 0x3F];
    }
    return String(out.c_str());
}

// empty on a character outside base64url
String ArduinoJsonJWT::decode(const String & value) {
    std::string out;
    uint32_t    bits  = 0;
    int         nbits = 0;
    for (const char * p = value.c_str(); *p; p++) {
        const char * found = strchr(BASE64URL, *p);
        if (found == nullptr) {
            return "";
        }
        bits = (bits << 6) | static_cast<uint32_t>(found - BASE64URL);
        nbits += 6;
        if (nbits >= 8) {
            nbits -= 8;
            out += static_cast<char>((bits >> nbits) & 0xFF);
        }
    }
    return String(out.c_str());
}
