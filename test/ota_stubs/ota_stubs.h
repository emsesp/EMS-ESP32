#ifndef OtaStubs_h
#define OtaStubs_h

// Just enough of the ESP-IDF and Arduino Update to run lib/OtaUpdater natively, on flash held in memory

#include <Arduino.h>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1

struct esp_partition_t {
    uint32_t address;
    uint32_t size;
};
enum { ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS };
enum esp_ota_img_states_t { ESP_OTA_IMG_PENDING_VERIFY, ESP_OTA_IMG_VALID };
enum { ESP_IMAGE_VERIFY_SILENT };

#define ESP_IMAGE_HEADER_MAGIC 0xE9
#define ESP_CHIP_ID_ESP32 0
#define ESP_APP_DESC_MAGIC_WORD 0xABCD5432
#define MALLOC_CAP_INTERNAL 0
#define MALLOC_CAP_8BIT 0

struct esp_image_header_t {
    uint8_t raw[24];
};
struct esp_image_segment_header_t {
    uint8_t raw[8];
};
struct esp_app_desc_t {
    uint32_t magic_word;
    uint32_t secure_version;
    uint32_t reserv1[2];
    char     version[32];
    char     project_name[32];
    char     time[16];
};
struct esp_partition_pos_t {
    uint32_t offset;
    uint32_t size;
};
struct esp_image_metadata_t {
    uint32_t image_len;
};

namespace ota_stubs {
inline std::vector<uint8_t> flash; // the only partition, at address 0
inline esp_partition_t      partition{0, 0};
} // namespace ota_stubs

inline const char * esp_err_to_name(esp_err_t) {
    return "error";
}
inline void * heap_caps_malloc(size_t size, int) {
    return malloc(size);
}
inline void heap_caps_free(void * p) {
    free(p);
}
inline const esp_partition_t * esp_partition_find_first(int, int, const char *) {
    return &ota_stubs::partition;
}
inline esp_err_t esp_partition_read(const esp_partition_t *, size_t offset, void * out, size_t len) {
    memcpy(out, ota_stubs::flash.data() + offset, len);
    return ESP_OK;
}
// like real flash: a write only clears bits, so it needs an erase first
inline esp_err_t esp_partition_write(const esp_partition_t *, size_t offset, const void * data, size_t len) {
    if (offset + len > ota_stubs::flash.size()) {
        return ESP_FAIL;
    }
    for (size_t i = 0; i < len; i++) {
        ota_stubs::flash[offset + i] &= static_cast<const uint8_t *>(data)[i];
    }
    return ESP_OK;
}
inline esp_err_t esp_partition_erase_range(const esp_partition_t *, size_t offset, size_t len) {
    if (offset % 4096 || len % 4096 || offset + len > ota_stubs::flash.size()) {
        return ESP_FAIL;
    }
    memset(ota_stubs::flash.data() + offset, 0xFF, len);
    return ESP_OK;
}
inline const esp_partition_t * esp_ota_get_running_partition() {
    return nullptr;
}
inline const esp_partition_t * esp_ota_get_next_update_partition(const esp_partition_t *) {
    return &ota_stubs::partition;
}
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t *, esp_ota_img_states_t *) {
    return ESP_FAIL;
}
inline esp_err_t esp_ota_mark_app_valid_cancel_rollback() {
    return ESP_OK;
}
inline esp_err_t esp_ota_get_partition_description(const esp_partition_t *, esp_app_desc_t *) {
    return ESP_FAIL;
}
inline esp_err_t esp_image_get_metadata(const esp_partition_pos_t *, esp_image_metadata_t *) {
    return ESP_FAIL;
}
inline esp_err_t esp_image_verify(int, const esp_partition_pos_t *, esp_image_metadata_t *) {
    return ota_stubs::flash[0] == ESP_IMAGE_HEADER_MAGIC ? ESP_OK : ESP_FAIL;
}

// not a real MD5, every file has this digest
class MD5Builder {
  public:
    static constexpr char DIGEST[] = "0123456789abcdef0123456789abcdef";
    void                  begin() {
    }
    void add(const uint8_t *, size_t) {
    }
    void calculate() {
    }
    std::string toString() const {
        return DIGEST;
    }
};

// one object shared by all OtaUpdaters, as in the Arduino core
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
#define U_FLASH 0
#define U_SPIFFS 100
class UpdateClass {
  public:
    bool begin(size_t, int = U_FLASH) {
        if (running_) {
            return false;
        }
        return running_ = true;
    }
    size_t write(uint8_t *, size_t len) {
        return running_ ? len : 0;
    }
    bool end(bool) {
        const bool ok = running_;
        running_      = false;
        return ok;
    }
    void abort() {
        running_ = false;
    }
    bool isRunning() const {
        return running_;
    }
    size_t progress() const {
        return 0;
    }
    const char * errorString() const {
        return "update error";
    }

  private:
    bool running_ = false;
};
inline UpdateClass Update;

#endif
