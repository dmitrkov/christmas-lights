// iDeal Led strip: the original effects against frames from a recording of the controller, the picture of single LEDs, the
// pace and the edge cases. The frames were recorded on 100 pixels at brightness 127 of 255, so the colors in the tests are
// also 7F.
#include <cstdio>
#include <string>
#include <vector>

#include "check.h"
#include "strip.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

const std::vector<CRGB> kRainbow = {CRGB(0x7F0000), CRGB(0x7F5100), CRGB(0x7F7F00), CRGB(0x007F00),
                                    CRGB(0x00007F), CRGB(0x7F007F), CRGB(0x7F7F7F)};
const std::vector<CRGB> kRedWhite = {CRGB(0x7F0000), CRGB(0x7F7F7F)};

std::string hex(const CRGB &c) {
  char text[7];
  std::snprintf(text, sizeof(text), "%02x%02x%02x", c.r, c.g, c.b);
  return text;
}

// "7f0000*3 000000*97": the colors in a row and how many pixels each of them has.
std::string runs(const CRGB *leds, size_t from, size_t to) {
  std::string out;
  for (size_t i = from; i < to;) {
    size_t j = i;
    while (j < to && leds[j] == leds[i]) j++;
    out += (out.empty() ? "" : " ") + hex(leds[i]) + (j - i > 1 ? "*" + std::to_string(j - i) : "");
    i = j;
  }
  return out;
}

std::string frame(StripEffect effect, uint32_t step, bool reverse = false, uint16_t n = 100, size_t to = 0) {
  const auto &colors = effect >= StripEffect::kStyle01 ? kRedWhite : kRainbow;
  std::vector<CRGB> leds(n, CRGB(0x123456));
  strip_frame(effect, step, {colors.data(), static_cast<uint8_t>(colors.size()), n, reverse, 1}, leds.data());
  return runs(leds.data(), 0, to ? to : n);
}

#define CHECK_FRAME(expected, ...)                                                          \
  do {                                                                                      \
    const std::string got = frame(__VA_ARGS__);                                             \
    if (got != (expected)) std::fprintf(stderr, "  got:      %s\n  expected: %s\n", got.c_str(), expected); \
    CHECK(got == (expected));                                                               \
  } while (0)

void fill_from_end() {
  CHECK_FRAME("000000*100", StripEffect::kEffect02, 0);
  CHECK_FRAME("000000*97 7f0000*3", StripEffect::kEffect02, 3);
  CHECK_FRAME("7f0000*99 7f5100", StripEffect::kEffect02, 101);
  CHECK_FRAME("7f5100*98 7f7f00*2", StripEffect::kEffect02, 202);
  CHECK_FRAME("7f7f7f*99 7f0000", StripEffect::kEffect02, 701);  // in a circle, without the dark
  CHECK_FRAME("7f0000*3 000000*97", StripEffect::kEffect02, 3, true);
}

void fill_edges_and_middle() {
  CHECK_FRAME("000000*100", StripEffect::kEffect03, 0);
  CHECK_FRAME("7f5100*2 000000*96 7f5100*2", StripEffect::kEffect03, 2);
  CHECK_FRAME("7f5100*100", StripEffect::kEffect03, 50);
  CHECK_FRAME("7f5100*100", StripEffect::kEffect03, 51);
  CHECK_FRAME("7f5100*49 7f0000*2 7f5100*49", StripEffect::kEffect03, 52);
  CHECK_FRAME("7f0000*100", StripEffect::kEffect03, 102);
  CHECK_FRAME("7f0000*49 000000*2 7f0000*49", StripEffect::kEffect03, 103);
  CHECK_FRAME("7f7f00 000000*98 7f7f00", StripEffect::kEffect03, 154);
  // Reverse is not a mirror: the new color comes from the middle, the previous one returns from the edges.
  CHECK_FRAME("000000*49 7f5100*2 000000*49", StripEffect::kEffect03, 1, true);
  CHECK_FRAME("7f0000 7f5100*98 7f0000", StripEffect::kEffect03, 52, true);
  CHECK_FRAME("000000*2 7f0000*96 000000*2", StripEffect::kEffect03, 104, true);
}

