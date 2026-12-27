#ifndef OtaFile_h
#define OtaFile_h

// Header only, no ESP-IDF dependencies so the native tests can use it

#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace ota_file {

enum class FileType : uint8_t { UNSUPPORTED, FIRMWARE, FILESYSTEM, JSON, MD5 };

// recovery firmware is much smaller than the main image (~512 KB–1 MB)
static constexpr size_t MIN_RECOVERY_FIRMWARE_SIZE = 512 * 1024;

// min_firmware_size is for the main EMS-ESP image. Filenames containing "recovery"
// (case-insensitive) use MIN_RECOVERY_FIRMWARE_SIZE instead.
inline FileType classify(const char * filename, size_t filesize, size_t min_firmware_size) {
    const std::string name(filename);
    const size_t      dot       = name.rfind('.');
    const std::string extension = dot == std::string::npos ? "" : name.substr(dot + 1);

    if (extension == "bin") {
        if (name.size() >= 12 && name.compare(name.size() - 12, 12, "littlefs.bin") == 0) {
            return FileType::FILESYSTEM;
        }
        std::string lower = name;
        for (auto & c : lower) {
            c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        }
        const size_t min_size = lower.find("recovery") != std::string::npos ? MIN_RECOVERY_FIRMWARE_SIZE : min_firmware_size;
        return filesize >= min_size ? FileType::FIRMWARE : FileType::UNSUPPORTED;
    }
    if (extension == "json") {
        return FileType::JSON;
    }
    if (extension == "md5") {
        return FileType::MD5;
    }
    return FileType::UNSUPPORTED;
}

// checks for the superblock at the start of a LittleFS image
inline bool is_littlefs(const uint8_t * data, size_t len) {
    return len >= 16 && memcmp(data + 8, "littlefs", 8) == 0;
}

// Accepts a raw 32-char hex digest, optionally with trailing newline or a GNU "hash  filename" suffix.
inline bool parse_md5(const uint8_t * data, size_t len, std::array<char, 33> & out) {
    size_t i = 0;
    while (i < len && (data[i] == ' ' || data[i] == '\t' || data[i] == '\r' || data[i] == '\n')) {
        ++i;
    }
    if (len - i < 32) {
        return false;
    }
    for (size_t n = 0; n < 32; n++) {
        const char c   = static_cast<char>(data[i + n]);
        const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if (!hex) {
            return false;
        }
        out[n] = (c >= 'A' && c <= 'F') ? static_cast<char>(c - 'A' + 'a') : c;
    }
    out[32] = '\0';
    return true;
}

} // namespace ota_file

#endif
