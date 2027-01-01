#include "curtain_night.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

namespace {

constexpr uint32_t kMaxFrameGapMs = 100;  // a longer loop delay slows the effect down, it does not jump

struct Night {
  const char *key;  // picture in gallery_pictures.cpp
  const char *name;
};
constexpr Night kNights[kCurtainNightCount] = {
    {"embers", "Night light: Embers"},
    {"breath", "Night light: Breath"},
    {"candle", "Night light: Candle"},
    {"fireflies", "Night light: Fireflies"},
    {"sunset", "Night light: Sunset"},
};

const GalleryPalette *own_colors() {  // night pictures have no palette, but the functions need one
  const GalleryEffect *effect;
  const GalleryPalette *palette;
  find_gallery(kNights[0].key, &effect, &palette);
  return palette;
}

}  // namespace

const char *curtain_night_name(uint8_t effect) { return effect < kCurtainNightCount ? kNights[effect].name : ""; }

void CurtainNight::Loop::begin(uint8_t night) {
  const GalleryPalette *palette;
  index = night;
  find_gallery(kNights[index].key, &effect, &palette);
  frames.resize(kGalleryFrames * kCurtainLeds);
  rendered = 0;
  time_ms = 0;
}

void CurtainNight::Loop::work() {
  const uint8_t frame = rendered / kCurtainSize, x = rendered % kCurtainSize;
  CRGB *out = &frames[frame * kCurtainLeds + x * kCurtainSize];
  for (uint8_t y = 0; y < kCurtainSize; y++) out[y] = gallery_pixel(*effect, *own_colors(), frame, x, y);
  rendered++;
}

bool CurtainNight::Loop::ready(uint32_t ms) const {
  const uint32_t frame = ms / (effect->step * 100) % kGalleryFrames;
  return rendered >= std::min<uint32_t>(frame + 2, kGalleryFrames) * kCurtainSize;
}

uint32_t CurtainNight::Loop::level(uint16_t led, uint8_t channel) const {
  const uint32_t step_ms = effect->step * 100;
  const uint32_t frame = time_ms / step_ms % kGalleryFrames, part = time_ms % step_ms * 256 / step_ms;
  const uint8_t a = frames[frame * kCurtainLeds + led][channel];
  const uint8_t b = frames[(frame + 1) % kGalleryFrames * kCurtainLeds + led][channel];
  return a * (256 - part) + b * part;
}

void CurtainNight::start(uint16_t max_leds, uint32_t now_ms) {
  leds_.assign(max_leds, CRGB(0));
  last_frame_ms_ = now_ms;
  shown_ms_ = fade_in_ms_ = crossfade_ms_ = 0;
  next_ = {};
  const uint8_t first = next_enabled(kCurtainNightCount - 1);
  current_.begin(first);
  announce(first);
}

void CurtainNight::stop() {
  current_ = next_ = {};
  std::vector<CRGB>().swap(leds_);
}

void CurtainNight::work() {
  if (current_.busy())
    current_.work();
  else if (next_.busy())
    next_.work();
}

void CurtainNight::set_enabled(uint8_t mask) {
  constexpr uint8_t kAll = (1 << kCurtainNightCount) - 1;
  enabled_ = mask & kAll ? mask & kAll : kAll;
}

void CurtainNight::set_brightness_pct(uint8_t pct) { brightness_pct_ = std::min<uint8_t>(std::max<uint8_t>(pct, 3), 30); }

uint8_t CurtainNight::next_enabled(uint8_t from) const {
  uint8_t e = from;
  do {
    e = (e + 1) % kCurtainNightCount;
  } while (!enabled(e));
  return e;
}

void CurtainNight::announce(uint8_t effect) {
  effect_ = effect;
  if (on_effect_change_) on_effect_change_(effect);
}

bool CurtainNight::tick(uint32_t now_ms) {
  if (current_.effect == nullptr) return false;
  const uint32_t passed = std::min(now_ms - last_frame_ms_, kMaxFrameGapMs);
  if (passed < kNightFrameMs || !current_.ready(current_.time_ms + passed)) return false;
  last_frame_ms_ = now_ms;
  const uint32_t loop_ms = current_.effect->step * 100 * kGalleryFrames;
  current_.time_ms = (current_.time_ms + passed) % loop_ms;
  fade_in_ms_ = std::min(fade_in_ms_ + passed, kNightFadeInMs);
  shown_ms_ += passed;

  // The next one was turned off while it was drawn: choose again
  if (next_.effect != nullptr && crossfade_ms_ == 0 && !enabled(next_.index)) next_ = {};
  if (next_.effect == nullptr) {
    const uint8_t upcoming = next_enabled(effect_);
    // The effect was turned off or its time is over: prepare the next one; this one stays on until it is ready
    if (upcoming != effect_ && (shown_ms_ >= kNightEffectTimeMs || !enabled(effect_))) {
      next_.begin(upcoming);
      crossfade_ms_ = 0;
    }
  } else if (!next_.busy()) {
    if (crossfade_ms_ == 0) announce(next_.index);
    next_.time_ms = (next_.time_ms + passed) % (next_.effect->step * 100 * kGalleryFrames);
    crossfade_ms_ += passed;
    if (crossfade_ms_ >= kNightCrossfadeMs) {
      current_ = std::move(next_);
      next_ = {};
      shown_ms_ = crossfade_ms_ = 0;
    }
  }

  const uint32_t mix = next_.effect != nullptr ? crossfade_ms_ * 256 / kNightCrossfadeMs : 0;  // 0..255
  // The fade-in is quadratic: near zero the eye sees every level
  const uint32_t fade = fade_in_ms_ * 256 / kNightFadeInMs, dim = brightness_pct_ * fade * fade;  // up to 30 * 65536
  const uint16_t n = std::min<uint16_t>({num_leds_, static_cast<uint16_t>(leds_.size()), kCurtainLeds});
  for (uint16_t i = 0; i < n; i++)
    for (uint8_t c = 0; c < 3; c++) {
      uint32_t level = current_.level(i, c);
      if (mix > 0) level = (level * (256 - mix) + next_.level(i, c) * mix) >> 8;
      leds_[i][c] = (static_cast<uint64_t>(level) * dim / 100 + (1u << 23)) >> 24;
    }
  std::fill(leds_.begin() + n, leds_.end(), CRGB(0));
  return true;
}

}  // namespace notamesh
