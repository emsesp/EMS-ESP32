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

// Header only, used by the recovery firmware

#ifndef EMSESP_UPLOAD_TARGET_H
#define EMSESP_UPLOAD_TARGET_H

#include "firmwareVersion.h"

#include <cstdint>
#include <vector>

struct UploadSlot {
    bool         factory;
    bool         valid;
    bool         failed;       // the bootloader marked the firmware as failed to start
    uint32_t     install_date; // UTC epoch, 0 if unknown, JUST_UPLOADED in this recovery session
    const char * version;      // empty if unknown
};

static constexpr uint32_t JUST_UPLOADED = UINT32_MAX;

// a is replaced before b. Install dates when both are known, otherwise the lower version, otherwise an unknown date
// counts as the oldest. A firmware uploaded in this session is never older
inline bool older_firmware(const UploadSlot & a, const UploadSlot & b) {
    const bool dates = (a.install_date && b.install_date) || a.install_date == JUST_UPLOADED || b.install_date == JUST_UPLOADED;
    if (!dates && a.version[0] && b.version[0]) {
        const emsesp::FirmwareVersion va(a.version);
        const emsesp::FirmwareVersion vb(b.version);
        if (va != vb) {
            return va < vb;
        }
    }
    return a.install_date < b.install_date;
}

// The slot an upload replaces by default, -1 if there is no OTA slot. An empty slot if there is one, then one whose
// firmware failed to start, so a working firmware is kept. Otherwise the older firmware, keeping the most recent one
// as a fallback.
inline int default_upload_slot(const std::vector<UploadSlot> & slots) {
    auto rank = [](const UploadSlot & s) { return !s.valid ? 0 : s.failed ? 1 : 2; };
    int  best = -1;
    for (int i = 0; i < static_cast<int>(slots.size()); i++) {
        const UploadSlot & s = slots[i];
        if (s.factory) {
            continue;
        }
        if (best < 0 || rank(s) < rank(slots[best]) || (rank(s) == rank(slots[best]) && older_firmware(s, slots[best]))) {
            best = i;
        }
    }
    return best;
}

#endif
