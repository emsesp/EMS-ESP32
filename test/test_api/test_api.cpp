/*
 * EMS-ESP - https://github.com/emsesp/EMS-ESP32
 * Copyright (C) 2020-2026 The EMS-ESP authors and contributors
 * 
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

// tip: use https://jsondiff.com/ to compare the expected and actual responses.

#include <Arduino.h>
#include <unity.h>
#include <emsesp.h>

#include "ESPAsyncWebServer.h"
#include "web/WebAPIService.h"
#include "devices/thermostat.h"
#include "core/tz_rule.h"
#include "test_shuntingYard.h"

using namespace emsesp;

// forward declarations
void         run_tests();
const char * call_url(const char * url);

AsyncWebServer * webServer;
ESP32React *     esp32React;
WebAPIService *  webAPIService;
EMSESP           application;
FS               dummyFS;

std::shared_ptr<EMSESPConsole> shell;
char                           output_buffer[4096];

class TestStream : public Stream {
  public:
    int available() override {
        return 1;
    }
    int read() override {
        return '\n';
    };
    int peek() override {
        return '\n';
    };
    size_t write(uint8_t data __attribute__((unused))) override {
        return 1;
    }
    size_t write(const uint8_t * buffer __attribute__((unused)), size_t size) override {
        strcat(output_buffer, (const char *)buffer); // store output in our temp buffer, strings only
        return size;
    }
    void flush() override {
        output_buffer[0] = '\0'; // empty the temp buffer
    }
};
static TestStream stream;

// load the tests
// this is generated from this file when compiled with -DEMSESP_UNITY_CREATE
// copy the output to the test_api.h file
#ifndef EMSESP_UNITY_CREATE
#include "test_api.h"
#endif

// Unity's setup call - is called before each test - empty for now
void setUp() {
}

// Unity's teardown call - is called after each test - empty for now
void tearDown() {
}

// simulates a telegram straight from UART, but without the CRC which is added automatically
void uart_telegram(const std::vector<uint8_t> & rx_data) {
    uint8_t len = rx_data.size();
    uint8_t data[50];
    uint8_t i = 0;
    while (len--) {
        data[i] = rx_data[i];
        i++;
    }
    data[i] = EMSESP::rxservice_.calculate_crc(data, i);
    EMSESP::incoming_telegram(data, i + 1);
}

// simulates a telegram from a "string" of hex values
void uart_telegram(const char * rx_data) {
    // since the telegram data is a const, make a copy. add 1 to grab the \0 EOS
    char telegram[(EMS_MAX_TELEGRAM_LENGTH * 3) + 1];
    for (uint8_t i = 0; i < strlen(rx_data); i++) {
        telegram[i] = rx_data[i];
    }
    telegram[strlen(rx_data)] = '\0'; // make sure its terminated

    uint8_t count = 0;
    char *  p;
    char    value[10] = {0};

    uint8_t data[EMS_MAX_TELEGRAM_LENGTH];

    // get first value, which should be the src
    if ((p = strtok(telegram, " ,"))) { // delimiter
        strlcpy(value, p, 10);
        data[0] = (uint8_t)strtol(value, 0, 16);
    }

    // and iterate until end
    while (p != 0) {
        if ((p = strtok(nullptr, " ,"))) {
            strlcpy(value, p, 10);
            uint8_t val   = (uint8_t)strtol(value, 0, 16);
            data[++count] = val;
        }
    }

    if (count == 0) {
        return; // nothing to send
    }

    data[count + 1] = EMSESP::rxservice_.calculate_crc(data, count + 1); // add CRC

    EMSESP::incoming_telegram(data, count + 2);
}

// add an EMS device and register it
void add_device(uint8_t device_id, uint8_t product_id) {
    uart_telegram({device_id, 0x49, EMSdevice::EMS_TYPE_VERSION, 0, product_id, 1, 0});
}

// add our EMS test devices
void add_devices() {
    //
    // boiler
    //
    add_device(0x08, 123); // Nefit Trendline

    // UBAuptime
    uart_telegram({0x08, 0x49, 0x14, 00, 0x3C, 0x1F, 0xAC, 0x70});

    // Boiler -> Me, UBAMonitorFast(0x18), telegram: 08 00 18 00 00 02 5A 73 3D 0A 10 65 40 02 1A 80 00 01 E1 01 76 0E 3D 48 00 C9 44 02 00 (#data=25)
    uart_telegram({0x08, 0x00, 0x18, 0x00, 0x00, 0x02, 0x5A, 0x73, 0x3D, 0x0A, 0x10, 0x65, 0x40, 0x02, 0x1A,
                   0x80, 0x00, 0x01, 0xE1, 0x01, 0x76, 0x0E, 0x3D, 0x48, 0x00, 0xC9, 0x44, 0x02, 0x00});

    // Boiler -> Me, UBAParameterWW(0x33), telegram: 08 49 33 00 08 FF 34 FB 00 28 00 00 46 00 FF FF 00 (#data=13)
    uart_telegram({0x08, 0x49, 0x33, 0x00, 0x08, 0xFF, 0x34, 0xFB, 0x00, 0x28, 0x00, 0x00, 0x46, 0x00, 0xFF, 0xFF, 0x00});

    //
    // thermostat
    //
    add_device(0x10, 192); // FW120

    // HC1 - 3
    uart_telegram({0x90, 0x00, 0xFF, 0x00, 0x00, 0x6F, 0x03, 0x02, 0x00, 0xCD, 0x00, 0xE4});
    uart_telegram({0x90, 0x00, 0xFF, 0x00, 0x00, 0x70, 0x02, 0x01, 0x00, 0xCE, 0x00, 0xE5});
    uart_telegram({0x90, 0x00, 0xFF, 0x00, 0x00, 0x71, 0x01, 0x02, 0x00, 0xCF, 0x00, 0xE6});

    // send the telegrams
    EMSESP::rxservice_.loop();
}

// call the endpoint and get the response, GET
const char * call_url(const char * url) {
    AsyncWebServerRequest request;
    request.method(HTTP_GET);
    request.url(url);
    webAPIService->webAPIService(&request);
    return webAPIService->getResponse();
}

// call the endpoint and get the response, using a POST
const char * call_url(const char * url, const char * data) {
    JsonDocument doc;
    JsonVariant  json;

    deserializeJson(doc, data);
    json = doc.as<JsonVariant>();

    AsyncWebServerRequest request;
    request.method(HTTP_POST);
    request.url(url);
    webAPIService->webAPIService(&request, json);
    return webAPIService->getResponse();
}

// capture the response and print it out as a test, auto-generates the test functions
// use with -DEMSESP_UNITY_CREATE in the platformio build flags
// only needs to be done once
void capture(const char * url = nullptr) {
    static uint8_t count = 1;

    if (count == 1) {
        Serial.println();
        Serial.println("// ---------- START - CUT HERE ----------");
        Serial.println();
    }

    if (url) {
        // call API, store the response in a string
        std::string response = call_url(url);

        // escape all special characters for C++ string literal
        std::string escaped_response;
        escaped_response.reserve(response.length() * 2); // pre-allocate for efficiency

        for (char c : response) {
            switch (c) {
            case '\n':
                escaped_response += "\\n";
                break;
            case '\r':
                escaped_response += "\\r";
                break;
            case '\t':
                escaped_response += "\\t";
                break;
            case '\\':
                escaped_response += "\\\\";
                break;
            case '\"':
                escaped_response += "\\\"";
                break;
            default:
                escaped_response += c;
                break;
            }
        }

        Serial.printf("void test_%d() {\n", count++);
        Serial.print("    auto expected_response = \"");
        Serial.print(escaped_response.c_str());
        Serial.println("\";");
        Serial.printf("    TEST_ASSERT_EQUAL_STRING(expected_response, call_url(\"%s\"));\n", url);
        Serial.println("}");
        Serial.println();
    } else {
        // no args means last call, create the run_tests function
        Serial.println("void run_tests() {");
        for (uint8_t i = 1; i < count; i++) {
            Serial.printf("    RUN_TEST(test_%d);\n", i);
        }
        Serial.println("}");
        Serial.println();
        Serial.println("// ---------- END - CUT HERE ----------");
        Serial.println();
        Serial.println();
    }
}

// Functions for backup, just in case we don't have generated functions yet
// void test1() {
//     TEST_ASSERT(expected_response != nullptr);
// }
// void run_tests() {
//     RUN_TEST(test1);
// }

void manual_test1() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"cmd\":\"send\",\"data\":\"0B 90 FF 13 01 01 B9 01\"}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api/system", data));
}

void manual_test2() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"value\":12}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api/thermostat/seltemp", data));
}

void manual_test3() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"device\":\"thermostat\", \"cmd\":\"hc2.seltemp\",\"value\":14}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api", data));
}

void manual_test4() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"entity\":\"seltemp\",\"value\":11}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api/thermostat", data));
}

void manual_test5() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"value\":11}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api/analogsensor/test_analogsensor4", data));
}

void manual_test6() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"value\":10,\"id\":33}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api/analogsensor/setvalue", data));
}

void manual_test7() {
    auto expected_response = "[{}]"; // empty is good
    char data[]            = "{\"value\":9}";

    TEST_ASSERT_EQUAL_STRING(expected_response, call_url("/api/custom/test_ram", data));
}

void manual_test8() {
    const char * response = call_url("/api/boiler/metrics");

    TEST_ASSERT_NOT_NULL(response);
    TEST_ASSERT_TRUE(strlen(response) > 0);

    TEST_ASSERT_TRUE(strstr(response, "# HELP") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, "# TYPE") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, "emsesp_") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, " gauge") != nullptr);

    if (strstr(response, ", enum, (") != nullptr) {
        TEST_ASSERT_TRUE(strstr(response, ", enum, (") != nullptr);
        TEST_ASSERT_TRUE(strstr(response, ")") != nullptr);
    }
    TEST_ASSERT_TRUE(strstr(response, "emsesp_tapwateractive") != nullptr || strstr(response, "emsesp_selflowtemp") != nullptr
                     || strstr(response, "emsesp_curflowtemp") != nullptr);
}

void manual_test9() {
    const char * response = call_url("/api/thermostat/metrics");

    TEST_ASSERT_NOT_NULL(response);
    TEST_ASSERT_TRUE(strlen(response) > 0);

    TEST_ASSERT_TRUE(strstr(response, "# HELP") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, "# TYPE") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, "emsesp_") != nullptr);

    if (strstr(response, ", enum, (") != nullptr) {
        TEST_ASSERT_TRUE(strstr(response, ", enum, (") != nullptr);
        TEST_ASSERT_TRUE(strstr(response, ")") != nullptr);
    }
    if (strstr(response, "circuit=") != nullptr) {
        TEST_ASSERT_TRUE(strstr(response, "{circuit=") != nullptr);
    }
}

void manual_test10() {
    const char * response = call_url("/api/system/metrics");

    TEST_ASSERT_NOT_NULL(response);
    TEST_ASSERT_TRUE(strlen(response) > 0);

    TEST_ASSERT_TRUE(strstr(response, "# HELP") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, "# TYPE") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, "emsesp_") != nullptr);
    TEST_ASSERT_TRUE(strstr(response, " gauge") != nullptr);

    if (strstr(response, ", enum, (") != nullptr) {
        TEST_ASSERT_TRUE(strstr(response, ", enum, (") != nullptr);
        TEST_ASSERT_TRUE(strstr(response, ")") != nullptr);
    }
    // Check for some expected system metrics
    TEST_ASSERT_TRUE(strstr(response, "emsesp_system_") != nullptr || strstr(response, "emsesp_network_") != nullptr
                     || strstr(response, "emsesp_api_") != nullptr);

    // Check for _info metrics if present
    if (strstr(response, "_info") != nullptr) {
        TEST_ASSERT_TRUE(strstr(response, "_info{") != nullptr || strstr(response, "_info ") != nullptr);
    }

    // Check for device metrics if devices are present
    if (strstr(response, "device") != nullptr) {
        TEST_ASSERT_TRUE(strstr(response, "emsesp_device_") != nullptr);
    }
}

void test_mqtt_climate_action_boolean_formats() {
    const struct {
        uint8_t      format;
        const char * literal;
    } cases[] = {
        {BOOL_FORMAT_ONOFF_STR, "'an'"},
        {BOOL_FORMAT_ONOFF_STR_CAP, "'AN'"},
        {BOOL_FORMAT_TRUEFALSE_STR, "'true'"},
        {BOOL_FORMAT_TRUEFALSE, "true"},
        {BOOL_FORMAT_10_STR, "'1'"},
        {BOOL_FORMAT_10, "1"},
    };

    const auto old_format = EMSESP::system_.bool_format();
    const auto old_locale = EMSESP::system_.locale();
    for (const auto & item : cases) {
        EMSESP::system_.locale("de");
        EMSESP::system_.bool_format(item.format);
        JsonDocument discovery;
        Mqtt::add_ha_climate_action(discovery.to<JsonObject>());
        EMSESP::system_.bool_format(old_format);
        EMSESP::system_.locale(old_locale.c_str());

        const std::string comparison = std::string("value_json.heatingactive==") + item.literal + "%}";
        TEST_ASSERT_NOT_NULL_MESSAGE(strstr(discovery["act_tpl"] | "", comparison.c_str()), item.literal);
    }
}

void run_manual_tests() {
    RUN_TEST(manual_test1);
    RUN_TEST(manual_test2);
    RUN_TEST(manual_test3);
    RUN_TEST(manual_test4);
    RUN_TEST(manual_test5);
    RUN_TEST(manual_test6);
    RUN_TEST(manual_test7);
    RUN_TEST(manual_test8);
    RUN_TEST(manual_test9);
    RUN_TEST(manual_test10);
    RUN_TEST(test_mqtt_climate_action_boolean_formats);
}

const char * run_console_command(const char * command) {
    output_buffer[0] = '\0'; // empty the temp buffer
    shell->invoke_command(command);

    // The buffer now contains a prompt, the command, the output and a \r\n
    // remove the \r\n at the end
    char * p = strstr(output_buffer, "\r\n");
    if (p) {
        *p = '\0';
    }

    // Now go to just after the prompt and command
    p = output_buffer + 7 + strlen(command);

    // Serial.println("Output:");
    // Serial.print(p);
    // Serial.println();

    return p;
}

void console_test1() {
    auto expected_response = "Log level: DEBUG";
    TEST_ASSERT_EQUAL_STRING(expected_response, run_console_command("log"));
}

void console_test2() {
    auto expected_response = "";
    TEST_ASSERT_EQUAL_STRING(expected_response, run_console_command("call thermostat mode auto"));
}

void console_test3() {
    // test bad command
    auto expected_response = "Bad syntax. Check arguments.";
    TEST_ASSERT_EQUAL_STRING(expected_response, run_console_command("call thermostat mode bad"));
}

// feeds keys to a shell, one at a time as from telnet or serial
class KeyStream : public Stream {
  public:
    explicit KeyStream(const std::string & keys)
        : keys_(keys) {
    }
    int available() override {
        return keys_.length() - pos_;
    }
    int read() override {
        return pos_ < keys_.length() ? (unsigned char)keys_[pos_++] : -1;
    }
    int peek() override {
        return pos_ < keys_.length() ? (unsigned char)keys_[pos_] : -1;
    }
    size_t write(uint8_t data) override {
        return write(&data, 1);
    }
    size_t write(const uint8_t * buffer, size_t size) override {
        output_.append(reinterpret_cast<const char *>(buffer), size);
        return size;
    }
    void flush() override {
    }

    std::string output_;

  private:
    std::string keys_;
    size_t      pos_ = 0;
};

// returns the arguments of every "run" command the keys executed, each ending with a |
std::string run_keys(const std::string & keys) {
    using namespace uuid::console;
    std::string result;
    auto        commands = std::make_shared<Commands>();
    commands->add_command(0, 0, {"run"}, {"[text]"}, [&](Shell &, const std::vector<std::string> & arguments) {
        result += (arguments.empty() ? "" : arguments[0]) + "|";
    });
    // two devices with the same command
    commands->add_command(
        0,
        0,
        {"pick"},
        {"<name>"},
        [&](Shell &, const std::vector<std::string> & arguments) { result += arguments[0] + "|"; },
        [](Shell &, const std::vector<std::string> &, const std::string &) -> const std::vector<std::string> {
            return {"a_name_that_is_not_stored_inline", "a_name_that_is_not_stored_inline"};
        });
    commands->add_command(0, 0, {"help"}, [&](Shell &, const std::vector<std::string> &) { result += "F1|"; });
    commands->add_command(0, 0, {"stop"}, [](Shell & shell, const std::vector<std::string> &) { shell.stop(); });
    commands->add_command(0, 0, {"ask"}, [&](Shell & shell, const std::vector<std::string> &) {
        shell.enter_password("?",
                             [&](Shell &, bool completed, const std::string & password) { result += "password " + (completed ? password : "refused") + "|"; });
    });
    commands->add_command(0, 0, string_vector{"call", "system", "settings"}, [&](Shell &, const std::vector<std::string> &) { result += "F10|"; });

    KeyStream key_stream(keys);
    auto      key_shell = std::make_shared<Shell>(key_stream, commands);
    key_shell->start();
    while (key_stream.available() && key_shell->running()) {
        key_shell->loop_one();
    }
    key_shell->stop();
    Shell::loop_all(); // unregisters it
    return result;
}

void console_keys_test() {
    // the cursor must stay inside the line, these crashed
    TEST_ASSERT_EQUAL_STRING("1|2|", run_keys("run 1;\033[D\rrun 2\r").c_str());
    TEST_ASSERT_EQUAL_STRING("|", run_keys(" run b\x17\r").c_str());
    TEST_ASSERT_EQUAL_STRING("|", run_keys(" a b\x17\x15run\r").c_str());
    TEST_ASSERT_EQUAL_STRING("", run_keys(" a b\x17x\r").c_str());

    // a full telegram fits, 31 bytes
    std::string telegram = "0B";
    for (uint8_t i = 1; i < 31; i++) {
        telegram += " 0B";
    }
    TEST_ASSERT_EQUAL_STRING((telegram + "|").c_str(), run_keys("run               \"" + telegram + "\"\r").c_str());

    // more commands on a line, a ; in quotes is text
    TEST_ASSERT_EQUAL_STRING("a;b|c|", run_keys("run \"a;b\"; run c\r").c_str());
    TEST_ASSERT_EQUAL_STRING("it's;|c|", run_keys("run \"it's;\";run c\r").c_str());
    TEST_ASSERT_EQUAL_STRING("a\"|c|", run_keys("run a\\\";run c\r").c_str());
    TEST_ASSERT_EQUAL_STRING("a|", run_keys("run a;stop;run b\r").c_str());
    TEST_ASSERT_EQUAL_STRING("password pw|c|", run_keys("ask;run b\rpw\rrun c\r").c_str());

    // Shift+Tab isn't F10, Ctrl+Left moves the cursor
    TEST_ASSERT_EQUAL_STRING("", run_keys("\033[Z").c_str());
    TEST_ASSERT_EQUAL_STRING("F10|", run_keys("\033[21~").c_str());
    TEST_ASSERT_EQUAL_STRING("ba|", run_keys("run a\033[1;5Db\r").c_str());

    // the Esc key alone is ignored
    TEST_ASSERT_EQUAL_STRING("P|", run_keys("run \033P\r").c_str());
    TEST_ASSERT_EQUAL_STRING("A|", run_keys("\033\rrun A\r").c_str());
    TEST_ASSERT_EQUAL_STRING("F1|", run_keys("\033OP").c_str());

    // completion with the same suggestion twice
    TEST_ASSERT_EQUAL_STRING("a_name_that_is_not_stored_inline|", run_keys("pick a_\t\r").c_str());

    // history: up to the oldest, then one down
    TEST_ASSERT_EQUAL_STRING("1|2|3|4|5|1|", run_keys("run 1\rrun 2\rrun 3\rrun 4\rrun 5\r\033[A\033[A\033[A\033[A\033[A\033[A\r").c_str());
    TEST_ASSERT_EQUAL_STRING("1|2|3|4|5|2|", run_keys("run 1\rrun 2\rrun 3\rrun 4\rrun 5\r\033[A\033[A\033[A\033[A\033[A\033[B\r").c_str());
}

void console_utf8_test() {
    TEST_ASSERT_EQUAL_STRING("M\u00fcller|", run_keys("run M\u00fcller\r").c_str());
    TEST_ASSERT_EQUAL_STRING("password p\u00e4ss|", run_keys("ask\rp\u00e4ss\r").c_str());

    // backspace, delete and the arrow keys take a whole character, of 2, 3 or 4 bytes
    TEST_ASSERT_EQUAL_STRING("ab|", run_keys("run a\u00fc\bb\r").c_str());
    TEST_ASSERT_EQUAL_STRING("password ab|", run_keys("ask\ra\u20ac\bb\r").c_str());
    TEST_ASSERT_EQUAL_STRING("ax\U0001F600|", run_keys("run a\U0001F600\033[Dx\r").c_str());
    TEST_ASSERT_EQUAL_STRING("a\u20acxb|", run_keys("run a\u20acb\033[D\033[D\033[Cx\r").c_str());
    TEST_ASSERT_EQUAL_STRING("ab|", run_keys("run a\u00fcb\033[D\033[D\033[3~\r").c_str());

    // Latin-1 or a character that is cut off is refused, not stored
    TEST_ASSERT_EQUAL_STRING("ok|", run_keys("run M\xfcller\rrun ok\r").c_str());
    TEST_ASSERT_EQUAL_STRING("password refused|", run_keys("ask\rp\xe4ss\r").c_str());
    TEST_ASSERT_EQUAL_STRING("password refused|", run_keys("ask\rp\xc3\r").c_str());
}

void console_log_test() {
    using namespace uuid::console;

    // the screen cursor goes back to its place after a log message
    KeyStream key_stream("run a\u00fcb\033[D\033[D");
    auto      key_shell = std::make_shared<Shell>(key_stream, std::make_shared<Commands>());
    key_shell->start();
    while (key_stream.available()) {
        key_shell->loop_one();
    }
    key_stream.output_.clear();
    Shell::logger().info("hello");
    key_shell->loop_one();
    TEST_ASSERT_NOT_NULL(strstr(key_stream.output_.c_str(), "hello"));
    TEST_ASSERT_NOT_NULL(strstr(key_stream.output_.c_str(), "$ run a\u00fcb\033[2D"));
    key_shell->stop();

    // nothing is logged before the login, also when another task logs while the banner is shown
    class LoginShell : public Shell {
      public:
        using Shell::Shell;

      protected:
        void display_banner() override {
            Shell::logger().info("secret");
            enter_password("Password: ", [](Shell &, bool, const std::string &) {});
            Shell::logger().info("secret");
        }
    };
    KeyStream login_stream("");
    auto      login_shell = std::make_shared<LoginShell>(login_stream, std::make_shared<Commands>());
    login_shell->start();
    Shell::logger().info("secret");
    login_shell->loop_one();
    TEST_ASSERT_NOT_NULL(strstr(login_stream.output_.c_str(), "Password: "));
    TEST_ASSERT_NULL(strstr(login_stream.output_.c_str(), "secret"));
    login_shell->stop();
    Shell::loop_all(); // unregisters both
}

// simulate console commands
void run_console_tests() {
    RUN_TEST(console_test1);
    RUN_TEST(console_test2);
    RUN_TEST(console_test3);
    RUN_TEST(console_keys_test);
    RUN_TEST(console_utf8_test);
    RUN_TEST(console_log_test);
}

// auto-generate the tests
void create_tests() {
    // These match the calls in test_api.h
    // They are all READ calls, no POST or PUT. We use the manual tests for those.

    // this first section should all pass
    capture("/api/boiler");
    capture("/api/boiler/commands");
    capture("/api/boiler/values");
    capture("/api/boiler/info");
    // capture("/api/boiler/entities"); // skipping since payload is too large
    capture("/api/boiler/metrics");
    capture("/api/boiler/comfort");
    capture("/api/boiler/comfort/value");
    capture("/api/boiler/comfort/fullname");
    capture("/api/boiler/outdoortemp");
    capture("/api/boiler/dhw/chargetype");
    capture("/api/boiler/dhw.chargetype/writeable");
    capture("/api/boiler/flamecurr/value");

    // thermostat
    capture("/api/thermostat");
    capture("/api/thermostat/hc1/values");
    capture("/api/thermostat/metrics");
    capture("/api/thermostat/hc1/seltemp");
    capture("/api/thermostat/hc2/seltemp");

    // custom
    capture("/api/custom");
    capture("/api/custom/info");
    capture("/api/custom/test_seltemp");
    capture("/api/custom/test_seltemp/value");
    capture("/api/custom/test_custom");

    // system
    capture("/api/system");
    capture("/api/system/info");
    capture("/api/system/metrics");
    capture("/api/system/settings/locale");
    capture("/api/system/fetch");
    capture("/api/system/network/values");

    // scheduler
    capture("/api/scheduler");
    capture("/api/scheduler/info");
    capture("/api/scheduler/test_scheduler");

    // temperaturesensor
    capture("/api/temperaturesensor");
    capture("/api/temperaturesensor/info");
    capture("/api/temperaturesensor/test_tempsensor2");
    capture("/api/temperaturesensor/0B_0C0D_0E0F_1011");
    capture("/api/temperaturesensor/test_tempsensor2/value");

    // analogsensor
    capture("/api/analogsensor");
    capture("/api/analogsensor/info");
    capture("/api/analogsensor/test_analogsensor1");
    capture("/api/analogsensor/test_analogsensor1/offset");

    //
    // these next tests should all fail...
    //

    capture("/api/boiler2");
    capture("/api/boiler/bad/value");
    capture("/api/boiler/comfort/valu");

    // system
    capture("/api/system/settings/locale2");
    capture("/api/system/settings2");
    capture("/api/system/settings2/locale2");

    // scheduler
    capture("/api/scheduler/test_scheduler2");
    capture("/api/scheduler/test_scheduler/val");
    capture("/api/scheduler/test_scheduler2/val2");

    // custom
    capture("/api/custom/test_seltemp2");
    capture("/api/custom/test_seltemp/val");

    // temperaturesensor
    capture("/api/temperaturesensor/test_sensor20");
    capture("/api/temperaturesensor/0B_0C0D_0E0F_XXXX");
    capture("/api/temperaturesensor/test_tempsensor2/bad");

    // analogsensor
    capture("/api/analogsensor/test_analogsensor1/bad");
    capture("/api/analogsensor/test_analog10");
    capture("/api/analogsensor/test_analog10/bad2");

    // **************************************************************************************************
    // Finish
    capture(); // always end with this, this will create the run_test() function
}

// UI800/CS6800i weekly switch program: mode then time, 15-minute steps, decoded from the offset. #3520
void switchprog_test() {
    add_device(0x11, 253);                  // UI800
    uart_telegram("11 00 FF 00 01 A5 00 00 00 2A"); // hc1 monitor, selTemp 21°C
    // Mon 06:00 comfort, 18:00 eco. Tue 08:00 comfort, 16:00 eco. The other days are received but unused,
    // so the value is published whichever day the host clock says it is.
    uart_telegram("11 00 FF 00 01 C3 03 18 01 48 03 FF 03 FF 03 FF 03 FF 03 20 01 40 03 FF 03 FF 03 FF 03 FF");
    uart_telegram("11 00 FF 18 01 C3 03 FF 03 FF 03 FF 03 FF 03 FF 03 FF"); // Wed
    uart_telegram("11 00 FF 24 01 C3 03 FF 03 FF 03 FF 03 FF 03 FF 03 FF"); // Thu
    uart_telegram("11 00 FF 30 01 C3 03 FF 03 FF 03 FF 03 FF 03 FF 03 FF"); // Fri
    uart_telegram("11 00 FF 3C 01 C3 03 FF 03 FF 03 FF 03 FF 03 FF 03 FF"); // Sat
    uart_telegram("11 00 FF 48 01 C3 03 FF 03 FF 03 FF 03 FF 03 FF 03 FF"); // Sun
    // dhw: UI800 capture with Tue 05:30 Eco+, 08:00 Komfort, 21:00 Eco, 23:45 Off, so 2 = comfort, 3 = eco+ #3622
    uart_telegram("11 00 FF 00 01 FF 03 16 00 20 01 54 00 5F 03 FF 03 FF");
    uart_telegram("11 00 FF 0C 01 FF 03 16 02 20 01 54 00 5F 03 FF 03 FF");
    uart_telegram("11 00 FF 18 01 FF 03 16 00 20 01 54 00 5F 03 FF 03 FF");
    uart_telegram("11 00 FF 24 01 FF 03 16 00 20 01 54 00 5F 03 FF 03 FF");
    uart_telegram("11 00 FF 30 01 FF 03 16 00 20 01 54 00 5F 03 FF 03 FF");
    uart_telegram("11 00 FF 3C 01 FF 03 16 00 34 01 54 00 5F 03 FF 03 FF");
    uart_telegram("11 00 FF 48 01 FF 03 16 00 20 01 54 00 5F 00 FF 00 FF");
    EMSESP::rxservice_.loop();

    char monday[] = "{\"value\":\"mo\"}";
    call_url("/api/thermostat/hc1/switchtime", monday);
    const char * hc = call_url("/api/thermostat/hc1/switchtime");
    TEST_ASSERT_NOT_NULL(strstr(hc, "mo 06:00 comfort, 18:00 eco"));

    char tuesday[] = "{\"value\":\"tu\"}";
    call_url("/api/thermostat/hc1/switchtime", tuesday);
    hc = call_url("/api/thermostat/hc1/switchtime");
    TEST_ASSERT_NOT_NULL(strstr(hc, "tu 08:00 comfort, 16:00 eco"));

    char change[] = "{\"value\":\"mo 1 19:00 eco\"}";
    call_url("/api/thermostat/hc1/switchtime", change);
    hc = call_url("/api/thermostat/hc1/switchtime");
    TEST_ASSERT_NOT_NULL(strstr(hc, "tu 08:00 comfort, 16:00 eco"));
    call_url("/api/thermostat/hc1/switchtime", monday);
    hc = call_url("/api/thermostat/hc1/switchtime");
    TEST_ASSERT_NOT_NULL(strstr(hc, "mo 06:00 comfort, 19:00 eco"));

    char today[] = "{\"value\":\"today\"}";
    TEST_ASSERT_NULL(strstr(call_url("/api/thermostat/hc1/switchtime", today), "failed"));
    char write_today[] = "{\"value\":\"today 1 19:00 eco\"}";
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/thermostat/hc1/switchtime", write_today), "failed"));

    call_url("/api/thermostat/dhw/switchtime", tuesday);
    const char * dhw = call_url("/api/thermostat/dhw/switchtime");
    TEST_ASSERT_NOT_NULL(strstr(dhw, "tu 05:30 eco+, 08:00 comfort, 21:00 eco, 23:45 off"));
    // the heating program keeps 3 = comfort, only hot water uses the dhw/modetype order
    call_url("/api/thermostat/hc1/switchtime", monday);
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/thermostat/hc1/switchtime"), "mo 06:00 comfort"));

    // the whole week under /api #3623
    const char * week = call_url("/api/thermostat/hc1/switchprogram");
    TEST_ASSERT_NOT_NULL(strstr(week, "\"tag\":\"hc1\""));
    TEST_ASSERT_NOT_NULL(strstr(week, "\"time\":\"19:00\""));
    char program_b[] = "{\"value\":\"2\"}";
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/thermostat/hc1/switchprogram", program_b), "\"program\":2"));
    char bad[] = "{\"value\":\"3\"}";
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/thermostat/hc1/switchprogram", bad), "failed"));
    week = call_url("/api/thermostat/dhw/switchprogram");
    TEST_ASSERT_NOT_NULL(strstr(week, "\"tag\":\"dhw\""));
    TEST_ASSERT_NOT_NULL(strstr(week, "\"time\":\"05:30\""));
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/thermostat/dhw/circswitchprogram"), "\"tag\":\"circ\""));

    // a read-only API key: signed in, not admin
    JsonDocument doc;
    TEST_ASSERT_EQUAL(CommandRet::OK,
                      Command::call(EMSdevice::DeviceType::THERMOSTAT, "switchprogram", "", false, DeviceValueTAG::TAG_HC1, doc.to<JsonObject>(), true));
    TEST_ASSERT_EQUAL(7, doc["days"].size());
}

// CR50 (RC100 model) reads the hc program, only its times can be written, capture from #3623: every day 04:30 heating (03), 18:00 setback (01)
void cr50_switchprog_test() {
    add_device(0x19, 157);
    uart_telegram("19 00 FF 00 01 A6 00 00 00 2A"); // hc2 (0x19) monitor, hc1 is on the UI800
    uart_telegram("19 00 FF 00 01 C4 03 12 01 48 03 FF 01 FF 03 FF 01 FF 03 12 01 48 03 FF 01 FF 03 FF 01 FF");
    uart_telegram("19 00 FF 18 01 C4 03 12 01 48 03 FF 01 FF 03 FF 01 FF 03 12 01 48 03 FF 01 FF 03 FF 01 FF");
    uart_telegram("19 00 FF 30 01 C4 03 12 01 48 03 FF 01 FF 03 FF 01 FF 03 12 01 48 03 FF 01 FF 03 FF 01 FF");
    uart_telegram("19 00 FF 48 01 C4 03 12 01 48 03 FF 01 FF 03 FF 01 FF");
    EMSESP::rxservice_.loop();

    Thermostat * cr50 = nullptr;
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice && emsdevice->device_id() == 0x19 && emsdevice->device_type() == EMSdevice::DeviceType::THERMOSTAT) {
            cr50 = static_cast<Thermostat *>(emsdevice.get());
        }
    }
    TEST_ASSERT_NOT_NULL(cr50);

    JsonDocument doc;
    TEST_ASSERT_TRUE(cr50->switch_program_toJson(doc.to<JsonObject>(), 2, 0));
    TEST_ASSERT_FALSE(doc["rc300"].as<bool>());
    TEST_ASSERT_TRUE(doc["times_only"].as<bool>());
    TEST_ASSERT_TRUE(doc["complete"].as<bool>());
    TEST_ASSERT_EQUAL(2, doc["days"][6]["points"].size());
    TEST_ASSERT_EQUAL_STRING("04:30", doc["days"][6]["points"][0]["time"]);
    TEST_ASSERT_EQUAL_STRING("comfort", doc["days"][6]["points"][0]["mode"]);
    TEST_ASSERT_EQUAL_STRING("18:00", doc["days"][6]["points"][1]["time"]);
    TEST_ASSERT_EQUAL_STRING("eco", doc["days"][6]["points"][1]["mode"]);

    // program B is answered empty and dropped: only one program left
    TEST_ASSERT_EQUAL(2, doc["programs"].as<int>());
    cr50->toggle_fetch(0x044A, false);
    TEST_ASSERT_TRUE(cr50->switch_program_toJson(doc.to<JsonObject>(), 2, 0));
    TEST_ASSERT_EQUAL(1, doc["programs"].as<int>());

    // write: only the time changes, always with the mode the slot already has
    auto write = [](const char * value) {
        JsonDocument out;
        return Command::call(EMSdevice::DeviceType::THERMOSTAT, "switchtime", value, true, DeviceValueTAG::TAG_HC2, out.to<JsonObject>()) == CommandRet::OK;
    };
    auto sent = [](uint8_t offset, uint8_t mode, uint8_t time) {
        const auto queue = EMSESP::txservice_.queue();
        return std::any_of(queue.begin(), queue.end(), [&](const auto & item) {
            const auto & t = *item.telegram_;
            return t.operation == Telegram::Operation::TX_WRITE && t.dest == 0x19 && t.type_id == 0x2C4 && t.offset == offset && t.message_length == 2
                   && t.message_data[0] == mode && t.message_data[1] == time;
        });
    };
    TEST_ASSERT_TRUE(write("tu 1 20:00 eco"));
    TEST_ASSERT_TRUE(sent(14, 0x01, 80));
    TEST_ASSERT_TRUE(write("{\"day\":\"tu\",\"no\":2,\"time\":\"21:00\",\"mode\":\"comfort\",\"program\":1}"));
    TEST_ASSERT_TRUE(sent(16, 0x03, 84));
    TEST_ASSERT_TRUE(write("tu 2 not_set"));
    TEST_ASSERT_TRUE(sent(16, 0x03, 0xFF));
    TEST_ASSERT_TRUE(write("tu 1 not_set"));
    TEST_ASSERT_TRUE(sent(14, 0x01, 0xFF)); // keeps setback, the RC300 clears with 03
    TEST_ASSERT_FALSE(write("mo 0 05:00 eco"));     // slot 0 is heating
    TEST_ASSERT_FALSE(write("mo 0 05:00 off"));
    TEST_ASSERT_FALSE(write("mo 0 18:00 comfort")); // not before the setback at 18:00
    TEST_ASSERT_FALSE(write("mo 1 04:30 eco"));     // not after the heating at 04:30
    TEST_ASSERT_FALSE(write("mo 2 12:00 comfort")); // before slot 1

    // another pattern: not known to be safe, so read-only
    uart_telegram("19 00 FF 00 01 C4 02 12");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_TRUE(cr50->switch_program_toJson(doc.to<JsonObject>(), 2, 0));
    TEST_ASSERT_FALSE(doc["times_only"].as<bool>());
    TEST_ASSERT_FALSE(write("mo 0 05:00 eco+"));

    // no hot water program on an RC100
    TEST_ASSERT_FALSE(cr50->switch_program_dhw_toJson(doc.to<JsonObject>(), false));
}

// RC300 designtemp is the radiator (offset 4) or floor (offset 5) value of 0x2AF, picked by heatingtype from 0x29B.
// After a restart 0x2AF can come first, then the radiator value was shown for a floor circuit #3626
void designtemp_order_test() {
    add_device(0x11, 253);                          // UI800
    uart_telegram("11 00 FF 00 01 A5 00 00 00 2A"); // hc1 monitor
    EMSESP::rxservice_.loop();
    // the settings of a new circuit are read at once, not at the first slow fetch after 10 minutes. With hc2, the test build makes hc1 up front
    uart_telegram("11 00 FF 00 01 A6 00 00 00 2A"); // hc2 monitor
    EMSESP::rxservice_.loop();
    const auto first_reads = EMSESP::txservice_.queue();
    for (const uint16_t type_id : {0x29C, 0x472, 0x2B0, 0x422}) {
        TEST_ASSERT_TRUE_MESSAGE(std::any_of(first_reads.begin(),
                                             first_reads.end(),
                                             [type_id](const auto & item) {
                                                 return item.telegram_->type_id == type_id && item.telegram_->dest == 0x11
                                                        && item.telegram_->operation == Telegram::Operation::TX_READ;
                                             }),
                                 Helpers::hextoa(type_id).c_str());
    }
    EMSdevice * ui800 = nullptr; // not over /api: the FW120 at 0x10 has designtemp too and is found first
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice && emsdevice->device_id() == 0x11) {
            ui800 = emsdevice.get();
        }
    }
    TEST_ASSERT_NOT_NULL(ui800);
    auto designtemp = [ui800]() {
        JsonDocument doc;
        ui800->get_value_info(doc.to<JsonObject>(), "designtemp", DeviceValueTAG::TAG_HC1);
        std::string value;
        serializeJson(doc["value"], value);
        return value;
    };

    uart_telegram("11 00 FF 00 01 AF 00 00 00 00 4B 21 11 00 FF 00 00 00 00 FF"); // radiator 75, floor 33
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("null", designtemp().c_str()); // type not known yet, was 75 (radiator)

    uart_telegram("11 00 FF 00 01 9B 01 03 00 FF FF 01 05 30 52"); // heatingtype 3 = floor
    EMSESP::rxservice_.loop();
    const auto queue = EMSESP::txservice_.queue();
    TEST_ASSERT_TRUE(std::any_of(queue.begin(), queue.end(), [](const auto & item) {
        return item.telegram_->type_id == 0x2AF && item.telegram_->offset == 4 && item.telegram_->operation == Telegram::Operation::TX_READ;
    }));
    uart_telegram("11 00 FF 04 01 AF 4B 21"); // the answer
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("33", designtemp().c_str());
}

// MV200 power (0x58F) and energy counters (0x590) at the offsets found on a Bosch 5000c #3547
void ventilation_test() {
    add_device(0x51, 231);
    EMSESP::rxservice_.loop(); // creates the device
    uart_telegram("51 00 FF 00 04 8F 00 16 00 00 00 16 02 83 00 00 00 00");
    // 0x590 is 48 bytes, sent in two parts. The header holds the type minus 0x100: offsets 16-39, then 40-47
    uart_telegram("51 00 FF 10 04 90 00 00 01 F4 00 00 01 F4 00 01 E2 40 00 00 00 64 00 01 E1 DC 00 00 00 00");
    uart_telegram("51 00 FF 28 04 90 00 00 0B B8 00 0F 42 40");
    EMSESP::rxservice_.loop();

    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"22\"}]", call_url("/api/ventilation/ventpower/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"22\"}]", call_url("/api/ventilation/fanpower/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"643\"}]", call_url("/api/ventilation/heatrecoverypower/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"500\"}]", call_url("/api/ventilation/nrgcons24h/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"123456\"}]", call_url("/api/ventilation/nrgconstotal/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"123356\"}]", call_url("/api/ventilation/nrgconsfans/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"3000\"}]", call_url("/api/ventilation/nrgrecovered24h/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"1000000\"}]", call_url("/api/ventilation/nrgrecovered/value"));
}

// a write to 0x4DA with this offset, length, first and last byte is queued
static bool eebus_queued(uint8_t offset, uint8_t length, uint8_t first, uint8_t last) {
    for (const auto & item : EMSESP::txservice_.queue()) {
        const auto & t = *item.telegram_;
        if (t.type_id == 0x4DA && t.operation == Telegram::Operation::TX_WRITE) {
            if (t.dest == 0x4B && t.offset == offset && t.message_length == length && t.message_data[0] == first && t.message_data[length - 1] == last) {
                return true;
            }
        }
    }
    return false;
}

// EEBUS gateway: telegrams as the K40RF sends them, with a made-up SKI. The device comes in 4 parts to the thermostat
void eebus_test() {
    add_device(0x4B, 17);
    EMSESP::rxservice_.loop(); // creates the device
    TEST_ASSERT_NULL(strstr(call_url("/api/gateway/eebusstatus/value"), "api_data")); // nothing before the first 0x4D6

    uart_telegram("4B 00 FF 00 03 D6 06 00 00 00 00 00 00 00 63 01 01");
    uart_telegram("4B 00 FF 00 03 D7 63 FF FF 00 00 00 00");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"not paired\"}]", call_url("/api/gateway/eebusstatus/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"not paired\"}]", call_url("/api/gateway/eebuslpcstate/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"65535\"}]", call_url("/api/gateway/eebuslpclimit/value"));

    // nothing found yet, so nothing to pair, and nothing to unpair
    char pair[]   = "{\"value\":\"pair 1\"}";
    char unpair[] = "{\"value\":\"unpair\"}";
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/gateway/eebuspairing", pair), "failed"));
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/gateway/eebuspairing", unpair), "failed"));

    // "Box" as first device, the second place is unused
    uart_telegram("4B 10 FF 00 03 DF 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 FF");
    uart_telegram("4B 10 FF 14 03 DF 42 6F 78 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00");
    uart_telegram("4B 10 FF 00 03 E0 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"0102030405060708090A0B0C0D0E0F10111213FF\"}]", call_url("/api/gateway/eebusfoundski1/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"Box\"}]", call_url("/api/gateway/eebusfoundname1/value"));
    char pair2[] = "{\"value\":\"pair 2\"}";
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/gateway/eebuspairing", pair2), "failed"));

    // pairing writes the SKI to 0x4DA from offset 1
    TEST_ASSERT_EQUAL_STRING("[{}]", call_url("/api/gateway/eebuspairing", pair));
    TEST_ASSERT_TRUE(eebus_queued(1, 20, 0x01, 0xFF));

    // a search clears the list and ignores what still comes from the one before
    char search[] = "{\"value\":\"search\"}";
    TEST_ASSERT_EQUAL_STRING("[{}]", call_url("/api/gateway/eebuspairing", search));
    TEST_ASSERT_TRUE(eebus_queued(0, 1, 0xFF, 0xFF));
    TEST_ASSERT_NULL(strstr(call_url("/api/gateway/eebusfoundski1/value"), "0102"));
    uart_telegram("4B 10 FF 00 03 DF 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 FF");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_NULL(strstr(call_url("/api/gateway/eebusfoundski1/value"), "0102"));

    // the new list is read once the search is over
    EMSdevice * gateway = nullptr;
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice->device_id() == 0x4B) {
            gateway = emsdevice.get();
        }
    }
    auto reads = [] {
        const auto queue = EMSESP::txservice_.queue();
        return std::count_if(queue.begin(), queue.end(), [](const auto & item) {
            return item.telegram_->type_id >= 0x4DF && item.telegram_->type_id <= 0x4E3;
        });
    };
    gateway->load_tick();
    TEST_ASSERT_EQUAL(0, reads());
    TEST_ASSERT_FALSE(EMSESP::txservice_.tx_queue_empty()); // busy, like after a start
    delay(6000 * 1000UL); // standalone uptime is esp_timer_get_time() in us
    uuid::set_uptime();
    gateway->load_tick();
    TEST_ASSERT_EQUAL(5, reads());
    TEST_ASSERT_EQUAL(0x4DF, EMSESP::txservice_.queue().front().telegram_->type_id);
    gateway->load_tick();
    TEST_ASSERT_EQUAL(5, reads()); // not asked again while they wait

    uart_telegram("4B 10 FF 00 03 DF 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 FF");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/gateway/eebusfoundski1/value"), "0102"));

    // as seen on a K40RF: the SKI comes before the new status, so it is read again. 0x0A (no trust) and unknown values are paired too
    uart_telegram("4B 00 FF 00 03 D5 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 FF");
    uart_telegram("4B 00 FF 00 03 D6 0A 01");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"trust missing\"}]", call_url("/api/gateway/eebusstatus/value"));
    const auto queue = EMSESP::txservice_.queue();
    TEST_ASSERT_TRUE(std::any_of(queue.begin(), queue.end(), [](const auto & item) { return item.telegram_->type_id == 0x4D5; }));
    uart_telegram("4B 00 FF 00 03 D6 0B 01");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"disconnected\"}]", call_url("/api/gateway/eebusstatus/value"));

    // paired, the name comes before the SKI
    uart_telegram("4B 00 FF 00 03 D6 07 01");
    uart_telegram("4B 00 FF 14 03 D5 42 6F 78 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00");
    uart_telegram("4B 00 FF 00 03 D5 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F 10 11 12 13 FF");
    uart_telegram("4B 00 FF 00 03 D7 02 05 14");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"disconnected\"}]", call_url("/api/gateway/eebusstatus/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"0102030405060708090A0B0C0D0E0F10111213FF\"}]", call_url("/api/gateway/eebusski/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"Box\"}]", call_url("/api/gateway/eebusname/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"limited\"}]", call_url("/api/gateway/eebuslpcstate/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"1300\"}]", call_url("/api/gateway/eebuslpclimit/value"));
    uart_telegram("4B 00 FF 03 03 D7 10 68 00 78"); // sent on its own when it changes
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"4200\"}]", call_url("/api/gateway/eebusfailsafelimit/value"));
    TEST_ASSERT_EQUAL_STRING("[{\"api_data\":\"120\"}]", call_url("/api/gateway/eebusfailsafetime/value"));
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/gateway/eebuslpcsince/value"), ".20")); // dd.mm.20yy hh:mm
    uart_telegram("4B 00 FF 00 03 D7 01 FF FF");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_NULL(strstr(call_url("/api/gateway/eebuslpcsince/value"), ".20"));

    // a second device isn't paired over the first
    TEST_ASSERT_NOT_NULL(strstr(call_url("/api/gateway/eebuspairing", pair), "failed"));

    TEST_ASSERT_EQUAL_STRING("[{}]", call_url("/api/gateway/eebuspairing", unpair));
    TEST_ASSERT_TRUE(eebus_queued(21, 1, 0x55, 0x55));

    // unpaired: the gateway only sends the status, the SKI and name go too
    uart_telegram("4B 00 FF 00 03 D6 06 00");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_NULL(strstr(call_url("/api/gateway/eebusski/value"), "0102"));

    // the thermostat's flag for the energy manager is reset once, after the heat pump has dropped it.
    // Not with the FW120 of the other tests, there the byte is unknown
    auto resets = [] {
        const auto queue = EMSESP::txservice_.queue();
        return std::count_if(queue.begin(), queue.end(), [](const auto & item) {
            const auto & t = item.telegram_;
            return t->type_id == 0x240 && t->dest == 0x10 && t->offset == 24 && t->message_length == 1 && t->message_data[0] == 0;
        });
    };
    gateway->load_tick();
    TEST_ASSERT_EQUAL(0, resets());
    delay(361 * 1000 * 1000UL);
    uuid::set_uptime();
    gateway->load_tick();
    TEST_ASSERT_EQUAL(0, resets());

    // with a UI800, but paired again before the time is over
    EMSESP::emsdevices.push_back(
        std::make_unique<EMSdevice>(EMSdevice::DeviceType::THERMOSTAT, 0x10, 253, "", "UI800", EMSdevice::EMS_DEVICE_FLAG_UI800, EMSdevice::Brand::NO_BRAND));
    uart_telegram("4B 00 FF 00 03 D6 01 01");
    uart_telegram("4B 00 FF 00 03 D6 06 00");
    uart_telegram("4B 00 FF 00 03 D6 01 01");
    EMSESP::rxservice_.loop();
    delay(361 * 1000 * 1000UL);
    uuid::set_uptime();
    gateway->load_tick();
    TEST_ASSERT_EQUAL(0, resets());

    // unpaired at the thermostat: only the status changes, no command from us
    uart_telegram("4B 00 FF 00 03 D6 01 01");
    uart_telegram("4B 00 FF 00 03 D6 06 00");
    EMSESP::rxservice_.loop();
    gateway->load_tick();
    TEST_ASSERT_EQUAL(0, resets());
    delay(361 * 1000 * 1000UL);
    uuid::set_uptime();
    gateway->load_tick();
    gateway->load_tick();
    TEST_ASSERT_EQUAL(1, resets());
    EMSESP::emsdevices.pop_back();

    // the thermostat went offline with the time jump, the next tests need it online
    uart_telegram({0x90, 0x00, 0xFF, 0x00, 0x00, 0x6F, 0x03, 0x02, 0x00, 0xCD, 0x00, 0xE4});
    EMSESP::rxservice_.loop();
}

// a poll to EMS-ESP needs 3 valid telegrams before it until the bus is connected, then 1 is enough
// so a single incomplete telegram on a busy bus doesn't drop the connection, see https://github.com/emsesp/EMS-ESP32/issues/3576
void poll_trust_test() {
    EMSbus::rx_error();
    TEST_ASSERT_FALSE(EMSbus::poll_trusted(true));
    TEST_ASSERT_FALSE(EMSbus::poll_trusted(false));

    EMSbus::rx_valid();
    TEST_ASSERT_TRUE(EMSbus::poll_trusted(true));
    TEST_ASSERT_FALSE(EMSbus::poll_trusted(false));

    EMSbus::rx_valid();
    TEST_ASSERT_FALSE(EMSbus::poll_trusted(false));

    EMSbus::rx_valid();
    TEST_ASSERT_TRUE(EMSbus::poll_trusted(false));

    EMSbus::rx_error();
    TEST_ASSERT_FALSE(EMSbus::poll_trusted(true));

    for (uint8_t i = 0; i < 3; i++) {
        EMSbus::rx_valid();
    }
}

// once the bus was connected, valid telegrams are still processed while no poll to EMS-ESP comes in
// but not right after an incomplete one, as that may be noise on a disconnected line, see https://github.com/emsesp/EMS-ESP32/issues/3576
void rx_trust_test() {
    delay(1000 * 1000UL); // standalone uptime is esp_timer_get_time() in us, and a timestamp of 0 means never connected
    uuid::set_uptime();
    EMSbus::poll_received(uuid::get_uptime(), EMSbus::ems_mask());
    TEST_ASSERT_TRUE(EMSbus::bus_was_connected());

    EMSbus::rx_error();
    TEST_ASSERT_TRUE(EMSbus::rx_trusted(true));
    TEST_ASSERT_FALSE(EMSbus::rx_trusted(false));

    EMSbus::rx_valid();
    EMSbus::rx_valid();
    TEST_ASSERT_FALSE(EMSbus::rx_trusted(false));

    EMSbus::rx_valid();
    TEST_ASSERT_TRUE(EMSbus::rx_trusted(false));
}

// a polled device that stays silent is reported offline, and is back online with its next telegram
// moves the clock forward, so must run last
void device_status_test() {
    EMSdevice * thermostat = nullptr;
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice->device_id() == 0x10) {
            thermostat = emsdevice.get();
        }
    }

    TEST_ASSERT_NOT_NULL(thermostat);
    if (EMSbus::tx_mode() == EMS_TXMODE_OFF) {
        EMSbus::tx_mode(1);
    }
    TEST_ASSERT_TRUE(thermostat->is_online());

    delay((EMSdevice::DEVICE_OFFLINE_TIMEOUT + 1000) * 1000UL); // standalone uptime is esp_timer_get_time() in us
    uuid::set_uptime();
    TEST_ASSERT_FALSE(thermostat->is_online());
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(EMSdevice::DEVICE_OFFLINE_TIMEOUT / 1000, thermostat->last_seen_sec());

    uart_telegram({0x90, 0x00, 0xFF, 0x00, 0x00, 0x6F, 0x03, 0x02, 0x00, 0xCD, 0x00, 0xE4});
    EMSESP::rxservice_.loop();
    TEST_ASSERT_TRUE(thermostat->is_online());
    TEST_ASSERT_EQUAL_UINT32(0, thermostat->last_seen_sec());
}

// a version read that failed all retries ends as an empty reply, which must not add a generic device on its own (#3549)
// a device that also stays silent on the next scan is still added, so it isn't asked again forever (#3486)
void empty_version_test() {
    const uint8_t id = 0x3E;
    TEST_ASSERT_FALSE(EMSESP::device_exists(id));

    EMSESP::rxservice_.add_empty(id, EMSbus::ems_bus_id(), EMSdevice::EMS_TYPE_VERSION, 0);
    EMSESP::rxservice_.loop();
    TEST_ASSERT_FALSE(EMSESP::device_exists(id));

    EMSESP::rxservice_.add_empty(id, EMSbus::ems_bus_id(), EMSdevice::EMS_TYPE_VERSION, 0);
    EMSESP::rxservice_.loop();
    TEST_ASSERT_TRUE(EMSESP::device_exists(id));
}

// several writes waiting for a bus poll must leave in the order they were requested,
// still ahead of background reads, and a read inserted at the front must not reverse them.
// see https://github.com/emsesp/EMS-ESP32/issues/3464
void tx_write_order_test() {
    EMSESP::send_read_request(0xF0, 0x08); // background read, goes to the back

    uint8_t value = 55;
    EMSESP::send_write_request(0xF1, 0x08, 10, &value, 1, 0);
    value = 42;
    EMSESP::send_write_request(0xF2, 0x08, 27, &value, 1, 0);

    EMSESP::send_read_request(0xF3, 0x08, 0, 1, true); // priority read, like the read-back after a write

    value = 49;
    EMSESP::send_write_request(0xF1, 0x08, 10, &value, 1, 0);

    uint8_t low = 1;
    EMSESP::txservice_.add(Telegram::Operation::TX_WRITE, 0x08, 0xF4, 0, &low, 1, 0, false); // unchanged value, no priority

    value = 7;
    EMSESP::send_write_request(0xF5, 0x08, 0, &value, 1, 0);

    uint16_t got[8];
    uint8_t  n = 0;
    for (const auto & item : EMSESP::txservice_.queue()) {
        const auto & telegram = *item.telegram_;
        if (telegram.type_id < 0xF0 || telegram.type_id > 0xF5) {
            continue;
        }

        TEST_ASSERT_LESS_THAN_UINT8(8, n);
        got[n++] = (telegram.type_id << 8) | telegram.message_data[0];
    }

    const uint16_t expected[] = {
        (0xF3 << 8) | 1,    // priority read
        (0xF1 << 8) | 55,   // first write
        (0xF2 << 8) | 42,   // second write
        (0xF1 << 8) | 49,   // third write, same telegram as the first, still after it
        (0xF5 << 8) | 7,    // write after a low-priority one was queued, still with the other writes
        (0xF0 << 8) | 0xFF, // background read
        (0xF4 << 8) | 1,    // low-priority write stays at the back
    };

    TEST_ASSERT_EQUAL_UINT8(7, n);
    for (uint8_t i = 0; i < 7; i++) {
        TEST_ASSERT_EQUAL_UINT16(expected[i], got[i]);
    }
}

// saving the list without a value keeps the stored one, which a command may have changed since the page was loaded
void custom_entity_keep_value_test() {
    const auto save = [](const char * json) {
        JsonDocument doc;
        deserializeJson(doc, json);
        EMSESP::webCustomEntityService.updateWithoutPropagation([&](WebCustomEntity & e) { return WebCustomEntity::update(doc.as<JsonObject>(), e); });
    };
    const auto value = [](size_t i) -> std::string {
        JsonDocument doc;
        EMSESP::webCustomEntityService.read([&](WebCustomEntity & e) { WebCustomEntity::read(e, doc.to<JsonObject>()); });
        return doc["entities"][i]["value"] | "(none)";
    };
    JsonDocument before;
    EMSESP::webCustomEntityService.read([&](WebCustomEntity & e) { WebCustomEntity::read(e, before.to<JsonObject>()); });

    save(R"({"entities":[{"ram":2,"name":"nvs_cnt","value":5},{"ram":1,"name":"ram_cnt","value":5}]})");
    TEST_ASSERT_TRUE(EMSESP::webCustomEntityService.command_setvalue("9", 0, "nvs_cnt"));
    TEST_ASSERT_TRUE(EMSESP::webCustomEntityService.command_setvalue("8", 0, "ram_cnt"));
    save(R"({"entities":[{"ram":2,"name":"nvs_cnt"},{"ram":1,"name":"ram_cnt"},{"ram":1,"name":"no_value"}]})");
    TEST_ASSERT_EQUAL_STRING("9", value(0).c_str());
    TEST_ASSERT_EQUAL_STRING("8", value(1).c_str());
    TEST_ASSERT_EQUAL_STRING("(none)", value(2).c_str()); // not the text "null"
    save(R"({"entities":[{"ram":2,"name":"nvs_cnt","value":0}]})");
    TEST_ASSERT_EQUAL_STRING("0", value(0).c_str());

    std::string json;
    serializeJson(before, json);
    save(json.c_str());
}

// a custom entity write sends the bytes it is read from: 4 for UINT32, and a raw string's hex bytes, all or none and never more than its length
void custom_entity_write_test() {
    const auto add = [](const char * name, uint16_t type_id, int8_t value_type, double factor) {
        EMSESP::webCustomEntityService.updateWithoutPropagation([&](WebCustomEntity & webCustomEntity) {
            auto item       = CustomEntityItem();
            item.device_id  = 0x08;
            item.type_id    = type_id;
            item.offset     = 2;
            item.factor     = factor;
            item.value_type = value_type;
            item.writeable  = true;
            strcpy(item.name, name);
            webCustomEntity.customEntityItems.push_back(item);
            return StateUpdateResult::CHANGED;
        });
    };
    add("test_u32", 0xF6, DeviceValueType::UINT32, 1);
    add("test_raw", 0xF7, DeviceValueType::STRING, 3);

    const auto write_of = [](uint16_t type_id) -> std::string {
        for (const auto & item : EMSESP::txservice_.queue()) {
            const auto & t = *item.telegram_;
            if (t.type_id == type_id && t.operation == Telegram::Operation::TX_WRITE) {
                return Helpers::data_to_hex(t.message_data, t.message_length);
            }
        }
        return "";
    };

    TEST_ASSERT_TRUE(EMSESP::webCustomEntityService.command_setvalue("5", 0, "test_u32"));
    TEST_ASSERT_EQUAL_STRING("00 00 00 05", write_of(0xF6).c_str());

    TEST_ASSERT_FALSE(EMSESP::webCustomEntityService.command_setvalue("hello", 0, "test_raw"));
    TEST_ASSERT_FALSE(EMSESP::webCustomEntityService.command_setvalue("1 2 100", 0, "test_raw"));
    TEST_ASSERT_FALSE(EMSESP::webCustomEntityService.command_setvalue("1 2 3 4", 0, "test_raw")); // longer than its 3 bytes
    TEST_ASSERT_EQUAL_STRING("", write_of(0xF7).c_str());
    TEST_ASSERT_TRUE(EMSESP::webCustomEntityService.command_setvalue("1 2,ff", 0, "test_raw"));
    TEST_ASSERT_EQUAL_STRING("01 02 FF", write_of(0xF7).c_str());

    // the web page shows the step and saves a value with two decimals, like the API
    add("test_dec", 0x7F5, DeviceValueType::UINT16, 0.01);
    Command::add(
        EMSdevice::DeviceType::CUSTOM,
        "test_dec",
        [](const char * value, const int8_t id, JsonObject) { return EMSESP::webCustomEntityService.command_setvalue(value, id, "test_dec"); },
        FL_(entity_cmd),
        CommandFlag::ADMIN_ONLY);
    AsyncWebServerRequest request;
    JsonDocument          post;
    post["id"] = (uint8_t)EMSdevice::DeviceTypeUniqueID::CUSTOM_UID;
    post["c"]  = "test_dec";
    post["v"]  = 1.25;
    EMSESP::webDataService.write_device_value(&request, post.as<JsonVariant>());
    TEST_ASSERT_EQUAL_STRING("00 7D", write_of(0x7F5).c_str());

    JsonDocument doc;
    std::string  web;
    EMSESP::webCustomEntityService.updateWithoutPropagation([](WebCustomEntity & webCustomEntity) {
        webCustomEntity.customEntityItems.back().value = 125;
        return StateUpdateResult::CHANGED;
    });
    EMSESP::webCustomEntityService.generate_value_web(doc.to<JsonObject>());
    serializeJson(doc, web);
    TEST_ASSERT_TRUE(web.find("\"s\":\"0.01\"") != std::string::npos);
    Command::erase_command(EMSdevice::DeviceType::CUSTOM, "test_dec", CommandFlag::ADMIN_ONLY);

    EMSESP::webCustomEntityService.updateWithoutPropagation([](WebCustomEntity & webCustomEntity) {
        webCustomEntity.customEntityItems.remove_if([](const CustomEntityItem & e) { return e.type_id == 0x7F5 || e.type_id == 0xF6 || e.type_id == 0xF7; });
        return StateUpdateResult::CHANGED;
    });
}

// a saved Command runs with admin rights, but within the limits of whoever started it, e.g. MQTT set to values only
void command_keeps_caller_limits_test() {
    TEST_ASSERT_TRUE(EMSESP::webCommandService.executeCommand("test_fetch", std::string("system/fetch"), std::string("")));
    {
        Command::CallerAccess values(Command::Access::VALUES, "values only");
        TEST_ASSERT_FALSE(EMSESP::webCommandService.executeCommand("test_fetch", std::string("system/fetch"), std::string("")));
    }
}

// holiday dates: day, month and year - 2000 of both dates, and nothing for anything else
void holiday_parse_test() {
    uint8_t d[6] = {};
    TEST_ASSERT_TRUE(Thermostat::parse_holiday("01.05.2026-10.06.2027", d));
    const uint8_t expected[6] = {1, 5, 26, 10, 6, 27};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, d, 6);
    TEST_ASSERT_TRUE(Thermostat::parse_holiday("01.05.2026+10.06.2027", d));

    TEST_ASSERT_FALSE(Thermostat::parse_holiday(nullptr, d));
    TEST_ASSERT_FALSE(Thermostat::parse_holiday("01.05.2O26-10.05.2026", d)); // letter O
    TEST_ASSERT_FALSE(Thermostat::parse_holiday("2026-05-01-2026-05-10", d)); // same length, other format
    TEST_ASSERT_FALSE(Thermostat::parse_holiday("32.05.2026-10.05.2026", d));
    TEST_ASSERT_FALSE(Thermostat::parse_holiday("01.13.2026-10.05.2026", d));
    TEST_ASSERT_FALSE(Thermostat::parse_holiday("01.05.2026-10.05.2999", d)); // year doesn't fit its byte
}

// a Roomschedule telegram placed past the end of the 126-byte copy must be ignored, not written outside it
// the overflow shows with PLATFORMIO_BUILD_FLAGS="-fsanitize=address,undefined", without it the test only must not crash
void connect_schedule_offset_test() {
    add_device(0x50, 17);                                       // MX400 wireless base
    // type 0x0B65 is sent as 0A 65, EMS+ types are sent minus 256
    uart_telegram("50 00 FF C8 0A 65 01 02 03 04 05 06 07 08"); // offset 200
    uart_telegram("50 00 FF 7C 0A 65 01 02 03 04 05 06 07 08"); // offset 124, only 2 bytes fit
    EMSESP::rxservice_.loop();
    TEST_ASSERT_TRUE(true);
}

// a sensor or custom entity without a value is left out, it used to crash or show a made-up number
void unset_values_test() {
    auto &     sensor         = const_cast<TemperatureSensor::Sensor &>(EMSESP::temperaturesensor_.sensors().front());
    const auto temp           = sensor.temperature_c;
    sensor.temperature_c      = EMS_VALUE_INT16_NOTSET;
    const std::string sensors = call_url("/api/temperaturesensor/metrics");
    sensor.temperature_c      = temp;
    TEST_ASSERT_TRUE(sensors.find("emsesp_test_tempsensor1") == std::string::npos);
    TEST_ASSERT_TRUE(sensors.find("emsesp_test_tempsensor2 45.6") != std::string::npos);

    const auto add = [](const char * name, int8_t value_type, uint32_t value, const char * data = "", uint8_t ram = 0) {
        EMSESP::webCustomEntityService.updateWithoutPropagation([&](WebCustomEntity & webCustomEntity) {
            auto item       = CustomEntityItem();
            item.type_id    = 0xF8;
            item.factor     = 1;
            item.value_type = value_type;
            item.value      = value;
            item.data       = data;
            item.ram        = ram;
            strcpy(item.name, name);
            webCustomEntity.customEntityItems.push_back(item);
            return StateUpdateResult::CHANGED;
        });
    };
    add("no_bool", DeviceValueType::BOOL, EMS_VALUE_DEFAULT_BOOL);
    add("no_int16", DeviceValueType::INT16, EMS_VALUE_DEFAULT_INT16);
    add("no_text", DeviceValueType::STRING, 0, "0A 12");
    add("no_ram", DeviceValueType::STRING, 0, "hello", 1);
    add("is_bool", DeviceValueType::BOOL, 0);
    add("is_ram", DeviceValueType::STRING, 0, "21.5", 1);

    const auto   metrics = EMSESP::webCustomEntityService.get_metrics_prometheus();
    JsonDocument doc;
    EMSESP::webCustomEntityService.generate_value_web(doc.to<JsonObject>());
    std::string web;
    serializeJson(doc, web);
    EMSESP::webCustomEntityService.updateWithoutPropagation([](WebCustomEntity & webCustomEntity) {
        webCustomEntity.customEntityItems.remove_if([](const CustomEntityItem & e) { return e.type_id == 0xF8; });
        return StateUpdateResult::CHANGED;
    });

    TEST_ASSERT_TRUE(metrics.find("emsesp_no_") == std::string::npos);
    TEST_ASSERT_TRUE(metrics.find("emsesp_is_bool 0\n") != std::string::npos);
    TEST_ASSERT_TRUE(metrics.find("emsesp_is_ram 21.5\n") != std::string::npos);
    TEST_ASSERT_TRUE(web.find("no_bool") == std::string::npos);
    TEST_ASSERT_TRUE(web.find("is_bool") != std::string::npos);
}

// a value split over two fetched blocks (25 bytes on EMS+) needs its own read
void custom_entity_fetch_test() {
    for (const auto & emsdevice : EMSESP::emsdevices) {
        if (emsdevice->is_device_id(0x08)) {
            emsdevice->register_telegram_type(0x7F0, "test", true, [](EMSdevice *, const std::shared_ptr<const Telegram> &) {}, 53);
        }
    }

    const auto reads_at = [](uint8_t offset) {
        EMSESP::webCustomEntityService.updateWithoutPropagation([&](WebCustomEntity & webCustomEntity) {
            auto item       = CustomEntityItem();
            item.device_id  = 0x08;
            item.type_id    = 0x7F0;
            item.offset     = offset;
            item.factor     = 1;
            item.value_type = DeviceValueType::UINT16;
            strcpy(item.name, "test_split");
            webCustomEntity.customEntityItems.push_back(item);
            return StateUpdateResult::CHANGED;
        });
        EMSESP::webCustomEntityService.fetch();
        EMSESP::webCustomEntityService.updateWithoutPropagation([](WebCustomEntity & webCustomEntity) {
            webCustomEntity.customEntityItems.remove_if([](const CustomEntityItem & e) { return e.type_id == 0x7F0; });
            return StateUpdateResult::CHANGED;
        });
        int n = 0;
        for (const auto & item : EMSESP::txservice_.queue()) {
            n += item.telegram_->type_id == 0x7F0 && item.telegram_->offset == offset;
        }
        return n;
    };
    TEST_ASSERT_EQUAL(0, reads_at(23)); // the last two bytes of the first block
    TEST_ASSERT_EQUAL(1, reads_at(24));
    TEST_ASSERT_EQUAL(0, reads_at(25));
}

// a console "call" without a value passes nullptr, a setter must refuse it rather than crash
void null_value_test() {
    TEST_ASSERT_FALSE(EMSESP::webCustomEntityService.command_setvalue(nullptr, 0, "test_custom"));
}

// TzRule gives the same local time as the C library's own TZ handling, for the rule forms in tz_zones.h
void tz_rule_test() {
    static const char * const zones[] = {"CET-1CEST,M3.5.0,M10.5.0/3",
                                         "EET-2EEST,M3.5.0/3,M10.5.0/4",
                                         "GMT0BST,M3.5.0/1,M10.5.0",
                                         "EST5EDT,M3.2.0,M11.1.0",
                                         "AEST-10AEDT,M10.1.0,M4.1.0/3",
                                         "NZST-12NZDT,M9.5.0,M4.1.0/3",
                                         "ACST-9:30ACDT,M10.1.0,M4.1.0/3",
                                         "IST-1GMT0,M10.5.0,M3.5.0/1",
                                         "<+0545>-5:45",
                                         "GMT0",
                                         "CET-1CEST,M3.5.0,M10.5.0/3        "}; // padded, as NTPSettings stores it
    const char * saved = getenv("TZ");
    const std::string old_tz = saved ? saved : "";
    for (const char * zone : zones) {
        TzRule rule;
        TEST_ASSERT_TRUE_MESSAGE(rule.parse(zone), zone);
        std::string trimmed(zone);
        trimmed.erase(trimmed.find_last_not_of(' ') + 1);
        setenv("TZ", trimmed.c_str(), 1);
        tzset();
        for (time_t t = 1735689600; t < 1735689600 + 2 * 365 * 86400; t += 3 * 3600 + 17) { // 2025 and 2026, off the hour
            struct tm want, got;
            localtime_r(&t, &want);
            rule.localtime(t, got);
            char msg[96];
            snprintf(msg, sizeof(msg), "%s at %lld", zone, (long long)t);
            TEST_ASSERT_EQUAL_INT_MESSAGE(want.tm_year, got.tm_year, msg);
            TEST_ASSERT_EQUAL_INT_MESSAGE(want.tm_yday, got.tm_yday, msg);
            TEST_ASSERT_EQUAL_INT_MESSAGE(want.tm_hour, got.tm_hour, msg);
            TEST_ASSERT_EQUAL_INT_MESSAGE(want.tm_min, got.tm_min, msg);
            TEST_ASSERT_EQUAL_INT_MESSAGE(want.tm_wday, got.tm_wday, msg);
            TEST_ASSERT_EQUAL_INT_MESSAGE(want.tm_isdst > 0, got.tm_isdst > 0, msg);
            // a time in the hour repeated when the clocks go back can be read either way
            struct tm    other;
            const time_t earlier = t - 3600;
            const time_t later   = t + 3600;
            localtime_r(&earlier, &other);
            bool repeated = other.tm_hour == want.tm_hour && other.tm_yday == want.tm_yday;
            localtime_r(&later, &other);
            repeated |= other.tm_hour == want.tm_hour && other.tm_yday == want.tm_yday;
            if (!repeated) {
                TEST_ASSERT_EQUAL_INT64_MESSAGE((int64_t)t, (int64_t)rule.mktime(want), msg);
            }
        }
    }
    if (old_tz.empty()) {
        unsetenv("TZ");
    } else {
        setenv("TZ", old_tz.c_str(), 1);
    }
    tzset();

    // negative switch times (America/Nuuk), which the host's C library can't read: summer time starts on the last
    // Sunday of March at -2:00, that is Saturday 22:00 local standard time, 2025-03-30 01:00 UTC
    TzRule     rule;
    struct tm  got;
    TEST_ASSERT_TRUE(rule.parse("<-03>3<-02>,M3.5.0/-2,M10.5.0/-1"));
    rule.localtime(1735689600, got); // 2025-01-01 00:00 UTC
    TEST_ASSERT_EQUAL_INT(124, got.tm_year);
    TEST_ASSERT_EQUAL_INT(21, got.tm_hour);
    rule.localtime(1743296400 - 60, got);
    TEST_ASSERT_EQUAL_INT(21, got.tm_hour);
    TEST_ASSERT_EQUAL_INT(0, got.tm_isdst);
    rule.localtime(1743296400 + 60, got);
    TEST_ASSERT_EQUAL_INT(23, got.tm_hour);
    TEST_ASSERT_EQUAL_INT(1, got.tm_isdst);

    TEST_ASSERT_FALSE(rule.parse("CET-1CEST,J60,J300")); // a form it doesn't handle, the caller keeps the device's zone
    TEST_ASSERT_FALSE(rule.parse(""));
}

// the clock of a thermostat or controller: year from 2000, month, hour, day, minute, second, day of the week from Monday, summer time + 2
void ems_datetime_test() {
    uint8_t d[8] = {};
    TEST_ASSERT_TRUE(Helpers::ems_datetime("01.05.2026-12:30:45-4-1", -1, d));
    const uint8_t expected[8] = {26, 5, 12, 1, 30, 45, 4, 3};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, d, 8);
    TEST_ASSERT_TRUE(Helpers::ems_datetime("01.05.2026-12:30:45-4", -1, d));
    TEST_ASSERT_EQUAL_UINT8(2, d[7]); // no summer time given
    TEST_ASSERT_TRUE(Helpers::ems_datetime("01.05.2026 12:30", -1, d));
    TEST_ASSERT_EQUAL_UINT8(4, d[6]); // 1 May 2026 is a Friday

    TEST_ASSERT_FALSE(Helpers::ems_datetime(nullptr, -1, d));
    TEST_ASSERT_FALSE(Helpers::ems_datetime("01.05.2O26-12:30:45-4-1", -1, d)); // letter O
    TEST_ASSERT_FALSE(Helpers::ems_datetime("01.13.2026-12:30:45-4-1", -1, d));
    TEST_ASSERT_FALSE(Helpers::ems_datetime("01.05.1999-12:30:45-4-1", -1, d)); // before 2000 doesn't fit the byte
    TEST_ASSERT_FALSE(Helpers::ems_datetime("01.05.2026-24:30:45-4-1", -1, d));
    TEST_ASSERT_FALSE(Helpers::ems_datetime("01.05.2026-12:30:45-7-1", -1, d));
    TEST_ASSERT_FALSE(Helpers::ems_datetime("tomorrow", -1, d));
}

// heat pump fan speed (0x48D/19): a stopped fan must be reported as 0. A product 172 unit that only ever sends 0
// has no fan speed on the bus, so there it stays unset until the fan was seen running. #3574 #3603
void check_fanspd(uint8_t product_id, uint8_t flags, const char * first) {
    auto boiler = EMSFactory::add(EMSdevice::DeviceType::BOILER, 0x08, product_id, "01.00", "heat pump", flags, EMSdevice::Brand::NO_BRAND);
    TEST_ASSERT_NOT_NULL(boiler.get());

    const uint8_t sent[]     = {0, 47, 0, 47, 28, 0};
    const char *  expected[] = {first, "47", "0", "47", "28", "0"};
    for (uint8_t i = 0; i < sizeof(sent); i++) {
        boiler->handle_telegram(std::make_shared<const Telegram>(Telegram::Operation::RX, 0x08, 0x00, 0x48D, 19, &sent[i], 1));
        JsonDocument doc;
        TEST_ASSERT_TRUE(boiler->get_value_info(doc.to<JsonObject>(), "fanspd", -1));
        TEST_ASSERT_EQUAL_STRING(expected[i], doc["value"].as<std::string>().c_str());
    }
}

void fanspd_test() {
    check_fanspd(8, EMSdevice::EMS_DEVICE_FLAG_CS6800, "0");
    check_fanspd(172, EMSdevice::EMS_DEVICE_FLAG_HEATPUMP, "null"); // null = unset
}

// a write with this type, offset and first byte is queued
static bool write_queued(uint16_t type_id, uint8_t offset, uint8_t value) {
    const auto queue = EMSESP::txservice_.queue();
    return std::any_of(queue.begin(), queue.end(), [&](const auto & item) {
        const auto & t = *item.telegram_;
        return t.operation == Telegram::Operation::TX_WRITE && t.type_id == type_id && t.offset == offset && t.message_data[0] == value;
    });
}

// uses the UI800 of designtemp_order_test. A negative value keeps its sign, and a value converted from °F is rounded to the step it was read as
void set_temperature_rounding_test() {
    auto write = [](const char * cmd, const char * value) {
        JsonDocument doc;
        const auto   ret = Command::call(EMSdevice::DeviceType::THERMOSTAT, cmd, value, true, DeviceValueTAG::TAG_HC2, doc.to<JsonObject>());
        TEST_ASSERT_EQUAL_MESSAGE(CommandRet::OK, ret, doc["message"] | cmd);
    };
    // a write goes to the device that has a value for it, here hc2 of the UI800
    uart_telegram("11 00 FF 02 01 B0 00 FF"); // offsettemp, solarinfl -1
    uart_telegram("11 00 FF 08 01 BA 2A"); // tempautotemp
    EMSESP::rxservice_.loop();
    write("offsettemp", "-2");
    TEST_ASSERT_TRUE(write_queued(0x2B0, 2, 0xFE));
    write("tempautotemp", "-1");
    TEST_ASSERT_TRUE(write_queued(0x2BA, 8, 0xFF)); // back to the schedule

    EMSESP::system_.fahrenheit(true);
    write("tempautotemp", "66.2"); // 19 °C
    write("tempautotemp", "30");   // the lowest value offered, -1 °C
    write("offsettemp", "3.6");    // differences, +2 °C and -2 °C
    write("solarinfl", "-3.6");
    JsonDocument doc;
    EMSESP::get_device_value_info(doc.to<JsonObject>(), "solarinfl", DeviceValueTAG::TAG_HC2, EMSdevice::DeviceType::THERMOSTAT);
    std::string json;
    serializeJson(doc, json);
    TEST_ASSERT_NOT_NULL_MESSAGE(strstr(json.c_str(), "\"value\":-2,"), json.c_str());
    JsonDocument modbus; // a Modbus write is in °C, passed on as a difference in °F
    for (const auto & dev : EMSESP::emsdevices) {
        dev->modbus_value_to_json(DeviceValueTAG::TAG_HC2, "offsettemp", {0, 2}, modbus.to<JsonObject>());
        if (modbus["value"].is<float>()) {
            break;
        }
    }
    EMSESP::system_.fahrenheit(false);
    TEST_ASSERT_EQUAL_FLOAT(3.6, modbus["value"].as<float>());
    TEST_ASSERT_TRUE(write_queued(0x2B0, 2, 2));
    TEST_ASSERT_TRUE(write_queued(0x2B0, 3, 0xFE));
    TEST_ASSERT_TRUE(write_queued(0x2BA, 8, 38));
    TEST_ASSERT_FALSE(write_queued(0x2BA, 8, 37));
    TEST_ASSERT_FALSE(write_queued(0x2BA, 8, 0xFE));
}

// each write goes to the offset the value is read from, and a value in °F is sent in °C
void device_write_test() {
    using DT   = EMSdevice::DeviceType;
    using TAG  = DeviceValueTAG;
    auto write = [](uint8_t type, const char * cmd, const char * value, int8_t tag) {
        JsonDocument doc;
        const auto   ret = Command::call(type, cmd, value, true, tag, doc.to<JsonObject>());
        TEST_ASSERT_EQUAL_MESSAGE(CommandRet::OK, ret, doc["message"] | cmd);
    };
    add_device(0x20, 160); // MM100
    add_device(0x60, 228); // AM200
    add_device(0x30, 163); // SM100
    add_device(0x2A, 163); // SM100 as dhw3
    EMSESP::rxservice_.loop();
    // a write goes to the device that has a value for it
    uart_telegram("10 00 FF 00 00 65 03 00 02 1E 32 4B 00 00 00 00 00 11 00 01 04"); // FW120 hc1
    uart_telegram("20 00 FF 00 01 D7 00 00 00 00 00 1E 00 00 00 00");
    uart_telegram("60 00 FF 00 04 4C 00 01 00 00 00 00 32 37 00 78 00 78 00 00 05 05 00 00 00 10 00 00");
    uart_telegram("30 00 FF 00 02 5A 5A 00 00 5A 5A 00 00 28 50"); // difference 4 off, 8 on
    uart_telegram("2A 00 FF 00 06 A5 00 00 00 03");                // 3x3min
    uart_telegram("08 00 EA 14 46");
    uart_telegram("11 00 FF 00 01 A8 00 00 00 2A"); // UI800 hc4, the only thermostat with it
    uart_telegram("11 00 FF 03 01 94 02");          // remote CR10
    EMSESP::rxservice_.loop();

    write(DT::THERMOSTAT, "heatingtype", "floor", TAG::TAG_HC1);
    TEST_ASSERT_TRUE(write_queued(0x165, 2, 4));
    TEST_ASSERT_FALSE(write_queued(0x165, 0, 4)); // that is controlmode
    write(DT::WATER, "circmode", "3x3min", TAG::TAG_DHW3);
    TEST_ASSERT_TRUE(write_queued(0x7A5, 3, 3));

    // a change of the remote keeps the emulated room temperature
    write(DT::THERMOSTAT, "remotetemp", "21", TAG::TAG_HC4);
    write(DT::THERMOSTAT, "control", "CR10H", TAG::TAG_HC4);
    TEST_ASSERT_EQUAL(Roomctrl::RC100H, Roomctrl::type(3));
    TEST_ASSERT_TRUE(Roomctrl::is_remote(3));
    write(DT::THERMOSTAT, "remotetemp", "-1", TAG::TAG_HC4);

    EMSESP::system_.fahrenheit(true);
    write(DT::MIXER, "flowsettemp", "95", TAG::TAG_HC1);
    write(DT::HEATSOURCE, "setflowtemp", "140", TAG::TAG_AHS1);
    write(DT::BOILER, "maxtemp", "140", TAG::TAG_DHW1);
    write(DT::SOLAR, "turnondiff", "14.4", TAG::TAG_DEVICE_DATA);
    EMSESP::system_.fahrenheit(false);
    TEST_ASSERT_TRUE(write_queued(0x2E1, 1, 35));
    TEST_ASSERT_TRUE(write_queued(0x54C, 7, 60));
    TEST_ASSERT_TRUE(write_queued(0xEA, 20, 60));
    TEST_ASSERT_TRUE(write_queued(0x35A, 8, 80));
}

// heat pump 0x0484: the reply can start at the low byte of hphystpool (bytes 33 and 34)
void hphystpool_test() {
    auto boiler =
        EMSFactory::add(EMSdevice::DeviceType::BOILER, 0x08, 172, "01.00", "heat pump", EMSdevice::EMS_DEVICE_FLAG_HEATPUMP, EMSdevice::Brand::NO_BRAND);
    TEST_ASSERT_NOT_NULL(boiler.get());

    auto check = [&](uint8_t offset, std::initializer_list<uint8_t> data, const char * expected) {
        boiler->handle_telegram(std::make_shared<const Telegram>(Telegram::Operation::RX, 0x08, 0x00, 0x484, offset, data.begin(), data.size()));
        JsonDocument doc;
        TEST_ASSERT_TRUE(boiler->get_value_info(doc.to<JsonObject>(), "hphystpool", -1));
        TEST_ASSERT_EQUAL_STRING(expected, doc["value"].as<std::string>().c_str());
    };

    check(34, {0xE1}, "1125");
    check(33, {0x01, 0x2C}, "1500");             // both bytes
    check(41, {0x00, 0x00, 0x54, 0x20}, "1500"); // the next block doesn't touch it
}

// passive cooling station: telegrams from a WSW196i.2 with a PKS9. #3657
void passive_cooling_test() {
    auto boiler =
        EMSFactory::add(EMSdevice::DeviceType::BOILER, 0x08, 172, "01.00", "heat pump", EMSdevice::EMS_DEVICE_FLAG_HEATPUMP, EMSdevice::Brand::NO_BRAND);
    TEST_ASSERT_NOT_NULL(boiler.get());

    auto send = [&](uint16_t type_id, std::initializer_list<uint8_t> data) {
        boiler->handle_telegram(std::make_shared<const Telegram>(Telegram::Operation::RX, 0x08, 0x00, type_id, 0, data.begin(), data.size()));
    };
    auto check = [&](const char * name, const char * expected) {
        JsonDocument doc;
        TEST_ASSERT_TRUE(boiler->get_value_info(doc.to<JsonObject>(), name, -1));
        TEST_ASSERT_EQUAL_STRING(expected, doc["value"].as<std::string>().c_str());
    };

    send(0x489, {0x00, 0xCD});
    check("hptk1", "20.5");
    send(0x489, {0x80, 0x00}); // no sensor
    check("hptk1", "null");

    send(0x488, {0xA0, 0, 0, 0, 0, 0, 0x02, 0, 0, 0, 0, 0x0F, 0, 0x64, 0, 0, 0x64, 0x23, 0x64, 0, 0, 0, 0}); // cooling
    check("hpvk1", "35");
    check("hpvk2", "100");
    send(0x488, {0x80, 0, 0, 0, 0, 0, 0x01, 0, 0, 0, 0, 0x5A, 0, 0x64, 0, 0, 0x64, 0, 0, 0, 0, 0, 0}); // heating
    check("hpvk1", "0");
    check("hpvk2", "0");
}

// fresh water station: the setpoint in use and the offset to the buffer tank, telegram from an MS100 in eco mode. #3674
void station_settemp_test() {
    auto station = EMSFactory::add(EMSdevice::DeviceType::WATER, 0x2A, 163, "27.09", "MS100", EMSdevice::EMS_DEVICE_FLAG_SM100, EMSdevice::Brand::NO_BRAND);
    TEST_ASSERT_NOT_NULL(station.get());

    auto send = [&](uint8_t offset, std::initializer_list<uint8_t> data) {
        station->handle_telegram(std::make_shared<const Telegram>(Telegram::Operation::RX, 0x2A, 0x00, 0x7AA, offset, data.begin(), data.size()));
    };
    auto check = [&](const char * name, const char * expected) {
        JsonDocument doc;
        TEST_ASSERT_TRUE(station->get_value_info(doc.to<JsonObject>(), name, DeviceValueTAG::TAG_DHW3));
        TEST_ASSERT_EQUAL_STRING(expected, doc["value"].as<std::string>().c_str());
    };

    send(0, {0x00, 0x02, 0x04, 0x00, 0x03, 0x00, 0x2D, 0x01, 0x08});
    check("settemp", "45");
    check("flowtempoffset", "8");
    send(6, {0x34}); // a change is sent on its own
    check("settemp", "52");
    check("flowtempoffset", "8");

    // 0x7A5 offset 0 is the pulse setting, 0xFF is on
    const uint8_t circ[] = {0xFF, 0x03, 0x0A, 0x03, 0xFF};
    station->handle_telegram(std::make_shared<const Telegram>(Telegram::Operation::RX, 0x2A, 0x00, 0x7A5, 0, circ, sizeof(circ)));
    check("circpulse", "on");
    check("circmode", "3x3min");

    auto writes = [](uint8_t value) {
        const auto queue = EMSESP::txservice_.queue();
        return std::count_if(queue.begin(), queue.end(), [&](const auto & item) {
            const auto & t = *item.telegram_;
            return t.operation == Telegram::Operation::TX_WRITE && t.dest == 0x2A && t.type_id == 0x7A6 && t.offset == 20 && t.message_length == 1
                   && t.message_data[0] == value;
        });
    };
    auto set = [](const char * value) {
        JsonDocument doc;
        return Command::call(EMSdevice::DeviceType::WATER, "flowtempoffset", value, true, DeviceValueTAG::TAG_DHW3, doc.to<JsonObject>());
    };
    TEST_ASSERT_EQUAL(CommandRet::OK, set("5"));
    TEST_ASSERT_EQUAL(1, writes(5));
    TEST_ASSERT_NOT_EQUAL(CommandRet::OK, set("1")); // the station refuses less than 5
    TEST_ASSERT_EQUAL(0, writes(1));
}

// RC300 dhw/chargeduration: 11.05 sends minutes modulo 256, other 11.x versions steps of 15 minutes. #3318 #3635
void chargeduration_test() {
    auto check = [](uint8_t device_id, uint8_t minor, const char * raw, const char * expected) {
        uart_telegram({device_id, 0x49, EMSdevice::EMS_TYPE_VERSION, 0, 158, 11, minor});
        EMSESP::rxservice_.loop(); // creates the device
        char telegram[60];
        snprintf(telegram, sizeof(telegram), "%02X 00 FF 00 01 F5 01 00 04 03 00 00 08 01 00 08 %s 00", device_id, raw);
        uart_telegram(telegram);
        EMSESP::rxservice_.loop();

        JsonDocument doc;
        for (const auto & emsdevice : EMSESP::emsdevices) {
            if (emsdevice && emsdevice->is_device_id(device_id)) {
                emsdevice->get_value_info(doc.to<JsonObject>(), "chargeduration", DeviceValueTAG::TAG_DHW1);
            }
        }
        TEST_ASSERT_EQUAL_STRING(expected, doc["value"].as<std::string>().c_str());
    };

    check(0x12, 5, "3C", "60");
    check(0x12, 5, "0E", "270");
    check(0x13, 7, "01", "15");
    check(0x13, 7, "04", "60");
}

// each mode and switch reads back as what was written, and never lands on another setting. Clears all devices, so it runs last
void mode_write_test() {
    using DT   = EMSdevice::DeviceType;
    using TAG  = DeviceValueTAG;
    auto write = [](uint8_t type, const char * cmd, const char * value, int8_t tag) {
        JsonDocument doc;
        return Command::call(type, cmd, value, true, tag, doc.to<JsonObject>());
    };
    auto check_mode = [](const char * expected, int8_t tag) {
        JsonDocument doc;
        for (const auto & dev : EMSESP::emsdevices) {
            if (dev && dev->device_type() == EMSdevice::DeviceType::THERMOSTAT) {
                dev->get_value_info(doc.to<JsonObject>(), "mode", tag);
            }
        }
        TEST_ASSERT_EQUAL_STRING(expected, doc["value"] | "");
    };
    const auto old_format = EMSESP::system_.enum_format();
    EMSESP::system_.enum_format(ENUM_FORMAT_VALUE);

    EMSESP::clear_all_devices();
    add_device(0x10, 192); // FW120
    uart_telegram("90 00 FF 00 00 6F 03 02 00 CD 00 E4");
    uart_telegram("90 00 FF 0E 00 65 03"); // heat
    EMSESP::rxservice_.loop();
    check_mode("heat", TAG::TAG_HC1);
    TEST_ASSERT_EQUAL(CommandRet::OK, write(DT::THERMOSTAT, "mode", "eco", TAG::TAG_HC1));
    TEST_ASSERT_EQUAL(CommandRet::OK, write(DT::THERMOSTAT, "seltemp", "17", TAG::TAG_HC1));
    TEST_ASSERT_TRUE(write_queued(0x165, 16, 34));  // the eco temperature
    TEST_ASSERT_FALSE(write_queued(0x165, 17, 34)); // that is the heat temperature
    const bool old_ha = Mqtt::ha_enabled();
    Mqtt::ha_enabled(true); // Home Assistant sends off
    TEST_ASSERT_EQUAL(CommandRet::OK, write(DT::THERMOSTAT, "mode", "off", TAG::TAG_HC1));
    Mqtt::ha_enabled(old_ha);
    TEST_ASSERT_TRUE(write_queued(0x165, 14, 1));
    TEST_ASSERT_FALSE(write_queued(0x165, 14, 0)); // not a mode
    check_mode("nofrost", TAG::TAG_HC1);

    EMSESP::clear_all_devices();
    uart_telegram({0x18, 0x49, EMSdevice::EMS_TYPE_VERSION, 0, 157, 22, 2}); // CR120
    uart_telegram("18 00 FF 00 01 A5 00 D7 00 2A 00 00 00 00");
    uart_telegram("18 00 FF 00 01 F5 01 00 04");
    EMSESP::rxservice_.loop();
    check_mode("auto", TAG::TAG_DHW1);
    TEST_ASSERT_EQUAL(CommandRet::OK, write(DT::THERMOSTAT, "mode", "off", TAG::TAG_DHW1));
    TEST_ASSERT_TRUE(write_queued(0x2F5, 2, 0));
    uart_telegram("18 00 FF 00 01 F5 01 00 00");
    EMSESP::rxservice_.loop();
    check_mode("off", TAG::TAG_DHW1);

    EMSESP::clear_all_devices();
    add_device(0x10, 158); // RC310
    uart_telegram("10 00 FF 00 01 A5 00 D7 00 2A 00 00 00 00");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_NOT_EQUAL(CommandRet::OK, write(DT::THERMOSTAT, "dhwprio", "on", TAG::TAG_HC1));
    TEST_ASSERT_FALSE(write_queued(0x421, 3, 0xFF)); // that is pumpopt

    EMSESP::clear_all_devices();
    add_device(0x08, 123);
    uart_telegram("08 00 33 00 08 FF 30 FB FF 28 FF 07 46 00 00"); // UBAParameterWW, no UBAParameterWWPlus
    EMSESP::rxservice_.loop();
    TEST_ASSERT_NOT_EQUAL(CommandRet::OK, write(DT::BOILER, "hystoff", "2", TAG::TAG_DHW1));
    TEST_ASSERT_FALSE(write_queued(0x33, 4, 2)); // that is the charge optimization
    uart_telegram("08 00 EA 00 00 00 00 00 00 00 FB 00 00 00 00");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL(CommandRet::OK, write(DT::BOILER, "hystoff", "2", TAG::TAG_DHW1));
    TEST_ASSERT_TRUE(write_queued(0xEA, 8, 2));

    EMSESP::clear_all_devices();
    EMSESP::system_.enum_format(old_format);
}

// selflowtemp sends all of 0x2E0 to an EMS+ boiler and only the flow temp to a heat pump
void flowtemp_write_test() {
    auto writes = [](uint8_t offset, const std::vector<uint8_t> & data) {
        const auto queue = EMSESP::txservice_.queue();
        return std::count_if(queue.begin(), queue.end(), [&](const auto & item) {
            const auto & t = *item.telegram_;
            return t.operation == Telegram::Operation::TX_WRITE && t.dest == 0x08 && t.type_id == 0x2E0 && t.offset == offset && t.message_length == data.size()
                   && std::equal(data.begin(), data.end(), t.message_data);
        });
    };
    auto set = [](const char * cmd, const char * value) {
        JsonDocument doc;
        TEST_ASSERT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::BOILER, cmd, value, true, -1, doc.to<JsonObject>()));
    };

    EMSESP::clear_all_devices();
    add_device(0x08, 123);
    EMSESP::rxservice_.loop();
    set("selflowtemp", "41"); // power not known yet
    TEST_ASSERT_EQUAL(1, writes(0, {1, 41, 100, 0, 1}));

    uart_telegram("08 00 E4 00 10 20 2D 2D 00 C8 28 02 48 32 24 03"); // selflowtemp 40, selburnpow 50
    EMSESP::rxservice_.loop();
    set("selflowtemp", "42");
    TEST_ASSERT_EQUAL(1, writes(0, {1, 42, 50, 0, 1}));
    set("selflowtemp", "40"); // unchanged value
    TEST_ASSERT_EQUAL(1, writes(0, {1, 40, 50, 0, 1}));
    set("selflowtemp", "0");
    TEST_ASSERT_EQUAL(1, writes(0, {1, 0, 0, 0, 1}));

    // forceheatingoff overrules a thermostat that asks for heat, not one that already turned it off
    set("heatingoff", "on");
    const auto off = writes(0, {1, 0, 0, 1, 1});
    uart_telegram("18 08 FF 00 01 E0 01 00 00 00 01");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL(off, writes(0, {1, 0, 0, 1, 1}));
    uart_telegram("18 08 FF 00 01 E0 01 28 64 00 01");
    EMSESP::rxservice_.loop();
    TEST_ASSERT_EQUAL(off + 1, writes(0, {1, 0, 0, 1, 1}));

    EMSESP::clear_all_devices();
    add_device(0x08, 172); // heat pump
    EMSESP::rxservice_.loop();
    set("selflowtemp", "43");
    TEST_ASSERT_EQUAL(1, writes(1, {43}));
    TEST_ASSERT_EQUAL(0, writes(0, {1, 43, 100, 0, 1}));

    EMSESP::clear_all_devices();
}

// 0xBF: the fault history is read when the fault changes or after 10 minutes, not each time the fault is repeated
void fault_history_reads_test() {
    auto reads = [](uint8_t dest, uint16_t type_id) {
        const auto queue = EMSESP::txservice_.queue();
        return std::count_if(queue.begin(), queue.end(), [&](const auto & item) {
            const auto & t = *item.telegram_;
            return t.operation == Telegram::Operation::TX_READ && t.dest == dest && t.type_id == type_id;
        });
    };

    EMSESP::clear_all_devices();
    add_device(0x08, 172); // heat pump
    add_device(0x10, 158); // RC300
    EMSESP::rxservice_.loop();

    for (const auto & [device, type_id] : {std::pair<uint8_t, uint16_t>{0x08, 0xC6}, {0x10, 0xC0}}) {
        auto fault = [device = device](uint8_t high, uint8_t low) {
            uart_telegram({device, 0x00, 0xBF, 0x00, device, 0x00, 0x00, 0x00, 0x00, 0x41, 0x31, 0x31, high, low});
            EMSESP::rxservice_.loop();
        };
        const auto start = reads(device, type_id);
        fault(0x0C, 0x95);
        TEST_ASSERT_EQUAL(start + 3, reads(device, type_id));
        fault(0x0C, 0x95); // repeated
        TEST_ASSERT_EQUAL(start + 3, reads(device, type_id));
        fault(0x0C, 0x96); // another fault
        TEST_ASSERT_EQUAL(start + 6, reads(device, type_id));
        fault(0, 0); // cleared
        TEST_ASSERT_EQUAL(start + 9, reads(device, type_id));
        delay(601 * 1000 * 1000UL); // standalone uptime is in us
        uuid::set_uptime();
        fault(0, 0);
        TEST_ASSERT_EQUAL(start + 12, reads(device, type_id));
    }

    // several writes for one input are followed by one read of the whole telegram
    const auto   before = reads(0x08, 0x486);
    JsonDocument doc;
    TEST_ASSERT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::BOILER, "hpin1opt", "0100", true, -1, doc.to<JsonObject>()));
    TEST_ASSERT_EQUAL(before + 1, reads(0x08, 0x486));

    EMSESP::clear_all_devices();
}

// the modulation of heat pump inputs 1-3 is at 0x486 offset 27-29, it was always written to input 1. Input 4 has its own at 48
void hpinput_modulation_test() {
    EMSESP::clear_all_devices();
    add_device(0x08, 172); // heat pump
    EMSESP::rxservice_.loop();

    auto check = [](const char * cmd, const char * value, uint8_t offset, uint8_t modulation) {
        JsonDocument doc;
        TEST_ASSERT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::BOILER, cmd, value, true, -1, doc.to<JsonObject>()));
        const auto queue = EMSESP::txservice_.queue();
        TEST_ASSERT_TRUE_MESSAGE(std::any_of(queue.begin(),
                                             queue.end(),
                                             [&](const auto & item) {
                                                 const auto & t = *item.telegram_;
                                                 return t.operation == Telegram::Operation::TX_WRITE && t.dest == 0x08 && t.type_id == 0x486
                                                        && t.offset == offset && t.message_length == 1 && t.message_data[0] == modulation;
                                             }),
                                 cmd);
    };

    check("hpin1opt", "0000000000004", 27, 4);
    check("hpin2opt", "0000000000005", 28, 5);
    check("hpin3opt", "0000000000006", 29, 6);
    check("hpin4opt", "0000000007", 48, 7);

    EMSESP::clear_all_devices();
}

// heat counters of a heat pump step back during defrost, those of a gas boiler only drop when reset by the user #3689
void energy_state_class_test() {
    for (const auto & [product_id, expected] : {std::pair<uint8_t, const char *>{123, "total_increasing"}, {172, "total"}}) {
        EMSESP::clear_all_devices();
        add_device(0x08, product_id);
        EMSESP::rxservice_.loop();
        for (const char * cmd : {"nrgheat", "nrgtotal", "nrg"}) {
            JsonDocument doc;
            TEST_ASSERT_TRUE_MESSAGE(EMSESP::get_device_value_info(doc.to<JsonObject>(), cmd, -1, EMSdevice::DeviceType::BOILER), cmd);
            TEST_ASSERT_EQUAL_STRING_MESSAGE(expected, doc["state_class"], cmd);
        }
    }

    EMSESP::clear_all_devices();
}

// SM100 collector areas are 2 bytes, only one was written, to the high byte. #3636
void collectorarea_test() {
    add_device(0x30, 163); // SM100
    EMSESP::rxservice_.loop();

    auto check = [](const char * cmd, const char * value, uint8_t offset, uint8_t high, uint8_t low) {
        JsonDocument doc;
        TEST_ASSERT_EQUAL(CommandRet::OK, Command::call(EMSdevice::DeviceType::SOLAR, cmd, value, true, -1, doc.to<JsonObject>()));
        const auto queue = EMSESP::txservice_.queue();
        TEST_ASSERT_TRUE(std::any_of(queue.begin(), queue.end(), [&](const auto & item) {
            const auto & t = *item.telegram_;
            return t.operation == Telegram::Operation::TX_WRITE && t.dest == 0x30 && t.type_id == 0x380 && t.offset == offset && t.message_length == 2
                   && t.message_data[0] == high && t.message_data[1] == low;
        }));
    };

    check("collector1area", "5.1", 3, 0x00, 0x33);
    check("collector2area", "30", 6, 0x01, 0x2C); // both bytes
}

#include "test_security.h"
#include "test_firmware_signature.h"
#include "test_upload_target.h"
#include "test_ota_updater.h"
#include "test_energy_history.h"
#include "test_echo_split.h"
#include "test_temp_history.h"
#include "test_syslog.h"
#include "test_web_services.h"
#include "test_button.h"
#include "test_telnet.h"
#include "test_modbus_server.h"
#include "test_gateway_certificate.h"

#if defined(EMSESP_FUZZ)
#include "test_fuzz.h"
#endif

// Main entry point
int main() {
    webServer     = new AsyncWebServer(80);
    esp32React    = new ESP32React(webServer, &dummyFS);
    webAPIService = new WebAPIService(webServer, esp32React->getSecurityManager());

    // Serial console for commands
    Serial.begin(115200);
    shell = std::make_shared<EMSESPConsole>(application, stream, true);
    shell->log_level(uuid::log::Level::DEBUG);
    shell->add_flags(CommandFlags::ADMIN);

    application.start(); // calls begin()

    // populate with data, like custom entities, fake temp sensors and scheduler items
    EMSESP::webCustomEntityService.load_test_data();  // custom entities
    EMSESP::webCustomizationService.load_test_data(); // set customizations - this will overwrite any settings in the FS
    EMSESP::temperaturesensor_.load_test_data();      // add temperature sensors
    EMSESP::webSchedulerService.load_test_data();     // run scheduler tests, and conditions

    add_devices(); // add devices

#if defined(EMSESP_UNITY_CREATE)
    create_tests();
    return 0;
#endif

#if defined(EMSESP_FUZZ)
    return fuzz::run();
#endif

    //
    // Run the tests
    //
    UNITY_BEGIN();

    run_tests();              // execute the generated tests
    run_manual_tests();       // execute some other manual tests from this file
    run_console_tests();      // execute some console tests
    run_shuntingYard_tests(); // execute the shuntingYard tests
    run_firmware_signature_tests();
    run_upload_target_tests();
    run_ota_updater_tests();
    run_energy_history_tests();
    run_temp_history_tests();
    run_syslog_tests();
    run_web_services_tests();
    run_button_tests();
    run_telnet_tests();
    run_modbus_server_tests();
    RUN_TEST(ventilation_test);
    RUN_TEST(eebus_test);
    RUN_TEST(switchprog_test); // before the security tests, which change authentication
    RUN_TEST(cr50_switchprog_test);
    RUN_TEST(designtemp_order_test);
    RUN_TEST(set_temperature_rounding_test);
    run_security_tests();      // execute the permission tests, last as they change settings
    RUN_TEST(poll_trust_test);
    RUN_TEST(rx_trust_test);
    RUN_TEST(device_status_test);
    RUN_TEST(tx_write_order_test);
    RUN_TEST(custom_entity_write_test);
    RUN_TEST(custom_entity_keep_value_test);
    RUN_TEST(holiday_parse_test);
    RUN_TEST(null_value_test);
    RUN_TEST(unset_values_test);
    RUN_TEST(custom_entity_fetch_test);
    RUN_TEST(tz_rule_test);
    RUN_TEST(ems_datetime_test);
    RUN_TEST(connect_schedule_offset_test);
    RUN_TEST(command_keeps_caller_limits_test);
    RUN_TEST(empty_version_test);
    run_echo_split_tests();
    RUN_TEST(device_write_test);
    RUN_TEST(chargeduration_test);
    RUN_TEST(collectorarea_test);
    RUN_TEST(hphystpool_test);
    RUN_TEST(passive_cooling_test);
    RUN_TEST(station_settemp_test);
    RUN_TEST(fanspd_test); // last, its devices are gone but their commands stay registered
    RUN_TEST(mode_write_test); // clears all devices
    RUN_TEST(flowtemp_write_test);
    RUN_TEST(fault_history_reads_test);
    RUN_TEST(hpinput_modulation_test);
    RUN_TEST(energy_state_class_test);

    run_gateway_certificate_tests(); // last, it leaves its command registered

    return UNITY_END();
}
