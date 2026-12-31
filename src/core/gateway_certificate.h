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

#ifndef EMSESP_GATEWAY_CERTIFICATE_H
#define EMSESP_GATEWAY_CERTIFICATE_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string_view>

namespace emsesp {

// Checks the certificate scripts/sign_gateway.py makes for one gateway:
//   EMSESP-GW1|<factory MAC>|<model>|<hardware revision>|<batch>|<signature>
// The signature is ECDSA P-256 over SHA-256 of everything before the last |, as r and s in base64url without padding
class GatewayCertificate {
  public:
    static constexpr size_t MAX_LENGTH       = 160;
    static constexpr size_t MAX_MODEL_LENGTH = 12;

    using PublicKeys = std::initializer_list<std::array<uint8_t, 64>>;

    enum class Result : uint8_t { OK, BAD_FORMAT, OTHER_GATEWAY, BAD_SIGNATURE };

    // model is only set when the result is OK
    static Result       verify(std::string_view certificate, const uint8_t (&mac)[6], PublicKeys keys, char (&model)[MAX_MODEL_LENGTH + 1]);
    static const char * reason(Result result);
};

} // namespace emsesp

#endif
