#ifndef OtaUpdater_h
#define OtaUpdater_h

#include <Arduino.h>
#include <MD5Builder.h>
#include <esp_ota_ops.h>

#include <FirmwareSignature.h>

#include "ota_file.h"

#include <array>

// Validates and streams firmware (.bin), LittleFS images (*littlefs.bin) and MD5 digests (.md5) into flash.
// Shared between the EMS-ESP application and the recovery application. Files are told apart with ota_file::classify().
// Firmware signed with an EMS-ESP key (see lib/FirmwareSignature) is an official build. Anything else, and every
// filesystem image, is a custom build and is only installed after allowCustom(true), once the user agreed.
class OtaUpdater {
  public:
    // project name in the app description of the recovery firmware, set by custom_fw_name in platformio.ini
    static constexpr char RECOVERY_PROJECT_NAME[] = "EMS-ESP-Recovery";

    static constexpr char NOT_OFFICIAL_ERROR[] = "This is not an official EMS-ESP build";

    // checks the ESP image magic byte and that the chip id matches the chip we're running on
    static bool isCompatibleFirmware(const uint8_t * data, size_t len);

    // project name and version from the app description at the start of an image, needs the first 112 bytes
    static bool readAppDesc(const uint8_t * data, size_t len, esp_app_desc_t & desc);
    static bool isRecoveryFirmware(const uint8_t * data, size_t len);
    // fills in desc if the partition holds the recovery firmware
    static bool isRecoveryPartition(const esp_partition_t * partition, esp_app_desc_t * desc = nullptr);

    // With bootloader rollback a new image boots as pending verification until confirmed, and the
    // IDF refuses to start another firmware update until then. Returns true if it was pending.
    static bool confirmRunningApp();

    // the partition holds an image followed by a signature from one of the EMS-ESP keys, as written by end() or by
    // flashing a signed file over USB. Reads the whole image, so it takes a moment
    static bool isOfficialFirmware(const esp_partition_t * partition);

    // set before begin, for that update only
    void allowCustom(bool allow) {
        _allow_custom = allow;
    }

    bool setMd5(const uint8_t * data, size_t len);
    void clearMd5();
    bool hasMd5() const;
    bool md5Applied() const {
        return _md5_applied;
    }
    const char * md5() const {
        return _md5.data();
    }

    // filesize is the HTTP content length, which is slightly bigger than the image.
    // Without a target the image goes to the next OTA partition after the running one, which becomes the boot
    // partition. Writing to a specific partition never changes the boot partition. It needs
    // OTA_UPDATER_ANY_PARTITION, which adds ~1.7KB.
    bool beginFirmware(size_t filesize, const esp_partition_t * target = nullptr);
    bool beginFilesystem(size_t filesize); // check the data with ota_file::is_littlefs() first
    bool write(const uint8_t * data, size_t len);
    bool end();
    void abort();

    size_t       progress() const;
    const char * errorString() const;
    // the last begin or end failed because it's a custom build and allowCustom() wasn't set
    bool notOfficial() const {
        return _not_official;
    }
    // the firmware written by the last successful end() is an official build
    bool isOfficial() const {
        return _official;
    }

  private:
    static constexpr size_t READ_CHUNK = 1024;

    std::array<char, 33> _md5{};
    bool                 _md5_applied = false;
    MD5Builder           _md5Builder;
    FirmwareSignature    _signature;
    bool                 _filesystem   = false;
    bool                 _allow_custom = false;
    bool                 _not_official = false;
    bool                 _official     = false;
    bool                 _updating     = false; // we started the Update, which is shared with other OtaUpdaters
    const char *         _error        = "";

    bool writeImage(const uint8_t * data, size_t len);

#ifdef OTA_UPDATER_ANY_PARTITION
    // explicit target (factory/boot or an OTA slot) is written with the partition API;
    // esp_ota_begin() returns ESP_ERR_INVALID_STATE (0x102) on the factory partition
    const esp_partition_t * _target  = nullptr;
    size_t                  _written = 0;
    size_t                  _erased  = 0;
    // the start of the image is written last, so an image that fails a check is never bootable
    uint8_t _header[16]{};
    // AsyncTCP may hand us PSRAM pointers; ESP32 flash DMA needs internal RAM
    uint8_t *               _dram       = nullptr;
    static constexpr size_t DRAM_CHUNK  = 1024;
    static constexpr size_t ERASE_BLOCK = 64 * 1024; // much faster than erasing per 4KB sector
    char                    _error_buf[48]{};

    void setError(esp_err_t err);
    void releaseTarget();
    bool commitTarget();
#endif
};

#endif
