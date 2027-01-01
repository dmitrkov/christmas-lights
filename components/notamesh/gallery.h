// Gallery player: the list of pictures, the time of each one, the pace. The pictures are in gallery_effects.h.
//
// A loop of 20 frames is drawn once and stays in memory (24 KB): without an FPU, sines and powers are too slow for every frame.
// One call of work() draws one string, so the ESPHome loop does not stop; until the first frame is ready, the old picture stays.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "fl_fastled.h"
#include "gallery_clip.h"
#include "gallery_effects.h"

namespace notamesh {

// How long a frame of a picture is on. The pace is the same as in the ideal_led fork: 50 is as drawn, +25 is twice as fast. The
// original controller cannot show a frame for less than 0.1 s, so the fork skips some of them; here all are shown.
uint16_t gallery_frame_ms(const GalleryEffect &effect, uint8_t speed);

// The start of the list, up to max bytes, without a cut picture at the end.
std::string fit_items(const std::string &items, size_t max);

class Gallery {
 public:
  void begin(uint16_t max_leds, uint32_t now_ms);
  bool started() const { return !leds_.empty(); }

  // "my:spiral.ice, my:snow": pictures separated by commas, in turn, interval_s seconds each (0: only the first one). Unknown
  // ones go to rejected. false: none is known, the show did not change.
  bool play(const std::string &items, uint32_t interval_s, std::string *rejected);
  void restart() { switch_to(index_); }  // the effect was selected again: the time starts over
  const std::string &item() const { return items_[index_].name; }
  void set_on_item(std::function<void(const std::string &)> cb) { on_item_ = std::move(cb); }  // on the first frame of a picture

  void set_speed(uint8_t speed) { speed_ = speed; }  // 0..100; not for night pictures and ready animations
  void set_num_leds(uint16_t n) { num_leds_ = n; }    // the rest is dark

  bool busy() const { return items_[index_].clip == nullptr && rendered_ < kGalleryFrames * kCurtainSize; }
  void work();  // draw one more string

  // true: a frame was drawn.
  bool tick(uint32_t now_ms);
  const nmfl::CRGB *leds() const { return leds_.data(); }
  uint16_t max_leds() const { return leds_.size(); }

 private:
  struct Item {
    std::string name;
    const GalleryEffect *effect = nullptr;  // drawn here
    const GalleryPalette *palette = nullptr;
    const gallery::Clip *clip = nullptr;  // or a ready animation
    bool find();
  };
  void switch_to(size_t index);
  // How many steps are in the loop and how long the step at_ is
  uint8_t steps() const;
  uint16_t step_ms() const;
  bool draw(uint8_t step);  // a step of the loop to leds_; false: the frame is not ready

  std::vector<Item> items_ = first();
  static std::vector<Item> first();
  size_t index_ = 0;
  uint32_t interval_ms_ = 0;
  uint8_t speed_ = 50;
  uint16_t num_leds_ = UINT16_MAX;

  std::vector<nmfl::CRGB> leds_;
  std::vector<nmfl::CRGB> loop_;  // 20 frames of 400
  uint16_t rendered_ = 0;         // strings ready since the start of the loop
  uint8_t at_ = 0;                // the step that is on
  bool fresh_ = true;             // the picture has not shown a frame yet
  uint32_t frame_from_ms_ = 0;
  uint32_t shown_from_ms_ = 0;
  std::function<void(const std::string &)> on_item_;
};

}  // namespace notamesh
