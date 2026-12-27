// Writing firmware to flash, see lib/OtaUpdater. Built here against the fakes in test/ota_stubs

#define CONFIG_IDF_TARGET_ESP32 1
#define OTA_UPDATER_ANY_PARTITION
#include "OtaUpdater.cpp"
#undef OTA_UPDATER_ANY_PARTITION
#undef CONFIG_IDF_TARGET_ESP32

namespace ota_test {

static constexpr size_t PARTITION_SIZE = 5 * 64 * 1024 + 4096; // not a whole number of erase blocks

// the flash starts with an old image in it, so a missing erase is noticed
static const esp_partition_t * reset() {
    Update.abort();
    ota_stubs::flash.assign(PARTITION_SIZE, 0x00);
    ota_stubs::partition = {0, PARTITION_SIZE};
    return &ota_stubs::partition;
}

static std::vector<uint8_t> image(size_t size) {
    std::vector<uint8_t> data(size);
    for (size_t i = 0; i < size; i++) {
        data[i] = static_cast<uint8_t>(i * 31 + (i >> 8));
    }
    data[0] = ESP_IMAGE_HEADER_MAGIC;
    return data;
}

static bool write(OtaUpdater & ota, const std::vector<uint8_t> & data, size_t chunk) {
    for (size_t pos = 0; pos < data.size(); pos += chunk) {
        if (!ota.write(data.data() + pos, std::min(chunk, data.size() - pos))) {
            return false;
        }
    }
    return true;
}

// the first 16 bytes are erased, so the bootloader ignores the partition
static bool not_bootable() {
    return std::all_of(ota_stubs::flash.begin(), ota_stubs::flash.begin() + 16, [](uint8_t b) { return b == 0xFF; });
}

static bool set_md5(OtaUpdater & ota, const std::string & md5) {
    return ota.setMd5(reinterpret_cast<const uint8_t *>(md5.data()), md5.size());
}

} // namespace ota_test

// a good image arrives complete, and isn't bootable before end()
void ota_test_write_partition() {
    for (const size_t size : {size_t(100000), ota_test::PARTITION_SIZE}) {
        for (const size_t chunk : {7, 1460, 5000}) {
            const auto * target = ota_test::reset();
            const auto   data   = ota_test::image(size);
            OtaUpdater   ota;
            ota.allowCustom(true);
            TEST_ASSERT_TRUE(ota.beginFirmware(size, target));
            TEST_ASSERT_TRUE(ota_test::write(ota, data, chunk));
            TEST_ASSERT_TRUE(ota_test::not_bootable());
            TEST_ASSERT_TRUE(ota.end());
            TEST_ASSERT_TRUE(std::equal(data.begin(), data.end(), ota_stubs::flash.begin()));
        }
    }
}

// an image that fails a check, or is aborted, is never bootable
void ota_test_rejected_not_bootable() {
    const auto data = ota_test::image(100000);
    {
        const auto * target = ota_test::reset();
        OtaUpdater   ota; // unsigned, and the user didn't agree to a custom build
        TEST_ASSERT_TRUE(ota.beginFirmware(data.size(), target));
        TEST_ASSERT_TRUE(ota_test::write(ota, data, 1460));
        TEST_ASSERT_FALSE(ota.end());
        TEST_ASSERT_TRUE(ota.notOfficial());
        TEST_ASSERT_TRUE(ota_test::not_bootable());
    }
    {
        const auto * target = ota_test::reset();
        OtaUpdater   ota;
        ota.allowCustom(true);
        TEST_ASSERT_TRUE(ota.beginFirmware(data.size(), target));
        TEST_ASSERT_TRUE(ota_test::write(ota, data, 1460));
        ota.abort();
        TEST_ASSERT_TRUE(ota_test::not_bootable());
    }
    {
        const auto * target = ota_test::reset();
        auto         bad    = data;
        bad[0]              = 0x00; // fails the image check, after the header is written
        OtaUpdater ota;
        ota.allowCustom(true);
        TEST_ASSERT_TRUE(ota.beginFirmware(bad.size(), target));
        TEST_ASSERT_TRUE(ota_test::write(ota, bad, 1460));
        TEST_ASSERT_FALSE(ota.end());
        TEST_ASSERT_TRUE(ota_test::not_bootable());
    }
}

