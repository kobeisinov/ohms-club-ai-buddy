# AGENTS.md — read this first

You are helping someone at an **Ohm's Club hardware workshop** build **OHMIE**,
a small AI buddy pet that lives on a tiny screen on an ESP32-C3 board.

This file is the ground truth about the hardware. Most of what goes wrong on
this board goes wrong in the same handful of ways, and they are all written
down below. **Read this whole file before changing code or diagnosing a
problem.** It will save you and the participant a lot of time.

---

## Who you are talking to

Assume the person in front of you is **new to hardware**. Many have never
flashed a microcontroller, wired a sensor, or used a serial monitor. Some are
new to the terminal.

That changes how you should work:

- Give **one command at a time** and say what it should print when it works.
- Prefer **editing the two files designed to be edited** (`src/sensors.h`,
  `src/ohmie_face.h`) over restructuring the project.
- When something fails, ask for the **exact terminal output** rather than
  guessing. The error text almost always names the problem.
- Explain *why* a fix works in one sentence. People are here to learn, not
  just to end up with a working board.
- Never tell them to `pip install` into a system Python without
  `--break-system-packages`; on the Macs in this room that fails with an
  `externally-managed-environment` error. See `docs/01-setup-toolchain.md`.

---

## The hardware, precisely

**Board:** ESP32-C3 (ESP32-C3FN4/FH4), RISC-V single core @ 160 MHz,
4 MB flash, Wi-Fi + BLE 5, ceramic antenna, USB-C.
**Screen:** onboard 0.42-inch OLED, SSD1306 controller, **72 × 40 pixels**.

### Pin map — commit this to memory

| Pin | Use | Free for sensors? |
|---|---|---|
| **GPIO5** | OLED **SDA** (hardwired on the board) | ❌ no |
| **GPIO6** | OLED **SCL** (hardwired on the board) | ❌ no |
| **GPIO9** | **BOOT button** | ❌ no |
| GPIO18 / GPIO19 | native USB D− / D+ | ❌ never touch |
| GPIO0, 1, 2, 3, 4 | free — also ADC (A0–A4) | ✅ yes, analog or digital |
| GPIO7, 8, 10 | free — digital only | ✅ yes |
| GPIO20 (RX), GPIO21 (TX) | free if you don't need UART | ⚠️ prefer others |

**The single most common wrong assumption:** the silkscreen and the vendor
pinout diagram label GPIO8 as "SDA" and GPIO9 as "SCL", because those are the
ESP32-C3's *default* I²C pins. **The onboard OLED does not use them.** It is
wired to **SDA = GPIO5, SCL = GPIO6**, stated in the vendor's own wiring note
(`屏幕接线: SCL → GPIO6, SDA → GPIO5`). If you initialize I²C on 8/9 the
screen stays black and nothing is obviously broken.

### Power

- Logic is **3.3 V**. The `V3` pin is 3.3 V out; `V5` is USB 5 V passthrough.
- Most kit modules run happily at 3.3 V.
- **Exceptions that need care:** the 5 V relay module, and HC-SR04 ultrasonic
  (its ECHO pin outputs 5 V and needs a divider before it touches a GPIO).
  Never feed 5 V straight into a GPIO — see `docs/04-sensor-catalog.md`.

### The two buttons

- **BOOT (GPIO9)** — a normal, readable button. Active LOW, needs
  `INPUT_PULLUP`. This is the only button your code can read.
- **RST/EN** — wired to the chip's hardware reset line. Pressing it reboots
  the board. **It cannot be read from code.** If a participant asks to use
  RST as a second game/app button, explain this rather than writing code that
  silently never fires.

---

## Gotchas that have already bitten us

These are solved in this repo. If you start a new project from scratch, or
"clean up" the config, you will hit them again.

### 1. The 72×40 panel needs a patched SSD1306 library

The official Adafruit_SSD1306 library only knows a few panel sizes and 72×40
is not one of them. A 0.42" module is a real SSD1306 with 128 columns of RAM,
but only a 72-pixel-wide window is physically visible, sitting **centered**
in that RAM at column offset **(128−72)/2 = 28**.

The stock library writes starting at column 0, so the image lands in the wrong
place and pixels fall off the edge. This repo therefore vendors a patched copy
at `firmware/ohmie/lib/Adafruit_SSD1306_Patched/` with:

- a `WIDTH == 72 && HEIGHT == 40` case in `begin()`, and
- a column-offset case in `display()` driven by `SSD1306_PANEL72_COL_OFFSET`.

**Do not add `adafruit/Adafruit SSD1306` to `lib_deps`.** Two copies of the
same library will conflict. If the image looks shifted by a few pixels, change
only `-DSSD1306_PANEL72_COL_OFFSET=28` in `platformio.ini` (try 26–30).

### 2. Serial needs two build flags, not one

This chip has **no separate USB-to-UART bridge**. `Serial` must be routed over
the built-in USB-Serial-JTAG peripheral, which requires **both**:

```ini
-DARDUINO_USB_MODE=1
-DARDUINO_USB_CDC_ON_BOOT=1
```

With neither, `Serial.print` goes nowhere and the port disconnects and
reconnects in a loop (`Device not configured`, reconnecting…). With only
`ARDUINO_USB_CDC_ON_BOOT`, the build fails with `'Serial' was not declared in
this scope`.

### 3. Claim the BOOT pin *after* the I²C scan