void moving_dots_and_bar() {
  CHECK_FRAME("7f0000 000000*2 7f5100 000000*2 7f7f00 000000*2 007f00 000000*2 00007f 000000*2 7f007f 000000*2 7f7f7f "
              "000000*81",
              StripEffect::kEffect04, 0);
  CHECK_FRAME("000000*2 7f5100 000000*2 7f7f00 000000*2 007f00 000000*2 00007f 000000*2 7f007f 000000*2 7f7f7f "
              "000000*81 7f0000",
              StripEffect::kEffect04, 1);
  CHECK_FRAME("000000*99 7f0000", StripEffect::kEffect05, 0);
  CHECK_FRAME("000000*48 7f0000*50 000000*2", StripEffect::kEffect05, 51);
  CHECK_FRAME("7f0000 000000*99", StripEffect::kEffect05, 148);
  CHECK_FRAME("000000*100", StripEffect::kEffect05, 149);
  CHECK_FRAME("000000*99 7f5100", StripEffect::kEffect05, 150);
}

void stacking() {
  CHECK_FRAME("000000*99 7f0000", StripEffect::kEffect06, 0);
  CHECK_FRAME("7f0000 000000*99", StripEffect::kEffect06, 99);
  CHECK_FRAME("7f0000 000000*98 7f0000", StripEffect::kEffect06, 100);
  CHECK_FRAME("7f0000*2 000000*95 7f0000 000000*2", StripEffect::kEffect06, 201);
  CHECK_FRAME("7f0000*99 000000", StripEffect::kEffect06, 5048);
  CHECK_FRAME("7f0000*100", StripEffect::kEffect06, 5049);
  CHECK_FRAME("000000*99 7f5100", StripEffect::kEffect06, 5050);
}

void running_segments() {
  CHECK_FRAME("7e0000 700000 620000 540000 460000 380000 2a0000 1c0000 0e0000 000000*5 7e5100", StripEffect::kEffect07, 0,
              false, 100, 15);
  CHECK_FRAME("620000 540000", StripEffect::kEffect07, 2, false, 100, 2);
  CHECK_FRAME("000000 0e0000 1c0000 2a0000 380000 460000 540000 620000 700000*2 620000 540000 460000 380000 2a0000 1c0000 "
              "0e0000 000000*7 0e0900",
              StripEffect::kEffect08, 0, false, 100, 25);
  CHECK_FRAME("7f0000 7f0a00 7f1400 7f1e00 7f2800 7f3200 7f3c00 7f4600 7f5100 7f5600 7f5b00 7f6000 7f6500 7f6a00 7f6f00 "
              "7f7400 7f7f00 707f00",
              StripEffect::kEffect09, 0, false, 100, 18);
  CHECK_FRAME("7f0000*12 7f5100*14 7f7f00*14 007f00*14 00007f*14 7f007f*14 7f7f7f*14 7f0000*4", StripEffect::kEffect10, 2);
  // The ring is as long as the strip: 2 + 14 red pixels at the seam.
  CHECK_FRAME("7f5100*13 7f7f00*14 007f00*14 00007f*14 7f007f*14 7f7f7f*14 7f0000*16 7f5100", StripEffect::kEffect10, 15);
  // A segment is the strip divided by the number of colors: 26 pixels on a strip of 185, from a photo.
  CHECK_FRAME("7f0000*26 7f5100*26 7f7f00*26 007f00*26 00007f*26 7f007f*26 7f7f7f*26 7f0000*3", StripEffect::kEffect10, 0,
              false, 185);
}

