#ifndef UUID_SYSLOG_UTC_OFFSET_H_
#define UUID_SYSLOG_UTC_OFFSET_H_

#include <time.h>

// No network code in here, so the native tests can include it

namespace uuid {

namespace syslog {

// Minutes that local time is ahead of UTC at the given time. Zones go from -12:00 to +14:00,
// so the clock times alone are not enough: the day has to be compared too.
inline int utc_offset_minutes(const time_t time) {
    struct tm utc;
    struct tm local;
    gmtime_r(&time, &utc);
    localtime_r(&time, &local);

    const int days = local.tm_year != utc.tm_year ? local.tm_year - utc.tm_year : local.tm_yday - utc.tm_yday;
    return 1440 * days + 60 * (local.tm_hour - utc.tm_hour) + local.tm_min - utc.tm_min;
}

} // namespace syslog

} // namespace uuid

#endif
