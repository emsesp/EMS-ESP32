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

// Header only, the recovery firmware includes it too

#ifndef EMSESP_FNV1A_H
#define EMSESP_FNV1A_H

#include <cstddef>
#include <cstdint>

// FNV-1a, a small hash to recognise a string again without keeping it
static constexpr uint32_t FNV1A_SEED = 2166136261u;

inline uint32_t fnv1a(const uint8_t * data, size_t len, uint32_t hash = FNV1A_SEED) {
    for (size_t i = 0; i < len; i++) {
        hash = (hash ^ data[i]) * 16777619u;
    }
    return hash;
}

inline uint32_t fnv1a(const char * s, uint32_t hash = FNV1A_SEED) {
    for (; *s; s++) {
        hash = (hash ^ static_cast<uint8_t>(*s)) * 16777619u;
    }
    return hash;
}

#endif
