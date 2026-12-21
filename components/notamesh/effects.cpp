// Port of the notamesh 4.3 effects, verbatim from tests/reference/notamesh43/*.h and strobe_mode() of _main.ino.
// Globals are State fields (s.), #if MAX_LEDS < 255 is s.narrow(). Expressions that look odd (beatsin8 ranges
// with negative limits, ?: precedence in running_fire, serendipitous and colorwaves indexes) are as in the
// original.
#include "effects.h"

namespace notamesh {

using namespace nmfl;

namespace {

#define qsubd(x, b) ((x > b) ? s.wavebright : 0)
#define qsuba(x, b) ((x > b) ? x - b : 0)

constexpr uint16_t kDevNoise16 = 100;  // DEV_NOISE16

// PROG_RUN_FIRE from notamesh4BLE.ino: the running fire programs.
const uint8_t kProgRunFire[] = {
    8, 8, 0b10000000, 0b01000000, 0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001,
    7, 7, 0b01000000, 0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001,
    6, 6, 0b00100000, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001,
    5, 5, 0b00010000, 0b00001000, 0b00000100, 0b00000010, 0b00000001,
    4, 4, 0b00001000, 0b00000100, 0b00000010, 0b00000001,
    3, 3, 0b00000100, 0b00000010, 0b00000001,
    8, 8, 0b11100000, 0b01110000, 0b00111000, 0b00011100, 0b00001110, 0b00000111, 0b10000011, 0b11000001,
    8, 8, 0b11100100, 0b01110010, 0b00111001, 0b10011100, 0b01001110, 0b00100111, 0b10010011, 0b11001001,
    8, 8, 0b11110110, 0b01111011, 0b10111101, 0b11011110, 0b01101111, 0b10110111, 0b11011011, 0b11101101,
    6, 6, 0b00111000, 0b00011100, 0b00001110, 0b00000111, 0b00100011, 0b00110001,
};
constexpr uint16_t kProgRunFireCount = sizeof(kProgRunFire);

void blendwave(State &s) {
  CRGB *leds = s.leds.data();
  CRGB clr1;
  CRGB clr2;
  uint8_t speed;
  if ((s.end_led - s.start_led) >= 10) {
    speed = beatsin8(6, 0, 255);
    clr1 = blend(CHSV(beatsin8(3, 0, 255), 255, 255), CHSV(beatsin8(4, 0, 255), 255, 255), speed);
    clr2 = blend(CHSV(beatsin8(4, 0, 255), 255, 255), CHSV(beatsin8(3, 0, 255), 255, 255), speed);
    uint16_t loc1;
    if (s.narrow())
      loc1 = static_cast<uint8_t>(beatsin8(10, s.start_led, s.end_led - 1));
    else
      loc1 = beatsin16(10, s.start_led, s.end_led - 1);
    fill_gradient_RGB(leds, s.start_led, clr2, loc1, clr1);
    fill_gradient_RGB(leds, loc1, clr2, s.end_led - 1, clr1);
  }
}

void rainbow_beat(State &s) {
  if ((s.end_led - s.start_led) >= 10) {
    uint8_t beatA = beatsin8(17, 0, 255);
    uint8_t beatB = beatsin8(13, 0, 255);
    fill_rainbow(&s.leds[s.start_led], (s.end_led - s.start_led), (beatA + beatB) / 2, 8);
  }
}

void two_sin(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    s.thisphase += s.thisspeed * s.thisdir;
    s.thatphase += s.thatspeed * s.thisdir;
    s.thishue = s.thishue + s.thisrot;
    s.thathue = s.thathue + s.thatrot;
    for (uint16_t k = s.start_led; k < s.end_led; k++) {
      int thisbright = qsuba(cubicwave8((k * s.allfreq) + s.thisphase), s.thiscutoff);
      int thatbright = qsuba(cubicwave8((k * s.allfreq) + 128 + s.thatphase), s.thatcutoff);
      leds[k] = ColorFromPalette(s.current_palette, s.thishue, thisbright, s.blending);
      leds[k] += ColorFromPalette(s.current_palette, s.thathue, thatbright, s.blending);
    }
  }
}

void one_sin_pal(State &s) {
  CRGB *leds = s.leds.data();
  s.startindex += s.thisinc;
  s.thisindex = s.startindex;
  s.thisphase += s.thisdir;
  if ((s.end_led - s.start_led) >= 10) {
    for (uint16_t k = s.start_led; k < s.end_led; k++) {
      int thisbright = qsubd(cubicwave8((k * s.allfreq) + s.thisphase), s.thiscutoff);
      leds[k] = CHSV(s.bgclr, 255, s.bgbri);
      leds[k] += ColorFromPalette(s.current_palette, s.thisindex + k * s.thisinc, thisbright, s.blending);
      s.thisindex += s.thisrot;
    }
  }
}

void noise8_pal(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    for (uint16_t i = s.start_led; i < s.end_led; i++) {
      uint8_t index = inoise8(i * s.scale, s.dist + i * s.scale) % 255;
      leds[i] = ColorFromPalette(s.current_palette, index, 255, s.blending);
    }
    s.dist += beatsin8(10, 1, 4) * s.thisdir;
  }
}

