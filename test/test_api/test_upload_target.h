// Default upload target of the recovery firmware, see src/core/upload_target.h
// and the upload file checks, see lib/OtaUpdater/ota_file.h

#include "ota_file.h"
#include "upload_target.h"

static constexpr uint32_t OLD_DATE = 1700000000;
static constexpr uint32_t NEW_DATE = 1790000000;

// slot 0 is always the factory partition holding the recovery itself
static const UploadSlot RECOVERY = {true, true, false, 0, "1.1.2"};

void upload_target_test_empty_first() {
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, OLD_DATE, "3.7.2"}, {false, false, false, 0, ""}}));
}

void upload_target_test_failed_before_working() {
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, OLD_DATE, "3.7.2"}, {false, true, true, NEW_DATE, "3.8.0"}}));
}

void upload_target_test_oldest_date() {
    TEST_ASSERT_EQUAL(1, default_upload_slot({RECOVERY, {false, true, false, OLD_DATE, "3.8.0"}, {false, true, false, NEW_DATE, "3.7.2"}}));
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, NEW_DATE, "3.7.2"}, {false, true, false, OLD_DATE, "3.8.0"}}));
}

// without both dates the lower version is replaced, dev builds rank below their release
void upload_target_test_unknown_date_version() {
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, 0, "3.8.0"}, {false, true, false, NEW_DATE, "3.7.2"}}));
    TEST_ASSERT_EQUAL(1, default_upload_slot({RECOVERY, {false, true, false, 0, "3.10.0-dev.9"}, {false, true, false, 0, "3.10.0-dev.12"}}));
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, 0, "3.10.0"}, {false, true, false, 0, "3.10.0-dev.12"}}));
}

void upload_target_test_unknown_date_no_version() {
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, NEW_DATE, "3.8.0"}, {false, true, false, 0, ""}}));
    TEST_ASSERT_EQUAL(1, default_upload_slot({RECOVERY, {false, true, false, 0, "3.8.0"}, {false, true, false, 0, "3.8.0"}}));
}

// a firmware uploaded in this session is kept even when its version is lower
void upload_target_test_just_uploaded() {
    TEST_ASSERT_EQUAL(2, default_upload_slot({RECOVERY, {false, true, false, JUST_UPLOADED, "3.7.2"}, {false, true, false, 0, "3.8.0"}}));
}

void upload_target_test_no_ota_slot() {
    TEST_ASSERT_EQUAL(-1, default_upload_slot({RECOVERY}));
    TEST_ASSERT_EQUAL(-1, default_upload_slot({}));
}

void upload_file_test_classify() {
    using ota_file::classify;
    using ota_file::FileType;
    constexpr size_t MIN = 1024 * 1024; // the main EMS-ESP image
    constexpr size_t REC = ota_file::MIN_RECOVERY_FIRMWARE_SIZE;

    TEST_ASSERT(classify("EMS-ESP-3_8_0-ESP32_S3.bin", MIN, MIN) == FileType::FIRMWARE);
    TEST_ASSERT(classify("EMS-ESP-3_8_0-ESP32_S3.bin", MIN - 1, MIN) == FileType::UNSUPPORTED);
    // a file named recovery only needs the smaller size, whatever the case
    TEST_ASSERT(classify("EMS-ESP-Recovery-1_1_2.bin", REC, MIN) == FileType::FIRMWARE);
    TEST_ASSERT(classify("ems-esp-RECOVERY.bin", REC - 1, MIN) == FileType::UNSUPPORTED);
    TEST_ASSERT(classify("EMS-ESP-littlefs.bin", 100, MIN) == FileType::FILESYSTEM);
    TEST_ASSERT(classify("settings.json", 100, MIN) == FileType::JSON);
    TEST_ASSERT(classify("firmware.bin.md5", 33, MIN) == FileType::MD5);
    TEST_ASSERT(classify("firmware", MIN, MIN) == FileType::UNSUPPORTED);
    TEST_ASSERT(classify("", MIN, MIN) == FileType::UNSUPPORTED);
}

static bool parse_md5(const char * text, std::array<char, 33> & out) {
    return ota_file::parse_md5(reinterpret_cast<const uint8_t *>(text), strlen(text), out);
}

void upload_file_test_parse_md5() {
    std::array<char, 33> out{};
    TEST_ASSERT_TRUE(parse_md5("0123456789abcdef0123456789abcdef", out));
    TEST_ASSERT_EQUAL_STRING("0123456789abcdef0123456789abcdef", out.data());
    // upper case, leading whitespace and the GNU "hash  filename" form
    TEST_ASSERT_TRUE(parse_md5(" \r\n0123456789ABCDEF0123456789ABCDEF  firmware.bin\n", out));
    TEST_ASSERT_EQUAL_STRING("0123456789abcdef0123456789abcdef", out.data());

    TEST_ASSERT_FALSE(parse_md5("0123456789abcdef0123456789abcde", out)); // 31 characters
    TEST_ASSERT_FALSE(parse_md5("0123456789abcdef0123456789abcdeg", out));
    TEST_ASSERT_FALSE(parse_md5("", out));
    TEST_ASSERT_FALSE(parse_md5("   \n", out));
}

void run_upload_target_tests() {
    RUN_TEST(upload_file_test_classify);
    RUN_TEST(upload_file_test_parse_md5);
    RUN_TEST(upload_target_test_empty_first);
    RUN_TEST(upload_target_test_failed_before_working);
    RUN_TEST(upload_target_test_oldest_date);
    RUN_TEST(upload_target_test_unknown_date_version);
    RUN_TEST(upload_target_test_unknown_date_no_version);
    RUN_TEST(upload_target_test_just_uploaded);
    RUN_TEST(upload_target_test_no_ota_slot);
}
