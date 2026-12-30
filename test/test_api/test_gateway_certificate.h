// Gateway certificate checks, see src/core/gateway_certificate.h

#include <gateway_certificate.h>
#include <gateway_keys.h>

#include <string>

namespace gwcert {

using Result = GatewayCertificate::Result;

// TEST KEY, never add it to gateway_keys.h. The certificate was made with it by scripts/sign_gateway.py
static constexpr std::array<uint8_t, 64> TEST_KEY = {0x6a, 0x61, 0x33, 0xb4, 0x6c, 0x5d, 0xe1, 0xf7, 0x1c, 0x6e, 0x62, 0xe1, 0x5b, 0x0c, 0xab, 0x56,
                                                     0x2d, 0xf5, 0x30, 0xa8, 0x2b, 0xc1, 0xc6, 0x40, 0xcb, 0x05, 0x8a, 0xca, 0x22, 0xe2, 0x36, 0x9e,
                                                     0x18, 0x84, 0x56, 0xff, 0x06, 0x5f, 0xb2, 0x5d, 0xeb, 0x70, 0x08, 0x93, 0xb1, 0x1b, 0xe0, 0x56,
                                                     0x37, 0x01, 0xbe, 0x43, 0x78, 0x2e, 0x5b, 0xdf, 0x97, 0x58, 0x86, 0xe4, 0xb8, 0x5f, 0xbc, 0x2d};
static const std::string                 CERT     = "EMSESP-GW1|A4CF12345678|E32V2|2.0|2024074|"
                                                    "55K0h07aTDV1BXoY-4D-LMPVGMkQ-T7OShe_XfjDl9-JCll0qOiXEPhhVBt1Jh4PPfFXCztaMOM7Hr_rGFfSsw";
static constexpr uint8_t                 MAC[6]   = {0xA4, 0xCF, 0x12, 0x34, 0x56, 0x78};

static std::array<uint8_t, 64> other_key() {
    std::array<uint8_t, 64> key;
    std::copy(std::begin(fwsig::KEYS[0]), std::end(fwsig::KEYS[0]), key.begin());
    return key;
}

static Result check(const std::string & cert) {
    char model[GatewayCertificate::MAX_MODEL_LENGTH + 1];
    return GatewayCertificate::verify(cert, MAC, {TEST_KEY}, model);
}

} // namespace gwcert

void security_test_gateway_certificate_valid() {
    char model[GatewayCertificate::MAX_MODEL_LENGTH + 1] = "";
    TEST_ASSERT_TRUE(GatewayCertificate::verify(gwcert::CERT, gwcert::MAC, {gwcert::TEST_KEY}, model) == gwcert::Result::OK);
    TEST_ASSERT_EQUAL_STRING("E32V2", model);
    // any key in the list can sign
    TEST_ASSERT_TRUE(GatewayCertificate::verify(gwcert::CERT, gwcert::MAC, {gwcert::other_key(), gwcert::TEST_KEY}, model) == gwcert::Result::OK);
}

void security_test_gateway_certificate_refused() {
    char model[GatewayCertificate::MAX_MODEL_LENGTH + 1] = "";
    // another gateway, another key, no keys
    const uint8_t mac[6] = {0xA4, 0xCF, 0x12, 0x34, 0x56, 0x79};
    TEST_ASSERT_TRUE(GatewayCertificate::verify(gwcert::CERT, mac, {gwcert::TEST_KEY}, model) == gwcert::Result::OTHER_GATEWAY);
    TEST_ASSERT_TRUE(GatewayCertificate::verify(gwcert::CERT, gwcert::MAC, {gwcert::other_key()}, model) == gwcert::Result::BAD_SIGNATURE);
    TEST_ASSERT_TRUE(GatewayCertificate::verify(gwcert::CERT, gwcert::MAC, {}, model) == gwcert::Result::BAD_SIGNATURE);
    TEST_ASSERT_EQUAL_STRING("", model);

    // any changed character, also in the signature
    for (size_t i = 0; i < gwcert::CERT.size(); i++) {
        auto cert = gwcert::CERT;
        cert[i]   = cert[i] == '1' ? '2' : '1';
        TEST_ASSERT_FALSE(gwcert::check(cert) == gwcert::Result::OK);
    }
    // still well formed, so only the signature can tell
    for (const auto & [from, to] : {std::pair{"E32V2", "E32V3"}, std::pair{"|2.0|", "|2.1|"}, std::pair{"2024074", "2024075"}}) {
        auto cert = gwcert::CERT;
        cert.replace(cert.find(from), strlen(from), to);
        TEST_ASSERT_TRUE(gwcert::check(cert) == gwcert::Result::BAD_SIGNATURE);
    }
}