void juggle_pal(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    s.thisindex = 0;
    fadeToBlackBy(&leds[s.start_led], (s.end_led - s.start_led), s.thisfade);
    for (uint8_t i = 0; i < s.numdots; i++) {
      leds[beatsin16(s.thisbeat + i + s.numdots, s.start_led, s.end_led - 1)] +=
          ColorFromPalette(s.current_palette, s.thisindex, 255, s.blending);
      s.thisindex += s.thisdiff;
    }
  }
}

void matrix_pal(State &s) {
  CRGB *leds = s.leds.data();
  if (s.thisrot) s.thisindex++;
  if ((s.end_led - s.start_led) >= 10) {
    if (random8(90) > 80) {
      if (s.thisdir == -1)
        leds[s.start_led] = ColorFromPalette(s.current_palette, s.thisindex, 255, s.blending);
      else
        leds[s.end_led - 1] = ColorFromPalette(s.current_palette, s.thisindex, 255, s.blending);
    } else {
      if (s.thisdir == -1)
        leds[s.start_led] = CHSV(s.bgclr, 255, s.bgbri);
      else
        leds[s.end_led - 1] = CHSV(s.bgclr, 255, s.bgbri);
    }
    if (s.thisdir == -1) {
      for (uint16_t i = s.end_led - 1; i > s.start_led; i--) leds[i] = leds[i - 1];
    } else {
      for (uint16_t i = s.start_led; i < s.end_led - 1; i++) leds[i] = leds[i + 1];
    }
  }
}

void three_sin_pal(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    s.wave1 += beatsin8(10, -4, 4) * s.thisdir;
    s.wave2 += beatsin8(15, -2, 2) * s.thisdir;
    s.wave3 += beatsin8(12, -3, 3) * s.thisdir;
    for (uint16_t k = s.start_led; k < s.end_led; k++) {
      uint8_t tmp = sin8(s.mul1 * k + s.wave1) + sin8(s.mul1 * k + s.wave2) + sin8(s.mul1 * k + s.wave3);
      leds[k] = ColorFromPalette(s.current_palette, tmp, 255, s.blending);
    }
  }
}

void serendipitous_pal(State &s) {
  CRGB *leds = s.leds.data();
  if (!s.serendip_timer_started) {  // static CEveryNSeconds: created on the first call
    s.serendip_timer.reset();
    s.serendip_timer_started = true;
  }
  if (s.serendip_timer) {
    s.X = s.Xorig;
    s.Y = s.Yorig;
  }
  s.Xn = s.X - (s.Y / 2);
  s.Yn = s.Y + (s.Xn / 2);
  s.X = s.Xn;
  s.Y = s.Yn;
  if ((s.end_led - s.start_led) >= 10) {
    s.thisindex = (sin8(s.X) + cos8(s.Y)) / 2;
    leds[s.X % ((s.end_led - s.start_led))] = ColorFromPalette(s.current_palette, s.thisindex, 255, s.blending);
    fadeToBlackBy(&leds[s.start_led], (s.end_led - s.start_led), 16);
  }
}

