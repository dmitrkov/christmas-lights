// Simple effects of an iDeal Led curtain: 11 modes of the original controller, recreated from a recording of its data signal.
// Pure functions of the step; pace and settings are in curtain.h.
//
// Grid 20 x 20: string by string from left to right, top to bottom in a string, all in the same direction. Recorded with seven
// colors. For other numbers we assume that the colors simply go around.
#pragma once

#include <cstdint>

#include "fl_fastled.h"

namespace notamesh {

constexpr uint8_t kCurtainSize = 20;  // both strings and LEDs in a string
constexpr uint16_t kCurtainLeds = kCurtainSize * kCurtainSize;

// The numbers are also in CURTAIN_EFFECTS (__init__.py). The phone app has no effect 09.
enum class CurtainEffect : uint8_t {
  kEffect01 = 0,  // flashes, colors in turn
  kEffect02,      // diagonals, left and down
  kEffect03,      // diagonals with two dark ones between
  kEffect04,      // rows with a dark one between, up
  kEffect05,      // diagonals, left and up
  kEffect06,      // filling from the bottom
  kEffect07,      // rows, up
  kEffect08,      // rows towards each other
  kEffect10,      // rows pile up
  kEffect11,      // strings pile up
  kEffect12,      // strings, left
};
constexpr uint8_t kCurtainNativeCount = 11;

// A frame: step is the frame number since the effect was selected, count is at least 1, leds has kCurtainLeds.
void curtain_frame(CurtainEffect effect, uint32_t step, const nmfl::CRGB *colors, uint8_t count, nmfl::CRGB *leds);

// Frame time for a speed of 0..100.
uint32_t curtain_frame_ms(uint8_t speed);

}  // namespace notamesh