void security_test_gateway_certificate_format() {
    // cut off anywhere, or with something added
    for (size_t len = 0; len < gwcert::CERT.size(); len++) {
        TEST_ASSERT_TRUE(gwcert::check(gwcert::CERT.substr(0, len)) == gwcert::Result::BAD_FORMAT);
    }
    for (const auto & cert : {gwcert::CERT + "=", gwcert::CERT + "|", gwcert::CERT + "\n", " " + gwcert::CERT, std::string(5000, 'A'), std::string(5, '|')}) {
        TEST_ASSERT_TRUE(gwcert::check(cert) == gwcert::Result::BAD_FORMAT);
    }
    const auto with = [](const char * from, const char * to) {
        auto cert = gwcert::CERT;
        return gwcert::check(cert.replace(cert.find(from), strlen(from), to));
    };
    for (const auto & [from, to] : {std::pair{"GW1", "GW2"},
                                    std::pair{"A4CF", "a4cf"},
                                    std::pair{"A4CF", "A4C"},
                                    std::pair{"E32V2", ""},
                                    std::pair{"E32V2", "E32<2"},
                                    std::pair{"E32V2", "E32V2E32V2E32"},
                                    std::pair{"2.0", "20"},
                                    std::pair{"2.0", "2."},
                                    std::pair{"2024074", ""},
                                    std::pair{"2024074", "202407400"},
                                    std::pair{"|2024074", ""}}) {
        TEST_ASSERT_TRUE(with(from, to) == gwcert::Result::BAD_FORMAT);
    }
    // not base64url, or the unused bits of the last character set
    for (const char c : {'+', '/', '=', '\0', '\xff', 'x'}) {
        auto cert   = gwcert::CERT;
        cert.back() = c;
        TEST_ASSERT_TRUE(gwcert::check(cert) == gwcert::Result::BAD_FORMAT);
    }
}

// without keys in the build nothing is shown and there is no command
void security_test_gateway_keys() {
    for (const auto & key : GATEWAY_PUBLIC_KEYS) {
        TEST_ASSERT_EQUAL(1, uECC_valid_public_key(key.data(), uECC_secp256r1()));
        TEST_ASSERT_FALSE(key == gwcert::TEST_KEY);
        for (const auto & firmware_key : FIRMWARE_PUBLIC_KEYS) {
            TEST_ASSERT_FALSE(std::equal(key.begin(), key.end(), std::begin(firmware_key))); // gateways have their own key
        }
    }
    TEST_ASSERT_EQUAL_STRING(GATEWAY_PUBLIC_KEYS.size() ? "unverified" : "", EMSESP::system_.gateway_status());

    JsonDocument doc;
    JsonObject   output = doc.to<JsonObject>();
    if (!GATEWAY_PUBLIC_KEYS.size()) {
        TEST_ASSERT_EQUAL(CommandRet::NOT_FOUND, Command::call(EMSdevice::DeviceType::SYSTEM, "gatewaycert", gwcert::CERT.c_str(), true, -1, output));
        Command::add_json(EMSdevice::DeviceType::SYSTEM, F_(gatewaycert), System::command_gatewaycert, FL_(gatewaycert_cmd), CommandFlag::ADMIN_ONLY);
    }

    // admins only, never over MQTT, and the reason isn't cut off by the long value
    output.clear();
    TEST_ASSERT_EQUAL(CommandRet::NOT_ALLOWED, Command::call(EMSdevice::DeviceType::SYSTEM, "gatewaycert", gwcert::CERT.c_str(), false, -1, output));
    output.clear();
    TEST_ASSERT_EQUAL(CommandRet::ERROR, Command::call(EMSdevice::DeviceType::SYSTEM, "gatewaycert", gwcert::CERT.c_str(), true, -1, output));
    TEST_ASSERT_TRUE(contains(output["message"].as<std::string>(), "(made for another gateway)"));
    Mqtt::mqtt_commands(Mqtt::Commands::COMMANDS_ALL);
    TEST_ASSERT_TRUE(contains(mqtt_send("system/gatewaycert", gwcert::CERT.c_str()), "only allowed in the Web UI or the API"));
    Mqtt::mqtt_commands(Mqtt::Commands::COMMANDS_VALUES);
}

// on the serial console it needs no login, telnet doesn't have it
void security_test_gateway_console() {
    const std::string command = "set gatewaycert " + gwcert::CERT;

    auto serial_shell = std::make_shared<EMSESPConsole>(application, stream, true);
    output_buffer[0] = '\0';
    serial_shell->invoke_command(command);
    TEST_ASSERT_NOT_NULL(strstr(output_buffer, GATEWAY_PUBLIC_KEYS.size() ? "Certificate refused: made for another gateway" : "Command not found"));

    auto network_shell = std::make_shared<EMSESPConsole>(application, stream, false);
    output_buffer[0] = '\0';
    network_shell->invoke_command(command);
    TEST_ASSERT_NOT_NULL(strstr(output_buffer, "Command not found"));
}

void run_gateway_certificate_tests() {
    RUN_TEST(security_test_gateway_certificate_valid);
    RUN_TEST(security_test_gateway_certificate_refused);
    RUN_TEST(security_test_gateway_certificate_format);
    RUN_TEST(security_test_gateway_keys);
    RUN_TEST(security_test_gateway_console);
}
