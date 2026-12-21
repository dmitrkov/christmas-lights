# Reference run of notamesh 4.3

The port of the effects in `components/notamesh` is checked like this: two runs execute on the PC with the same
arguments, and their frames are compared byte for byte. The first run is the original 4.3 code (`ref_runner`), the
second is the ported code (`tests/host/port_runner`). The arguments are in `tests/host/runner_args.h`, the comparison
is in `tests/host/compare.cmake`.

## Source

- The `notamesh4BLE` archive (notamesh 4.3 by Dmitry Bikin, files dated up to 2022-01-31), published with the
  author's article about the ESP32 version; archive SHA-256
  `52967c9b639ca135d1f80c90dcfbd99271a95c5bdda554814e2eeec072f869a7`.
- notamesh is based on the notamesh sketch by Andrew Tuline
  ([atuline/FastLED-Demos](https://github.com/atuline/FastLED-Demos), GPL-3.0).
- FastLED 3.2.1 math: the same vendored copy as in the port (`components/notamesh/fl_*`). `FastLED.h` here is a shim
  that provides it together with `millis()` and `PROGMEM`.

## notamesh43/: verbatim copies

The effects, `addings.h`, `running_fire.h`, `gradient_palettes.h`, and also `_main.ino` and `notamesh4BLE.ino`. The
last two are only for comparison and are not compiled. Only the BOM and `\r` were removed, and, from the header
comments of `_main.ino` and `notamesh4BLE.ino`, the author's contacts, a donation wallet number and links to
third-party sites. The comments are kept as the original authors wrote them.

The only code change is **D4**: in `gradient_palettes.h` the `my_Flag` palette is replaced with `my_FlagUA`, the
flag of Ukraine. The bottom of the flag, yellow, is at the controller end. The change is marked
`DEVIATION(D4)`.

## ref_runner.cpp: adapted `_main.ino`

1. **Removed:** BLE (`send*` are empty stubs), buttons (`BtnHandler` is not called), status LEDs, EEPROM, TM1637,
   `FastLED.show()`. `setup()` → `ref_setup()`, the `SAVE_EEPROM 0` branch.
2. **Settings are variables from the arguments.** `#if` on them become plain `if`: `CHANGE_ON` in `loop()`,
   `CHANGE_SPARK == 4`, `PALETTE_TIME > 0`, `DIRECT_TIME > 0`, `BLACKSTART`, `RUNNING_FIRE` (`maxMode` 122 or 42).
   MY_MODE is an array from the `--my` argument instead of a PROGMEM constant.
3. **Fixed at compile time:**
   - `TOP_LENGTH 0`, `TOP_POSITION 0`, `TOP_GLITER_ON 0`;
   - `CANDLE_KOL 20`, `CANDLE_40 1`;
   - `BACKGR_ON 1`: the background color is blue; the `--background` flag turns it on, green and red are not
     tested;
   - `DEV_NOISE16 100`.

   CMake sets `MAX_LEDS`: `ref_runner8` (254) for the 8-bit branches of the original, `ref_runner16` (300) for the
   16-bit ones.
4. **Time.** `delay(10)` at the end of `loop()` is the 10 ms model time step. `setup()` has no `delay(1000)`, time
   starts at 0. The seed is `random16_set_seed(--seed)` without `random16_add_entropy`. The first effect selection
   in demo 4 happens before the generator is seeded, as in the original.
5. The `glitter`, `background`, `candle` macros of `_main.ino` are not defined: they conflict with the `RunArgs`
   fields. `loop()` reads the flags from `ExtFlag` directly.

## Snapshots

`--out` is a file with frames of `NUM_LEDS × 3` bytes (r, g, b), one snapshot every `--sample` ms (a multiple of
10).
