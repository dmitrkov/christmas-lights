// Single pictures with their own colors, and the night ones. Formulas: gallery_effects.py of the fork, same order.
#include <algorithm>
#include <cmath>

#include "fast_math.h"
#include "gallery_effects.h"
#include "gallery_tables.h"

namespace notamesh {
namespace gallery {
namespace {

using Pal = GalleryPalette;
constexpr float kN = kSize;

float square(float v) { return v * v; }
float bell(float v) { return fexp(-v * v); }
float clamp01(float v) { return std::max(0.0f, std::min(1.0f, v)); }
// A color over the background
Rgb mix(const Rgb &c, float level, const Rgb &under = {0, 0, 0}) {
  return {under.r + c.r * level, under.g + c.g * level, under.b + c.b * level};
}
Rgb warm(float level, const Rgb &c) { return scaled(c, clamp01(level)); }

Rgb hsv(float h, float s, float v) {
  const float six = frac(h) * 6;
  const int i = static_cast<int>(six);
  const float f = six - i, p = v * (1 - s), q = v * (1 - s * f), u = v * (1 - s * (1 - f));
  switch (i % 6) {
    case 0: return {v, u, p};
    case 1: return {q, v, p};
    case 2: return {p, v, u};
    case 3: return {p, q, v};
    case 4: return {u, p, v};
    default: return {v, p, q};
  }
}

Rgb snow(const Pal &, float t, int x, int y) {
  float light = 0;
  for (const Flake &f : kSnow) {
    if (std::abs(f.column - x) > 1) continue;
    const float sway = f.column + 0.7f * fsin(kTau * (t + f.start / kN));
    const float level = std::max(0.0f, 1 - std::fabs(x - sway)) * std::max(0.0f, 1 - ring(y, f.start + f.turns * kN * t));
    light = std::max(light, level * f.bright);
  }
  const float ground = y > 18 - fsin(x / 3.0f) ? 0.55f : 0.0f;
  return mix({0.9f, 0.95f, 1.0f}, std::max(light, ground), {0.0f, 0.02f, 0.10f * y / kN});
}

Rgb aurora(const Pal &, float t, int x, int y) {
  const float crest = 6 + 2.5f * fsin(kTau * (x / 20.0f + t)) + 1.5f * fsin(kTau * (x / 10.0f - t));
  const float depth = y - crest;
  const float level = (depth >= 0 ? fexp(-depth / 5.5f) : fexp(depth / 1.2f)) * (0.55f + 0.45f * swing(t + x / 7.0f));
  const float hue = 0.36f + 0.40f * std::min(1.0f, std::max(0.0f, depth) / 12) + 0.05f * fsin(kTau * (t + x / 20.0f));
  return scaled(hsv(hue, 0.9f, 1.0f), level);
}

struct Wire {
  int top, shift;
  float sag(int x) const { return 0.10f * square((x + shift) % 10 - 4.5f); }
};
constexpr Wire kWires[] = {{2, 0}, {8, 5}, {14, 0}};

Rgb garland(const Pal &, float t, int x, int y) {
  static constexpr Rgb kBulbs[] = {{1.0f, 0.1f, 0.05f}, {1.0f, 0.65f, 0.0f}, {0.1f, 0.9f, 0.15f}, {0.1f, 0.35f, 1.0f}, {0.9f, 0.1f, 0.8f}};
  if (x % 2 == 0)
    for (int row = 0; row < 3; row++) {
      const int i = x / 2, top = std::lrint(kWires[row].top + 2.6f - kWires[row].sag(x));
      if (y == top || y == top + 1) return mix(kBulbs[(i + row) % 5], 0.25f + 0.75f * swing(t + (i * 2 + row) % 5 / 5.0f));
    }
  for (const Wire &w : kWires)
    if (std::fabs(y - (w.top + 1.6f - w.sag(x))) < 0.5f) return {0.0f, 0.10f, 0.02f};
  return {0, 0, 0};
}

Rgb tree(const Pal &, float t, int x, int y) {
  static constexpr uint8_t kBalls[][3] = {{9, 6, 0},  {11, 8, 1}, {8, 9, 2},  {10, 11, 3}, {6, 13, 4},
                                          {13, 13, 0}, {9, 14, 1}, {5, 16, 2}, {11, 16, 3}, {14, 16, 4}};
  static constexpr Rgb kColors[] = {{1.0f, 0.1f, 0.05f}, {1.0f, 0.75f, 0.0f}, {0.2f, 0.5f, 1.0f}, {1.0f, 0.2f, 0.8f}, {1.0f, 0.95f, 0.8f}};
  const float aside = std::fabs(x - 9.5f);
  if (fhypot(aside, y - 2.0f) < 1.3f) return mix({1.0f, 0.8f, 0.1f}, 0.6f + 0.4f * swing(2 * t));
  for (const auto &ball : kBalls)
    if (x == ball[0] && y == ball[1]) return mix(kColors[ball[2]], 0.3f + 0.7f * swing(t + ball[2] / 5.0f));
  if (y >= 3 && y <= 17) {
    const int tier = (y - 3) % 5;
    if (aside <= 0.5f + (y - 3) / 5 * 1.6f + tier * 0.9f + 1e-4f) return {0.0f, 0.30f + 0.05f * tier, 0.05f};
  }
  if (y > 17) return aside < 1.5f ? Rgb{0.35f, 0.16f, 0.02f} : y == 19 ? Rgb{0.45f, 0.5f, 0.6f} : Rgb{0, 0, 0};
  float light = 0;
  for (const Flake &f : kTreeFlakes)
    if (f.column == x) light = std::max(light, std::max(0.0f, 1 - ring(y, f.start + kN * t)));
  return mix({0.6f, 0.7f, 0.9f}, light);
}

Rgb fireworks(const Pal &, float t, int x, int y) {
  static constexpr struct {
    int x, y;
    float start, hue;
  } kBursts[] = {{6, 6, 0.00f, 0.98f}, {14, 8, 0.33f, 0.12f}, {9, 5, 0.66f, 0.55f}};
  Rgb out{0, 0, 0};
  for (const auto &b : kBursts) {
    const float age = frac(t - b.start);
    if (age < 0.2f) {  // rocket
      out = mix({1.0f, 0.7f, 0.3f}, std::max(0.0f, 1 - fhypot(static_cast<float>(x - b.x), y - (19 - (19 - b.y) * age / 0.2f))), out);
    } else if (age < 0.75f) {
      const float life = (age - 0.2f) / 0.55f;
      const float dx = x - b.x, dy = y - b.y - 3 * life * life;
      const float ray = 0.35f + 0.65f * square(std::max(0.0f, fcos(4 * std::atan2(dy, dx))));
      const float level = bell((fhypot(dx, dy) - 7.5f * std::sqrt(life)) / 1.5f) * (1 - life) * ray;
      out = mix(hsv(b.hue + 0.12f * life, 0.85f, 1.0f), level * 1.3f, out);
    }
  }
  return out;
}

Rgb stars(const Pal &, float t, int x, int y) {
  const Rgb night{0.01f, 0.01f, 0.07f + 0.05f * y / kN};
  // A falling star crosses the sky in a third of the loop
  const float trail = t * 3 - (x + 4) / 24.0f;
  if (std::fabs(y - 3 - x * 0.35f) < 0.7f && trail >= 0 && trail < 0.35f && x - y * 1.6f + 14 >= 0)
    return mix({0.9f, 0.95f, 1.0f}, 1 - trail / 0.35f, night);
  for (const Star &s : kStars)
    if (s.column == x && s.row == y) return mix({s.r, s.g, s.b}, 0.12f + 0.88f * fpow(swing(t + s.phase), 3.0f), night);
  return night;
}

Rgb tree_spiral(const Pal &, float t, int x, int y) {
  static constexpr Rgb kBulbs[] = {{1.0f, 0.12f, 0.05f}, {1.0f, 0.7f, 0.1f}, {0.1f, 0.4f, 1.0f}, {0.9f, 0.15f, 0.7f}};
  // Two garlands around the tree, one turn per loop
  const float half = frac(2 * (x / kN + y / 10.0f - t)) / 2;
  const float band = std::min(half, 0.5f - half);
  return mix(kBulbs[(x + 2 * (y / 2)) % 4], bell(band / 0.075f), {0.0f, 0.10f + 0.05f * swing(t + y / 20.0f), 0.02f});
}

Rgb snowfall(const Pal &, float t, int x, int y) {
  float light = 0;
  for (const Flake &f : kSnowfall) {
    if (f.column != x) continue;
    const float below = wrap(y - f.start - kN * t);  // 0 is the snowflake, above it there is a short trail
    light = std::max(light, (below < 1 ? 1 - below : std::max(0.0f, 1 - (kN - below) / 3)) * f.bright);
  }
  return mix({0.85f, 0.93f, 1.0f}, light, {0.0f, 0.03f, 0.12f});
}

Rgb baubles(const Pal &, float t, int x, int y) {
  if (y == 0) return mix({1.0f, 0.85f, 0.3f}, 0.7f + 0.3f * swing(t));
  Rgb out{0.0f, 0.16f + 0.05f * fsin(x * 2.1f + y * 1.3f), 0.03f};
  for (const Star &b : kBaubles) {
    const float distance = fhypot(ring(x, b.column), static_cast<float>(y - b.row));
    if (distance < 1.6f) out = mix({b.r, b.g, b.b}, (0.35f + 0.65f * swing(t + b.phase)) * bell(distance / 1.1f), out);
  }
  return out;
}

Rgb tree_rise(const Pal &, float t, int x, int y) {
  return scaled(hsv(y / 24.0f + t + 0.03f * fsin(kTau * x / kN), 0.95f, 1.0f), 0.45f + 0.55f * swing(t + y / 20.0f));
}

Rgb warm_twinkle(const Pal &, float t, int x, int y) {
  const Rgb base{0.0f, 0.07f, 0.02f};
  for (const Cell &c : kWarmLamps)
    if (c.column == x && c.row == y) return mix({1.0f, 0.68f, 0.25f}, 0.10f + 0.90f * square(swing(t + c.phase)), base);
  return base;
}

// Night pictures: warm and slow.

Rgb embers(const Pal &, float t, int x, int y) {
  float level = 0;
  for (const Spot &c : kCoals)
    level += (0.35f + 0.65f * swing(t + c.phase)) * fexp(-(square(x - c.x) + square(y - c.y)) / square(c.size));
  level = 0.85f * level / (1 + 0.5f * level);
  return warm(level, {1.0f, 0.30f + 0.18f * std::min(1.0f, level), 0.02f});
}

Rgb candle(const Pal &, float t, int x, int y) {
  const float aside = x - 9.5f;
  if (y >= 14 && std::fabs(aside) < 2) return warm(0.42f - 0.04f * (y - 14), {1.0f, 0.62f, 0.25f});
  const float height = 6.0f + 0.4f * fsin(kTau * (t + 0.4f));
  const float up = (13.5f - y) / height;
  const float centre = 9.5f + 0.4f * fsin(kTau * t) * std::max(0.0f, up);
  float flame = 0;
  if (up > -0.1f) {
    const float width = 2.3f * std::sqrt(std::max(0.05f, up + 0.15f)) * std::max(0.12f, 1.25f - up);
    flame = bell((x - centre) / width) / (1 + fexp((up - 1.1f) * 5));
  }
  const float glow = (0.26f + 0.03f * fsin(kTau * t)) * bell(fhypot(aside, y - 11.0f) / 7.5f);
  return warm(std::max(glow, flame * 0.95f), {1.0f, 0.50f + 0.08f * flame, 0.08f + 0.10f * flame});
}

Rgb breath(const Pal &, float t, int x, int y) {
  const float distance = fhypot(x - 9.5f, y - 9.5f) / 13.5f;
  return warm((0.30f + 0.45f * swing(t)) * (1.05f - 0.75f * distance), {1.0f, 0.46f - 0.12f * distance, 0.10f - 0.06f * distance});
}

Rgb fireflies(const Pal &, float t, int x, int y) {
  float level = 0.05f;
  for (const Spot &f : kFlies) {  // here size is the phase of the path
    const float dx = x - (f.x + 0.5f * fsin(kTau * (t + f.size))), dy = y - (f.y + 0.4f * fcos(kTau * (t + f.phase)));
    level += 0.56f * swing(t + f.phase) * fexp(-(dx * dx + dy * dy) / 2.2f);
  }
  return warm(level, {1.0f, 0.60f, 0.10f});
}

Rgb sunset(const Pal &, float t, int x, int y) {
  const float drift = fsin(kTau * (x / 20.0f + t));
  const float light = bell((y - 13 - 0.8f * drift) / 6.5f) * (0.62f + 0.12f * drift);
  const float level = std::min(1.0f, light + 0.30f * bell(fhypot(x - 9.5f, y - 12.5f) / 3.6f));
  return warm(level, {1.0f, 0.26f + 0.30f * level, 0.03f + 0.08f * level});
}

Rgb warm_spiral(const Pal &, float t, int x, int y) {
  return warm(0.16f + 0.55f * square(0.5f + 0.5f * fcos(kTau * (x / kN + y / 20.0f - t))), {1.0f, 0.45f, 0.08f});
}

Rgb warm_wave(const Pal &, float t, int x, int y) {
  return warm(0.14f + 0.50f * swing(t + y / 20.0f + 0.05f * fsin(kTau * x / kN)), {1.0f, 0.34f + 0.012f * (kN - y), 0.05f});
}

}  // namespace

const GalleryEffect kPictures[] = {
    {"snow", snow, 2, false, false},
    {"aurora", aurora, 3, false, false},
    {"garland", garland, 2, false, false},
    {"tree", tree, 2, false, false},
    {"fireworks", fireworks, 2, false, false},
    {"stars", stars, 3, false, false},
    {"spiral", tree_spiral, 2, false, false},
    {"snowfall", snowfall, 2, false, false},
    {"baubles", baubles, 3, false, false},
    {"rise", tree_rise, 2, false, false},
    {"twinkle", warm_twinkle, 3, false, false},
    {"embers", embers, 4, false, true},
    {"candle", candle, 3, false, true},
    {"breath", breath, 4, false, true},
    {"fireflies", fireflies, 5, false, true},
    {"sunset", sunset, 5, false, true},
    {"warm_spiral", warm_spiral, 5, false, true},
    {"warm_wave", warm_wave, 5, false, true},
};
const uint8_t kPictureCount = sizeof(kPictures) / sizeof(kPictures[0]);

}  // namespace gallery
}  // namespace notamesh
