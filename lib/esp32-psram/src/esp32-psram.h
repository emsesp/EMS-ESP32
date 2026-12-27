#pragma once

#ifdef ESP32
/**
 * @file ESP32-PSRAM.h
 * @brief Main include file for the ESP32-PSRAM library
 * 
 * This header includes the allocator, the only part EMS-ESP keeps, and
 * provides a using namespace directive for easier access to library features.
 */

#include "esp32-psram/AllocatorPSRAM.h"

#define stringPSRAM std::basic_string<char, std::char_traits<char>, AllocatorPSRAM<char>>

#ifndef ESP32_PSRAM_NO_NAMESPACE
using namespace esp32_psram;
#endif

#else
#error "This library is only compatible with ESP32 platforms."
#endif  // ESP32

