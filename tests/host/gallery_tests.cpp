// Gallery player of a curtain: the list, the pace, the first loop, the switching.
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "check.h"
#include "fast_math.h"
#include "gallery.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

CRGB pixel(const char *item, uint8_t frame, uint16_t led) {
  const GalleryEffect *e;
  const GalleryPalette *p;
  CHECK(find_gallery(item, &e, &p));
  return gallery_pixel(*e, *p, frame, led / 20, led % 20);
}

// Which frame of the picture is on; -1: none.
int shown(const Gallery &g, const char *item) {
  for (int frame = 0; frame < kGalleryFrames; frame++) {
    bool same = true;
    for (uint16_t i = 0; i < kCurtainLeds && same; i++) same = g.leds()[i] == pixel(item, frame, i);
    if (same) return frame;
  }
  return -1;
}

void finish(Gallery &g) {
  while (g.busy()) g.work();
}

void names() {
  const GalleryEffect *e;
  const GalleryPalette *p;
  CHECK(find_gallery("my:spiral.ice", &e, &p) && std::string(e->key) == "spiral" && e->step == 2);
  const GalleryEffect *pattern = e;
  CHECK(find_gallery("spiral", &e, &p) && e != pattern);  // without a palette it is a single picture
  CHECK(find_gallery("meteors_sky.silver", &e, &p) && e->step == 3);
  for (const char *bad : {"", "my:", "spiral.", ".ice", "spiral.nope", "nope.ice", "24", "my:app_deer"}) CHECK(!find_gallery(bad, &e, &p));
}

void pace() {
  const GalleryEffect *e;
  const GalleryPalette *p;
  find_gallery("spiral.ice", &e, &p);  // a step of 0.2 s
  const auto at = [&](uint8_t speed) { return gallery_frame_ms(*e, speed); };
  CHECK(at(50) == 200 && at(75) == 100 && at(100) == 50);  // +25 is twice as fast, all the frames are shown
  CHECK(at(85) == 76);
  CHECK(at(0) == 800 && at(255) == 50);
  find_gallery("embers", &e, &p);
  CHECK(at(100) == 400);  // a night picture ignores the speed
}

void playing() {
  Gallery g;
  std::vector<std::string> seen;
  g.set_on_item([&](const std::string &item) { seen.push_back(item); });
  std::string rejected;
  CHECK(g.play("my:spiral.ice, 999 my:down.fire", 60, &rejected) && rejected == "999");
  g.begin(400, 1000);
  CHECK(!g.tick(1000) && seen.empty());  // nothing is drawn yet
  for (int i = 0; i < 19; i++) g.work();
  CHECK(!g.tick(1005));
  g.work();
  CHECK(g.tick(1010) && shown(g, "spiral.ice") == 0);
  CHECK(seen.size() == 1 && seen[0] == "my:spiral.ice");
  CHECK(!g.tick(1209));
  CHECK(!g.tick(1210));  // the second frame is not ready: wait, do not show an empty one
  finish(g);
  CHECK(g.tick(1215) && shown(g, "spiral.ice") == 1);
  CHECK(!g.tick(1409) && g.tick(1410) && shown(g, "spiral.ice") == 2);

  // The loop closes
  uint32_t t = 1410;
  for (int i = 0; i < 18; i++) CHECK(g.tick(t += 200));
  CHECK(shown(g, "spiral.ice") == 0);

  // The time is over: the new picture is drawn, the old one stays on
  CHECK(!g.tick(61010) && g.busy() && shown(g, "spiral.ice") == 0);
  finish(g);
  CHECK(g.tick(61015) && shown(g, "down.fire") == 0 && seen.size() == 2);
  CHECK(!g.tick(121015));
  finish(g);
  CHECK(g.tick(121020) && g.item() == "my:spiral.ice");  // around
}

// The board draws a string in ms_per_column. Returns the moment when the picture came on.
uint32_t wait_shown(Gallery &g, uint32_t ms_per_column) {
  for (uint32_t t = 0; t < 20000; t++) {
    if (t % ms_per_column == 0) g.work();
    g.tick(t);
    if (g.take_switched()) return t;
  }
  return UINT32_MAX;
}

