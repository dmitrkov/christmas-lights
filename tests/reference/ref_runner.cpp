// Reference run of notamesh 4.3 on the PC: an adapted copy of notamesh43/_main.ino.
// The effects (notamesh43/*.h) are verbatim. What this file changes compared to _main.ino (see README.md here):
//   (a) no BLE (send*), buttons, status LEDs, EEPROM, TM1637, FastLED.show();
//   (b) #define settings are variables from the arguments (runner_args.h); #if on them are plain if;
//   (c) TOP_LENGTH 0, TOP_POSITION 0, COOP_COLOR_START 0, CANDLE_KOL 20, CANDLE_40 1, BACKGR_ON 1 (blue);
//   (d) delay(10) at the end of loop() is the 10 ms model time step; setup() has no delay(1000), time starts
//       at 0.
// CMake sets MAX_LEDS: 254 for the 8-bit branches of the original, 300 for the 16-bit ones.

#include <cstdint>
#include <string>
#include <vector>

#include "FastLED.h"
#include "runner_args.h"

static RunArgs g_args;

// ---------------- Settings from notamesh4BLE.ino (compile-time, for the verbatim effect files) ----------------
#define KEY_GYVER_ON 0
#define LED_ON 0
#define BLE_ON 0
#define TM1637_ON 0
#define LOG_ON 0
#define CHANGE_ON 1      // sparkler() in addings.h; in loop() smooth transition is g_args.change
#define CANDLE_KOL 20
#define CANDLE_40 1
#define BACKGR_ON 1
#define DEV_NOISE16 100
#define TOP_POSITION 0
#define TOP_LENGTH 0
#define TOP_GLITER_ON 0
#define RUNNING_FIRE 1   // running_fire.h is compiled; in the demo it is g_args.run_fire (maxMode)

#define PROG_0 8, 8, 0b10000000, 0b01000000, 0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001
#define PROG_1 7, 7, 0b01000000, 0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001
#define PROG_2 6, 6, 0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001
#define PROG_3 5, 5, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001
#define PROG_4 4, 4, 0b00001000, 0b00000100, 0b00000010, 0b00000001
#define PROG_5 3, 3, 0b00000100, 0b00000010, 0b00000001
#define PROG_6 8, 8, 0b11100000, 0b01110000, 0b00111000, 0b00011100, 0b00001110, 0b00000111, 0b10000011, 0b11000001
#define PROG_7 8, 8, 0b11100100, 0b01110010, 0b00111001, 0b10011100, 0b01001110, 0b00100111, 0b10010011, 0b11001001
#define PROG_8 8, 8, 0b11110110, 0b01111011, 0b10111101, 0b11011110, 0b01101111, 0b10110111, 0b11011011, 0b11101101
#define PROG_9 6, 6, 0b00111000, 0b00011100, 0b00001110, 0b00000111, 0b00100011, 0b00110001
#define PROG_RUN_FIRE PROG_0, PROG_1, PROG_2, PROG_3, PROG_4, PROG_5, PROG_6, PROG_7, PROG_8, PROG_9

// ---------------- Settings that change per run (b) ----------------
#define DEMO_TIME (g_args.demo_time)
#define CHANGE_SPARK (g_args.spark)
#define CHANGE_TIME (g_args.change_time)
#define DIRECT_TIME (g_args.direct_time)
#define PALETTE_TIME (g_args.palette_time)
#define PALETTE_SPEED (g_args.palette_speed)
#define maxMode (g_args.run_fire ? 122 : 42)

// ---------------- Globals of _main.ino ----------------
#define qsubd(x, b) ((x > b) ? wavebright : 0)
#define qsuba(x, b) ((x > b) ? x - b : 0)

#if MAX_LEDS < 255
uint8_t NUM_LEDS;
uint8_t StartLed = 0;
uint8_t EndLed;
#else
uint16_t NUM_LEDS;
uint16_t StartLed = 0;
uint16_t EndLed;
#endif

uint8_t max_bright = 255;
struct CRGB leds[MAX_LEDS];
CRGBPalette16 gCurrentPalette;
CRGBPalette16 gTargetPalette;
CRGB solid = CRGB::Black;

extern const TProgmemRGBGradientPalettePtr gGradientPalettes[];
extern const uint8_t gGradientPaletteCount;
uint8_t gCurrentPaletteNumber = 0;
uint8_t currentPatternIndex = 0;
uint32_t demo_time = 0;

