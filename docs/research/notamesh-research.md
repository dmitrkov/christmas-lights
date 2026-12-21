# Research: notamesh garland firmware → ESPHome

This document describes how the original Arduino garland firmware works and what of it maps onto ESPHome. It was
written before the port and is kept as background for the code: comments in `components/notamesh` refer to its
sections.

## 0. Design decisions

- No IR remote and no analog buttons: all control is from Home Assistant.
- By default the garland behaves like the original: right after power-on it runs demo mode 2 (random cycling of all
  effects), so it works on its own without HA. The MY_MODE list is a separate mode that can be selected in HA.
- Approach: a custom C++ component on ESP-IDF; board: ESP32-C3 Super Mini (TENSTAR ROBOT); palette auto-cycling
  (finding 4) is fixed; power-on behavior is a setting in HA ("Start demo" / "Restore previous" / "Stay off").
- Base version: notamesh **4.3 BLE** together with the "running fire" effects (section 7.1.1).

## 1. Source

- The analyzed firmware is notamesh 4: `notamesh4.ino` + 21 `.h` files, as it ran on a 12 V gazebo garland.
- The base author is Andrew Tuline (notamesh, 2018). The rework is by Dmitry Bikin (12.2018).
- Libraries next to it: FastLED 3.2.1, IRremote 2.2.3.
- The original board is an **Arduino Pro Mini** (5 V logic). `LED_DT 14` is pin A0.

### 1.1 Firmware variants

The effect code is the same in all variants. Only the settings differ (`diff --strip-trailing-cr`):

| Setting | gazebo (main) | gazebo (old) | notamesh4 | green 200 |
| --- | --- | --- | --- | --- |
| CHIPSET | WS2811 | WS2811 | WS2811 | **WS2812** |
| POWER_V / POWER_I | 12 V / 3000 mA | 12 / **5000** | 12 / **5000** | **5 / 2000** |
| DEMO_TIME | 120 s | **90** | **60** | 120 |
| PALETTE_TIME | 40 s | 40 | **30** | 40 |
| LOG_ON | 0 | 0 | **1** | 0 |

The differences in `commands.h` and `getirl.h` of the `notamesh4` variant are only the IR remote codes.

### 1.2 Settings of the main variant

`KOL_LED 200`, `COLOR_ORDER RGB`, `CHIPSET WS2811`, `IR_ON 0`, `KEY_ON 0`, `GLITER_ON 1`, `CANDLE_KOL 0` (candles
off at build time), `BACKGR_ON 1`, `DEMO_MODE 2`, `MY_MODE 0,1,2,4,5,9,10,11,14,16,17,18,19,21,22,28,30,32,34,36,37,38`,
`DEMO_TIME 120`, `CHANGE_ON 1`, `CHANGE_SPARK 4`, `CHANGE_TIME 7`, `DIRECT_TIME 20`, `PALETTE_TIME 40`.

## 2. Main findings

1. **MY_MODE has no effect in this firmware.** `DEMO_MODE 2` picks `random8(0, maxMode)` from all effects. Only
   modes 3 and 4 read the MY_MODE list (`notamesh4.ino:681-695`).
2. **Effect 41 (colorwaves) never comes up in mode 2.** `random8(0, 41)` gives 0…40. Effect 41 is available only in
   mode 1 (sequential) and from the remote.
3. **After power-on, the first 120 s always show effect 0** (blendwave). `ledMode = INITMODE = 0`, `demo_time = 0`.
4. **Palette auto-cycling turns off forever after effect 4, 16 or 38.** These effects set `palchg = 2/1/0`, and
   nothing sets it back to 3. After that the palette changes only this way: the demo picks a random palette number
   when it changes the effect, and it applies on the next `PALETTE_TIME` tick.
5. **The "background" (BACKGR_ON) is in fact a dim blue.** `leds[i].b += CRGB(5,5,5)` adds `1` to blue, because
   `CRGB` in FastLED 3.2.1 converts implicitly to `bool` (`pixeltypes.h:424`). Dark pixels slowly glow blue up to
   level 5.
6. **Some effects inherit parameters from the previous one.** Effect 26 does not set `allfreq`, effect 36 does not
   set `thisdiff`. How the effect looks depends on what ran before it.
7. **three_sin_pal uses only `mul1`.** All three sines take `mul1*k` (`three_sin_pal.h:30`); `mul2` and `mul3` have
   no effect.
