// Port of the notamesh 4.3 effects (strobe_mode and the effect functions) with a shared state instead of globals.
// The logic is ported verbatim, including the quirks of the original (docs/research, section 7.1.1); it is
// compared byte for byte with the reference in tests/reference.
#pragma once

#include <cstdint>
#include <vector>

#include "fl_fastled.h"
#include "palettes.h"

namespace notamesh {

constexpr uint8_t kBaseModes = 42;   // effects 0..41
constexpr uint8_t kAllModes = 122;   // 0..121 including running fire (42..121)
constexpr uint8_t kModeBlack = 255;  // solid color: start from black (BLACKSTART)

// Globals of _main.ino and the 4.3 effect files. Names match the original so the port reads side by side with it.
struct State {
  // Garland
  std::vector<nmfl::CRGB> leds;  // size: max_leds
  uint16_t num_leds = 0;         // NUM_LEDS: active length
  uint16_t start_led = 0;        // StartLed: the segment the current effect draws into
  uint16_t end_led = 0;          // EndLed
  uint16_t step_mode = 0;        // StepMode: smooth transition boundary (engine; sparkler() needs it)
  uint8_t led_mode = 0;          // ledMode: strobe_mode resets an unknown mode to 0

  // Palettes
  nmfl::CRGBPalette16 current_palette;
  nmfl::CRGBPalette16 target_palette;
  nmfl::CRGB solid = nmfl::CRGB::Black;
  nmfl::TBlendType blending = nmfl::LINEARBLEND;
  uint8_t palchg = 3;
  uint16_t palette_time_s = 40;  // PALETTE_TIME: strobe_mode restores palchg differently for 0 and > 0

  // Shared effect variables
  uint8_t allfreq = 32;
  uint8_t bgclr = 0;
  uint8_t bgbri = 0;
  uint8_t startindex = 0;
  uint8_t thisbeat = 0;
  uint8_t thiscutoff = 192;
  uint16_t thisdelay = 0;
  uint8_t thisdiff = 1;
  int8_t thisdir = 1;
  uint8_t thisfade = 224;
  uint8_t thishue = 0;
  uint8_t thisindex = 0;
  uint8_t thisinc = 1;
  int thisphase = 0;
  uint8_t thisrot = 1;
  int8_t thisspeed = 4;
  uint8_t wavebright = 255;

  // two_sin.h
  uint8_t thathue = 140;
  uint8_t thatrot = 0;
  int8_t thatspeed = 4;
  int thatphase = 0;
  uint8_t thatcutoff = 192;

  // juggle_pal.h
  uint8_t numdots = 0;

  // noise16_pal.h
  uint32_t x = 0;
  uint32_t hue_time = 0;
  uint8_t octaves = 2;
  uint8_t hue_octaves = 3;
  int xscale = 57771;
  uint32_t hxy = 43213;
  int hue_scale = 20;
  int hue_speed = 1;
  uint8_t x_speed = 0;
  int8_t hxyinc = 3;

  // noise8_pal.h
  uint16_t dist = 12345;
  uint8_t scale = 30;

  // serendipitous_pal.h; the EVERY_N_SECONDS(5) timer in the function is static, created on the first call
  uint16_t Xorig = 0x013;
  uint16_t Yorig = 0x021;
  uint16_t X = 0x013;
  uint16_t Y = 0x021;
  uint16_t Xn = 0;
  uint16_t Yn = 0;
  bool serendip_timer_started = false;
  nmfl::CEveryNSeconds serendip_timer{5};

  // three_sin_pal.h
  int wave1 = 0;
  int wave2 = 0;
  int wave3 = 0;
  uint8_t mul1 = 0;
  uint8_t mul2 = 0;
  uint8_t mul3 = 0;

  // colorwave.h: static variables of the function
  uint16_t cw_pseudotime = 0;
  uint16_t cw_last_millis = 0;
  uint16_t cw_hue16 = 0;

  // running_fire.h: static variables of the function
  uint8_t rf_prog = 255;
  uint8_t rf_effect = 255;
  uint8_t rf_clear = 255;
  uint16_t rf_index_prog = 0;
  uint8_t rf_step = 0;
  uint8_t rf_step2 = 0;

  // addings.h
  uint8_t pol_candle = 1;  // PolCandle

  // 8-bit branches of the original (#if MAX_LEDS < 255): for garlands of up to 254 pixels.
  bool narrow() const { return num_leds < 255; }
};

// strobe_mode(mode, mc) of 4.3: mc initializes the effect; without mc, one frame.
void run_mode(State &s, uint8_t mode, bool mc);

}  // namespace notamesh
