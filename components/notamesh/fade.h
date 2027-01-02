// Smooth transition between effects: the last frame on display fades into the new effect. It works on the levels that go to the
// string, so it does not matter who draws: the engine, an original effect, the gallery or the night light.
#pragma once

#include <cstdint>
#include <vector>

#include "fl_fastled.h"

namespace notamesh {

constexpr uint32_t kFadeMs = 3000;
constexpr uint32_t kFadeFrameMs = 20;
constexpr uint32_t kMaxFrameGapMs = 100;  // a longer loop delay slows the fade or the effect down instead of making a jump

// a → b for f 0..65535.
inline uint8_t mix(uint8_t a, uint8_t b, uint16_t f) { return (a * (65535u - f) + b * static_cast<uint32_t>(f) + 32767) / 65535; }

class Fade {
 public:
  void set_enabled(bool enabled);  // off by default; turning it off stops the fade
  bool enabled() const { return enabled_; }

  void arm() { armed_ = enabled_; }  // the effect changed: start with its first new frame
  bool armed() const { return armed_; }
  void cancel() { armed_ = active_ = false; }  // after a dark light or the New Year show: no fade
  void begin(std::vector<nmfl::CRGB> from, uint32_t now_ms);  // from: the frame that is on now

  bool active() const { return active_; }
  bool due(uint32_t now_ms) const { return active_ && now_ms - last_ms_ >= kFadeFrameMs; }  // time for a frame, even if the effect has none
  void advance(uint32_t now_ms);  // once per frame, before mix(); after the last frame active() is false
  nmfl::CRGB mix(uint16_t led, const nmfl::CRGB &target) const;

 private:
  std::vector<nmfl::CRGB> from_;
  bool enabled_ = false;
  bool armed_ = false;
  bool active_ = false;
  uint32_t last_ms_ = 0;
  uint32_t passed_ms_ = 0;
};

}  // namespace notamesh
