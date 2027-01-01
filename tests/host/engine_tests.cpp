// notamesh engine tests: behavior of the demo, transition, palettes, overlays, and edge cases.
#include <set>
#include <string>
#include <vector>

#include "check.h"
#include "engine.h"
#include "names.h"

using namespace notamesh;

namespace {

constexpr uint16_t kMax = 300;

// Engine as on the "device": strip of 300, garland of 200, start at t=0.
struct Rig {
  Engine e;
  uint32_t t = 0;
  explicit Rig(uint16_t leds = 200, uint16_t seed = 4832) {
    e.set_initial_num_leds(leds);
    e.begin(kMax, seed, 0);
  }
  void run_until(uint32_t until_ms) {
    for (; t <= until_ms; t += kLoopPeriodMs) e.tick(t);
  }
  bool tail_black() const {
    for (uint16_t i = e.num_leds(); i < kMax; i++)
      if (e.leds()[i].r || e.leds()[i].g || e.leds()[i].b) return false;
    return true;
  }
};

// Modes the demo selects in n switches (DEMO_TIME 10 s, no smooth transition, so switches are instant).
std::vector<uint8_t> demo_sequence(DemoMode m, std::vector<uint8_t> mine, bool run_fire, int n) {
  Engine e;
  e.set_demo_mode(m);
  e.set_my_modes(std::move(mine));
  e.set_running_fire_in_demo(run_fire);
  e.set_demo_time_s(10);
  e.set_change_on(false);
  e.set_blackstart(false);
  e.set_initial_num_leds(100);
  e.begin(kMax, 1234, 0);
  std::vector<uint8_t> seq;
  uint32_t t = 0;
  for (int i = 0; i < n; i++) {
    t += 10000;
    e.tick(t);
    seq.push_back(e.current_mode());
  }
  return seq;
}

void test_blackstart() {
  Rig r;
  CHECK(r.e.demo_active());
  CHECK(r.e.num_leds() == 200);
  r.run_until(0);
  bool black = true;  // black + background (blue +1)
  for (uint16_t i = 0; i < 200; i++) black = black && r.e.leds()[i].r == 0 && r.e.leds()[i].g == 0;
  CHECK(black);
  CHECK(r.e.in_transition());
  r.run_until(20000);
  CHECK(!r.e.in_transition());
  CHECK(r.e.current_mode() == 0);
}

void test_first_switch_after_demo_time() {
  Rig r;
  r.run_until(119990);
  CHECK(r.e.current_mode() == 0);
  CHECK(!r.e.in_transition());
  r.run_until(120000);
  CHECK(r.e.in_transition());
}

void test_demo_sequential_mine() {
  auto seq = demo_sequence(DemoMode::kSequentialMine, {3, 5, 3}, false, 4);
  CHECK(seq.size() == 4 && seq[0] == 5 && seq[1] == 3 && seq[2] == 3 && seq[3] == 5);
}

void test_demo_random_without_run_fire() {
  auto seq = demo_sequence(DemoMode::kRandomAll, {}, false, 2000);
  bool in_range = true;
  bool has41 = false;
  for (auto m : seq) in_range = in_range && m < 42, has41 = has41 || m == 41;
  CHECK(in_range);
  CHECK(has41);
}

void test_demo_random_with_run_fire() {
  auto seq = demo_sequence(DemoMode::kRandomAll, {}, true, 2000);
  bool in_range = true;
  bool has_fire = false;
  for (auto m : seq) in_range = in_range && m < 122, has_fire = has_fire || m >= 42;
  CHECK(in_range);
  CHECK(has_fire);
}

void test_select_mode_pauses_demo() {
  Rig r;
  r.run_until(20000);
  r.e.select_mode(17);
  CHECK(!r.e.demo_active());
  r.run_until(40000);
  CHECK(!r.e.in_transition());
  CHECK(r.e.current_mode() == 17);
  r.run_until(400000);
  CHECK(r.e.current_mode() == 17);
}

void test_start_demo_resets_timer() {
  Rig r;
  r.run_until(100000);
  r.e.start_demo();  // between frames 100000 and 100010: the count starts from frame 100010
  r.run_until(220000);
  CHECK(r.e.current_mode() == 0 && !r.e.in_transition());
  r.run_until(220010);
  CHECK(r.e.in_transition());
}

void test_change_off_instant() {
  Rig r;
  r.run_until(20000);
  r.e.set_change_on(false);
  r.e.select_mode(9);
  r.run_until(r.t);
  CHECK(r.e.current_mode() == 9);
  CHECK(!r.e.in_transition());
}

void test_palette_pauses_on_paletteless_mode() {
  Rig r;
  r.e.set_palette_time_s(5);
  r.e.set_change_on(false);
  r.run_until(1000);
  r.e.select_mode(39);  // fire: palchg=0, palette auto-cycling paused
  r.run_until(r.t);
  uint8_t p = r.e.current_palette();
  r.run_until(r.t + 30000);
  CHECK(r.e.current_palette() == p);
  r.e.select_mode(2);  // palette effect: palchg 0 -> 3
  r.run_until(r.t + 30000);
  CHECK(r.e.current_palette() != p);
}

void test_palette_fixed_stops_rotation() {
  Rig r;
  r.e.set_palette(5);
  r.run_until(600000);
  CHECK(r.e.current_palette() == 5);
}

void test_direct_time_zero() {
  Rig r;
  r.e.set_direct_time_s(0);
  r.e.set_change_on(false);
  r.e.select_mode(8);  // matrix: thisdir = -1 at initialization
  r.run_until(1000);
  int8_t dir = r.e.state().thisdir;
  r.run_until(600000);
  CHECK(r.e.state().thisdir == dir);
}

void test_palette_time_zero() {
  Rig r;
  r.e.set_palette_time_s(0);
  r.e.set_change_on(false);
  r.e.select_mode(2);
  r.run_until(600000);
  CHECK(r.e.current_palette() == 0);
}

void test_candles_overlay() {
  Rig r;
  r.e.set_change_on(false);
  r.e.set_glitter(false);
  r.e.set_background(Background::kOff);
  r.e.select_mode(kModeBlack);  // black background: only the candles are visible
  r.e.set_candles(true);
  r.run_until(1000);
  uint16_t pos = r.e.state().pol_candle;
  int lit = 0;
  for (uint16_t i = 0; i < 200; i++) lit += (r.e.leds()[i].r || r.e.leds()[i].g) ? 1 : 0;
  CHECK(lit > 0 && lit <= 10);
  CHECK(r.e.leds()[pos].r > 0);
}

void test_glitter_rate() {
  Rig r;
  r.e.set_change_on(false);
  r.e.set_background(Background::kOff);
  r.e.select_mode(kModeBlack);
  r.run_until(0);
  int flashes = 0;
  for (; r.t <= 60000; r.t += kLoopPeriodMs) {
    r.e.tick(r.t);
    for (uint16_t i = 0; i < 200; i++)
      if (r.e.leds()[i].r == 255) flashes++;
  }
  CHECK(flashes >= 200 && flashes <= 270);
}

// ----- edge cases -----

void test_parse_my_modes_garbage() {
  std::string rejected;
  auto v = parse_my_modes("1,,99, abc,5,200 ", &rejected);
  CHECK(v.size() == 3 && v[0] == 1 && v[1] == 99 && v[2] == 5);
  CHECK(rejected.find("abc") != std::string::npos);
  CHECK(rejected.find("200") != std::string::npos);
}

void test_parse_my_modes_empty() {
  CHECK(parse_my_modes("", nullptr).empty());
  auto seq = demo_sequence(DemoMode::kRandomMine, {}, false, 200);
  std::set<uint8_t> distinct(seq.begin(), seq.end());
  CHECK(distinct.size() > 20);
}

void test_parse_my_modes_long() {
  std::string text;
  for (int i = 0; i < 150; i++) text += "1,";
  CHECK(parse_my_modes(text, nullptr).size() == 150);
}

// The New Year show takes the length from the engine, which may not have started yet: after a boot the night light or a strip
// effect can be on.
void test_num_leds_before_begin() {
  Engine e;
  CHECK(e.num_leds() == 200);
  e.set_num_leds(150);
  CHECK(e.num_leds() == 150);
  e.set_num_leds(3);
  CHECK(e.num_leds() == kMinLeds);
}

void test_num_leds_change_during_transition() {
  Rig r;
  r.run_until(1500);
  CHECK(r.e.in_transition());
  r.e.set_num_leds(5);
  CHECK(r.e.num_leds() == 10);
  r.run_until(r.t + 2000);
  CHECK(r.tail_black());
  r.e.set_num_leds(500);
  CHECK(r.e.num_leds() == 300);
  r.run_until(r.t + 20000);
  CHECK(!r.e.in_transition());
}

void test_rapid_select_mode() {
  Rig r;
  r.run_until(20000);
  r.e.select_mode(1);
  r.run_until(r.t + 50);
  r.e.select_mode(2);
  r.run_until(r.t + 50);
  r.e.select_mode(3);
  r.run_until(r.t + 8000);
  CHECK(!r.e.in_transition());
  CHECK(r.e.current_mode() == 3);
  CHECK(r.e.state().thisdelay == 20);  // effect 3 was initialized (D5)
}

void test_extreme_timings_soak() {
  Rig r(300);
  r.e.set_running_fire_in_demo(true);
  r.e.set_demo_time_s(10);
  r.e.set_change_time_s(60);
  std::set<uint8_t> modes;
  bool tail_ok = true;
  for (; r.t <= 900000; r.t += kLoopPeriodMs) {
    r.e.tick(r.t);
    modes.insert(r.e.current_mode());
  }
  r.e.set_num_leds(150);
  r.e.set_change_time_s(1);
  r.e.set_direct_time_s(0);
  r.e.set_palette_time_s(0);
  for (; r.t <= 1800000; r.t += kLoopPeriodMs) {
    r.e.tick(r.t);
    modes.insert(r.e.current_mode());
    if (r.t % 1000 == 0) tail_ok = tail_ok && r.tail_black();
  }
  CHECK(tail_ok);
  CHECK(modes.size() > 10);
}

// ----- regression tests -----

void test_blackstart_with_change_off() {  // without smooth transition, the black start must not stay forever
  Engine e;
  e.set_change_on(false);
  e.select_mode(5);
  e.begin(kMax, 4832, 0);
  for (uint32_t t = 0; t <= 1000; t += kLoopPeriodMs) e.tick(t);
  CHECK(e.state().led_mode == 5);
  CHECK(e.current_mode() == 5);
}

void test_fixed_palette_at_boot() {  // a fixed palette from HA applies right after the start
  Engine e;
  e.set_palette_time_s(0);
  e.set_palette(7);
  e.begin(kMax, 4832, 0);
  for (uint32_t t = 0; t <= 60000; t += kLoopPeriodMs) e.tick(t);
  CHECK(e.current_palette() == 7);
  nmfl::CRGBPalette16 target = e.state().target_palette;  // operator== in FastLED 3.2.1 is not const
  nmfl::CRGBPalette16 current = e.state().current_palette;
  CHECK(target == nmfl::CRGBPalette16(kGradientPalettes[7]));
  CHECK(current == nmfl::CRGBPalette16(kGradientPalettes[7]));
}

void test_millis_wraparound() {  // millis() wraparound after 49.7 days
  Engine e;
  const uint32_t start = 0xFFFFFFFFu - 5000;
  e.set_initial_num_leds(100);
  e.begin(kMax, 4832, start);
  bool every_tick = true;
  uint32_t t = start;
  for (int i = 0; i < 2000; i++, t += kLoopPeriodMs) every_tick = every_tick && e.tick(t);
  CHECK(every_tick);
  CHECK(!e.in_transition());  // the black start (3.5 s) also completed after the wraparound
}

void test_demo_shorter_than_change_completes() {  // a 10 s demo with a 60 s transition does not get stuck
  Rig r(300);
  r.e.set_demo_time_s(10);
  r.e.set_change_time_s(60);
  std::set<uint8_t> shown;
  for (; r.t <= 600000; r.t += kLoopPeriodMs) {
    r.e.tick(r.t);
    shown.insert(r.e.state().led_mode);
  }
  shown.erase(kModeBlack);
  CHECK(shown.size() >= 5);
}

void test_demo1_without_run_fire_stays_below_42() {  // running fire off: only 0...41
  auto seq = demo_sequence(DemoMode::kSequentialAll, {}, false, 45);
  bool below = true;
  for (auto m : seq) below = below && m < 42;
  CHECK(below);
  CHECK(seq[40] == 41 && seq[41] == 0);
}

void test_start_demo_after_long_off() {  // after a long off period, the effect is shown for the full time
  Rig r;
  r.run_until(20000);
  uint8_t mode = r.e.current_mode();
  r.t = 500000;  // the light was off: no frames
  r.e.start_demo();
  r.run_until(500000 + 119000);
  CHECK(r.e.current_mode() == mode);
  CHECK(!r.e.in_transition());
}

// ----- night light: the engine is idle while the night light is on -----

void test_resumes_after_pause_longer_than_half_millis_range() {  // over 24.8 days the signed time difference is negative
  Rig r;
  r.run_until(20000);
  r.t = 20000 + 30u * 86400000u;
  r.e.start_demo();
  CHECK(r.e.tick(r.t));
  CHECK(r.e.tick(r.t + kLoopPeriodMs));
}

void test_selecting_republishes_names() {  // the sensors showed the night light: publish the same effect again
  Rig r;
  r.run_until(20000);
  int modes = 0, palettes = 0;
  r.e.set_on_mode_change([&](uint8_t) { modes++; });
  r.e.set_on_palette_change([&](uint8_t) { palettes++; });
  r.e.start_demo();
  CHECK(modes == 1 && palettes == 1);
  r.e.select_mode(r.e.current_mode());
  CHECK(modes == 2 && palettes == 2);
}

void test_mode_names() {
  CHECK(std::string(mode_name(0)).rfind("00 ", 0) == 0);
  CHECK(std::string(mode_name(41)).rfind("41 ", 0) == 0);
  CHECK(std::string(mode_name(42)).rfind("42 ", 0) == 0);
  CHECK(std::string(mode_name(121)).rfind("121 ", 0) == 0);
  CHECK(ha_effect_modes().size() == 72);
}

}  // namespace

