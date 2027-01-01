// iDeal Led curtain: simple effects of the original controller on a grid of 20 x 20 against frames of a recording, the pace and
// the edge cases.
#include <cstdio>
#include <string>
#include <vector>

#include "check.h"
#include "curtain.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

const std::vector<CRGB> kColors = {CRGB(0xFF0000), CRGB(0xFF8000), CRGB(0xFFFF00), CRGB(0x00FF00),
                                   CRGB(0x00FFFF), CRGB(0x0000FF), CRGB(0x8000FF)};

// The number of the color or a dot; "x" is a foreign color.
char mark(const CRGB &c, const std::vector<CRGB> &colors) {
  if (c == CRGB(0)) return '.';
  for (size_t i = 0; i < colors.size(); i++)
    if (c == colors[i]) return static_cast<char>('0' + i);
  return 'x';
}

std::vector<CRGB> draw(CurtainEffect effect, uint32_t step, const std::vector<CRGB> &colors = kColors) {
  std::vector<CRGB> leds(kCurtainLeds, CRGB(0x123456));
  curtain_frame(effect, step, colors.data(), colors.size(), leds.data());
  return leds;
}

// A row of the curtain from left to right; row counts from the top.
std::string row(CurtainEffect effect, uint32_t step, int row) {
  const auto leds = draw(effect, step);
  std::string out;
  for (int column = 0; column < 20; column++) out += mark(leds[column * 20 + row], kColors);
  return out;
}

// A string from top to bottom.
std::string string_of(CurtainEffect effect, uint32_t step, int column = 0) {
  const auto leds = draw(effect, step);
  std::string out;
  for (int i = 0; i < 20; i++) out += mark(leds[column * 20 + i], kColors);
  return out;
}

void blink() {
  CHECK(row(CurtainEffect::kEffect01, 0, 7) == "00000000000000000000");
  CHECK(row(CurtainEffect::kEffect01, 1, 7) == "....................");
  CHECK(row(CurtainEffect::kEffect01, 2, 19) == "11111111111111111111");
  CHECK(row(CurtainEffect::kEffect01, 14, 0) == "00000000000000000000");
}

void diagonals() {
  CHECK(row(CurtainEffect::kEffect02, 0, 0) == "01234560123456012345");
  CHECK(row(CurtainEffect::kEffect02, 0, 1) == "60123456012345601234");
  CHECK(row(CurtainEffect::kEffect02, 1, 0) == "12345601234560123456");
  CHECK(row(CurtainEffect::kEffect03, 0, 0) == "0..1..2..3..4..5..6.");
  CHECK(row(CurtainEffect::kEffect03, 0, 1) == ".0..1..2..3..4..5..6");
  CHECK(row(CurtainEffect::kEffect03, 1, 0) == "..1..2..3..4..5..6..");
  CHECK(row(CurtainEffect::kEffect05, 0, 0) == "01234560123456012345");
  CHECK(row(CurtainEffect::kEffect05, 0, 1) == "12345601234560123456");
  // Odd rows are mirrored
  CHECK(row(CurtainEffect::kEffect08, 2, 0) == "23456012345601234560");
  CHECK(row(CurtainEffect::kEffect08, 2, 1) == "65432106543210654321");
  CHECK(row(CurtainEffect::kEffect08, 2, 2) == "01234560123456012345");
}

void lines() {
  CHECK(string_of(CurtainEffect::kEffect04, 0) == "0.6.5.4.3.2.1.0.6.5.");
  CHECK(string_of(CurtainEffect::kEffect04, 1) == ".6.5.4.3.2.1.0.6.5.4");
  CHECK(row(CurtainEffect::kEffect04, 0, 2) == "66666666666666666666");
  CHECK(string_of(CurtainEffect::kEffect07, 0) == "01234560123456012345");
  CHECK(string_of(CurtainEffect::kEffect07, 1, 9) == "12345601234560123456");
  CHECK(row(CurtainEffect::kEffect12, 0, 0) == "01234560123456012345");
  CHECK(row(CurtainEffect::kEffect12, 1, 19) == "12345601234560123456");
}

