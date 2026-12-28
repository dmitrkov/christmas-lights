// Star tree topper: theme colors, crossfade and "Demo" on top of the effects in star_effects.h. Separate from the
// notamesh engine, like the night light.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "fl_fastled.h"
#include "star_effects.h"

namespace notamesh {

constexpr uint8_t kStarMaxColors = 7;
constexpr uint32_t kStarFrameMs = 20;
constexpr uint32_t kStarFadeMs = 2000;    // crossfade when the effect or the colors change
constexpr uint32_t kStarDemoMs = 120000;  // time of one effect in "Demo"

// RRGGBB colors (# is allowed), comma separated, up to kStarMaxColors. The rest goes to rejected (comma separated),
// unless it is nullptr.
std::vector<nmfl::CRGB> parse_star_colors(const std::string &text, std::string *rejected);

class Star {
 public:
  void begin(uint16_t seed, uint32_t now_ms);
  bool started() const { return started_; }

  void set_ring(StarRing ring) { ring_ = ring; }          // once, before begin()
  void select(StarEffect effect);                        // the same effect: nothing changes
  void set_colors(const std::vector<nmfl::CRGB> &colors);  // empty: the previous colors stay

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
  StarRing ring_ = StarRing::kNotches;
  StarEffect effect_ = StarEffect::kTwinkle;
  uint32_t last_frame_ms_ = 0;
  uint64_t time_ms_ = 0;  // own counter, so a millis() overflow makes no jump
  uint32_t fade_ms_ = 0;
  uint32_t shown_ms_ = 0;  // how long effect_ has been on in "Demo"
};

}  // namespace notamesh