// A picture that takes longer to draw than to show: a loop takes 2 and 8 s, at speed 85 it runs for 1.5 s.
void slow_picture_waits_then_runs_evenly() {
  for (uint32_t ms_per_column : {5u, 20u}) {
    Gallery g;
    g.begin(400, 0);
    g.set_speed(85);
    g.play("my:fireworks", 0, nullptr);
    const uint32_t from = wait_shown(g, ms_per_column);
    CHECK(from < 400 * ms_per_column);  // it does not wait for the whole loop
    CHECK(shown(g, "fireworks") == 0);
    uint32_t last = from, longest = 0, frames = 0;
    for (uint32_t t = from + 1; t < from + 3000; t++) {
      if (t % ms_per_column == 0) g.work();
      if (!g.tick(t)) continue;
      longest = std::max(longest, t - last);
      last = t;
      frames++;
    }
    CHECK(longest == 76 && frames == 39);
  }
}

void fast_picture_starts_at_once() {
  Gallery g;
  g.begin(400, 0);
  CHECK(wait_shown(g, 1) <= 25);  // "Snow": the loop is drawn in 0.4 s and runs for 4 s

  // The light was just turned on and would show a plain color, so a heavy picture also starts with its first frame
  Gallery heavy;
  heavy.begin(400, 0);
  heavy.set_speed(85);
  heavy.restart(true);
  heavy.play("my:fireworks", 0, nullptr);
  CHECK(wait_shown(heavy, 20) <= 400);
}

void old_picture_moves_while_new_is_counted() {
  Gallery g;
  g.begin(400, 0);
  CHECK(g.entering());  // nothing of its own to show yet
  g.play("spiral.ice", 0, nullptr);
  finish(g);
  CHECK(g.tick(0) && g.take_switched() && !g.take_switched() && !g.entering());
  g.play("my:fireworks", 0, nullptr);
  CHECK(g.busy());
  for (int i = 0; i < 10; i++) g.work();
  CHECK(g.tick(200) && shown(g, "spiral.ice") == 1 && !g.take_switched());
  CHECK(g.tick(400) && shown(g, "spiral.ice") == 2);
  finish(g);
  CHECK(g.tick(410) && g.take_switched() && shown(g, "fireworks") == 0);
}

void entering_forgets_last_picture() {
  Gallery g;
  g.begin(400, 0);
  g.play("spiral.ice", 0, nullptr);
  finish(g);
  g.tick(0);
  g.take_switched();
  // Another effect was on, and HA sent a new list: the old spiral must not come back
  g.play("my:fireworks", 0, nullptr);
  g.restart();
  CHECK(g.entering() && !g.tick(5000) && g.entering());
  finish(g);
  CHECK(g.tick(5010) && !g.entering() && shown(g, "fireworks") == 0);
  g.take_switched();
  // The same picture is not drawn twice
  g.restart();
  CHECK(!g.busy() && g.tick(9000) && g.take_switched() && shown(g, "fireworks") == 0);
}

void wrong_list_keeps_show() {
  Gallery g;
  g.begin(400, 0);
  finish(g);
  CHECK(g.tick(0) && g.item() == "my:snow");  // without a list it is "snow"
  std::string rejected;
  CHECK(!g.play("nope.ice,999", 60, &rejected) && rejected == "nope.ice,999");
  CHECK(!g.play("", 60, nullptr));
  CHECK(!g.busy() && g.item() == "my:snow");
}

void long_list_is_cut_between_items() {
  CHECK(fit_items("my:snow,24", 20) == "my:snow,24");
  CHECK(fit_items("my:snow,my:stars", 12) == "my:snow");
  CHECK(fit_items("my:snow my:stars", 12) == "my:snow");  // the same with a space
  CHECK(fit_items("my:snow,my:stars", 7) == "my:snow");   // the limit is exactly between them
  CHECK(fit_items("my:snow", 3).empty());
}