TBlendType currentBlending = LINEARBLEND;

#define INITMODE 0
#define INITDEL 0
uint16_t meshdelay;

uint8_t ledMode = 0;
uint8_t newMode = 0;
uint8_t newModeFlag = 0;
#if MAX_LEDS < 255
uint8_t StepMode = MAX_LEDS;
#else
uint16_t StepMode = MAX_LEDS;
#endif

uint8_t demorun = 0;

uint8_t Protocol = 0;
uint32_t Command = 0;

uint8_t allfreq = 32;
uint8_t bgclr = 0;
uint8_t bgbri = 0;

struct ExtendedFlags {
  bool RedGreen;
  bool Glitter;
  bool Background;
  bool Candle;
};
ExtendedFlags ExtFlag;  // the glitter/background/candle macros of _main.ino are not defined: they conflict with RunArgs

uint8_t palchg = 3;
uint8_t startindex = 0;
uint8_t thisbeat;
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

// MY_MODE: an array from the arguments instead of a PROGMEM constant.
uint8_t my_mode[256];
uint8_t my_mode_count = 0;
uint8_t tek_my_mode = 0;

uint8_t rand_spark = 0;

void strobe_mode(uint8_t newMode, bool mc);
void demo_check();

// BLE (protocol.h): nothing is sent in the run.
static void sendMode(uint8_t) {}
static void sendPal() {}
static void sendDSpeed() {}
static void sendPalOff(uint8_t) {}

#include "addings.h"
#include "confetti_pal.h"
#include "gradient_palettes.h"
#include "juggle_pal.h"
#include "matrix_pal.h"
#include "noise16_pal.h"
#include "noise8_pal.h"
#include "one_sin_pal.h"
#include "plasma.h"
#include "rainbow_march.h"
#include "rainbow_beat.h"
#include "serendipitous_pal.h"
#include "three_sin_pal.h"
#include "two_sin.h"
#include "blendwave.h"
#include "fire.h"
#include "candles.h"
#include "colorwave.h"
#include "running_fire.h"

// ---------------- setup(): the SAVE_EEPROM 0 branch ----------------
static void ref_setup() {
  ExtFlag.RedGreen = 1;
  ExtFlag.Glitter = g_args.glitter != 0;
  ExtFlag.Background = g_args.background != 0;
  ExtFlag.Candle = g_args.candle != 0;

  if (g_args.mode >= 0) {
    demorun = 0;
    ledMode = static_cast<uint8_t>(g_args.mode);
  } else {
    demorun = static_cast<uint8_t>(g_args.demo);
    switch (demorun) {
      case 3: ledMode = pgm_read_byte(my_mode + tek_my_mode); break;
      case 4: ledMode = pgm_read_byte(my_mode + random8(my_mode_count)); break;
      case 1:
      case 2: ledMode = INITMODE; break;
    }
  }
  NUM_LEDS = g_args.leds;
  meshdelay = INITDEL;

  if (NUM_LEDS < (TOP_LENGTH + 1)) NUM_LEDS = (TOP_LENGTH + 1);

  if (g_args.blackstart) {
    solid = CRGB::Black;
    if (g_args.change) {
      newMode = ledMode;
      StepMode = 1;
    }
    ledMode = 255;
  }

  gCurrentPalette = gGradientPalettes[0];
  gTargetPalette = gGradientPalettes[0];
  strobe_mode(ledMode, 1);

  random16_set_seed(g_args.seed);
}

