// Patterns that work in any palette. The formulas are from gallery_patterns.py of the fork, in the same order.
#include <algorithm>
#include <cmath>

#include "fast_math.h"
#include "gallery_effects.h"
#include "gallery_tables.h"

namespace notamesh {
namespace gallery {
namespace {

using Pal = GalleryPalette;

float square(float v) { return v * v; }
float bell(float v) { return fexp(-v * v); }
float around(int x) { return kTau * x / kSize; }
constexpr float kN = kSize;
// The grid and the frames fall exactly on the edges of the bars; the margin keeps a float error from moving a dot over.
constexpr float kNudge = 1e-5f;

Rgb spiral(const Pal &p, float t, int x, int y) {
  const float turn = frac(x / kN + y / 10.0f - t) * 2;
  const float near = std::min(frac(turn), 1 - frac(turn));
  return lighter(p.pick(static_cast<int>(turn + 0.5f) % 2, bell(near / 0.17f)), p.pick(2, 0.16f));
}

Rgb rise(const Pal &p, float t, int x, int y) {
  return p.at(y / 22.0f + t + 0.04f * fsin(around(x)), 0.55f + 0.45f * swing(2 * (y / kN + t)));
}

Rgb drops(const Pal &p, float t, int x, int y) {
  Rgb out = p.pick(0, 0.10f);
  for (const Drop &d : kDrops) {
    if (d.column != x) continue;
    const float behind = wrap(d.start + kN * t - y);
    if (behind < 6) out = lighter(out, p.pick(d.color, fpow(1 - behind / 6, 1.5f)));
  }
  return out;
}

Rgb twinkle(const Pal &p, float t, int x, int y) {
  const Rgb base = p.pick(0, 0.12f);
  for (const Lamp &l : kLamps)
    if (l.column == x && l.row == y) return lighter(base, p.pick(l.color, square(swing(l.turns * t + l.phase))));
  return base;
}

Rgb plasma(const Pal &p, float t, int x, int y) {
  const float a = around(x);
  const float value = fsin(a + kTau * t) + fsin(kTau * y / 14 - kTau * t) + fsin(2 * a - kTau * y / 25 + kTau * t);
  return p.at(value / 5, 0.60f + 0.40f * fsin(value * 2.2f));
}

Rgb rings(const Pal &p, float t, int, int y) {
  const float down = y / kN - t;
  return p.at(down, 0.10f + 0.90f * square(swing(3 * down)));
}

Rgb diamonds(const Pal &p, float t, int x, int y) {
  const float d = std::fabs(x % 10 - 4.5f) + std::fabs(10 * frac((y + kN * t) / 10) - 5);
  return p.at(d / 10 + t, 0.15f + 0.85f * std::max(0.0f, fcos(d / 10 * kTau)));
}

Rgb candy(const Pal &p, float t, int x, int y) {
  const float place = frac(2 * x / kN + y / 12.0f - t + kNudge) * p.count();
  const float edge = std::min(frac(place), 1 - frac(place));
  return p.pick(static_cast<int>(place), 0.45f + 0.55f * std::min(1.0f, edge * 5));
}

Rgb comets(const Pal &p, float t, int x, int y) {
  Rgb out = p.pick(2, 0.22f);
  for (int comet = 0; comet < 4; comet++)
    for (int lap = -1; lap < 3; lap++) {
      // The comet goes down a spiral: how far its head is ahead of this dot
      const float along = (x / kN + lap) / 2;
      const float aside = std::fabs(y - along * kN);
      if (aside >= 1.6f) continue;
      const float behind = frac(t + comet / 4.0f - along + kNudge);
      if (behind < 0.35f) out = lighter(out, p.pick(comet, square(1 - behind / 0.35f) * (1 - aside / 2)));
    }
  return out;
}

Rgb toward_white(const Rgb &c, float white) {
  return {c.r + (1 - c.r) * white, c.g + (1 - c.g) * white, c.b + (1 - c.b) * white};
}

Rgb sparks(const Pal &p, float t, int x, int y) {
  const Rgb base = p.at(y / 40.0f + x / kN + t, 0.45f);
  for (const Cell &c : kSparks) {
    if (c.column != x || c.row != y) continue;
    const float age = frac(t - c.phase);
    return age < 0.3f ? toward_white(base, 1 - age / 0.3f) : base;
  }
  return base;
}

Rgb flames(const Pal &p, float t, int x, int y) {
  const float a = around(x), up = (kN - y) / kN;
  const float tongue = 0.78f + 0.14f * fsin(2 * a + kTau * t) + 0.12f * fsin(3 * a - kTau * 2 * t);
  const float flicker = 0.10f * fsin(kTau * (3 * t + y / 6.0f) + 4 * a);
  const float heat = std::max(0.0f, std::min(1.0f, (tongue - up) * 1.5f + flicker + 0.15f));
  const float place = heat * (p.count() - 1);
  const int index = std::min(static_cast<int>(place), p.count() - 2);
  const float part = place - index, level = 0.32f + 0.68f * std::min(1.0f, heat * 2);
  const Rgb c = p.pick(index), d = p.pick(index + 1);
  return scaled({c.r + (d.r - c.r) * part, c.g + (d.g - c.g) * part, c.b + (d.b - c.b) * part}, level);
}

Rgb sky(const Pal &p, float t, int x, int y) {
  const float a = around(x);
  const float fold = fsin(a + kTau * t) + 0.6f * fsin(3 * a - kTau * t);
  return p.at(y / 30.0f + 0.16f * fold, 0.38f + 0.62f * swing(0.45f * fold + y / 34.0f));
}

Rgb bursts(const Pal &p, float t, int x, int y) {
  static constexpr struct {
    int x, y;
    float start;
  } kCentres[] = {{3, 5, 0.0f}, {10, 11, 0.25f}, {16, 6, 0.5f}, {6, 15, 0.75f}};
  Rgb out = p.pick(2, 0.22f);
  for (int i = 0; i < 4; i++) {
    const float age = frac(t - kCentres[i].start);
    if (age >= 0.7f) continue;
    const float life = age / 0.7f;
    const float radius = fhypot(ring(x, kCentres[i].x), static_cast<float>(y - kCentres[i].y));
    const float front = bell((radius - 8 * std::sqrt(life)) / 1.4f) * (1 - life);
    const float core = life < 0.25f ? (1 - life * 4) * bell(radius / 1.5f) : 0.0f;
    out = lighter(out, p.pick(i, std::min(1.0f, 1.4f * std::max(front, core))));
  }
  return out;
}

Rgb bars(const Pal &p, float t, int x, int y) {
  const Bar &bar = kBars[x / 2];
  const float height = kN * (0.35f + 0.35f * swing(2 * t + bar.a) + 0.30f * swing(3 * t + bar.b));
  const float up = kN - y;
  return p.at(up / 26 + x / kN, up <= height ? 1.0f : 0.30f);
}

Rgb zigzag(const Pal &p, float t, int x, int y) {
  const float place = (y + std::abs(x % 10 - 5) * 0.8f) / kN + t;
  return p.at(place, 0.20f + 0.80f * fpow(swing(3 * place), 1.5f));
}

// Waves for trees: around, down and up, rain on every string. The crest is wide, the trough is dark but not black.
float swell(float turn) { return 0.14f + 0.86f * fpow(swing(turn), 1.6f); }
// How low a tilted ring hangs on this string
float tilt(int x) { return 0.17f * fsin(around(x)); }

Rgb waves_around(const Pal &p, float t, int x, int) { return p.at(x / kN + t, swell(2 * (x / kN - t))); }

Rgb around_slant(const Pal &p, float t, int x, int y) {
  const float place = x / kN + y / 26.0f - t;
  return p.at(place, swell(2 * place));
}

Rgb around_cross(const Pal &p, float t, int x, int y) {
  return lighter(p.at(t, swell(2 * (x / kN + y / 30.0f - t))), p.at(t + 0.5f, swell(2 * (x / kN - y / 30.0f + t))));
}

Rgb down(const Pal &p, float t, int, int y) { return p.at(y / kN - t, swell(2 * (y / kN - t))); }
Rgb up(const Pal &p, float t, int, int y) { return p.at(y / kN + t, swell(2 * (y / kN + t))); }

Rgb down_slant(const Pal &p, float t, int x, int y) {
  const float place = y / kN - tilt(x) - t;
  return p.at(place, swell(2 * place));
}

Rgb up_slant(const Pal &p, float t, int x, int y) {
  const float place = y / kN + tilt(x) + t;
  return p.at(place, swell(2 * place));
}

Rgb meet(const Pal &p, float t, int, int y) { return lighter(p.at(t, swell(y / kN - t)), p.at(t + 0.5f, swell(y / kN + t))); }

Rgb colours(const Pal &p, float t, int x, int y) {
  const float a = around(x);
  return p.at(t + y / 60.0f + 0.05f * fsin(a + kTau * t), 0.80f + 0.20f * fsin(a - kTau * 2 * t + y / 4.0f));
}

template<bool kColored> Rgb rain(const Pal &p, float t, int x, int y) {
  Rgb out = p.pick(0, 0.13f);
  for (const RainDrop &d : kRain) {
    if (d.column != x) continue;
    const float age = frac(t - d.start);
    const float behind = age / d.takes * (kN + 7) - y;
    if (age >= d.takes || behind < 0 || behind >= 7) continue;
    const float level = std::min(1.0f, fpow(1 - behind / 7, 1.3f) * 1.35f);
    out = lighter(out, scaled(kColored ? p.pick(d.color) : Rgb{1, 1, 1}, level));
  }
  return out;
}

struct Shower {
  const Meteor *meteors;
  uint8_t count;
  float tail, wide;
  enum { kPlain, kChanging, kCrumbling, kSky } kind;
};

Rgb shower(const Pal &p, float t, int x, int y, const Shower &s) {
  Rgb out = s.kind == Shower::kSky ? p.at(t + x / kN, 0.16f) : p.pick(0, 0.13f);
  if (s.kind == Shower::kSky)
    for (const Cell &c : kMeteorStars)
      if (c.column == x && c.row == y) {
        const float level = 0.55f * fpow(swing(t + c.phase), 3.0f);
        out = lighter(out, {level, level, level});
      }
  // A few meteors take colors from the whole palette, not only the first ones
  const float spread = std::max(1.0f, static_cast<float>(p.count()) / s.count);
  for (int i = 0; i < s.count; i++) {
    const Meteor &m = s.meteors[i];
    const float age = frac(t - m.start);
    const float behind = age / m.takes * (kN + s.tail) - y;
    if (age >= m.takes || behind < 0 || behind >= s.tail) continue;
    const float part = behind / s.tail;
    // The tail narrows to one string
    float near = 1 - ring(x, m.column + m.slant * y) / std::max(1.0f, s.wide * (1 - part));
    if (near <= 0) continue;
    near = std::min(1.0f, 1.5f * near);
    const int color = std::lrint(i * spread);
    if (behind < 1) {  // white-hot head
      const Rgb c = p.pick(color);
      out = lighter(out, scaled({0.25f * c.r + 0.75f, 0.25f * c.g + 0.75f, 0.25f * c.b + 0.75f}, near));
      continue;
    }
    if (s.kind == Shower::kCrumbling && kLasting[y * kSize + x] < 0.25f + 0.6f * part) continue;
    const float level = fpow(1 - part, 1.2f) * near;
    const float n = p.count();
    out = lighter(out, s.kind == Shower::kChanging ? p.at(color / n + part * (n - 1) / n, level) : p.pick(color, level));
  }
  return out;
}

Rgb meteors(const Pal &p, float t, int x, int y) { return shower(p, t, x, y, {kMeteors, 7, 18, 1.2f, Shower::kPlain}); }
Rgb meteors_cross(const Pal &p, float t, int x, int y) { return shower(p, t, x, y, {kMeteorsCross, 8, 18, 1.2f, Shower::kPlain}); }
Rgb meteors_tail(const Pal &p, float t, int x, int y) { return shower(p, t, x, y, {kMeteorsTail, 6, 22, 1.6f, Shower::kChanging}); }
Rgb meteors_storm(const Pal &p, float t, int x, int y) { return shower(p, t, x, y, {kMeteorsStorm, 14, 14, 1.2f, Shower::kPlain}); }
Rgb meteors_big(const Pal &p, float t, int x, int y) { return shower(p, t, x, y, {kMeteorsBig, 4, 20, 2.8f, Shower::kPlain}); }
Rgb meteors_crumble(const Pal &p, float t, int x, int y) {
  return shower(p, t, x, y, {kMeteorsCrumble, 7, 20, 1.2f, Shower::kCrumbling});
}
Rgb meteors_sky(const Pal &p, float t, int x, int y) { return shower(p, t, x, y, {kMeteorsSky, 5, 18, 1.2f, Shower::kSky}); }

// Vibrations: they swing, beat and tremble in place.
constexpr float kPi = kTau / 2;

Rgb vibes_strings(const Pal &p, float t, int x, int y) {
  static constexpr struct {
    int halves, swings;
    float phase;
  } kTones[] = {{1, 2, 0.05f}, {2, 3, 0.3f}, {1, 3, 0.55f}, {3, 4, 0.8f}};
  Rgb out = p.pick(0, 0.13f);
  for (int i = 0; i < 4; i++) {
    const float home = 2 + 5 * i;
    const float shape = fsin(kPi * kTones[i].halves * y / (kSize - 1));
    const float off = ring(x, home + 2.3f * shape * fsin(kTau * (kTones[i].swings * t + kTones[i].phase)));
    // The part of a string that swings looks wide and pale
    const float blur = 0.30f * bell(ring(x, home) / (0.6f + 2 * std::fabs(shape)));
    out = lighter(out, p.pick(i, std::max(blur, bell(off / 0.75f))));
  }
  return out;
}

Rgb vibes_sound(const Pal &p, float t, int x, int y) {
  const float a = around(x);
  const float loud = 0.80f + 0.20f * fsin(kTau * 2 * t + 0.6f);
  const float line = loud * (5.5f * fsin(2 * a - kTau * t) + 3.5f * fsin(3 * a + kTau * 2 * t));
  const float off = y - (kSize - 1) / 2.0f;
  Rgb out = p.at(y / kN + t, std::fabs(off) < std::fabs(line) ? 0.30f : 0.16f);
  out = lighter(out, p.pick(1, 0.6f * bell((off + line) / 1.2f)));
  return lighter(out, p.pick(0, bell((off - line) / 1.3f)));
}

Rgb vibes_ripples(const Pal &p, float t, int x, int y) {
  const float one = fhypot(ring(x, 4), y - 5.0f), two = fhypot(ring(x, 14), y - 14.0f);
  const float value = fsin(kTau * (one / 6 - 2 * t)) + fsin(kTau * (two / 6 - 2 * t));
  return p.at((one + two) / 40 + t, 0.13f + 0.87f * fpow(std::max(0.0f, value / 2), 1.2f));
}

Rgb vibes_bass(const Pal &p, float t, int, int y) {
  static constexpr struct {
    float start, strong;
  } kBeats[] = {{0.02f, 1.0f}, {0.27f, 0.6f}, {0.52f, 1.0f}, {0.77f, 0.6f}};
  const float far = std::fabs(y - (kSize - 1) / 2.0f);
  Rgb out = p.pick(0, 0.13f);
  for (int i = 0; i < 4; i++) {
    const float age = frac(t - kBeats[i].start) / 0.45f;
    if (age >= 1) continue;
    const float front = 11 * fpow(age, 0.7f);
    const float level = kBeats[i].strong * fpow(1 - age, 0.8f) * (far <= front ? 1.0f : bell((far - front) / 1.2f));
    out = lighter(out, p.at(i / 4.0f + far / 24, level));
  }
  return out;
}

Rgb vibes_chladni(const Pal &p, float t, int x, int y) {
  const float a = around(x), b = kPi * y / (kSize - 1);
  const float one = fcos(2 * a) * fcos(3 * b) + 0.35f * fcos(b);
  const float two = fcos(3 * a) * fcos(2 * b) - 0.35f * fcos(4 * b);
  const float value = fcos(kTau * t) * one + fsin(kTau * t) * two;
  return p.at(y / 30.0f + t, 0.13f + 0.87f * bell(value / 0.28f));
}

Rgb vibes_shake(const Pal &p, float t, int x, int y) {
  const float a = around(x);
  const float hard = square(square(fsin(kPi * t)));
  const float place = (y + 2.6f * hard * fsin(2 * a + kTau * 6 * t) + 0.5f * fsin(a + kTau * t)) / 5;
  const float middle = 2 * std::fabs(frac(place) - 0.5f);
  return p.pick(static_cast<int>(std::floor(place)), 0.13f + 0.87f * fpow(1 - square(middle), 1.5f));
}

Rgb vibes_resonance(const Pal &p, float t, int x, int y) {
  const float slant = fsin(around(x)) / 12;
  const float value = fsin(kTau * (y / 4.0f - 3 * t + slant)) + fsin(kTau * (y / 5.0f - 2 * t + slant));
  return p.at(y / kN - t, 0.13f + 0.87f * fpow(std::fabs(value) / 2, 1.3f));
}

}  // namespace

const GalleryEffect kPatterns[] = {
    {"spiral", spiral, 2, false, false},
    {"rise", rise, 2, false, false},
    {"drops", drops, 2, false, false},
    {"twinkle", twinkle, 2, false, false},
    {"plasma", plasma, 2, false, false},
    {"rings", rings, 2, false, false},
    {"diamonds", diamonds, 2, false, false},
    {"candy", candy, 2, false, false},
    {"comets", comets, 2, false, false},
    {"sparks", sparks, 2, false, false},
    {"flames", flames, 2, false, false},
    {"sky", sky, 2, false, false},
    {"bursts", bursts, 2, false, false},
    {"bars", bars, 2, false, false},
    {"zigzag", zigzag, 2, false, false},
    {"around", waves_around, 2, false, false},
    {"around_slant", around_slant, 2, false, false},
    {"around_cross", around_cross, 2, false, false},
    {"down", down, 2, false, false},
    {"up", up, 2, false, false},
    {"down_slant", down_slant, 2, false, false},
    {"up_slant", up_slant, 2, false, false},
    {"meet", meet, 2, false, false},
    {"colours", colours, 2, false, false},
    {"rain", rain<false>, 2, false, false},
    {"rain_colour", rain<true>, 2, false, false},
    // Meteors and vibrations are slower, as in the fork
    {"meteors", meteors, 3, false, false},
    {"meteors_cross", meteors_cross, 3, false, false},
    {"meteors_tail", meteors_tail, 3, false, false},
    {"meteors_storm", meteors_storm, 3, false, false},
    {"meteors_big", meteors_big, 3, false, false},
    {"meteors_crumble", meteors_crumble, 3, false, false},
    {"meteors_sky", meteors_sky, 3, false, false},
    {"vibes_strings", vibes_strings, 3, false, false},
    {"vibes_sound", vibes_sound, 3, false, false},
    {"vibes_ripples", vibes_ripples, 3, false, false},
    {"vibes_bass", vibes_bass, 3, false, false},
    {"vibes_chladni", vibes_chladni, 3, false, false},
    {"vibes_shake", vibes_shake, 3, false, false},
    {"vibes_resonance", vibes_resonance, 3, false, false},
    {"around_flash", waves_around, 2, true, false},
    {"around_slant_flash", around_slant, 2, true, false},
    {"down_flash", down, 2, true, false},
    {"up_flash", up, 2, true, false},
    {"down_slant_flash", down_slant, 2, true, false},
    {"up_slant_flash", up_slant, 2, true, false},
    {"colours_flash", colours, 2, true, false},
    {"rain_flash", rain<false>, 2, true, false},
    {"rain_colour_flash", rain<true>, 2, true, false},
};
const uint8_t kPatternCount = sizeof(kPatterns) / sizeof(kPatterns[0]);

}  // namespace gallery
}  // namespace notamesh