void sparkle() {
  // The colors stand in segments, as in Effect 10; the dark pixels are random and change every frame: from 1 to 42 of 100 in
  // the recording.
  std::vector<CRGB> leds(100), previous(100);
  const StripScene scene{kRainbow.data(), 7, 100, false, 1};
  int least = 100, most = 0, moved = 0;
  for (uint32_t step = 0; step < 300; step++) {
    strip_frame(StripEffect::kEffect01, step, scene, leds.data());
    int dark = 0;
    for (int i = 0; i < 100; i++) {
      if (leds[i] == CRGB(0)) dark++;
      else CHECK(leds[i] == kRainbow[i / 14 % 7]);
      if (step && (leds[i] == CRGB(0)) != (previous[i] == CRGB(0))) moved++;
    }
    least = std::min(least, dark);
    most = std::max(most, dark);
    previous = leds;
  }
  CHECK(least <= 5);
  CHECK(most >= 35 && most <= 55);
  CHECK(moved > 300 * 15);
}

void styles() {
  CHECK_FRAME("7f0000*100", StripEffect::kStyle01, 7);
  CHECK_FRAME("7f0000*49 7f7f7f*51", StripEffect::kStyle02, 0);
  CHECK_FRAME("7f0000*48 7f7f7f*51 7f0000", StripEffect::kStyle02, 1);
  CHECK_FRAME("7f0000 7f7f7f*98 7f0000", StripEffect::kStyle03, 100);
  CHECK_FRAME("7f0000*100", StripEffect::kStyle03, 5049);
  CHECK_FRAME("7f7f7f*99 7f0000", StripEffect::kStyle03, 5050);  // the same color again
  CHECK_FRAME("7e0000 700000 620000 540000 460000 380000 2a0000 1c0000 0e0000 7f7f7f*5 7e0000", StripEffect::kStyle04, 0,
              false, 100, 15);
  CHECK_FRAME("000000 0e0000 1c0000 2a0000 380000 460000 540000 620000 700000*2 620000 540000 460000 380000 2a0000 1c0000 "
              "0e0000 7f7f7f*6 000000",
              StripEffect::kStyle05, 0, false, 100, 24);
  CHECK_FRAME("7f7f7f*3 7f0000 7f7f7f*3 7f0000", StripEffect::kStyle06, 1, false, 100, 8);
  CHECK_FRAME("7f0000 7f7f7f*99", StripEffect::kStyle07, 0);
  CHECK_FRAME("7f7f7f*99 7f0000", StripEffect::kStyle07, 1);
  CHECK_FRAME("7f7f7f*99 7f0000", StripEffect::kStyle08, 0);
  CHECK_FRAME("7f7f7f*49 7f0000*50 7f7f7f", StripEffect::kStyle08, 50);
  CHECK_FRAME("7f7f7f*100", StripEffect::kStyle08, 149);
  CHECK_FRAME("7f7f7f*98 7f0000*2", StripEffect::kStyle08, 151);
  CHECK_FRAME("010000*100", StripEffect::kStyle09, 0);
  CHECK_FRAME("040000*100", StripEffect::kStyle09, 2);
  CHECK_FRAME("7f0000*100", StripEffect::kStyle09, 84);
  CHECK_FRAME("000000*100", StripEffect::kStyle09, 219);
  CHECK_FRAME("010101*100", StripEffect::kStyle09, 220);
  CHECK_FRAME("7f0000*100", StripEffect::kStyle10, 0);
  CHECK_FRAME("000000*100", StripEffect::kStyle10, 1);
  CHECK_FRAME("7f7f7f*100", StripEffect::kStyle10, 2);
  CHECK_FRAME("000000*100", StripEffect::kStyle10, 3);
}

// Any length, number of colors, direction and step: no writes past the end (a sanitizer checks it too) and no foreign colors.
void any_length() {
  for (uint8_t e = 0; e < kStripNativeCount; e++)
    for (uint16_t n : {1, 2, 10, 99, 180, 400})
      for (uint8_t count : {1, 2, 7})
        for (bool reverse : {false, true})
          for (uint32_t step : {0u, 1u, 177u, 16290u, 4000000000u}) {
            std::vector<CRGB> leds(n + 1, CRGB(0x123456));
            strip_frame(static_cast<StripEffect>(e), step, {kRainbow.data(), count, n, reverse, 9}, leds.data());
            CHECK(leds[n] == CRGB(0x123456));
            for (uint16_t i = 0; i < n; i++) CHECK(!(leds[i] == CRGB(0x123456)));
          }
}

