#include "star.h"

#include <algorithm>
#include <cctype>

namespace notamesh {

using namespace nmfl;

namespace {

constexpr uint32_t kMaxFrameGapMs = 100;  // a longer loop delay slows the effect down instead of making a jump

// a → b for f 0..65535.
uint8_t mix(uint8_t a, uint8_t b, uint16_t f) { return (a * (65535u - f) + b * static_cast<uint32_t>(f) + 32767) / 65535; }

CRGB paint(const StarDot &d, const std::vector<CRGB> &colors) {
  const CRGB &a = colors[d.color % colors.size()];
  const CRGB &b = colors[(d.color + 1) % colors.size()];
  CRGB out;
  for (uint8_t k = 0; k < 3; k++) out[k] = mix(0, mix(mix(a[k], b[k], d.blend), 255, d.white), d.level);
  return out;
}

bool is_hex_color(const std::string &s) {
  return s.size() == 6 && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isxdigit(c); });
}

}  // namespace

std::vector<CRGB> parse_star_colors(const std::string &text, std::string *rejected) {
  std::vector<CRGB> colors;
  for (size_t from = 0; from <= text.size();) {
    const size_t to = std::min(text.find(',', from), text.size());
    std::string token = text.substr(from, to - from);
    from = to + 1;
    token.erase(std::remove_if(token.begin(), token.end(), [](unsigned char c) { return std::isspace(c); }), token.end());
    if (token.empty()) continue;
    const std::string hex = token[0] == '#' ? token.substr(1) : token;
    if (is_hex_color(hex) && colors.size() < kStarMaxColors) {
      colors.push_back(CRGB(static_cast<uint32_t>(std::stoul(hex, nullptr, 16))));
    } else if (rejected != nullptr) {
      if (!rejected->empty()) *rejected += ",";
      *rejected += token;
    }
  }
  return colors;
}

void Star::begin(uint16_t seed, uint32_t now_ms) {
  time_ms_ = seed * 1000u;  // a different pattern every time
  last_frame_ms_ = now_ms;
  started_ = true;
}

void Star::select(StarEffect effect) {
  const bool demo = effect == StarEffect::kDemo;
  if (demo == demo_ && (demo || effect == effect_)) return;
  demo_ = demo;
  shown_ms_ = 0;
  effect_ = demo ? StarEffect::kTwinkle : effect;
  start_fade();
}

void Star::set_colors(const std::vector<CRGB> &colors) {
  if (colors.empty() || colors == colors_) return;
  colors_ = colors;
  start_fade();
}

void Star::start_fade() {
  from_ = leds_;
  fade_ms_ = 0;
}

bool Star::tick(uint32_t now_ms) {
  uint32_t delta = now_ms - last_frame_ms_;
  if (delta < kStarFrameMs) return false;
  last_frame_ms_ = now_ms;
  delta = std::min(delta, kMaxFrameGapMs);
  time_ms_ += delta;
  fade_ms_ = std::min(fade_ms_ + delta, kStarFadeMs);
  shown_ms_ += delta;
  if (demo_ && shown_ms_ >= kStarDemoMs) {
    shown_ms_ = 0;
    effect_ = static_cast<StarEffect>((static_cast<uint8_t>(effect_) + 1) % kStarEffectCount);
    start_fade();
  }
  render();
  return true;
}

void Star::render() {
  const uint16_t fade = fade_ms_ * 65535 / kStarFadeMs;
  for (uint8_t i = 0; i < kStarPixels; i++) {
    const CRGB target = paint(star_dot(effect_, ring_, time_ms_, i, colors_.size()), colors_);
    for (uint8_t k = 0; k < 3; k++) leds_[i][k] = mix(from_[i][k], target[k], fade);
  }
}

}  // namespace notamesh
