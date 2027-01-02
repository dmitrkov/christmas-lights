#include "fade.h"

#include <algorithm>
#include <utility>

namespace notamesh {

using namespace nmfl;

void Fade::set_enabled(bool enabled) {
  enabled_ = enabled;
  if (!enabled) cancel();
}

void Fade::begin(std::vector<CRGB> from, uint32_t now_ms) {
  from_ = std::move(from);
  armed_ = false;
  active_ = true;
  last_ms_ = now_ms;
  passed_ms_ = 0;
}

void Fade::advance(uint32_t now_ms) {
  passed_ms_ = std::min(passed_ms_ + std::min(now_ms - last_ms_, kMaxFrameGapMs), kFadeMs);
  last_ms_ = now_ms;
  if (passed_ms_ == kFadeMs) active_ = false;
}

CRGB Fade::mix(uint16_t led, const CRGB &target) const {
  if (led >= from_.size()) return target;
  const uint16_t f = passed_ms_ * 65535 / kFadeMs;
  CRGB out;
  for (uint8_t k = 0; k < 3; k++) out[k] = notamesh::mix(from_[led][k], target[k], f);
  return out;
}

}  // namespace notamesh