// a digest that didn't match isn't used for the next file
void ota_test_md5_mismatch() {
    const auto * target = ota_test::reset();
    const auto   data   = ota_test::image(100000);
    OtaUpdater   ota;
    ota.allowCustom(true);
    TEST_ASSERT_TRUE(ota_test::set_md5(ota, std::string(32, 'a')));
    TEST_ASSERT_TRUE(ota.beginFirmware(data.size(), target));
    TEST_ASSERT_TRUE(ota_test::write(ota, data, 1460));
    TEST_ASSERT_FALSE(ota.end());
    TEST_ASSERT_EQUAL_STRING("MD5 check failed", ota.errorString());
    TEST_ASSERT_TRUE(ota_test::not_bootable());

    TEST_ASSERT_FALSE(ota.hasMd5());
    TEST_ASSERT_TRUE(ota.beginFirmware(data.size(), target));
    TEST_ASSERT_TRUE(ota_test::write(ota, data, 1460));
    TEST_ASSERT_TRUE(ota.end());

    // an invalid digest file doesn't leave a mix with the previous one
    TEST_ASSERT_TRUE(ota_test::set_md5(ota, MD5Builder::DIGEST));
    TEST_ASSERT_FALSE(ota_test::set_md5(ota, std::string(31, 'a') + "x"));
    TEST_ASSERT_FALSE(ota.hasMd5());
}

// the Update object is shared, only the updater that started an update may stop it
void ota_test_abort_only_own() {
    ota_test::reset();
    const auto data = ota_test::image(1000);
    OtaUpdater url;
    OtaUpdater web;
    url.allowCustom(true);
    TEST_ASSERT_TRUE(url.beginFirmware(data.size()));
    web.abort();
    TEST_ASSERT_FALSE(web.beginFirmware(data.size()));
    web.abort();
    TEST_ASSERT_TRUE(ota_test::write(url, data, 100));
    TEST_ASSERT_TRUE(url.end());

    // its own unfinished update is stopped by a new one
    TEST_ASSERT_TRUE(web.beginFirmware(data.size()));
    TEST_ASSERT_TRUE(web.beginFirmware(data.size()));
    web.abort();
    TEST_ASSERT_FALSE(Update.isRunning());
}

// an unfinished write to a partition doesn't redirect the next update into it
void ota_test_target_is_reset() {
    const auto * target = ota_test::reset();
    const auto   data   = ota_test::image(10000);
    OtaUpdater   ota;
    TEST_ASSERT_TRUE(ota.beginFirmware(data.size(), target));
    TEST_ASSERT_TRUE(ota_test::write(ota, data, 1460));
    const auto before = ota_stubs::flash;
    TEST_ASSERT_TRUE(ota.beginFirmware(data.size()));
    TEST_ASSERT_TRUE(ota_test::write(ota, data, 1460));
    TEST_ASSERT_TRUE(ota_stubs::flash == before);
    ota.abort();
}

// a filesystem image is refused before the settings are overwritten
void ota_test_filesystem() {
    ota_test::reset();
    OtaUpdater ota;
    TEST_ASSERT_FALSE(ota.beginFilesystem(1000));
    TEST_ASSERT_TRUE(ota.notOfficial());
    ota.allowCustom(true);
    TEST_ASSERT_FALSE(ota.beginFilesystem(ota_test::PARTITION_SIZE + 4097));
    TEST_ASSERT_FALSE(Update.isRunning());
    TEST_ASSERT_TRUE(ota.beginFilesystem(ota_test::PARTITION_SIZE + 300)); // with the multipart overhead
    ota.abort();

    // the start of an image made by scripts/build_littlefs.py
    const uint8_t good[] = {0x00, 0x00, 0x00, 0x00, 0xF0, 0x0F, 0xFF, 0xF7, 'l', 'i', 't', 't', 'l', 'e', 'f', 's'};
    TEST_ASSERT_TRUE(ota_file::is_littlefs(good, sizeof(good)));
    TEST_ASSERT_FALSE(ota_file::is_littlefs(good, sizeof(good) - 1));
    TEST_ASSERT_FALSE(ota_file::is_littlefs(ota_test::image(100).data(), 100));
}

void run_ota_updater_tests() {
    RUN_TEST(ota_test_write_partition);
    RUN_TEST(ota_test_rejected_not_bootable);
    RUN_TEST(ota_test_md5_mismatch);
    RUN_TEST(ota_test_abort_only_own);
    RUN_TEST(ota_test_target_is_reset);
    RUN_TEST(ota_test_filesystem);
}
