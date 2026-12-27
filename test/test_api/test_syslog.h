// the UTC offset in the syslog timestamp

#include <cstdlib>
#include <string>

#include "../../lib/uuid-syslog/src/uuid/utc_offset.h"

// both 1 January and 1 July 2026, at every hour of the day
static void syslog_check_zone(const char * zone, int january, int july) {
    const char *      tz  = getenv("TZ");
    const std::string old = tz ? tz : "";
    setenv("TZ", zone, 1);
    tzset();

    int wrong = 0;
    for (int hour = 0; hour < 24; hour++) {
        wrong += uuid::syslog::utc_offset_minutes(1767225600 + hour * 3600) != january;
        wrong += uuid::syslog::utc_offset_minutes(1782864000 + hour * 3600) != july;
    }

    if (tz) {
        setenv("TZ", old.c_str(), 1);
    } else {
        unsetenv("TZ");
    }
    tzset();
    TEST_ASSERT_EQUAL_MESSAGE(0, wrong, zone);
}

void syslog_utc_offset_test() {
    syslog_check_zone("NZST-12NZDT,M9.5.0,M4.1.0/3", 780, 720);
    syslog_check_zone("<+14>-14", 840, 840);
    syslog_check_zone("<-12>12", -720, -720);
    syslog_check_zone("IST-5:30", 330, 330);
    syslog_check_zone("NST3:30NDT,M3.2.0,M11.1.0", -210, -150);
    syslog_check_zone("CET-1CEST,M3.5.0,M10.5.0/3", 60, 120);
    syslog_check_zone("UTC0", 0, 0);
}

void run_syslog_tests() {
    RUN_TEST(syslog_utc_offset_test);
}