void pace() {
  // Frame time from the recording: 114, 90, 65, 40 and 15 ms at speed 1, 25, 50, 75 and 100; "Style 10" at 50: about 550 ms.
  CHECK(strip_frame_ms(StripEffect::kEffect07, 1) == 114);
  CHECK(strip_frame_ms(StripEffect::kEffect07, 25) == 90);
  CHECK(strip_frame_ms(StripEffect::kEffect07, 50) == 65);
  CHECK(strip_frame_ms(StripEffect::kEffect07, 100) == 15);
  CHECK(strip_frame_ms(StripEffect::kStyle10, 50) == 552);
}

// Stacking is 30 times faster than the original: a step takes 65 / 30 ms at speed 50, a frame takes 20 ms.
void fast_stacking() {
  for (StripEffect e : {StripEffect::kEffect06, StripEffect::kStyle03}) {
    CHECK(strip_frame_ms(e, 0) == 20 && strip_frame_ms(e, 100) == 20);
    CHECK(strip_frame_steps(e, 0) == 5 && strip_frame_steps(e, 50) == 9);
    CHECK(strip_frame_steps(e, 85) == 20 && strip_frame_steps(e, 100) == 40);
  }
  CHECK(strip_frame_steps(StripEffect::kEffect07, 100) == 1);

  // The whole way of the dot in a frame is lit: the dash runs without gaps and does not go over the edge at the start.
  std::vector<CRGB> leds(100);
  StripScene scene{kRainbow.data(), 7, 100, false, 1};
  scene.trail = 9;
  strip_frame(StripEffect::kEffect06, 9, scene, leds.data());
  CHECK(runs(leds.data(), 0, 100) == "000000*90 7f0000*9 000000");
  strip_frame(StripEffect::kEffect06, 0, scene, leds.data());
  CHECK(runs(leds.data(), 0, 100) == "000000*99 7f0000");

  Strip s;
  s.set_colors(kRainbow);
  s.set_speed(50);
  s.select(StripEffect::kEffect06);
  s.begin(180, 1, 0);
  s.tick(0);
  uint32_t t = 20;
  for (; t < 60000; t += 20) {
    s.tick(t);
    if (runs(s.leds(), 0, 170) == "7f0000*170") break;
  }
  CHECK(t > 30000 && t < 40000);  // 180 LEDs in half a minute, not in 18 minutes
}

// An automation changes the colors before the effect: the change must be known to make it smooth.
void recolor_is_reported_once() {
  Strip s;
  s.set_colors(kRainbow);
  s.take_recolored();
  s.set_colors(kRainbow);
  CHECK(!s.take_recolored());
  s.set_colors({});
  CHECK(!s.take_recolored());
  s.set_colors({CRGB(0x00FF00)});
  CHECK(s.take_recolored() && !s.take_recolored());
}

void picture_text() {
  std::string rejected;
  const auto dots = parse_picture("#FF0000*2, 00ff00:breathe,off, -*2 #0000FF:flash*3", 100, &rejected);
  CHECK(rejected.empty());
  CHECK(dots.size() == 9);
  CHECK(dots[1].color == CRGB(0xFF0000) && dots[1].motion == Motion::kStill);
  CHECK(dots[2].color == CRGB(0x00FF00) && dots[2].motion == Motion::kBreathe);
  CHECK(dots[3].color == CRGB(0) && dots[5].color == CRGB(0));
  CHECK(dots[8].color == CRGB(0x0000FF) && dots[8].motion == Motion::kFlash);

  // A bad entry is a dark dot: the rest of the picture does not shift.
  const auto bad = parse_picture("#FF0000,zzz,#00FF00:jump,#0000FF*0,#FFFFFF", 100, &rejected);
  CHECK(rejected == "zzz,#00FF00:jump,#0000FF*0");
  CHECK(bad.size() == 5 && bad[1].color == CRGB(0) && bad[4].color == CRGB(0xFFFFFF));

  CHECK(parse_picture("#FF0000*99999999999", 180, nullptr).size() == 180);
  CHECK(parse_picture("#FF0000*99999999999", 180, nullptr)[179].color == CRGB(0xFF0000));
  CHECK(parse_picture("", 180, nullptr).empty());
}

