#ifndef FSPersistence_h
#define FSPersistence_h

#include "StatefulService.h"
#include "FS.h"

template <class T>
class FSPersistence {
  public:
    FSPersistence(JsonStateReader<T> stateReader, JsonStateUpdater<T> stateUpdater, StatefulService<T> * statefulService, FS * fs, const char * filePath)
        : _stateReader(stateReader)
        , _stateUpdater(stateUpdater)
        , _statefulService(statefulService)
        , _fs(fs)
        , _filePath(filePath) {
        _statefulService->addUpdateHandler([this] { writeToFS(); });
    }

    void readFromFS() {
        // a save that was cut off between removing the file and renaming its new copy
        const String temp = String(_filePath) + ".tmp";
        if (!_fs->exists(_filePath) && _fs->exists(temp)) {
            _fs->rename(temp, _filePath);
        }

        File settingsFile = _fs->open(_filePath, "r");

        if (settingsFile) {
            JsonDocument         jsonDocument;
            DeserializationError error = deserializeJson(jsonDocument, settingsFile);
            if (error == DeserializationError::Ok && jsonDocument.is<JsonObject>()) {
                JsonObject jsonObject = jsonDocument.as<JsonObject>();
                _statefulService->updateWithoutPropagation(jsonObject, _stateUpdater);
                settingsFile.close();
                return;
            }

            settingsFile.close();
        }

        // If we reach here we have not been successful in loading the config,
        // hard-coded emergency defaults are now applied.
        applyDefaults();
        writeToFS(); // added to make sure the initial file is created
    }

    bool writeToFS() {
        // create and populate a new json object
        JsonDocument jsonDocument;
        JsonObject   jsonObject = jsonDocument.to<JsonObject>();
        _statefulService->read(jsonObject, _stateReader);

        // make directories if required, for new IDF4.2 & LittleFS
        String path(_filePath);
        int    index = 0;
        while ((index = path.indexOf('/', static_cast<unsigned int>(index) + 1)) != -1) {
            String segment = path.substring(0, static_cast<unsigned int>(index));
            if (!_fs->exists(segment)) {
                _fs->mkdir(segment);
            }
        }

        if (!jsonObject.size()) {
            return false;
        }

        // written to a copy first: a full filesystem or a power cut must never leave a half file, which loads as the
        // factory defaults (admin/admin, no WiFi)
        const String temp         = String(_filePath) + ".tmp";
        File         settingsFile = _fs->open(temp, "w");
        if (!settingsFile) {
            return false;
        }
        const size_t written = serializeJson(jsonDocument, settingsFile);
        settingsFile.close();
        if (written != measureJson(jsonDocument)) {
            _fs->remove(temp);
#if defined(EMSESP_DEBUG)
            Serial.printf("Failed to write file %s", _filePath);
            Serial.println();
#endif
            return false;
        }

        _fs->remove(_filePath); // rename doesn't replace an existing file
        if (!_fs->rename(temp, _filePath)) {
            return false; // readFromFS() renames the copy on the next boot
        }
        return true;
    }

  private:
    JsonStateReader<T>   _stateReader;
    JsonStateUpdater<T>  _stateUpdater;
    StatefulService<T> * _statefulService;
    FS *                 _fs;
    const char *         _filePath;

  protected:
    // We assume the updater supplies sensible defaults if an empty object
    // is supplied, this virtual function allows that to be changed.
    virtual void applyDefaults() {
        JsonDocument jsonDocument;
        JsonObject   jsonObject = jsonDocument.as<JsonObject>();
        _statefulService->updateWithoutPropagation(jsonObject, _stateUpdater);
    }
};

#endif
