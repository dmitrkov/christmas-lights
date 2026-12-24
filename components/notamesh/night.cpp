// Each effect is a pure function (time, pixel) -> level and warmth, so a crossfade is a mix of two effects.
// Integers only: the ESP32-C3 has no FPU.
#include "night.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

namespace {

constexpr uint8_t kAllEffects = (1 << kNightEffectCount) - 1;
constexpr uint32_t kMaxFrameGapMs = 100;  // a longer loop delay slows the effect down instead of making it jump

const char *const kNames[kNightEffectCount] = {
    "Night light: Embers", "Night light: Breath", "Night light: Warm waves", "Night light: Fireflies",
    "Night light: Sunset",
};

struct Glow {
  uint16_t level;   // 0..65535: share of the night light brightness
  uint16_t warmth;  // 0: dark orange (255, 50, 0), 65535: warm white (255, 150, 40)
};

uint16_t lerp(uint16_t lo, uint16_t hi, uint16_t f) { return lo + ((static_cast<uint32_t>(hi - lo) * f) >> 16); }

// A share in 16 bits: pct(40) = 40 %.
constexpr uint16_t pct(uint32_t p) { return p * 65535 / 100; }

// Phase of an oscillation with the period period_ms: a full turn is 65536.
uint16_t phase(uint64_t t, uint32_t period_ms) { return ((t % period_ms) << 16) / period_ms; }

// Sine 0..65535.
uint16_t wave(uint16_t theta) { return static_cast<uint16_t>(sin16(theta) + 32768); }

// Noise 0..65535; inoise16 values gather around the middle, so the middle half is stretched to the full range.
uint16_t noise(uint32_t x, uint32_t y) {
  int32_t n = (static_cast<int32_t>(inoise16(x, y)) - 16384) * 2;
  return std::min<int32_t>(std::max<int32_t>(n, 0), 65535);
}

uint32_t hash(uint32_t x) {
  x = (x ^ (x >> 16)) * 0x45D9F3Bu;
  x = (x ^ (x >> 16)) * 0x45D9F3Bu;
  return x ^ (x >> 16);
}

Glow embers(uint64_t t, uint16_t i) {
  const uint32_t y = static_cast<uint32_t>(t * 11);  // a noise cell takes about 6 s
  return {lerp(pct(25), 65535, noise(i * 16384u, y)), lerp(0, pct(60), noise(i * 9000u + 0x700000u, y / 2))};
}

Glow breath(uint64_t t) { return {lerp(pct(40), 65535, wave(phase(t, 12000))), pct(55)}; }

Glow waves(uint64_t t, uint16_t i) {
  const uint16_t a = wave(i * 1310u - phase(t, 20000));  // a wave of 50 pixels
  const uint16_t b = wave(i * 885u + phase(t, 31000));   // 74 pixels, in the opposite direction
  return {lerp(pct(25), 65535, (static_cast<uint32_t>(a) + b) / 2), lerp(pct(20), pct(75), b)};
}

Glow fireflies(uint64_t t, uint16_t i) {
  constexpr uint16_t kBase = pct(12);
  const uint32_t h = hash(i + 1);
  const uint32_t period = 9000 + h % 11000;  // longer than the longest glow: at the cycle border the pixel is dim
  const uint64_t local = t + (h >> 8) % period;
  const uint32_t cycle = hash(static_cast<uint32_t>(local / period) * 7919u + h);
  const uint32_t glow_ms = 4000 + (cycle >> 8) % 4000;
  const uint32_t at = local % period;
  if (cycle % 3 != 0 || at >= glow_ms) return {kBase, pct(30)};
  const uint16_t f = wave((at << 16) / glow_ms - 16384);  // 0 -> 1 -> 0 without corners
  return {lerp(kBase, 65535, f), lerp(pct(30), pct(90), f)};
}

Glow sunset(uint64_t t, uint16_t i, uint16_t n) {
  const uint16_t pos = (static_cast<uint32_t>(i) << 16) / n;  // one gradient over the whole garland
  return {lerp(pct(60), 65535, wave(pos * 2 + phase(t, 37000))), lerp(0, pct(80), wave(pos - phase(t, 60000)))};
}

Glow glow(uint8_t effect, uint64_t t, uint16_t i, uint16_t n) {
  switch (effect) {
    case 0: return embers(t, i);
    case 1: return breath(t);
    case 2: return waves(t, i);
    case 3: return fireflies(t, i);
    default: return sunset(t, i, n);
  }
}

struct Rgb32 {
  uint32_t c[3];  // color 0..255 x level 0..65535
};

Rgb32 color(const Glow &g) {
  return {{255u * g.level, static_cast<uint32_t>(lerp(50, 150, g.warmth)) * g.level,
           static_cast<uint32_t>(lerp(0, 40, g.warmth)) * g.level}};
}

uint32_t scale(uint32_t v, uint16_t f) { return (static_cast<uint64_t>(v) * f) >> 16; }

}  // namespace

