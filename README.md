# Christmas lights: notamesh on ESPHome

ESPHome firmware for an addressable pixel garland (WS2811 / WS2812) on an **ESP32-C3 Super Mini**. It reproduces
the effects and the demo mode of the Arduino firmware **notamesh 4.3** and adds control from Home Assistant: on/off,
brightness, effects, demo modes, timings, palettes.

- 42 notamesh effects + 30 distinct "running fire" effects, each available as an ESPHome light effect, plus "Demo".
- Demo modes: sequential or random, over all effects or over your own list ("My effects").
- Smooth transitions between effects with a spark / bright light / meteor at the boundary.
- 25 gradient palettes with automatic cycling or a fixed palette; glitter, background and candle overlays.
- "Night light": five slow warm effects at low brightness, without flashes, with their own brightness setting.
- Number of LEDs, timings and power-on behavior are set from HA and survive a reboot. No reflashing needed.
- Works without HA: after power-on it starts the demo on its own.
- A second device, a [star tree topper](#star-tree-topper): 12 pixels, 15 effects that follow the shape of the star, and
  colors that an automation can set.
- A third device, an [iDeal Led strip](#ideal-led-strip) without its Bluetooth controller: the 20 original modes, pictures
  made of single LEDs, and everything that a garland can do. A window cornice and a TV backlight can be zones of their own, and
  two strips can work as one.
- A fourth device, an [iDeal Led curtain](#ideal-led-curtain) of 20 x 20 LEDs, also without its controller: a gallery of moving
  patterns and pictures that the board draws itself.
- On the star, the strip and the curtain one effect fades into the next one in 3 seconds. A switch turns this off.
- A [New Year show](#new-year-show): a countdown of the last minute and fireworks at midnight, in step on all the boards.
- The ported code is checked against the original byte for byte: host tests run the original 4.3 code and the port
  side by side and compare every frame.

## Hardware

- ESP32-C3 Super Mini; garland data on GPIO10. For the curtain we recommend an
  [ESP32-S3 Super Mini](docs/hardware.md#curtain-on-an-esp32-s3).
- WS2811 12 mm pixel strings, 5 V or 12 V.
- A 3.3 V → 5 V level shifter on the data line: one AO3400A MOSFET and one 470 Ohm resistor
  ([schematic](docs/level-shifter.svg)).
- A DD4012SA 5 V buck module powers the board, with a common ground with the garland PSU.

The parts list with links, wiring and current calibration are in [docs/hardware.md](docs/hardware.md).

## Configurations

| File | Garland |
| --- | --- |
| `christmas-lights.yaml` | 12 V WS2811, 200 pixels, PSU 12 V / 3 A (current model not measured) |
| `christmas-lights-200.yaml` | 12 V, 200 pixels, PSU 12 V / 3 A, measured current model |
| `christmas-lights-tree-150.yaml` | 5 V, 150 pixels, PSU 6.76 V / 3 A, measured current model |
| `christmas-lights-bench.yaml` | 5 V, 150 pixels, bench |
| `garland.yaml` | shared package: light, effects, HA entities |
| `christmas-lights-star-14.yaml` | **Star 14**, the recommended star tree topper: 5 V, 14 pixels, measured current model |
| `christmas-lights-star.yaml` | Star 13, a star tree topper with another layout: 5 V, 13 pixels |
| `star.yaml` | shared package of the stars; they do not use `garland.yaml` |
| `christmas-lights-strip.yaml` | iDeal Led strip: 5 V, 186 pixels, 180 of them lit, PSU 5 V / 2.1 A |
| `christmas-lights-strip-double.yaml` | two iDeal Led strips as one light, 5 V, 100 pixels each, on an ESP32-S3-Zero, PSU 5 V / 2.4 A, measured current model |
| `strip.yaml` | shared package of the strips, on top of `garland.yaml` |
| `strip-tv.yaml` | a TV backlight on a part of a strip |
| `christmas-lights-curtain.yaml` | iDeal Led curtain: 5 V, 400 pixels, 20 strings of 20, PSU 5 V / 3 A, measured power |
| `christmas-lights-curtain-s3.yaml` | the same curtain on an ESP32-S3 Super Mini, recommended |
| `s3-super-mini.yaml` | the ESP32-S3 Super Mini board |
| `curtain.yaml` | shared package of the curtains, on top of `garland.yaml` |
| `ideal-led.yaml` | the part that the strips and the curtains share |
| `strip-part.yaml` | a light on a part of a string, used by the stars, the strips and the curtains |
| `new-year.yaml` | exact time and the New Year show, used by all the packages |

Make your own config from one of these: set the name, `channel_colors`, the number of pixels and the current model
in `substitutions`. **Measure the current of your garland** before you run full white or the demo at 100 %
brightness, and set `max_current_ma` below your PSU rating. See "Power and current" in `docs/hardware.md`.

## Quick start

1. Copy `secrets.yaml.example` to `secrets.yaml` and fill in real values: Wi-Fi, a fallback AP password, an OTA
   password and an API encryption key per device (`openssl rand -base64 32`). The template holds only fake
   `example-…` placeholders: none of them must stay in the real file.
2. Check and build:

   ```bash
   esphome config christmas-lights-bench.yaml
   esphome compile christmas-lights-bench.yaml
   ```

3. Flash over USB the first time (`esphome run christmas-lights-bench.yaml`), then over OTA.

Requires ESPHome 2026.11 or later (`power_estimation` with `max_current_ma`); tested with 2026.12. On Windows, run `esphome compile` from PowerShell or cmd: from Git Bash (MSYS) ESPHome
does not install ESP-IDF.

## Home Assistant entities

| Entity | Type | What it does |
| --- | --- | --- |
| Garland | light | on/off, brightness, effect ("Demo", "Night light" or a single effect) |
| Demo mode | select | Sequential all / Random all / Sequential (my effects) / Random (my effects) |
| My effects | text | effect numbers for the "my effects" demo modes, for example `0,1,2,4,5,9` |
| Running fire in demo | switch | add the running fire effects (42…121) to the demo |
| Demo effect time | number | seconds per effect in the demo |
| Smooth transition, Transition effect, Transition time | switch, select, number | how effects change |
| Direction change time, Palette change time | number | 0 turns the change off |
| Palette | select | Auto (cycling) or a fixed palette |
| Glitter, Background, Candles | switch, select, switch | overlays |
| Number of LEDs | number | active length of the garland |
| Night light brightness | number | 1–30 %, default 5; the brightness of the light does not affect the night light |
| Night light: embers, breath, warm waves, fireflies, sunset | switch | the enabled effects take turns, 10 minutes each; if all are off, all are used |
| Power-on behavior | select | Start demo / Restore previous / Stay off / Start night light |
| Current effect, Current palette, Firmware version | text sensor | state |

### Dashboard card and schedule

[home-assistant/](home-assistant/README.md) has a ready "Winter night" dashboard card with all the modes and the night
light, and a package that turns the garland on at a set time, switches it to the night light in the evening and turns
it off. Both are optional.

## New Year show

![Countdown and fireworks](docs/new-year.gif)

The animation is a simulation, drawn from the frames of the real code. The first 54 seconds of the countdown are sped up.

On December 31 every garland and star shows it on its own, on top of the current effect:

| Time | Garland | Star |
| --- | --- | --- |
| 23:59:00 | the tree is blue, and a yellow light climbs from the bottom to the top: the colors of the Ukrainian flag. Everything beats every second | beats together with the tree |
| 23:59:50 | the beats get stronger | ten points are lit, and one goes out every second |
| 00:00:00 | a white wave runs down the tree, then a minute of fireworks and white flashes | a flash; every fourth rocket reaches the star, and it explodes too |
| 00:01:00 | the previous effect and brightness are back | the same |

An [iDeal Led curtain](#ideal-led-curtain) shows the same at the same moment: yellow fills the blue curtain from the bottom, the last
ten seconds are large digits from 10 to 1, then a white wave and rockets with round explosions.

The boards do not talk to each other: they take the time from NTP servers and draw the same frame at the same moment. Home
Assistant is not needed.

| Entity | Type | What it does |
| --- | --- | --- |
| New Year countdown | switch | the show on December 31, on by default (off on a strip) |
| New Year rehearsal | button | the same show now: the countdown starts with the next minute. Boards that get the command in the same minute run together |
| Time synced | binary sensor | without the exact time there is no show |

Before the holiday:

- **Press "New Year rehearsal" and watch the whole show.** It runs at full brightness, whatever the slider says; only
  `max_current_ma` limits it. If you have not measured the current of your garland, do it first, or turn the switch off.
- The garland must start at the bottom of the tree.
- The time zone is the one of the computer that builds the firmware. If the lights are in another one, set `timezone` in
  `new-year.yaml`. To run without the internet, put a time server of your own network first in `servers`.
- The light must be on and must show an effect. A plain color does not show the countdown.
- There are many small white flashes. The tests check that the whole garland does not flash more than twice a second, but
  think of guests who are sensitive to flashing lights.

## Star tree topper

A clear plastic star with a piece of an addressable string inside: five pixels in the tips, seven in the middle. It is a
separate device with its own effects, because an effect made for a long line looks like random blinking on 12 points.

There are two versions. The number in the name is the length of the string in pixels:

| **Star 14: recommended** | Star 13 |
| --- | --- |
| ![Star 14: pixel numbers](docs/star-14-pixels.svg) | ![Star 13: pixel numbers](docs/star-13-pixels.svg) |
| `christmas-lights-star-14.yaml` | `christmas-lights-star.yaml` |
| the ring is on the rays | the ring is opposite the valleys |
| the shell has places for the LEDs | no places for the LEDs, they are held by hot glue |
| shell: [RGB star with a remote control, AliExpress](https://www.aliexpress.com/item/1005013745048094.html) | shell: the star of a curtain light |

If you build a new one, take Star 14.

![The 15 star effects](docs/star-effects.gif)

The animation is a simulation of Star 14, drawn from the frames of the real effect code.

| Effect | What you see |
| --- | --- |
| Twinkle | every point brightens and dims on its own |
| Twinkle: frost | single white sparks over a dim background |
| Twinkle: embers | slow glowing embers |
| Run: beam | a beam turns around the center |
| Run: comet | a comet with a tail runs around the tips |
| Run: one stroke | a light draws a five-pointed star without lifting the pen |
| Run: outline | two lights run along the outline, opposite each other |
| Run: carousel | the tips turn one way, the ring the other way |
| Waves | the colors spread from the center to the tips |
| Waves: swirl | the colors swirl around the center |
| Waves: flower | opens from the center and closes again |
| Waves: heartbeat | a double beat spreads from the center |
| Burst | a flash flies out to the tips |
| Burst: firework | a spark climbs from the holder and explodes |
| Burst: falling stars | stars fall from the tips to the center |

The star shows several theme colors at the same time, so it matches the lights below it.

"Demo" shows all of them in turn, 2 minutes each. "Night light" is the same as for the garlands. After a
power loss the star goes back to its previous state: a star that was off stays dark. The board saves the state once a
minute, so a change made just before the power loss can be lost.

| Entity | Type | What it does |
| --- | --- | --- |
| Star | light | on/off, brightness, effect |
| Colors | text | 1 to 7 colors, `RRGGBB` separated by commas, for example `E60000,00AA14,FFAA28` |
| Night light brightness | number | 1–30 %, default 5 |
| Smooth transitions | switch | effects and colors fade into each other in 3 seconds, on by default |
| Power-on behavior | select | Restore previous (default) / Turn on, with the last effect / Stay off |
| Firmware version | text sensor | state |

An effect name starts with the kind of motion, so an automation can give the star the colors and the mood of the other
lights. The entity IDs below are for Star 13; for Star 14 they start with `tree_star_14_`:

```yaml
# The "#" keeps HA from reading a color such as 0050E6 as a number.
- action: text.set_value
  target: {entity_id: text.tree_star_colors}
  data: {value: "#E60000,#00AA14,#FFAA28"}
- action: light.turn_on
  target: {entity_id: light.tree_star_star}
  data:
    effect: "{{ state_attr('light.tree_star_star', 'effect_list') | select('match', 'Run') | list | random }}"
```

The pixel map, the wiring and what to do if your star has another layout: [docs/hardware.md](docs/hardware.md#star).
Examples of parts with links: [Parts for the star](docs/hardware.md#parts-for-the-star).

## iDeal Led strip

A 5 V addressable strip that was sold with a Bluetooth controller for the iDeal Led app. The ESP32 replaces the controller.
The strip can do everything that a garland can: "Demo", "Night light", the single notamesh effects, the palettes and the demo
modes. It also has its own effects:

| Effect | What you see |
| --- | --- |
| Effect 01 | random sparks over colored segments |
| Effect 02 | each color fills the strip from the end |
| Effect 03 | the colors fill the strip from the edges, then from the middle |
| Effect 04 | one dot of every color runs along the strip |
| Effect 05 | a bar as long as half of the strip |
| Effect 06 | dots run to the start and stack up |
| Effect 07, Effect 08 | segments with tails, soft segments |
| Effect 09, Effect 10 | a gradient, solid segments |
| Style 01 | a plain color |
| Style 02 to Style 08 | halves, stacking, segments, dots and a bar in the first color over the second |
| Style 09, Style 10 | breathing and flashes, the two colors take turns |
| Picture: stars, Picture: segments, Picture: breathing wave | calm patterns in your colors |
| Picture | your own color and motion for every LED |

"Effect" and "Style" are the 20 modes of the original controller. They were recreated from a recording of its data signal. Their
names are the same as in the `ideal_led` integration for Home Assistant. An automation that sets the effect by name needs only
the new entity ID. Two modes are faster than the original: "Effect 06" and "Style 03" stack 180 LEDs in 36 seconds at speed 50. The
original needs 18 minutes.

| Entity | Type | What it does |
| --- | --- | --- |
| Strip | light | on/off, brightness, effect |
| Colors | text | 1 to 7 colors, `RRGGBB` separated by commas. "Effect" takes all of them, "Style" the first two |
| Speed | number | 0-100, for the original effects |
| Reverse direction | switch | for the original effects |
| Highlight the cornice | switch | shows the [cornice](#zones-of-a-strip) as a zone of its own, on by default |
| Smooth transition | switch | all the effects and the colors fade into each other in 3 seconds, on by default. Between two garland effects the garland transition works |
| Power-on behavior | select | Restore previous (default), the options of the garland, or Turn on, with the last effect |

The action `set_picture` sets the picture. The strip keeps it after a power loss:

```yaml
action: esphome.christmas_lights_strip_set_picture
data:
  picture: "#FF0000*3, #FFFFFF:breathe, off*2, #00FF00:flash"
```

An entry is a color or `off`. After `:` comes the motion: `breathe` or `flash`. After `*` comes the number of LEDs in a row. The
rest of the strip stays dark.

In the device config, `segments` sets which pixels are lit.

### Zones of a strip

- **Cornice.** `cornice_first` and `cornice_last` set a part with its own pattern, for example above a window. `wall_first` and
  `wall_last` set the whole wall: on both sides of the cornice it breathes in one color. The original effects run on the rest of the
  strip, as if the zone were not there.
- **TV backlight.** Include `strip-tv.yaml` and set `tv_first`, `tv_last` and the power sensor of your TV plug. While the TV is on and
  the sun is down, this part shows a plain warm color. `christmas-lights-strip-double.yaml` is an example.

Count the LEDs from 1 at the first lit one. The night light, a plain color and the garland effects do not use the cornice and the
backlight.

### A strip made of two different ones

Some strips have red and blue in another order. If you solder a piece of such a strip to the end of yours, `swap_red_blue` fixes the
colors on that piece. Here the pixels 201-213 were added:

```yaml
light:
  - platform: notamesh
    id: strip_fixed
    internal: true
    restore_state: none
    source_id: strip
    swap_red_blue: { from: 200, to: 212 }  # counted from 0
  - id: !extend garland
    segments:
      - { id: strip_fixed, from: 0, to: 212 }
```

The wiring, the checks before the first start and what to do if the strip is white and ignores commands:
[docs/hardware.md](docs/hardware.md#strip).

## iDeal Led curtain

A window curtain of 20 strings with 20 LEDs each, sold with the same kind of Bluetooth controller. The ESP32 replaces the
controller, so nothing is uploaded over Bluetooth. An ESP32-S3 starts a new picture in 0.2 to 0.3 seconds, an ESP32-C3 in 0.2 to 4
seconds. Until then the previous effect goes on. The curtain can do everything that a garland can: the garland effects follow the
wire, string by string. It also has its own effects:

| Effect | What you see |
| --- | --- |
| Effect 01 | the whole curtain flashes, the colors take turns |
| Effect 02, Effect 03, Effect 05 | diagonals |
| Effect 04, Effect 07, Effect 08 | rows that go up or towards each other |
| Effect 06 | the curtain fills from the bottom |
| Effect 10, Effect 11 | rows or strings pile up |
| Effect 12 | strings that go to the left |
| Gallery | the pictures from your list, in turn |
| Night light | embers, breath, candle, fireflies, sunset: five warm pictures, 10 minutes each, with their own brightness |

"Effect" are the simple modes of the original controller, recreated from a recording of its data signal. The names are the same
as in the `ideal_led` integration.

An automation sets the list of the gallery. The curtain keeps it after a power loss:

```yaml
action: esphome.christmas_lights_curtain_play_gallery
data:
  items: "my:spiral.ice, my:snow, my:comets.ocean"
  interval: 60
```

`interval` is the time of one picture in seconds; 0 shows only the first one. If the curtain is dark or shows the night light, the
list waits for the effect "Gallery".

- **Patterns**, `my:<pattern>.<palette>`. 49 patterns: `spiral`, `rise`, `drops`, `twinkle`, `plasma`, `rings`, `diamonds`, `candy`,
  `comets`, `sparks`, `flames`, `sky`, `bursts`, `bars`, `zigzag`, `around`, `around_slant`, `around_cross`, `down`, `up`,
  `down_slant`, `up_slant`, `meet`, `colours`, `rain`, `rain_colour`, `meteors`, `meteors_cross`, `meteors_tail`, `meteors_storm`,
  `meteors_big`, `meteors_crumble`, `meteors_sky`, `vibes_strings`, `vibes_sound`, `vibes_ripples`, `vibes_bass`, `vibes_chladni`,
  `vibes_shake`, `vibes_resonance`. With white flashes: `around_flash`, `around_slant_flash`, `down_flash`, `up_flash`,
  `down_slant_flash`, `up_slant_flash`, `colours_flash`, `rain_flash`, `rain_colour_flash`.
- **Palettes**, 19: `ice`, `aurora`, `xmas`, `rainbow`, `fire`, `party`, `candy`, `ukraine`, `ocean`, `forest`, `sunset`, `neon`,
  `lavender`, `gold`, `ruby`, `emerald`, `flamingo`, `sweets`, `silver`.
- **Pictures** with their own colors, `my:<picture>`: `snow`, `aurora`, `garland`, `tree`, `fireworks`, `stars`, `spiral`,
  `snowfall`, `baubles`, `rise`, `twinkle`. Warm night ones: `embers`, `candle`, `breath`, `fireflies`, `sunset`, `warm_spiral`,
  `warm_wave`.

The built-in animations of the original controller and the pictures of its app are not here: they belong to the maker.

| Entity | Type | What it does |
| --- | --- | --- |
| Curtain | light | on/off, brightness, effect |
| Colors | text | 1 to 7 colors, `RRGGBB` separated by commas, for "Effect 01" to "Effect 12" |
| Speed | number | 0-100, for the original effects and the gallery. In the gallery 50 is the normal pace, 75 is twice as fast. Night pictures ignore it |
| Picture | text sensor | what the gallery shows now |
| Night light brightness | number | 3-30 %, default 15 |
| Smooth transition | switch | all the effects, pictures and colors fade into each other in 3 seconds, on by default. Between two garland effects the garland transition works |
| Board LED | switch | only on an ESP32-S3: the red LED of the board, off by default |
| Power-on behavior | select | Restore previous (default), the options of the garland, or Turn on, with the last effect |

The wiring, the first start and the measured power: [docs/hardware.md](docs/hardware.md#curtain).

## Host tests

The tests need GCC, CMake and Ninja (on Windows, for example, WinLibs MinGW-w64).

```bash
cmake -S tests/host -B .temp/build -G Ninja
cmake --build .temp/build
ctest --test-dir .temp/build --output-on-failure
```

The tests compare the frames of the port with a reference run of the original notamesh 4.3 code
(`tests/reference`), byte for byte. The effect list `garland-effects.yaml` and the palette list
`garland-palettes.yaml` are generated by `tests/host/dump_effects` from `components/notamesh`; the test
`yaml_effects_match` checks that they stay in sync. `star_tests` checks the star: the paths of the lights, the symmetry of
the rays and that no effect flashes. `strip_tests` compares the effects of the strip with frames from the recording of the
original controller, and `curtain_tests` does the same for the curtain. `gallery_tests` and `curtain_night_tests` check the
gallery and the night light of the curtain. `fade_tests` checks the smooth transition between effects. `new_year_tests` checks the
New Year show: the moment of midnight in different time zones, the countdown and the fireworks.

## Documents

- [Research of the original](docs/research/notamesh-research.md): effects, main loop, demo, versions 4 and 4.3,
  boards.
- [Hardware](docs/hardware.md): board, pins, wiring, 3.3 → 5 V signal, current calibration.
- [Vendored FastLED math](components/notamesh/FASTLED_VENDOR.md).
- [Reference run](tests/reference/README.md).
- [Changelog](CHANGELOG.md), including the deliberate deviations from notamesh 4.3.

## Credits

This project stands on the work of these authors. Thank you!

- **Andrew Tuline**: the original **notamesh** sketch and many of its effects
  ([atuline/FastLED-Demos](https://github.com/atuline/FastLED-Demos), GPL-3.0).
- **Mark Kriegsman**: ColorWavesWithPalettes and its gradient palette code
  ([gist](https://gist.github.com/kriegsman/8281905786e8b2632aeb)), and the confetti, juggle and noise routines
  that several effects are adapted from.
- **Dmitry Bikin**: **notamesh 4.x**, the rework that this port follows: demo modes, smooth transitions, palettes,
  candles, "running fire", the BLE version 4.3.
- **efimova1969**: the candles effect variant used in notamesh 4.3.
- **FastLED** by Daniel Garcia, Mark Kriegsman and contributors: the color and math library; version 3.2.1 is
  vendored in `components/notamesh/fl_*` ([FastLED/FastLED](https://github.com/FastLED/FastLED), MIT,
  `components/notamesh/LICENSE.FastLED`).
- **cpt-city** and its palette authors: the gradient palettes, converted with
  PaletteKnife.
- **ESPHome** and **Home Assistant**: the platform this runs on.

## License

Copyright (C) 2026 dmitrkov.

This project is free software under the GNU General Public License v3.0, see [LICENSE](LICENSE).

Why GPL-3.0: the effects come from Andrew Tuline's notamesh, published under GPL-3.0 in
[atuline/FastLED-Demos](https://github.com/atuline/FastLED-Demos). Dmitry Bikin's notamesh 4.x, which this port
follows, is derived from it; his articles do not state a license. This port is a derivative work of both and is
published under the same license, with attribution. If you are one of the authors and want something changed,
please open an issue.

The vendored FastLED files keep their MIT license (`components/notamesh/LICENSE.FastLED`). The verbatim copies
of notamesh 4.3 in `tests/reference/notamesh43` keep their original author headers.
