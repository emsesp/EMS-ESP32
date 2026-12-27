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

#ifndef EMSESP_FIRMWARE_URL_H
#define EMSESP_FIRMWARE_URL_H

#include <cstddef>
#include <cstring>
#include <strings.h>

// Firmware can only be installed from a URL of an EMS-ESP release on GitHub, other files have to be uploaded
namespace FirmwareURL {

constexpr const char * RELEASES = "https://github.com/emsesp/EMS-ESP32/releases/";

// where GitHub redirects release downloads to
constexpr const char * DOWNLOAD_HOSTS[] = {"release-assets.githubusercontent.com", "objects.githubusercontent.com"};

// no spaces or control characters (they would end up in the request line), no user info, and no "..".
// A URL the user supplies may not contain percent-encoding, which can hide "..". A redirect may: GitHub's
// signed download URLs encode ':' and '+' that way, and that encoding is forwarded to the download host as-is
inline bool clean(const char * url, bool allow_percent) {
    for (const char * c = url; *c; c++) {
        if (static_cast<unsigned char>(*c) <= 0x20 || static_cast<unsigned char>(*c) >= 0x7f || *c == '\\' || *c == '@' || (*c == '%' && !allow_percent)) {
            return false;
        }
    }
    return strstr(url, "..") == nullptr;
}

// the URL given to install from
inline bool allowed(const char * url) {
    return url && clean(url, false) && strncasecmp(url, RELEASES, strlen(RELEASES)) == 0 && url[strlen(RELEASES)] != '\0';
}

// a URL that the download is redirected to. Those hosts serve files of any repository, but only the redirect
// of an EMS-ESP release leads there
inline bool redirect_allowed(const char * url) {
    if (allowed(url)) {
        return true;
    }
    if (!url || !clean(url, true) || strncasecmp(url, "https://", 8) != 0) {
        return false;
    }
    const char * host = url + 8;
    for (const char * download_host : DOWNLOAD_HOSTS) {
        const size_t len = strlen(download_host);
        if (strncasecmp(host, download_host, len) == 0 && host[len] == '/') {
            return true;
        }
    }
    return false;
}

// the file name in the URL is the one rename_fw.py gives an image with this project name and version:
// <project>-<version with _ for .>-ESP32...
inline bool names_image(const char * url, const char * project, const char * version) {
    const char * slash = strrchr(url, '/');
    const char * name  = slash ? slash + 1 : url;
    const size_t len   = strlen(project);
    if (len == 0 || *version == '\0' || strncmp(name, project, len) != 0 || name[len] != '-') {
        return false;
    }
    name += len + 1;
    for (; *version; version++, name++) {
        if (*name != (*version == '.' ? '_' : *version)) {
            return false;
        }
    }
    return strncmp(name, "-ESP32", 6) == 0;
}

} // namespace FirmwareURL

#endif
