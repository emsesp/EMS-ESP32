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

#include "helpers.h"
#include "emsesp.h"
#include "tz_rule.h"

#include <atomic>

namespace emsesp {

// like itoa but for hex, and quicker
// note: only for single byte hex values
char * Helpers::hextoa(char * result, const uint8_t value) {
    char *  p    = result;
    uint8_t nib1 = (value >> 4) & 0x0F;
    uint8_t nib2 = (value >> 0) & 0x0F;
    *p++         = nib1 < 0xA ? '0' + nib1 : 'A' + nib1 - 0xA;
    *p++         = nib2 < 0xA ? '0' + nib2 : 'A' + nib2 - 0xA;
    *p           = '\0'; // null terminate just in case
    return result;
}

// same as hextoa but uses to a hex std::string
std::string Helpers::hextoa(const uint8_t value, bool prefix) {
    if (prefix) {
        char buf[5]; // "0x" + 2 hex chars + null
        buf[0] = '0';
        buf[1] = 'x';
        hextoa(&buf[2], value);
        return std::string(buf);
    } else {
        char buf[3];
        hextoa(buf, value);
        return std::string(buf);
    }
}

// same for 16 bit values
char * Helpers::hextoa(char * result, const uint16_t value) {
    if (value <= 0xFF) {
        return hextoa(result, (uint8_t)value);
    }

    hextoa(result, (uint8_t)(value >> 8));
    hextoa(&result[2], (uint8_t)(value & 0xFF));
    return result;
}

// same as above but to a hex string
std::string Helpers::hextoa(const uint16_t value, bool prefix) {
    if (prefix) {
        char buf[7]; // "0x" + 4 hex chars + null
        buf[0] = '0';
        buf[1] = 'x';
        hextoa(&buf[2], value);
        return std::string(buf);
    } else {
        char buf[5];
        hextoa(buf, value);
        return std::string(buf);
    }
}

// fast itoa returning a std::string
// http://www.strudel.org.uk/itoa/
std::string Helpers::itoa(int16_t value) {
    // int16_t max: -32768 to 32767 = max 6 chars + null
    char   buf[8];
    char * p = buf + sizeof(buf) - 1;
    *p       = '\0';

    bool    negative = value < 0;
    int32_t abs_val  = negative ? -(int32_t)value : value; // cast to int32 to handle -32768

    // Build string in reverse
    do {
        *--p = '0' + (abs_val % 10);
        abs_val /= 10;
    } while (abs_val > 0);

    if (negative) {
        *--p = '-';
    }

    return std::string(p);
}

/*
  * fast itoa
  * written by Lukás Chmela, Released under GPLv3. http://www.strudel.org.uk/itoa/ version 0.4
  * optimized for ESP32 for EMS-ESP
  */
char * Helpers::itoa(int32_t value, char * result, const uint8_t base) {
    // check that the base if valid
    if (base < 2 || base > 36) {
        *result = '\0';
        return result;
    }

    char *  ptr = result, *ptr1 = result;
    int32_t tmp_value;

    do {
        tmp_value = value;
        value /= base;
        *ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz"[35 + (tmp_value - value * base)];
    } while (value);

    // Apply negative sign
    if (tmp_value < 0) {
        *ptr++ = '-';
    }

    *ptr-- = '\0';
    while (ptr1 < ptr) {
        char tmp_char = *ptr;
        *ptr--        = *ptr1;
        *ptr1++       = tmp_char;
    }

    return result;
}

// for decimals 0 to 99, printed as a 2 char string
char * Helpers::smallitoa(char * result, const uint8_t value) {
    result[0] = ((value / 10) == 0) ? '0' : (value / 10) + '0';
    result[1] = (value % 10) + '0';
    result[2] = '\0';
    return result;
}

// for decimals 0 to 999, printed as a string
char * Helpers::smallitoa(char * result, const uint16_t value) {
    result[0] = ((value / 100) == 0) ? '0' : (value / 100) + '0';
    result[1] = (((value % 100) / 10) == 0) ? '0' : ((value % 100) / 10) + '0';
    result[2] = (value % 10) + '0';
    result[3] = '\0';
    return result;
}

// work out how to display booleans
// for strings only
char * Helpers::render_boolean(char * result, const bool value, const bool dashboard) {
    uint8_t bool_format_ = dashboard ? EMSESP::system_.bool_dashboard() : EMSESP::system_.bool_format();

    if (bool_format_ == BOOL_FORMAT_ONOFF_STR) {
        strlcpy(result, value ? translated_word(FL_(on)) : translated_word(FL_(off)), 12);
    } else if (bool_format_ == BOOL_FORMAT_ONOFF_STR_CAP) {
        strlcpy(result, value ? translated_word(FL_(ON)) : translated_word(FL_(OFF)), 12);
    } else if ((bool_format_ == BOOL_FORMAT_10) || (bool_format_ == BOOL_FORMAT_10_STR)) {
        strlcpy(result, value ? "1" : "0", 2);
    } else {
        strlcpy(result, value ? "true" : "false", 7); // default
    }

    return result;
}

char * Helpers::remove_trailing_zero(char * result) {
    if (strchr(result, '.')) {
        while (result[strlen(result) - 1] == '0') {
            result[strlen(result) - 1] = '\0';
        }

        if (result[strlen(result) - 1] == '.') {
            result[strlen(result) - 1] = '\0';
        }
    }

    return result;
}

// convert unsigned int (single byte) to text value and returns it
// format: 255(0xFF)=boolean, 0=no formatting, otherwise divide by format
char * Helpers::render_value(char * result, uint8_t value, int8_t format, const uint8_t fahrenheit) {
    // special check if its a boolean
    if ((uint8_t)format == EMS_VALUE_BOOL) {
        if (value == EMS_VALUE_BOOL_OFF) {
            render_boolean(result, false);
        } else if (value == EMS_VALUE_BOOL_NOTSET) {
            return nullptr;
        } else {
            render_boolean(result, true); // assume on. could have value 0x01 or 0xFF
        }

        return result;
    }

    if (!hasValue(value)) {
        return nullptr;
    }

    int16_t new_value = fahrenheit ? lround(format ? value * 1.8 + 32 * format * (fahrenheit - 1) : value * 1.8 + 32 * (fahrenheit - 1)) : value;

    if (!format) {
        itoa(new_value, result, 10); // format = 0
        return result;
    }

    char s2[10];

    // special case for / 2
    if (format == 2) {
        strlcpy(result, itoa(new_value >> 1, s2, 10), 5);
        strlcat(result, ".", 5);
        strlcat(result, ((new_value & 0x01) ? "5" : "0"), 7);
    } else if (format == 4) {
        strlcpy(result, itoa(new_value >> 2, s2, 10), 5);
        strlcat(result, ".", 5);
        new_value = (new_value & 0x03) * 25;
        strlcat(result, itoa(new_value, s2, 10), 7);
    } else if (format > 0) {
        strlcpy(result, itoa(new_value / format, s2, 10), 5);
        strlcat(result, ".", 5);
        strlcat(result, itoa(new_value % format, s2, 10), 7);
    } else {
        strlcpy(result, itoa(new_value * format * -1, s2, 10), 5);
    }

    return remove_trailing_zero(result);
}

// float: convert float to char
// format is the precision, 0 to 8
// the result is cut to fit len
char * Helpers::render_value(char * out, const size_t len, const double value, const int8_t format) {
    if (format > 8) {
        return nullptr;
    }

    // whole numbers beyond long long can't be converted, render them as 0
    if (!std::isfinite(value) || std::fabs(value) >= 1e18) {
        strlcpy(out, "0", len);
        return out;
    }

    uint32_t p[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000};

    char   buf[32]; // sign, 19 digits, point, 8 decimals
    char * result = buf;
    double v      = value < 0 ? value - 1.0 / (2 * p[format]) : value + 1.0 / (2 * p[format]);
    auto   whole  = (long long)v;

    if (whole <= 0 && v < 0) {
        result[0] = '-';
        result++;
        whole = -whole;
        v     = -v;
    }
#ifndef EMSESP_STANDALONE
    lltoa(whole, result, 10);
#else
    snprintf(result, 20, "%lld", whole);
#endif

    while (*result != '\0') {
        result++;
    }

    *result++    = '.';
    auto decimal = abs((int32_t)((v - whole) * p[format]));
    for (int8_t i = 1; i < format; i++) {
        if (decimal < p[i]) {
            *result++ = '0'; // add leading zeros
        }
    }

    itoa(decimal, result, 10);

    strlcpy(out, remove_trailing_zero(buf), len);
    return out;
}

// int32: convert signed 32bit to text string and returns string
// format: 0=no division, other divide by the value given and render with a decimal point
char * Helpers::render_value(char * result, const int32_t value, const int8_t format, const uint8_t fahrenheit) {
    int32_t new_value = fahrenheit ? lround(format ? value * 1.8 + 32 * format * (fahrenheit - 1) : value * 1.8 + 32 * (fahrenheit - 1)) : value;
    char    s[13]     = {0};
    // just print it if no conversion required (format = 0)
    if (!format) {
        strlcpy(result, itoa(new_value, s, 10), sizeof(s)); // format is 0
        return result;
    }

    result[0] = '\0';

    // check for negative values
    if (new_value < 0) {
        strlcpy(result, "-", sizeof(s));
        new_value *= -1; // convert to positive
    } else {
        strlcpy(result, "", sizeof(s));
    }

    // do floating point
    if (format == 2) {
        // divide by 2
        strlcat(result, itoa(new_value / 2, s, 10), sizeof(s));
        strlcat(result, ".", sizeof(s));
        strlcat(result, ((new_value & 0x01) ? "5" : "0"), sizeof(s));
    } else if (format > 0) {
        strlcat(result, itoa(new_value / format, s, 10), sizeof(s));
        strlcat(result, ".", sizeof(s));
        strlcat(result, itoa(((new_value % format) * 10) / format, s, 10), sizeof(s));
        if (format == 100) {
            strlcat(result, itoa(new_value % 10, s, 10), sizeof(s));
        }
    } else {
        strlcat(result, itoa(new_value * format * -1, s, 10), sizeof(s));
    }

    return remove_trailing_zero(result);
}

// int16: convert short (two bytes) to text string and prints it
char * Helpers::render_value(char * result, const int16_t value, const int8_t format, const uint8_t fahrenheit) {
    if (!hasValue(value)) {
        return nullptr;
    }

    return (render_value(result, (int32_t)value, format, fahrenheit)); // use same code, force it to a signed int
}

// uint16: convert unsigned short (two bytes) to text string and prints it
char * Helpers::render_value(char * result, const uint16_t value, const int8_t format, const uint8_t fahrenheit) {
    if (!hasValue(value)) {
        return nullptr;
    }

    return (render_value(result, (int32_t)value, format, fahrenheit)); // use same code, force it to a signed int
}

// int8: convert signed byte to text string and prints it
char * Helpers::render_value(char * result, const int8_t value, const int8_t format, const uint8_t fahrenheit) {
    if (!hasValue(value)) {
        return nullptr;
    }

    return (render_value(result, (int32_t)value, format, fahrenheit)); // use same code, force it to a signed int
}

// uint32: render long (4 byte) unsigned values
char * Helpers::render_value(char * result, const uint32_t value, const int8_t format, const uint8_t fahrenheit) {
    if (!hasValue(value)) {
        return nullptr;
    }

    result[0]          = '\0';
    uint32_t new_value = fahrenheit ? lround(format ? value * 1.8 + 32 * format * (fahrenheit - 1) : value * 1.8 + 32 * (fahrenheit - 1)) : value;
    char     s[14]     = {0};

    const unsigned long v = new_value;
    if (!format) {
        snprintf(result, sizeof(s), "%lu", v);
    } else if (format == 100) {
        snprintf(result, sizeof(s), "%lu.%02lu", v / 100, v % 100);
    } else if (format > 0) {
        const unsigned long f = format;
        snprintf(result, sizeof(s), "%lu.%lu", v / f, ((v % f) * 10) / f);
    } else {
        snprintf(result, sizeof(s), "%lu", v * static_cast<unsigned long>(-format));
    }

    return remove_trailing_zero(result);
}

// convert special Latin1 characters to UTF8
char * Helpers::render_string(char * result, const char * c, const uint8_t len) {
    char * p = result;
    // a character can take two bytes, and the terminator needs one more
    while (*c != '\0' && (p - result < len - 2)) {
        switch ((uint8_t)*c) {
        case 0xC4: // Ä
            *p     = 0xC3;
            *(++p) = 0x84;
            break;
        case 0xD6: // Ö
            *p     = 0xC3;
            *(++p) = 0x96;
            break;
        case 0xDC: // Ü
            *p     = 0xC3;
            *(++p) = 0x9C;
            break;
        case 0xDF: // ß
            *p     = 0xC3;
            *(++p) = 0x9F;
            break;
        case 0xE4: // ä
            *p     = 0xC3;
            *(++p) = 0xA4;
            break;
        case 0xF6: // ö
            *p     = 0xC3;
            *(++p) = 0xB6;
            break;
        case 0xFC: // ü
            *p     = 0xC3;
            *(++p) = 0xBC;
            break;
        case 0xF0: // greek capital Xi, used for boiler servicecode dhw+heat
            *p     = 0xCE;
            *(++p) = 0x9E;
            break;
        default:
            *p = (*c & 0x80) ? '?' : *c;
            break;
        }

        c++;
        p++;
    }

    *p = '\0'; // terminate result
    return result;
}

char * Helpers::utf8tolatin1(char * result, const char * c, const uint8_t len) {
    char * p = result;
    while (*c != '\0' && (p - result < len - 1)) {
        if ((uint8_t)*c == 0xC3) {
            if (c[1] == '\0') {
                break;
            }
            c++;
            switch ((uint8_t)*c) {
            case 0x84: // Ä
                *p = 0xC4;
                break;
            case 0x96: // Ö
                *p = 0xD6;
                break;
            case 0x9C: // Ü
                *p = 0xDC;
                break;
            case 0x9F: // ß
                *p = 0xDF;
                break;
            case 0xA4: // ä
                *p = 0xE4;
                break;
            case 0xB6: // ö
                *p = 0xF6;
                break;
            case 0xBC: // ü
                *p = 0xFC;
                break;
            default:
                *p = '?';
                break;
            }
        } else if ((uint8_t)*c > 127) {
            *p = '?';
        } else {
            *p = *c;
        }

        c++;
        p++;
    }

    *p = '\0'; // terminate result
    return result;
}

// creates string of hex values from an array of bytes
std::string Helpers::data_to_hex(const uint8_t * data, const uint8_t length) {
    if (length == 0) {
        return "<empty>";
    }

    std::vector<char> str(length * 3);
    memset(str.data(), 0, str.size());

    char   buffer[4];
    char * p = str.data();
    for (uint8_t i = 0; i < length; i++) {
        Helpers::hextoa(buffer, data[i]);
        *p++ = buffer[0];
        *p++ = buffer[1];
        *p++ = ' '; // space
    }

    *--p = '\0'; // null terminate just in case, loosing the trailing space

    return std::string(str.data());
}

// takes a hex string and convert it to an unsigned 32bit number (max 8 hex digits)
// works with only positive numbers
uint32_t Helpers::hextoint(const char * hex) {
    if (hex == nullptr) {
        return 0;
    }

    uint32_t val = 0;

    // skip leading '0x'
    if (hex[0] == '0' && hex[1] == 'x') {
        hex += 2;
    }

    while (*hex) {
        // get current character then increment
        char byte = *hex++;
        // transform hex character to the 4bit equivalent number, using the ascii table indexes
        if (byte == ' ')
            byte = *hex++; // skip spaces
        if (byte >= '0' && byte <= '9')
            byte = byte - '0';
        else if (byte >= 'a' && byte <= 'f')
            byte = byte - 'a' + 10;
        else if (byte >= 'A' && byte <= 'F')
            byte = byte - 'A' + 10;
        else
            return 0; // error
        // shift 4 to make space for new digit, and add the 4 bits of the new digit
        val = (val << 4) | (byte & 0xF);
    }

    return val;
}

// quick char to long
int Helpers::atoint(const char * value) {
    int  x = 0;
    char s = value[0];
    if (s == '-') {
        ++value;
    }

    while (*value >= '0' && *value <= '9') {
        if (x > (INT_MAX - (*value - '0')) / 10) {
            x = INT_MAX; // saturate rather than overflow
            break;
        }
        x = (x * 10) + (*value - '0');
        ++value;
    }

    if (s == '-') {
        return (-x);
    }

    return x;
}

// rounds a number to 2 decimal places
// example: round2(3.14159) -> 3.14
//  The conversion to Fahrenheit is different for absolute temperatures and relative temperatures like hysteresis.
//  fahrenheit=0 - off, no conversion
//  fahrenheit=1 - relative, 1.8t
//  fahrenheit=2 - absolute, 1.8t + 32(fahrenheit-1)
double Helpers::transformNumFloat(double value, const int8_t numeric_operator, const uint8_t fahrenheit) {
    double val;

    if (numeric_operator == 0) { // DV_NUMOP_NONE
        val = value * 100;
    } else if (numeric_operator > 0) { // DV_NUMOP_DIVxx
        val = value * 100 / numeric_operator;
    } else { // DV_NUMOP_MULxx
        val = value * -100 * numeric_operator;
    }

    if (fahrenheit) {
        val = val * 1.8 + 3200 * (fahrenheit - 1);
    }

    return (round(val)) / 100.0;
}

// abs of a signed 32-bit integer
uint32_t Helpers::abs(const int32_t i) {
    return (i < 0 ? -i : i);
}

// for booleans, use isBool true (EMS_VALUE_BOOL)
bool Helpers::hasValue(const uint8_t & value, const uint8_t isBool) {
    if (isBool == EMS_VALUE_BOOL) {
        return (value != EMS_VALUE_BOOL_NOTSET);
    }

    return (value != EMS_VALUE_UINT8_NOTSET);
}

bool Helpers::hasValue(const int8_t & value) {
    return (value != EMS_VALUE_INT8_NOTSET);
}

bool Helpers::hasValue(const char * value) {
    if ((value == nullptr) || (strlen(value) == 0)) {
        return false;
    }

    return (value[0] != '\0');
}

// for short these are typically 0x8300, 0x7D00 and sometimes 0x8000
bool Helpers::hasValue(const int16_t & value) {
    return (abs(value) < EMS_VALUE_UINT16_NOTSET);
}

bool Helpers::hasValue(const uint16_t & value) {
    return (value < EMS_VALUE_UINT16_NOTSET);
}

bool Helpers::hasValue(const uint32_t & value) {
    return (value != EMS_VALUE_UINT24_NOTSET && value != EMS_VALUE_UINT32_NOTSET);
}

// checks if we can convert a char string to an int value
bool Helpers::value2number(const char * value, int & value_i, const int min, const int max) {
    if ((value == nullptr) || (strlen(value) == 0)) {
        value_i = 0;
        return false;
    }

    // atoi("max") is 0, so fail when there are no digits. Trailing text such as ".0" from Home Assistant is ignored
    const bool hex = strlen(value) > 2 && value[0] == '0' && value[1] == 'x';
    char *     end = nullptr;
    const long v   = strtol(value, &end, hex ? 16 : 10);
    if (end == value || (hex && end == value + 2) || v < INT_MIN || v > INT_MAX) {
        value_i = 0;
        return false;
    }
    value_i = v;

    if (value_i >= min && value_i <= max) {
        return true;
    }

    return false;
}

// checks if we can convert a char string to a float value
bool Helpers::value2float(const char * value, float & value_f) {
    value_f = 0;
    if ((value == nullptr) || (strlen(value) == 0)) {
        return false;
    }

    // a number has a digit, "--" or "." is text
    const char * p = value + (value[0] == '-' || value[0] == '+');
    p += (*p == '.');
    if (*p < '0' || *p > '9') {
        return false;
    }

    value_f = strtof(value, nullptr);
    return true;
}

bool Helpers::value2temperature(const char * value, float & value_f, bool relative) {
    if (value2float(value, value_f)) {
        if (EMSESP::system_.fahrenheit()) {
            value_f = relative ? (value_f / 1.8) : (value_f - 32) / 1.8;
        }

        return true;
    }

    return false;
}

bool Helpers::value2temperature(const char * value, int & value_i, const bool relative, const int min, const int max) {
    // min and max are in °C, so check them after the conversion
    if (!value2number(value, value_i, INT_MIN, INT_MAX)) {
        return false;
    }
    if (EMSESP::system_.fahrenheit()) {
        value_i = lround(relative ? (value_i / 1.8) : (value_i - 32) / 1.8);
    }
    return value_i >= min && value_i <= max;
}

// checks if we can convert a char string to a lowercase string
bool Helpers::value2string(const char * value, std::string & value_s) {
    if ((value == nullptr) || (strlen(value) == 0)) {
        value_s = std::string{};
        return false;
    }

    value_s = toLower(value);
    return true;
}

// NVS key for a named item, like "s:name". NVS keys are max 15 characters, a longer one becomes "s#" and a hash of the name (FNV-1a)
std::string Helpers::nvs_key(const char prefix, const char * name) {
    std::string key = std::string(1, prefix) + ":" + name;
    if (key.length() > 15) {
        uint32_t hash = 2166136261u;
        for (const char * p = name; *p; p++) {
            hash = (hash ^ static_cast<uint8_t>(*p)) * 16777619u;
        }
        char buf[12];
        snprintf(buf, sizeof(buf), "%c#%08lx", prefix, static_cast<unsigned long>(hash));
        key = buf;
    }
    return key;
}

// checks to see if a string (usually a command or payload cmd) looks like a boolean
// on, off, true, false, 1, 0
// uses translated words for on/off
bool Helpers::value2bool(const char * value, bool & value_b) {
    if ((value == nullptr) || (strlen(value) == 0)) {
        return false;
    }

    std::string bool_str = toLower(value);

    if ((bool_str == std::string(Helpers::translated_word(FL_(on)))) || (bool_str == toLower(Helpers::translated_word(FL_(ON)))) || (bool_str == "on")
        || (bool_str == "1") || (bool_str == "true")) {
        value_b = true;
        return true; // is a bool
    }

    if ((bool_str == std::string(Helpers::translated_word(FL_(off)))) || (bool_str == toLower(Helpers::translated_word(FL_(OFF)))) || (bool_str == "off")
        || (bool_str == "0") || (bool_str == "false")) {
        value_b = false;
        return true; // is a bool
    }

#ifdef EMSESP_STANDALONE
    EMSESP::logger().debug("Error. value2bool: %s is not a boolean", value);
#endif

    return false; // not a bool
}

// an option given by its number, e.g. "10", or -1
static int enum_index(const char * value) {
    const size_t len = strlen(value);
    if (len == 0 || len > 3 || strspn(value, "0123456789") != len) {
        return -1;
    }
    return atoi(value);
}

// checks to see if a string is member of a vector and return the index, also allow true/false for on/off
// this for a list of lists, when using translated strings
bool Helpers::value2enum(const char * value, uint8_t & value_ui, const char * const ** strs) {
    if ((value == nullptr) || (strlen(value) == 0)) {
        return false;
    }

    std::string str   = toLower(value);
    const int   index = enum_index(value);

    for (value_ui = 0; strs[value_ui]; value_ui++) {
        std::string str1 = toLower(std::string(Helpers::translated_word(strs[value_ui])));
        std::string str2 = toLower((strs[value_ui][0])); // also check for default language
        if ((str1 != "") && ((str2 == "off" && str == "false") || (str2 == "on" && str == "true") || (str == str1) || (str == str2) || index == value_ui)) {
            return true;
        }
    }

    value_ui = 0;
    return false;
}

bool Helpers::value2enum(const char * value, uint8_t & value_ui, const char * const ** strs, const std::vector<uint8_t> & mask) {
    uint8_t v = value_ui;
    if (!value2enum(value, v, strs) || v >= mask.size()) {
        return false;
    }

    value_ui = mask[v];
    return true;
}

// finds the string (value) of a list vector (strs)
// returns true if found, and sets the value_ui to the index, else false
// also allow true/false for on/off
bool Helpers::value2enum(const char * value, uint8_t & value_ui, const char * const * strs) {
    if ((value == nullptr) || (strlen(value) == 0)) {
        return false;
    }

    std::string str   = toLower(value);
    const int   index = enum_index(value);

    std::string s_on  = Helpers::translated_word(FL_(on));
    std::string s_off = Helpers::translated_word(FL_(off));

    // stops when a nullptr is found, which is the end delimeter of a MAKE_TRANSLATION()
    // could use count_items() to avoid buffer over-run but this works
    for (value_ui = 0; strs[value_ui]; value_ui++) {
        std::string enum_str = toLower((strs[value_ui]));

        if ((enum_str != "")
            && ((enum_str == "off" && (str == s_off || str == "false")) || (enum_str == "on" && (str == s_on || str == "true")) || (str == enum_str)
                || index == value_ui)) {
            return true;
        }
    }

    return false;
}

bool Helpers::value2enum(const char * value, uint8_t & value_ui, const char * const * strs, const std::vector<uint8_t> & mask) {
    uint8_t v = value_ui;
    if (!value2enum(value, v, strs) || v >= mask.size()) {
        return false;
    }

    value_ui = mask[v];
    return true;
}

// https://stackoverflow.com/questions/313970/how-to-convert-stdstring-to-lower-case
std::string Helpers::toLower(std::string const & s) {
    std::string lc = s;
    std::transform(lc.begin(), lc.end(), lc.begin(), [](unsigned char c) { return std::tolower(c); });
    return lc;
}

std::string Helpers::toLower(const char * s) {
    return toLower(std::string(s));
}

std::string Helpers::toUpper(std::string const & s) {
    std::string lc = s;
    std::transform(lc.begin(), lc.end(), lc.begin(), [](unsigned char c) { return std::toupper(c); });
    return lc;
}

// capitalizes the first character of a UTF-8 string, in place, without changing its length.
// ASCII, Latin-1 supplement (C3) and Latin extended-A (C4/C5) used by the translated entity names.
// Bytes are compared unsigned. The old code subtracted 0x20 in a range check and again in the
// switch on the original byte, so é (C3 A9) became the illegal C3 69 instead of É (C3 89).
void Helpers::CharToUpperUTF8(char * c) {
    if (c == nullptr || *c == '\0') {
        return;
    }

    const auto b0 = static_cast<unsigned char>(c[0]);

    // ASCII, and a truncated sequence. toupper() is only defined for unsigned char.
    if (b0 < 0xC2 || c[1] == '\0') {
        c[0] = static_cast<char>(std::toupper(b0));
        return;
    }

    const auto b1 = static_cast<unsigned char>(c[1]);

    switch (b0) {
    case 0xC3:
        // à..þ (C3 A0..BE) -> À..Þ, except ÷ (C3 B7) which is not a letter.
        // One subtraction only: C3 A9 (é) -> C3 89 (É). A second pass yields C3 69.
        if (b1 >= 0xA0 && b1 <= 0xBE && b1 != 0xB7) {
            c[1] = static_cast<char>(b1 - 0x20);
        } else if (b1 == 0xBF) {
            // ÿ (U+00FF) -> Ÿ (U+0178). Same length, different lead byte.
            c[0] = static_cast<char>(0xC5);
            c[1] = static_cast<char>(0xB8);
        }
        break;
    case 0xC4: // lowercase forms only; the uppercase partner is one less
        switch (b1) {
        case 0x85: // ą -> Ą
        case 0x87: // ć -> Ć
        case 0x8D: // č -> Č
        case 0x8F: // ď -> Ď
        case 0x99: // ę -> Ę
        case 0x9B: // ě -> Ě
        case 0x9F: // ğ -> Ğ
        case 0xAF: // ĭ -> Ĭ
        case 0xB1: // ı -> İ (Turkish uppercase of ı is ASCII "I"; kept 2 bytes)
        case 0xB3: // ĳ -> Ĳ
            c[1] = static_cast<char>(b1 - 1);
            break;
        default:
            break;
        }
        break;
    case 0xC5: // lowercase forms only. Ł/Ń/Ś are 0x81/0x83/0x9A and must be left as-is
        switch (b1) {
        case 0x82: // ł -> Ł
        case 0x84: // ń -> Ń
        case 0x88: // ň -> Ň
        case 0x95: // ŕ -> Ŕ
        case 0x99: // ř -> Ř
        case 0x9B: // ś -> Ś
        case 0x9F: // ş -> Ş
        case 0xA1: // š -> Š
        case 0xA5: // ť -> Ť
        case 0xAF: // ů -> Ů
        case 0xBA: // ź -> Ź
        case 0xBC: // ż -> Ż
        case 0xBE: // ž -> Ž
            c[1] = static_cast<char>(b1 - 1);
            break;
        default:
            break;
        }
        break;
    default:
        // 3-byte sequences (CJK, …): leave the lead byte alone. toupper() on it can break the sequence.
        break;
    }
}

// replace char in char string
void Helpers::replace_char(char * str, char find, char replace) {
    if (str == nullptr) {
        return;
    }

    int i = 0;

    while (str[i] != '\0') {
        // Replace the matched character...
        if (str[i] == find)
            str[i] = replace;

        i++;
    }
}

// count number of items in a list
// the end of a list has a nullptr
uint8_t Helpers::count_items(const char * const * list) {
    uint8_t list_size = 0;
    if (list != nullptr) {
        while (list[list_size]) {
            list_size++;
        }
    }

    return list_size;
}

// count number of items in a list of lists
// the end of a list has a nullptr
uint8_t Helpers::count_items(const char * const ** list) {
    uint8_t list_size = 0;
    if (list != nullptr) {
        while (list[list_size]) {
            list_size++;
        }
    }

    return list_size;
}

// returns char pointer to translated description or fullname
// if force_en is true always take the EN non-translated word
const char * Helpers::translated_word(const char * const * strings, const bool force_en) {
    uint8_t language_index = EMSESP::system_.language_index();
    uint8_t index          = 0; // default en

    if (!strings) {
        return ""; // no translations
    }

    // see how many translations we have for this entity. if there is no translation for this, revert to EN
    if (!force_en && (Helpers::count_items(strings) >= language_index + 1 && strlen(strings[language_index]))) {
        index = language_index;
    }

    return strings[index];
}

// "hh:mm" (00:00 to 23:59) or plain minutes, returns TIME_INVALID if malformed
uint16_t Helpers::string2minutes(const std::string & str) {
    uint32_t hours  = 0;
    uint32_t tmp    = 0;
    bool     colon  = false;
    bool     digits = false;

    for (const char c : str) {
        if (c >= '0' && c <= '9') {
            tmp    = tmp * 10 + c - '0';
            digits = true;
            if (tmp >= TIME_INVALID) {
                return TIME_INVALID;
            }
        } else if (c == ':' && !colon && digits) {
            hours  = tmp;
            tmp    = 0;
            colon  = true;
            digits = false;
        } else {
            return TIME_INVALID;
        }
    }

    if (!digits) {
        return TIME_INVALID;
    }
    if (!colon) {
        return tmp; // without : it's only minutes
    }
    if (hours > 23 || tmp > 59) {
        return TIME_INVALID;
    }
    return hours * 60 + tmp;
}

float Helpers::numericoperator2scalefactor(int8_t numeric_operator) {
    if (numeric_operator == 0)
        return 1.0f;
    else if (numeric_operator > 0)
        return 1.0f / numeric_operator;
    else
        return -numeric_operator;
}

int16_t Helpers::calc_dew(int16_t temp, uint8_t humi) {
    // log(0) is -inf, above 100% the formula has no meaning
    if (humi == 0 || humi > 100 || temp == EMS_VALUE_INT16_NOTSET) {
        return EMS_VALUE_INT16_NOTSET;
    }

    const float k2 = 17.62;
    const float k3 = 243.12;
    const float t  = (float)temp / 10;
    const float h  = (float)humi / 100;
    int16_t     dt = (10 * k3 * (((k2 * t) / (k3 + t)) + log(h)) / (((k2 * k3) / (k3 + t)) - log(h)));
    return dt;
}

// the thermostat's own zone, if it has one that parses. setenv("TZ") isn't used, it would change the zone for all tasks
static bool thermostat_zone(TzRule & zone) {
    static std::atomic<bool> warned{false};
    bool                     own = false;
    std::string              unsupported;
    EMSESP::esp32React.getNTPSettingsService()->read([&](const NTPSettings & settings) {
        if (settings.thermostat_sync == 2) {
            own = zone.parse(settings.tzFormatT.c_str());
            if (!own) {
                unsupported = settings.tzFormatT.c_str();
            }
        }
    });
    if (!unsupported.empty() && !warned.exchange(true)) {
        EMSESP::logger().warning("Thermostat time zone %s isn't supported, using the gateway's", unsupported.c_str());
    }
    return own;
}

void Helpers::thermostat_localtime(time_t t, struct tm & out) {
    TzRule zone;
    if (thermostat_zone(zone)) {
        zone.localtime(t, out);
    } else {
        localtime_r(&t, &out);
    }
}

time_t Helpers::thermostat_mktime(struct tm & local) {
    TzRule zone;
    if (thermostat_zone(zone)) {
        const time_t t = zone.mktime(local);
        zone.localtime(t, local);
        return t;
    }
    local.tm_isdst = -1;
    return mktime(&local);
}

bool Helpers::digits(const char * s, size_t pos, size_t count, int & out) {
    out = 0;
    for (size_t i = pos; i < pos + count; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        out = out * 10 + (s[i] - '0');
    }
    return true;
}

// date and time for the clock of a thermostat or controller: year from 2000, month, hour, day, minute, second,
// day of the week from Monday (dw 0..6), summer time (dst 0/1) + 2.
// "dd.mm.yyyy hh:mm[:ss]" works out the day of the week and summer time in the thermostat's zone. id 0 ignores summer time with "ntp"
bool Helpers::ems_datetime(const char * value, const int8_t id, uint8_t (&data)[8]) {
    std::string dt;
    if (!value2string(value, dt)) {
        return false;
    }

    struct tm    tm  = {};
    const size_t len = dt.length();
    if (dt == "ntp") {
        thermostat_localtime(time(nullptr), tm);
        if (tm.tm_year < 110) { // no valid time
            return false;
        }
        if (!EMSESP::system_.ntp_connected()) {
            EMSESP::logger().warning("Set date: no valid NTP data, setting from ESP Clock");
        }
        tm.tm_isdst = id == 0 ? 0 : tm.tm_isdst;
    } else if (len == 16 || len == 19 || len == 21 || len == 23) {
        const char * s = dt.c_str();
        int          day, month, year, hour, min, sec = 0, dw = 0, dst = 0;
        if (!digits(s, 0, 2, day) || !digits(s, 3, 2, month) || !digits(s, 6, 4, year) || !digits(s, 11, 2, hour) || !digits(s, 14, 2, min)
            || (len > 16 && !digits(s, 17, 2, sec)) || (len > 19 && !digits(s, 20, 1, dw)) || (len == 23 && !digits(s, 22, 1, dst)) || year < 2000
            || year > 2255 || month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || min > 59 || sec > 59 || dw > 6 || dst > 1) {
            EMSESP::logger().warning("Set date: invalid date/time %s", s);
            return false;
        }
        tm.tm_year = year - 1900;
        tm.tm_mon  = month - 1;
        tm.tm_mday = day;
        tm.tm_hour = hour;
        tm.tm_min  = min;
        tm.tm_sec  = sec;
        if (len > 19) {
            data[6] = dw;
            data[7] = dst + 2;
        } else {
            thermostat_mktime(tm); // day of the week and summer time
        }
    } else {
        EMSESP::logger().warning("Set date: invalid data, wrong length");
        return false;
    }

    data[0] = tm.tm_year - 100; // Bosch counts from 2000
    data[1] = tm.tm_mon + 1;
    data[2] = tm.tm_hour;
    data[3] = tm.tm_mday;
    data[4] = tm.tm_min;
    data[5] = tm.tm_sec;
    if (len <= 19) {
        data[6] = (tm.tm_wday + 6) % 7; // Bosch counts from Mo, time from Su
        data[7] = tm.tm_isdst + 2;      // summer time and the flag for an external clock
    }
    return true;
}

} // namespace emsesp