8. **The transition shares variables.** At step 10 of the transition, `strobe_mode(newMode, 1)` is called: it clears
   the whole buffer and overwrites the shared parameters (`thisdelay`, `allfreq` and so on). Until the end of the
   transition, the old effect is drawn with the parameters of the new one.
9. **The FastLED current limit is designed for 5 V LEDs.** Model: red 80 mW, green 55 mW, blue 75 mW, dark pixel
   5 mW (`power_mgt.cpp:25-28`). Budget `12 V × 3000 mA = 36 W`. 200 white pixels by this model are 43 W, so full
   white is cut to about 83 %. Real 12 V WS2811 pixels draw a different current: measure it.

## 3. Main loop

`loop()` with no delays, on each iteration:

1. `demo_check()`: once per `DEMO_TIME`, picks a new effect and a new palette number, starts the transition.
2. Every 50 ms: `nblendPaletteTowardPalette(current, target, 24)` (outside a transition).
3. Every `PALETTE_TIME` s: if `palchg == 3`, palette number +1 in a circle; `target = palette[number]`.
4. Every `DIRECT_TIME` s: `thisdir *= -1`.
5. Every `thisdelay` ms (per effect, 10–50 ms): an effect frame on all `NUM_LEDS`; during a transition, a frame of the
   new effect on the first `StepMode` pixels and a "spark" at the boundary.
6. Every `CHANGE_TIME*1000/NUM_LEDS` ms (7000/200 = 35 ms): the transition boundary moves +1 pixel. At step 10 the
   new effect is initialized. When the boundary reaches the end, the new effect becomes the current one.
7. `addglitter(10)`: with probability 10/256 per loop iteration, one random pixel += white. **The rate depends on the
   loop speed**, not on the effect frame.
8. `addbackground()`: see finding 5.
9. `FastLED.show()`: with the power limit.

### 3.1 Demo modes (`DEMO_MODE`)

| # | Behavior |
| --- | --- |
| 0 | No demo: one effect (0 at start) |
| 1 | Sequential 0 → 41 → 0 |
| 2 | Random from 0…40 (**used**) |
| 3 | Sequential from the MY_MODE list (repeats allowed) |
| 4 | Random from the MY_MODE list |

### 3.2 Transition effect (`CHANGE_SPARK`), function `sparkler()` in `addings.h`

| # | What it draws at the transition boundary |
| --- | --- |
| 0 | Nothing, only the boundary |
| 1 | "Sparkler": 3 white pixels at random within 6 pixels before the boundary |
| 2 | One bright white pixel at the boundary |
| 3 | "Meteor": white, red, purple |
| 4 | Random 1–3, chosen per transition |

## 4. Effects

The number is the value in MY_MODE and in `strobe_mode()`. "Frame" is `thisdelay`, ms. "Palette": yes means the
color comes from the current palette; no means own colors.