// ---------------- loop() ----------------
static void ref_loop() {
  demo_check();

  EVERY_N_MILLISECONDS(50) {
    if (!g_args.change || StepMode == MAX_LEDS)
      nblendPaletteTowardPalette(gCurrentPalette, gTargetPalette, PALETTE_SPEED);
  }

  if (PALETTE_TIME > 0) {
    if (palchg) {
      EVERY_N_SECONDS(PALETTE_TIME) {
        if (palchg == 3) {
          if (gCurrentPaletteNumber < (gGradientPaletteCount - 1))
            gCurrentPaletteNumber++;
          else
            gCurrentPaletteNumber = 0;
          sendPal();
        }
        gTargetPalette = gGradientPalettes[gCurrentPaletteNumber];
      }
    }
  }

  if (DIRECT_TIME > 0) {
    EVERY_N_SECONDS(DIRECT_TIME) { thisdir = thisdir * -1; }
  }

  EVERY_N_MILLIS_I(thistimer, thisdelay) {
    thistimer.setPeriod(thisdelay);
    if (g_args.change) {
      if ((StepMode < (NUM_LEDS - TOP_LENGTH)) && (StepMode > 10) && ((ledMode < 220) || (ledMode >= 230))) {
        StartLed = StepMode;
        EndLed = NUM_LEDS - TOP_LENGTH;
        strobe_mode(ledMode, 0);

        if (StepMode > 10) {
          if (CHANGE_SPARK == 4)
            sparkler(rand_spark);
          else
            sparkler(CHANGE_SPARK);

          StartLed = 0;
          EndLed = StepMode - 5;
          if (newModeFlag == 0) {
            strobe_mode(newMode, 1);
            newModeFlag = 1;
          } else
            strobe_mode(newMode, 0);
        }
      } else {
        StartLed = 0;
        EndLed = NUM_LEDS - TOP_LENGTH;
        strobe_mode(ledMode, 0);
      }
    } else {
      StartLed = 0;
      EndLed = NUM_LEDS - TOP_LENGTH;
      strobe_mode(ledMode, 0);
      sendMode(ledMode);
      sendPal();
    }
  }

  if (g_args.change) {
    if (StepMode < (NUM_LEDS - TOP_LENGTH)) {
      uint16_t change_time = (1000L * CHANGE_TIME) / (NUM_LEDS - TOP_LENGTH);
      if (change_time < 20) change_time = 20;
      static uint8_t change_increment = (uint32_t)change_time * (NUM_LEDS - TOP_LENGTH) / (1000L * CHANGE_TIME) + 1;
      EVERY_N_MILLISECONDS(change_time) {
        StepMode += change_increment;
        if (StepMode >= (NUM_LEDS - TOP_LENGTH)) {
          ledMode = newMode;
          StepMode = MAX_LEDS - TOP_LENGTH;
          newModeFlag = 0;
        }
        nblendPaletteTowardPalette(gCurrentPalette, gTargetPalette, PALETTE_SPEED);
      }
    }
  }

  if (ExtFlag.Glitter) addglitter(10);
  if (ExtFlag.Candle) addcandle();
  if (ExtFlag.Background) addbackground();
}

