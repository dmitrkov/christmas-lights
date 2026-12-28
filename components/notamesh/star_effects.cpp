// The turn (the whole part of the counter) selects the theme color, the phase the brightness. Integers only: the
// ESP32-C3 has no FPU.
#include "star_effects.h"

#include <algorithm>
#include <cstdlib>

#include "fl_fastled.h"

namespace notamesh {

using namespace nmfl;

namespace {

constexpr uint64_t kTurn = 65536;  // a full turn; the turn counter is 48.16

constexpr uint16_t pct(uint32_t p) { return p * 65535 / 100; }
constexpr uint16_t kFloor = pct(10) + 1;  // dim background that keeps the star shape visible; +1 gives 25 of 255, not 24

// Geometry and paths of the lights for every layout (StarRing). The center has no angle.
struct Shape {
  uint16_t angle[kStarPixels];   // clockwise from the top ray, a share of a turn
  uint16_t radius[kStarPixels];  // distance from the center: 65535 is a tip
  uint8_t outline[kStarPixels];  // "Outline": number of the node, 0..9
  uint8_t steps;                 // "One stroke": steps in a turn
  uint8_t pass[kStarPixels][2];  // and the steps at which the light passes a point; one pass is written twice
  uint8_t bottom[2];             // the lowest ring points: the firework climbs through them
  uint8_t fall[2];               // "Falling stars": offsets of the two ring points a star passes on its way from a ray
};

constexpr Shape kShapes[] = {
    // kNotches, docs/star-13-pixels.svg. A line between two tips passes two valleys, every valley is on two lines.
    {{0, 58982, 6554, 19661, 32768, 45875, 32768, 0, 13107, 26214, 39322, 52429},
     {0, 18641, 18641, 18641, 18641, 18641, 30000, 65535, 65535, 65535, 65535, 65535},
     {0, 9, 1, 3, 5, 7, 0, 0, 2, 4, 6, 8},
     15,
     {{0, 0}, {7, 14}, {1, 8}, {2, 10}, {4, 11}, {5, 13}, {0, 0}, {0, 0}, {9, 9}, {3, 3}, {12, 12}, {6, 6}},
     {4, 4},
     {0, 1}},
    // kRays, docs/star-14-pixels.svg. A line between two tips passes the ring point of the ray between them.
    {{0, 0, 13107, 26214, 39322, 52429, 32768, 0, 13107, 26214, 39322, 52429},
     {0, 29491, 29491, 29491, 29491, 29491, 65535, 65535, 65535, 65535, 65535, 65535},
     {0, 1, 3, 5, 7, 9, 0, 0, 2, 4, 6, 8},
     10,
     {{0, 0}, {5, 5}, {1, 1}, {7, 7}, {3, 3}, {9, 9}, {0, 0}, {0, 0}, {6, 6}, {2, 2}, {8, 8}, {4, 4}},
     {3, 4},
     {0, 0}},
};

bool is_center(uint8_t i) { return i == 0; }
bool is_tip(uint8_t i) { return i >= 7; }

uint64_t turns(uint64_t t, uint32_t period_ms) { return t * kTurn / period_ms; }
uint16_t square(uint16_t x) { return scale16(x, x); }
uint16_t above_floor(uint16_t x) { return lerp16by16(kFloor, 65535, x); }

// 0 → 65535 → 0 in one turn, smooth.
uint16_t swell(uint16_t phase) { return static_cast<uint16_t>(sin16(phase - 16384) + 32768); }

// A flash: 0 until start, a linear rise, then a fade. The units are ms or shares of a turn.
uint16_t pulse(uint32_t at, uint32_t start, uint32_t rise, uint32_t fade) {
  if (at < start) return 0;
  at -= start;
  if (at < rise) return at * 65535 / rise;
  const uint32_t faded = (at - rise) * 65535 / fade;
  return faded >= 65535 ? 0 : square(65535 - faded);
}

// The color changes in the last 1/8 of a turn: the effects shape the level so that the point is dim then.
StarDot dot(uint64_t turn, uint16_t level, uint16_t white = 0) {
  constexpr uint16_t kBlendFrom = 57344;
  const uint16_t phase = turn;
  const uint16_t blend = phase < kBlendFrom ? 0 : (phase - kBlendFrom) * 8;
  return {static_cast<uint32_t>(turn >> 16), blend, level, white};
}

// The tips, the ring and the center have different theme colors at the same time. Otherwise the whole star has one color
// and often does not match the lights below it, which show all of them.
StarDot zoned(StarDot d, uint8_t i) {
  d.color += is_center(i) ? 2 : is_tip(i) || i == 6 ? 0 : 1;
  return d;
}

StarDot twinkle(uint64_t t, uint8_t i) {
  const uint32_t period = 2500 + i * 977u % 2500;  // every point has its own rhythm
  const uint64_t turn = turns(t, period) + i * kTurn + static_cast<uint16_t>(i * 40503u);
  return dot(turn, above_floor(square(swell(turn))));
}

StarDot beam(const Shape &s, uint64_t t, uint8_t i) {
  constexpr uint16_t kHalfWidth = 13107;                                  // the beam fades out at the next tip
  const uint64_t turn = turns(t, 2400) + kTurn + kTurn / 2 - s.angle[i];  // phase 32768: the beam is on the point
  if (is_center(i)) return dot(turn, 65535);
  const uint16_t distance = std::abs(static_cast<int32_t>(turn & 0xFFFF) - 32768);
  const uint16_t near = distance >= kHalfWidth ? 0 : 65535 - distance * 5;
  return dot(turn, above_floor(square(near)));
}

StarDot comet(const Shape &s, uint64_t t, uint8_t i) {
  if (!is_tip(i)) return dot(turns(t, 3000) + 2 * kTurn, pct(35));  // the background has the next theme color
  const uint64_t turn = turns(t, 3000) + kTurn - s.angle[i];
  return dot(turn, above_floor(pulse(turn & 0xFFFF, 0, 6553, 39321)));
}

StarDot waves(const Shape &s, uint64_t t, uint8_t i) {
  const uint64_t turn = turns(t, 2500) + kTurn - s.radius[i];  // the tips are one color behind the center
  const uint16_t phase = turn;
  return {static_cast<uint32_t>(turn >> 16), ease16InOutQuad(phase), lerp16by16(pct(45), 65535, swell(phase))};
}

StarDot burst(const Shape &s, uint64_t t, uint8_t i) {
  constexpr uint32_t kPeriod = 2600, kFlight = 700;
  const uint64_t local = t + kPeriod - scale16(kFlight, s.radius[i]);
  return dot(turns(local, kPeriod), above_floor(pulse(local % kPeriod, 0, 120, 1500)));
}

uint32_t hash(uint32_t x) {
  x = (x ^ (x >> 16)) * 0x45D9F3Bu;
  x = (x ^ (x >> 16)) * 0x45D9F3Bu;
  return x ^ (x >> 16);
}

// Noise 0..65535; the values of inoise16 gather around the middle, so the middle half is stretched to the full range.
uint16_t noise(uint32_t x, uint32_t y) {
  const int32_t n = (static_cast<int32_t>(inoise16(x, y)) - 16384) * 2;
  return std::min<int32_t>(std::max<int32_t>(n, 0), 65535);
}

StarDot frost(uint64_t t, uint8_t i) {
  constexpr uint32_t kSlot = 900;
  const uint64_t local = t + i * 397u;  // the points do not spark together
  const bool sparks = hash(static_cast<uint32_t>(local / kSlot) * 13 + i) % 5 == 0;
  const uint16_t spark = sparks ? pulse(local % kSlot, 0, 200, 650) : 0;
  const uint64_t turn = turns(t, 5000) + i * kTurn + static_cast<uint16_t>(i * 40503u);
  return dot(turn, std::max(spark, lerp16by16(pct(14), pct(45), swell(turn))), spark);
}

StarDot ember(uint64_t t, uint8_t i) {
  const uint64_t turn = turns(t, 6000) + noise(i * 21000u + 0x500000u, static_cast<uint32_t>(t * 12));
  return {static_cast<uint32_t>(turn >> 16), static_cast<uint16_t>(turn),
          above_floor(noise(i * 30000u, static_cast<uint32_t>(t * 40)))};
}

// A five-pointed star in one stroke. The center and the point next to the holder are off the path.
StarDot stroke(const Shape &s, uint64_t t, uint8_t i) {
  constexpr uint32_t kRise = kTurn / 15, kTail = kRise * 6;  // 7/15 of a turn in all: a point is dim before its second pass
  if (is_center(i) || i == 6) return dot(turns(t, 4500) + 2 * kTurn, pct(30));
  const auto since = [&s, t](uint8_t step) { return turns(t, 4500) + kTurn - step * kTurn / s.steps; };
  const uint64_t first = since(s.pass[i][0]);  // the color follows the first pass, or it would jump between the passes
  return dot(first, above_floor(std::max(pulse(first & 0xFFFF, 0, kRise, kTail),
                                         pulse(since(s.pass[i][1]) & 0xFFFF, 0, kRise, kTail))));
}

// The outline tip, ring point, tip, 10 nodes. The counter makes a turn in half a lap, so there are two lights, opposite
// each other.
StarDot outline(const Shape &s, uint64_t t, uint8_t i) {
  if (is_center(i) || i == 6) return dot(turns(t, 4000) + kTurn, pct(30));
  const uint64_t turn = turns(t, 1600) + 2 * kTurn - s.outline[i] * kTurn / 5;
  return dot(turn, above_floor(pulse(turn & 0xFFFF, 0, 13107, 39321)));
}

StarDot carousel(const Shape &s, uint64_t t, uint8_t i) {
  if (is_center(i) || i == 6) return dot(turns(t, 3200) + 2 * kTurn, pct(is_center(i) ? 60 : 30));
  const uint64_t turn = turns(t, 3200) + (is_tip(i) ? kTurn - s.angle[i] : kTurn + s.angle[i]);
  return dot(turn, above_floor(square(swell(turn))));
}

// The theme colors as sectors of the circle (a whole number, so there is no seam), twisted from the center.
StarDot swirl(const Shape &s, uint64_t t, uint8_t i, uint8_t colors) {
  const uint64_t wheel = turns(t, 4000);
  const uint64_t turn = colors * wheel + (colors + 1) * kTurn - colors * static_cast<uint32_t>(s.angle[i]) - s.radius[i] / 2;
  const uint16_t lobe = wheel - s.angle[i] - s.radius[i] / 2;  // shows the motion in a one-color theme too
  return {static_cast<uint32_t>(turn >> 16), static_cast<uint16_t>(turn), lerp16by16(pct(45), 65535, swell(lobe))};
}

StarDot flower(const Shape &s, uint64_t t, uint8_t i) {
  const uint64_t turn = turns(t, 5200);
  const int32_t opened = swell(turn) * 3 / 2 - s.radius[i];  // the edge of the flower minus the distance of the point
  const uint16_t level = opened <= 0 ? 0 : std::min<int32_t>(opened * 2, 65535);
  return dot(turn, is_center(i) ? lerp16by16(pct(50), 65535, level) : above_floor(level));
}

StarDot heartbeat(const Shape &s, uint64_t t, uint8_t i) {
  constexpr uint32_t kBeat = 1500, kColorMs = 4 * kBeat;
  const uint64_t local = t + kColorMs - scale16(140, s.radius[i]);  // a beat spreads from the center
  const uint32_t at = local % kBeat;
  const uint16_t second = scale16(pulse(at, 330, 120, 420), pct(70));
  return dot(turns(local, kColorMs), lerp16by16(pct(22), 65535, std::max(pulse(at, 0, 120, 280), second)));
}

StarDot rocket(const Shape &s, uint64_t t, uint8_t i) {
  constexpr uint32_t kPeriod = 3400;
  const uint32_t at = t % kPeriod;
  uint16_t climb = 0;  // holder → bottom of the ring → center
  if (i == 6) climb = pulse(at, 0, 200, 360);
  if (i == s.bottom[0] || i == s.bottom[1]) climb = pulse(at, 180, 200, 360);
  if (is_center(i)) climb = pulse(at, 360, 200, 360);
  const uint32_t start = 600 + scale16(260, s.radius[i]);
  uint16_t boom = pulse(at, start, 200, 1700);
  if (!is_center(i)) boom = scale16(boom, lerp16by16(pct(70), 65535, swell(turns(t, 260) + i * 21000u)));  // crackle
  return dot(turns(t, kPeriod), above_floor(std::max(climb, boom)), std::max(climb, pulse(at, start, 200, 350)));
}

StarDot meteor(const Shape &s, uint64_t t, uint8_t i) {
  constexpr uint32_t kFall = 1100;
  const uint32_t fall = t / kFall, at = t % kFall;
  const uint8_t ray = hash(fall) % 5;
  uint32_t start = kFall;  // off the path
  if (i == 7 + ray) start = 0;
  if (i == 1 + (ray + s.fall[0]) % 5 || i == 1 + (ray + s.fall[1]) % 5) start = 130;
  if (is_center(i)) start = 260;
  return dot(turns(t, kFall), above_floor(pulse(at, start, 180, 540)), pulse(at, start, 180, 220));
}

}  // namespace

StarDot star_dot(StarEffect effect, StarRing ring, uint64_t t, uint8_t i, uint8_t colors) {
  const Shape &s = kShapes[static_cast<uint8_t>(ring)];
  switch (effect) {
    case StarEffect::kBeam: return zoned(beam(s, t, i), i);
    case StarEffect::kComet: return comet(s, t, i);
    case StarEffect::kWaves: return waves(s, t, i);
    case StarEffect::kBurst: return zoned(burst(s, t, i), i);
    case StarEffect::kFrost: return frost(t, i);
    case StarEffect::kEmber: return ember(t, i);
    case StarEffect::kStroke: return stroke(s, t, i);
    case StarEffect::kOutline: return outline(s, t, i);
    case StarEffect::kCarousel: return carousel(s, t, i);
    case StarEffect::kSwirl: return swirl(s, t, i, colors);
    case StarEffect::kFlower: return zoned(flower(s, t, i), i);
    case StarEffect::kHeartbeat: return zoned(heartbeat(s, t, i), i);
    case StarEffect::kRocket: return zoned(rocket(s, t, i), i);
    case StarEffect::kMeteor: return zoned(meteor(s, t, i), i);
    default: return twinkle(t, i);
  }
}

}  // namespace notamesh