| # | Function (file) | Frame | Palette | Parameters at start |
| --- | --- | --- | --- | --- |
| 0 | blendwave (blendwave.h) | 10 | no (HSV) | — |
| 1 | rainbow_beat (rainbow_beat.h) | 10 | no (rainbow) | — |
| 2 | two_sin (two_sin.h) | 10 | yes | allfreq 2, speed 1/2, hue 0/128, rot 1/1, cutoff 128/192, dir 1 |
| 3 | one_sin_pal (one_sin_pal.h) | 20 | yes | allfreq 4, bg 0/0, startindex 64, inc 2, cutoff 224, speed 4 |
| 4 | noise8_pal (noise8_pal.h) | 10 | yes | palchg 2 |
| 5 | two_sin | 10 | yes | allfreq 4, speed −1/0, hue 64/192, rot 0/0, cutoff 64/192 |
| 6 | one_sin_pal | 20 | yes | allfreq 10, bg 64/4 |
| 7 | juggle_pal (juggle_pal.h) | 10 | yes | dots 2, fade 16, beat 8, diff 64 |
| 8 | matrix_pal (matrix_pal.h) | 40 | yes | index 128, dir 1, rot 0, bg 200/6 |
| 9 | two_sin | 10 | yes | allfreq 6, speed 2/3, hue 96/224, rot 0/0, cutoff 64/64 |
| 10 | one_sin_pal | 20 | yes | allfreq 16, bg 0/0 |
| 11 | three_sin_pal (three_sin_pal.h) | 50 | yes | mul 5/8/7 (only 5 has an effect) |
| 12 | serendipitous_pal (serendipitous_pal.h) | 10 | yes | X/Y reset every 5 s |
| 13 | one_sin_pal | 20 | yes | allfreq 8, bg 0/4 |
| 14 | two_sin | 10 | yes | allfreq 20, speed 2/−1, hue 24/180, rot 0/1, cutoff 64/128 |
| 15 | matrix_pal | 50 | yes | index 64, dir −1, rot 1, bg 100/10 |
| 16 | noise8_pal | 10 | yes | palchg 1 |
| 17 | plasma(11,23,4,18) (plasma.h) | 10 | yes | — |
| 18 | two_sin | 20 | yes | allfreq 10, speed 1/−2, hue 48/160, dir −1, rot 1/−1, cutoff 128/192 |
| 19 | rainbow_march (rainbow_march.h) | 50 | no (rainbow) | dir 1, rot 1, diff 1 |
| 20 | three_sin_pal | 10 | yes | mul 6/9/11 (only 6 has an effect) |
| 21 | rainbow_march | 10 | no | rot 2, diff 10 |
| 22 | noise16_pal (noise16_pal.h) | 20 | yes | all noise parameters random |
| 23 | one_sin_pal | 20 | yes | allfreq 6, bg 0/0 |
| 24 | plasma(23,15,6,7) | 10 | yes | — |
| 25 | confetti_pal (confetti_pal.h) | 20 | yes | inc 1, fade 2, diff 32 |
| 26 | two_sin | 10 | yes | speed 2/3, hue 96/224, rot 1/2, cutoff 128/64; **allfreq inherited** |
| 27 | matrix_pal | 30 | yes | index 192, dir −1, rot 0, bg 50/0 |
| 28 | one_sin_pal | 20 | yes | allfreq 20, bg 0/0 |
| 29 | confetti_pal | 20 | yes | inc 2, fade 8, diff 64 |
| 30 | plasma(8,7,9,13) | 10 | yes | — |
| 31 | juggle_pal | 10 | yes | dots 4, fade 32, beat 12, diff 20 |
| 32 | one_sin_pal | 30 | yes | allfreq 4, bg 64/4, cutoff 128, rot 1, speed 8 |
| 33 | three_sin_pal | 50 | yes | mul 3/4/5 (only 3 has an effect) |
| 34 | rainbow_march | 10 | no | dir −1, rot 1, diff 5 |
| 35 | plasma(11,17,20,23) | 10 | yes | — |
| 36 | confetti_pal | 20 | yes | inc 1, fade 1; **diff inherited** |
| 37 | noise16_pal | 20 | yes | fixed noise parameters |
| 38 | noise8_pal | 10 | yes | palchg 0 |
| 39 | fire (fire.h) | 10 | no (white/yellow/red) | — |
| 40 | candles (candles.h) | 10 | no (warm) | — |
| 41 | colorwaves (colorwave.h) | 10 | yes | — |

Service modes of the remote (not ported): 100, a solid color from the palette; 200/201, length calibration. The
remote's solid colors (`IR_Key_Solid_*`) are replaced in HA by the normal light color selection.

### 4.1 Palettes

34 gradient palettes (`gradient_palettes.h`, cpt-city), order in `gGradientPalettes[]`: Sunset_Real,
es_rivendell_15, es_ocean_breeze_036, rgi_15, retro2_16, Analogous_1, es_pinksplash_08, Coral_reef,
es_ocean_breeze_068, es_pinksplash_07, es_vintage_01, departure, es_landscape_64, es_landscape_33, rainbowsherbet,
gr65_hult, gr64_hult, GMT_drywet, ib_jul01, es_vintage_57, ib15, Fuschia_7, es_emerald_dragon_08, lava, fire,
Colorfull, Magenta_Evening, Pink_Purple, es_autumn_19, BlacK_Blue_Magenta_White, BlacK_Magenta_Red,
BlacK_Red_Magenta_Yellow, Blue_Cyan_Yellow, bhw1_28. At start the current palette is black and blends smoothly into
Sunset_Real.

### 4.2 What the effects need from FastLED

