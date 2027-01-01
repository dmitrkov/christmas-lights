// Night light of the curtain: five warm pictures of the gallery, smooth between frames, a crossfade between effects, no flashes.
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "check.h"
#include "curtain_night.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

struct Rig {
  CurtainNight n;
  uint32_t t = 1000;
  std::vector<CRGB> last = std::vector<CRGB>(kCurtainLeds, CRGB(0));
  int jump = 0;  // the largest change of a channel in a frame

  void run(uint32_t ms, int work = 3) {
    for (const uint32_t end = t + ms; t < end; t += 10) {
      for (int i = 0; i < work; i++) n.work();
      if (!n.tick(t)) continue;
      for (int i = 0; i < kCurtainLeds; i++) {
        const CRGB a = last[i], b = n.leds()[i];
        jump = std::max({jump, std::abs(a.r - b.r), std::abs(a.g - b.g), std::abs(a.b - b.b)});
        last[i] = b;
      }
    }
  }
  int brightest() const {
    int top = 0;
    for (const CRGB &c : last) top = std::max<int>(top, c.r);
    return top;
  }
  bool dark() const { return brightest() == 0; }
};

void names() {
  CHECK(std::string(curtain_night_name(0)) == "Night light: Embers" && std::string(curtain_night_name(4)) == "Night light: Sunset");
  CHECK(std::string(curtain_night_name(5)).empty());
}

void fades_in_from_dark() {
  Rig r;
  r.n.set_brightness_pct(30);
  r.n.start(400, r.t);
  CHECK(!r.n.tick(r.t));  // the picture is not ready yet
  r.run(300);
  CHECK(r.brightest() < 20);
  r.run(8000);
  CHECK(r.brightest() > 40 && r.brightest() <= 77);  // 30 % of 255
  CHECK(r.jump <= 3);
}

void warm_and_within_brightness() {
  for (uint8_t effect = 0; effect < kCurtainNightCount; effect++)
    for (uint8_t pct : {3, 5, 30}) {
      Rig r;
      r.n.set_enabled(1 << effect);
      r.n.set_brightness_pct(pct);
      r.n.start(400, r.t);
      r.run(4000);
      for (int i = 0; i < 50; i++) {  // the whole loop: it never goes dark
        r.run(200);
        CHECK(!r.dark());
      }
      CHECK(r.n.current_effect() == effect);
      CHECK(!r.dark() && r.brightest() <= (255 * pct + 99) / 100);
      for (const CRGB &c : r.last) CHECK(c.r >= c.g && c.g >= c.b);  // only warm colors
      CHECK(r.jump <= 4);
    }
}

// Between the frames the light changes smoothly, not once in 0.4 s.
void smooth_between_frames() {
  Rig r;
  r.n.set_enabled(1);
  r.n.set_brightness_pct(30);
  r.n.start(400, r.t);
  r.run(10000);
  int changed = 0, frames = 0;
  for (int i = 0; i < 100; i++) {
    const auto before = r.last;
    r.run(40);
    frames++;
    changed += !std::equal(before.begin(), before.end(), r.last.begin(), [](const CRGB &a, const CRGB &b) { return a == b; });
  }
  CHECK(changed > frames * 3 / 4);
}

void takes_turns_without_a_flash() {
  Rig r;
  std::vector<int> seen;
  r.n.set_on_effect_change([&](uint8_t e) { seen.push_back(e); });
  r.n.set_enabled(0b10101);
  r.n.set_brightness_pct(30);
  r.n.start(400, r.t);
  r.run(3 * kNightEffectTimeMs + 30000, 2);
  CHECK((seen == std::vector<int>{0, 2, 4, 0}));
  CHECK(r.jump <= 4);
  CHECK(!r.dark());
}

void slow_board_keeps_light() {
  // A picture takes long to draw: the previous effect is on, not the dark
  Rig r;
  r.n.set_enabled(0b11);
  r.n.set_brightness_pct(30);
  r.n.start(400, r.t);
  r.run(kNightEffectTimeMs - 1000, 2);
  r.n.work();
  int low = 255;
  for (int i = 0; i < 200; i++) {
    r.run(20, i % 4 == 0);
    low = std::min(low, r.brightest());
  }
  CHECK(low > 10);
}

// The next effect was turned off while it was drawn: the one that is left must be on and be named.
void switched_off_while_drawn() {
  Rig r;
  std::vector<int> seen;
  r.n.set_on_effect_change([&](uint8_t e) { seen.push_back(e); });
  r.n.set_brightness_pct(30);
  r.n.start(400, r.t);
  r.run(9000);
  r.n.set_enabled(0b11110);  // "embers" is off, "breath" is being prepared
  r.run(100, 1);
  r.n.set_enabled(0b11100);  // and it is turned off too
  r.run(30000);
  CHECK((seen == std::vector<int>{0, 2}) && r.n.current_effect() == 2);

  // It is really the candle: the same as in a night light with the candle only
  Rig candle;
  candle.n.set_enabled(0b00100);
  candle.n.set_brightness_pct(30);
  candle.n.start(400, candle.t);
  candle.run(20000);
  // The flame is in the middle and the corner is dark; in "breath" the corner is lit
  CHECK(candle.last[9 * 20 + 11].r > 4 * candle.last[0].r + 10);
  CHECK(r.last[9 * 20 + 11].r > 4 * r.last[0].r + 10);
}

void settings() {
  Rig r;
  r.n.set_enabled(0);  // nothing is selected: all
  r.n.set_num_leds(100);
  r.n.set_brightness_pct(200);  // at most 30 %
  r.n.start(400, r.t);
  r.run(9000);
  CHECK(r.brightest() <= 77);
  for (int i = 100; i < 400; i++) CHECK(r.last[i] == CRGB(0));
  r.n.stop();  // the memory is free; the next start is from the dark again
  CHECK(!r.n.tick(r.t) && r.n.max_leds() == 0);
  r.n.start(400, r.t);
  r.run(200);
  CHECK(r.brightest() < 20);

  Rig late;
  late.t = 0xFFFFF000u;  // overflow of millis()
  late.n.set_brightness_pct(30);
  late.n.start(400, late.t);
  for (int i = 0; i < 1000; i++, late.t += 10) {
    for (int k = 0; k < 3; k++) late.n.work();
    late.n.tick(late.t);
  }
  CHECK(late.n.leds()[19].r > 0 || late.n.leds()[199].r > 0);
}

}  // namespace

int main() {
  RUN(names);
  RUN(fades_in_from_dark);
  RUN(warm_and_within_brightness);
  RUN(smooth_between_frames);
  RUN(takes_turns_without_a_flash);
  RUN(slow_board_keeps_light);
  RUN(switched_off_while_drawn);
  RUN(settings);
  return TEST_EXIT_CODE();
}
