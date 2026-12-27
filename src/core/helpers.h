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

#ifndef EMSESP_HELPERS_H
#define EMSESP_HELPERS_H

#include "telegram.h" // for EMS_VALUE_* settings
#include "emsesp_common.h"

namespace emsesp {

class Helpers {
  public:
    static char * render_value(char * result, const size_t len, const double value, const int8_t format); // format is the precision
    template <size_t N>
    static char * render_value(char (&result)[N], const double value, const int8_t format) {
        return render_value(result, N, value, format);
    }
    static char * render_value(char * result, const uint8_t value, const int8_t format, const uint8_t fahrenheit = 0);
    static char * render_value(char * result, const int8_t value, const int8_t format, const uint8_t fahrenheit = 0);
    static char * render_value(char * result, const uint16_t value, const int8_t format, const uint8_t fahrenheit = 0);
    static char * render_value(char * result, const uint32_t value, const int8_t format, const uint8_t fahrenheit = 0);
    static char * render_value(char * result, const int16_t value, const int8_t format, const uint8_t fahrenheit = 0);
    static char * render_value(char * result, const int32_t value, const int8_t format, const uint8_t fahrenheit = 0);
    static char * render_boolean(char * result, const bool value, const bool dashboard = false);
    static char * render_string(char * result, const char * s, const uint8_t len);
    static char * utf8tolatin1(char * result, const char * s, const uint8_t len);

    static char *             hextoa(char * result, const uint8_t value);
    static char *             hextoa(char * result, const uint16_t value);
    static std::string        hextoa(const uint8_t value, bool prefix = true);  // default prefix with 0x
    static std::string        hextoa(const uint16_t value, bool prefix = true); // default prefix with 0x
    static std::string        data_to_hex(const uint8_t * data, const uint8_t length);
    static char *             smallitoa(char * result, const uint8_t value);
    static char *             smallitoa(char * result, const uint16_t value);
    static char *             itoa(int32_t value, char * result, const uint8_t base = 10);
    static std::string        itoa(int16_t value);
    static uint32_t           hextoint(const char * hex);
    static int                atoint(const char * value);
    static uint32_t           abs(const int32_t i);
    static constexpr uint16_t TIME_INVALID = 0xFFFF;
    static uint16_t           string2minutes(const std::string & str);
    static float              numericoperator2scalefactor(int8_t numeric_operator);

    static double transformNumFloat(double value, const int8_t numeric_operator = 0, const uint8_t fahrenheit = 0);

    static std::string nvs_key(const char prefix, const char * name);

    static std::string toLower(std::string const & s);
    static std::string toUpper(std::string const & s);
    static std::string toLower(const char * s);
    static void        CharToUpperUTF8(char * c);

    static void replace_char(char * str, char find, char replace);

    static bool hasValue(const uint8_t & value, const uint8_t isBool = 0);
    static bool hasValue(const int8_t & value);
    static bool hasValue(const int16_t & value);
    static bool hasValue(const uint16_t & value);
    static bool hasValue(const uint32_t & value);
    static bool hasValue(const char * value);

    static bool value2number(const char * value, int & value_i, const int min = -2147483648, const int max = 2147483647);
    static bool value2float(const char * value, float & value_f);
    static bool value2bool(const char * value, bool & value_b);
    static bool value2string(const char * value, std::string & value_s);
    static bool value2enum(const char * value, uint8_t & value_ui, const char * const ** strs);
    static bool value2enum(const char * value, uint8_t & value_ui, const char * const ** strs, const std::vector<uint8_t> & mask);
    static bool value2enum(const char * value, uint8_t & value_ui, const char * const * strs);
    static bool value2enum(const char * value, uint8_t & value_ui, const char * const * strs, const std::vector<uint8_t> & mask);
    static bool value2temperature(const char * value, float & value_f, bool relative = false);
    static bool value2temperature(const char * value, int & value_i, const bool relative = false, const int min = -2147483648, const int max = 2147483647);

    static uint8_t count_items(const char * const ** list);
    static uint8_t count_items(const char * const * list);

    static const char * translated_word(const char * const * strings, const bool force_en = false);
    static int16_t      calc_dew(int16_t temp, uint8_t hum);

    // time in the thermostat's zone: its own when NTP "thermostat sync" gives it one, otherwise the device's
    static void   thermostat_localtime(time_t t, struct tm & out);
    static time_t thermostat_mktime(struct tm & local); // decides summer time itself and normalises local, like mktime()

    // count digits of s from pos as a number, false if one of them isn't a digit
    static bool digits(const char * s, size_t pos, size_t count, int & out);
    // an EMS clock's date and time from "ntp", "dd.mm.yyyy-hh:mm:ss-dw[-dst]" or "dd.mm.yyyy hh:mm[:ss]", see helpers.cpp
    static bool ems_datetime(const char * value, const int8_t id, uint8_t (&data)[8]);

#ifdef EMSESP_STANDALONE
#endif
  private:
    static char * remove_trailing_zero(char * result);
};

} // namespace emsesp

#endif