void noise16_pal(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    if ((s.end_led - s.start_led) <= kDevNoise16)
      fill_noise16(&leds[s.start_led], (s.end_led - s.start_led), s.octaves, s.x, s.xscale, s.hue_octaves, s.hxy,
                   s.hue_scale, s.hue_time);
    else {
      int8_t a;
      for (a = 0; a < ((s.end_led - s.start_led) / kDevNoise16); a++)
        fill_noise16(&leds[s.start_led + kDevNoise16 * a], kDevNoise16, s.octaves, s.x, s.xscale, s.hue_octaves,
                     s.hxy, s.hue_scale, s.hue_time);
      if ((s.end_led - s.start_led) > (kDevNoise16 * a))
        fill_noise16(&leds[s.start_led + kDevNoise16 * a], (s.end_led - s.start_led) - kDevNoise16 * a, s.octaves,
                     s.x, s.xscale, s.hue_octaves, s.hxy, s.hue_scale, s.hue_time);
    }
    s.hxy += s.hxyinc * s.thisdir;
    s.x += s.x_speed * s.thisdir;
    s.hue_time += s.hue_speed * s.thisdir;
  }
}

void plasma(State &s, uint8_t freq1, uint8_t freq2, int8_t phase1, int8_t phase2) {
  CRGB *leds = s.leds.data();
  int thisPhase = beatsin8(phase1, -64, 64);
  int thatPhase = beatsin8(phase2, -64, 64);
  if ((s.end_led - s.start_led) >= 10) {
    for (uint16_t k = s.start_led; k < s.end_led; k++) {
      int colorIndex = cubicwave8((k * freq1) + thisPhase) / 2 + cos8((k * freq2) + thatPhase) / 2;
      int thisBright = qsuba(colorIndex, beatsin8(7, 0, 96));
      leds[k] = ColorFromPalette(s.current_palette, colorIndex, thisBright, s.blending);
    }
  }
}

void rainbow_march(State &s) {
  if ((s.end_led - s.start_led) >= 10) {
    s.thisindex += s.thisrot * s.thisdir;
    fill_rainbow(&s.leds[s.start_led], (s.end_led - s.start_led), s.thisindex, s.thisdiff);
  }
}

void confetti_pal(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    fadeToBlackBy(&leds[s.start_led], (s.end_led - s.start_led), s.thisfade);
    uint16_t pos;
    if (s.narrow())
      pos = static_cast<uint8_t>(s.start_led + random8(s.end_led - s.start_led));
    else
      pos = s.start_led + random16(s.end_led - s.start_led);
    leds[pos] = ColorFromPalette(s.current_palette, s.thisindex + random8(s.thisdiff) / 4, 255, s.blending);
    s.thisindex = s.thisindex + s.thisinc;
  }
}

