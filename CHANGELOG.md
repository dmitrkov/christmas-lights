# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow
[SemVer](https://semver.org/).

## [0.0.21] - 2027-01-02

Only the firmware of the strips changes.

### Added

- **Two strips as one light**: `christmas-lights-strip-double.yaml`, 2 x 10 m on one ESP32-S3-Zero. The effects run from one strip to the
  other.
- **The cornice is a zone of its own** in the original effects too: it has a pattern, the wall on both sides of it breathes in one color,
  and the effects run on the rest of the strip. Before, it was visible only in the three ready pictures. New values: `wall_first` and
  `wall_last`.
- The switch "Highlight the cornice", on by default.
- **A TV backlight**: `strip-tv.yaml`. While the TV is on and the sun is down, the LEDs above it show a plain warm color.
- `swap_red_blue` fixes the colors on a part of a strip that has red and blue in another order.
- `docs/hardware.md`: two strips as one, and the measured current of three strips.

### Fixed

- `docs/hardware.md` said that thin wires limit the current of the long strip. In fact the current model was too high, and the firmware
  dimmed white.

## [0.0.20] - 2027-01-02

There is no public 0.0.19. The garlands do not change: their `fw_version` stays 0.0.16.

### Added

- **Smooth transitions** on the stars, the strip and the curtain: the last frame fades into the new effect, picture or colors in 3
  seconds. This works between the original effects, the gallery, the night light and the garland effects. When you turn the light
  on, it comes on at once, as before.
- The switch for them, on by default: the new "Smooth transitions" on the stars, the existing "Smooth transition" on the strip and
  the curtain.
- **ESP32-S3 Super Mini for the curtain**: `christmas-lights-curtain-s3.yaml` and `s3-super-mini.yaml`. It draws heavy pictures 9 to
  16 times faster than a C3. The switch "Board LED" controls the red LED of the board, off by default.
- `docs/hardware.md`: the curtain on an ESP32-S3 and how to replace a C3.
- `fade_tests` in the host tests.

### Changed

- "Effect 06" and "Style 03" of the strip are 30 times faster: they stack 180 LEDs in 36 seconds at speed 50, not in 18 minutes. The
  other effects keep the pace of the original controller.
- The crossfade between the effects of a star takes 3 seconds instead of 2.

### Fixed

- The curtain: a heavy picture of the gallery stuttered at the start, because the board was still drawing it. Now it starts when the
  rest of its frames will be ready in time, and until then the previous effect goes on.

### Notes

- Tested on a curtain with an ESP32-S3, on a strip and on both stars.
- When you turn on the light with a heavy picture on an ESP32-C3, the first seconds can still stutter: there is no previous effect to
  show.

## [0.0.18] - 2027-01-01

There is no public 0.0.17. The curtain is new. The garlands and the stars do not change: their `fw_version` stays 0.0.16.

### Added

- **iDeal Led curtain**: `christmas-lights-curtain.yaml` and the shared package `curtain.yaml`. It replaces the Bluetooth
  controller of a curtain of 20 strings with 20 LEDs and can do everything that a garland can.
- The curtain: 11 simple effects of the original controller, "Effect 01" to "Effect 08" and "Effect 10" to "Effect 12". They match
  a recording of its data signal in the color of every pixel.
- The curtain: "Gallery" with 49 patterns in 19 palettes and 18 pictures. The action `play_gallery` sets the list, the sensor
  "Picture" tells what is on.
- The curtain: its own "Night light" of five warm pictures.
- The curtain: the New Year show, in step with the trees. Yellow fills the blue curtain from the bottom, the last ten seconds are
  large digits, then a minute of fireworks.
- `docs/hardware.md`: the wiring, the first start and the measured power of the curtain.
- `curtain_tests`, `gallery_tests` and `curtain_night_tests` in the host tests.

### Changed

- The part that the strips and the curtains share moved from `strip.yaml` to the new file `ideal-led.yaml`. If you have a strip,
  copy this file too. The strip works the same.

### Notes

- Tested on a curtain of 400 pixels: the colors, the return after a power loss and the power. The New Year show of the
  curtain and the strip with 0.0.18 are not tested on real ones yet.
- The board draws a picture once, little by little, and then plays it from memory. Most pictures are ready in 4 seconds, the
  slowest ones in 10. Until then they move slower.
- The gallery and the night light of the curtain are only in the firmware of a curtain.

## [0.0.16] - 2027-01-01

All the configs move to 0.0.16. The strip is new, the garlands and the stars get only fixes.

### Added

- **iDeal Led strip**: `christmas-lights-strip.yaml` and the shared package `strip.yaml`. It replaces the Bluetooth controller
  of the strip and can do everything that a garland can. Only the pixels that you choose are lit, the rest always stay dark.
- The strip: the 20 modes of the original controller, "Effect 01" to "Effect 10" and "Style 01" to "Style 10". They match a
  recording of its data signal frame by frame. "Effect 01" is random: there the places of the colors and the share of dark
  pixels match.
- The strip: "Picture" gives every LED its own color and motion from Home Assistant. "Picture: stars", "Picture: segments"
  and "Picture: breathing wave" are calm patterns in your colors, with a separate pattern for the part above a curtain.
- Entities of the strip: "Colors", "Speed", "Reverse direction". "Power-on behavior" gets the option "Turn on".
- `docs/hardware.md`: the wiring of the strip, and why a whole strip can be white and ignore commands.
- `strip_tests` in the host tests.

### Changed

- The light on a part of a string and the return of the last effect moved from `star.yaml` to the new file `strip-part.yaml`.
  Copy this file too.

### Fixed

- The stars: a plain color no longer changes to the last effect when you turn the star on or after a power loss.
- The garlands: the New Year show was dark if only "Night light" had been on since the reboot.

### Notes

- Tested on a strip of 186 pixels. The fixes for the garlands and the stars are not tested on real ones yet.
- The effects were recorded on 100 pixels. On 185 pixels only the segments of "Effect 10" and the bar of "Effect 05" were
  compared with photos. We assume that the segments with tails ("Effect 07", "Effect 08") do not get longer.
- There is no recording of the breathing and the flashes of "Picture", and of "Style 10" at a speed other than 50. They follow
  similar effects.
- On the ESP32-C3 do not use GPIO2-5 for the data: they are too weak for the AO3400A level shifter.

## [0.0.15] - 2026-12-31

Only the stars change. There is no public 0.0.14. The garland firmware is the same: `fw_version` stays 0.0.13.

### Added

- The stars: "Power-on behavior" (select), as on the garlands: "Restore previous", "Turn on" or "Stay off".

### Changed

- **After a power loss the star goes back to its previous state**, and a star that was off stays dark. Before, it always
  lit up. To get that back, choose "Turn on".

### Notes

- The state goes to flash once a minute. If you cut the power right after a change, the star can come back in the state
  before it.
- All three options were tested on Star 13 by cutting the power. Star 14 runs the same firmware, but its power was not cut.

## [0.0.13] - 2026-12-29

All the configs move to 0.0.13, the garlands too (from 0.0.5).

### Added

- **New Year show** on the garlands and the stars: a countdown from 23:59 on December 31, fireworks for a minute from
  00:00, then the previous effect. It runs on top of the current effect, at full brightness and within `max_current_ma`.
  Boards with the same time show it in step.
- `new-year.yaml`: a new shared package with the time (NTP) and the show. `garland.yaml` and `star.yaml` include it, so copy
  this file too.
- Entities: "New Year countdown" (switch), "New Year rehearsal" (button), "Time synced" (binary sensor).
- `new_year_tests` in the host tests.

### Notes

- **The switch "New Year countdown" is on by default.** Run a rehearsal first: the show ignores the brightness slider.
- The list of effects is the same, so the saved effect does not shift after the update.
- ESPHome leaves `CONFIG_LWIP_SNTP_MAX_SERVERS` at 1 on the ESP32, and then the second and the third `sntp` server do nothing.
  `new-year.yaml` sets it to 3.
- The show was rehearsed live on the 200 pixel garland with Star 13. The firmware also runs on the 150 pixel garland and Star
  14, but the show was not watched there yet. Time zones other than ours are covered only by the host tests.

## [0.0.12] - 2026-12-28

There were no public 0.0.10 and 0.0.11. The garland firmware is the same as in 0.0.5: `fw_version` stays 0.0.5.

### Added

- **Star 14**, a new version of the star tree topper and the one we recommend: `christmas-lights-star-14.yaml`. Its shell has
  places for the LEDs. The ring of pixels is on the rays, so "One stroke", "Outline", "Firework" and "Falling stars" take
  another path. Pixel map: `docs/star-14-pixels.svg`; the link to the shell is in `docs/hardware.md`.
- `star_ring` in `notamesh:`: `rays` for a ring on the rays; without it the ring is opposite the valleys.
- A new key in the secrets template: `api_encryption_key_star_14`.
- The schedule for Home Assistant: "After the night light", "Turn off" or "Normal mode". The night light can stay on until
  the morning, and then the garland goes back to its last festive effect.

### Changed

- The stars show several theme colors at the same time: in "Beam", "Burst", "Flower", "Heartbeat", "Firework" and "Falling
  stars" the tips, the ring and the center have different colors. Before, the whole star had one color and often did not
  match the lights below it.
- The star of 0.0.9 is now called **Star 13**; its config and its key keep their names. The common part of the stars is in
  `star.yaml`: copy this file too. `docs/star-pixels.svg` is now `docs/star-13-pixels.svg`.
- The current model of the stars is measured: 16.7 / 11.7 / 11.7 mA per channel. The limit is still 500 mA.

### Notes

- If the board cannot join Wi-Fi with a strong signal ("Auth Expired" in the log), try `output_power: 8.5dB`. One of the two
  star boards needed it.

## [0.0.9] - 2026-12-28

There was no public 0.0.8. The garland firmware is the same as in 0.0.5: `fw_version` stays 0.0.5.

### Added

- **Star tree topper**, a new device: `christmas-lights-star.yaml`. 12 pixels inside a plastic star, with 15 effects that
  follow its shape, "Demo" and "Night light". The colors come from a text entity, "Colors", so a Home Assistant
  automation can match the star to other lights. Pixel map: `docs/star-13-pixels.svg`.
- `notamesh_star`: the star effects of the component. The host tests check them (`star_tests`).
- A new key in the secrets template: `api_encryption_key_star`.

### Notes

- `resume_effect` does not work for a turn-on from Home Assistant: HA adds the color mode, so ESPHome does not see a plain
  turn-on. The star remembers its last effect itself, and also keeps it after a power loss.
- After a cold start the star lights up at once, and Home Assistant sees it 5–32 s later. After one start of five, HA could
  not send commands to the star for about 2 minutes; the cause is unknown.
- Not measured: the current of the star.

## [0.0.7] - 2026-12-24

The firmware is the same as in 0.0.5: `fw_version` stays 0.0.5.

### Added

- `home-assistant/garland-card.yaml`: a "Turn on / Turn off" chip, the first one in the row.

### Changed

- The card: "Settings" (palette, demo, night light) and "Schedule" are collapsed, a tap expands them. This needs one more
  card, [expander-card](https://github.com/MelleD/lovelace-expander-card).

### Notes

- Not checked: the look of the card on a phone and a clean installation by `home-assistant/README.md`.

## [0.0.6] - 2026-12-24

The firmware is the same as in 0.0.5: `fw_version` stays 0.0.5.

### Added

- `home-assistant/`: a "Winter night" dashboard card and a schedule package for Home Assistant (auto on, auto night
  light, off), with installation instructions.

### Notes

- Not checked: the look of the card on a phone and a clean installation by `home-assistant/README.md`.

## [0.0.5] - 2026-12-24

The firmware changes: `fw_version` is 0.0.5.

### Added

- Night light: the "Night light" light effect with five slow warm effects (embers, breath, warm waves, fireflies,
  sunset), without flashes, with a crossfade between them. New entities: "Night light brightness" (1–30 %, default 5)
  and five switches that select the effects. "Power-on behavior" has a new option, "Start night light"; the default
  is still "Start demo".

### Fixed

- The demo froze if the garland had not shown it for more than 24.8 days (light off). It recovered only later or
  after a reboot.

### Notes

- "Night light" is second in the effect list, so the stored effect numbers shift. With "Restore previous", the first
  boot after the update can start the neighboring effect once.
- Tested on two garlands (5 V and 12 V). All five effects were checked by eye at 5 % on the 5 V one. Not checked on
  hardware: 1 % and 30 %, the look of the switch between "Demo" and "Night light", and "Start night light" after a
  power loss.

## [0.0.4] - 2026-12-21

The firmware is the same as in 0.0.2: `fw_version` stays 0.0.2.

### Changed

- `docs/hardware.md`: a link to the DD4012SA buck module that powers the board, in the parts list and in the power
  section.

## [0.0.3] - 2026-12-21

First public release. The firmware is the same as in 0.0.2: `fw_version` stays 0.0.2.

### Fixed

- `secrets.yaml.example`: a missing space after a colon broke the YAML, so `esphome config` failed with the
  template.

### Changed

- Documentation and comments: credits and source mentions link only to GitHub; the author's contacts and links to
  third-party sites are removed from the header comments of the verbatim notamesh 4.3 copies.

## [0.0.2] - 2026-12-20

First release.

### Added

- Port of the notamesh 4.3 effects in `components/notamesh`: 42 effects, running fire (30 distinct), 25 palettes
  (the original flag palette is replaced with the flag of Ukraine), glitter, background and candle overlays, effect
  names for HA.
- The `Engine`: demo modes 1–4, smooth transition with sparks, palette auto-cycling or a fixed palette, direction
  change, black start, garland length changed live. The frames match the 4.3 reference in the demo scenarios
  (100/150/200/300 pixels), except deviation D5.
- The ESPHome `notamesh` component (the "Demo" light effect and 72 single effects), the shared package
  `garland.yaml`, configs for an ESP32-C3 Super Mini with `i2s_clockless_led_strip`, a current limit and
  `gamma_correct: 1.0`.
- HA entities: demo mode, "My effects", running fire in demo, timings (demo, transition, direction, palette), smooth
  transition, transition effect, palette (Auto + 25), glitter, background, candles, number of LEDs, power-on
  behavior; sensors for the current effect, palette and firmware version. One script, `apply_settings`, applies the
  settings (also after the restore at boot) and logs one "Settings: …" line.
- Configs: `christmas-lights.yaml` (12 V, 200), `christmas-lights-200.yaml` (12 V, 200, measured current model),
  `christmas-lights-tree-150.yaml` (5 V, 150, measured current model), `christmas-lights-bench.yaml` (bench).
- Vendored FastLED 3.2.1 math in `components/notamesh/fl_*` and host tests (`tests/host`, CMake + CTest).
- Reference run of notamesh 4.3 on the PC (`tests/reference`): verbatim effects, an adapted `_main.ino`, frame
  comparison byte for byte.
- `docs/hardware.md`: wiring, level shifter on an AO3400A (`docs/level-shifter.svg`), current calibration of two
  garlands.

### Tested on hardware

- 10 minutes of demo without errors or reboots; RGB colors; restore after a power loss in all three power-on modes;
  control from HA, including brightness.

### Deliberate deviations from notamesh 4.3

Numbered as during development. D1 (a palette auto-cycling fix) was dropped: notamesh 4.3 already fixes it.

- **D2**: a `loop()` iteration every 10 ms (`delay(10)` of 4.3; the time of `show()` is not modeled): glitter,
  background and candles fire at this rate.
- **D3**: buffer limits: the number of pixels from HA is limited to 10…300, the tail past the limit is black.
- **D4**: the `my_Flag` palette is replaced with the flag of Ukraine; the bottom of the flag
  (yellow) is at the controller end.
- **D5**: an effect selected in the middle of a smooth transition is initialized (in the original it kept the
  parameters of the previous one).
- **D6**: a new transition in the middle of the previous one completes it first: if the demo time is shorter than
  the transition, the effects still change (in the original part of the garland showed the first effect forever).
- **D7**: the sequential demo goes to 0 right after the last effect (41 or 121). In the original there was an extra
  number between them, and with running fire off it showed effect 42.
- Black start only with smooth transition on (without it the original would leave the garland black). A fixed
  palette from HA applies from the first frame. Selecting "Demo" again shows the current effect for the full time,
  also after a long off period. The `millis()` wraparound after 49.7 days does not stop the animation.

### Known limitations

- `christmas-lights-tree-150.yaml`: the current ceiling is 1200 mA for now, until the overheating snubber resistor
  in its modified PSU is replaced (`docs/hardware.md`).
- `christmas-lights.yaml`: the 12 V current model is too low; calibrate it before the first flash.
- Without Wi-Fi the board reboots every 15 minutes (the ESPHome default `wifi.reboot_timeout`).
- Some C3 Super Mini boards have poor Wi-Fi (`output_power: 8.5dB` is the first thing to try).
- `secrets.yaml.example` contains fake `example-…` placeholders: none of them must stay in the real secrets file.
