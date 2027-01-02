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

void Strip::select(StripEffect effect) {
  effect_ = effect;
  restart();
}

void Strip::render(uint16_t n) {
  const auto in = [](uint16_t pixel, uint16_t first, uint16_t last) { return pixel + 1 >= first && pixel < last; };
  const auto lit_back = [&](uint16_t i) { return in(i, backlight_.first, backlight_.last); };
  if (static_cast<uint8_t>(effect_) < kStripNativeCount) {
    // The cornice with its wall and the TV backlight are zones: the effect runs on the other LEDs, as if there were no zones.
    const auto on_wall = [&](uint16_t i) { return in(i, cornice_.first, cornice_.last) || in(i, cornice_.wall_first, cornice_.wall_last); };
    uint16_t rest = 0;
    for (uint16_t i = 0; i < n; i++) rest += !lit_back(i) && !on_wall(i);
    const uint16_t trail = frame_steps();
    if (rest > 0)
      strip_frame(effect_, step_, {colors_.data(), static_cast<uint8_t>(colors_.size()), rest, reverse_, seed_, trail}, leds_.data());
    // The cornice breathes at the pace of a picture at speed 50, however fast the effect is.
    const uint32_t step = zone_ms_ / strip_frame_ms(StripEffect::kPictureStars, 50);
    // The frame of the effect is at the start of the buffer. Spread it from the end, so that nothing is overwritten.
    for (uint16_t i = n; i-- > 0;) {
      if (lit_back(i)) leds_[i] = backlight_.color;
      else if (on_wall(i)) leds_[i] = picture_color(theme_dot(effect_, i, colors_.data(), colors_.size(), cornice_), step);
      else leds_[i] = leds_[--rest];
    }
    zone_ms_ += frame_ms();
    return;
  }
  for (uint16_t i = 0; i < n; i++) {
    const PictureDot dot = lit_back(i)                       ? PictureDot{backlight_.color}
                           : effect_ != StripEffect::kPicture ? theme_dot(effect_, i, colors_.data(), colors_.size(), cornice_)
                           : i < picture_.size()              ? picture_[i]
                                                              : PictureDot{};
    leds_[i] = picture_color(dot, step_);
  }
}

}  // namespace notamesh
