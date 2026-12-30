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

#include "gateway_certificate.h"

#include <cstdio>
#include <cstring>

#include <micro-ecc/uECC.h>

#ifdef EMSESP_STANDALONE
#include <PortableSha256.h>
#else
#include <mbedtls/md.h>
#endif

namespace emsesp {

static bool is_digit(const char c) {
    return c >= '0' && c <= '9';
}

static bool is_number(std::string_view s, const size_t max_length) {
    if (s.empty() || s.size() > max_length) {
        return false;
    }
    for (const char c : s) {
        if (!is_digit(c)) {
            return false;
        }
    }
    return true;
}

static int base64url_value(const char c) {
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 26;
    }
    if (is_digit(c)) {
        return c - '0' + 52;
    }
    return c == '-' ? 62 : c == '_' ? 63 : -1;
}

static bool decode_signature(std::string_view s, uint8_t (&rs)[64]) {
    if (s.size() != 86) { // 64 bytes without padding
        return false;
    }
    uint32_t bits  = 0;
    int      count = 0;
    size_t   pos   = 0;
    for (const char c : s) {
        const int value = base64url_value(c);
        if (value < 0) {
            return false;
        }
        bits = (bits << 6) | value;
        count += 6;
        if (count >= 8) {
            count -= 8;
            rs[pos++] = bits >> count;
            bits &= (1u << count) - 1;
        }
    }
    return bits == 0; // the unused bits of the last character, so there is one way to write a signature
}

static bool sha256(std::string_view data, uint8_t (&digest)[32]) {
#ifdef EMSESP_STANDALONE
    PortableSha256 sha;
    sha.update(reinterpret_cast<const uint8_t *>(data.data()), data.size());
    sha.finish(digest);
    return true;
#else
    return mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), reinterpret_cast<const uint8_t *>(data.data()), data.size(), digest) == 0;
#endif
}

GatewayCertificate::Result GatewayCertificate::verify(std::string_view certificate, const uint8_t (&mac)[6], PublicKeys keys, char (&model)[MAX_MODEL_LENGTH + 1]) {
    if (certificate.size() > MAX_LENGTH) {
        return Result::BAD_FORMAT;
    }

    // format, MAC, model, revision, batch, signature
    std::string_view fields[6];
    std::string_view rest = certificate;
    for (size_t i = 0; i < 5; i++) {
        const size_t end = rest.find('|');
        if (end == std::string_view::npos) {
            return Result::BAD_FORMAT;
        }
        fields[i] = rest.substr(0, end);
        rest.remove_prefix(end + 1);
    }
    fields[5] = rest; // another | isn't base64url

    if (fields[0] != "EMSESP-GW1" || fields[1].size() != 12) {
        return Result::BAD_FORMAT;
    }
    for (const char c : fields[1]) {
        if (!is_digit(c) && !(c >= 'A' && c <= 'F')) {
            return Result::BAD_FORMAT;
        }
    }

    if (fields[2].empty() || fields[2].size() > MAX_MODEL_LENGTH) {
        return Result::BAD_FORMAT;
    }
    for (const char c : fields[2]) {
        if (!is_digit(c) && !(c >= 'A' && c <= 'Z') && c != '.') {
            return Result::BAD_FORMAT;
        }
    }

    const size_t dot = fields[3].find('.');
    if (dot == std::string_view::npos || !is_number(fields[3].substr(0, dot), 2) || !is_number(fields[3].substr(dot + 1), 2) || !is_number(fields[4], 8)) {
        return Result::BAD_FORMAT;
    }

    uint8_t rs[64];
    if (!decode_signature(fields[5], rs)) {
        return Result::BAD_FORMAT;
    }

    char own_mac[13];
    snprintf(own_mac, sizeof(own_mac), "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    if (fields[1] != own_mac) {
        return Result::OTHER_GATEWAY;
    }

    uint8_t digest[32];
    if (!sha256(certificate.substr(0, certificate.size() - fields[5].size() - 1), digest)) {
        return Result::BAD_SIGNATURE;
    }
    for (const auto & key : keys) {
        if (uECC_verify(key.data(), digest, sizeof(digest), rs, uECC_secp256r1())) {
            memcpy(model, fields[2].data(), fields[2].size());
            model[fields[2].size()] = '\0';
            return Result::OK;
        }
    }
    return Result::BAD_SIGNATURE;
}

const char * GatewayCertificate::reason(const Result result) {
    switch (result) {
    case Result::OK:
        return "valid";
    case Result::OTHER_GATEWAY:
        return "made for another gateway";
    case Result::BAD_SIGNATURE:
        return "signature not valid";
    case Result::BAD_FORMAT:
    default:
        return "not a gateway certificate";
    }
}

} // namespace emsesp
