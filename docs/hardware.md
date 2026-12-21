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

## Pins

| GPIO | Use | Note |
| --- | --- | --- |
| **10** | garland data (`led_pin`) | free, not a strapping pin |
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

## Wi-Fi

Some batches of the C3 Super Mini have poor Wi-Fi: the antenna is too close to the crystal. If the link is unstable
at the installation site, first try `wifi: output_power: 8.5dB` in the device config. This is community experience,
not ESPHome documentation; check it on site.
