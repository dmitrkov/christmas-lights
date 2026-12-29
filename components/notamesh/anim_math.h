// Shared integer math of our own animations (night light, star, New Year): the ESP32-C3 has no FPU.
#pragma once

#include <cstdint>

#include "fl_fastled.h"

namespace notamesh {

// A share in 16 bits: pct(40) = 40 %.
constexpr uint16_t pct(uint32_t p) { return p * 65535 / 100; }

inline uint16_t square(uint16_t x) { return nmfl::scale16(x, x); }

inline uint32_t hash(uint32_t x) {
  x = (x ^ (x >> 16)) * 0x45D9F3Bu;
  x = (x ^ (x >> 16)) * 0x45D9F3Bu;
  return x ^ (x >> 16);
}

// A flash: 0 until start, a linear rise, then a fade. The units are ms or shares of a turn.
inline uint16_t pulse(uint32_t at, uint32_t start, uint32_t rise, uint32_t fade) {
  if (at < start) return 0;
  at -= start;
  if (at < rise) return at * 65535 / rise;
  const uint32_t faded = (at - rise) * 65535 / fade;
  return faded >= 65535 ? 0 : square(65535 - faded);
}

}  // namespace notamesh