int main() {
  RUN(test_blackstart);
  RUN(test_first_switch_after_demo_time);
  RUN(test_demo_sequential_mine);
  RUN(test_demo_random_without_run_fire);
  RUN(test_demo_random_with_run_fire);
  RUN(test_select_mode_pauses_demo);
  RUN(test_start_demo_resets_timer);
  RUN(test_change_off_instant);
  RUN(test_palette_pauses_on_paletteless_mode);
  RUN(test_palette_fixed_stops_rotation);
  RUN(test_direct_time_zero);
  RUN(test_palette_time_zero);
  RUN(test_candles_overlay);
  RUN(test_glitter_rate);
  RUN(test_parse_my_modes_garbage);
  RUN(test_parse_my_modes_empty);
  RUN(test_parse_my_modes_long);
  RUN(test_num_leds_before_begin);
  RUN(test_num_leds_change_during_transition);
  RUN(test_rapid_select_mode);
  RUN(test_extreme_timings_soak);
  RUN(test_blackstart_with_change_off);
  RUN(test_fixed_palette_at_boot);
  RUN(test_millis_wraparound);
  RUN(test_demo_shorter_than_change_completes);
  RUN(test_demo1_without_run_fire_stays_below_42);
  RUN(test_start_demo_after_long_off);
  RUN(test_resumes_after_pause_longer_than_half_millis_range);
  RUN(test_selecting_republishes_names);
  RUN(test_mode_names);
  return TEST_EXIT_CODE();
}
