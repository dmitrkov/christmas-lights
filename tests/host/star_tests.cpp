// Star tests, for both layouts: colors, symmetry of the rays, paths of the lights, smoothness, "Demo", corner cases.
#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>
#include <vector>

#include "check.h"
#include "star.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

constexpr uint8_t kCenter = 0, kRing = 1, kTips = 7;
constexpr StarEffect kEffects[kStarEffectCount] = {
    StarEffect::kTwinkle, StarEffect::kBeam,    StarEffect::kComet, StarEffect::kWaves,  StarEffect::kBurst,
    StarEffect::kFrost,   StarEffect::kEmber,   StarEffect::kStroke, StarEffect::kOutline, StarEffect::kCarousel,
    StarEffect::kSwirl,   StarEffect::kFlower,  StarEffect::kHeartbeat, StarEffect::kRocket, StarEffect::kMeteor};
// The largest channel change per frame for every effect: the eye sees a sharper one as a flash. Sparks, the firework and
// the falling stars are sharper.
constexpr int kMaxStep[kStarEffectCount] = {10, 22, 22, 10, 45, 55, 20, 22, 22, 12, 15, 12, 45, 60, 60};

const std::vector<CRGB> kWhite = {CRGB(0xFFFFFF)};
const std::vector<CRGB> kChristmas = {CRGB(0xE60000), CRGB(0x00AA14), CRGB(0xFFAA28)};

using Frame = std::array<CRGB, kStarPixels>;

StarRing g_ring = StarRing::kNotches;  // the layout under test

int max_step(const Frame &a, const Frame &b) {
  int m = 0;
  for (uint8_t i = 0; i < kStarPixels; i++)
    for (uint8_t c = 0; c < 3; c++) m = std::max(m, std::abs(int(a[i][c]) - int(b[i][c])));
  return m;
}

struct Rig {
  Star s;
  uint32_t t;
  Rig(StarEffect effect, const std::vector<CRGB> &colors, uint32_t start_ms = 0) : t(start_ms) {
    s.set_ring(g_ring);
    s.set_colors(colors);
    s.select(effect);
    s.begin(4832, t);
  }
  bool frame() {
    t += kStarFrameMs;
    return s.tick(t);
  }
  void run(uint32_t ms) {
    for (uint32_t i = 0; i < ms / kStarFrameMs; i++) frame();
  }
  Frame copy() const {
    Frame f;
    std::copy(s.leds(), s.leds() + kStarPixels, f.begin());
    return f;
  }
  int worst_step(uint32_t ms) {
    int worst = 0;
    Frame prev = copy();
    for (uint32_t i = 0; i < ms / kStarFrameMs; i++) {
      frame();
      const Frame cur = copy();
      worst = std::max(worst, max_step(prev, cur));
      prev = cur;
    }
    return worst;
  }
};

void test_parse_accepts_hex_list() {
  std::string rejected;
  const auto c = parse_colors(" #0a28C8, 3C96FF ,C8E6FF", &rejected);
  CHECK(rejected.empty());
  CHECK(c.size() == 3);
  CHECK(c.size() == 3 && c[0] == CRGB(0x0A28C8) && c[1] == CRGB(0x3C96FF) && c[2] == CRGB(0xC8E6FF));
}

void test_parse_rejects_garbage() {
  std::string rejected;
  const auto c = parse_colors("FF0000,red,12345,1234567,,GG0000,00FF00", &rejected);
  CHECK(c.size() == 2);
  CHECK(rejected == "red,12345,1234567,GG0000");
  CHECK(parse_colors("", nullptr).empty());
  CHECK(parse_colors("#", nullptr).empty());
}

void test_parse_keeps_seven_colors() {
  std::string rejected;
  const auto c = parse_colors("010000,020000,030000,040000,050000,060000,070000,080000", &rejected);
  CHECK(c.size() == kMaxColors);
  CHECK(rejected == "080000");
}

void test_empty_colors_keep_previous() {
  Rig r(StarEffect::kWaves, kWhite);
  r.s.set_colors({});
  r.run(5000);
  const CRGB p = r.s.leds()[kCenter];
  CHECK(p.r > 0 && p.r == p.g && p.g == p.b);
}