void theme_pictures() {
  const std::vector<CRGB> c = {CRGB(100, 0, 0), CRGB(0, 100, 0), CRGB(0, 0, 100)};
  const auto dot = [&](StripEffect e, uint16_t i, Cornice k = {}) { return theme_dot(e, i, c.data(), 3, k); };
  // Stars: the background is the first color at 45 %, every fifth dot breathes.
  CHECK(dot(StripEffect::kPictureStars, 0).color == CRGB(45, 0, 0));
  CHECK(dot(StripEffect::kPictureStars, 9).color == c[1] && dot(StripEffect::kPictureStars, 9).motion == Motion::kBreathe);
  // Segments of five: the first dot is dim.
  CHECK(dot(StripEffect::kPictureSegments, 5).color == CRGB(0, 45, 0));
  CHECK(dot(StripEffect::kPictureSegments, 6).color == c[1]);
  // Breathing wave: groups of four, every other one.
  CHECK(dot(StripEffect::kPictureWave, 0).color == CRGB(45, 0, 0) && dot(StripEffect::kPictureWave, 0).motion == Motion::kStill);
  CHECK(dot(StripEffect::kPictureWave, 4).color == c[1] && dot(StripEffect::kPictureWave, 4).motion == Motion::kBreathe);
  // "Cornice" 16-45: its own pattern on top of any of the three.
  const Cornice cornice{16, 45};
  CHECK(dot(StripEffect::kPictureStars, 14, cornice).color == c[2] && dot(StripEffect::kPictureStars, 13, cornice).color == CRGB(45, 0, 0));
  CHECK(dot(StripEffect::kPictureStars, 15, cornice).color == c[2] && dot(StripEffect::kPictureStars, 15, cornice).motion == Motion::kBreathe);
  CHECK(dot(StripEffect::kPictureStars, 16, cornice).color == c[0] && dot(StripEffect::kPictureStars, 16, cornice).motion == Motion::kStill);
  CHECK(dot(StripEffect::kPictureStars, 44, cornice).color == c[0]);
  CHECK(dot(StripEffect::kPictureStars, 45, cornice).color == CRGB(45, 0, 0));
  // The wall 11-63 on both sides of the cornice breathes in the last color. The cornice and the rest stay as they were.
  const Cornice framed{16, 45, 11, 63};
  for (uint16_t i : {10, 11, 14, 45, 46, 62}) {
    const PictureDot d = dot(StripEffect::kPictureWave, i, framed);
    CHECK(d.color == c[2] && d.motion == Motion::kBreathe);
  }
  for (uint16_t i : {9, 15, 16, 44, 63}) {
    const PictureDot a = dot(StripEffect::kPictureWave, i, framed), b = dot(StripEffect::kPictureWave, i, cornice);
    CHECK(a.color == b.color && a.motion == b.motion);
  }
  CHECK(dot(StripEffect::kPictureStars, 0, Cornice{2, 4, 1, 4}).color == c[2]);  // the wall starts at the first LED
}

