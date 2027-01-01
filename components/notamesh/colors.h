// Colors from Home Assistant text: "Colors" of the star and the strip, the picture of single LEDs.
#pragma once

#include <string>
#include <vector>

#include "fl_fastled.h"

namespace notamesh {

constexpr uint8_t kMaxColors = 7;

// RRGGBB, a leading # is allowed. false: not a color, out is unchanged.
bool parse_color(const std::string &token, nmfl::CRGB *out);

// Comma separated colors, up to kMaxColors. The rest goes to rejected (comma separated), unless it is nullptr.
std::vector<nmfl::CRGB> parse_colors(const std::string &text, std::string *rejected);

// Add a bad entry to the comma separated list.
void reject(const std::string &token, std::string *rejected);

}  // namespace notamesh