`sin8`, `cos8`, `cubicwave8`, `beatsin8/16/88`, `random8/16` with `random16_add_entropy`, `scale8`, `qsub*`,
`inoise8`, `fill_noise16`, `CRGBPalette16`, `ColorFromPalette` (LINEARBLEND), `nblendPaletteTowardPalette`, gradient
palettes `DEFINE_GRADIENT_PALETTE`, `fill_rainbow`, `fill_gradient_RGB`, `fadeToBlackBy`, `nblend`, `blend`,
`CHSV` → RGB (rainbow), `EVERY_N_*`. The FastLED license is MIT.

## 5. ESPHome: checked facts

Version used: **ESPHome 2026.12.1**. The facts come from the esphome.io documentation and from the code of the
installed package.

| Fact | Source |
| --- | --- |
| ESP-IDF is the default framework for ESP32, C3, S2, S3 since 2026.1 | blog 2026.1 |
| The FastLED component does not work with ESP-IDF | `components/light/fastled` |
| NeoPixelBus on ESP32 is deprecated since 2026.6, to be removed no later than 2027.1; ESP8266 is not affected | `neopixelbus` |
| `channel_colors` replaces `rgb_order` since 2026.8; the old keys stay until 2027.3.0 | blog 2026.8 |
| `initial_state.effect`, `restore_state` since 2026.10 | `light/index` |
| `power_estimation` with `max_current_ma` since 2026.11, applies to effects and lambdas | blog 2026.11, `light/index` |
| `esp32_rmt_led_strip`: `use_dma` only on ESP32-S3 and P4 | `esp32_rmt_led_strip/light.py` |
| RMT TX memory: ESP32 512 symbols, C3 96 (one strip can take 192), S3 192; C3 default is 96 | same |
| Without DMA, RMT buffers a few pixels; flicker is possible when the interrupt is late | `esp32_rmt_led_strip` |
| `i2s_clockless_led_strip` (I2S + DMA): C3 has 1 port, S3 has 2; the classic ESP32 is not supported | `i2s_clockless_led_strip` |
| Built-in addressable effects: rainbow, color_wipe, scan, twinkle, random_twinkle, fireworks, flicker, lambda | `light/effects.py` |
| `esphome: includes:` copies a .h file and makes it available in lambdas | `esphome` |
| `external_components` from a local folder | `external_components` |

### 5.1 What maps onto stock ESPHome

| Requirement | ESPHome feature |
| --- | --- |
| On/off, brightness | `light` (addressable strip) |
| Effect list in HA | light effects (42 + "Demo") |
| Restore after a power loss | `restore_state` / `initial_state.effect` |
| Current limit for the PSU | `power_estimation.max_current_ma` |
| DEMO_TIME, CHANGE_TIME, DIRECT_TIME, PALETTE_TIME, KOL_LED | `number` (template, `restore_value`) |
| CHANGE_ON, GLITER_ON, BACKGR_ON | `switch` (template, `restore_mode`) |
| DEMO_MODE, CHANGE_SPARK, palette | `select` (template, `restore_value`) |
| MY_MODE | `text` (template, `restore_value`), format "0,1,2,…" |
| Current effect and palette in the demo | `text_sensor` |
| Schedule | HA automations |

### 5.2 What needs custom C++

All 42 effects, the palettes, the demo, the smooth transition with sparks, glitter and background. Stock ESPHome
effects have no equivalents. The FastLED math must move into the component: the FastLED library does not work in an
ESP-IDF build.

### 5.3 KOL_LED without reflashing

The strip `num_leds` is set at build time. The working scheme: declare the strip with headroom (for example 300),
and the effect engine draws only the first N and turns off the rest. N is a `number` in HA. No separate component
is needed. Caveat: `idle_ma_per_led` in `power_estimation` counts all `num_leds`, not N.

### 5.4 Current limit as in the original

The FastLED model scaled to 12 V: red 6.67 mA, green 4.58 mA, blue 6.25 mA, dark pixel 0.42 mA, budget 3000 mA.
This reproduces the behavior of the original. For real pixels, measure the current and set your own constants
(`docs/hardware.md`: the scaled model turned out 1.5–2.2 times too low).

## 6. Hardware

