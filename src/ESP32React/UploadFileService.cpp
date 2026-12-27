#include "UploadFileService.h"

#include <emsesp.h>

#include <esp_ota_ops.h>

UploadFileService::UploadFileService(AsyncWebServer * server, SecurityManager * securityManager)
    : _securityManager(securityManager)
    , _is_firmware(false)
    , _is_filesystem(false)
    , _is_recovery(false)
    , _response_sent(false) {
    server->on(
        UPLOAD_FILE_PATH,
        HTTP_POST,
        [this](AsyncWebServerRequest * request) { uploadComplete(request); },
        [this](AsyncWebServerRequest * request, const String & filename, size_t index, uint8_t * data, size_t len, bool final) {
            handleUpload(request, filename, index, data, len, final);
        });
}

void UploadFileService::handleUpload(AsyncWebServerRequest * request, const String & filename, size_t index, uint8_t * data, size_t len, bool final) {
    // quit if not authorized
    Authentication authentication = _securityManager->authenticateRequest(request);
    if (!AuthenticationPredicates::IS_ADMIN(authentication)) {
        if (request == _upload_request) {
            handleError(request, 403); // the login ended halfway, clean up its own upload
        } else {
            setError(request, 403); // touch nothing, another upload may be running
        }
        return;
    }

    // at init
    if (!index) {
        if (request != _upload_request) {
            const auto status = emsesp::EMSESP::system_.systemStatus();
            if (_upload_request != nullptr || status == emsesp::SYSTEM_STATUS::SYSTEM_STATUS_PENDING_UPLOAD
                || status >= emsesp::SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING) {
                emsesp::EMSESP::logger().warning("Upload rejected, another upload is running");
                setError(request, 423);
                return;
            }
            _upload_request = request;
            request->onDisconnect([this, request] {
                if (request == _upload_request) { // not completed, the client hung up
                    handleDisconnect();
                }
            });
        }

        // check details of the file, to see if its a valid bin or json file
        const std::size_t filesize = request->contentLength();

        _is_firmware   = false;
        _is_filesystem = false;
        _is_recovery   = false;
        _response_sent = false;
        _ota.allowCustom(request->hasParam("custom")); // the user agreed to install a custom build

        if (!authentication.password_confirmed) {
            handleError(request, SecurityManager::PASSWORD_REQUIRED);
            return;
        }

#ifdef EMSESP_HAS_RECOVERY
        // the recovery is smaller than EMS-ESP, whatever its file name. The image itself is checked below
        constexpr size_t min_firmware_size = ota_file::MIN_RECOVERY_FIRMWARE_SIZE;
#else
        constexpr size_t min_firmware_size = emsesp::System::MIN_FIRMWARE_SIZE;
#endif
        switch (ota_file::classify(filename.c_str(), filesize, min_firmware_size)) {
        case ota_file::FileType::FILESYSTEM:
            _is_filesystem = true;
            _ota.clearMd5(); // clear any stale md5 so Update.end() doesn't compare against it
            break;
        case ota_file::FileType::FIRMWARE:
            _is_firmware = true;
            break;
        case ota_file::FileType::JSON:
            _ota.clearMd5();
            break;
        case ota_file::FileType::MD5:
            if (!_ota.setMd5(data, len)) {
                emsesp::EMSESP::logger().err("Invalid MD5 digest file");
                handleError(request, 406); // Not Acceptable
            } else {
                emsesp::EMSESP::logger().info("MD5 digest received (%s). Now upload the firmware BIN", _ota.md5());
            }

            return;
        default:
            _ota.clearMd5();
            emsesp::EMSESP::logger().err("Unsupported file type: %s, size: %u", filename.c_str(), filesize);
            handleError(request, 406); // Not Acceptable - unsupported file type
            return;
        }

        if (_is_firmware) {
            if (!OtaUpdater::isCompatibleFirmware(data, len)) {
                handleError(request, 503); // service unavailable
                return;
            }

            const esp_partition_t * target = nullptr;
#ifdef EMSESP_HAS_RECOVERY
            if (OtaUpdater::isRecoveryFirmware(data, len)) {
                target = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
                if (target == nullptr || target == esp_ota_get_running_partition()) {
                    emsesp::EMSESP::logger().err("The recovery firmware can't be installed on this board");
                    handleError(request, 406);
                    return;
                }

                _is_recovery = true;
                emsesp::EMSESP::logger().info("Recovery firmware uploading to the %s partition (size: %dKB). Please wait...", target->label, filesize / 1024);
            } else
#endif
            {
                if (filesize < emsesp::System::MIN_FIRMWARE_SIZE) {
                    emsesp::EMSESP::logger().err("Unsupported file type: %s, size: %u", filename.c_str(), filesize);
                    handleError(request, 406);
                    return;
                }
                emsesp::EMSESP::logger().info("Firmware uploading (file %s, size: %dKB). Please wait...", filename.c_str(), filesize / 1024);
            }

            // turn off UART to prevent interference with the upload
            emsesp::EMSuart::stop();

            // tell main loop we're uploading so services as paused (e.g. MQTT)
            emsesp::EMSESP::system_.systemStatus(emsesp::SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING);

            if (_ota.beginFirmware(filesize, target)) {
                if (_ota.md5Applied()) {
                    emsesp::EMSESP::logger().info("Firmware MD5 check enabled (%s)", _ota.md5());
                }
            } else {
                emsesp::EMSESP::logger().err("OTA begin failed: %s", _ota.errorString());
                handleError(request, 507); // failed to begin, send an error response Insufficient Storage
                return;
            }
        } else if (_is_filesystem) {
            if (!ota_file::is_littlefs(data, len)) {
                emsesp::EMSESP::logger().err("%s is not a LittleFS image", filename.c_str());
                handleError(request, 406);
                return;
            }

            // LittleFS filesystem image - flash directly to the spiffs/littlefs partition
            emsesp::EMSESP::logger().info("Uploading filesystem file %s (size: %uKB). Please wait...", filename.c_str(), static_cast<unsigned>(filesize / 1024));
            emsesp::EMSuart::stop();
            LittleFS.end(); // unmount LittleFS before we overwrite the partition under it

            if (!_ota.beginFilesystem(filesize)) {
                emsesp::EMSESP::logger().err("Filesystem upload failed: %s", _ota.errorString());
                handleError(request, _ota.notOfficial() ? 412 : 507);
                return;
            }
        } else {
            // its a normal file, open a new temp file to write the contents too
            request->_tempFile = LittleFS.open(TEMP_FILENAME_PATH, "w");
        }
    }

    if (request != _upload_request) {
        return; // rejected
    }

    if (_is_firmware || _is_filesystem) {
        if (!request->_tempObject) {
            //continue with the OTA update
            if (!_ota.write(data, len)) {
                emsesp::EMSESP::logger().err("OTA update failed at offset %u (chunk %u): %s",
                                             static_cast<unsigned>(_ota.progress()),
                                             static_cast<unsigned>(len),
                                             _ota.errorString());
                _ota.abort();
                handleError(request, 500); // internal error, failed
                return;
            }

            if (_is_firmware) {
                // the percentage written, for the upload scripts. A VPN or proxy hides it from the sender
                const size_t pct = (index + len) * 100 / request->contentLength();
                emsesp::EMSESP::system_.systemStatus(emsesp::SYSTEM_STATUS::SYSTEM_STATUS_UPLOADING + pct);
            }

            if (final) {
                if (!_ota.end()) {
                    emsesp::EMSESP::logger().err("OTA update failed: %s", _ota.errorString());
                    handleError(request, _ota.notOfficial() ? 412 : 500); // 412 Precondition Failed, a custom build that wasn't agreed to
                    return;
                }
            }
        }
    } else {
        // stream the incoming chunk to the opened file
        if (len && len != request->_tempFile.write(data, len)) {
            handleError(request, 507); // 507-Insufficient Storage
        }
    }
}

