#ifndef JsonFile_h
#define JsonFile_h

#include <Arduino.h>
#include <ArduinoJson.h>
#include <string>

// JSON files on the filesystem, which stay complete when it is full or the power is cut
// (templates on the filesystem, so the tests can use a fake one)
class JsonFile {
  public:
    // picks up a save that was cut off between removing the file and renaming its new copy. Call before reading
    template <class Filesystem>
    static void recover(Filesystem & fs, const char * path) {
        const std::string temp = std::string(path) + ".tmp";
        if (!fs.exists(path) && fs.exists(temp.c_str())) {
            fs.rename(temp.c_str(), path);
        }
    }

    // replaces the file only after a complete copy is written
    template <class Filesystem>
    static bool write(Filesystem & fs, const char * path, JsonVariantConst json) {
        const std::string temp = std::string(path) + ".tmp";
        auto              file = fs.open(temp.c_str(), "w");
        if (!file) {
            return false;
        }
        serializeJson(json, file);
        file.close();

        // the size after closing: writes are buffered, so a full filesystem may only fail on close
        auto         copy    = fs.open(temp.c_str(), "r");
        const size_t written = copy ? copy.size() : 0;
        copy.close();
        if (written != measureJson(json)) {
            fs.remove(temp.c_str());
            return false;
        }

        fs.remove(path);                      // rename doesn't replace an existing file
        return fs.rename(temp.c_str(), path); // if it fails recover() renames the copy later
    }
};

#endif
