#include "names.h"

#include <cstdio>
#include <string>

#include "effects.h"

namespace notamesh {

namespace {

// Names 0..41 follow the effect function (docs/research, section 4); the variant number is the order in which
// the function appears.
const char *const kBaseNames[kBaseModes] = {
    "00 Blend wave",         "01 Rainbow beat",       "02 Two sines 1",       "03 One sine 1",
    "04 Noise 1",            "05 Two sines 2",        "06 One sine 2",        "07 Juggle 1",
    "08 Matrix 1",           "09 Two sines 3",        "10 One sine 3",        "11 Three sines 1",
    "12 Serendipitous",      "13 One sine 4",         "14 Two sines 4",       "15 Matrix 2",
    "16 Noise 2",            "17 Plasma 1",           "18 Two sines 5",       "19 Rainbow march 1",
    "20 Three sines 2",      "21 Rainbow march 2",    "22 Noise 16 random",   "23 One sine 5",
    "24 Plasma 2",           "25 Confetti 1",         "26 Two sines 6",       "27 Matrix 3",
    "28 One sine 6",         "29 Confetti 2",         "30 Plasma 3",          "31 Juggle 2",
    "32 One sine 7",         "33 Three sines 3",      "34 Rainbow march 3",   "35 Plasma 4",
    "36 Confetti 3",         "37 Noise 16",           "38 Noise 3",           "39 Fire",
    "40 Candles",            "41 Color waves",
};

std::vector<std::string> build_running_fire_names() {
  std::vector<std::string> names;
  for (uint8_t mode = kBaseModes; mode < kAllModes; mode++) {
    uint8_t mode_x = mode - kBaseModes;
    char buf[48];
    // Program and variant as strobe_mode() computes them: running_fire(mode_x >> 3, (mode_x >> 1) % 3, ...).
    std::snprintf(buf, sizeof(buf), "%d Running fire %d-%d", mode, (mode_x >> 3) + 1, ((mode_x >> 1) % 3) + 1);
    names.emplace_back(buf);
  }
  return names;
}

}  // namespace

const char *mode_name(uint8_t mode) {
  if (mode < kBaseModes) return kBaseNames[mode];
  if (mode < kAllModes) {
    static const std::vector<std::string> names = build_running_fire_names();
    return names[mode - kBaseModes].c_str();
  }
  return "";
}

const std::vector<uint8_t> &ha_effect_modes() {
  static const std::vector<uint8_t> modes = [] {
    std::vector<uint8_t> v;
    for (uint8_t m = 0; m < kBaseModes; m++) v.push_back(m);
    // In each program (8 numbers), offsets 0, 2, 4 give the three distinct variants (mode_x >> 1) % 3.
    for (uint8_t p = 0; p < 10; p++)
      for (uint8_t off : {0, 2, 4}) v.push_back(kBaseModes + p * 8 + off);
    return v;
  }();
  return modes;
}

}  // namespace notamesh
