// Telnet console, see lib/uuid-telnet. Built here against the fake network in test/telnet_stubs

#include <WiFi.h>

#define WiFiClient telnet_stubs::Client
#define WiFiServer telnet_stubs::Server
#define IPAddress telnet_stubs::Address
#include "../../lib/uuid-telnet/src/stream.cpp"
#include "../../lib/uuid-telnet/src/telnet.cpp"
#undef WiFiClient
#undef WiFiServer
#undef IPAddress

namespace telnet_test {

using telnet_stubs::Client;
using telnet_stubs::Connection;
using uuid::telnet::TelnetService;
using uuid::telnet::TelnetStream;

static constexpr unsigned long WRITE_TIMEOUT = 20;

struct Session {
    std::shared_ptr<Connection> connection = std::make_shared<Connection>();
    Client                      client{connection};
    TelnetStream                stream{client, WRITE_TIMEOUT};

    size_t write(const std::string & data) {
        return stream.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
    }

    // everything the console gets from these raw bytes
    std::string receive(const std::string & raw) {
        connection->in = raw;
        std::string text;
        while (!connection->in.empty()) {
            const int c = stream.read();
            if (c != -1) {
                text.push_back(static_cast<char>(c));
            }
        }
        stream.read(); // sends the replies
        return text;
    }
};

static void assert_bytes(const std::string & expected, const std::string & actual) {
    TEST_ASSERT_EQUAL(expected.size(), actual.size());
    if (!expected.empty()) { // Unity fails on a zero length
        TEST_ASSERT_EQUAL_MEMORY(expected.data(), actual.data(), expected.size());
    }
}

static std::shared_ptr<uuid::console::Shell> make_shell(Stream & stream) {
    return std::make_shared<uuid::console::Shell>(stream, std::make_shared<uuid::console::Commands>(), 0, 0);
}

static std::shared_ptr<Connection> connect(TelnetService & service) {
    auto connection        = std::make_shared<Connection>();
    telnet_stubs::incoming = connection;
    service.loop();
    return connection;
}

} // namespace telnet_test

using namespace std::string_literals; // the data has NUL bytes in it

void telnet_test_write() {
    telnet_test::Session s;
    TEST_ASSERT_EQUAL(5, s.write("hello"));
    TEST_ASSERT_EQUAL(0, s.connection->out.size()); // kept until the next read
    s.stream.read();
    telnet_test::assert_bytes("hello", s.connection->out);

    // more than the buffer, in order and complete
    std::string text;
    for (int i = 0; i < 2000; i++) {
        text.push_back(static_cast<char>('a' + i % 26));
    }
    s.connection->out.clear();
    TEST_ASSERT_EQUAL(text.size(), s.write(text));
    s.stream.read();
    telnet_test::assert_bytes(text, s.connection->out);
}

// a CR without LF is followed by NUL and 0xFF is doubled, the same for single bytes and blocks
void telnet_test_write_escapes() {
    const std::string data     = "\r\n\ra\r\xFF"s;
    const std::string expected = "\r\n\r\0a\r\0\xFF\xFF"s;

    telnet_test::Session block;
    TEST_ASSERT_EQUAL(data.size(), block.write(data));
    block.stream.read();
    telnet_test::assert_bytes(expected, block.connection->out);

    telnet_test::Session single;
    for (char c : data) {
        TEST_ASSERT_EQUAL(1, single.stream.write(static_cast<uint8_t>(c)));
    }
    single.stream.read();
    telnet_test::assert_bytes(expected, single.connection->out);
}

void telnet_test_read() {
    telnet_test::Session s;
    telnet_test::assert_bytes("a\rb\xFF", s.receive("a\r\0b\xFF\xFF"s));
    telnet_test::assert_bytes("\x03\x08\x15", s.receive("\xFF\xF4\xFF\xF7\xFF\xF8"s)); // interrupt, erase character, erase line
    telnet_test::assert_bytes("ab",
                              s.receive("a\xFF\xFA\x18xyz\xFF\xFFz\xFF\xF0"
                                        "b"s)); // sub-negotiation is skipped
    telnet_test::assert_bytes("b",
                              s.receive("\xFF\xFA\x18\xFF\xF1"
                                        "a\xFF\xF0"
                                        "b"s)); // also with an invalid command in it
    TEST_ASSERT_EQUAL(0, s.connection->out.size());

    s.connection->in = "x";
    TEST_ASSERT_EQUAL(1, s.stream.available());
    TEST_ASSERT_EQUAL('x', s.stream.peek());
    TEST_ASSERT_EQUAL('x', s.stream.read());
    TEST_ASSERT_EQUAL(0, s.stream.available());
}