- **Garland:** 12 V WS2811 pixels ("balls"), 200 pcs, color order RGB.
- **Signal level.** WS2811 reads a "1" from ~0.7 × the chip VDD (≈3.5 V at 5 V). The ESP32 output is 3.3 V: at the
  limit. A level shifter is needed: 74AHCT1G125 / 74AHCT125 at 5 V, a 220–470 Ohm series resistor on the data line,
  a common ground with the 12 V PSU.
- **ESP power:** from 12 V through a buck converter to 5 V.

### 6.1 Board comparison

| Board | Strip driver | Resources | Pros | Cons |
| --- | --- | --- | --- | --- |
| **ESP32-C3** (target) | RMT without DMA (up to 192 symbols ≈ 8 pixels of buffer) or I2S + DMA | 1 RISC-V core 160 MHz, 400 KB SRAM | ESP-IDF, small, cheap; enough resources for 200 LEDs | one core shares Wi-Fi and effects; RMT without DMA can flicker, then use I2S |
| **ESP32-S3** | RMT **with DMA** or I2S + DMA | 2 cores 240 MHz, 512 KB SRAM | the most reliable output, spare CPU | larger and more expensive |
| **M5Stack Atom S3 Lite** | as S3 | as S3 | case, USB-C, compact | the built-in RGB LED takes a channel if used; few pins |
| **ESP32-WROOM-32** | RMT up to 512 symbols (≈21 pixels of buffer), no DMA | 2 cores 240 MHz | large RMT buffer, two cores | the ESPHome I2S driver does not support it |
| **ESP-32U** | as WROOM-32 | as WROOM-32 | **external antenna connector**, useful if Wi-Fi is weak at the site | as WROOM-32 |
| **ESP8266** | NeoPixelBus (Arduino), DMA only on GPIO3 | 80 MHz, ~80 KB RAM | cheap | Arduino only, the weakest, no RMT; not recommended |

Memory: 200 pixels × 3 bytes = 600 bytes of buffer, the palettes take a few KB. Any of these boards has enough.

## 7. Newer versions of notamesh and FastLED

### 7.1 notamesh by Dmitry Bikin

Sources: the author's two articles about the project (Nano version, 2018-12-11, with updates; ESP32 version,
2020-11-04) and the firmware archives linked from them. The articles do not state a license; the work is derived
from Andrew Tuline's notamesh, which is GPL-3.0 ([atuline/FastLED-Demos](https://github.com/atuline/FastLED-Demos)).

| Version | File date | What is new compared to 4 |
| --- | --- | --- |
| 4 (analyzed above) | 01.2019 | — |
| 4.1 plus | — | `running_fire.h` ("running fire" effects) |
| 4.2 Biblio / Gyver / **ESP32** | 12.2021 | 4 GyverButton buttons, 2 status LEDs, candles, "tree top" (`TOP_*`), `BLACKSTART`, `PALETTE_SPEED`, `SAVE_EEPROM`, `MAX_LEDS` up to 500 |
| 4.3 BLE (ESP32) | 01.2022 | 4.2 + control from an Android app over Bluetooth LE (MIT App Inventor), `MAX_LEDS` up to 1000 |

Code comparison (4 → 4.2 ESP32 → 4.3):

- **Effects 0…41 are the same, with the same numbers and the same parameters.** Unchanged: confetti, matrix,
  noise8, one_sin, plasma, rainbow_beat, rainbow_march, serendipitous, three_sin, two_sin, palettes (4.2). Small
  changes: blendwave, candles, colorwave, juggle, noise16. Fire was reworked for the "tree top". 4.3 has more small
  edits in all files (mostly formatting and BLE support).
- **122 effects = 42 + 80 "running fire"** (10 programs × 8 variants, numbers 42…121). They are on only with
  `RUNNING_FIRE 1`, off by default (`maxMode` 42).
- **Demo with `maxMode 42`**: `random8(0, 42)` gives 0…41, so effect 41 does come up in the random demo (finding 2
  is fixed).
- `palchg` is reworked: effects without a palette set `palchg=0`. Finding 4 is different in 4.2.
- Background (`addbackground`): the same `CRGB` → 1 bug (finding 5 is not fixed).
- 4.3: 39 declared gradient palettes (34 in 4).
- No version has Wi-Fi, MQTT or Home Assistant.

### 7.1.1 Details of 4.3 BLE (the base of the port)

The `notamesh4BLE` archive (files up to 2022-01-31): `notamesh4BLE.ino` (settings), `_main.ino` (logic), effects
`*.h`, `running_fire.h`, `ledBLE.h` / `protocol.h` (BLE), `getirl.h` (buttons). Differences from 4:

