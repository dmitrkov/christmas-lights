// A ready animation of the gallery: a palette, frames of 20 x 20 color numbers and the order of the frames. It is for your own
// gallery_clips.h with an array "constexpr Clip kClips[]". The animations of the original controller belong to its maker, so this
// repository does not have them; the firmware builds without this file.
#pragma once

#include <cstdint>
#include <string>

#include "fl_fastled.h"

namespace notamesh {
namespace gallery {

struct ClipStep {
  uint8_t picture;  // frame number
  uint8_t ticks;    // in units of 10 ms
};

struct Clip {
  const char *key;         // the name in play_gallery
  const uint8_t *palette;  // R, G, B; there can be several palettes of 256 colors
  const uint8_t *pixels;   // frames of 400, string by string
  const ClipStep *steps;
  uint8_t count;        // steps in the loop
  uint8_t per_palette;  // this many frames in a row share a palette
};

// nullptr: there is no such animation in this build.
const Clip *find_clip(const std::string &key);
// The frame of a step: all 400 pixels.
void draw_clip(const Clip &clip, uint8_t step, nmfl::CRGB *leds);

}  // namespace gallery
}  // namespace notamesh
