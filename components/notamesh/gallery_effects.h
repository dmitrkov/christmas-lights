// Gallery of an iDeal Led curtain: our patterns in palettes and single pictures, ported from our fork of the ideal_led
// integration (gallery_patterns.py, gallery_effects.py). Pure functions of the time t (0..1 per loop), the string x and the row y
// from the top.
//
// A loop has 20 frames and no seam; the patterns also close around a tree (string 20 is next to the first one). The random tables
// are in gallery_tables.h.
#pragma once

#include <cstdint>
#include <string>

#include "curtain_effects.h"
#include "fl_fastled.h"

namespace notamesh {

constexpr uint8_t kGalleryFrames = 20;

struct Rgb {
  float r, g, b;
};

class GalleryPalette {
 public:
  GalleryPalette(const uint8_t *rgb, uint8_t count);
  uint8_t count() const { return count_; }
  Rgb pick(int index, float level = 1.0f) const;  // color by its number, goes around
  Rgb at(float place, float level = 1.0f) const;  // place on the circle of colors, 0..1

 private:
  Rgb colors_[7];
  uint8_t count_;
};

struct GalleryEffect {
  const char *key;
  Rgb (*shade)(const GalleryPalette &pal, float t, int x, int y);
  uint8_t step;  // tenths of a second per frame
  bool flashes;  // white flashes on top
  bool night;    // night light: the speed does not matter
};

// "spiral.ice" is a pattern in a palette, "snow" is a single picture; "my:" at the start is allowed. false: no such one.
bool find_gallery(const std::string &item, const GalleryEffect **effect, const GalleryPalette **palette);

// A pixel of frame 0..19 with a gamma of 1.6, as the fork uploads it.
nmfl::CRGB gallery_pixel(const GalleryEffect &effect, const GalleryPalette &pal, uint8_t frame, uint8_t x, uint8_t y);

namespace gallery {

constexpr float kTau = 6.28318530718f;
constexpr int kSize = kCurtainSize;

float frac(float v);                 // fraction, always 0..1
float wrap(float v);                 // around a circle of 20 places, 0..20
float ring(float a, float b);        // distance around this circle
float swing(float turn);             // 0..1, one swing per turn
Rgb lighter(const Rgb &a, const Rgb &b);
Rgb scaled(const Rgb &c, float level);

extern const GalleryEffect kPatterns[];
extern const uint8_t kPatternCount;
extern const GalleryEffect kPictures[];
extern const uint8_t kPictureCount;

}  // namespace gallery
}  // namespace notamesh
