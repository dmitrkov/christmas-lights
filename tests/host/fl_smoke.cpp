// Smoke test of the vendored FastLED 3.2.1 math (components/notamesh/fl_*).
#include "fl_colorutils.h"
#include "fl_lib8tion.h"
#include "fl_platform.h"

#include "check.h"

using namespace nmfl;

namespace {

// The first two points of Sunset_Real from gradient_palettes.h of notamesh.
DEFINE_GRADIENT_PALETTE(test_sunset_gp){
    0, 120, 0, 0,
    22, 179, 22, 0,
    255, 100, 0, 103};

void test_sin8() { CHECK(sin8(0) == 128); }

void test_random_deterministic() {
  uint16_t first[100];
  random16_set_seed(4832);
  for (auto &v : first) v = random16();
  random16_set_seed(4832);
  bool same = true;
  for (auto v : first) same = same && (v == random16());
  CHECK(same);
}

void test_beatsin_uses_clock() {
  fl_set_millis(0);
  uint8_t a = beatsin8(60);
  fl_set_millis(250);
  uint8_t b = beatsin8(60);
  CHECK(a != b);
}

void test_palette() {
  CRGBPalette16 pal = test_sunset_gp;
  CRGB c = ColorFromPalette(pal, 0, 255, NOBLEND);
  CHECK(c.r == 120 && c.g == 0 && c.b == 0);
}

}  // namespace

int main() {
  RUN(test_sin8);
  RUN(test_random_deterministic);
  RUN(test_beatsin_uses_clock);
  RUN(test_palette);
  return TEST_EXIT_CODE();
}
