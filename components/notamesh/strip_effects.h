// Effects of an iDeal Led strip: the 20 modes of the original controller, recreated from a recording of its data signal, and
// pictures made of single LEDs. Pure functions of the step and the pixel; the pace and the settings are in strip.h.
//
// The recording has only 100 pixels and seven colors (two for Style). In Effect 10 on 185 pixels a segment is 26 pixels long
// (from a photo), so it is the strip divided by the number of colors; Effect 01 has the same layout. The segments with tails
// (14), the soft ones (23) and the gradient (8) do not depend on the number of colors, so they are constants here. The bar of
// Effect 05 is half of the strip: on 185 pixels a photo shows more than 68 in a row, not 50; Style 02 and 08 are the same.
#pragma once

#include <cstdint>

#include "fl_fastled.h"

namespace notamesh {

// The numbers are also in STRIP_EFFECTS (__init__.py).
enum class StripEffect : uint8_t {
  kEffect01 = 0,  // sparks
  kEffect02,      // fill from the end
  kEffect03,      // fill from the edges and from the middle
  kEffect04,      // one dot of every color
  kEffect05,      // long bar
  kEffect06,      // stacking
  kEffect07,      // segments with tails
  kEffect08,      // soft segments
  kEffect09,      // gradient
  kEffect10,      // solid segments
  kStyle01,       // plain color
  kStyle02,       // two halves
  kStyle03,       // stacking over a background
  kStyle04,       // segments with tails over a background
  kStyle05,       // soft segments over a background
  kStyle06,       // every fourth dot
  kStyle07,       // one dot
  kStyle08,       // long bar over a background
  kStyle09,       // breathing, the colors take turns
  kStyle10,       // flashes, the colors take turns
  kPictureStars,     // pictures in the theme colors: stars
  kPictureSegments,  // segments
  kPictureWave,      // breathing wave
  kPicture,          // the picture set from HA
};
constexpr uint8_t kStripNativeCount = 20;

struct StripScene {
  const nmfl::CRGB *colors;  // Effect takes all of them, Style the first two: color and background
  uint8_t count;             // 1..7
  uint16_t num_leds;         // from 1
  bool reverse;
  uint32_t seed;  // sparks of Effect 01
  uint16_t trail = 1;  // Effect 06 and Style 03: how many pixels the running dot lights; one in the original
};

// Frame of an original effect: step is the frame number since the effect was selected.
void strip_frame(StripEffect effect, uint32_t step, const StripScene &scene, nmfl::CRGB *leds);

// Frame time for a speed of 0..100 and how many steps of the effect it takes. The pace is the one of the original controller, but
// Effect 06 and Style 03 are 30 times faster: they would need 18 minutes to stack 180 LEDs.
uint32_t strip_frame_ms(StripEffect effect, uint8_t speed);
uint32_t strip_frame_steps(StripEffect effect, uint8_t speed);

enum class Motion : uint8_t { kStill = 0, kBreathe = 1, kFlash = 2 };

struct PictureDot {
  nmfl::CRGB color{0};
  Motion motion = Motion::kStill;
};

// "Cornice": the LEDs first..last, counted from 1, have a pattern of their own. 0: no cornice. wall_first..wall_last is the whole
// wall with it: on both sides of the cornice it breathes in the last color. 0: only the cornice. The original effects run on the
// rest of the strip (strip.cpp).
struct Cornice {
  uint16_t first = 0;
  uint16_t last = 0;
  uint16_t wall_first = 0;
  uint16_t wall_last = 0;
};

// The TV backlight: the LEDs first..last, counted from 1, in a plain color. 0: none. The effects go around it, as around the cornice.
struct Backlight {
  uint16_t first = 0;
  uint16_t last = 0;
  nmfl::CRGB color{0};
};

// A dot of a theme picture: kPictureStars, kPictureSegments or kPictureWave.
PictureDot theme_dot(StripEffect effect, uint16_t pixel, const nmfl::CRGB *colors, uint8_t count, const Cornice &cornice);

// The color of a picture dot at the given step.
nmfl::CRGB picture_color(const PictureDot &dot, uint32_t step);

}  // namespace notamesh
