# Vendored FastLED 3.2.1 math

The notamesh effects were built with FastLED 3.2.1. The FastLED component of ESPHome does not work with ESP-IDF, so
the math the effects need is taken from the library and kept here. The strip drivers are not needed: ESPHome outputs
the pixels.

- **Source:** FastLED 3.2.1 (`library.properties`: `version=3.2.1`), the same as tag `3.2.1` in
  [FastLED/FastLED](https://github.com/FastLED/FastLED).
- **License:** MIT, see [`LICENSE.FastLED`](LICENSE.FastLED).

## Files

| Here | In the original |
| --- | --- |
| `fl_lib8tion.h`, `fl_lib8tion.cpp` | `lib8tion.h`, `lib8tion.cpp` |
| `fl_lib8tion_math8.h`, `fl_lib8tion_scale8.h`, `fl_lib8tion_trig8.h`, `fl_lib8tion_random8.h` | `lib8tion/*.h` |
| `fl_color.h`, `fl_pixeltypes.h` | `color.h`, `pixeltypes.h` |
| `fl_colorutils.h`, `fl_colorutils.cpp` | `colorutils.*` |
| `fl_hsv2rgb.h`, `fl_hsv2rgb.cpp` | `hsv2rgb.*` |
| `fl_noise.h`, `fl_noise.cpp` | `noise.*` |
| `fl_fastled_progmem.h`, `fl_cpp_compat.h` | `fastled_progmem.h`, `cpp_compat.h` |

ESPHome takes the files of an external component only from the root of its folder, so the files are flat, with the
`fl_` prefix.

## Patches (only these)

1. `#include` lines use the new names (`"lib8tion/math8.h"` → `"fl_lib8tion_math8.h"` and so on).
2. `#include "FastLED.h"` → `#include "fl_fastled.h"`.
3. `fl_pixeltypes.h`: `::scale8(` → `nmfl::scale8(` (6 places). FastLED calls the global function from the `CRGB`
   members of the same name, and here the whole library is in the `nmfl` namespace.
4. `fl_lib8tion.h`: the `q<>::operator*(int)` and `operator*(int, q<>)` overloads are enabled not only for
   `FASTLED_ARM` but also for `NOTAMESH_Q_INT_OPERATOR` (2 places). `fl_platform.h` defines this macro on RISC-V and
   Xtensa: in their newlib, `int32_t` is `long`, and without the `int` overload the call is ambiguous (ESP-IDF GCC).
   The computed result is the same.

## Own files

- `fl_fastled.h` replaces `FastLED.h`: the same math headers in the same order, without drivers.
- `fl_platform.h` / `fl_platform.cpp` replace `led_sysdefs.h` and `fastled_config.h`:
  - the `nmfl` namespace;
  - time for `beatsin*` and `EVERY_N_*` comes from `fl_set_millis()`, which the engine sets;
  - an `XY()` stub for the 2D `colorutils` functions, which the garland never calls.

## Known differences from AVR

The original ran on AVR (Pro Mini) and ESP32. On AVR some functions (`scale8`, `sin8`, `qadd8`…) are assembly; here
they are the C variants from the same files. FastLED intends them to be equivalent. The reference tests compare the
port with the original built from these same files, that is, with the C variants.