- **Effects draw into the segment `[StartLed, EndLed)`** instead of `[0, KolLed)`.
- **Transition.** The old effect is drawn on `[StepMode, N)`, the new one on `[0, StepMode−5)`. `sparkler()` turns
  off 10 pixels before `StepMode` and draws the spark. The new effect is initialized (`mc=1`) on the first frame
  after `StepMode > 10` (`newModeFlag`), without clearing the buffer. Boundary step:
  `max(20 ms, CHANGE_TIME*1000/N)`; the `change_increment` is computed once (`static`).
- **Palettes (`palchg`).** With `mc=1`, `palchg 0 → 3`. Effects without a palette (0, 1, 19, 21, 22, 34, 37, 39, 40)
  set `palchg=0`, and auto-cycling pauses on them. The author fixed finding 4.
- **Palette blend speed**: `PALETTE_SPEED` (48 by default; 24 in version 4).
- **Start.** `BLACKSTART 1`: start from black, transition into the first effect. The current palette at start is
  palette 0, not black.
- **ESP32: `delay(10)` at the end of `loop()`.** Glitter, background and candles fire about once per 10 ms plus the
  time of `show()`.
- **Background**: the same `+= CRGB(...)` (+1) bug. The color: `BACKGR_ON` 1 blue, 2 green, 3 red.
- **Candles**: the `addcandle()` overlay: every `CANDLE_KOL`-th pixel (20 by default) flickers with the candle
  palette, `CANDLE_ON 0` turns it off. Effect 40 "candles" is the efimova1969 variant (`CANDLE_40 1`).
- **Tree top** (`TOP_*`) and a different color order on part of the garland (`COOP_COLOR_*`) are not needed for a
  plain garland. Fire with `TOP_POSITION 2` burns in one direction. With `TOP_POSITION 0` the direction changes, as
  in 4.
- **"Running fire"**: modes 42…121, `mode_x = mode−42`, `running_fire(mode_x>>3, (mode_x>>1)%3, mode_x%1)`. 10
  programs (`PROG_0…9`) × variant 0…2. The third argument `mode_x % 1` is always 0, and neighbor numbers give the
  same variant. So of 80 numbers only **30** are distinct effects. In the color formula
  `x = … + (tek_effect & 1) ? i : 0`, operator precedence reduces the color to `i` (the pixel index) almost always.
- **Demo** with `RUNNING_FIRE 1`: `random8(0, 122)`, so 80 of 122 numbers (≈66 %) are running fire.
- **Palettes: 25 active.** 20 from cpt-city and 5 by the author: `my_GreenYellow`, `my_BlueYellow`,
  `my_FuchsiaYellow`, `my_Rainbow`, `my_Flag`. The port replaces `my_Flag` with the flag of Ukraine (deviation D4).
  The other 14 of the 39 declared are commented out.
- `SetMode` sets `demorun += 100` (demo paused) instead of 0. The demo resumes on a command.
- Over BLE you control: mode, palette, brightness, demo, direction, glitter, background, candles, delay (speed),
  number of LEDs, color order RGB/GRB.

### 7.2 FastLED

- The original firmware was built with FastLED **3.2.1**.
- The current FastLED branch is 3.10.x. It adds drivers, platforms and new visualizers. notamesh effects need only
  the math (lib8tion, noise, colorutils, palettes). Whether that math changed between 3.2.1 and 3.10 was not checked.
- For a one-to-one match with the original, the reference is 3.2.1.

## 8. Open questions at the time of research

1. Board choice (see 6.1). Resolved: ESP32-C3 Super Mini.
2. Real current draw of the pixels on full white: measure. Resolved for two garlands, see `docs/hardware.md`.
3. Whether to port the known bugs of the original (findings 4–8) one to one or fix them. Resolved: one to one,
   except finding 4 (fixed in 4.3 already) and the deviations listed in `components/notamesh/engine.cpp`.
4. How far the installation site is from the Wi-Fi access point (affects the choice of the ESP-32U with an antenna).
5. License of the notamesh code. Andrew Tuline's notamesh is GPL-3.0 (atuline/FastLED-Demos); Bikin's articles
   state no license. This project is published under GPL-3.0 with attribution to both.
