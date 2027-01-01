// New Year show: the moment of midnight, the countdown, the fireworks.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>

#include "check.h"
#include "curtain_effects.h"
#include "new_year.h"
#include "star_effects.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

constexpr int64_t kZero2027 = 1798754400000;  // 2026-12-31 22:00 UTC: midnight in Kyiv
constexpr int64_t kZero2028 = 1830290400000;
constexpr int64_t kNoon = 1798624800000;  // 2026-12-30 12:00 in Kyiv
constexpr uint16_t kLengths[] = {10, 150, 200, 300};

int sum(const CRGB &c) { return c.r + c.g + c.b; }
bool white(const CRGB &c) { return std::min({c.r, c.g, c.b}) > 150; }
bool gold(const CRGB &c) { return c.r > 20 && c.r > c.b; }  // the charge; the background is blue

void midnight() {
  NewYear ny;
  for (const int64_t zero : {kZero2027, kZero2028}) {
    int32_t t = 0;
    CHECK(!ny.active(zero - 60001, &t));
    CHECK(ny.active(zero - 60000, &t) && t == -60000);
    CHECK(ny.active(zero, &t) && t == 0);
    CHECK(ny.active(zero + 59999, &t) && t == 59999);
    CHECK(!ny.active(zero + 60000, &t));
    CHECK(!ny.active(zero - 3600000, &t));
    CHECK(!ny.active(zero + 7200000, &t));  // midnight in UTC
  }
}

void other_time_zones() {
  int32_t t = 0;
  for (const int32_t offset : {-5 * 3600, 0, 5 * 3600 + 1800, 13 * 3600}) {  // New York, London, Delhi, Auckland
    NewYear ny;
    ny.set_utc_offset_s(offset);
    const int64_t zero = kZero2027 + (7200 - offset) * int64_t{1000};
    CHECK(ny.active(zero, &t) && t == 0);
    CHECK(!ny.active(zero - 60001, &t));
    CHECK(!ny.active(kZero2027, &t));
  }
}

void clock_not_set() {
  NewYear ny;
  int32_t t = 0;
  CHECK(!ny.active(5000, &t));
  ny.rehearse(5000);
  CHECK(!ny.active(5000, &t));
  CHECK(!ny.active(119000, &t));
}

void disabled() {
  NewYear ny;
  int32_t t = 0;
  ny.set_enabled(false);
  CHECK(!ny.active(kZero2027, &t));
  ny.rehearse(kNoon);
  CHECK(ny.active(kNoon + 120000, &t) && t == 0);
}

void rehearsal() {
  int32_t t = 0;
  for (const int64_t pressed : {3000, 58000}) {
    NewYear ny;
    ny.rehearse(kNoon + pressed);
    CHECK(!ny.active(kNoon + 59999, &t));
    CHECK(ny.active(kNoon + 60000, &t) && t == -60000);
    CHECK(ny.active(kNoon + 120000, &t) && t == 0);
    CHECK(!ny.active(kNoon + 180000, &t));
  }
  NewYear twice;
  twice.rehearse(kNoon + 3000);
  twice.rehearse(kNoon + 40000);
  CHECK(twice.active(kNoon + 120000, &t) && t == 0);
}

int charged(int32_t t, uint16_t n) {
  int height = 0;
  for (uint16_t i = 0; i < n; i++)
    if (gold(new_year_garland(t, i, n))) height = i + 1;
  return height;
}

void charge() {
  for (const uint16_t n : kLengths) {
    int before = 0;
    for (int32_t t = -57500; t < 0; t += 1000) {  // the same moment of every second: a beat changes the edge
      const int height = charged(t, n);
      CHECK(height >= before);
      before = height;
      for (int i = 0; i + 1 < height; i++) CHECK(gold(new_year_garland(t, i, n)));  // no holes
    }
    CHECK(std::abs(charged(-30000, n) - n / 2) <= 2);
    CHECK(sum(new_year_garland(-1, n - 1, n)) > 200);
  }
}

// The flag: the charge is yellow, the rest of the tree is blue; every second the whole tree and the star beat visibly.
void flag_beats() {
  for (const int32_t second : {-55000, -40000, -20000, -8000}) {
    int hit = 0, rest = 0, star_hit = 0, star_rest = 0;
    for (uint16_t i = 0; i < 200; i++) {
      hit += sum(new_year_garland(second + 60, i, 200));
      rest += sum(new_year_garland(second + 850, i, 200));
    }
    for (uint8_t i = 0; i < kStarPixels; i++) {
      star_hit += sum(new_year_star(second + 60, i));
      star_rest += sum(new_year_star(second + 850, i));
    }
    CHECK(hit > rest * 3);
    CHECK(star_hit > star_rest * 2);
    const CRGB top = new_year_garland(second + 60, 199, 200);
    CHECK(top.b > 100 && top.b > 2 * top.g && top.r == 0);
  }
}

