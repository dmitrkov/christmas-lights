// iDeal Led strip: direction and picture on top of the effects in strip_effects.h; pace and colors are in native.h.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "colors.h"
#include "fl_fastled.h"
#include "native.h"
#include "strip_effects.h"

namespace notamesh {

// Picture: entries separated by commas or spaces, one LED per entry. An entry is a color (#RRGGBB, off or -), then the
// motion after a colon (still, breathe, flash), then the number of LEDs in a row after an asterisk:
// "#FF0000*3, #FFFFFF:breathe, off*2". ideal_led.set_paint_pattern uses the same format. A bad entry gives one dark LED and
// goes to rejected. Everything past max is dropped.
std::vector<PictureDot> parse_picture(const std::string &text, size_t max, std::string *rejected);

class Strip : public NativePlayer {
 public:
  // The default colors of the original controller.
  Strip()
      : NativePlayer({nmfl::CRGB(0xFF0000), nmfl::CRGB(0xFFA300), nmfl::CRGB(0xFFFF00), nmfl::CRGB(0x00FF00),
                      nmfl::CRGB(0x0000FF), nmfl::CRGB(0xFF00FF), nmfl::CRGB(0xFFFFFF)}) {}

  void select(StripEffect effect);  // always from the first frame
  void set_reverse(bool reverse) { reverse_ = reverse; }
  void set_cornice(const Cornice &cornice) { cornice_ = cornice; }
  void set_backlight(const Backlight &backlight) { backlight_ = backlight; }
  void set_picture(std::vector<PictureDot> picture) { picture_ = std::move(picture); }
  const std::vector<PictureDot> &picture() const { return picture_; }

 protected:
  uint32_t frame_ms() const override { return strip_frame_ms(effect_, speed_); }
  uint32_t frame_steps() const override { return strip_frame_steps(effect_, speed_); }
  void render(uint16_t n) override;

 private:
  std::vector<PictureDot> picture_;
  Cornice cornice_;
  Backlight backlight_;
  uint32_t zone_ms_ = 0;  // how long the cornice has been shown in the original effects
  StripEffect effect_ = StripEffect::kEffect01;
  bool reverse_ = false;
};

}  // namespace notamesh
