# The garland in Home Assistant

A dashboard card and a schedule for a garland with the firmware from this repository (0.0.5 or later: they need
"Night light"). The firmware works without them: these files only add convenient control and automation.

| File | What it is |
| --- | --- |
| `garland-card.yaml` | "Winter night" card: a garland with falling snow, modes, palette, night light, schedule |
| `garland_schedule.yaml` | HA package: auto on, auto night light, off |

## Requirements

- Home Assistant; tested with 2026.12.
- The garland added to HA through the ESPHome integration.
- For the card: [Mushroom](https://github.com/piitaya/lovelace-mushroom) (tested with 5.5.0),
  [card-mod](https://github.com/thomasloven/lovelace-card-mod) (tested with 4.2.1) and
  [expander-card](https://github.com/MelleD/lovelace-expander-card) (tested with 7.5.0).

## Installation

### 1. Find the entity prefix

The files use `garland_200` as an example, that is, the device "Garland 200". Open your device in HA and look at the ID
of the light: in `light.living_room_garland_200_garland` the prefix is `living_room_garland_200`. HA can add the name of
the area to it. Entities that appeared after a firmware update can have a different prefix from the older ones: check
"Night light brightness" and the "Night light: ..." switches.

### 2. Schedule

1. Enable packages in `configuration.yaml`, if you do not use them yet:

   ```yaml
   homeassistant:
     packages: !include_dir_merge_named packages
   ```

2. Copy `garland_schedule.yaml` to the `packages` folder and replace `light.garland_200_garland` with your light.
3. Check the configuration and restart HA.
4. Set the times: after the first start they are 00:00, and both switches are off. A good start is 17:00, night light
   from 22:00 until 01:00. For a night light until the morning, set "Night light until" to 09:00 and "After the night
   light" to "Normal mode".

### 3. Card

1. Replace every `garland_200` in `garland-card.yaml` with your prefix.
2. On the dashboard, select "Add card", then "Manual", and paste the contents of the file.
3. If you did not install the schedule, remove the last card, the `type: custom:expander-card` named "Schedule".

## The card

- **Top**: state, current effect and palette. A tap turns the garland on and off; the slider sets the overall brightness.
- **Chips**: "Turn on" / "Turn off", "Demo", "Night light", the effect list, glitter, candles, running fire in the
  demo, smooth transition, background, transition effect.
- **Settings** (collapsed, a tap expands it): palette, demo order, seconds per effect in the demo; night light: its own
  brightness (the overall slider does not affect it) and five effects that take turns.
- **Schedule** (collapsed): the helpers from the package.

## How the schedule works

| Event | What happens |
| --- | --- |
| Auto on time | A garland that is off turns on in "Demo", "Night light" or "As before". A lit garland is not touched |
| Start of the night light | A lit garland switches to "Night light". A garland that is off stays off |
| Turned on within the night hours | "Night light" at once. Another mode selected later stays |
| End of the night light | A garland still in "Night light" turns off or goes back to its last festive effect, as set in "After the night light" |

- The night range can cross midnight. Equal start and end times mean an empty range.
- "As before" is the last effect other than "Night light".
- "Auto night light" controls both the switch to the night light and its end.

## Limitations

- The garland remembers its last effect. If the schedule turned it off in "Night light", turning it on by hand the next
  day also gives the night light; the "Demo" chip brings the festive mode back.
- A loss of connection shorter than a minute does not count as a power-on, so that a Wi-Fi failure does not reset the
  selected mode. As a result, after an equally short power loss the garland can stay in "Demo".
- If HA is not running or the garland has no power at the set minute, the event is skipped.

## Several garlands

One automation serves all garlands. For a second one, for example `tree`:

1. Copy all `garland_*` helpers as `tree_*`.
2. Add `input_datetime.tree_on_at`, `tree_night_from` and `tree_off_at` to the matching `time` triggers.
3. Add its light to both `state` triggers and a line `tree: light....` to `lights`.
4. Make a copy of the card with its prefix and the `tree_*` helpers.
