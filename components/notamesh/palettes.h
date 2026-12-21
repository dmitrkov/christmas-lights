// The 25 gradient palettes of notamesh 4.3 (my_Flag replaced with the flag of Ukraine, D4) and their HA names.
#pragma once

#include <cstdint>

#include "fl_fastled.h"

namespace notamesh {

constexpr uint8_t kPaletteCount = 25;

extern const nmfl::TProgmemRGBGradientPalettePtr kGradientPalettes[kPaletteCount];

// "NN Name"; an empty string for an index out of range.
const char *palette_name(uint8_t index);

}  // namespace notamesh