void telnet_test_options() {
    const std::pair<std::string, std::string> replies[] = {
        {"\xFF\xFB\x01"s, "\xFF\xFE\x01"s}, // WILL echo: DONT
        {"\xFF\xFB\x03"s, "\xFF\xFD\x03"s}, // WILL suppress go ahead: DO
        {"\xFF\xFB\x18"s, "\xFF\xFE\x18"s}, // WILL terminal type: DONT
        {"\xFF\xFD\x01"s, ""s},             // DO echo: already on
        {"\xFF\xFD\x18"s, "\xFF\xFC\x18"s}, // DO terminal type: WONT
        {"\xFF\xFE\x00"s, "\xFF\xFB\x00"s}, // DONT binary: WILL
    };
    for (const auto & reply : replies) {
        telnet_test::Session s;
        telnet_test::assert_bytes("", s.receive(reply.first));
        telnet_test::assert_bytes(reply.second, s.connection->out);
    }
}

// a client that only sends commands doesn't hold up the main loop
void telnet_test_command_flood() {
    telnet_test::Session s;
    for (int i = 0; i < 500; i++) {
        s.connection->in += "\xFF\xF1"; // no operation
    }
    s.connection->in += "a";
    TEST_ASSERT_EQUAL(-1, s.stream.read());
    TEST_ASSERT_GREATER_THAN(900, s.connection->in.size());
    telnet_test::assert_bytes("a", s.receive(s.connection->in)); // and the rest is still read correctly
}

// a client that stopped reading is disconnected after the write timeout
void telnet_test_stuck_client() {
    telnet_test::Session s;
    s.connection->fill();
    const std::string text(5000, 'x');
    const uint32_t    start = millis();
    TEST_ASSERT_LESS_THAN(text.size(), s.write(text));
    TEST_ASSERT_LESS_THAN(1000, millis() - start);
    TEST_ASSERT_FALSE(s.connection->open);
    TEST_ASSERT_EQUAL(0, s.connection->out.size());
}

// the last message, "Login incorrect" for example, is sent when nothing reads any more
void telnet_test_last_message() {
    std::weak_ptr<uuid::console::Shell> shell;
    telnet_test::TelnetService          service([&](Stream & stream, const telnet_stubs::Address &, uint16_t) {
        auto s = telnet_test::make_shell(stream);
        shell  = s;
        return s;
    });
    auto                                connection = telnet_test::connect(service);
    TEST_ASSERT_EQUAL(5, connection->options[TCP_KEEPIDLE]);
    TEST_ASSERT_EQUAL(5, connection->options[TCP_KEEPINTVL]);
    TEST_ASSERT_EQUAL(5, connection->options[TCP_KEEPCNT]);

    shell.lock()->delay_until(0, [](uuid::console::Shell & shell) {
        shell.println("Login incorrect");
        shell.stop();
    });
    uuid::console::Shell::loop_all();
    TEST_ASSERT_TRUE(shell.expired());
    service.loop();
    TEST_ASSERT_TRUE(connection->out.find("Login incorrect\r\n") != std::string::npos);
}

void telnet_test_connection_limit() {
    telnet_test::TelnetService service([](Stream & stream, const telnet_stubs::Address &, uint16_t) { return telnet_test::make_shell(stream); });
    service.maximum_connections(1);

    auto first  = telnet_test::connect(service);
    auto second = telnet_test::connect(service);
    TEST_ASSERT_TRUE(first->open);
    TEST_ASSERT_FALSE(second->open);
    telnet_test::assert_bytes("Maximum connection limit reached\r\n", second->out);

    // the slot is free again once the client is gone
    first->open = false;
    service.loop();
    uuid::console::Shell::loop_all();
    service.loop();
    auto third = telnet_test::connect(service);
    TEST_ASSERT_TRUE(third->open);

    third->open = false;
    service.loop();
    uuid::console::Shell::loop_all();
    service.loop();
}

void run_telnet_tests() {
    RUN_TEST(telnet_test_write);
    RUN_TEST(telnet_test_write_escapes);
    RUN_TEST(telnet_test_read);
    RUN_TEST(telnet_test_options);
    RUN_TEST(telnet_test_command_flood);
    RUN_TEST(telnet_test_stuck_client);
    RUN_TEST(telnet_test_last_message);
    RUN_TEST(telnet_test_connection_limit);
}
