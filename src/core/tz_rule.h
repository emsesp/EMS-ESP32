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

#ifndef EMSESP_TZ_RULE_H
#define EMSESP_TZ_RULE_H

#include <cstdint>
#include <ctime>

namespace emsesp {

// Local time in a POSIX TZ zone such as "CET-1CEST,M3.5.0,M10.5.0/3", without setenv("TZ"): that changes the zone
// for every task at once, so another task calling localtime() meanwhile would get the wrong one.
// shortcut: only the forms in tz_zones.h (<name> or letters, offsets with :mm, Mm.w.d rules with /time), a zone with
// Jn or n rules doesn't parse and the caller falls back to the device's own zone
class TzRule {
  public:
    bool parse(const char * tz) {
        const char * p = tz;
        if (!p || !name(p) || !offset(p, std_off_)) {
            return false;
        }
        has_dst_ = !at_end(p);
        if (!has_dst_) {
            return true;
        }
        if (!name(p)) {
            return false;
        }
        dst_off_ = std_off_ - 3600;
        if (*p != ',' && (*p == '+' || *p == '-' || (*p >= '0' && *p <= '9')) && !offset(p, dst_off_)) {
            return false;
        }
        return *p++ == ',' && rule(p, start_) && *p++ == ',' && rule(p, end_) && at_end(p);
    }

    void localtime(time_t utc, struct tm & out) const {
        const bool   dst = is_dst(utc);
        const time_t t   = utc - (dst ? dst_off_ : std_off_);
        gmtime_r(&t, &out);
        out.tm_isdst = dst;
    }

    // tm_isdst is ignored, the rules decide. Fields out of range are carried over like mktime() does
    time_t mktime(const struct tm & local) const {
        const int     mon  = local.tm_mon;
        const int     year = local.tm_year + 1900 + (mon >= 0 ? mon / 12 : (mon - 11) / 12);
        const int     m    = (mon % 12 + 12) % 12 + 1;
        const int64_t secs = (days_from_civil(year, m, 1) + local.tm_mday - 1) * 86400LL + local.tm_hour * 3600LL + local.tm_min * 60LL + local.tm_sec;
        if (has_dst_ && is_dst(static_cast<time_t>(secs + dst_off_))) {
            return static_cast<time_t>(secs + dst_off_);
        }
        return static_cast<time_t>(secs + std_off_);
    }

  private:
    struct Rule {
        int     month, week, day;
        int32_t time = 7200; // seconds after midnight local time, may be negative or past 24h
    };

    int32_t std_off_ = 0; // seconds west of UTC, as in POSIX
    int32_t dst_off_ = 0;
    bool    has_dst_ = false;
    Rule    start_{};
    Rule    end_{};

    // NTPSettings pads the stored zone with spaces
    static bool at_end(const char * p) {
        return *p == '\0' || *p == ' ';
    }

    static bool name(const char *& p) {
        if (*p == '<') {
            while (*p && *p != '>') {
                p++;
            }
            return *p++ == '>';
        }
        const char * start = p;
        while ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
            p++;
        }
        return p - start >= 3;
    }

    // [+-]h[:mm[:ss]]
    static bool offset(const char *& p, int32_t & out) {
        int sign = 1;
        if (*p == '+' || *p == '-') {
            sign = *p++ == '-' ? -1 : 1;
        }
        int32_t secs = 0;
        for (int part = 0; part < 3; part++) {
            if (part && *p != ':') {
                break;
            }
            if (part) {
                p++;
            }
            if (*p < '0' || *p > '9') {
                return false;
            }
            int n = 0;
            while (*p >= '0' && *p <= '9') {
                n = n * 10 + (*p++ - '0');
            }
            secs += n * (part == 0 ? 3600 : part == 1 ? 60 : 1);
        }
        out = sign * secs;
        return true;
    }

    // Mm.w.d[/time]
    static bool rule(const char *& p, Rule & r) {
        if (*p++ != 'M') {
            return false;
        }
        int * fields[3] = {&r.month, &r.week, &r.day};
        for (int i = 0; i < 3; i++) {
            if ((i && *p++ != '.') || *p < '0' || *p > '9') {
                return false;
            }
            *fields[i] = 0;
            while (*p >= '0' && *p <= '9') {
                *fields[i] = *fields[i] * 10 + (*p++ - '0');
            }
        }
        if (r.month < 1 || r.month > 12 || r.week < 1 || r.week > 5 || r.day > 6) {
            return false;
        }
        return *p != '/' || offset(++p, r.time);
    }

    // days since 1970-01-01
    static int64_t days_from_civil(int y, int m, int d) {
        y -= m <= 2;
        const int64_t era = (y >= 0 ? y : y - 399) / 400;
        const int64_t yoe = y - era * 400;
        const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    }

    // the day of the rule's transition in that year, in days since 1970-01-01
    static int64_t rule_day(int year, const Rule & r) {
        const int64_t first   = days_from_civil(year, r.month, 1);
        const int64_t next    = r.month == 12 ? days_from_civil(year + 1, 1, 1) : days_from_civil(year, r.month + 1, 1);
        const int     weekday = static_cast<int>(((first + 4) % 7 + 7) % 7); // 1970-01-01 was a Thursday
        int64_t       day     = (r.day - weekday + 7) % 7 + (r.week - 1) * 7;
        while (first + day >= next) {
            day -= 7; // week 5 is the last one
        }
        return first + day;
    }

    bool is_dst(time_t utc) const {
        if (!has_dst_) {
            return false;
        }
        const time_t std_local = utc - std_off_;
        struct tm    tm;
        gmtime_r(&std_local, &tm);
        const int     year  = tm.tm_year + 1900;
        const int64_t start = rule_day(year, start_) * 86400 + start_.time + std_off_;   // start is given in standard time
        const int64_t end   = rule_day(year, end_) * 86400 + end_.time + dst_off_;       // end in summer time
        return start < end ? (utc >= start && utc < end) : !(utc >= end && utc < start); // southern zones span new year
    }
};

} // namespace emsesp

#endif
