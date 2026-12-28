// Star effects: a pure function (time, point) → theme color and level.
#pragma once

#include <cstdint>

namespace notamesh {

// Logical order of the points: 0 is the center; 1..5 the ring, clockwise (the first one depends on StarRing); 6 is next
// to the holder; 7..11 the tips, clockwise from the top. light.partition in the config puts the strip pixels into this
// order.
constexpr uint8_t kStarPixels = 12;
constexpr uint8_t kStarEffectCount = 15;

// Where the ring is: star_ring in the config (STAR_RINGS in __init__.py). The number is the row of kShapes in
// star_effects.cpp.
enum class StarRing : uint8_t {
  kNotches = 0,  // opposite the valleys, the first point is the upper left one (Star 13)
  kRays = 1,     // on the rays, the first point is on the top ray (Star 14)
};

// The numbers are also in STAR_EFFECTS (__init__.py). "Demo" follows this order.
enum class StarEffect : uint8_t {
  kTwinkle = 0,    // every point on its own
  kBeam = 1,       // a turning beam
  kComet = 2,      // a comet runs around the tips
  kWaves = 3,      // colors spread from the center
  kBurst = 4,      // a flash flies out to the tips
  kFrost = 5,      // white sparks over a dim background
  kEmber = 6,      // glowing embers
  kStroke = 7,     // a light draws a five-pointed star in one stroke
  kOutline = 8,    // two lights run along the outline
  kCarousel = 9,   // the tips turn one way, the ring the other way
  kSwirl = 10,     // the colors swirl
  kFlower = 11,    // a flower opens and closes
  kHeartbeat = 12, // a double heartbeat
  kRocket = 13,    // firework: a spark climbs from the holder and explodes
  kMeteor = 14,    // stars fall from the tips to the center
  kDemo = kStarEffectCount,
};

struct StarDot {
  uint32_t color;      // number of the theme color, wraps around
  uint16_t blend;      // share of the next color
  uint16_t level;      // brightness
  uint16_t white = 0;  // added white: a spark, a flash
};

// colors: how many colors the theme has, 1..7.
StarDot star_dot(StarEffect effect, StarRing ring, uint64_t t, uint8_t pixel, uint8_t colors);

}  // namespace notamesh