void beyond_num_leds() {
  for (int32_t t = -60000; t < 60000; t += 97)
    for (const uint16_t i : {150, 151, 299}) CHECK(sum(new_year_garland(t, i, 150)) == 0);
}

void star_points() {
  for (int second = 0; second < 10; second++) {
    int lit = 0;
    for (uint8_t i = 1; i < kStarPixels; i++)
      if (i != 6 && gold(new_year_star(-10000 + second * 1000 + 600, i))) lit++;
    CHECK(lit == 10 - second);
  }
}

// The white wave runs from the top down, the charge still shines ahead of it.
void boom() {
  for (const uint16_t n : {150, 200}) {
    CHECK(white(new_year_garland(80, n - 1, n)));
    CHECK(gold(new_year_garland(80, 0, n)));
    CHECK(white(new_year_garland(960, 0, n)));
  }
  for (uint8_t i = 0; i < kStarPixels; i++) CHECK(white(new_year_star(80, i)));
}

// A spark reaches the very top, and a moment later the star is bright; between the hits it is dim.
void star_hit() {
  int hits = 0;
  bool was = false;
  for (int32_t t = 3000; t < 57000; t += 20) {
    const bool lit = sum(new_year_star(t, 0)) > 450;
    if (lit && !was) {
      hits++;
      int top = 0;
      for (int32_t back = 0; back <= 120; back += 20) top = std::max(top, sum(new_year_garland(t - back, 197, 200)));
      CHECK(top > 200);
    }
    was = lit;
  }
  CHECK(hits >= 24 && hits <= 28);  // every fourth rocket, once in 2 s
}

// After the white wave the tree is never empty: at least one explosion shines until the final fade.
void no_gaps() {
  for (int32_t t = 1300; t < 57000; t += 20) {
    int bright = 0;
    for (uint16_t i = 0; i < 200; i++) bright += sum(new_year_garland(t, i, 200)) > 150;
    CHECK(bright >= 10);
  }
}

// White flashes all over the garland during the fireworks: many of them, in every third.
void white_flashes() {
  constexpr uint16_t n = 200;
  for (int32_t from = 2000; from < 56000; from += 1000) {
    int flashes[3] = {};
    for (uint16_t i = 0; i < n; i++) {
      bool was = true;
      for (int32_t t = from; t < from + 1000; t += 20) {
        const bool on = white(new_year_garland(t, i, n));
        if (on && !was) flashes[i * 3 / n]++;
        was = on;
      }
    }
    for (const int third : flashes) CHECK(third >= 55);
  }
}

void fade_out() {
  for (uint16_t i = 0; i < 200; i++) CHECK(sum(new_year_garland(59999, i, 200)) <= 2);
  for (uint8_t i = 0; i < kStarPixels; i++) CHECK(sum(new_year_star(59999, i)) <= 2);
}

// All the light together (total is per frame, every 20 ms) does not flash more than twice a second.
bool calm(const int *total, int frames) {
  const int peak = *std::max_element(total, total + frames);
  for (int from = 0; from + 50 < frames; from++) {
    // A flash is a swing from 40 to 60 % of the peak; a single threshold would count the crackle around it.
    int flashes = 0;
    bool dark = total[from] < peak * 2 / 5;
    for (int f = from + 1; f <= from + 50; f++) {
      if (total[f] < peak * 2 / 5) dark = true;
      if (dark && total[f] >= peak * 3 / 5) {
        dark = false;
        flashes++;
      }
    }
    if (flashes > 2) return false;
  }
  return true;
}

void no_strobe() {
  constexpr uint16_t n = 150;
  constexpr int kFrames = 120000 / 20;
  static int total[kFrames];
  for (int f = 0; f < kFrames; f++) {
    total[f] = 0;
    for (uint16_t i = 0; i < n; i++) total[f] += sum(new_year_garland(-60000 + f * 20, i, n));
  }
  CHECK(calm(total, kFrames));
}

// ---- Curtain: a grid of 20 x 20, string by string, top to bottom ----

