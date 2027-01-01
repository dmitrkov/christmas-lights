#include "gallery_clip.h"

#include "curtain_effects.h"

#if __has_include("gallery_clips.h")
#include "gallery_clips.h"
#define HAS_CLIPS 1
#else
#define HAS_CLIPS 0
#endif

namespace notamesh {
namespace gallery {

const Clip *find_clip(const std::string &key) {
#if HAS_CLIPS
  for (const Clip &clip : kClips)
    if (key == clip.key) return &clip;
#endif
  return nullptr;
}

void draw_clip(const Clip &clip, uint8_t step, nmfl::CRGB *leds) {
  const uint8_t picture = clip.steps[step].picture;
  const uint8_t *pixels = clip.pixels + picture * kCurtainLeds;
  const uint8_t *palette = clip.palette + picture / clip.per_palette * 256 * 3;
  for (uint16_t i = 0; i < kCurtainLeds; i++) {
    const uint8_t *c = palette + 3 * pixels[i];
    leds[i] = nmfl::CRGB(c[0], c[1], c[2]);
  }
}

}  // namespace gallery
}  // namespace notamesh
