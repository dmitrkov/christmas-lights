// New Year show: a countdown of the last minute, then a minute of fireworks from 00:00. A frame is a pure function of the
// time, so boards with the same clock show the same thing without talking to each other.
#pragma once

#include <cstdint>

#include "fl_fastled.h"

namespace notamesh {

constexpr int32_t kNewYearCountdownMs = 60000;
constexpr int32_t kNewYearShowMs = 60000;
constexpr uint32_t kNewYearFrameMs = 20;

// t: ms from midnight, -60000..59999. Garland: pixel 0 is the bottom of the tree. Star: the order of star_effects.h.
nmfl::CRGB new_year_garland(int32_t t, uint16_t pixel, uint16_t num_leds);
nmfl::CRGB new_year_star(int32_t t, uint8_t pixel);
// Curtain: the whole grid of curtain_effects.h, kCurtainLeds. Yellow fills blue from the bottom, the last ten seconds are digits.
void new_year_curtain(int32_t t, nmfl::CRGB *leds);

// When the show runs. now_ms: UTC, ms; there is no show until the clock of the board is set.
class NewYear {
 public:
  void set_enabled(bool enabled) { enabled_ = enabled; }  // does not affect a rehearsal
  void set_utc_offset_s(int32_t offset) { utc_offset_ms_ = offset * 1000; }  // time zone on December 31; UTC+2 until set
  // The countdown starts with the next minute: boards that get the command in the same minute run together.
  void rehearse(int64_t now_ms);
  bool active(int64_t now_ms, int32_t *t) const;

 private:
  bool enabled_ = true;
  int32_t utc_offset_ms_ = 2 * 3600 * 1000;
  int64_t rehearsal_zero_ms_ = 0;
};

}  // namespace notamesh