void player() {
  Strip s;
  int selected = 0;
  s.set_on_select([&] { selected++; });
  s.set_colors(kRainbow);
  s.set_speed(50);
  s.set_num_leds(100);
  s.select(StripEffect::kEffect02);
  s.begin(180, 7, 1000);
  CHECK(selected == 0);  // an effect restored after a boot is selected before on_boot: the first frame reports it
  CHECK(s.tick(1000));   // the first frame comes at once
  CHECK(selected == 1);
  CHECK(!s.tick(1064) && selected == 1);
  CHECK(s.tick(1065) && s.tick(1130) && s.tick(1195));
  CHECK(runs(s.leds(), 0, 180) == "000000*97 7f0000*3 000000*80");  // dark past num_leds
  CHECK(s.tick(1262) && s.tick(1325));  // a delay of 2 ms does not add up
  CHECK(s.tick(9000) && !s.tick(9064));  // a long pause: no catching up
  s.select(StripEffect::kEffect02);      // selected again: from the start
  CHECK(s.tick(9065) && runs(s.leds(), 0, 180) == "000000*180");
  CHECK(selected == 2);

  s.set_colors({});  // empty: the previous colors stay
  s.set_reverse(true);
  CHECK(s.tick(9130) && runs(s.leds(), 0, 100) == "7f0000 000000*99");

  s.set_picture(parse_picture("#FF0000*3,#00FF00:flash", 300, nullptr));
  s.select(StripEffect::kPicture);
  CHECK(s.tick(20000) && runs(s.leds(), 0, 180) == "ff0000*3 00ff00 000000*176");
  bool dark = false, lit = false;
  for (uint32_t t = 20065; t < 24000; t += 65) {
    s.tick(t);
    CHECK(s.leds()[0] == CRGB(0xFF0000));
    (s.leds()[3] == CRGB(0) ? dark : lit) = true;
  }
  CHECK(dark && lit);

  // Breathing: no jumps and no long dark.
  s.set_picture(parse_picture("#FFFFFF:breathe", 300, nullptr));
  s.select(StripEffect::kPicture);
  s.tick(30000);
  int worst = 0, low = 255, high = 0, last = s.leds()[0].r;
  for (uint32_t t = 30065; t < 60000; t += 65) {
    s.tick(t);
    const int v = s.leds()[0].r;
    worst = std::max(worst, std::abs(v - last));
    low = std::min(low, v);
    high = std::max(high, v);
    last = v;
  }
  CHECK(worst <= 3 && low == 0 && high == 255);

  Strip overflow;  // millis() overflows after 49 days
  overflow.set_colors(kRainbow);
  overflow.select(StripEffect::kEffect10);
  overflow.begin(20, 1, 0xFFFFFFF0u);
  CHECK(overflow.tick(0xFFFFFFF0u) && !overflow.tick(10) && overflow.tick(49));
}

