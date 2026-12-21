// Shim for the reference run: the notamesh 4.3 files include "FastLED.h"; here it is the vendored FastLED 3.2.1
// math from components/notamesh plus a few Arduino functions that the effects use.
#pragma once

#include <cstdint>

#include "fl_fastled.h"

using namespace nmfl;

#define PROGMEM
#define pgm_read_byte(addr) (*(const uint8_t *)(addr))

inline uint32_t millis() { return nmfl::get_millisecond_timer(); }