const char *night_effect_name(uint8_t effect) { return effect < kNightEffectCount ? kNames[effect] : ""; }

void NightLight::start(uint16_t max_leds, uint16_t seed, uint32_t now_ms) {
  leds_.assign(max_leds, CRGB::Black);
  time_ms_ = seed * 1000u;  // a different pattern every evening
  last_frame_ms_ = now_ms;
  fade_in_ms_ = 0;
  switch_to(next_enabled(kNightEffectCount - 1));
  crossfade_ms_ = kNightCrossfadeMs;  // a fade in instead of a crossfade
}

void NightLight::set_enabled(uint8_t mask) {
  mask &= kAllEffects;
  enabled_ = mask != 0 ? mask : kAllEffects;
}

void NightLight::set_brightness_pct(uint8_t pct) { brightness_pct_ = std::min<uint8_t>(std::max<uint8_t>(pct, 1), 30); }

uint8_t NightLight::next_enabled(uint8_t from) const {
  uint8_t e = from;
  do {
    e = (e + 1) % kNightEffectCount;
  } while (!enabled(e));
  return e;
}

void NightLight::switch_to(uint8_t effect) {
  previous_ = effect_;
  effect_ = effect;
  shown_ms_ = 0;
  crossfade_ms_ = 0;
  if (on_effect_change_) on_effect_change_(effect_);
}

bool NightLight::tick(uint32_t now_ms) {
  uint32_t delta = now_ms - last_frame_ms_;
  if (delta < kNightFrameMs) return false;
  last_frame_ms_ = now_ms;
  delta = std::min(delta, kMaxFrameGapMs);
  time_ms_ += delta;
  shown_ms_ += delta;
  fade_in_ms_ = std::min(fade_in_ms_ + delta, kNightFadeInMs);
  crossfade_ms_ = std::min(crossfade_ms_ + delta, kNightCrossfadeMs);

  // A change of the effect set during a crossfade waits for its end: otherwise the light would jump.
  if (crossfade_ms_ == kNightCrossfadeMs && (!enabled(effect_) || shown_ms_ >= kNightEffectTimeMs)) {
    const uint8_t next = next_enabled(effect_);
    if (next != effect_)
      switch_to(next);
    else
      shown_ms_ = 0;
  }
  render();
  return true;
}

void NightLight::render() {
  const uint16_t n = std::min<uint16_t>(num_leds_, leds_.size());
  const uint16_t gain = static_cast<uint32_t>(pct(brightness_pct_)) * fade_in_ms_ / kNightFadeInMs;
  const bool crossfade = crossfade_ms_ < kNightCrossfadeMs;
  const uint16_t mix = (crossfade_ms_ * 65535ull) / kNightCrossfadeMs;
  for (uint16_t i = 0; i < n; i++) {
    Rgb32 v = color(glow(effect_, time_ms_, i, n));
    if (crossfade) {
      const Rgb32 old = color(glow(previous_, time_ms_, i, n));
      for (uint8_t k = 0; k < 3; k++) v.c[k] = scale(v.c[k], mix) + scale(old.c[k], 65535 - mix);
    }
    // A constant rounding threshold, different for each pixel: neighbors move to the next level at different times, so
    // the steps are not visible.
    const uint16_t threshold = i * 40503u;
    CRGB &p = leds_[i];
    for (uint8_t k = 0; k < 3; k++) p[k] = (scale(v.c[k], gain) + threshold) >> 16;
    // At levels 1..3, rounding up makes a pixel greenish or gray; keep the tone warm.
    p.g = std::min<uint8_t>(p.g, p.r * 2 / 3);
    p.b = std::min<uint8_t>(p.b, p.r / 4);
  }
  std::fill(leds_.begin() + n, leds_.end(), CRGB::Black);
}

}  // namespace notamesh