void filling() {
  CHECK(string_of(CurtainEffect::kEffect06, 0) == "...................0");
  CHECK(string_of(CurtainEffect::kEffect06, 9) == "..........2106543210");
  CHECK(string_of(CurtainEffect::kEffect06, 19) == "54321065432106543210");
  CHECK(string_of(CurtainEffect::kEffect06, 20) == "....................");
  CHECK(string_of(CurtainEffect::kEffect06, 21) == "...................0");
}

void stacking() {
  const auto e = CurtainEffect::kEffect10;
  CHECK(string_of(e, 0) == "0...................");
  CHECK(string_of(e, 19) == "...................0");
  CHECK(string_of(e, 20) == "1..................0");
  CHECK(string_of(e, 38) == "..................10");
  CHECK(string_of(e, 209) == "54321065432106543210");  // full
  CHECK(string_of(e, 210) == "64321065432106543210");  // the extra dot runs down and wipes
  CHECK(string_of(e, 215) == ".....665432106543210");
  CHECK(string_of(e, 229) == "...................6");
  CHECK(string_of(e, 230) == "....................");
  CHECK(string_of(e, 231) == "0...................");
  // Effect 11 is the same from left to right
  for (uint32_t step : {0u, 20u, 150u, 215u, 230u}) CHECK(row(CurtainEffect::kEffect11, step, 4) == string_of(e, step));
}

// Any number of colors and any step: only colors of the palette, all 400 pixels, nothing out of bounds.
void any_colors() {
  for (uint8_t e = 0; e < kCurtainNativeCount; e++)
    for (size_t count : {1, 2, 7})
      for (uint32_t step : {0u, 1u, 176u, 4000000000u, 4294967295u}) {
        const std::vector<CRGB> colors(kColors.begin(), kColors.begin() + count);
        std::vector<CRGB> leds(kCurtainLeds + 1, CRGB(0x123456));
        curtain_frame(static_cast<CurtainEffect>(e), step, colors.data(), count, leds.data());
        CHECK(leds[kCurtainLeds] == CRGB(0x123456));
        for (int i = 0; i < kCurtainLeds; i++) CHECK(mark(leds[i], colors) != 'x');
      }
}

void pace() {
  // From the recording: 660, 500, 320, 160 and 20 ms at speeds 1, 25, 50, 75 and 100.
  CHECK(curtain_frame_ms(1) == 660);
  CHECK(curtain_frame_ms(25) == 500);
  CHECK(curtain_frame_ms(50) == 320);
  CHECK(curtain_frame_ms(75) == 160);
  CHECK(curtain_frame_ms(100) == 20);
  CHECK(curtain_frame_ms(0) == 660);
  CHECK(curtain_frame_ms(255) == 20);
}

void player() {
  Curtain c;
  int selected = 0;
  c.set_on_select([&] { selected++; });
  c.set_speed(50);
  c.select(CurtainEffect::kEffect12);
  c.begin(400, 7, 1000);
  CHECK(c.tick(1000) && selected == 1);
  CHECK(c.leds()[0] == CRGB(0xFF0000) && c.leds()[20] == CRGB(0xFF8000));  // the default colors of the app
  CHECK(!c.tick(1319) && c.tick(1320));
  CHECK(c.leds()[0] == CRGB(0xFF8000));
  c.set_num_leds(390);  // the rest is dark
  CHECK(c.tick(1640) && !(c.leds()[389] == CRGB(0)) && c.leds()[390] == CRGB(0));
  c.set_colors({CRGB(0x00FF00)});
  CHECK(c.tick(1960) && c.leds()[0] == CRGB(0x00FF00) && c.leds()[389] == CRGB(0x00FF00));

  Curtain small;  // fewer LEDs than in the grid: nothing is written out of bounds
  small.select(CurtainEffect::kEffect05);
  small.begin(100, 1, 0);
  CHECK(small.tick(0) && small.max_leds() == 100);
  Curtain big;  // more than in the grid
  big.select(CurtainEffect::kEffect05);
  big.begin(450, 1, 0);
  CHECK(big.tick(0) && big.leds()[449] == CRGB(0));
}

}  // namespace

int main() {
  RUN(blink);
  RUN(diagonals);
  RUN(lines);
  RUN(filling);
  RUN(stacking);
  RUN(any_colors);
  RUN(pace);
  RUN(player);
  return TEST_EXIT_CODE();
}
