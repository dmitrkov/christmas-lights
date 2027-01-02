#include "strip_effects.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

namespace {

constexpr uint8_t kBlock = 14;     // segment with a tail
constexpr uint8_t kTail = 9;       // lit pixels of a segment with a tail
constexpr uint8_t kSoft = 23;      // soft segment: 17 pixels brighten and dim, 6 are background
constexpr uint8_t kGradient = 8;   // from color to color
constexpr uint8_t kDotGap = 3;     // between the dots of Effect 04
constexpr uint8_t kBreathRise = 85;   // steps from dark to full brightness: 3 of 255 each
constexpr uint8_t kBreathCycle = 220;  // Style 09: brightens, dims, a dark pause
constexpr uint8_t kMaxDarkPct = 42;    // Effect 01: from 0 to this many dark pixels in a frame
constexpr uint32_t kStackSpeedup = 30;  // Effect 06 and Style 03: so many times faster than the controller
constexpr uint32_t kStackFrameMs = 20;

const CRGB kBlack(0);

// A uniform 32-bit number from two: how many pixels of a frame are dark, and which ones.
uint32_t hash(uint32_t a, uint32_t b) {
  uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
  h = (h ^ h >> 15) * 0x2C1B3C6Du;
  h = (h ^ h >> 12) * 0x297A2D39u;
  return h ^ h >> 15;
}

CRGB scaled(const CRGB &c, uint8_t level) { return CRGB(c.r * level / 255, c.g * level / 255, c.b * level / 255); }

// Nine equal levels; the remainder is dropped, so even the brightest one is slightly darker than the color itself, as in the
// controller.
CRGB ninths(const CRGB &c, uint8_t steps) { return CRGB(c.r / 9 * steps, c.g / 9 * steps, c.b / 9 * steps); }

uint8_t toward(uint8_t a, uint8_t b, uint8_t step) { return a + (b - a) / kGradient * step; }

// Segment with a tail: bright at the start, then it fades.
CRGB tail(const CRGB &c, const CRGB &background, uint8_t at) { return at < kTail ? ninths(c, kTail - at) : background; }

// Soft segment: 0, 1…8, 8…1, then the background.
CRGB soft(const CRGB &c, const CRGB &background, uint8_t at) {
  return at > 16 ? background : ninths(c, at <= 8 ? at : 17 - at);
}

// Effect 06 and Style 03: a dot runs from the end to the stack at the start, and the stack grows. A full round of one color
// takes n + (n − 1) + … + 1 steps.
struct Stack {
  uint8_t color;
  uint16_t height;
  uint16_t dot;
};
Stack stack_at(uint32_t step, uint16_t n, uint8_t colors) {
  const uint32_t round = static_cast<uint32_t>(n) * (n + 1) / 2;
  uint32_t left = step % round;
  uint16_t height = 0;
  while (left >= static_cast<uint32_t>(n - height)) left -= n - height++;
  return {static_cast<uint8_t>(step / round % colors), height, static_cast<uint16_t>(n - 1 - left)};
}

// Effect 05 and Style 08: a bar as long as half of the strip comes in from the end; then the whole strip is dark.
CRGB bar(uint32_t step, uint16_t pixel, uint16_t n, const CRGB *colors, uint8_t count, const CRGB &background) {
  const uint32_t from_end = n - 1 - pixel;
  const uint16_t length = std::max(1, n / 2);
  if (step < from_end) return background;
  const uint32_t at = step - from_end;
  const uint32_t period = n + length;
  return at % period < length ? colors[at / period % count] : background;
}

// Effect 03, half of the strip per phase: the new color comes from the edges, the previous one from the middle, the dark from
// the middle. In reverse the edges and the middle change places.
CRGB edges_and_middle(uint32_t step, uint16_t pixel, const StripScene &s) {
  const uint16_t half = (s.num_leds + 1) / 2;
  const uint16_t edge = std::min<uint16_t>(pixel, s.num_leds - 1 - pixel);
  const uint16_t middle = half - 1 - edge;
  const uint32_t phase = step / (half + 1);
  const uint16_t width = step % (half + 1);
  const CRGB &old_color = s.colors[phase / 3 % s.count];
  const CRGB &new_color = s.colors[(phase / 3 + 1) % s.count];
  const bool from_edge = (s.reverse ? middle : edge) < width;
  const bool from_middle = (s.reverse ? edge : middle) < width;
  switch (phase % 3) {
    case 0: return from_edge ? new_color : kBlack;
    case 1: return from_middle ? old_color : new_color;
    default: return from_middle ? kBlack : old_color;
  }
}

// Breathing: brightens at 1..85, dims until 170, then dark.
uint8_t breath(uint32_t at) { return at <= kBreathRise ? 3 * at : at < 2 * kBreathRise ? 3 * (2 * kBreathRise - at) : 0; }

}  // namespace