void one_item_and_zero_interval_stay() {
  Gallery g;
  g.begin(400, 0);
  g.play("rings.neon", 60, nullptr);
  finish(g);
  CHECK(g.tick(0) && g.tick(3600000) && g.item() == "rings.neon" && !g.busy());
  g.play("rings.neon,up.neon", 0, nullptr);
  finish(g);
  CHECK(g.tick(3600001) && g.tick(7200000) && g.item() == "rings.neon");
}

void speed_and_length() {
  Gallery g;
  g.begin(450, 0);
  g.play("up.rainbow", 0, nullptr);
  g.set_speed(100);
  g.set_num_leds(390);
  finish(g);
  CHECK(g.tick(0) && g.leds()[389] == pixel("up.rainbow", 0, 389) && g.leds()[390] == CRGB(0) && g.leds()[449] == CRGB(0));
  CHECK(!g.tick(49) && g.tick(50) && g.leds()[0] == pixel("up.rainbow", 1, 0));  // no frame is skipped
  g.set_speed(50);                                                // a new pace in the middle of the show: nothing out of bounds
  for (uint32_t t = 200; t < 20000; t += 100) g.tick(t);
  Gallery small;
  small.begin(100, 0);
  finish(small);
  CHECK(small.tick(0) && small.max_leds() == 100);

  Gallery late;  // millis() overflows after 49 days
  late.begin(400, 0xFFFFFFF0u);
  finish(late);
  CHECK(late.tick(0xFFFFFFF0u) && !late.tick(0x50) && late.tick(0xC0));
}

void fast_math() {
  using namespace gallery;
  float sine = 0, power = 0, exponent = 0;
  for (int i = -40000; i <= 40000; i++) {
    const float v = i / 1000.0f;
    sine = std::max({sine, std::fabs(fsin(v) - std::sin(v)), std::fabs(fcos(v) - std::cos(v))});
    if (v <= 0) exponent = std::max(exponent, std::fabs(fexp(v) - std::exp(v)));
    for (float p : {0.7f, 1.2f, 1.6f, 3.0f})
      if (v >= 0 && v <= 1) power = std::max(power, std::fabs(fpow(v, p) - std::pow(v, p)));
  }
  CHECK(sine < 2e-4f);
  CHECK(exponent < 2e-4f);
  CHECK(power < 2e-4f);
  CHECK(fexp(-200) == 0 && fpow(0, 1.5f) == 0 && std::fabs(fpow(1, 1.3f) - 1) < 1e-5f && fhypot(3, 4) == 5);
}

void clip_palettes() {
  // Two frames per palette, the third one is from the second palette
  std::vector<uint8_t> palette(2 * 256 * 3), pixels(3 * kCurtainLeds, 1);
  palette[3] = 10, palette[4] = 20, palette[5] = 30;
  palette[256 * 3 + 3] = 40;
  pixels[kCurtainLeds + 5] = 0;
  const gallery::ClipStep steps[] = {{2, 5}, {1, 7}};
  const gallery::Clip clip{"test", palette.data(), pixels.data(), steps, 2, 2};
  std::vector<CRGB> leds(kCurtainLeds + 1, CRGB(0x123456));
  gallery::draw_clip(clip, 0, leds.data());
  CHECK(leds[0] == CRGB(40, 0, 0) && leds[399] == CRGB(40, 0, 0) && leds[400] == CRGB(0x123456));
  gallery::draw_clip(clip, 1, leds.data());
  CHECK(leds[0] == CRGB(10, 20, 30) && leds[5] == CRGB(0));
}

}  // namespace

int main() {
  RUN(fast_math);
  RUN(clip_palettes);
  RUN(names);
  RUN(pace);
  RUN(playing);
  RUN(slow_picture_waits_then_runs_evenly);
  RUN(fast_picture_starts_at_once);
  RUN(old_picture_moves_while_new_is_counted);
  RUN(entering_forgets_last_picture);
  RUN(wrong_list_keeps_show);
  RUN(long_list_is_cut_between_items);
  RUN(one_item_and_zero_interval_stay);
  RUN(speed_and_length);
  return TEST_EXIT_CODE();
}