void UploadFileService::logOfficial() {
    if (_ota.isOfficial()) {
        emsesp::EMSESP::logger().info("Official EMS-ESP build, signature verified");
    } else {
        emsesp::EMSESP::logger().warning("Custom build installed, it isn't signed by EMS-ESP");
    }
}

void UploadFileService::uploadComplete(AsyncWebServerRequest * request) {
    // rejected, or a request without a file. The state below belongs to another upload
    if (request != _upload_request) {
        if (request->_tempObject) {
            request->send(*static_cast<int *>(request->_tempObject));
        } else {
            request->send(AuthenticationPredicates::IS_ADMIN(_securityManager->authenticateRequest(request)) ? 400 : 403);
        }
        return;
    }
    _upload_request = nullptr;

    if (request->_tempObject) {
        const int code = *static_cast<int *>(request->_tempObject);
        if (!_response_sent && code >= 400) {
            request->send(request->beginResponse(code));
            _response_sent = true;
        }

        _is_firmware   = false;
        _is_filesystem = false;
        _is_recovery   = false;
        emsesp::EMSESP::system_.systemStatus(emsesp::SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);
        return;
    }

    // did we just complete uploading a json file?
    if (request->_tempFile) {
        emsesp::EMSESP::logger().info("Settings upload successful");
        request->_tempFile.close(); // close the file handle as the upload is now done
        AsyncWebServerResponse * response = request->beginResponse(200);
        request->send(response);
        emsesp::EMSESP::system_.systemStatus(
            emsesp::SYSTEM_STATUS::SYSTEM_STATUS_PENDING_RESTART); // will be handled by the main loop. We use pending for the Web's SystemMonitor
        return;
    }

    if (_is_firmware || _is_filesystem) {
        emsesp::EMSESP::system_.uart_init(); // re-enable UART
    }

    // check if it was a firmware or filesystem image upgrade
    // if no error, send the success response and request a restart
#ifdef EMSESP_HAS_RECOVERY
    if (_is_recovery && !request->_tempObject) {
        emsesp::EMSESP::logger().info("Recovery app upload successful");
        emsesp::EMSESP::system_.recovery_installed();
        auto *     response = new emsesp::PsramAsyncJsonResponse(false);
        JsonObject root     = response->getRoot();
        root["recovery"]    = true;
        root["official"]    = _ota.isOfficial();
        logOfficial();
        if (_ota.md5Applied()) {
            emsesp::EMSESP::logger().info("Firmware MD5 matches");
            root["md5_ok"] = true;
        }

        response->setLength();
        request->send(response);
        _ota.clearMd5();
        _is_recovery = false;
        emsesp::EMSESP::system_.systemStatus(emsesp::SYSTEM_STATUS::SYSTEM_STATUS_NORMAL); // no restart needed
        return;
    }
#endif

    if ((_is_firmware || _is_filesystem) && !request->_tempObject) {
        emsesp::EMSESP::logger().info(_is_firmware ? "App firmware upload successful" : "Filesystem upload successful");
        if (_is_firmware) {
            // set NVS to tell EMS-ESP this is a new fresh firmware on next restart
            emsesp::EMSESP::nvs_.putBool(emsesp::EMSESP_NVS_BOOT_NEW_FIRMWARE, true);
        }

        if (_is_firmware) {
            auto *     response = new emsesp::PsramAsyncJsonResponse(false);
            JsonObject root     = response->getRoot();
            root["official"]    = _ota.isOfficial();
            logOfficial();
            if (_ota.md5Applied()) {
                emsesp::EMSESP::logger().info("Firmware MD5 matches");
                root["md5_ok"] = true;
                _ota.clearMd5();
            }
            response->setLength();
            request->send(response);
        } else {
            AsyncWebServerResponse * response = request->beginResponse(200);
            request->send(response);
        }
        _is_firmware   = false;
        _is_filesystem = false;
        emsesp::EMSESP::system_.systemStatus(
            emsesp::SYSTEM_STATUS::SYSTEM_STATUS_PENDING_RESTART); // will be handled by the main loop. We use pending for the Web's SystemMonitor
        return;
    }

    // add MD5 to the response
    if (_ota.hasMd5()) {
        auto *     response = new emsesp::PsramAsyncJsonResponse(false);
        JsonObject root     = response->getRoot();
        root["md5"]         = _ota.md5();
        response->setLength();
        request->send(response);
        return;
    }

    handleError(request, 500);
}

