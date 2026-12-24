// Night light tests: no brightness jumps, warm tones, brightness limit, set of effects, edge cases.
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "check.h"
#include "night.h"

using namespace notamesh;

namespace {

constexpr uint16_t kMax = 300;
constexpr uint16_t kLengths[] = {100, 150, 200, 300};

struct Rig {
  NightLight n;
  uint32_t t = 0;
  std::vector<uint8_t> effects;  // everything the callback published
  Rig(uint16_t leds, uint8_t mask, uint8_t pct, uint32_t start_ms = 0) : t(start_ms) {
    n.set_on_effect_change([this](uint8_t e) { effects.push_back(e); });
    n.set_num_leds(leds);
    n.set_enabled(mask);
    n.set_brightness_pct(pct);
    n.start(kMax, 4832, t);
  }
  bool frame() {
    t += kNightFrameMs;
    return n.tick(t);
  }
  void run(uint32_t ms) {
    for (uint32_t i = 0; i < ms / kNightFrameMs; i++) frame();
  }
  std::vector<nmfl::CRGB> copy() const { return {n.leds(), n.leds() + kMax}; }
  uint32_t sum() const {
    uint32_t s = 0;
    for (uint16_t i = 0; i < kMax; i++) s += n.leds()[i].r + n.leds()[i].g + n.leds()[i].b;
    return s;
  }
};

int max_step(const std::vector<nmfl::CRGB> &a, const std::vector<nmfl::CRGB> &b) {
  int m = 0;
  for (size_t i = 0; i < a.size(); i++)
    for (uint8_t c = 0; c < 3; c++) m = std::max(m, std::abs(int(a[i][c]) - int(b[i][c])));
  return m;
}

// The largest change of a channel per frame during ms, starting with the fade in.
int worst_step(Rig &r, uint32_t ms) {
  int worst = 0;
  auto prev = r.copy();
  for (uint32_t i = 0; i < ms / kNightFrameMs; i++) {
    r.frame();
    auto cur = r.copy();
    worst = std::max(worst, max_step(prev, cur));
    prev = cur;
  }
  return worst;
}

void test_no_strobe_in_every_effect() {
  for (uint16_t len : kLengths)
    for (uint8_t e = 0; e < kNightEffectCount; e++) {
      Rig dim(len, 1 << e, 5);
      CHECK(worst_step(dim, 60000) <= 1);
      Rig bright(len, 1 << e, 30);
      CHECK(worst_step(bright, 60000) <= 3);
    }
}

void test_no_strobe_in_crossfade() {
  for (uint8_t pct : {5, 30}) {
    Rig r(200, 0x1F, pct);
    CHECK(worst_step(r, 5 * kNightEffectTimeMs + 60000) <= (pct == 5 ? 1 : 3));
    CHECK(r.effects.size() == 6);
  }
}

// A warm tone at the lowest levels too: (1,1,0) is already greenish, (1,1,1) is gray.
void test_warm_colors_only() {
  for (uint8_t e = 0; e < kNightEffectCount; e++)
    for (uint8_t pct : {1, 5, 30}) {
      Rig r(200, 1 << e, pct);
      bool warm = true;
      for (int f = 0; f < 1500; f++) {
        r.frame();
        for (uint16_t i = 0; i < 200; i++) {
          const auto &p = r.n.leds()[i];
          warm = warm && p.g * 3 <= p.r * 2 && p.b * 4 <= p.r && p.b <= p.g;
        }
      }
      CHECK(warm);
    }
}

void test_brightness_limit() {
  for (uint8_t e = 0; e < kNightEffectCount; e++)
    for (int pct : {1, 5, 30}) {
      Rig r(200, 1 << e, pct);
      const int limit = (255 * pct + 99) / 100;
      int peak = 0;
      bool lit = true;
      for (int f = 0; f < 1500; f++) {
        r.frame();
        for (uint16_t i = 0; i < 200; i++) peak = std::max<int>(peak, r.n.leds()[i].r);
        if (r.t > 5000) lit = lit && r.sum() > 0;
      }
      CHECK(peak <= limit);
      CHECK(peak * 2 >= limit);  // the effect really reaches the set brightness
      CHECK(lit);
    }
}

void test_brightness_is_clamped() {
  Rig r(200, 1, 100);
  r.run(60000);
  int peak = 0;
  for (uint16_t i = 0; i < 200; i++) peak = std::max<int>(peak, r.n.leds()[i].r);
  CHECK(peak <= 77);  // 30 %
  Rig z(200, 1, 0);
  z.run(10000);
  CHECK(z.sum() > 0);  // 1 %
}

void test_effects_move() {
  for (uint8_t e = 0; e < kNightEffectCount; e++) {
    Rig r(200, 1 << e, 30);
    r.run(10000);
    auto a = r.copy();
    r.run(5000);
    CHECK(max_step(a, r.copy()) >= 5);
  }
}

void test_fades_in_from_black() {
  Rig r(200, 2, 30);
  CHECK(r.sum() == 0);
  r.frame();
  uint32_t first = r.sum();
  r.run(kNightFadeInMs);
  CHECK(first * 10 < r.sum());
}

void test_rotation_enabled_only() {
  Rig r(200, 0b10101, 5);
  r.run(3 * kNightEffectTimeMs + 60000);
  CHECK((r.effects == std::vector<uint8_t>{0, 2, 4, 0}));
}

void test_single_effect_stays() {
  Rig r(200, 0b01000, 5);
  r.run(3 * kNightEffectTimeMs);
  CHECK((r.effects == std::vector<uint8_t>{3}));
}

void test_empty_mask_means_all() {
  Rig r(200, 0, 5);
  r.run(4 * kNightEffectTimeMs + 60000);
  CHECK((r.effects == std::vector<uint8_t>{0, 1, 2, 3, 4}));
}

void test_disable_current_effect() {
  Rig r(200, 0b00111, 30);
  r.run(20000);
  CHECK(r.n.current_effect() == 0);
  r.n.set_enabled(0b00110);
  CHECK(worst_step(r, 2 * kNightCrossfadeMs) <= 3);
  CHECK(r.n.current_effect() == 1);
}

void test_disable_target_during_crossfade() {
  Rig r(200, 0b00011, 30);
  r.run(20000);
  r.n.set_enabled(0b00010);
  r.run(kNightCrossfadeMs / 2);
  r.n.set_enabled(0b00100);
  CHECK(worst_step(r, 3 * kNightCrossfadeMs) <= 3);
  CHECK(r.n.current_effect() == 2);
}

void test_tail_is_black() {
  Rig r(300, 0x1F, 30);
  r.run(10000);
  r.n.set_num_leds(150);
  r.frame();
  bool black = true;
  for (uint16_t i = 150; i < kMax; i++) black = black && !r.n.leds()[i];
  CHECK(black);
  r.n.set_num_leds(500);  // longer than the strip: no access past the buffer
  r.run(1000);
  CHECK(r.n.leds()[kMax - 1].r > 0);
}

void test_frame_rate() {
  Rig r(200, 1, 5);
  CHECK(!r.n.tick(r.t + kNightFrameMs - 1));
  CHECK(r.n.tick(r.t + kNightFrameMs));
}

void test_long_pause_does_not_jump() {  // a loop delay (OTA, Wi-Fi) must not make the light jump
  Rig r(200, 0b00010, 30);
  r.run(20000);
  auto before = r.copy();
  r.t += 5000;
  r.n.tick(r.t);
  CHECK(max_step(before, r.copy()) <= 6);
}

void test_millis_wraparound() {
  Rig r(200, 0b00010, 30, 0xFFFFFFFFu - 10000);
  bool every = true;
  int worst = 0;
  auto prev = r.copy();
  for (int i = 0; i < 1000; i++) {
    every = every && r.frame();
    auto cur = r.copy();
    worst = std::max(worst, max_step(prev, cur));
    prev = cur;
  }
  CHECK(every);
  CHECK(worst <= 3);
}

void test_restart_publishes_effect() {  // after the demo, the sensor must show the night light effect again
  Rig r(200, 0b00100, 5);
  r.run(5000);
  r.n.start(kMax, 1, r.t);
  CHECK((r.effects == std::vector<uint8_t>{2, 2}));
}

void test_effect_names() {
  CHECK(std::string(night_effect_name(0)) == "Night light: Embers");
  CHECK(std::string(night_effect_name(4)) == "Night light: Sunset");
  CHECK(std::string(night_effect_name(kNightEffectCount)).empty());
}

}  // namespace

int main() {
  RUN(test_no_strobe_in_every_effect);
  RUN(test_no_strobe_in_crossfade);
  RUN(test_warm_colors_only);
  RUN(test_brightness_limit);
  RUN(test_brightness_is_clamped);
  RUN(test_effects_move);
  RUN(test_fades_in_from_black);
  RUN(test_rotation_enabled_only);
  RUN(test_single_effect_stays);
  RUN(test_empty_mask_means_all);
  RUN(test_disable_current_effect);
  RUN(test_disable_target_during_crossfade);
  RUN(test_tail_is_black);
  RUN(test_frame_rate);
  RUN(test_long_pause_does_not_jump);
  RUN(test_millis_wraparound);
  RUN(test_restart_publishes_effect);
  RUN(test_effect_names);
  return TEST_EXIT_CODE();
}
