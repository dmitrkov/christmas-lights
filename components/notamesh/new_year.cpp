#include "new_year.h"

#include <algorithm>
#include <cstdlib>

#include "anim_math.h"
#include "curtain_effects.h"
#include "star_effects.h"

namespace notamesh {

using namespace nmfl;

namespace {

constexpr int64_t kClockSetMs = 1767225600000;  // 2026-01-01: anything earlier means the clock is not set yet
constexpr int64_t kDayMs = 24 * 3600 * 1000;

const CRGB kNight(0, 5, 32);  // background of the fireworks
const CRGB kFlagBlue(0, 60, 220);
const CRGB kGold(255, 110, 8);
const CRGB kSpark(255, 225, 170);
const CRGB kWhite(255, 255, 255);
const CRGB kFirework[] = {CRGB(255, 30, 10), CRGB(40, 255, 60),  CRGB(60, 110, 255), CRGB(255, 150, 0),
                          CRGB(255, 30, 160), CRGB(0, 230, 220), CRGB(170, 60, 255)};

CRGB mix(const CRGB &a, const CRGB &b, uint16_t f) {
  CRGB out;
  for (uint8_t k = 0; k < 3; k++) out[k] = (a[k] * (65535u - f) + b[k] * static_cast<uint32_t>(f) + 32767) / 65535;
  return out;
}

CRGB dim(const CRGB &c, uint16_t level) { return mix(CRGB(0, 0, 0), c, level); }

// ---- Countdown: elapsed is ms from 23:59:00. The colors of the Ukrainian flag: yellow charge below, blue above ----

constexpr uint32_t kLastTenMs = 50000;

// The beat of a second: dim rest between the beats; in the last ten seconds a beat has full brightness.
uint16_t beat(uint32_t elapsed, uint16_t rest) {
  return lerp16by16(rest, elapsed < kLastTenMs ? pct(75) : 65535, pulse(elapsed % 1000, 0, 60, 700));
}

CRGB blue(uint32_t elapsed) {
  const uint16_t appear = std::min<uint32_t>(elapsed, 1000) * 65535 / 1000;
  return dim(kFlagBlue, scale16(beat(elapsed, pct(15)), appear));
}

CRGB charge(uint32_t elapsed, uint16_t i, uint16_t n) {
  constexpr int32_t kPixel = 256, kHead = 4 * kPixel;
  const int32_t height = elapsed * n * 64 / 15000;  // in 1/256 of a pixel: elapsed * n * 256 / 60000 without overflow
  const int32_t below = height - i * kPixel;        // how much light there is above the lower edge of the pixel
  if (below <= 0) return blue(elapsed);
  const uint16_t head = below >= kHead ? 0 : 65535 - below * 65535 / kHead;
  const CRGB lit = mix(dim(kGold, beat(elapsed, pct(15))), kSpark, head);
  return below >= kPixel ? lit : mix(blue(elapsed), lit, below * 65535 / kPixel);
}

// The last ten points go out clockwise: first the ring, then the tips. 9 goes out first, 0 at 00:00.
uint8_t star_rank(uint8_t i) { return i >= 7 ? 11 - i : 10 - i; }

CRGB star_countdown(uint32_t elapsed, uint8_t i) {
  if (i == 0) return dim(elapsed < kLastTenMs ? kGold : kWhite, beat(elapsed, pct(15)));
  if (i == 6 || elapsed < kLastTenMs) return blue(elapsed);
  const uint32_t off = kLastTenMs + (10 - star_rank(i)) * 1000;
  const CRGB lit = dim(kGold, beat(elapsed, pct(35)));  // the points must stay readable between the beats
  return elapsed < off ? lit : mix(lit, blue(elapsed), std::min<uint32_t>(elapsed - off, 250) * 65535 / 250);
}

// ---- Fireworks: t is ms from 00:00 ----

constexpr uint32_t kSlotMs = 500, kLastSlot = 111, kFlightMs = 900;
constexpr uint32_t kOverlap = 6;  // a rocket lives up to 2.8 s from launch to dark, plus 0.3 s of launch jitter
constexpr uint32_t kFadeFromMs = 58000;

struct Rocket {
  uint32_t seed;
  uint32_t launch;
  uint16_t apex;  // the pixel of the explosion
  CRGB color;
  uint32_t burst() const { return launch + kFlightMs; }
};

bool hits_star(uint32_t slot) { return slot % 4 == 3; }

Rocket rocket(uint32_t slot, uint16_t n) {
  const uint32_t seed = hash(slot + 1);
  const uint16_t apex = hits_star(slot) ? n - 1 : n * (30 + (seed >> 8) % 55) / 100;
  return {seed, slot * kSlotMs + (slot == 0 ? 0 : seed % 300), apex, kFirework[(slot + (seed >> 16) % 2) % 7]};
}

// A spark with a tail: it climbs from the bottom and slows down near the explosion.
CRGB climb(const Rocket &r, uint32_t t, uint16_t i) {
  constexpr int32_t kPixel = 256, kTail = 6 * kPixel;
  if (t < r.launch || t >= r.burst()) return CRGB(0, 0, 0);
  const uint16_t left = 65535 - (t - r.launch) * 65535 / kFlightMs;
  const int32_t at = scale16(65535 - square(left), r.apex * 128) * 2 + kPixel;  // top of the spark, 1/256 of a pixel
  const int32_t behind = at - i * kPixel;
  if (behind <= 0 || behind >= kTail) return CRGB(0, 0, 0);
  const uint16_t level = 65535 - behind * 65535 / kTail;
  return dim(mix(kGold, kSpark, level), level);
}

CRGB explode(const Rocket &r, uint32_t t, uint16_t i, uint16_t n) {
  const uint32_t radius = std::max(n / 7, 3);
  const uint32_t distance = std::abs(static_cast<int32_t>(i) - r.apex);
  if (t < r.burst() || distance > radius) return CRGB(0, 0, 0);
  const uint32_t start = r.burst() + 250 * distance / radius;
  const uint32_t spark = hash(r.seed + i);
  uint16_t level = pulse(t, start, 60, 800 + spark % 700);
  if (t > start + 350 && hash(spark + t / 70) % 4 == 0) level /= 4;  // crackle
  return dim(mix(r.color, kWhite, pulse(t, start, 60, 260)), level);
}

// White flashes all over the garland, like the glitter of the engine but dense: about 280 per second on 200 pixels.
// one_in: one pixel of so many is lit.
CRGB flash(uint32_t t, uint16_t i, uint32_t one_in = 5) {
  constexpr uint32_t kFlashMs = 140;
  const uint32_t local = t + hash(i + 1) % kFlashMs;  // neighbors do not flash together
  if (hash(local / kFlashMs * 7919 + i) % one_in != 0) return CRGB(0, 0, 0);
  return dim(kWhite, pulse(local % kFlashMs, 0, 20, 120));
}

template<typename Draw> void each_rocket(uint32_t t, uint16_t n, Draw draw) {
  const uint32_t last = std::min(t / kSlotMs, kLastSlot);
  for (uint32_t slot = last < kOverlap ? 0 : last - kOverlap; slot <= last; slot++) draw(slot, rocket(slot, n));
}

uint16_t show_level(uint32_t t) {
  return t < kFadeFromMs ? 65535 : (kNewYearShowMs - t) * 65535 / (kNewYearShowMs - kFadeFromMs);
}

CRGB garland_show(uint32_t t, uint16_t i, uint16_t n) {
  const uint32_t wave = 900 * (n - 1 - i) / n;  // a white wave from the top washes the charge away
  CRGB out = t < wave ? dim(kGold, pct(35)) : mix(kNight, kWhite, pulse(t, wave, 60, 700));
  each_rocket(t, n, [&](uint32_t, const Rocket &r) {
    out += climb(r, t, i);
    out += explode(r, t, i, n);
  });
  if (t >= wave) out += flash(t, i);
  return dim(out, show_level(t));
}

CRGB star_show(uint32_t t, uint8_t i) {
  CRGB out = mix(kNight, kWhite, pulse(t, 0, 60, 1200));
  const uint32_t shimmer = t + i * 397;  // between the explosions the points sparkle softly, not together
  if (hash(shimmer / 700 * 13 + i) % 3 == 0) out += dim(kGold, scale16(pct(35), pulse(shimmer % 700, 0, 200, 450)));
  each_rocket(t, 200, [&](uint32_t slot, const Rocket &r) {
    if (!hits_star(slot)) return;
    const uint32_t start = r.burst() + (i == 0 ? 0 : i >= 7 ? 200 : 80);  // from the center to the tips
    const uint16_t level = pulse(t, start, 60, 1500);
    out += dim(mix(r.color, kWhite, pulse(t, start, 60, 350)), level);
  });
  return dim(out, show_level(t));
}

// ---- Curtain: the grid of curtain_effects.h. The countdown and the rockets have the same schedule as on the trees ----

constexpr int kTop = kCurtainSize - 1;

// Digits of 5 x 7, twice as large on the curtain; bit 4 is the left column.
constexpr uint8_t kDigits[10][7] = {
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}};

// x, y: from the top left corner of the digit.
bool in_digit(uint8_t digit, int x, int y) {
  return x >= 0 && x < 10 && y >= 0 && y < 14 && (kDigits[digit][y / 2] >> (4 - x / 2) & 1);
}

// A number 10..1 in the middle of the grid.
bool in_number(uint8_t number, int column, int row) {
  if (number == 10) return in_digit(1, column + 1, row - 3) || in_digit(0, column - 9, row - 3);
  return in_digit(number, column - 5, row - 3);
}

void curtain_countdown(uint32_t elapsed, CRGB *leds) {
  const bool last_ten = elapsed >= kLastTenMs;
  const uint8_t number = last_ten ? 10 - (elapsed - kLastTenMs) / 1000 : 0;
  // Between the beats the digit stays bright, and the background is dim
  const CRGB digit = dim(kWhite, lerp16by16(pct(55), 65535, pulse(elapsed % 1000, 0, 60, 700)));
  for (int row = 0; row < kCurtainSize; row++) {
    const CRGB lit = charge(elapsed, kTop - row, kCurtainSize), back = last_ten ? dim(lit, pct(18)) : lit;
    for (int column = 0; column < kCurtainSize; column++)
      leds[column * kCurtainSize + row] = last_ten && in_number(number, column, row) ? digit : back;
  }
}

// An explosion is a circle that grows from the rocket; some sparks are missing, so the edge is ragged.
void curtain_explode(const Rocket &r, uint32_t t, int column, int height, CRGB *leds) {
  constexpr int kRadius = 6;
  if (t < r.burst()) return;
  for (int dx = -kRadius; dx <= kRadius; dx++)
    for (int dy = -kRadius; dy <= kRadius; dy++) {
      const int x = column + dx, y = kTop - height + dy, far = dx * dx + dy * dy;
      if (x < 0 || x > kTop || y < 0 || y > kTop || far > kRadius * kRadius) continue;
      const uint32_t spark = hash(r.seed + dx * 31 + dy);
      if (far > 4 && spark % 3 == 0) continue;
      const uint32_t start = r.burst() + sqrt16(far * 256) * 450 / (16 * kRadius);
      uint16_t level = pulse(t, start, 60, 500 + spark % 600);
      if (t > start + 350 && hash(spark + t / 70) % 4 == 0) level /= 4;  // crackle, as on the garland
      leds[x * kCurtainSize + y] += dim(mix(r.color, kWhite, pulse(t, start, 60, 200)), level);
    }
}

void curtain_show(uint32_t t, CRGB *leds) {
  for (int row = 0; row < kCurtainSize; row++) {
    const uint32_t wave = 900 * row / kCurtainSize;
    const CRGB back = t < wave ? dim(kGold, pct(35)) : mix(kNight, kWhite, pulse(t, wave, 60, 700));
    for (int column = 0; column < kCurtainSize; column++) leds[column * kCurtainSize + row] = back;
  }
  each_rocket(t, kCurtainSize, [&](uint32_t, Rocket r) {
    const int column = 3 + (r.seed >> 20) % 14;
    r.apex = std::min<uint16_t>(std::max<uint16_t>(r.apex, 8), 15);  // the whole circle fits the curtain
    for (int height = 0; height < kCurtainSize; height++) leds[column * kCurtainSize + kTop - height] += climb(r, t, height);
    curtain_explode(r, t, column, r.apex, leds);
  });
  for (uint16_t i = 0; i < kCurtainLeds; i++) {
    if (t >= 900) leds[i] += flash(t, i, 20);  // fewer than on the garland: they would hide the explosions
    leds[i] = dim(leds[i], show_level(t));
  }
}

// ---- The moment of midnight ----

int64_t days_to_year(int64_t y) { return 365 * (y - 1970) + (y - 1969) / 4 - (y - 1901) / 100 + (y - 1601) / 400; }

// The midnight of the countdown; the first minute of the year still belongs to it.
int64_t new_year_zero(int64_t now_ms, int32_t utc_offset_ms) {
  const int64_t day = (now_ms - kNewYearShowMs + utc_offset_ms) / kDayMs;
  int64_t year = 1970 + day / 366;
  while (days_to_year(year) <= day) year++;
  return days_to_year(year) * kDayMs - utc_offset_ms;
}

bool in_show(int64_t now_ms, int64_t zero_ms, int32_t *t) {
  const int64_t at = now_ms - zero_ms;
  if (at < -kNewYearCountdownMs || at >= kNewYearShowMs) return false;
  *t = static_cast<int32_t>(at);
  return true;
}

}  // namespace

CRGB new_year_garland(int32_t t, uint16_t i, uint16_t n) {
  if (i >= n) return CRGB(0, 0, 0);
  return t < 0 ? charge(t + kNewYearCountdownMs, i, n) : garland_show(t, i, n);
}

CRGB new_year_star(int32_t t, uint8_t i) {
  return t < 0 ? star_countdown(t + kNewYearCountdownMs, i) : star_show(t, i);
}

void new_year_curtain(int32_t t, CRGB *leds) {
  if (t < 0)
    curtain_countdown(t + kNewYearCountdownMs, leds);
  else
    curtain_show(t, leds);
}

void NewYear::rehearse(int64_t now_ms) {
  if (now_ms >= kClockSetMs) rehearsal_zero_ms_ = (now_ms / 60000 + 2) * 60000;
}

bool NewYear::active(int64_t now_ms, int32_t *t) const {
  if (now_ms < kClockSetMs) return false;
  return in_show(now_ms, rehearsal_zero_ms_, t) || (enabled_ && in_show(now_ms, new_year_zero(now_ms, utc_offset_ms_), t));
}

}  // namespace notamesh
