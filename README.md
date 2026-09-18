<p align="center">
  <img src="brand/svg/ohms-wordmark-blue.svg" alt="Ohm's Club" width="220">
</p>

<h1 align="center">OHMIE — a desk pet that can see your hand</h1>

<p align="center">
  An ESP32-C3 with a 0.42" OLED for a face, an ultrasonic module for eyes,<br>
  and a one-hand arcade game you steer by waving at it.
</p>

<p align="center">
  <img src="docs/media/showcase.jpg" width="720"
       alt="OHMIE held in one hand, HC-SR04 sensor beside him, a hand hovering nearby">
</p>

<p align="center">
  <i>A hand comes within 20 cm and OHMIE notices. The same reading is the joystick for the game.</i>
</p>

---

## What this is

**OHMIE** is a tiny creature that lives on the 0.42-inch (72×40) OLED of an
ESP32-C3 board — the omega from the Ohm's Club logo, woken up. The arch became
his body, the apostrophe his antenna. He blinks, gets bored, gets sleepy, and
reacts to the physical world through whatever sensor you wire up.

The base creature and workshop kit come from
**[Ohm's Club](https://github.com/jinglebells2020/ohms-club-ai-buddy)**.
**This fork is my build:** I gave OHMIE distance vision with an HC-SR04
ultrasonic module, then turned that same sensor into the controller for a game.

---

## What I built

The kit ships with a `sensors.h` stub covering simple modules — things with one
pin that answer yes/no or give a voltage. The ultrasonic is the other kind: the
kit's own catalog flags it **🔴 driver ⚠️**, meaning no driver exists for it and
it needs 5 V handling. That's the part I wrote.

### Distance vision — [`src/sensor_ultrasonic.h`](firmware/ohmie/src/sensor_ultrasonic.h)

An HC-SR04 driver written from the datasheet up. Pulse `TRIG` high for 10 µs,
time how long `ECHO` stays high, and divide:

```
centimetres = microseconds / 29 / 2  =  microseconds / 58
```

Sound moves ~29 µs per centimetre and the pulse flies the distance twice — there
and back. Two details make it usable inside an animation loop:

- **It paces itself.** The datasheet wants ≥60 ms between chirps so the last
  echo has died away. OHMIE draws at 40 fps (every 25 ms), so the driver returns
  its cached reading in between instead of stalling the animation.
- **A missed echo doesn't block.** A 12 ms timeout (≈2 m of flight) returns `-1`
  for "nothing in range" rather than hanging the frame.

### Wired into the mood engine — [`src/sensors.h`](firmware/ohmie/src/sensors.h)

The kit asks a sensor two questions each pass: *is something happening* and
*how much*. I implemented both for distance:

- **`senseEvent()`** fires once when something arrives inside 20 cm, and then
  has to back off past 30 cm before it can fire again. Without that gap, a hand
  hovering right on the 20 cm line retriggers dozens of times a second and
  OHMIE flickers.
- **`senseLevel()`** maps distance to 0–100 with closer meaning more, so the
  mood engine can react proportionally instead of just on/off.

### OHM RUN — [`tools/game.cpp`](firmware/ohmie/tools/game.cpp)

A side-scroller where **your hand is the joystick**. Hold it over the sensor:
closer flies OHMIE up, further lets him sink. Steer through the gaps, tap BOOT
to restart.

Most modules in the kit only answer yes/no. The ultrasonic hands you a *number*,
16 times a second — so it can be a steering wheel rather than a button. That is
the whole idea behind the game.

- Hand distance 8–33 cm maps onto screen rows, clamped so he can't be steered
  off the display.
- Exponential smoothing (`FOLLOW = 0.35`) between hand and player position. This
  single number is the difference between controls that feel good and controls
  that feel jittery.
- Difficulty ramps with score: the gap tightens 17 px → 11 px, speed climbs
  0.9 → 2.2 px/frame.
- Fixed 40 fps timestep, and the BOOT button is polled on *every* pass and
  latched for the next frame, so a fast tap is never dropped between renders.

### pinscan — [`tools/pinscan.cpp`](firmware/ohmie/tools/pinscan.cpp)

A diagnostic for the question that costs the most time at a workbench: *is my
sensor even connected?* It reads each free pin twice — once tugged up by the
internal pull-up, once tugged down — and compares:

- reading **follows** the tug → the pin is floating; that wire isn't connected,
  or the module has no power.
- reading **ignores** the tug → something outside is holding the pin. Real
  connection.

### Build targets — [`platformio.ini`](firmware/ohmie/platformio.ini)

Added `game` and `pinscan` environments. Both use `build_src_filter` to swap
`src/` out for a single `tools/` file, so they never drag in `main.cpp` — two
`setup()`/`loop()` pairs wouldn't link.

---

## Try it

```bash
cd firmware/ohmie

pio run --target upload --target monitor              # OHMIE himself
pio run -e game --target upload --target monitor      # OHM RUN
pio run -e pinscan --target upload --target monitor   # pin diagnostic
```

### Wiring the HC-SR04

| HC-SR04 | ESP32-C3 | |
|---|---|---|
| `VCC` | **5V** | the module will not run reliably on 3.3 V |
| `GND` | `GND` | |
| `TRIG` | `GPIO2` | 3.3 V out is enough to trigger it |
| `ECHO` | `GPIO3` | ⚠️ **through a voltage divider** |

> **⚠️ ECHO outputs 5 V.** Wiring it straight to a GPIO can damage the board —
> the ESP32-C3 pins are 3.3 V. Use a two-resistor divider (e.g. 1 kΩ / 2 kΩ) to
> bring it down. Check the wiring before powering up.

Pins live at the top of [`src/sensors.h`](firmware/ohmie/src/sensors.h) and can
be moved to any free GPIO. `GPIO5`/`GPIO6` are the screen and `GPIO9` is the
BOOT button — those three are taken.

### Numbers worth playing with

| Where | Knob | Does |
|---|---|---|
| `sensors.h` | `SENSOR_NEAR_CM` / `SENSOR_FAR_CM` | how close you get before he notices, and the gap that stops flicker |
| `sensors.h` | `SENSOR_VERBOSE` | print every distance reading to serial |
| `game.cpp` | `HAND_NEAR_CM` / `HAND_FAR_CM` | the hand range you play in — shrink for twitchier steering |
| `game.cpp` | `FOLLOW` | 1.0 = instant and jittery, 0.25 = smooth but laggy |
| `game.cpp` | `GAP_START` / `SPEED_MAX` | how hard it gets |

---

## Hardware

- **Board:** ESP32-C3 with onboard 0.42" SSD1306 OLED (72×40)
- **Screen:** `SDA = GPIO5`, `SCL = GPIO6` — *not* the 8/9 printed on most
  vendor pinouts for this board
- **Button:** BOOT on `GPIO9`, active LOW
- **Sensor:** HC-SR04 ultrasonic on `GPIO2` (TRIG) / `GPIO3` (ECHO)
- **Free pins:** `GPIO0`–`GPIO4` (analog capable), `GPIO7`, `GPIO8`, `GPIO10`

The 72×40 panel is not a size the official Adafruit SSD1306 library supports, so
a patched copy lives in `lib/` — see
[`PATCH-NOTES.md`](firmware/ohmie/lib/Adafruit_SSD1306_Patched/PATCH-NOTES.md).

---

## Repo layout

```
firmware/ohmie/
  src/main.cpp              intro, mood engine, main loop
  src/ohmie_face.h          how OHMIE is drawn
  src/sensors.h             sensor API          <- ultrasonic wired in here
  src/sensor_ultrasonic.h   HC-SR04 driver      <- mine
  tools/game.cpp            OHM RUN             <- mine
  tools/pinscan.cpp         pin diagnostic      <- mine
  lib/                      patched SSD1306 for the 72x40 panel
docs/                       setup, hardware reference, sensor catalog
brand/                      Ohm's Club logo kit
AGENTS.md                   board notes for AI coding agents
```

## Docs

| I want to… | Go to |
|---|---|
| Get set up and flash for the first time | [docs/00-START-HERE.md](docs/00-START-HERE.md) |
| Install the toolchain | [docs/01-setup-toolchain.md](docs/01-setup-toolchain.md) |
| Know which pin is safe to use | [docs/03-hardware-reference.md](docs/03-hardware-reference.md) |
| Wire up a different sensor | [docs/04-sensor-catalog.md](docs/04-sensor-catalog.md) |
| Give OHMIE new behaviour | [docs/05-extending-ohmie.md](docs/05-extending-ohmie.md) |
| Fix something broken | [docs/06-troubleshooting.md](docs/06-troubleshooting.md) |

## Credits

OHMIE, the workshop kit and the brand assets are by
**[Ohm's Club](https://github.com/jinglebells2020/ohms-club-ai-buddy)**
(Ohm Blue `#6F9CCB` · Cream `#FAF8F1` · Ink `#1A1A17` · Paper `#FAF9F5`).

Ultrasonic driver, sensor integration, OHM RUN and pinscan by
**[@kobeisinov](https://github.com/kobeisinov)**.

*made with solder & coffee.*