void test_radial_effects_treat_all_rays_equally() {
  for (StarEffect e : {StarEffect::kWaves, StarEffect::kBurst, StarEffect::kFlower, StarEffect::kHeartbeat}) {
    Rig r(e, kChristmas);
    bool equal = true, lit = false;
    for (int f = 0; f < 1500; f++) {
      r.frame();
      const CRGB *p = r.s.leds();
      for (uint8_t k = 1; k < 5; k++) equal = equal && p[kTips + k] == p[kTips] && p[kRing + k] == p[kRing];
      lit = lit || p[kTips].r > 100;
    }
    CHECK(equal);
    CHECK(lit);
  }
}

void test_burst_goes_from_center_to_tips() {
  Rig r(StarEffect::kBurst, kWhite);
  r.run(kStarFadeMs + 1000);
  // The moment when every zone gets to its maximum after the center was dim.
  for (int f = 0; f < 200 && r.s.leds()[kCenter].r > 30; f++) r.frame();
  uint32_t center = 0, ring = 0, tips = 0;
  for (int f = 0; f < 130 && tips == 0; f++) {
    if (!r.frame()) break;
    const CRGB *p = r.s.leds();
    if (center == 0 && p[kCenter].r > 200) center = r.t;
    if (ring == 0 && center != 0 && p[kRing].r > 200) ring = r.t;
    if (tips == 0 && ring != 0 && p[kTips].r > 200) tips = r.t;
  }
  CHECK(center != 0 && center < ring && ring < tips);
}

void test_beam_and_comet_turn_clockwise() {
  for (StarEffect e : {StarEffect::kBeam, StarEffect::kComet}) {
    Rig r(e, kWhite);
    r.run(kStarFadeMs + 1000);
    int previous = -1, turns = 0;
    bool clockwise = true;
    for (int f = 0; f < 1500; f++) {
      r.frame();
      const CRGB *tips = r.s.leds() + kTips;
      const int best = std::max_element(tips, tips + 5, [](const CRGB &a, const CRGB &b) { return a.r < b.r; }) - tips;
      if (previous >= 0 && best != previous) {
        clockwise = clockwise && best == (previous + 1) % 5;
        turns++;
      }
      previous = best;
    }
    CHECK(clockwise);
    CHECK(turns >= 40);  // 30 s: at least eight laps
  }
}

// The order in which the points of path become the brightest (the middle of a flash), after the crossfade.
std::vector<int> peak_order(StarEffect effect, const std::vector<uint8_t> &path, int frames) {
  Rig r(effect, kWhite);
  r.run(kStarFadeMs + 1000);
  std::vector<int> order;
  for (int f = 0; f < frames; f++) {
    r.frame();
    int best = 0;
    for (size_t k = 1; k < path.size(); k++)
      if (r.s.leds()[path[k]].r > r.s.leds()[path[best]].r) best = k;
    if (r.s.leds()[path[best]].r > 230 && (order.empty() || order.back() != best)) order.push_back(best);
  }
  return order;
}

bool steps_by(const std::vector<int> &order, int step, int size) {
  for (size_t k = 1; k < order.size(); k++)
    if (order[k] != (order[k - 1] + step + size) % size) return false;
  return true;
}

const std::vector<uint8_t> kTipPath = {7, 8, 9, 10, 11};
const std::vector<uint8_t> kRingPath = {1, 2, 3, 4, 5};

void test_stroke_draws_star_without_lifting() {
  const auto order = peak_order(StarEffect::kStroke, kTipPath, 1500);
  CHECK(order.size() >= 25);
  CHECK(steps_by(order, 2, 5));  // every second tip: top → lower right → left → right → lower left
  // The full path from the top tip: between two tips there are two valleys, or the ring point the line passes.
  const std::vector<uint8_t> path = g_ring == StarRing::kNotches
                                        ? std::vector<uint8_t>{7, 2, 3, 9, 4, 5, 11, 1, 2, 8, 3, 4, 10, 5, 1}
                                        : std::vector<uint8_t>{7, 2, 9, 4, 11, 1, 8, 3, 10, 5};
  Rig r(StarEffect::kStroke, kWhite);
  r.run(kStarFadeMs + 1000);
  for (int f = 0; f < 400 && r.s.leds()[7].r < 250; f++) r.frame();
  size_t at = 1;
  for (int f = 0; f < 240 && at < path.size(); f++) {
    r.frame();
    if (r.s.leds()[path[at]].r > 240) at++;
  }
  CHECK(at == path.size());
}

