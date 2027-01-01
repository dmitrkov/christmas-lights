#include "strip.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

namespace {

// "#FFFFFF:breathe" → a dot; false: a bad entry.
bool parse_dot(const std::string &text, PictureDot *dot) {
  const size_t colon = text.find(':');
  const std::string color = text.substr(0, colon);
  if (color != "off" && color != "-" && !parse_color(color, &dot->color)) return false;
  if (colon == std::string::npos) return true;
  const std::string motion = text.substr(colon + 1);
  if (motion == "still") dot->motion = Motion::kStill;
  else if (motion == "breathe") dot->motion = Motion::kBreathe;
  else if (motion == "flash") dot->motion = Motion::kFlash;
  else return false;
  return true;
}

// "3" → 3, at most max; 0: a bad entry.
size_t parse_count(const std::string &text, size_t max) {
  size_t count = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') return 0;
    count = std::min<size_t>(count * 10 + (c - '0'), max);
  }
  return count;
}

}  // namespace

std::vector<PictureDot> parse_picture(const std::string &text, size_t max, std::string *rejected) {
  constexpr const char *kSeparators = ", \t\r\n";
  std::vector<PictureDot> picture;
  size_t from = text.find_first_not_of(kSeparators);
  while (from != std::string::npos && picture.size() < max) {
    const size_t to = std::min(text.find_first_of(kSeparators, from), text.size());
    const std::string token = text.substr(from, to - from);
    from = text.find_first_not_of(kSeparators, to);

    const size_t star = token.find('*');
    PictureDot dot;
    size_t count = star == std::string::npos ? 1 : parse_count(token.substr(star + 1), max);
    if (count == 0 || !parse_dot(token.substr(0, star), &dot)) {
      reject(token, rejected);
      dot = {};
      count = 1;
    }
    picture.insert(picture.end(), std::min(count, max - picture.size()), dot);
  }
  return picture;
}

void Strip::begin(uint16_t max_leds, uint16_t seed, uint32_t now_ms) {
  leds_.assign(max_leds, CRGB(0));
  seed_ = seed;
  last_frame_ms_ = now_ms;
  started_ = true;
}

void Strip::select(StripEffect effect) {
  effect_ = effect;
  restart_ = true;
}

void Strip::set_colors(const std::vector<CRGB> &colors) {
  if (!colors.empty()) colors_ = colors;
}

bool Strip::tick(uint32_t now_ms) {
  const uint32_t frame_ms = strip_frame_ms(effect_, speed_);
  const uint32_t passed = now_ms - last_frame_ms_;
  if (restart_) {
    restart_ = false;
    step_ = 0;
    last_frame_ms_ = now_ms;
    if (on_select_) on_select_();
  } else if (passed < frame_ms) {
    return false;
  } else {
    step_++;
    // A small loop delay does not add up; after a long pause there is no catching up.
    last_frame_ms_ = passed < 2 * frame_ms ? last_frame_ms_ + frame_ms : now_ms;
  }
  render();
  return true;
}

void Strip::render() {
  const uint16_t n = std::min<uint16_t>(num_leds_, leds_.size());
  std::fill(leds_.begin() + n, leds_.end(), CRGB(0));
  if (n == 0) return;
  if (static_cast<uint8_t>(effect_) < kStripNativeCount) {
    strip_frame(effect_, step_, {colors_.data(), static_cast<uint8_t>(colors_.size()), n, reverse_, seed_}, leds_.data());
    return;
  }
  for (uint16_t i = 0; i < n; i++) {
    const PictureDot dot = effect_ != StripEffect::kPicture ? theme_dot(effect_, i, colors_.data(), colors_.size(), cornice_)
                           : i < picture_.size()            ? picture_[i]
                                                            : PictureDot{};
    leds_[i] = picture_color(dot, step_);
  }
}

}  // namespace notamesh