// fire.h with TOP_POSITION 0: the direction depends on thisdir.
void fire(State &s) {
  CRGB *leds = s.leds.data();
  const uint16_t start = s.start_led;
  const uint16_t end = s.end_led;
  if ((end - start) >= 10) {
    uint16_t x, k1, k2, k3, k4;
    if (s.narrow()) {
      uint8_t x8 = (end - start) / 10;
      uint8_t k1_8 = random8(x8 * 2);
      uint8_t k2_8 = random8(x8 * 2) + k1_8;
      uint8_t k3_8 = x8 * 3 + random8(x8 * 4);
      uint8_t k4_8 = (end - start) - 1;
      if ((k4_8 - k2_8) < k3_8)
        k3_8 = k4_8;
      else
        k3_8 = k3_8 + k2_8;
      x = x8, k1 = k1_8, k2 = k2_8, k3 = k3_8, k4 = k4_8;
    } else {
      x = (end - start) / 10;
      k1 = random8(x * 2);
      k2 = random8(x * 2) + k1;
      k3 = x * 3 + random8(x * 4);
      k4 = (end - start) - 1;
      if ((k4 - k2) < k3)
        k3 = k4;
      else
        k3 = k3 + k2;
    }

    if (s.thisdir == 1) {
      fill_gradient_RGB(leds, start, CRGB::White, start + k1, CRGB::Yellow);
      fill_gradient_RGB(leds, start + k1, CRGB::Yellow, start + k2, CRGB::Red);
      fill_gradient_RGB(leds, start + k2, CRGB::Red, start + k3, CRGB::Black);
      if (k3 < k4) fill_gradient_RGB(leds, start + k3, CRGB::Black, start + k4, CRGB::Black);
      for (uint8_t y = 0; y < x; y++) leds[start + random16(k2, end - start - 1)] = CRGB::Red;
    } else {
      if (s.narrow()) {
        uint8_t k1_8 = end - start - 1 - k1;
        uint8_t k2_8 = end - start - 1 - k2;
        uint8_t k3_8 = k3;
        if ((end - start - 1) < k3_8)
          k3_8 = 0;
        else
          k3_8 = end - start - 1 - k3_8;
        k1 = k1_8, k2 = k2_8, k3 = k3_8;
      } else {
        k1 = end - start - 1 - k1;
        k2 = end - start - 1 - k2;
        k3 = end - start - 1 - k3;
      }
      fill_gradient_RGB(leds, start + k1, CRGB::White, start + k4, CRGB::Yellow);
      fill_gradient_RGB(leds, start + k2, CRGB::Yellow, start + k1, CRGB::Red);
      fill_gradient_RGB(leds, start + k3, CRGB::Red, start + k2, CRGB::Black);
      if (k3 > 0) fill_gradient_RGB(leds, start, CRGB::Black, start + k3, CRGB::Black);
      for (uint8_t y = 0; y < x; y++) leds[start + random16(k2)] = CRGB::Red;
    }
  }
}

// candles.h with CANDLE_40 1 (the efimova1969 variant).
void candles(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    for (uint16_t x = s.start_led; x < s.end_led; x++) {
      uint8_t flicker = random8(1, 80);
      leds[x] = CRGB(255 - flicker * 2, 150 - flicker, flicker / 2);
    }
  }
}

void colorwaves(State &s) {
  CRGB *leds = s.leds.data();
  if ((s.end_led - s.start_led) >= 10) {
    uint8_t brightdepth = beatsin88(341, 96, 224);
    uint16_t brightnessthetainc16 = beatsin88(203, (25 * 256), (40 * 256));
    uint8_t msmultiplier = beatsin88(147, 23, 60);
    uint16_t hue16 = s.cw_hue16;
    uint16_t hueinc16 = beatsin88(113, 300, 1500);
    uint16_t ms = get_millisecond_timer();
    uint16_t deltams = ms - s.cw_last_millis;
    s.cw_last_millis = ms;
    s.cw_pseudotime += deltams * msmultiplier;
    s.cw_hue16 += deltams * beatsin88(400, 5, 9);
    uint16_t brightnesstheta16 = s.cw_pseudotime;
    for (uint16_t i = s.start_led; i < s.end_led; i++) {
      hue16 += hueinc16;
      uint8_t hue8 = hue16 / 256;
      uint16_t h16_128 = hue16 >> 7;
      if (h16_128 & 0x100) {
        hue8 = 255 - (h16_128 >> 1);
      } else {
        hue8 = h16_128 >> 1;
      }
      brightnesstheta16 += brightnessthetainc16;
      uint16_t b16 = sin16(brightnesstheta16) + 32768;
      uint16_t bri16 = (uint32_t)((uint32_t)b16 * (uint32_t)b16) / 65536;
      uint8_t bri8 = (uint32_t)(((uint32_t)bri16) * brightdepth) / 65536;
      bri8 += (255 - brightdepth);
      uint8_t index = hue8;
      index = scale8(index, 240);
      CRGB newcolor = ColorFromPalette(s.current_palette, index, bri8);
      if (s.thisdir == 1)
        nblend(leds[(s.end_led - 1) - i], newcolor, 128);
      else
        nblend(leds[i], newcolor, 128);
    }
  }
}