void test_outline_has_two_lights_on_opposite_sides() {
  // Tip, valley, tip… With the ring on the rays, the base of the ray just passed takes the place of the valley.
  const std::vector<uint8_t> path = g_ring == StarRing::kNotches ? std::vector<uint8_t>{7, 2, 8, 3, 9, 4, 10, 5, 11, 1}
                                                                 : std::vector<uint8_t>{7, 1, 8, 2, 9, 3, 10, 4, 11, 5};
  Rig r(StarEffect::kOutline, kWhite);
  r.run(kStarFadeMs + 1000);
  bool paired = true;
  std::vector<int> order;
  for (int f = 0; f < 1500; f++) {
    r.frame();
    const CRGB *p = r.s.leds();
    int best = 0;
    for (int k = 0; k < 5; k++) {
      paired = paired && std::abs(int(p[path[k]].r) - int(p[path[k + 5]].r)) <= 1;
      if (p[path[k]].r > p[path[best]].r) best = k;
    }
    if (order.empty() || order.back() != best) order.push_back(best);
  }
  CHECK(paired);
  CHECK(order.size() >= 60 && steps_by(order, 1, 5));
}

void test_carousel_rings_turn_in_opposite_directions() {
  const auto tips = peak_order(StarEffect::kCarousel, kTipPath, 1500);
  const auto ring = peak_order(StarEffect::kCarousel, kRingPath, 1500);
  CHECK(tips.size() >= 30 && steps_by(tips, 1, 5));
  CHECK(ring.size() >= 30 && steps_by(ring, -1, 5));
}

void test_swirl_colors_turn_clockwise() {
  Rig r(StarEffect::kSwirl, {CRGB(0xFF0000), CRGB(0x000000)});
  r.run(kStarFadeMs + 1000);
  std::vector<int> order;
  for (int f = 0; f < 1500; f++) {
    r.frame();
    const CRGB *tips = r.s.leds() + kTips;
    const int best = std::max_element(tips, tips + 5, [](const CRGB &a, const CRGB &b) { return a.r < b.r; }) - tips;
    if (order.empty() || order.back() != best) order.push_back(best);
  }
  CHECK(order.size() >= 20);
  int forward = 0;
  for (size_t k = 1; k < order.size(); k++) forward += order[k] == (order[k - 1] + 1) % 5;
  CHECK(forward * 10 >= int(order.size() - 1) * 9);
}

void test_flower_opens_from_center_and_closes_back() {
  Rig r(StarEffect::kFlower, kWhite);
  r.run(kStarFadeMs + 100);
  bool nested = true, opened = false, closed = false;
  for (int f = 0; f < 1500; f++) {
    r.frame();
    const CRGB *p = r.s.leds();
    nested = nested && p[kCenter].r >= p[kRing].r && p[kRing].r >= p[kTips].r;  // a petal is never lit without the core
    opened = opened || p[kTips].r > 250;
    closed = closed || (p[kRing].r < 30 && p[kCenter].r > 100);
  }
  CHECK(nested && opened && closed);
}

void test_heartbeat_has_double_beat() {
  Rig r(StarEffect::kHeartbeat, kWhite);
  r.run(kStarFadeMs + 100);
  int strong = 0, soft = 0, before = 0, last = 0;
  for (int f = 0; f < 750; f++) {  // 15 s
    r.frame();
    const int now = r.s.leds()[kCenter].r;
    if (last > before && last >= now && last > 100) (last > 230 ? strong : soft)++;
    if (now != last) before = last;
    last = now;
  }
  CHECK(strong >= 9 && strong <= 11);
  CHECK(std::abs(strong - soft) <= 1);
}

void test_rocket_climbs_then_explodes() {
  Rig r(StarEffect::kRocket, kWhite);
  r.run(kStarFadeMs + 1000);
  constexpr uint8_t kHolder = 6, kBottomRing = 4;
  auto first_bright = [&r](uint8_t i, int limit, int level = 230) {
    for (int f = 0; f < limit; f++) {
      r.frame();
      if (r.s.leds()[i].r > level) return r.t;
    }
    return 0u;
  };
  auto dark = [&r] { return std::all_of(r.s.leds(), r.s.leds() + kStarPixels, [](const CRGB &p) { return p.r < 30; }); };
  for (int f = 0; f < 400 && !dark(); f++) r.frame();  // the explosion is over, a new start is next
  const uint32_t start = first_bright(kHolder, 200);
  CHECK(start != 0 && r.s.leds()[kTips].r < 60 && r.s.leds()[kRing].r < 60);
  const uint32_t low = first_bright(kBottomRing, 30), middle = first_bright(kCenter, 30);
  const uint32_t top = first_bright(kTips, 60, 150);  // the tips crackle, so they may not get to full brightness
  CHECK(start < low && low < middle && middle < top);
}