// The cornice 8-13 on the wall 6-15 of a strip of 20: the original effect runs on 1-5 and 16-20 as on one strip of 10.
void cornice_is_a_zone() {
  Strip zoned, plain, fast;
  for (Strip *s : {&zoned, &plain, &fast}) {
    s->set_colors(kRainbow);
    s->select(StripEffect::kEffect02);
    s->begin(20, 7, 0);
  }
  zoned.set_cornice({8, 13, 6, 15});
  fast.set_cornice({8, 13, 6, 15});
  plain.set_num_leds(10);
  zoned.set_speed(50);
  plain.set_speed(50);
  fast.set_speed(100);
  bool breathes = false;
  for (uint32_t t = 0; t < 6500; t += 65) {
    CHECK(zoned.tick(t) && plain.tick(t));
    for (uint16_t i = 0; i < 10; i++) CHECK(zoned.leds()[i < 5 ? i : i + 10] == plain.leds()[i]);
    CHECK(zoned.leds()[8] == kRainbow[0] && zoned.leds()[11] == kRainbow[1]);                // the cornice: the colors stand still
    for (uint16_t i : {6, 7, 10, 13, 14}) CHECK(zoned.leds()[i] == zoned.leds()[5]);  // the sides and every third LED breathe together
    breathes |= zoned.leds()[5] != kRainbow.back();
  }
  CHECK(breathes);

  // The breathing of the zones does not depend on the speed of the effect.
  zoned.select(StripEffect::kEffect02);
  Strip slow;
  slow.set_colors(kRainbow);
  slow.set_cornice({8, 13, 6, 15});
  slow.select(StripEffect::kEffect07);
  slow.begin(20, 7, 0);
  for (uint32_t t = 0; t <= 975; t += 15) {
    fast.tick(t);
    slow.tick(t);
  }
  CHECK(fast.leds()[5] == slow.leds()[5] && fast.leds()[5] != kRainbow.back());

  // A zone longer than the strip: no room for the effect, and nothing is written past the end.
  Strip full;
  full.set_colors(kRainbow);
  full.set_cornice({3, 300, 1, 300});
  full.select(StripEffect::kEffect07);
  full.begin(20, 7, 0);
  CHECK(full.tick(0) && full.leds()[0] == kRainbow.back() && full.leds()[3] == kRainbow[0]);
  full.set_cornice({30, 40, 25, 45});  // a cornice past the end of the strip: there is none
  CHECK(full.tick(65));

  // A cornice without a wall, and no cornice.
  Strip bare, off;
  for (Strip *s : {&bare, &off}) {
    s->set_colors(kRainbow);
    s->select(StripEffect::kEffect10);
    s->begin(20, 7, 0);
  }
  bare.set_cornice({8, 13});
  off.set_cornice({});
  plain.set_num_leds(14);
  plain.select(StripEffect::kEffect10);
  CHECK(bare.tick(0) && plain.tick(7000));
  for (uint16_t i = 0; i < 14; i++) CHECK(bare.leds()[i < 7 ? i : i + 6] == plain.leds()[i]);
  plain.set_num_leds(20);
  plain.select(StripEffect::kEffect10);
  CHECK(off.tick(0) && plain.tick(7100));
  for (uint16_t i = 0; i < 20; i++) CHECK(off.leds()[i] == plain.leds()[i]);
}

// The TV backlight 16-18 together with the cornice 8-13: the effect runs on the other eleven LEDs, across both zones.
void backlight_is_a_zone() {
  const CRGB warm(90, 42, 10);
  Strip s, plain;
  for (Strip *p : {&s, &plain}) {
    p->set_colors(kRainbow);
    p->select(StripEffect::kEffect07);
    p->begin(20, 7, 0);
  }
  s.set_cornice({8, 13});
  s.set_backlight({16, 18, warm});
  plain.set_num_leds(11);
  const int rest[11] = {0, 1, 2, 3, 4, 5, 6, 13, 14, 18, 19};
  for (uint32_t t = 0; t < 6500; t += 65) {
    CHECK(s.tick(t) && plain.tick(t));
    for (uint16_t i = 0; i < 11; i++) CHECK(s.leds()[rest[i]] == plain.leds()[i]);
    for (uint16_t i = 15; i < 18; i++) CHECK(s.leds()[i] == warm);
    CHECK(s.leds()[8] == kRainbow[0]);
  }
  for (StripEffect e : {StripEffect::kPictureStars, StripEffect::kPicture}) {  // over the pictures too
    s.select(e);
    CHECK(s.tick(7000) && s.leds()[15] == warm && s.leds()[17] == warm && s.leds()[18] != warm && s.leds()[14] != warm);
  }
  s.set_backlight({});  // the TV is off
  s.select(StripEffect::kEffect07);
  plain.set_num_leds(14);
  plain.select(StripEffect::kEffect07);
  CHECK(s.tick(8000) && plain.tick(8000));
  for (uint16_t i = 0; i < 14; i++) CHECK(s.leds()[i < 7 ? i : i + 6] == plain.leds()[i]);
}

}  // namespace

int main() {
  RUN(backlight_is_a_zone);
  RUN(cornice_is_a_zone);
  RUN(fill_from_end);
  RUN(fill_edges_and_middle);
  RUN(moving_dots_and_bar);
  RUN(stacking);
  RUN(running_segments);
  RUN(sparkle);
  RUN(styles);
  RUN(any_length);
  RUN(pace);
  RUN(fast_stacking);
  RUN(recolor_is_reported_once);
  RUN(picture_text);
  RUN(theme_pictures);
  RUN(player);
  return TEST_EXIT_CODE();
}
