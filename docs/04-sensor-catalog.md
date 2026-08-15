# 04 · Sensor catalog

The workshop kit has 45 modules. This page tells you, for each one: what it
does, how to wire it, and what to put in `src/sensors.h`.

**Before you wire anything:** every module needs three things at minimum —
power (**V3**), ground (**GD/GND**), and a signal wire to a **free GPIO**.
Free pins are **GPIO0, 1, 2, 3, 4, 7, 8, 10**. Never GPIO5, 6, 9, 18 or 19.
See [03-hardware-reference.md](03-hardware-reference.md).

---

## The three kinds of module

Almost everything in the kit falls into one of three buckets. Once you know
which bucket your module is in, you're done — `sensors.h` handles the rest.

### 🟢 Kind 1 — Digital, active LOW (most common)

Module has a pin marked **DO**, **OUT** or **S**. It sits HIGH and drops LOW
when triggered.

```
Module VCC ──── V3
Module GND ──── GD
Module DO  ──── GPIO2
```

```cpp
#define SENSOR_KIND   SENSOR_DIGITAL
#define SENSOR_PIN    2
```

### 🔵 Kind 2 — Analog

Module has a pin marked **AO** or **A0**. Gives a varying voltage.

```
Module VCC ──── V3
Module GND ──── GD
Module AO  ──── GPIO2      (must be GPIO0-4 for analog!)
```

```cpp
#define SENSOR_KIND   SENSOR_ANALOG
#define SENSOR_PIN    2
```

The analog path self-calibrates: it learns the resting level of your room and
fires when the reading moves away from it. Tune with `SENSOR_THRESHOLD`
(lower = more sensitive).

### 🟡 Kind 3 — Output modules

