#include "native.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

void NativePlayer::begin(uint16_t max_leds, uint16_t seed, uint32_t now_ms) {
  leds_.assign(max_leds, CRGB(0));
  seed_ = seed;
  last_frame_ms_ = now_ms;
  started_ = true;
}

void NativePlayer::set_colors(const std::vector<CRGB> &colors) {
  if (colors.empty() || colors == colors_) return;
  colors_ = colors;
  recolored_ = true;
}

bool NativePlayer::tick(uint32_t now_ms) {
  const uint32_t period = frame_ms();
  const uint32_t passed = now_ms - last_frame_ms_;
  if (restart_) {
    restart_ = false;
    step_ = 0;
    last_frame_ms_ = now_ms;
    if (on_select_) on_select_();
  } else if (passed < period) {
    return false;
  } else {
    step_ += frame_steps();
    // A small loop delay does not add up; after a long pause there is no catching up.
    last_frame_ms_ = passed < 2 * period ? last_frame_ms_ + period : now_ms;
  }
  const uint16_t n = std::min<uint16_t>(num_leds_, leds_.size());
  std::fill(leds_.begin() + n, leds_.end(), CRGB(0));
  if (n > 0) render(n);
  return true;
}

}  // namespace notamesh
