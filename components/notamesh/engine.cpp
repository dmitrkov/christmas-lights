// Port of setup()/loop()/demo_check()/SetMode() of notamesh 4.3 (_main.ino), in the same order of actions so the
// frames match the tests/reference baseline byte for byte. Deviations from the original:
//   D2: a loop() iteration every kLoopPeriodMs (delay(10) of 4.3; the time of show() is not modeled);
//   D3: buffer limits (set_num_leds);
//   D5: a new transition resets newModeFlag, otherwise an effect selected mid-transition is not initialized;
//   D6: a new transition in the middle of the previous one completes it first (a DEMO_TIME shorter than the
//       transition does not get stuck);
//   D7: the sequential demo goes to 0 right after the last effect (no extra max_mode number);
//   black start only with smooth transition; a fixed palette from HA applies from the first frame.
#include "engine.h"

#include <algorithm>
#include <cctype>

#include "overlays.h"

namespace notamesh {

using namespace nmfl;

std::vector<uint8_t> parse_my_modes(const std::string &text, std::string *rejected) {
  std::vector<uint8_t> modes;
  size_t i = 0;
  while (i <= text.size()) {
    size_t j = text.find(',', i);
    if (j == std::string::npos) j = text.size();
    std::string tok = text.substr(i, j - i);
    size_t b = tok.find_first_not_of(" \t");
    size_t e = tok.find_last_not_of(" \t");
    tok = (b == std::string::npos) ? std::string() : tok.substr(b, e - b + 1);
    if (!tok.empty()) {
      bool digits = tok.size() <= 3 && std::all_of(tok.begin(), tok.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
      int value = digits ? std::stoi(tok) : -1;
      if (digits && value < kAllModes && modes.size() < 255) {
        modes.push_back(static_cast<uint8_t>(value));
      } else if (rejected != nullptr) {
        if (!rejected->empty()) *rejected += ",";
        *rejected += tok;
      }
    }
    i = j + 1;
  }
  return modes;
}

// ---------------- setup() ----------------

void Engine::begin(uint16_t max_leds, uint16_t seed, uint32_t now_ms) {
  max_leds_ = max_leds;
  state_ = State{};
  state_.leds.assign(max_leds_, CRGB::Black);
  state_.palette_time_s = palette_time_s_;
  state_.step_mode = max_leds_;  // StepMode = MAX_LEDS: no transition
  palette_blend_timer_ = {};
  palette_timer_ = {};
  direct_timer_ = {};
  change_timer_ = {};
  effect_timer_started_ = false;
  change_increment_set_ = false;
  new_mode_flag_ = 0;
  tek_my_mode_ = 0;
  palette_number_ = palette_fixed_ >= 0 ? static_cast<uint8_t>(palette_fixed_) : 0;
  demo_time_ = now_ms;
  next_iteration_ms_ = now_ms;
  demo_reset_pending_ = false;
  fl_set_millis(now_ms);

  if (initial_demo_) {
    demorun_ = static_cast<uint8_t>(demo_mode_);
    switch (effective_demo()) {
      case 3: state_.led_mode = my_modes_[tek_my_mode_]; break;
      case 4: state_.led_mode = my_modes_[random8(my_modes_.size())]; break;
      case 1:
      case 2: state_.led_mode = 0; break;
    }
  } else {
    demorun_ = 0;
    state_.led_mode = initial_mode_;
  }
  state_.num_leds = std::min<uint16_t>(std::max<uint16_t>(requested_leds_, kMinLeds), max_leds_);

  // BLACKSTART only with smooth transition: without it 4.3 would leave the garland black (in 4.3 CHANGE_ON was
  // a build-time setting).
  if (blackstart_ && change_on_) {
    state_.solid = CRGB::Black;
    new_mode_ = state_.led_mode;
    state_.step_mode = 1;
    state_.led_mode = kModeBlack;
  }

  state_.current_palette = kGradientPalettes[0];
  state_.target_palette = kGradientPalettes[palette_fixed_ >= 0 ? palette_fixed_ : 0];  // palette from HA applies at once
  run_mode(state_, state_.led_mode, true);

  random16_set_seed(seed);
  started_ = true;
  notify();
}

// ---------------- loop() ----------------

bool Engine::tick(uint32_t now_ms) {
  if (!started_) return false;
  // Compare via a signed difference: millis() wraps around after 49.7 days. The next iteration is at most one step
  // ahead; if it is further, there were no frames for more than 24.8 days (light off or night light): start from now.
  const int32_t ahead = static_cast<int32_t>(next_iteration_ms_ - now_ms);
  if (ahead > static_cast<int32_t>(kLoopPeriodMs)) next_iteration_ms_ = now_ms;
  else if (ahead > 0) return false;
  uint32_t pending = (now_ms - next_iteration_ms_) / kLoopPeriodMs + 1;
  if (pending > 10) next_iteration_ms_ = now_ms - 9 * kLoopPeriodMs;  // do not catch up after a long pause
  if (demo_reset_pending_) {  // start_demo(): the DEMO_TIME count starts from the first frame after the selection
    demo_time_ = next_iteration_ms_;
    demo_reset_pending_ = false;
  }
  while (static_cast<int32_t>(now_ms - next_iteration_ms_) >= 0) {
    fl_set_millis(next_iteration_ms_);
    run_iteration();
    next_iteration_ms_ += kLoopPeriodMs;
  }
  notify();
  return true;
}

void Engine::run_iteration() {
  State &s = state_;
  demo_check();

  if (palette_blend_timer_.fire(50)) {
    if (!change_on_ || s.step_mode == max_leds_)
      nblendPaletteTowardPalette(s.current_palette, s.target_palette, kPaletteSpeed);
  }

  if (s.palette_time_s > 0) {
    if (s.palchg) {
      if (palette_timer_.fire(s.palette_time_s)) {
        if (palette_fixed_ >= 0) {
          palette_number_ = static_cast<uint8_t>(palette_fixed_);
        } else if (s.palchg == 3) {
          if (palette_number_ < (kPaletteCount - 1))
            palette_number_++;
          else
            palette_number_ = 0;
        }
        s.target_palette = kGradientPalettes[palette_number_];
      }
    }
  }

  if (direct_time_s_ > 0) {
    if (direct_timer_.fire(direct_time_s_)) s.thisdir = s.thisdir * -1;
  }

  // EVERY_N_MILLIS_I(thistimer, thisdelay): the period is taken at creation and updated only after it fires.
  if (!effect_timer_started_) {
    effect_timer_.setPeriod(s.thisdelay);
    effect_timer_.reset();
    effect_timer_started_ = true;
  }
  if (effect_timer_.ready()) {
    effect_timer_.setPeriod(s.thisdelay);
    const uint16_t n = s.num_leds;
    if (change_on_ && (s.step_mode < n) && (s.step_mode > 10) && ((s.led_mode < 220) || (s.led_mode >= 230))) {
      s.start_led = s.step_mode;
      s.end_led = n;
      run_mode(s, s.led_mode, false);
      sparkler(s, spark_ == Spark::kRandom ? rand_spark_ : static_cast<uint8_t>(spark_));
      s.start_led = 0;
      s.end_led = s.step_mode - 5;
      if (new_mode_flag_ == 0) {
        run_mode(s, new_mode_, true);
        new_mode_flag_ = 1;
      } else {
        run_mode(s, new_mode_, false);
      }
    } else {
      s.start_led = 0;
      s.end_led = n;
      run_mode(s, s.led_mode, false);
    }
  }

  if (change_on_ && s.step_mode < s.num_leds) {
    const uint16_t n = s.num_leds;
    uint16_t change_time = (1000L * change_time_s_) / n;
    if (change_time < 20) change_time = 20;
    if (!change_increment_set_) {  // static uint8_t change_increment in loop() of 4.3
      change_increment_ = static_cast<uint8_t>((uint32_t)change_time * n / (1000L * change_time_s_) + 1);
      change_increment_set_ = true;
    }
    if (change_timer_.fire(change_time)) {
      s.step_mode += change_increment_;
      if (s.step_mode >= n) {
        s.led_mode = new_mode_;
        s.step_mode = max_leds_;
        new_mode_flag_ = 0;
      }
      nblendPaletteTowardPalette(s.current_palette, s.target_palette, kPaletteSpeed);
    }
  }

  if (glitter_) add_glitter(s);
  if (candles_) add_candle(s);
  if (background_ != Background::kOff) add_background(s, static_cast<uint8_t>(background_));
}

// ---------------- demo_check() ----------------

uint8_t Engine::effective_demo() const {
  uint8_t d = demorun_;
  if ((d == 3 || d == 4) && my_modes_.empty()) return 2;  // without a "my" list, same as "Random all"
  return d;
}

void Engine::demo_check() {
  if (!demo_active()) return;
  const uint32_t now = get_millisecond_timer();
  if ((now - demo_time_) < (demo_time_s_ * 1000L)) return;
  demo_time_ = now;
  uint8_t pal = random8(0, kPaletteCount);
  if (palette_fixed_ < 0) palette_number_ = pal;
  const uint8_t count = static_cast<uint8_t>(my_modes_.size());
  if (change_on_) {
    uint8_t mode = new_mode_;
    switch (effective_demo()) {
      case 2: mode = random8(0, max_mode()); break;
      case 3:
        if (tek_my_mode_ >= (count - 1)) tek_my_mode_ = 0;
        else tek_my_mode_++;
        mode = my_modes_[tek_my_mode_];
        break;
      case 4: mode = my_modes_[random8(count)]; break;
      case 1:  // D7: after the last one, 0 at once (4.3 also gave the number max_mode, i.e. 42 or 122)
        if (mode >= max_mode() - 1) mode = 0;
        else mode++;
        break;
    }
    start_transition(mode);
  } else {
    state_.target_palette = kGradientPalettes[palette_number_];
    uint8_t &led_mode = state_.led_mode;
    switch (effective_demo()) {
      case 2: led_mode = random8(0, max_mode()); break;
      case 3:
        if (tek_my_mode_ >= (count - 1)) tek_my_mode_ = 0;
        else tek_my_mode_++;
        led_mode = my_modes_[tek_my_mode_];
        break;
      case 4: led_mode = my_modes_[random8(count)]; break;
      case 1:  // D7
        if (led_mode >= max_mode() - 1) led_mode = 0;
        else led_mode++;
        break;
    }
    run_mode(state_, led_mode, true);
    state_.pol_candle = random8(kCandleSpacing);
  }
}

void Engine::start_transition(uint8_t mode) {
  // D6: a new transition in the middle of the previous one completes it first; otherwise, with a DEMO_TIME
  // shorter than the transition, the left part of the garland would show the first effect forever.
  finish_transition(false);
  new_mode_ = mode;
  state_.step_mode = 1;
  new_mode_flag_ = 0;  // D5
  if (spark_ == Spark::kRandom) rand_spark_ = random8(3) + 1;
}

// ---------------- SetMode() and settings ----------------

void Engine::select_mode(uint8_t mode) {
  if (!started_) {
    initial_demo_ = false;
    initial_mode_ = mode;
    return;
  }
  if (demorun_ > 0 && demorun_ < 100) demorun_ += 100;  // SetOff(demorun): demo paused
  if (change_on_) {
    start_transition(mode);
  } else {
    state_.led_mode = mode;
    state_.start_led = 0;
    state_.end_led = state_.num_leds;
    run_mode(state_, mode, true);
  }
  state_.pol_candle = random8(kCandleSpacing);
  republish();
}

void Engine::start_demo() {
  if (!started_) {
    initial_demo_ = true;
    return;
  }
  demorun_ = static_cast<uint8_t>(demo_mode_);
  demo_reset_pending_ = true;  // demo_time_ is set on the first frame in tick(): the light may have been off for a long time
  republish();
}

void Engine::finish_transition(bool init) {
  if (!in_transition()) return;
  state_.led_mode = new_mode_;
  state_.step_mode = max_leds_;
  bool need_init = init || new_mode_flag_ == 0;
  new_mode_flag_ = 0;
  if (need_init) {
    state_.start_led = 0;
    state_.end_led = state_.num_leds;
    run_mode(state_, state_.led_mode, true);
  }
}

void Engine::set_change_on(bool on) {
  if (!on && started_) finish_transition(false);
  change_on_ = on;
}

void Engine::set_num_leds(uint16_t n) {
  if (!started_) {
    requested_leds_ = n;
    return;
  }
  n = std::min<uint16_t>(std::max<uint16_t>(n, kMinLeds), max_leds_);
  if (n == state_.num_leds) return;
  bool was_transition = in_transition();
  if (was_transition) {
    state_.led_mode = new_mode_;
    state_.step_mode = max_leds_;
    new_mode_flag_ = 0;
  }
  state_.num_leds = n;
  change_increment_set_ = false;
  std::fill(state_.leds.begin() + n, state_.leds.end(), CRGB::Black);
  state_.start_led = 0;
  state_.end_led = n;
  run_mode(state_, state_.led_mode, true);
  notify();
}

void Engine::set_demo_mode(DemoMode m) {
  demo_mode_ = m;
  if (!started_) return;
  if (demo_active() || m == DemoMode::kOff)
    demorun_ = static_cast<uint8_t>(m);
  else if (demorun_ > 100)
    demorun_ = static_cast<uint8_t>(m) + 100;
}

void Engine::set_my_modes(std::vector<uint8_t> modes) {
  if (modes.size() > 255) modes.resize(255);
  my_modes_ = std::move(modes);
  if (tek_my_mode_ >= my_modes_.size()) tek_my_mode_ = 0;
}

void Engine::set_running_fire_in_demo(bool on) { running_fire_in_demo_ = on; }

void Engine::set_change_time_s(uint8_t s) {
  change_time_s_ = s < 1 ? 1 : s;
  change_increment_set_ = false;
}

void Engine::set_palette_time_s(uint16_t s) {
  palette_time_s_ = s;
  state_.palette_time_s = s;
}

void Engine::set_palette(int16_t index) {
  if (index >= kPaletteCount) index = kPaletteAuto;
  palette_fixed_ = index < 0 ? kPaletteAuto : index;
  if (palette_fixed_ >= 0) {
    palette_number_ = static_cast<uint8_t>(palette_fixed_);
    state_.target_palette = kGradientPalettes[palette_number_];
  }
  notify();
}

uint8_t Engine::current_mode() const { return in_transition() ? new_mode_ : state_.led_mode; }

void Engine::notify() {
  if (!started_) return;
  int mode = current_mode();
  if (mode != reported_mode_) {
    reported_mode_ = mode;
    if (on_mode_change_) on_mode_change_(static_cast<uint8_t>(mode));
  }
  int pal = palette_number_;
  if (pal != reported_palette_) {
    reported_palette_ = pal;
    if (on_palette_change_) on_palette_change_(static_cast<uint8_t>(pal));
  }
}

void Engine::republish() {
  reported_mode_ = -1;
  reported_palette_ = -1;
  notify();
}

}  // namespace notamesh