void running_fire(State &s, uint8_t prog, uint8_t effect, uint8_t clear) {
  CRGB *leds = s.leds.data();
  if ((prog != s.rf_prog) || (effect != s.rf_effect) || (clear != s.rf_clear)) {
    s.rf_prog = prog;
    s.rf_effect = effect;
    s.rf_clear = clear;
    uint8_t kol_prog = 0;
    s.rf_index_prog = 0;
    while (s.rf_index_prog < kProgRunFireCount) {
      kol_prog++;
      s.rf_index_prog += kProgRunFire[s.rf_index_prog] + 2;
    }
    s.rf_prog = s.rf_prog % kol_prog;
    kol_prog = 0;
    s.rf_index_prog = 0;
    while ((s.rf_index_prog < kProgRunFireCount) && (kol_prog != s.rf_prog)) {
      kol_prog++;
      s.rf_index_prog += kProgRunFire[s.rf_index_prog] + 2;
    }
  }
  if (((s.rf_index_prog + kProgRunFire[s.rf_index_prog] + 1) <= kProgRunFireCount) &&
      (kProgRunFire[s.rf_index_prog] > 0) && (kProgRunFire[s.rf_index_prog + 1] > 0) &&
      (kProgRunFire[s.rf_index_prog + 1] <= 8)) {
    uint8_t kol_bit = kProgRunFire[s.rf_index_prog + 1];
    uint8_t step = s.rf_step % kol_bit;
    if (s.thisdir == -1) step = kol_bit - step - 1;
    uint8_t tek_bit = kProgRunFire[s.rf_index_prog + step + 2];

    if (s.rf_clear) fadeToBlackBy(&leds[s.start_led], (s.end_led - s.start_led), s.rf_clear * 5 + 1);
    for (uint16_t i = s.start_led; i < s.end_led; i++) {
      uint8_t x;
      // ?: precedence as in the original: (sum + (effect & 1)) ? i : 0.
      if (s.rf_effect < 2)
        x = s.rf_step * 10 + s.rf_step2 + (s.rf_effect & 1) ? i : 0;
      else
        x = 32 * step + (s.rf_effect & 1) ? s.rf_step * 10 + s.rf_step2 : 0;
      if (!s.rf_clear) leds[i] = CRGB::Black;
      if (tek_bit & (0x01 << (i % kol_bit))) leds[i] = ColorFromPalette(s.current_palette, x, 255, s.blending);
    }
  }
  if (s.rf_step2 < 10)
    s.rf_step2++;
  else {
    s.rf_step2 = 0;
    s.rf_step++;
  }
}

}  // namespace

