// Overlays from addings.h of notamesh 4.3: glitter, background, candles, the spark at the transition boundary.
#pragma once

#include <cstdint>

#include "effects.h"

namespace notamesh {

constexpr uint8_t kCandleSpacing = 20;  // CANDLE_KOL

// addglitter(10): with probability 10/256, one random pixel += white.
void add_glitter(State &s);

// addbackground(): dark pixels (all channels < 5) get +1 in the background color channel.
// color: 0 off, 1 blue, 2 green, 3 red (BACKGR_ON).
void add_background(State &s, uint8_t color);

// addcandle(): every kCandleSpacing-th pixel from pol_candle flickers with the candle palette.
void add_candle(State &s);

// sparkler(n): a black band before the s.step_mode boundary and a spark. n: 1 sparkler, 2 bright light,
// 3 meteor, anything else no spark.
void sparkler(State &s, uint8_t n);

}  // namespace notamesh
