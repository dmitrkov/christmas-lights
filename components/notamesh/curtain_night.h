// Night light of the curtain: five warm pictures of the gallery in turn, at their own low brightness. It behaves like the night
// light of the garland (night.h): it fades in from zero, the effects crossfade, there are no flashes.
//
// A picture is a loop of 20 frames, drawn in advance, one string per call of work(); between the frames the light is smooth.
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "fl_fastled.h"
#include "gallery_effects.h"
#include "night.h"

namespace notamesh {

constexpr uint8_t kCurtainNightCount = 5;

// "Night light: name"; an empty string for a wrong index.
const char *curtain_night_name(uint8_t effect);

class CurtainNight {
 public:
  void start(uint16_t max_leds, uint32_t now_ms);  // the first enabled effect, fades in from zero
  void stop();                                     // free the memory
  void work();                                     // draw one more string if there is one
  bool busy() const { return current_.busy() || next_.busy(); }

  // At most one frame per kNightFrameMs. true: a frame was drawn.
  bool tick(uint32_t now_ms);
  const nmfl::CRGB *leds() const { return leds_.data(); }  // final levels: the night brightness is already in
  uint16_t max_leds() const { return leds_.size(); }

  void set_num_leds(uint16_t n) { num_leds_ = n; }
  void set_enabled(uint8_t mask);        // bit i is effect i; 0: all
  void set_brightness_pct(uint8_t pct);  // 3..30: below that "breath" would go dark for a moment

  uint8_t current_effect() const { return effect_; }  // is on, or the crossfade goes to it
  void set_on_effect_change(std::function<void(uint8_t)> cb) { on_effect_change_ = std::move(cb); }

 private:
  struct Loop {
    uint8_t index = 0;
    const GalleryEffect *effect = nullptr;
    std::vector<nmfl::CRGB> frames;
    uint16_t rendered = 0;  // strings ready
    uint32_t time_ms = 0;   // place in the loop

    void begin(uint8_t night);
    bool busy() const { return effect != nullptr && rendered < kGalleryFrames * kCurtainSize; }
    void work();
    bool ready(uint32_t ms) const;                       // the frames for this moment are ready
    uint32_t level(uint16_t led, uint8_t channel) const;  // 0..65280
  };
  bool enabled(uint8_t effect) const { return enabled_ & (1 << effect); }
  uint8_t next_enabled(uint8_t from) const;
  void announce(uint8_t effect);

  Loop current_, next_;
  std::vector<nmfl::CRGB> leds_;
  uint16_t num_leds_ = UINT16_MAX;
  uint8_t enabled_ = (1 << kCurtainNightCount) - 1;
  uint8_t brightness_pct_ = 15;

  uint8_t effect_ = 0;
  uint32_t last_frame_ms_ = 0;
  uint32_t shown_ms_ = 0;      // how long effect_ is on
  uint32_t fade_in_ms_ = 0;    // up to kNightFadeInMs
  uint32_t crossfade_ms_ = 0;  // how long the crossfade current_ -> next_ goes on
  std::function<void(uint8_t)> on_effect_change_;
};

}  // namespace notamesh