// ---------------- strobe_mode() ----------------
void strobe_mode(uint8_t mode, bool mc) {
  if (mc) {
    sendMode(mode);
    if (PALETTE_TIME > 0) {
      if (palchg == 0) palchg = 3;
    } else {
      if (palchg == 0) palchg = 1;
    }
  }

  switch (mode) {
    case 0: if (mc) { thisdelay = 10; palchg = 0; } blendwave(); break;
    case 1: if (mc) { thisdelay = 10; palchg = 0; } rainbow_beat(); break;
    case 2: if (mc) { thisdelay = 10; allfreq = 2; thisspeed = 1; thatspeed = 2; thishue = 0; thathue = 128; thisdir = 1; thisrot = 1; thatrot = 1; thiscutoff = 128; thatcutoff = 192; } two_sin(); break;
    case 3: if (mc) { thisdelay = 20; allfreq = 4; bgclr = 0; bgbri = 0; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 224; thisrot = 0; thisspeed = 4; wavebright = 255; } one_sin_pal(); break;
    case 4: if (mc) { thisdelay = 10; } noise8_pal(); break;
    case 5: if (mc) { thisdelay = 10; allfreq = 4; thisspeed = -1; thatspeed = 0; thishue = 64; thathue = 192; thisdir = 1; thisrot = 0; thatrot = 0; thiscutoff = 64; thatcutoff = 192; } two_sin(); break;
    case 6: if (mc) { thisdelay = 20; allfreq = 10; bgclr = 64; bgbri = 4; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 224; thisrot = 0; thisspeed = 4; wavebright = 255; } one_sin_pal(); break;
    case 7: if (mc) { thisdelay = 10; numdots = 2; thisfade = 16; thisbeat = 8; thisdiff = 64; } juggle_pal(); break;
    case 8: if (mc) { thisdelay = 40; thisindex = 128; thisdir = -1; thisrot = 0; bgclr = 200; bgbri = 6; } matrix_pal(); break;
    case 9: if (mc) { thisdelay = 10; allfreq = 6; thisspeed = 2; thatspeed = 3; thishue = 96; thathue = 224; thisdir = 1; thisrot = 0; thatrot = 0; thiscutoff = 64; thatcutoff = 64; } two_sin(); break;
    case 10: if (mc) { thisdelay = 20; allfreq = 16; bgclr = 0; bgbri = 0; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 224; thisrot = 0; thisspeed = 4; wavebright = 255; } one_sin_pal(); break;
    case 11: if (mc) { thisdelay = 50; mul1 = 5; mul2 = 8; mul3 = 7; } three_sin_pal(); break;
    case 12: if (mc) { thisdelay = 10; } serendipitous_pal(); break;
    case 13: if (mc) { thisdelay = 20; allfreq = 8; bgclr = 0; bgbri = 4; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 224; thisrot = 0; thisspeed = 4; wavebright = 255; } one_sin_pal(); break;
    case 14: if (mc) { thisdelay = 10; allfreq = 20; thisspeed = 2; thatspeed = -1; thishue = 24; thathue = 180; thisdir = 1; thisrot = 0; thatrot = 1; thiscutoff = 64; thatcutoff = 128; } two_sin(); break;
    case 15: if (mc) { thisdelay = 50; thisindex = 64; thisdir = -1; thisrot = 1; bgclr = 100; bgbri = 10; } matrix_pal(); break;
    case 16: if (mc) { thisdelay = 10; } noise8_pal(); break;
    case 17: if (mc) { thisdelay = 10; } plasma(11, 23, 4, 18); break;
    case 18: if (mc) { thisdelay = 20; allfreq = 10; thisspeed = 1; thatspeed = -2; thishue = 48; thathue = 160; thisdir = -1; thisrot = 1; thatrot = -1; thiscutoff = 128; thatcutoff = 192; } two_sin(); break;
    case 19: if (mc) { thisdelay = 50; palchg = 0; thisdir = 1; thisrot = 1; thisdiff = 1; } rainbow_march(); break;
    case 20: if (mc) { thisdelay = 10; mul1 = 6; mul2 = 9; mul3 = 11; } three_sin_pal(); break;
    case 21: if (mc) { thisdelay = 10; palchg = 0; thisdir = 1; thisrot = 2; thisdiff = 10; } rainbow_march(); break;
    case 22: if (mc) { thisdelay = 20; palchg = 0; hxyinc = random16(1, 15); octaves = random16(1, 3); hue_octaves = random16(1, 5); hue_scale = random16(10, 50); x = random16(); xscale = random16(); hxy = random16(); hue_time = random16(); hue_speed = random16(1, 3); x_speed = random16(1, 30); } noise16_pal(); break;
    case 23: if (mc) { thisdelay = 20; allfreq = 6; bgclr = 0; bgbri = 0; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 224; thisrot = 0; thisspeed = 4; wavebright = 255; } one_sin_pal(); break;
    case 24: if (mc) { thisdelay = 10; } plasma(23, 15, 6, 7); break;
    case 25: if (mc) { thisdelay = 20; thisinc = 1; thisfade = 2; thisdiff = 32; } confetti_pal(); break;
    case 26: if (mc) { thisdelay = 10; thisspeed = 2; thatspeed = 3; thishue = 96; thathue = 224; thisdir = 1; thisrot = 1; thatrot = 2; thiscutoff = 128; thatcutoff = 64; } two_sin(); break;
    case 27: if (mc) { thisdelay = 30; thisindex = 192; thisdir = -1; thisrot = 0; bgclr = 50; bgbri = 0; } matrix_pal(); break;
    case 28: if (mc) { thisdelay = 20; allfreq = 20; bgclr = 0; bgbri = 0; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 224; thisrot = 0; thisspeed = 4; wavebright = 255; } one_sin_pal(); break;
    case 29: if (mc) { thisdelay = 20; thisinc = 2; thisfade = 8; thisdiff = 64; } confetti_pal(); break;
    case 30: if (mc) { thisdelay = 10; } plasma(8, 7, 9, 13); break;
    case 31: if (mc) { thisdelay = 10; numdots = 4; thisfade = 32; thisbeat = 12; thisdiff = 20; } juggle_pal(); break;
    case 32: if (mc) { thisdelay = 30; allfreq = 4; bgclr = 64; bgbri = 4; startindex = 64; thisinc = 2; thiscutoff = 224; thisphase = 0; thiscutoff = 128; thisrot = 1; thisspeed = 8; wavebright = 255; } one_sin_pal(); break;
    case 33: if (mc) { thisdelay = 50; mul1 = 3; mul2 = 4; mul3 = 5; } three_sin_pal(); break;
    case 34: if (mc) { thisdelay = 10; palchg = 0; thisdir = -1; thisrot = 1; thisdiff = 5; } rainbow_march(); break;
    case 35: if (mc) { thisdelay = 10; } plasma(11, 17, 20, 23); break;
    case 36: if (mc) { thisdelay = 20; thisinc = 1; thisfade = 1; } confetti_pal(); break;
    case 37: if (mc) { thisdelay = 20; palchg = 0; octaves = 1; hue_octaves = 2; hxy = 6000; x = 5000; xscale = 3000; hue_scale = 50; hue_speed = 15; x_speed = 100; } noise16_pal(); break;
    case 38: if (mc) { thisdelay = 10; } noise8_pal(); break;
    case 39: if (mc) { thisdelay = 10; palchg = 0; } fire(); break;
    case 40: if (mc) { thisdelay = 10; palchg = 0; } candles(); break;
    case 41: if (mc) { thisdelay = 10; } colorwaves(); break;
    case 255: if (mc) { palchg = 0; } fill_solid(leds, NUM_LEDS - TOP_LENGTH, solid); break;
    default:
      if (mode >= 42 && mode < 122) {
        uint8_t mode_x = mode - 42;
        if (mc) { thisdelay = 10; }
        running_fire(mode_x >> 3, (mode_x >> 1) % 3, mode_x % 1);
      } else
        ledMode = 0;
      break;
  }
  if (mc) {
    sendDSpeed();
    sendPalOff(palchg);
  }
}

