#include "gallery_effects.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "fast_math.h"
#include "gallery_tables.h"

namespace notamesh {

using namespace nmfl;
using namespace gallery;

namespace gallery {

float frac(float v) { return v - std::floor(v); }
float wrap(float v) { return kSize * frac(v / kSize); }
float ring(float a, float b) {
  const float d = wrap(std::fabs(a - b));
  return std::min(d, kSize - d);
}
float swing(float turn) { return 0.5f + 0.5f * fsin(kTau * turn); }
Rgb lighter(const Rgb &a, const Rgb &b) { return {std::max(a.r, b.r), std::max(a.g, b.g), std::max(a.b, b.b)}; }
Rgb scaled(const Rgb &c, float level) { return {c.r * level, c.g * level, c.b * level}; }

}  // namespace gallery

namespace {

// LEDs are linear and pictures are not: without gamma the pale colors look the same.
uint8_t to_led(float v) {
  static const std::array<uint8_t, 256> gamma = [] {
    std::array<uint8_t, 256> t{};
    for (int i = 0; i < 256; i++) t[i] = std::lrint(255 * std::pow(i / 255.0f, 1.6f));
    return t;
  }();
  return gamma[static_cast<int>(std::max(0.0f, std::min(1.0f, v)) * 255 + 0.5f)];
}

const std::vector<GalleryPalette> &palettes() {
  static const std::vector<GalleryPalette> all = [] {
    std::vector<GalleryPalette> out;
    for (const PaletteRow &row : kPalettes) out.emplace_back(row.rgb, row.count);
    return out;
  }();
  return all;
}

const GalleryEffect *find_key(const GalleryEffect *list, uint8_t count, const std::string &key) {
  const auto *end = list + count;
  const auto *found = std::find_if(list, end, [&](const GalleryEffect &e) { return key == e.key; });
  return found == end ? nullptr : found;
}

}  // namespace

GalleryPalette::GalleryPalette(const uint8_t *rgb, uint8_t count) : count_(count) {
  for (uint8_t i = 0; i < count; i++) colors_[i] = {rgb[3 * i] / 255.0f, rgb[3 * i + 1] / 255.0f, rgb[3 * i + 2] / 255.0f};
}

Rgb GalleryPalette::pick(int index, float level) const {
  const int i = index % count_;
  return scaled(colors_[i < 0 ? i + count_ : i], level);
}

Rgb GalleryPalette::at(float place, float level) const {
  const float ringed = frac(place) * count_;
  const int index = static_cast<int>(ringed);
  const float part = ringed - index;
  const Rgb &a = colors_[index % count_], &b = colors_[(index + 1) % count_];
  return scaled({a.r + (b.r - a.r) * part, a.g + (b.g - a.g) * part, a.b + (b.b - a.b) * part}, level);
}

bool find_gallery(const std::string &item, const GalleryEffect **effect, const GalleryPalette **palette) {
  const std::string key = item.compare(0, 3, "my:") == 0 ? item.substr(3) : item;
  const size_t dot = key.find('.');
  if (dot == std::string::npos) {
    *palette = &palettes()[0];  // single pictures have their own colors
    *effect = find_key(kPictures, kPictureCount, key);
    return *effect != nullptr;
  }
  *effect = find_key(kPatterns, kPatternCount, key.substr(0, dot));
  const std::string name = key.substr(dot + 1);
  for (size_t i = 0; i < palettes().size(); i++)
    if (name == kPalettes[i].key) {
      *palette = &palettes()[i];
      return *effect != nullptr;
    }
  return false;
}

CRGB gallery_pixel(const GalleryEffect &effect, const GalleryPalette &pal, uint8_t frame, uint8_t x, uint8_t y) {
  const float t = frame / static_cast<float>(kGalleryFrames);
  Rgb c = effect.shade(pal, t, x, y);
  if (effect.flashes)
    for (const Cell &f : kFlashes) {
      if (f.column != x || f.row != y) continue;
      const float age = frac(t - f.phase);
      // Two frames of full light, and one fades
      const float white = age < 0.10f ? 1.0f : age < 0.15f ? 0.35f : 0.0f;
      c = {c.r + (1 - c.r) * white, c.g + (1 - c.g) * white, c.b + (1 - c.b) * white};
    }
  return CRGB(to_led(c.r), to_led(c.g), to_led(c.b));
}

}  // namespace notamesh
