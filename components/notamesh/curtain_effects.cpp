#include "curtain_effects.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

namespace {

constexpr int kDark = -1;
constexpr uint32_t kN = kCurtainSize;
constexpr uint32_t kFill = kN * (kN + 1) / 2;  // steps until the pile fills the grid

// Pile: a dot runs from 0 to the pile at the end, and the pile grows. When all is full, one more dot runs to the end and wipes
// the pile, then there is a dark frame. at is the place on the way of the dot.
int stacked(uint32_t step, uint32_t at) {
  uint32_t left = step % (kFill + kN + 1);
  const uint32_t from_end = kN - 1 - at;
  if (left >= kFill) {
    const uint32_t dot = left - kFill;
    return at < dot ? kDark : at == dot ? kN : from_end;
  }
  uint32_t height = 0;
  while (left >= kN - height) left -= kN - height++;
  return from_end < height ? from_end : at == left ? height : kDark;
}

// The number of the color (it goes around) or kDark.
int color_at(CurtainEffect effect, uint32_t step, uint8_t count, uint32_t column, uint32_t row) {
  // The motion repeats at least every 6 * count steps. The reserve of 24 * count keeps the number positive when a row is
  // subtracted.
  const uint32_t t = step % (6 * count) + 24 * count;
  const uint32_t fill = step % (kN + 1);
  switch (effect) {
    case CurtainEffect::kEffect01: return t % 2 ? kDark : t / 2;
    case CurtainEffect::kEffect02: return t + column - row;
    case CurtainEffect::kEffect03: return (t + column - row) % 3 ? kDark : (t + column - row) / 3;
    case CurtainEffect::kEffect04: return (t + row) % 2 ? kDark : 32 * count - (t + row) / 2;
    case CurtainEffect::kEffect05: return t + column + row;
    case CurtainEffect::kEffect06: return fill < kN && kN - 1 - row <= fill ? kN - 1 - row : kDark;
    case CurtainEffect::kEffect07: return t + row;
    case CurtainEffect::kEffect08: return t - row + (row % 2 ? kN - 1 - column : column);
    case CurtainEffect::kEffect10: return stacked(step, row);
    case CurtainEffect::kEffect11: return stacked(step, column);
    case CurtainEffect::kEffect12: return t + column;
  }
  return kDark;
}

}  // namespace

void curtain_frame(CurtainEffect effect, uint32_t step, const CRGB *colors, uint8_t count, CRGB *leds) {
  for (uint32_t column = 0; column < kN; column++)
    for (uint32_t row = 0; row < kN; row++) {
      const int color = color_at(effect, step, count, column, row);
      leds[column * kN + row] = color == kDark ? CRGB(0) : colors[color % count];
    }
}

uint32_t curtain_frame_ms(uint8_t speed) { return std::max(1, (100 - std::min<int>(speed, 100)) / 3) * 20; }

}  // namespace notamesh