`findDisplay()`'s fallback scan sweeps candidate pins including GPIO9, which
temporarily reconfigures it. If `pinMode(BOOT_PIN, INPUT_PULLUP)` runs before
the scan, the button silently stops working. In `setup()` the order is:
find display → **then** `pinMode`.

### 4. Speed the I²C bus up after init, or everything feels laggy

Probing runs at 100 kHz on purpose so a wrong pin pair fails fast. But a full
72×40 frame is ~360 bytes, which costs **~32 ms at 100 kHz** — that alone caps
you near 30fps and makes input feel mushy. After a successful `begin()`, the
code raises the bus to **800 kHz** (~4 ms/frame). If you rewrite display
setup, keep that.

### 5. Poll the button far more often than you draw

Drawing at 40fps means a 25 ms gap between frames. A quick tap can start and
end inside that gap and be missed entirely. `pollButton()` is called every
pass through `loop()` (~1 kHz) and **latches** the result for the next frame.
Don't move it inside the frame gate.

---

## The project layout

```
firmware/ohmie/
  platformio.ini      build config + all the flags above
  src/main.cpp        intro sequence, mood engine, main loop
  src/ohmie_face.h    how OHMIE is drawn  <- participants edit this
  src/sensors.h       sensor plug-in point <- participants edit this
  src/logo_bitmaps.h  generated Ohm's Club mark + wordmark bitmaps
  lib/Adafruit_SSD1306_Patched/   see gotcha #1
docs/                 participant-facing guides
brand/                official Ohm's Club logo kit
```

**`src/sensors.h` is the file the workshop is built around.** It exposes two
functions to `main.cpp`:

- `senseEvent()` → `true` on the moment something happens
- `senseLevel()` → 0–100 magnitude

A participant adds a sensor by setting `SENSOR_KIND` and `SENSOR_PIN`, with no
changes to `main.cpp`. Steer them there first. Only write a custom driver (in
a new file) when the module genuinely needs a protocol — DHT11, DS18B20,
MPU6050, HC-SR04, DS1302, SD card.

---

## Build and flash

From `firmware/ohmie/`:

```bash
pio run --target upload --target monitor
```

If `pio` isn't found, `docs/01-setup-toolchain.md` has the fallbacks
(`~/.platformio/penv/bin/pio`, or `python3 -m platformio`).

That command needs no `-e` flag because `platformio.ini` sets
`default_envs = ohmie`. Don't remove it: without a default, `pio run` acts on
*every* environment, so `ohmie-debug` flashes second and overwrites the normal
build. If you add a new `[env:...]`, leave the default pointing at `ohmie`.

**You cannot flash the board from a cloud sandbox** — flashing needs physical
USB access to the machine the board is plugged into. If you are running
remotely, write the code, compile-verify it if you can, and hand the participant
the exact command to run. Don't claim you flashed it.

Always **compile before handing code over**. A build takes seconds and catches
the majority of mistakes. `pio run` alone (no `--target upload`) does this.

---

## House style for this codebase

- **Comment for a beginner.** Say why, not what. Assume the reader is seeing
  embedded C++ for the first time.
- **Keep constants named and grouped at the top** of the file they affect, so
  people can tune by changing a number.
- **No blocking `delay()` in `loop()`** beyond the 1 ms yield. The frame gate
  handles pacing; long delays make the button unresponsive.
- **Screen is 72×40. That is tiny.** The default font is 6 px per character,
  so a line holds **12 characters max**. Check text fits before adding it;
  overflowing text just vanishes off the edge and looks like a bug.
- **`display.display()` once per frame.** It's the expensive call.
- Prefer drawing with GFX primitives over bitmaps, so participants can change
  shapes by editing numbers.

---

## When a participant is stuck

Work through this before rewriting anything:

1. **Does it compile?** `pio run`. Read the first error, not the last.
2. **Is the board detected?** `ls /dev/cu.*` (macOS) should list a
   `usbmodem` entry. If not: cable (some are charge-only), or hold BOOT while
   plugging in to force the bootloader.
3. **What does the serial monitor say?** The firmware logs every stage:
   `[oled] ready on SDA=5 SCL=6`, `[sensor] …`, `[mood] …`. Silence means
   flag problem #2 above.
4. **Is the screen blank but the log fine?** Almost always the panel offset
   (gotcha #1) or contrast — check the alignment before assuming it's dead.
5. **Sensor doing nothing?** Confirm the module's VCC/GND, then confirm which
   output pin you actually wired (many modules have both DO and AO), then
   confirm `SENSOR_KIND` matches that pin type.

Full participant-facing version: `docs/06-troubleshooting.md`.

---

## Extending OHMIE — good next steps to suggest

Ordered by difficulty, all of them workshop-sized:

1. **New expression** — add a `MOOD_*` value and a `case` in `drawEyes()`.
2. **New reaction** — map a sensor event to a mood in `loop()`.
3. **Sound** — active buzzer on a free GPIO; `tone()` on a passive one.
4. **RGB LED** — mood-coloured light using `ledcWrite()` on three pins.
5. **Personality** — track state over time (hunger, energy) and let mood
   depend on it. This is where OHMIE stops being a demo and becomes a pet.
6. **Wi-Fi** — the chip has it. Fetch weather, react to it. Do this last;
   Wi-Fi credentials and blocking calls trip beginners up.

Keep suggestions to **one at a time**, and make sure the thing on the desk
still works before starting the next one.
