// Modbus server, see lib/eModbus. The library itself is built here, in a namespace of its own with a fake network client.
// Every standard header it uses has to be included first, outside that namespace

#include <Arduino.h>
#include <AsyncTCP.h>

#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstring>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <type_traits>
#include <vector>

#define ESP32 // for options.h
#define ASYNC_WRITE_FLAG_COPY 1

namespace modbus_lib {

class AsyncClient {
  public:
    std::function<void(void *, AsyncClient *, void *, size_t)> on_data;
    std::function<void(void *, AsyncClient *)>                 on_disconnect;

    void *      arg = nullptr;
    std::string sent;
    size_t      room = 1000;

    void onData(std::function<void(void *, AsyncClient *, void *, size_t)> f, void * a) {
        on_data = f;
        arg     = a;
    }
    void onDisconnect(std::function<void(void *, AsyncClient *)> f, void *) {
        on_disconnect = f;
    }
    void onPoll(std::function<void(void *, AsyncClient *)>, void *) {
    }
    void setNoDelay(bool) {
    }
    void close() {
    }
    size_t space() const {
        return room;
    }
    size_t add(const char * data, size_t len, uint8_t) {
        sent.append(data, len);
        return len;
    }
    bool send() {
        return true;
    }
    void receive(std::string data) {
        on_data(arg, this, data.data(), data.size());
    }
};

class AsyncServer {
  public:
    explicit AsyncServer(uint16_t) {
    }
    void setNoDelay(bool) {
    }
    void onClient(std::function<void(void *, AsyncClient *)>, void *) {
    }
    void begin() {
    }
    void end() {
    }
};

#include "../../lib/eModbus/src/Logging.cpp"
#include "../../lib/eModbus/src/ModbusTypeDefs.cpp"
#include "../../lib/eModbus/src/ModbusMessage.cpp"
#include "../../lib/eModbus/src/ModbusServer.cpp"
#undef LOCAL_LOG_LEVEL // set by the files above, the next one defines its own
#include "../../lib/eModbus/src/ModbusServerTCPasync.cpp"

class TestServer : public ModbusServerTCPasync {
  public:
    TestServer() {
        maxNoClients = 1;
        registerWorker(1, 4, [](ModbusMessage) {
            ModbusMessage response;
            response.add((uint8_t)1, (uint8_t)4, (uint8_t)2, (uint16_t)7);
            return response;
        });
    }
    AsyncClient * connect() {
        auto * client = new AsyncClient; // owned by the server
        onClientConnect(client);
        return client;
    }
};

} // namespace modbus_lib

#undef ESP32

static const std::string MODBUS_REQUEST("\x00\x01\x00\x00\x00\x06\x01\x04\x00\x01\x00\x01", 12);
static const std::string MODBUS_REPLY("\x00\x01\x00\x00\x00\x05\x01\x04\x02\x00\x07", 11);

// a length without room for the server ID and function code is refused, it used to loop forever
void modbus_length_test() {
    for (const char length : {0, 1}) {
        modbus_lib::TestServer server;
        auto *                 client = server.connect();
        std::string            bad    = MODBUS_REQUEST;
        bad[5]                        = length;
        client->receive(bad);
        TEST_ASSERT_EQUAL(9, client->sent.size());
        TEST_ASSERT_BITS_HIGH(0x80, client->sent[7]); // error reply
        client->sent.clear();
        client->receive(MODBUS_REQUEST);
        TEST_ASSERT_TRUE(client->sent == MODBUS_REPLY);
        client->on_disconnect(client->arg, client);
    }
}

// a request may arrive in any number of parts, and more than one at a time
void modbus_split_request_test() {
    modbus_lib::TestServer server;
    auto *                 client = server.connect();
    for (size_t i = 1; i < MODBUS_REQUEST.size(); i++) {
        client->sent.clear();
        client->receive(MODBUS_REQUEST.substr(0, i));
        TEST_ASSERT_EQUAL(0, client->sent.size());
        client->receive(MODBUS_REQUEST.substr(i));
        TEST_ASSERT_TRUE(client->sent == MODBUS_REPLY);
    }
    client->sent.clear();
    client->receive(MODBUS_REQUEST + MODBUS_REQUEST);
    TEST_ASSERT_TRUE(client->sent == MODBUS_REPLY + MODBUS_REPLY);

    // gone with a reply that didn't fit and half a request
    client->room = 0;
    client->receive(MODBUS_REQUEST + MODBUS_REQUEST.substr(0, 5));
    client->on_disconnect(client->arg, client);
    TEST_ASSERT_EQUAL(0, server.activeClients());
}

void run_modbus_server_tests() {
    RUN_TEST(modbus_length_test);
    RUN_TEST(modbus_split_request_test);
}