// remembers the error for uploadComplete(), without touching the upload state
void UploadFileService::setError(AsyncWebServerRequest * request, int code) {
    if (request->_tempObject) {
        return;
    }
    // stop later chunks from retrying the write. The request destructor frees _tempObject, so it must be heap memory
    auto * error = static_cast<int *>(malloc(sizeof(int)));
    if (error) {
        *error = code;
    }
    request->_tempObject = error;
    emsesp::EMSESP::logger().info("Upload error: %d", code);
}

void UploadFileService::handleError(AsyncWebServerRequest * request, int code) {
    // if we have had an error already, do nothing
    if (request->_tempObject) {
        return;
    }
    setError(request, code);

    emsesp::EMSESP::system_.uart_init(); // re-enable UART
    _ota.abort();
    if (code != 412 && code != SecurityManager::PASSWORD_REQUIRED) {
        _ota.clearMd5(); // kept for a retry of the same file
    }

    // uploadComplete() sends the error code. The web server only writes a response once the whole body has
    // arrived, so closing the connection here to fail fast would lose the response.

    // if we aborted a filesystem upload, remount LittleFS so the device keeps working
    if (_is_filesystem) {
        LittleFS.begin();
    }
}

void UploadFileService::handleDisconnect() {
    _upload_request = nullptr;
    if (_is_firmware || _is_filesystem) {
        emsesp::EMSESP::logger().info("Upload aborted, the client disconnected");
        emsesp::EMSESP::system_.uart_init(); // re-enable UART
        _ota.abort();
        if (_is_filesystem) {
            LittleFS.begin(); // unmounted for the upload, settings can't be saved without it
            emsesp::EMSESP::logger().warning("The filesystem may be incomplete, upload the image again before restarting");
        }
        emsesp::EMSESP::system_.systemStatus(emsesp::SYSTEM_STATUS::SYSTEM_STATUS_NORMAL);
    }

    _is_firmware   = false;
    _is_filesystem = false;
    _is_recovery   = false;
}
