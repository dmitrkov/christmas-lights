#include "colors.h"

#include <algorithm>
#include <cctype>

namespace notamesh {

using namespace nmfl;

bool parse_color(const std::string &token, CRGB *out) {
  const std::string hex = !token.empty() && token[0] == '#' ? token.substr(1) : token;
  if (hex.size() != 6 || !std::all_of(hex.begin(), hex.end(), [](unsigned char c) { return std::isxdigit(c); })) return false;
  *out = CRGB(static_cast<uint32_t>(std::stoul(hex, nullptr, 16)));
  return true;
}

void reject(const std::string &token, std::string *rejected) {
  if (rejected == nullptr) return;
  if (!rejected->empty()) *rejected += ",";
  *rejected += token;
}

std::vector<CRGB> parse_colors(const std::string &text, std::string *rejected) {
  std::vector<CRGB> colors;
  for (size_t from = 0; from <= text.size();) {
    const size_t to = std::min(text.find(',', from), text.size());
    std::string token = text.substr(from, to - from);
    from = to + 1;
    token.erase(std::remove_if(token.begin(), token.end(), [](unsigned char c) { return std::isspace(c); }), token.end());
    if (token.empty()) continue;
    CRGB color(0);
    if (colors.size() < kMaxColors && parse_color(token, &color))
      colors.push_back(color);
    else
      reject(token, rejected);
  }
  return colors;
}

}  // namespace notamesh
