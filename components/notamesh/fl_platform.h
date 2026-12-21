// Platform layer for the vendored FastLED 3.2.1 math in place of FastLED.h / led_sysdefs.h.
// No Arduino and no strip drivers: only the macros that lib8tion, colorutils, hsv2rgb and noise need.
// Time for beatsin*/EVERY_N_* comes from fl_set_millis(): the engine sets it before each iteration,
// so the behavior on the PC (tests) and on the device is the same.
#pragma once

#include <stdint.h>
#include <string.h>

#define FASTLED_VERSION 3002001
#define FASTLED_INTERNAL

// fastled_config.h 3.2.1
#define FASTLED_SCALE8_FIXED 1
#define FASTLED_BLEND_FIXED 1
#define FASTLED_NOISE_FIXED 1

// This file replaces led_sysdefs.h; lib8tion.h checks that it is included first.
#define __INC_LED_SYSDEFS_H

// newlib RISC-V/Xtensa: int32_t is long, so q<>*int (fl_lib8tion.h) needs the int overload, as on ARM.
#if defined(__riscv) || defined(__XTENSA__)
#define NOTAMESH_Q_INT_OPERATOR
#endif

// GET_MILLIS → get_millisecond_timer() (lib8tion.h)
#define USE_GET_MILLISECOND_TIMER

// All of FastLED lives in namespace nmfl to avoid conflicts with ESPHome.
#define FASTLED_NAMESPACE nmfl
#define FASTLED_NAMESPACE_BEGIN namespace nmfl {
#define FASTLED_NAMESPACE_END }
#define FASTLED_USING_NAMESPACE using namespace nmfl;

namespace nmfl {
void fl_set_millis(uint32_t now_ms);
uint32_t get_millisecond_timer();
}  // namespace nmfl