// ---------------- demo_check() ----------------
void demo_check() {
  if ((demorun > 0) && (demorun <= 100)) {
    if ((millis() - demo_time) >= (DEMO_TIME * 1000L)) {
      demo_time = millis();
      gCurrentPaletteNumber = random8(0, gGradientPaletteCount);
      if (g_args.change) {
        switch (demorun) {
          case 2: newMode = random8(0, maxMode); break;
          case 3:
            if (tek_my_mode >= (my_mode_count - 1)) tek_my_mode = 0;
            else tek_my_mode++;
            newMode = pgm_read_byte(my_mode + tek_my_mode);
            break;
          case 4: newMode = pgm_read_byte(my_mode + random8(my_mode_count)); break;
          case 1:
            if (newMode >= maxMode) newMode = 0;
            else newMode++;
            break;
        }
        StepMode = 1;
        if (CHANGE_SPARK == 4) rand_spark = random8(3) + 1;
      } else {
        gTargetPalette = gGradientPalettes[gCurrentPaletteNumber];
        switch (demorun) {
          case 2: ledMode = random8(0, maxMode); break;
          case 3:
            if (tek_my_mode >= (my_mode_count - 1)) tek_my_mode = 0;
            else tek_my_mode++;
            ledMode = pgm_read_byte(my_mode + tek_my_mode);
            break;
          case 4: ledMode = pgm_read_byte(my_mode + random8(my_mode_count)); break;
          case 1:
            if (ledMode >= maxMode) ledMode = 0;
            else ledMode++;
            break;
        }
        strobe_mode(ledMode, 1);
        PolCandle = random8(CANDLE_KOL);
      }
    }
  }
}

int main(int argc, char **argv) {
  g_args = parse_run_args(argc, argv);
  std::vector<uint8_t> modes = runner_parse_list(g_args.my);
  for (uint8_t m : modes) my_mode[my_mode_count++] = m;

  FrameWriter out(g_args.out);
  std::vector<uint8_t> rgb;
  uint32_t t = 0;
  nmfl::fl_set_millis(t);
  ref_setup();
  for (; t <= g_args.ms; t += 10) {
    nmfl::fl_set_millis(t);
    ref_loop();
    if (t % g_args.sample == 0) {
      rgb.resize(NUM_LEDS * 3);
      for (unsigned i = 0; i < NUM_LEDS; ++i) {
        rgb[i * 3] = leds[i].r;
        rgb[i * 3 + 1] = leds[i].g;
        rgb[i * 3 + 2] = leds[i].b;
      }
      out.write(rgb.data(), rgb.size());
    }
  }
  return 0;
}
