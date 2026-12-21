// Port of addings.h of notamesh 4.3 (TOP_LENGTH 0, TOP_GLITER_ON 0), verbatim.
#include "overlays.h"

namespace notamesh {

using namespace nmfl;

namespace {
DEFINE_GRADIENT_PALETTE(candle_Pal){
    0, 255, 0, 0,        // red
    90, 255, 255, 255,   // full white
    180, 255, 255, 0,    // bright yellow
    255, 255, 255, 255}; // full white
}  // namespace

void add_glitter(State &s) {
  if (random8() < 10) {
    if (s.narrow())
      s.leds[random8(s.num_leds)] += CRGB::White;
    else
      s.leds[random16(s.num_leds)] += CRGB::White;
  }
}

void add_background(State &s, uint8_t color) {
  if (color == 0) return;
  for (uint16_t i = 0; i < s.num_leds; i++) {
    CRGB &p = s.leds[i];
    if ((p.r < 5) && (p.g < 5) && (p.b < 5)) {
      // Original: leds[i].b += CRGB(5,5,5); CRGB converts implicitly to bool (true), so it is += 1.
      if (color == 3)
        p.r += 1;
      else if (color == 2)
        p.g += 1;
      else
        p.b += 1;
    }
  }
}

void add_candle(State &s) {
  uint16_t poz = s.pol_candle;
  CRGBPalette16 myPal = candle_Pal;
  if (s.num_leds > kCandleSpacing) {
    uint16_t kol = s.num_leds / kCandleSpacing;
    for (uint16_t x = 0; x < kol; x++) {
      if (poz < s.num_leds) s.leds[poz] = ColorFromPalette(myPal, random8(255));
      poz += kCandleSpacing;
    }
  }
}

void sparkler(State &s, uint8_t n) {
  uint8_t kol = 3;
  CRGB *leds = s.leds.data();
  const uint16_t step = s.step_mode;
  if (step < 10)
    kol = step / 3;
  else {
    for (uint8_t x = 0; x < 10; x++) leds[step - x] = CRGB::Black;
    switch (n) {
      case 1: for (uint8_t x = 0; x < kol; x++) leds[step - random8(kol * 2)] = CRGB::White; break;
      case 2: leds[step - 1] = CRGB::White; break;
      case 3: leds[step] = CRGB::White; leds[step - 1] = CRGB::Red; leds[step - 2] = CRGB::Violet; break;
    }
  }
}

}  // namespace notamesh
