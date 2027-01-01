// iDeal Led strip: pace, colors, direction and the picture on top of the effects in strip_effects.h. Separate from the
// notamesh engine, like the night light and the star.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "colors.h"
#include "fl_fastled.h"
#include "strip_effects.h"

namespace notamesh {

// Picture: entries separated by commas or spaces, one LED per entry. An entry is a color (#RRGGBB, off or -), then the
// motion after a colon (still, breathe, flash), then the number of LEDs in a row after an asterisk:
// "#FF0000*3, #FFFFFF:breathe, off*2". ideal_led.set_paint_pattern uses the same format. A bad entry gives one dark LED and
// goes to rejected. Everything past max is dropped.
std::vector<PictureDot> parse_picture(const std::string &text, size_t max, std::string *rejected);

class Strip {
 public:
  void begin(uint16_t max_leds, uint16_t seed, uint32_t now_ms);
  bool started() const { return started_; }

  void select(StripEffect effect);  // always from the first frame
  void set_on_select(std::function<void()> cb) { on_select_ = std::move(cb); }  // on the first frame of the new effect

  void set_num_leds(uint16_t n) { num_leds_ = n; }  // the rest of the strip is dark
  void set_speed(uint8_t speed) { speed_ = speed; }  // 0..100
  void set_reverse(bool reverse) { reverse_ = reverse; }
  void set_colors(const std::vector<nmfl::CRGB> &colors);  // empty: the previous colors stay
  void set_cornice(uint16_t first, uint16_t last) { cornice_ = {first, last}; }
  void set_picture(std::vector<PictureDot> picture) { picture_ = std::move(picture); }
  const std::vector<PictureDot> &picture() const { return picture_; }

  // true: a frame was drawn.
  bool tick(uint32_t now_ms);
  const nmfl::CRGB *leds() const { return leds_.data(); }
  uint16_t max_leds() const { return leds_.size(); }

 private:
  void render();

  std::vector<nmfl::CRGB> leds_;
  // The default colors of the original controller.
  std::vector<nmfl::CRGB> colors_{nmfl::CRGB(0xFF0000), nmfl::CRGB(0xFFA300), nmfl::CRGB(0xFFFF00), nmfl::CRGB(0x00FF00),
                                  nmfl::CRGB(0x0000FF), nmfl::CRGB(0xFF00FF), nmfl::CRGB(0xFFFFFF)};
  std::vector<PictureDot> picture_;
  Cornice cornice_;
  StripEffect effect_ = StripEffect::kEffect01;
  uint16_t num_leds_ = UINT16_MAX;  // the whole strip
  uint8_t speed_ = 50;
  bool reverse_ = false;

  bool started_ = false;
  bool restart_ = true;
  uint32_t seed_ = 0;
  uint32_t step_ = 0;
  uint32_t last_frame_ms_ = 0;
  std::function<void()> on_select_;
};

}  // namespace notamesh