struct Curtain {
  CRGB leds[kCurtainLeds];
  explicit Curtain(int32_t t) { new_year_curtain(t, leds); }
  const CRGB &at(int column, int row) const { return leds[column * kCurtainSize + row]; }
  int total() const {
    int out = 0;
    for (const CRGB &c : leds) out += sum(c);
    return out;
  }
};

// The filling is the same as on a garland: the top of the curtain and the top of the tree get yellow together.
void curtain_fills_with_the_tree() {
  for (int32_t t = -60000; t < -10000; t += 770) {
    const Curtain c(t);
    for (int column : {0, 7, 19})
      for (int row = 0; row < 20; row++) CHECK(c.at(column, row) == new_year_garland(t, 19 - row, 20));
  }
  const Curtain half(-30000 + 60);
  CHECK(gold(half.at(3, 19)) && gold(half.at(3, 11)) && !gold(half.at(3, 8)) && half.at(3, 0).b > 100);
}

// A digit in the middle of the grid: "#" is white.
std::string digits(int32_t t, int row) {
  const Curtain c(t);
  std::string out;
  for (int column = 0; column < 20; column++) out += c.at(column, row).b > 100 ? '#' : '.';
  return out;
}

void curtain_counts_down() {
  CHECK(digits(-10001, 9) == "....................");  // no digits before the last ten seconds
  CHECK(digits(-10000 + 60, 3) == "...##......######...");  // "10"
  CHECK(digits(-10000 + 60, 9) == "...##....##......##.");
  CHECK(digits(-10000 + 60, 15) == ".######....######...");
  CHECK(digits(-7000 + 60, 3) == ".....##########.....");  // "7": not mirrored and not upside down
  CHECK(digits(-7000 + 60, 5) == ".............##.....");
  CHECK(digits(-7000 + 60, 15) == ".......##...........");
  std::string before;
  for (int second = 10; second > 0; second--) {
    std::string now, later;
    for (int row = 0; row < 20; row++) {
      now += digits(-second * 1000, row);
      later += digits(-second * 1000 + 999, row);
    }
    CHECK(now == later && now != before);  // a digit stays for exactly its second
    before = now;
  }
}

// A digit is readable on any background, also at the moment of a beat.
void curtain_digits_stand_out() {
  for (int32_t t = -10000; t < 0; t += 20) {
    const Curtain c(t);
    int digit = 1000, back = 0;
    for (const CRGB &p : c.leds) (p.b > 100 ? digit : back) = p.b > 100 ? std::min(digit, sum(p)) : std::max(back, sum(p));
    CHECK(digit > 4 * back);
  }
}

// At 00:00 a white wave goes from top to bottom, as on a tree.
void curtain_boom() {
  CHECK(white(Curtain(80).at(4, 0)) && gold(Curtain(80).at(4, 19)));
  CHECK(white(Curtain(960).at(4, 19)));
}

// An explosion is a circle around the rocket; between the explosions the curtain is not empty.
void curtain_fireworks() {
  for (int32_t t = 2000; t < 57000; t += 100) {
    const Curtain c(t);
    int lit = 0, columns = 0;
    for (int column = 0; column < 20; column++) {
      int here = 0;
      for (int row = 0; row < 20; row++) here += sum(c.at(column, row)) > 150;
      lit += here;
      columns += here > 0;
    }
    CHECK(lit >= 10 && columns >= 4);
  }
  for (const CRGB &p : Curtain(59999).leds) CHECK(sum(p) <= 2);
}

void curtain_no_strobe() {
  constexpr int kFrames = 120000 / 20;
  static int total[kFrames];
  for (int f = 0; f < kFrames; f++) total[f] = Curtain(-60000 + f * 20).total();
  CHECK(calm(total, kFrames));
}

}  // namespace

int main() {
  RUN(curtain_fills_with_the_tree);
  RUN(curtain_counts_down);
  RUN(curtain_digits_stand_out);
  RUN(curtain_boom);
  RUN(curtain_fireworks);
  RUN(curtain_no_strobe);
  RUN(midnight);
  RUN(other_time_zones);
  RUN(clock_not_set);
  RUN(disabled);
  RUN(rehearsal);
  RUN(charge);
  RUN(flag_beats);
  RUN(beyond_num_leds);
  RUN(star_points);
  RUN(boom);
  RUN(star_hit);
  RUN(no_gaps);
  RUN(white_flashes);
  RUN(fade_out);
  RUN(no_strobe);
  return TEST_EXIT_CODE();
}
