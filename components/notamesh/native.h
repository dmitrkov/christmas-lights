// Shared by the iDeal Led strip and curtain (strip.h, curtain.h): pace, colors and the start of the original effects.
// Separate from the notamesh engine, like the night light and the star.
#pragma once

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "fl_fastled.h"

namespace notamesh {

class NativePlayer {
 public:
  virtual ~NativePlayer() = default;

  void begin(uint16_t max_leds, uint16_t seed, uint32_t now_ms);
  bool started() const { return started_; }
  void set_on_select(std::function<void()> cb) { on_select_ = std::move(cb); }  // on the first frame of the new effect

  void set_num_leds(uint16_t n) { num_leds_ = n; }  // the rest is dark
  void set_speed(uint8_t speed) { speed_ = speed; }  // 0..100
  void set_colors(const std::vector<nmfl::CRGB> &colors);  // empty: the previous colors stay
  bool take_recolored() { return std::exchange(recolored_, false); }  // did the colors change since the last call

  // true: a frame was drawn.
  bool tick(uint32_t now_ms);
  const nmfl::CRGB *leds() const { return leds_.data(); }
  uint16_t max_leds() const { return leds_.size(); }

 protected:
  explicit NativePlayer(std::vector<nmfl::CRGB> colors) : colors_(std::move(colors)) {}

  void restart() { restart_ = true; }  // an effect was selected: from the first frame
  virtual uint32_t frame_ms() const = 0;
  virtual uint32_t frame_steps() const { return 1; }  // steps of the effect in one frame
  virtual void render(uint16_t n) = 0;  // the first n LEDs of leds_, n is at least 1

  std::vector<nmfl::CRGB> leds_;
  std::vector<nmfl::CRGB> colors_;
  uint8_t speed_ = 50;
  uint32_t seed_ = 0;
  uint32_t step_ = 0;

 private:
  uint16_t num_leds_ = UINT16_MAX;  // all
  bool started_ = false;
  bool restart_ = true;
  bool recolored_ = false;
  uint32_t last_frame_ms_ = 0;
  std::function<void()> on_select_;
};

}  // namespace notamesh
