// Star tree topper: theme colors, crossfade and "Demo" on top of the effects in star_effects.h. Separate from the
// notamesh engine, like the night light.
#pragma once

#include <cstdint>
#include <vector>

#include "colors.h"
#include "fade.h"
#include "fl_fastled.h"
#include "star_effects.h"

namespace notamesh {

constexpr uint32_t kStarFrameMs = 20;
constexpr uint32_t kStarFadeMs = kFadeMs;  // crossfade when the effect or the colors change
constexpr uint32_t kStarDemoMs = 120000;  // time of one effect in "Demo"

class Star {
 public:
  void begin(uint16_t seed, uint32_t now_ms);
  bool started() const { return started_; }

  void set_ring(StarRing ring) { ring_ = ring; }          // once, before begin()
  void select(StarEffect effect);                        // the same effect: nothing changes
  void set_colors(const std::vector<nmfl::CRGB> &colors);  // empty: the previous colors stay
  void set_smooth(bool smooth);                          // false: no crossfade; on by default

  // One frame at most every kStarFrameMs. true: a frame was drawn.
  bool tick(uint32_t now_ms);
  const nmfl::CRGB *leds() const { return leds_.data(); }

  // The effect that is on; in "Demo", the current step.
  StarEffect current_effect() const { return effect_; }

 private:
  void start_fade();
  void render();

  // Black is explicit: the empty CRGB constructor leaves garbage in memory.
  std::vector<nmfl::CRGB> leds_ = std::vector<nmfl::CRGB>(kStarPixels, nmfl::CRGB(0));
  std::vector<nmfl::CRGB> from_ = leds_;  // the frame the crossfade starts from
  std::vector<nmfl::CRGB> colors_{nmfl::CRGB(0x0A28C8), nmfl::CRGB(0x3C96FF), nmfl::CRGB(0xC8E6FF)};  // "Winter night"

  bool started_ = false;
  bool demo_ = false;
  bool smooth_ = true;
  StarRing ring_ = StarRing::kNotches;
  StarEffect effect_ = StarEffect::kTwinkle;
  uint32_t last_frame_ms_ = 0;
  uint64_t time_ms_ = 0;  // own counter, so a millis() overflow makes no jump
  uint32_t fade_ms_ = 0;
  uint32_t shown_ms_ = 0;  // how long effect_ has been on in "Demo"
};

}  // namespace notamesh
