// notamesh 4.3 engine: port of setup()/loop()/demo_check()/SetMode() from _main.ino on top of State and
// run_mode(). Settings that were #define in the original are set with setters and apply live (values from HA).
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "effects.h"

namespace notamesh {

enum class DemoMode : uint8_t { kOff = 0, kSequentialAll = 1, kRandomAll = 2, kSequentialMine = 3, kRandomMine = 4 };
enum class Spark : uint8_t { kNone = 0, kSparkler = 1, kBright = 2, kMeteor = 3, kRandom = 4 };
enum class Background : uint8_t { kOff = 0, kBlue = 1, kGreen = 2, kRed = 3 };

constexpr int16_t kPaletteAuto = -1;
constexpr uint32_t kLoopPeriodMs = 10;  // delay(10) at the end of loop() in 4.3 (D2)
constexpr uint8_t kPaletteSpeed = 48;   // PALETTE_SPEED 4.3
constexpr uint16_t kMinLeds = 10;

// Numbers 0..121 separated by commas; spaces around numbers are ignored. Anything else goes to rejected
// (comma-separated), if it is not nullptr.
std::vector<uint8_t> parse_my_modes(const std::string &text, std::string *rejected);

class Engine {
 public:
  // = setup() of 4.3: state from the settings and the start request (select_mode / start_demo before begin;
  // demo by default).
  void begin(uint16_t max_leds, uint16_t seed, uint32_t now_ms);
  bool started() const { return started_; }

  // loop() iterations with step kLoopPeriodMs up to and including now_ms, at most 10 per call. true if at least
  // one ran.
  bool tick(uint32_t now_ms);

  const nmfl::CRGB *leds() const { return state_.leds.data(); }
  uint16_t max_leds() const { return max_leds_; }
  // Before begin(): the requested length. The New Year show also runs when the engine has not drawn anything yet.
  uint16_t num_leds() const { return started_ ? state_.num_leds : requested_leds_ < kMinLeds ? kMinLeds : requested_leds_; }

  // = SetMode() of 4.3: demo paused, smooth transition to mode (or immediate if smooth transition is off).
  void select_mode(uint8_t mode);
  // Demo in the set_demo_mode() mode; the DEMO_TIME count starts from zero.
  void start_demo();

  void set_num_leds(uint16_t n);  // limits [kMinLeds, max_leds]; resets the transition, the effect is initialized
  void set_demo_mode(DemoMode m);
  void set_my_modes(std::vector<uint8_t> modes);  // empty: the "my" modes act as "Random all"
  void set_running_fire_in_demo(bool on);         // maxMode 122 or 42 in demo 1 and 2
  void set_demo_time_s(uint16_t s) { demo_time_s_ = s; }
  void set_change_on(bool on);  // turning off mid-transition completes it
  void set_change_spark(Spark s) { spark_ = s; }
  void set_change_time_s(uint8_t s);  // 0 → 1
  void set_direct_time_s(uint16_t s) { direct_time_s_ = s; }
  void set_palette_time_s(uint16_t s);
  void set_palette(int16_t index);  // kPaletteAuto or 0..kPaletteCount-1: fixed palette without auto-cycling
  void set_glitter(bool on) { glitter_ = on; }
  void set_background(Background b) { background_ = b; }
  void set_candles(bool on) { candles_ = on; }

  // The effect shown now, or the one the smooth transition goes to.
  uint8_t current_mode() const;
  uint8_t current_palette() const { return palette_number_; }
  bool demo_active() const { return demorun_ > 0 && demorun_ <= 100; }
  bool in_transition() const { return state_.step_mode < transition_end(); }

  void set_on_mode_change(std::function<void(uint8_t)> cb) { on_mode_change_ = std::move(cb); }
  void set_on_palette_change(std::function<void(uint8_t)> cb) { on_palette_change_ = std::move(cb); }

  // For tests: the internal effect state.
  const State &state() const { return state_; }

 private:
  // EVERY_N_* timer of the original: the static object is created when execution first reaches the macro.
  template<typename T> struct LazyTimer {
    bool started = false;
    T timer;
    bool fire(uint32_t period) {
      if (!started) {
        timer.setPeriod(period);
        timer.reset();
        started = true;
      }
      timer.setPeriod(period);  // values from HA apply live; with constant settings it behaves as the original
      return timer.ready();
    }
  };

  void run_iteration();
  void demo_check();
  void start_transition(uint8_t mode);  // shared by demo_check and select_mode with smooth transition
  void finish_transition(bool init);    // jump to new_mode now; init forces effect initialization
  uint8_t max_mode() const { return running_fire_in_demo_ ? kAllModes : kBaseModes; }
  uint16_t transition_end() const { return state_.num_leds; }
  uint8_t effective_demo() const;
  void notify();
  void republish();  // publish the names again, even the same ones: the sensors may show the night light

  State state_;
  bool started_ = false;
  uint16_t max_leds_ = 0;
  uint32_t next_iteration_ms_ = 0;

  // Start request before begin()
  bool initial_demo_ = true;
  uint8_t initial_mode_ = 0;

  // Settings
  DemoMode demo_mode_ = DemoMode::kRandomAll;
  std::vector<uint8_t> my_modes_;
  bool running_fire_in_demo_ = false;
  uint16_t demo_time_s_ = 120;
  bool change_on_ = true;
  Spark spark_ = Spark::kRandom;
  uint8_t change_time_s_ = 7;
  uint16_t direct_time_s_ = 20;
  uint16_t palette_time_s_ = 40;
  int16_t palette_fixed_ = kPaletteAuto;
  bool glitter_ = true;
  Background background_ = Background::kBlue;
  bool candles_ = false;
  bool blackstart_ = true;
  uint16_t requested_leds_ = 200;

  // loop() state
  uint8_t demorun_ = 0;
  uint32_t demo_time_ = 0;
  uint8_t new_mode_ = 0;
  uint8_t new_mode_flag_ = 0;
  uint8_t rand_spark_ = 0;
  uint8_t tek_my_mode_ = 0;
  uint8_t palette_number_ = 0;
  uint8_t change_increment_ = 0;  // static in loop() of 4.3: computed on the first smooth transition
  bool change_increment_set_ = false;
  bool demo_reset_pending_ = false;  // start_demo(): the DEMO_TIME count starts from the first frame after it

  LazyTimer<nmfl::CEveryNMillis> palette_blend_timer_;
  LazyTimer<nmfl::CEveryNSeconds> palette_timer_;
  LazyTimer<nmfl::CEveryNSeconds> direct_timer_;
  LazyTimer<nmfl::CEveryNMillis> change_timer_;
  nmfl::CEveryNMillis effect_timer_;  // EVERY_N_MILLIS_I(thistimer, thisdelay): its own period semantics
  bool effect_timer_started_ = false;

  std::function<void(uint8_t)> on_mode_change_;
  std::function<void(uint8_t)> on_palette_change_;
  int reported_mode_ = -1;
  int reported_palette_ = -1;

 public:
  // For reference runs: BLACKSTART 0 (start directly with the effect) and the start length before begin().
  void set_blackstart(bool on) { blackstart_ = on; }
  void set_initial_num_leds(uint16_t n) { requested_leds_ = n; }
};

}  // namespace notamesh
