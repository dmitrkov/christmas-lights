// Fast sine, exponent and power for the pictures of the gallery. The ESP32-C3 has no FPU, and sinf, expf and powf of the library
// use double inside: one pixel took half a millisecond. Here are a table and short polynomials in float only; the error is up to
// 0.0002, which an 8-bit color does not show.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace notamesh {
namespace gallery {

// Sine of an angle in radians: a table of 512 steps and a line between them.
inline float fsin(float radians) {
  constexpr int kSteps = 512;
  static const std::array<float, kSteps + 1> table = [] {
    std::array<float, kSteps + 1> t{};
    for (int i = 0; i <= kSteps; i++) t[i] = std::sin(6.28318530718f * i / kSteps);
    return t;
  }();
  const float turn = radians * (kSteps / 6.28318530718f);
  const float whole = std::floor(turn);
  const float a = table[static_cast<int32_t>(whole) & (kSteps - 1)], b = table[(static_cast<int32_t>(whole) & (kSteps - 1)) + 1];
  return a + (b - a) * (turn - whole);
}
inline float fcos(float radians) { return fsin(radians + 1.57079632679f); }

// 2^v: the whole part goes to the exponent, the rest is a polynomial.
inline float fexp2(float v) {
  if (v < -60) return 0;
  const float whole = std::floor(v), part = v - whole;
  const float m = 1 + part * (0.6931472f + part * (0.2402265f + part * (0.0555041f + part * (0.0096181f + part * 0.0013333f))));
  uint32_t bits;
  std::memcpy(&bits, &m, sizeof(bits));
  bits += static_cast<uint32_t>(static_cast<int32_t>(whole)) << 23;
  float out;
  std::memcpy(&out, &bits, sizeof(out));
  return out;
}
inline float fexp(float v) { return fexp2(v * 1.44269504f); }

// log2 for v > 0: the exponent plus a series for the mantissa near one.
inline float flog2(float v) {
  uint32_t bits;
  std::memcpy(&bits, &v, sizeof(bits));
  int32_t power = static_cast<int32_t>(bits >> 23) - 127;
  bits = (bits & 0x007FFFFF) | 0x3F800000;
  float m;
  std::memcpy(&m, &bits, sizeof(m));
  if (m > 1.41421356f) {
    m *= 0.5f;
    power++;
  }
  const float s = (m - 1) / (m + 1), s2 = s * s;
  return power + s * (2.88539008f + s2 * (0.96179669f + s2 * (0.57707802f + s2 * 0.41219859f)));
}
// v^p for v >= 0
inline float fpow(float v, float p) { return v <= 0 ? 0 : fexp2(p * flog2(v)); }

inline float fhypot(float a, float b) { return std::sqrt(a * a + b * b); }

}  // namespace gallery
}  // namespace notamesh