LEDs, buzzers, relays — these *do* something rather than sense something.
They don't go in `sensors.h`; see
[05-extending-ohmie.md](05-extending-ohmie.md#giving-ohmie-a-voice).

### 🔴 Kind 4 — Needs a real driver

A few modules speak a protocol and need a library. Doable, but not the place
to start. Ask your AI agent and mention the module name — and see the notes at
the bottom of this page.

---

## The full kit

Numbering matches the kit's own list.

| # | Module (as labelled) | What it does | Kind | `SENSOR_KIND` |
|---|---|---|---|---|
| 1 | PS2 Joystick module | Two-axis thumbstick + press | 🔵 analog ×2 | `SENSOR_ANALOG` (one axis) |
| 2 | IR receiver | Receives remote-control codes | 🔴 driver | — |
| 3 | Laser emitter head | Shines a laser dot | 🟡 output | — |
| 4 | Temp + humidity (DHT11) | Temperature and humidity | 🔴 driver | — |
| 5 | IR transmitter | Sends remote-control codes | 🟡 output | — |
| 6 | **5 V relay** | Switches a bigger circuit | 🟡 output ⚠️ | — |
| 7 | IR obstacle avoidance | Detects something in front | 🟢 digital | `SENSOR_DIGITAL` |
| 8 | Finger heartbeat | Pulse through a fingertip | 🔵 analog | `SENSOR_ANALOG` |
| 9 | High-sensitivity microphone | Detects sound | 🟢 or 🔵 both | either |
| 10 | Metal touch sensor | Touch a metal pad | 🟢 digital | `SENSOR_DIGITAL` |
| 11 | Flame sensor | Detects flame / IR light | 🟢 or 🔵 both | either |
| 12 | 3-colour LED | RGB light | 🟡 output | — |
| 13 | Line tracking sensor | Dark vs light surface | 🟢 digital | `SENSOR_DIGITAL` |
| 14 | Linear hall sensor | Magnetic field strength | 🔵 analog | `SENSOR_ANALOG` |
| 15 | Rotary encoder | Endless knob, counts clicks | 🔴 driver | — |
| 16 | Active buzzer | Beeps at one fixed pitch | 🟡 output | — |
| 17 | "Magic light cup" | Tilt + LED pair | 🟢 digital | `SENSOR_DIGITAL` |
| 18 | Passive buzzer (small) | Plays actual notes | 🟡 output | — |
| 19 | Digital temperature (DS18B20) | Precise temperature | 🔴 driver | — |
| 20 | Photo interrupter | Detects a break in a light beam | 🟢 digital | `SENSOR_DIGITAL` |
| 21 | Temperature sensor | Thermistor | 🔵 analog | `SENSOR_ANALOG` |
| 22 | Dual-colour LED 3 mm (common cathode) | Two-colour light | 🟡 output | — |
| 23 | Mercury switch | Tilt detection | 🟢 digital | `SENSOR_DIGITAL` |
| 24 | Hall magnetic sensor | Magnet nearby: yes/no | 🟢 digital | `SENSOR_DIGITAL` |
| 25 | RGB full-colour SMD LED | RGB light | 🟡 output | — |
| 26 | Mini reed switch | Magnet nearby: yes/no | 🟢 digital | `SENSOR_DIGITAL` |
| 27 | **Tilt switch** | Detects tilting | 🟢 digital | `SENSOR_DIGITAL` |
| 28 | Auto-flashing RGB LED | Cycles colours by itself | 🟡 output | — |
| 29 | **Button switch** | A push button | 🟢 digital | `SENSOR_DIGITAL` |
| 30 | **Photoresistor (LDR)** | How bright the room is | 🔵 analog | `SENSOR_ANALOG` |
| 31 | **Vibration switch** | Detects shaking | 🟢 digital | `SENSOR_DIGITAL` |
| 32 | Tap / knock sensor | Detects a knock | 🟢 digital | `SENSOR_DIGITAL` |
| 33 | Temperature sensor module | Temperature | 🔵 analog | `SENSOR_ANALOG` |
| 34 | Analog hall sensor | Magnetic field strength | 🔵 analog | `SENSOR_ANALOG` |
| 35 | Microphone sound sensor | Detects sound / claps | 🟢 or 🔵 both | either |
| 36 | Large reed switch | Magnet nearby: yes/no | 🟢 digital | `SENSOR_DIGITAL` |
| 37 | Dual-colour LED | Two-colour light | 🟡 output | — |
| 38 | Breadboard power module | Powers a breadboard | ⚡ power | — |
| 39 | Ultrasonic (HC-SR04) | Distance in cm | 🔴 driver ⚠️ | — |
| 40 | MP1584EN buck converter | Steps voltage down | ⚡ power | — |
| 41 | SD card reader | Reads/writes an SD card | 🔴 driver | — |
| 42 | Gyroscope (MPU6050) | Motion and orientation | 🔴 driver | — |
| 43 | Soil moisture | How wet soil is | 🔵 analog | `SENSOR_ANALOG` |
| 44 | DS1302 real-time clock | Keeps time when powered off | 🔴 driver | — |
| 45 | Water level | Depth of water | 🔵 analog | `SENSOR_ANALOG` |

---

## Recommended for your first sensor

Pick one of these — they're reliable, obvious when they work, and need no
driver:

| Module | Why it's a good first choice | OHMIE reacts to… |
|---|---|---|
| **#29 Button** | Simplest possible. Works or doesn't. | being poked |
| **#31 Vibration** | Very satisfying — shake the desk | being shaken |
| **#27 Tilt** | Physical and intuitive | being tipped over |
| **#30 Photoresistor** | Analog, and self-calibrating | covering the light |
| **#35 Microphone** | Clap and he reacts | noise / clapping |
| **#24/#26 Hall / reed** | Feels magical — wave a magnet | a magnet |

### Worked example — vibration sensor (#31) on GPIO2

**Wire it:**

```
    Vibration module            Board
    ┌──────────────┐
    │  VCC ────────┼──────────► V3
    │  GND ────────┼──────────► GD
    │  DO  ────────┼──────────► GPIO2
    └──────────────┘
```

**Edit `firmware/ohmie/src/sensors.h`:**

```cpp
#define SENSOR_KIND   SENSOR_DIGITAL
#define SENSOR_PIN    2
```

**Flash it:**

```bash
pio run --target upload --target monitor
```

**Test:** tap the desk. OHMIE's eyes go wide (`MOOD_ALERT`) and the terminal
prints `[sensor] event! level=100`.

Nothing happening? → [troubleshooting: sensor does nothing](06-troubleshooting.md#my-sensor-does-nothing).

---

## Notes on the tricky ones

**#6 Relay (⚠️ 5 V):** the coil generally needs V5, and it switches mains-level
circuits. **Do not wire anything mains-powered at the workshop.** It's fine
for switching a battery-powered LED. Ask an organiser first.

**#39 Ultrasonic HC-SR04 (⚠️ 5 V):** needs V5 to work properly, and its ECHO
pin outputs **5 V** — connecting that straight to a GPIO can damage the board.
It needs a two-resistor voltage divider on ECHO. Get an organiser to check
your wiring before powering up.

**#4 DHT11, #19 DS18B20, #42 MPU6050, #44 DS1302, #41 SD:** each needs a
library added to `lib_deps` in `platformio.ini` and a small amount of driver
code. Very doable with an AI agent — tell it the exact module and point it at
[AGENTS.md](../AGENTS.md) so it knows which pins are free.

**#1 Joystick and #15 rotary encoder:** these produce two signals, so they
don't fit the single-pin `sensors.h` shape. Use them as a stretch goal; a
joystick is two `SENSOR_ANALOG` reads on two ADC pins.

**#9 / #11 / #35 have both DO and AO:** you get to choose. Wire **DO** for a
simple "loud/not loud" trigger, or **AO** to read the actual level and do
something proportional. Make sure `SENSOR_KIND` matches the pin you wired —
mismatching them is the most common reason a sensor "does nothing".