// The ring on the rays: a star falls along its own ray, and the spark of the firework passes both lower rays.
void test_ring_on_rays_follows_its_own_ray() {
  Rig beam(StarEffect::kBeam, kWhite);  // brightness only; the colors of the ring and the tips differ
  bool together = true;
  for (int f = 0; f < 1500; f++) {
    beam.frame();
    for (int k = 0; k < 5; k++) together = together && beam.s.leds()[kRing + k] == beam.s.leds()[kTips + k];
  }
  CHECK(together);

  Rig fall(StarEffect::kMeteor, kWhite);
  fall.run(kStarFadeMs + 100);
  int ray = -1, own = 0, alien = 0;
  for (int f = 0; f < 3000; f++) {
    fall.frame();
    const CRGB *p = fall.s.leds();
    for (int k = 0; k < 5; k++)
      if (p[kTips + k].r > 230) ray = k;
    for (int k = 0; k < 5 && ray >= 0; k++)
      if (p[kRing + k].r > 230) (k == ray ? own : alien)++;
  }
  CHECK(own > 100);
  CHECK(alien == 0);

  Rig rocket(StarEffect::kRocket, kWhite);
  bool pair = false;
  for (int f = 0; f < 600; f++) {
    rocket.frame();
    const CRGB *p = rocket.s.leds();
    pair = pair || (p[3].r > 230 && p[3] == p[4] && p[1].r < 60 && p[kTips].r < 60);
  }
  CHECK(pair);
}

void test_meteors_fall_from_one_tip_to_center() {
  Rig r(StarEffect::kMeteor, kWhite);
  r.run(kStarFadeMs + 100);
  std::array<bool, 5> used{};
  bool single = true;
  int falls = 0, reached = 0;
  bool lit = false, waiting = false;
  for (int f = 0; f < 3000; f++) {
    r.frame();
    const CRGB *p = r.s.leds();
    int bright = 0, tip = -1;
    for (int k = 0; k < 5; k++)
      if (p[kTips + k].r > 230) bright++, tip = k;
    single = single && bright <= 1;
    if (bright == 1 && !lit) falls++, used[tip] = true, waiting = true;
    lit = bright == 1;
    if (waiting && p[kCenter].r > 230) reached++, waiting = false;
  }
  CHECK(single);
  CHECK(falls >= 45 && std::abs(falls - reached) <= 1);
  CHECK(std::count(used.begin(), used.end(), true) == 5);
}

void test_frost_sparks_are_white_on_any_theme() {
  Rig r(StarEffect::kFrost, {CRGB(0xE60000)});
  r.run(kStarFadeMs + 100);
  int sparks = 0, crowded = 0;
  for (int f = 0; f < 3000; f++) {
    r.frame();
    int white = 0;
    for (uint8_t i = 0; i < kStarPixels; i++) white += r.s.leds()[i].g > 200;
    sparks += white > 0;
    crowded += white > 6;
  }
  CHECK(sparks > 300);
  CHECK(crowded == 0);  // single sparks, not a flash of the whole star
}

void test_shape_stays_visible_and_reaches_full_brightness() {
  for (StarEffect e : kEffects) {
    Rig r(e, kWhite);
    r.run(kStarFadeMs + 100);
    int low = 255, high = 0;
    for (int f = 0; f < 3000; f++) {
      r.frame();
      for (uint8_t i = 0; i < kStarPixels; i++) {
        low = std::min<int>(low, r.s.leds()[i].r);
        high = std::max<int>(high, r.s.leds()[i].r);
      }
    }
    CHECK(low >= 25);
    CHECK(high >= 250);
  }
}