void run_mode(State &s, uint8_t mode, bool mc) {
  if (mc) {
    if (s.palette_time_s > 0) {
      if (s.palchg == 0) s.palchg = 3;
    } else {
      if (s.palchg == 0) s.palchg = 1;
    }
  }

  switch (mode) {
    case 0: if (mc) { s.thisdelay = 10; s.palchg = 0; } blendwave(s); break;
    case 1: if (mc) { s.thisdelay = 10; s.palchg = 0; } rainbow_beat(s); break;
    case 2: if (mc) { s.thisdelay = 10; s.allfreq = 2; s.thisspeed = 1; s.thatspeed = 2; s.thishue = 0; s.thathue = 128; s.thisdir = 1; s.thisrot = 1; s.thatrot = 1; s.thiscutoff = 128; s.thatcutoff = 192; } two_sin(s); break;
    case 3: if (mc) { s.thisdelay = 20; s.allfreq = 4; s.bgclr = 0; s.bgbri = 0; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 224; s.thisrot = 0; s.thisspeed = 4; s.wavebright = 255; } one_sin_pal(s); break;
    case 4: if (mc) { s.thisdelay = 10; } noise8_pal(s); break;
    case 5: if (mc) { s.thisdelay = 10; s.allfreq = 4; s.thisspeed = -1; s.thatspeed = 0; s.thishue = 64; s.thathue = 192; s.thisdir = 1; s.thisrot = 0; s.thatrot = 0; s.thiscutoff = 64; s.thatcutoff = 192; } two_sin(s); break;
    case 6: if (mc) { s.thisdelay = 20; s.allfreq = 10; s.bgclr = 64; s.bgbri = 4; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 224; s.thisrot = 0; s.thisspeed = 4; s.wavebright = 255; } one_sin_pal(s); break;
    case 7: if (mc) { s.thisdelay = 10; s.numdots = 2; s.thisfade = 16; s.thisbeat = 8; s.thisdiff = 64; } juggle_pal(s); break;
    case 8: if (mc) { s.thisdelay = 40; s.thisindex = 128; s.thisdir = -1; s.thisrot = 0; s.bgclr = 200; s.bgbri = 6; } matrix_pal(s); break;
    case 9: if (mc) { s.thisdelay = 10; s.allfreq = 6; s.thisspeed = 2; s.thatspeed = 3; s.thishue = 96; s.thathue = 224; s.thisdir = 1; s.thisrot = 0; s.thatrot = 0; s.thiscutoff = 64; s.thatcutoff = 64; } two_sin(s); break;
    case 10: if (mc) { s.thisdelay = 20; s.allfreq = 16; s.bgclr = 0; s.bgbri = 0; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 224; s.thisrot = 0; s.thisspeed = 4; s.wavebright = 255; } one_sin_pal(s); break;
    case 11: if (mc) { s.thisdelay = 50; s.mul1 = 5; s.mul2 = 8; s.mul3 = 7; } three_sin_pal(s); break;
    case 12: if (mc) { s.thisdelay = 10; } serendipitous_pal(s); break;
    case 13: if (mc) { s.thisdelay = 20; s.allfreq = 8; s.bgclr = 0; s.bgbri = 4; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 224; s.thisrot = 0; s.thisspeed = 4; s.wavebright = 255; } one_sin_pal(s); break;
    case 14: if (mc) { s.thisdelay = 10; s.allfreq = 20; s.thisspeed = 2; s.thatspeed = -1; s.thishue = 24; s.thathue = 180; s.thisdir = 1; s.thisrot = 0; s.thatrot = 1; s.thiscutoff = 64; s.thatcutoff = 128; } two_sin(s); break;
    case 15: if (mc) { s.thisdelay = 50; s.thisindex = 64; s.thisdir = -1; s.thisrot = 1; s.bgclr = 100; s.bgbri = 10; } matrix_pal(s); break;
    case 16: if (mc) { s.thisdelay = 10; } noise8_pal(s); break;
    case 17: if (mc) { s.thisdelay = 10; } plasma(s, 11, 23, 4, 18); break;
    case 18: if (mc) { s.thisdelay = 20; s.allfreq = 10; s.thisspeed = 1; s.thatspeed = -2; s.thishue = 48; s.thathue = 160; s.thisdir = -1; s.thisrot = 1; s.thatrot = -1; s.thiscutoff = 128; s.thatcutoff = 192; } two_sin(s); break;
    case 19: if (mc) { s.thisdelay = 50; s.palchg = 0; s.thisdir = 1; s.thisrot = 1; s.thisdiff = 1; } rainbow_march(s); break;
    case 20: if (mc) { s.thisdelay = 10; s.mul1 = 6; s.mul2 = 9; s.mul3 = 11; } three_sin_pal(s); break;
    case 21: if (mc) { s.thisdelay = 10; s.palchg = 0; s.thisdir = 1; s.thisrot = 2; s.thisdiff = 10; } rainbow_march(s); break;
    case 22: if (mc) { s.thisdelay = 20; s.palchg = 0; s.hxyinc = random16(1, 15); s.octaves = random16(1, 3); s.hue_octaves = random16(1, 5); s.hue_scale = random16(10, 50); s.x = random16(); s.xscale = random16(); s.hxy = random16(); s.hue_time = random16(); s.hue_speed = random16(1, 3); s.x_speed = random16(1, 30); } noise16_pal(s); break;
    case 23: if (mc) { s.thisdelay = 20; s.allfreq = 6; s.bgclr = 0; s.bgbri = 0; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 224; s.thisrot = 0; s.thisspeed = 4; s.wavebright = 255; } one_sin_pal(s); break;
    case 24: if (mc) { s.thisdelay = 10; } plasma(s, 23, 15, 6, 7); break;
    case 25: if (mc) { s.thisdelay = 20; s.thisinc = 1; s.thisfade = 2; s.thisdiff = 32; } confetti_pal(s); break;
    case 26: if (mc) { s.thisdelay = 10; s.thisspeed = 2; s.thatspeed = 3; s.thishue = 96; s.thathue = 224; s.thisdir = 1; s.thisrot = 1; s.thatrot = 2; s.thiscutoff = 128; s.thatcutoff = 64; } two_sin(s); break;
    case 27: if (mc) { s.thisdelay = 30; s.thisindex = 192; s.thisdir = -1; s.thisrot = 0; s.bgclr = 50; s.bgbri = 0; } matrix_pal(s); break;
    case 28: if (mc) { s.thisdelay = 20; s.allfreq = 20; s.bgclr = 0; s.bgbri = 0; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 224; s.thisrot = 0; s.thisspeed = 4; s.wavebright = 255; } one_sin_pal(s); break;
    case 29: if (mc) { s.thisdelay = 20; s.thisinc = 2; s.thisfade = 8; s.thisdiff = 64; } confetti_pal(s); break;
    case 30: if (mc) { s.thisdelay = 10; } plasma(s, 8, 7, 9, 13); break;
    case 31: if (mc) { s.thisdelay = 10; s.numdots = 4; s.thisfade = 32; s.thisbeat = 12; s.thisdiff = 20; } juggle_pal(s); break;
    case 32: if (mc) { s.thisdelay = 30; s.allfreq = 4; s.bgclr = 64; s.bgbri = 4; s.startindex = 64; s.thisinc = 2; s.thiscutoff = 224; s.thisphase = 0; s.thiscutoff = 128; s.thisrot = 1; s.thisspeed = 8; s.wavebright = 255; } one_sin_pal(s); break;
    case 33: if (mc) { s.thisdelay = 50; s.mul1 = 3; s.mul2 = 4; s.mul3 = 5; } three_sin_pal(s); break;
    case 34: if (mc) { s.thisdelay = 10; s.palchg = 0; s.thisdir = -1; s.thisrot = 1; s.thisdiff = 5; } rainbow_march(s); break;
    case 35: if (mc) { s.thisdelay = 10; } plasma(s, 11, 17, 20, 23); break;
    case 36: if (mc) { s.thisdelay = 20; s.thisinc = 1; s.thisfade = 1; } confetti_pal(s); break;
    case 37: if (mc) { s.thisdelay = 20; s.palchg = 0; s.octaves = 1; s.hue_octaves = 2; s.hxy = 6000; s.x = 5000; s.xscale = 3000; s.hue_scale = 50; s.hue_speed = 15; s.x_speed = 100; } noise16_pal(s); break;
    case 38: if (mc) { s.thisdelay = 10; } noise8_pal(s); break;
    case 39: if (mc) { s.thisdelay = 10; s.palchg = 0; } fire(s); break;
    case 40: if (mc) { s.thisdelay = 10; s.palchg = 0; } candles(s); break;
    case 41: if (mc) { s.thisdelay = 10; } colorwaves(s); break;
    case kModeBlack: if (mc) { s.palchg = 0; } fill_solid(s.leds.data(), s.num_leds, s.solid); break;
    default:
      if (mode >= kBaseModes && mode < kAllModes) {
        uint8_t mode_x = mode - kBaseModes;
        if (mc) { s.thisdelay = 10; }
        running_fire(s, mode_x >> 3, (mode_x >> 1) % 3, mode_x % 1);
      } else
        s.led_mode = 0;
      break;
  }
}

}  // namespace notamesh
