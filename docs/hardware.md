# Garland hardware

The board is an **ESP32-C3 Super Mini** (TENSTAR ROBOT): USB-C, BOOT and RST buttons, GPIO 0–10, 20, 21, 5V, GND
and 3.3V on the headers. The strip is driven by the ESPHome `i2s_clockless_led_strip` driver (I2S + DMA, 800 kbit/s,
the same as FastLED `WS2811` in the original).

## Parts list

| Part | Used for | Where |
| --- | --- | --- |
| ESP32-C3 Super Mini (TENSTAR / TZT, listed as "TZT ESP32-C3 Pro Mini Board") | controller | [AliExpress](https://www.aliexpress.com/item/1005008175415540.html) |
| WS2811 12 mm pixel string, **5 V**, 50 pcs per string, IP68 | tree and bench garland (150 pixels) | [AliExpress](https://www.aliexpress.com/item/1005004706333358.html) |
| WS2811 12 mm bullet pixel string, **12 V**, 100 pcs, xConnect 3-pin | "Garland 200" | [AliExpress](https://www.aliexpress.com/item/1005009115560418.html) |
| WS2811 12 mm bullet pixel nodes, **12 V**, 50 pcs per set, xConnect pigtail | 12 V garland | [AliExpress](https://www.aliexpress.com/item/32968306780.html) |
| AO3400A N-channel MOSFET, SOT-23 (marking "A09T") | 3.3 V → 5 V level shifter | any |
| Resistor 470 Ohm (330 Ohm if the rising edge is too slow) | level shifter pull-up to 5 V | any |
| DD4012SA buck converter module, 5 V output (input 6.5–40 V for 5 V out, ~1 A) | 5 V for the board and the pull-up | [AliExpress](https://www.aliexpress.com/item/1005005978269296.html) |
| PSU 12 V / 3 A, or 5 V / 3 A (raised to 6.76 V, see below) | garland power | any |

The level shifter schematic is [level-shifter.svg](level-shifter.svg). The listings were checked on 2026-12-21;
sellers change their pages, so compare the voltage and the chip (WS2811) before you buy.

### Parts for the star

Except for the shell of Star 14, these are examples of what fits, not the exact parts of the tested stars. The listings
were checked on 2026-12-28. You need one shell and about 1.5 m of a string: 14 pixels with a spacing of 10 cm.

| Part | Note | Where |
| --- | --- | --- |
| Addressable string WS2812B, **5 V**, flat 3-wire cable, 10 LEDs per meter, from 5 m | the "Only … String" options have no controller, and you do not need one | [AliExpress](https://www.aliexpress.com/item/1005007775716031.html) |
| Addressable string WS2812 / WS2811, **5 V**, 3-wire cable, spacing 10 cm, from 5 m | no controller needed | [AliExpress](https://www.aliexpress.com/item/1005009186124257.html) |
| "Dream color" fairy lights, USB **5 V**, Bluetooth controller, from 5 m | cut off the controller; the listing does not name the chip, so check it first | [AliExpress](https://www.aliexpress.com/item/1005012636721413.html) |
| **Star tree topper, 18 or 22 cm, RGB with a remote control** | **the shell of Star 14, recommended**: it has places for the LEDs | [AliExpress](https://www.aliexpress.com/item/1005013745048094.html) |
| Five-pointed star tree topper, **220 V plug** | **the shell only**, see the warning | [AliExpress](https://www.aliexpress.com/item/1005003015655657.html) |

**Warning: the last star runs from mains voltage.** Unplug it and remove all its original LEDs, the cable and the plug
before you put the 5 V string inside. Never connect any part of the original wiring to the ESP32 or to the string.

## Pins

| GPIO | Use | Note |
| --- | --- | --- |
| **10** | garland data (`led_pin`) | free, not a strapping pin |
| 2–5 | do not use for data | after a boot they are half as strong as GPIO10, too weak for the AO3400A level shifter (`gpio_ll.h` of ESP-IDF) |
| 2, 8, 9 | strapping pins, do not use | ESP32-C3 Datasheet, section Strapping Pins |
| 8 | Super Mini on-board LED | board pinout |
| 9 | BOOT button | board pinout |
| 20, 21 | UART0 (RX, TX) | do not use for data |

- ESP32-C3 Datasheet: <https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf>.
- Super Mini pinout: the silkscreen on the back of the board. The LED on GPIO8 and BOOT on GPIO9 come from the
  seller's description; check them on your board (`esphome logs` + press BOOT).

## Wiring

```text
Garland PSU (+) ──────────────────────────────┬──────────── garland +
                                               │
                              buck converter   │ (12 V only;
                              12 → 5 V ────────┘  a 5 V bench is wired directly)
                                   │ 5 V
                              Super Mini 5V
PSU (−) ── Super Mini GND ── garland GND (a common ground is required)

GPIO10 ── 330 Ohm ── DIN of the first pixel   (short wire, up to ~0.5 m)
```

### Signal 3.3 V → 5 V

WS2811/WS2812 read a "1" from ≈0.7 × the chip VDD. At 5 V this is ≈3.5 V, so the ESP32 output (3.3 V) is at the
limit.

1. **First try without a level shifter:** GPIO10 → 330 Ohm → DIN, short wire. If 10 minutes of the demo run without
   glitches (flicker, "garbage", wrong colors), keep it this way.
2. **If there are glitches, use an SN74AHCT1G125** (`SN74AHCT1G125DBVR`, SOT-23-5). An AHCT input reads a "1" from
   2 V at a 5 V supply.

   | Pin | Connect to |
   | --- | --- |
   | 1 OE | GND (buffer always enabled) |
   | 2 A | GPIO10 |
   | 3 GND | GND |
   | 4 Y | 330 Ohm → DIN |
   | 5 VCC | 5 V, 100 nF capacitor to GND close to the pin |

   TI datasheet: <https://www.ti.com/lit/ds/symlink/sn74ahct1g125.pdf>. Check the DBV pinout before you solder.

A single-transistor circuit was rejected: it inverts the signal, and ESPHome supports inversion on the C3 only in
RMT without DMA, not in I2S. Also, the storage time of a BC547/2N3904 eats the shortest 320 ns pulse.

### Garland on a raised voltage (bench: 6.76 V)

The 5 V garland on the bench runs from 6.76 V to make up for the voltage drop at the last pixels. The original
worked like this with an Arduino Nano: its VIN has a regulator, and its logic is 5 V.

- **Do not power the C3 Super Mini board from 6.76 V directly.** The 5V pin goes to the board's 3.3 V regulator
  (SOT-23-5 next to the ESP32-C3). On the tested board it is marked **S2LC**; the part is not identified (SMD code
  books and SOT-23-5 regulator datasheets do not list this code), so its input voltage limit is unknown. Ways to
  power the board from the same PSU:
  1. a separate 5 V: 7805 / AMS1117-5.0 or a buck converter (most reliable);
  2. two diodes in series (1N4007 / 1N5819) in the 6.76 V → 5V line: ≈5.2–5.5 V (the voltage depends on the
     current);
  3. USB from a charger, for bench tests.

  The board ground is common with the garland PSU minus.

  **Used on the bench: a DD4012SA module** ([AliExpress](https://www.aliexpress.com/item/1005005978269296.html)), 5V
  jumper. According to seller descriptions (no official MICRONE datasheet was found), the 5 V version takes
  6.5–40 V in and about 1 A. Wiring: Vi to PSU plus, Gnd to PSU minus
  and board GND, Vo to the board 5V pin. The margin above the minimum is only 0.26 V, so take the input directly from
  the PSU terminals, not from the far end of the garland. The same module can power an SN74AHCT1G125 and the first
  pixel at 5 V. If the input drops below 6.5 V, the output drops a little, but the C3 board regulator still gives
  3.3 V from 4.5–4.8 V.
- **Signal.** The first pixel reads a "1" from ≈0.7 × VDD, and at 6.76 V that is ≈4.7 V.
  - **Tested:** an oscilloscope on GPIO10 shows 800 kHz and a 3.3 V swing, so the firmware works. At 6.76 V the
    garland does not light at all; at 5 V it lights but is unstable (threshold ≈3.5 V, right next to 3.3 V).
  - **Fix: an SN74AHCT1G125 at 5 V** (from the DD4012SA): a 5 V output, as on the Arduino Nano. The Nano drove this
    garland at 6.76 V without problems, so the first pixel does not need a separate 5 V supply.
  - Temporary workaround without a chip: a PSU at 4.6–4.7 V (threshold ≈3.2 V), or a 1N4148 / 1N4007 diode in the
    plus of the first pixel only (≈4.3 V, threshold ≈3 V). The first pixel passes on an already regenerated signal.
  - **Without a chip, on a MOSFET** (used on the bench): [schematic](level-shifter.svg). An AO3400A ("A09T") in
    common-gate mode: G to 3.3 V, S to GPIO10, D to DIN and through 470 Ohm to 5 V. The signal is not inverted, the
    firmware needs no change; remove the 330 Ohm resistor from the data line. Works for 5 V, 6.76 V and 12 V WS2811
    garlands (for 12 V, pull up to 5 V only).

## Power and current

| Config | Garland | PSU | `max_current_ma` | Current model (mA per channel R/G/B, idle) |
| --- | --- | --- | --- | --- |
| `christmas-lights-tree-150.yaml` | tree: 5 V "balls", 150, RGB | 6.76 V / 3 A | 1200 (temporary) | 6.5 / 8.6 / 7.0, 1 (measured) |
| `christmas-lights-200.yaml` | "Garland 200": 12 V, 200, RGB | 12 V / 3 A | 3000 | 10.3 / 10.2 / 10.2, 1.2 (measured) |
| `christmas-lights-star-14.yaml` | Star 14: a piece of a 5 V string, 14, RGB | 5 V / 2.4 A | 500 | 16.7 / 11.7 / 11.7, 1 (measured) |
| `christmas-lights-star.yaml` | Star 13: a piece of a 5 V string, 13, RGB | 5 V / 3 A | 500 | 16.7 / 11.7 / 11.7, 1 (measured on Star 14) |
| `christmas-lights-strip.yaml` | iDeal Led strip: 5 V, 186, 180 lit, RGB | 5 V / 2.1 A | 1800 | 16.7 / 11.7 / 11.7, 1 (measured on Star 14) |
| `christmas-lights-strip-double.yaml` | two iDeal Led strips: 5 V, 100 + 100, 186 lit, RGB | 5 V / 2.4 A | 920 + 1080 | 12 / 9.5 / 9.5, 0.5 (measured) |
| `christmas-lights-bench.yaml` | 5 V "balls", 150, RGB | 6.76 V / 3 A | 3000 | 16 / 11 / 15, 1 |
| `christmas-lights.yaml` | 12 V WS2811, 200 | 12 V / 3 A | 3000 | 6.67 / 4.58 / 6.25, 0.42 (not measured) |

The base model is FastLED 3.2.1 (`power_mgt.cpp`). For 12 V it is scaled: the power is divided by 12 V. Real pixels
draw a different current: measure your garland and replace the values in `substitutions`.

**Calibrate a new garland at 30 % brightness.** The FastLED model scaled to 12 V was 1.5–2.2 times too low for real
12 V pixels. Do not turn on full white or the demo at 100 % before you measure.

### Calibration of the tree garland

Measured with a DC clamp meter on the garland plus wire, PSU 6.76 V, 150 pixels, effect None, 100 %. No single
color reaches the 3000 mA ceiling, so the limiter does not distort the measurement.

| State | Current | mA per pixel |
| --- | --- | --- |
| All off | 0.15 A | 1.0 (idle) |
| Red only | 1.12 A | (1.12 − 0.15) / 150 = 6.5 |
| Green only | 1.44 A | 8.6 |
| Blue only | 1.20 A | 7.0 |
| White, dimmed to 43 % by the WS2812B model | 1.22 A | the sum of channels would give 1.57 A |
| White after calibration (limiter ≈ 81 %) | 1.83 A at 6.75 V | the model allows up to 2.85 A, a safe margin |

The WS2812B model (16 / 11 / 15) is 1.3–2.5 times too high for this garland. The channels together draw less than
the sum of the single channels, probably because of a larger voltage drop along the garland. The model adds the
channels, so for mixed colors it overestimates the current, which is the safe side. Full white without a limit is
≈3.5 A by the model, more than the 3 A PSU, so the limiter is needed. An estimate from a mains wattmeter
(9.25 W → "≈1.1 A") was wrong: measure only in the DC circuit.

### A PSU raised from 5 V to 6.76 V

**Warning: this is work inside a mains-powered PSU. Mains voltage can kill, and the primary side stays charged
after you unplug it. Do not repeat this unless you know how to work safely.**

A factory 5 V / 3 A PSU; the output was raised by replacing a resistor in the feedback loop. The higher reflected
voltage overloads the primary-side RCD snubber: the 75 kOhm resistor (carbon, ~0.5 W) measured with a thermal
camera is 74 °C with no load, 120–130 °C in the demo, and ~170 °C on white at 1.83 A. The output capacitors are
rated 10 V and are fine. The current ceiling is 1200 mA for now; the fix is a 75–82 kOhm 2 W metal oxide resistor
mounted above the board, then 3000 mA again. Do not close such a PSU in a case and do not put it under the tree
before the resistor is replaced.

Interim step: an aluminum heatsink glued onto the resistor gives 93–95 °C at the 1200 mA ceiling (it was
120–135 °C). The heatsink is on the primary side: it must not touch other parts, and the clearance to the secondary
side (output wires, the C3 board) must be at least 5–6 mm.

### Calibration of "Garland 200"

Measured with a DC clamp meter on the garland plus wire, PSU 12 V, 200 pixels, effect None. The measurement was at
**30 %** brightness: before calibration the model was too low, and a full color could exceed the 3 A PSU.

| State (30 %) | Current | mA per pixel at 100 % |
| --- | --- | --- |
| All off | 0.24 A | 1.2 (idle) |
| Red | 0.86 A | (0.86 − 0.24) / 0.30 / 200 = 10.3 |
| Green | 0.85 A | 10.2 |
| Blue | 0.85 A | 10.2 |
| White | 1.44 A | the sum of channels would give 2.08 A |

The model scaled from 5 V (6.67 / 4.58 / 6.25) was 1.5–2.2 times too low: full white would have drawn ~5–6 A. Again
the channels together draw less than their sum, so a model from single-color measurements overestimates mixed
colors.

## Star

A clear plastic tree topper with a piece of a 5 V addressable string (RGB, one data line) inside. The board, the pins and
the level shifter are the same as for the garlands. For examples of a string and a shell, see
[Parts for the star](#parts-for-the-star).

There are two versions, and the number is the length of the string in pixels. **For a new star take Star 14:** its shell has
places for the LEDs. The shell of Star 13 has none, so the LEDs had to be held by hot glue.

### Star 14 (recommended)

![Star 14: pixel numbers](star-14-pixels.svg)

- **Shell.** A [star tree topper with RGB light and a remote control, 18 or 22 cm](https://www.aliexpress.com/item/1005013745048094.html).
  Remove its LEDs, board and remote control: only the shell is used.
- **Layout.** Five pixels in the tips (8, 4, 6, 10, 2), one in the center (1), five in a ring on the rays (11, 9, 3, 7, 5)
  and one in the holder (12). Pixels 13 and 14 are in the tail and stay dark.
- **How to lay the string.** Put pixel 1 in the center and follow the numbers; pixel 12 goes into the holder. The end with
  pixel 14 goes to the ESP. Then turn on "Pixel order check": it goes 1 → 11 → 9 → 3 → 7 → 5 → 12 → 8 → 4 → 6 → 10 → 2.
- **Config.** `christmas-lights-star-14.yaml`: `star_ring: rays`, index = 14 − number in the drawing.

### Star 13

![Star 13: pixel numbers](star-13-pixels.svg)

- **Shell.** The star of a curtain light that used to have plain white LEDs.
- **Layout.** Five pixels in the tips (3, 5, 8, 7, 2), one in the center (1), five in an even ring opposite the valleys
  (4, 11, 9, 6, 10) and one next to the holder (12). Pixel 13 is in the tail and stays dark.
- **Config.** `christmas-lights-star.yaml`: index = 13 − number in the drawing. "Pixel order check" goes 1 → 4 → 11 → 9 → 6 →
  10 → 12 → 3 → 5 → 8 → 7 → 2.

### Wiring of the star

- **Order.** The dashed line in the drawings is the order along the string, not the shape of the wire. The data comes from
  the ESP, so the firmware sees the last pixel first.
- **Direction.** Connect the ESP to the end of the piece that was closer to the original controller (the data input).
  From the other end the star does not light, and no setting can fix that.

```text
PSU 5 V (+) ──┬── Super Mini 5V
              └── string +
PSU (−) ── Super Mini GND ── string GND

GPIO10 ── AO3400A level shifter (level-shifter.svg, pull-up to 5 V) ── DIN of the last pixel (14 or 13)
```

- The board takes 5 V directly here, so no buck converter is needed.
- **Do not power the board from an output that was made for a few LEDs.** The accessory output of a curtain light gave
  about 5 V without a load, but it sagged under the board, and the star did not start.
- Do not connect the PSU and the USB port of a computer at the same time: remove the 5 V before you flash over USB.

**Your star has another layout?** Turn on the effect "Pixel order check": one point moves once a second, first the center,
then the ring clockwise, the holder and the tips clockwise from the top. If yours goes differently, change `segments` in
the config. Take `star_ring: rays` if the ring is on the rays, and leave it out if the ring is opposite the valleys. The
effects need 12 points in this logical order.

**Current of Star 14**, measured at 5 V together with the board, 100 % brightness, 12 pixels lit:

| Mode | Current | mA per pixel |
| --- | --- | --- |
| Off, the board works | 0.03–0.09 A | |
| Red | 0.23–0.29 A | (0.23 − 0.03) / 12 = 16.7 |
| Green | 0.17 A | 11.7 |
| Blue | 0.17 A | 11.7 |
| White | 0.49 A | |

The swing of 0.06 A comes from the Wi-Fi of the board, so the model uses the lower values. Star 13 has the same string and
uses the same model.

**Checked on both stars:** pixel order, colors (`channel_colors: RGB`), the dark tail, colors and effects from Home
Assistant.

## Strip

An iDeal Led strip: 5 V, 20 m, RGB, three wires (+, data, −). The ESP32 replaces its Bluetooth controller. The tested strip has
186 pixels. The first five go down the wall to the controller and the last one is not needed, so these six stay dark.

```text
PSU 5 V (+) ──┬── strip +, at the start
              └── Super Mini 5V (a wire of its own)
PSU (−) ──┬── strip −, at the start
          └── Super Mini GND

GPIO10 ── AO3400A level shifter (level-shifter.svg, pull-up to 5 V) ── strip DATA (at the start only)
```

- **Check the voltage of your PSU first.** This wiring is only for a 5 V strip.
- **Check the wires with a multimeter.** On our strips the wire with dots is +, the middle one is the data and the third one
  is −.
- **Do not power the strip through the board.** Both of them get their own wires from the PSU.
- Connect the ground first. Do not send data to a strip without power: this can burn the input of the first pixel.
- Solder only without power.

### First start of the strip

1. Flash the board over USB **without** the strip and the 5 V PSU.
2. Set the effect None and the brightness to 10 %, turn the light off and wait a minute. Without this step the first start is
   "Demo" at 100 %.
3. Unplug the USB cable, then connect the strip and the PSU. After this flash only over Wi-Fi.
4. Turn on red, green and blue at 10 %. Make sure that the colors are correct and that the right pixels are dark. If they are
   not, change `segments` and set `max_leds` and `default_num_leds` to the number of lit pixels.
5. Turn on white at 30 %, then at your usual brightness. Compare the start and the end of the strip.
6. Measure the current, and set `max_current_ma` below what your PSU can give.

### Yellow white at the end of the strip

This is a voltage drop, not a defect. The tested strips get power only at the start, as they did from the original controller. At 10 %
white is the same along the whole strip. Find the brightness at which the far end starts to turn yellow, and set `max_current_ma`
so that white stops below it. To get a brighter even white, connect 5 V and GND of the same PSU to the end of the strip too. Do not
connect the data wire there. Then measure the current again.

**Measure every strip, do not copy the model.** These strips look the same, but they take a very different current:

| Strip | One channel at 30 % | mA per channel at 100 % | White |
| --- | --- | --- | --- |
| 20 m, 180 lit, power through a connector | 0.32-0.33 A | about 4.3 | yellow at the end at 0.44 A |
| 20 m, 213 lit, power soldered to the strip | 0.33 A | about 3.5 | even at 40 %, 0.60 A; yellow at 50 %, 0.66 A |
| two strips of 10 m, 185 lit | 0.60-0.75 A | 9 to 12 | even at 33 %, 1.1 A |

The current is for the whole device, with the board. Off, each of them takes about 0.1 A.

Measure red, green and blue at 30 % first. Turn on full white only after you have put the result into the config: with a model that is
too low, `max_current_ma` does not protect the PSU.

### Two strips as one

`christmas-lights-strip-double.yaml` drives two strips of 10 m from one board. The effects go along the first strip and come back along
the second one. It needs an ESP32-S3: a C3 can drive only one strip this way. We used an ESP32-S3-Zero.

```text
PSU 5 V (+) ──┬── + of both strips
              ├── 470 Ohm ── DATA 1,  470 Ohm ── DATA 2
              └── board 5V
PSU (−) ──┬── − of both strips
          └── board GND

3V3 ── G of both AO3400A
GPIO13 ── S of the first AO3400A, D ── DATA 1
GPIO8  ── S of the second AO3400A, D ── DATA 2
```

Each strip needs a level shifter of its own. The data goes into the end where the original controller was, on both strips. Each strip
also has its own current limit: split the current of the PSU between them by the number of lit pixels. Other than that, follow
[First start of the strip](#first-start-of-the-strip).

### The strip does not work

| What you see | Cause and fix |
| --- | --- |
| the strip is dark | check the data wire, the common ground and the direction: the data goes into the end where the original controller was |
| the whole strip is white and ignores commands | the data is distorted, see below |
| about 1 V pulses on the data wire, but about 5 V without the strip | the input of the first pixel has burned out: cut this pixel off and connect the data to the next one |
| flicker or wrong colors | check the level shifter and its pull-up to 5 V, make the data wire shorter |
| the board drops off the network | see [Wi-Fi](#wi-fi) |

We had a white strip that ignored commands, and there were three causes at once:

- **The strip got its power through the board.** White at 100 % pulled 5 V down to 4.3 V and 3.3 V down to 2.7 V. The ESP32-C3
  needs at least 3.0 V.
- **The data went through GPIO4.** On the ESP32-C3, GPIO2–5, 18 and 19 start with half of the drive strength of the other pins,
  and the 470 Ohm pull-up needs more than 10 mA. The falling edge took about 0.4 µs, so the pixels read a "0" as a "1". Use
  GPIO10.
- **The input of the first pixel had burned out.** It pulled the data wire down, and the signal did not go further.

After these fixes the same level shifter as on the garlands and the stars drives the whole strip.

## Curtain

An iDeal Led curtain: 5 V, RGB, 400 pixels, 20 strings of 20, three wires (+, data, −). The first string is on the left. The data
goes from top to bottom in every string, there is no zigzag. The ESP32 replaces the Bluetooth controller. The wiring and its rules
are the same as for the [strip](#strip):

```text
PSU 5 V (+) ──┬── curtain +
              └── Super Mini 5V (a wire of its own)
PSU (−) ──┬── curtain −
          └── Super Mini GND

GPIO10 ── AO3400A level shifter (level-shifter.svg, pull-up to 5 V) ── curtain DATA
```

- **Check the voltage and the polarity first.** This wiring is only for a 5 V curtain.
- Solder only without power, connect the ground first. Do not send data to a curtain without power: this can burn the input of
  the first pixel.
- A relay or a smart plug must cut the power of the board and of the curtain together, for the same reason.

First start:

1. Flash the board over USB **without** the curtain and the 5 V PSU. Set the effect None and the brightness to 10 %, turn the light
   off and wait a minute.
2. Unplug the USB cable, then connect the curtain and the PSU. After this flash only over Wi-Fi.
3. Turn on red, green and blue at 10 %. If the colors are wrong, change `channel_colors`.
4. Turn on "Effect 11": a dot runs from left to right and the strings pile up on the right. If it looks different, the layout of
   your curtain is different too.

Measured power from the wall, with the PSU and the board, effect None:

| Brightness | Red | Green | Blue | White |
| --- | --- | --- | --- | --- |
| 10 % | 5.4 W | 5.3 W | 5.4 W | 11.4 W |
| 30 % | 11.2 W | 11.1 W | 11.1 W | 15.3 W |

If the PSU has an efficiency of 85 %, one channel takes about 12.5 mA. White at 30 % would take about 4.6 A, but
`max_current_ma` holds it at about 2.3 A of the 3 A that the PSU gives. A dark curtain takes 140–150 mA.

### Curtain on an ESP32-S3

The C3 has no FPU, so it draws the heavy pictures of the gallery slowly. The S3 is 9 to 16 times faster. We measured both boards with
the same code at speed 85:

| | ESP32-C3 | ESP32-S3 |
| --- | --- | --- |
| Time until `my:fireworks` is on | 2.5 s | 0.3 s |
| Time until `my:vibes_strings.neon` is on | 3.9 s | 0.2 s |
| Time to draw the slowest picture | 10.4 s | 0.8 s |

An ESP32-C5 or C6 does not help: they have no FPU either. The tested board is an **ESP32-S3 Super Mini** with 4 MB flash and 2 MB
PSRAM. The config is `christmas-lights-curtain-s3.yaml`. The wiring is the same, but the data goes from **GPIO13**: it is next to 5V,
GND and 3V3.

```text
PSU 5 V (+) ──┬── curtain +
              └── 5V (a wire of its own)
PSU (−) ──┬── curtain −
          └── GND

3V3 ── gate of the level shifter
13  ── AO3400A level shifter (level-shifter.svg, pull-up to 5 V) ── curtain DATA
```

- Do not use GPIO17 and GPIO18 for the data: after a boot they are half as strong, like GPIO2–5 on the C3. GPIO0, 3, 45 and 46 decide
  how the chip boots.
- The pads B+ and B− are for a battery. Do not connect the PSU to them.
- The red LED next to the USB connector is the switch "Board LED", off by default. The blue one shows the battery charging. Without a
  battery it blinks, and the firmware cannot turn it off: cover it with tape.

To replace a C3 that already works:

1. Turn off the PSU and wait until the curtain is dark. Keep the C3 as it is: it is your way back.
2. Flash the S3 over USB without the curtain, as in "First start" above. The old board must be without power: both have the same name.
3. Unplug the USB cable. Connect GND first, then 5V and 3V3, and 13 last. Turn on the PSU.
4. Home Assistant finds a new device with the old name. Choose **Migrate**: the entities keep their names and history. "Overwrite"
   erases them.
5. Set the speed, the colors and the other settings again: the C3 kept them in its own memory.

After an update over Wi-Fi keep the power on for at least a minute. Before that the board does not trust the new firmware: if it loses
power, it goes back to the previous one without a message.

## Wi-Fi

Some batches of the C3 Super Mini have poor Wi-Fi: the antenna is too close to the crystal. If the link is unstable
at the installation site, first try `wifi: output_power: 8.5dB` in the device config. This is community experience,
not ESPHome documentation, but it fixed one of our two star boards and the strip board: at full power they never joined the
network, with `Auth Expired` in the log and a strong signal (−48 dB and −55 dB).