void test_single_color_still_moves() {
  for (StarEffect e : kEffects) {
    Rig r(e, kWhite);
    r.run(kStarFadeMs + 100);
    int low = 255, high = 0;
    for (int f = 0; f < 1500; f++) {
      r.frame();
      low = std::min<int>(low, r.s.leds()[kTips].r);
      high = std::max<int>(high, r.s.leds()[kTips].r);
    }
    CHECK(high - low >= 60);
  }
}

void test_every_theme_color_is_shown() {
  for (StarEffect e : kEffects) {
    Rig r(e, kChristmas);
    r.run(kStarFadeMs + 100);
    bool red = false, green = false, gold = false;
    for (int f = 0; f < 3000; f++) {
      r.frame();
      const CRGB p = r.s.leds()[kTips];
      red = red || (p.r > 60 && p.g * 8 < p.r);
      green = green || (p.g > 40 && p.r * 8 < p.g);
      gold = gold || (p.r > 60 && p.g * 10 > p.r * 6 && p.g * 10 < p.r * 8);
    }
    CHECK(red && green && gold);
  }
}

// The lights below the star show all the theme colors at once, so the whole star must not have just one of them.
void test_theme_colors_are_shown_together() {
  const std::vector<CRGB> red_blue = {CRGB(0xFF0000), CRGB(0x0000FF)};
  for (StarEffect e : {StarEffect::kBeam, StarEffect::kBurst, StarEffect::kFlower, StarEffect::kHeartbeat, StarEffect::kRocket,
                       StarEffect::kMeteor}) {
    Rig r(e, red_blue);
    r.run(kStarFadeMs + 100);
    int single = 0;
    for (int f = 0; f < 3000; f++) {
      r.frame();
      int red = 0, blue = 0;
      for (uint8_t i = 0; i < kStarPixels; i++) red += r.s.leds()[i].r, blue += r.s.leds()[i].b;
      single += std::max(red, blue) * 10 > (red + blue) * 9;
    }
    CHECK(single < 3000 / 5);
  }
}

void test_no_jumps_inside_effect() {
  for (uint8_t e = 0; e < kStarEffectCount; e++) {
    Rig r(kEffects[e], kChristmas);
    CHECK(r.worst_step(60000) <= kMaxStep[e]);
  }
}

// HA sends the colors, and the effect a moment later: this must be one crossfade without a flash.
void test_no_jumps_when_theme_changes() {
  for (uint8_t from = 0; from < kStarEffectCount; from++)
    for (uint8_t to = 0; to < kStarEffectCount; to++) {
      Rig r(kEffects[from], kChristmas);
      r.run(5000);
      const Frame before = r.copy();
      r.s.set_colors({CRGB(0x0032FF), CRGB(0xFFFFFF)});
      r.s.select(kEffects[to]);
      r.frame();
      CHECK(max_step(before, r.copy()) <= 4);
      CHECK(r.worst_step(kStarFadeMs + 1000) <= kMaxStep[to] + 4);
    }
}

// "Smooth transitions" is off: new colors and a new effect come at once, also in the middle of a crossfade.
void test_without_smooth_changes_at_once() {
  Rig a(StarEffect::kBeam, kChristmas), b(StarEffect::kWaves, kWhite);
  a.run(5000);
  b.run(5000);
  a.s.set_smooth(false);
  a.s.set_colors(kWhite);
  a.s.select(StarEffect::kWaves);
  a.frame();
  b.frame();
  CHECK(max_step(a.copy(), b.copy()) == 0);

  a.s.set_smooth(true);
  a.s.select(StarEffect::kBeam);
  a.run(1000);
  a.s.set_smooth(false);
  Rig c(StarEffect::kBeam, kWhite);
  c.run(6020);
  a.frame();
  c.frame();
  CHECK(max_step(a.copy(), c.copy()) == 0);
}

void test_selecting_same_effect_changes_nothing() {
  Rig a(StarEffect::kDemo, kChristmas), b(StarEffect::kDemo, kChristmas);
  // An automation may select "Demo" again and again: the star must not start from the beginning.
  bool same = true, left_first = false;
  for (int i = 0; i < 3; i++) {
    a.run(kStarDemoMs);
    b.run(kStarDemoMs);
    a.s.select(StarEffect::kDemo);
    same = same && max_step(a.copy(), b.copy()) == 0;
    left_first = left_first || a.s.current_effect() != kEffects[0];
  }
  CHECK(same);
  CHECK(left_first);
}

