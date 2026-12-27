// standalone stub for ESP_SSLClient (BearSSL) - no-op TLS on host build
// Inherits from Stream so it gets print/println via Print, matching the real API.

#ifndef ESP_SSLClient_h
#define ESP_SSLClient_h

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <cstring>
#include <string>

#include "Arduino.h"
#include "Stream.h"
#include "WiFiClient.h"
#include <ClientPosixIPAddress.h>

class ESP_SSLClient : public Stream {
  public:
    ESP_SSLClient() = default;

    void setInsecure() {
    }
    void setCACert(const char *) {
    }
    void setCertificate(const char *) {
    }
    void setPrivateKey(const char *) {
    }
    void setBufferSizes(int, int) {
    }
    void setSessionTimeout(int) {
    }
    void setClient(WiFiClient *) {
    }
    void setClient(WiFiClient *, bool) {
    }

    int connect(IPAddress, uint16_t) {
        return 0;
    }
    // tests set the reply, without one the connection fails. What was sent is kept in test_request
    static inline std::string test_reply;
    static inline std::string test_request;

    int connect(const char *, uint16_t) {
        test_request.clear();
        pos_ = 0;
        return test_reply.empty() ? 0 : 1;
    }
    bool connected() {
        return false;
    }
    bool isSecure() {
        return false;
    }
    bool connectSSL() {
        return false;
    }

    // Stream / Print overrides
    int available() override {
        return static_cast<int>(test_reply.size() - pos_);
    }
    int read() override {
        return -1;
    }
    int read(uint8_t * data, size_t len) {
        len = std::min(len, test_reply.size() - pos_);
        memcpy(data, test_reply.data() + pos_, len);
        pos_ += len;
        return static_cast<int>(len);
    }
    int peek() override {
        return -1;
    }
    size_t write(uint8_t c) override {
        test_request += static_cast<char>(c);
        return 1;
    }
    size_t write(const uint8_t * data, size_t len) override {
        test_request.append(reinterpret_cast<const char *>(data), len);
        return len;
    }
    void flush() override {
    }
    void stop() {
    }
    void setTimeout(uint32_t) {
    }

  private:
    size_t pos_ = 0;
};

#endif // ESP_SSLClient_h
