// Night light: a few slow warm effects at low brightness. Separate from the notamesh engine: no glitter, no
// background and no transition sparks, because they flash.
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "fl_fastled.h"

namespace notamesh {

constexpr uint8_t kNightEffectCount = 5;
constexpr uint32_t kNightFrameMs = 40;
constexpr uint32_t kNightFadeInMs = 3000;        // fade in from black
constexpr uint32_t kNightCrossfadeMs = 8000;     // crossfade between effects
constexpr uint32_t kNightEffectTimeMs = 600000;  // time of one effect

// "Night light: Name"; an empty string for an index out of range.
const char *night_effect_name(uint8_t effect);

class NightLight {
 public:
  // Enter the night light: the first enabled effect, fade in from black.
  void start(uint16_t max_leds, uint16_t seed, uint32_t now_ms);

  // At most one frame per kNightFrameMs. true: a frame was drawn.
  bool tick(uint32_t now_ms);

  // Final levels for the strip: the night light brightness is already applied.
  const nmfl::CRGB *leds() const { return leds_.data(); }
  uint16_t max_leds() const { return leds_.size(); }

  void set_num_leds(uint16_t n) { num_leds_ = n; }
  void set_enabled(uint8_t mask);         // bit i is effect i; 0 means all
  void set_brightness_pct(uint8_t pct);   // 1..30

  // The effect that is shown, or the target of the running crossfade.
  uint8_t current_effect() const { return effect_; }
  void set_on_effect_change(std::function<void(uint8_t)> cb) { on_effect_change_ = std::move(cb); }

 private:
  bool enabled(uint8_t effect) const { return enabled_ & (1 << effect); }
  uint8_t next_enabled(uint8_t from) const;
  void switch_to(uint8_t effect);
  void render();

  std::vector<nmfl::CRGB> leds_;
  uint16_t num_leds_ = 200;
  uint8_t enabled_ = (1 << kNightEffectCount) - 1;
  uint8_t brightness_pct_ = 5;

  uint8_t effect_ = 0;
  uint8_t previous_ = 0;
  uint32_t last_frame_ms_ = 0;
  uint64_t time_ms_ = 0;      // effect time: an own counter, so that the millis() wraparound causes no jump
  uint32_t shown_ms_ = 0;     // how long effect_ has been shown
  uint32_t fade_in_ms_ = 0;   // since the start of the night light, up to kNightFadeInMs
  uint32_t crossfade_ms_ = kNightCrossfadeMs;  // less: a crossfade previous_ -> effect_ is running

  std::function<void(uint8_t)> on_effect_change_;
};

}  // namespace notamesh