void test_demo_goes_through_all_effects() {
  Rig r(StarEffect::kDemo, kChristmas);
  std::vector<StarEffect> seen;
  for (uint32_t i = 0; i < (kStarEffectCount + 1) * kStarDemoMs / kStarFrameMs - 10; i++) {
    r.frame();
    if (seen.empty() || seen.back() != r.s.current_effect()) seen.push_back(r.s.current_effect());
  }
  CHECK(seen.size() == kStarEffectCount + 1);
  for (size_t i = 0; i < seen.size(); i++) CHECK(seen[i] == kEffects[i % kStarEffectCount]);
  r.s.select(StarEffect::kBeam);
  r.run(2 * kStarDemoMs);
  CHECK(r.s.current_effect() == StarEffect::kBeam);
}

void test_starts_from_dark_and_lights_up() {
  Rig r(StarEffect::kTwinkle, kWhite);
  r.frame();
  int first = 0;
  for (uint8_t i = 0; i < kStarPixels; i++) first = std::max<int>(first, r.s.leds()[i].r);
  CHECK(first <= 4);
  r.run(kStarFadeMs);
  bool lit = true;
  for (uint8_t i = 0; i < kStarPixels; i++) lit = lit && r.s.leds()[i].r >= 25;
  CHECK(lit);
}

void test_frame_rate_is_limited() {
  Rig r(StarEffect::kWaves, kWhite);
  CHECK(r.frame());
  CHECK(!r.s.tick(r.t + kStarFrameMs - 1));
  CHECK(r.s.tick(r.t + kStarFrameMs));
}

void test_long_stall_slows_instead_of_jumping() {
  for (uint8_t e = 0; e < kStarEffectCount; e++) {
    Rig r(kEffects[e], kChristmas);
    r.run(7000);
    const Frame before = r.copy();
    CHECK(r.s.tick(r.t + 30000));
    CHECK(max_step(before, r.copy()) <= 5 * kMaxStep[e]);  // like 100 ms, not 30 s
  }
}

void test_survives_millis_overflow() {
  for (uint8_t e = 0; e < kStarEffectCount; e++) {
    Rig r(kEffects[e], kWhite, UINT32_MAX - 5000);
    r.run(4000);
    r.run(2000);  // the counter has passed zero
    const int step = r.worst_step(8000);
    CHECK(step > 0 && step <= kMaxStep[e]);
  }
}

void run_effect_tests() {
  RUN(test_empty_colors_keep_previous);
  RUN(test_radial_effects_treat_all_rays_equally);
  RUN(test_stroke_draws_star_without_lifting);
  RUN(test_outline_has_two_lights_on_opposite_sides);
  RUN(test_carousel_rings_turn_in_opposite_directions);
  RUN(test_swirl_colors_turn_clockwise);
  RUN(test_flower_opens_from_center_and_closes_back);
  RUN(test_heartbeat_has_double_beat);
  RUN(test_rocket_climbs_then_explodes);
  RUN(test_meteors_fall_from_one_tip_to_center);
  RUN(test_frost_sparks_are_white_on_any_theme);
  RUN(test_burst_goes_from_center_to_tips);
  RUN(test_beam_and_comet_turn_clockwise);
  RUN(test_shape_stays_visible_and_reaches_full_brightness);
  RUN(test_single_color_still_moves);
  RUN(test_every_theme_color_is_shown);
  RUN(test_theme_colors_are_shown_together);
  RUN(test_no_jumps_inside_effect);
  RUN(test_no_jumps_when_theme_changes);
  RUN(test_without_smooth_changes_at_once);
  RUN(test_selecting_same_effect_changes_nothing);
  RUN(test_demo_goes_through_all_effects);
  RUN(test_starts_from_dark_and_lights_up);
  RUN(test_frame_rate_is_limited);
  RUN(test_long_stall_slows_instead_of_jumping);
  RUN(test_survives_millis_overflow);
}

}  // namespace

int main() {
  RUN(test_parse_accepts_hex_list);
  RUN(test_parse_rejects_garbage);
  RUN(test_parse_keeps_seven_colors);
  run_effect_tests();
  g_ring = StarRing::kRays;
  run_effect_tests();
  RUN(test_ring_on_rays_follows_its_own_ray);
  return TEST_EXIT_CODE();
}