void strip_frame(StripEffect effect, uint32_t step, const StripScene &s, CRGB *leds) {
  const uint16_t n = s.num_leds;
  const CRGB &first = s.colors[0];
  const CRGB &second = s.count > 1 ? s.colors[1] : kBlack;
  const Stack stack = effect == StripEffect::kEffect06 ? stack_at(step, n, s.count)
                      : effect == StripEffect::kStyle03 ? stack_at(step, n, 1)
                                                        : Stack{};
  const uint32_t dark_pct = hash(s.seed, step) % (kMaxDarkPct + 1);
  const uint16_t share = std::max(1, n / s.count);  // Effect 01 and 10: all colors once per strip, the remainder is the first

  // The pile or a dot with a trail: it passes trail pixels in one frame, and all of them are lit.
  const auto stacked = [&](uint16_t i) { return i < stack.height || (i >= stack.dot && i < stack.dot + s.trail); };

  const auto pixel = [&](uint16_t i) -> CRGB {
    const uint64_t at = static_cast<uint64_t>(step) + i;  // everything runs to the start, one pixel per step
    // The color and the place in a segment of the given length.
    const auto color = [&](uint8_t length) -> const CRGB & { return s.colors[at / length % s.count]; };
    switch (effect) {
      case StripEffect::kEffect01:
        return hash(s.seed ^ step * 0x9E3779B1u, i) % 100 < dark_pct ? kBlack : s.colors[i / share % s.count];
      case StripEffect::kEffect02: return at < n ? kBlack : s.colors[(at / n - 1) % s.count];
      case StripEffect::kEffect03: return edges_and_middle(step, i, s);
      case StripEffect::kEffect04: {
        const uint16_t ring = at % n;
        return ring % kDotGap == 0 && ring / kDotGap < s.count ? s.colors[ring / kDotGap] : kBlack;
      }
      case StripEffect::kEffect05: return bar(step, i, n, s.colors, s.count, kBlack);
      case StripEffect::kEffect06: return stacked(i) ? s.colors[stack.color] : kBlack;
      case StripEffect::kEffect07: return tail(color(kBlock), kBlack, at % kBlock);
      case StripEffect::kEffect08: return soft(color(kSoft), kBlack, at % kSoft);
      case StripEffect::kEffect09: {
        const CRGB &a = color(kGradient);
        const CRGB &b = s.colors[(at / kGradient + 1) % s.count];
        const uint8_t k = at % kGradient;
        return CRGB(toward(a.r, b.r, k), toward(a.g, b.g, k), toward(a.b, b.b, k));
      }
      case StripEffect::kEffect10: return s.colors[at % n / share % s.count];  // the ring is as long as the strip
      case StripEffect::kStyle01: return first;
      case StripEffect::kStyle02: return at % n + 1 < n / 2 ? first : second;
      case StripEffect::kStyle03: return stacked(i) ? first : second;
      case StripEffect::kStyle04: return tail(first, second, at % kBlock);
      case StripEffect::kStyle05: return soft(first, second, at % kSoft);
      case StripEffect::kStyle06: return at % 4 == 0 ? first : second;
      case StripEffect::kStyle07: return at % n == 0 ? first : second;
      case StripEffect::kStyle08: return bar(step, i, n, s.colors, 1, second);
      case StripEffect::kStyle09:
        return scaled(step / kBreathCycle % 2 ? second : first, breath(step % kBreathCycle + 1));
      case StripEffect::kStyle10: return step % 2 ? kBlack : step % 4 ? second : first;
      default: return kBlack;
    }
  };

  const bool mirrored = s.reverse && effect != StripEffect::kEffect03;
  for (uint16_t i = 0; i < n; i++) leds[mirrored ? n - 1 - i : i] = pixel(i);
}

static bool is_stacking(StripEffect effect) { return effect == StripEffect::kEffect06 || effect == StripEffect::kStyle03; }
static uint32_t native_ms(uint8_t speed) { return 115 - std::min<uint8_t>(speed, 100); }

uint32_t strip_frame_steps(StripEffect effect, uint8_t speed) {
  return is_stacking(effect) ? kStackSpeedup * kStackFrameMs / native_ms(speed) : 1;
}

uint32_t strip_frame_ms(StripEffect effect, uint8_t speed) {
  if (is_stacking(effect)) return kStackFrameMs;
  const uint32_t ms = native_ms(speed);
  // Style 10 was recorded only at speed 50: 550 ms. We assume that at other speeds it changes together with the rest.
  return effect == StripEffect::kStyle10 ? ms * 17 / 2 : ms;
}

PictureDot theme_dot(StripEffect effect, uint16_t pixel, const CRGB *colors, uint8_t count, const Cornice &cornice) {
  const auto dim = [](const CRGB &c) { return CRGB(c.r * 45 / 100, c.g * 45 / 100, c.b * 45 / 100); };
  const uint16_t led = pixel + 1;
  if (led >= cornice.first && led <= cornice.last) {
    const uint16_t i = led - cornice.first;
    if (i % 3 == 0) return {colors[count - 1], Motion::kBreathe};
    return {colors[i / 3 % count], Motion::kStill};
  }
  if (led >= cornice.wall_first && led <= cornice.wall_last) return {colors[count - 1], Motion::kBreathe};
  switch (effect) {
    case StripEffect::kPictureStars:
      if (pixel % 5 == 4) return {colors[pixel / 5 % count], Motion::kBreathe};
      return {dim(colors[0]), Motion::kStill};
    case StripEffect::kPictureSegments: {
      const CRGB &c = colors[pixel / 5 % count];
      return {pixel % 5 ? c : dim(c), Motion::kStill};
    }
    default: {
      const CRGB &c = colors[pixel / 4 % count];
      if (pixel / 4 % 2) return {c, Motion::kBreathe};
      return {dim(c), Motion::kStill};
    }
  }
}

CRGB picture_color(const PictureDot &dot, uint32_t step) {
  // There is no recording of how the controller breathes and flashes the dots of a picture: the shape is from Style 09 and
  // Style 10. Breathing starts at full brightness, so a new picture is visible at once.
  switch (dot.motion) {
    case Motion::kBreathe: return scaled(dot.color, breath((step + kBreathRise) % (2 * kBreathRise)));
    case Motion::kFlash: return step * 2 / 17 % 2 ? kBlack : dot.color;
    default: return dot.color;
  }
}

}  // namespace notamesh
