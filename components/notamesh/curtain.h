// iDeal Led curtain: simple effects of the original controller (curtain_effects.h); pace and colors are in native.h.
#pragma once

#include <cstdint>

#include "curtain_effects.h"
#include "fl_fastled.h"
#include "native.h"

namespace notamesh {

class Curtain : public NativePlayer {
 public:
  // The default colors of the phone app for curtains.
  Curtain()
      : NativePlayer({nmfl::CRGB(0xFF0000), nmfl::CRGB(0xFF8000), nmfl::CRGB(0xFFFF00), nmfl::CRGB(0x00FF00),
                      nmfl::CRGB(0x00FFFF), nmfl::CRGB(0x0000FF), nmfl::CRGB(0x8000FF)}) {}

  void select(CurtainEffect effect);  // always from the first frame

 protected:
  uint32_t frame_ms() const override { return curtain_frame_ms(speed_); }
  void render(uint16_t n) override;

 private:
  CurtainEffect effect_ = CurtainEffect::kEffect01;
};

}  // namespace notamesh
