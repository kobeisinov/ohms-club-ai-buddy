# 06 · Troubleshooting

Find your symptom. Almost everything at this workshop is one of these.

**Two habits that solve most problems on their own:**

- **Read the FIRST error, not the last.** Compilers cascade — one real mistake
  produces twenty follow-on complaints. The first one is the real one.
- **Keep the serial monitor open.** The firmware narrates itself:
  `[oled] ready on SDA=5 SCL=6`, `[sensor] event!`, `[mood] happy`.
  What it prints (or doesn't) tells you where things stopped.

---

## `command not found: pio`

PlatformIO is probably installed; your shell just can't find it.

```bash
# 1. try the full path
~/.platformio/penv/bin/pio --version

# 2. or run it as a Python module
python3 -m platformio --version
```

If either works, use that form — or fix it permanently:

```bash
echo 'export PATH="$HOME/.platformio/penv/bin:$PATH"' >> ~/.zshrc
```

…then **open a new terminal window**. PATH changes don't apply to the window
you typed them in — this catches people every time.

Neither worked? Check it's actually installed with `pip3 show platformio`.
"Package(s) not found" means the install failed — read on.

---

## `error: externally-managed-environment`

macOS (and newer Linux) blocks pip from writing into the system Python. The
install didn't happen, which is why `pio` is missing.

```bash
pip3 install --break-system-packages -U platformio
```

Cleaner alternative:

```bash
brew install pipx && pipx ensurepath && pipx install platformio
```

Then open a new terminal.

---

## The board doesn't show up

No `usbmodem` in `ls /dev/cu.*` (macOS), no `ttyACM0` on Linux, nothing in
Device Manager on Windows.

Work down this list:

1. **Swap the USB cable.** This is the answer more often than everything else
   combined. Lots of USB-C cables are charge-only — the board powers up and
   looks perfectly healthy while carrying no data at all. Borrow a cable you
   know works.
2. **Try a different USB port**, and prefer a port on the laptop itself over
   a hub.
3. **Force the bootloader:** hold **BOOT**, plug in the USB cable, release
   BOOT after a second. This makes the chip appear even if the firmware on it
   is misbehaving.
4. **Press RST** once with the cable connected.

---

## Upload fails: "No serial data received" / timeout

Usually the chip isn't in bootloader mode.

- Hold **BOOT**, press and release **RST**, then release **BOOT**, then run
  the upload again immediately.
- Close anything else using the port — a second serial monitor, Arduino IDE,
  another terminal tab.
- Try a slower upload speed in `platformio.ini`:
  `upload_speed = 115200`

---

## Serial monitor connects, disconnects, reconnects forever

```
Disconnected (read failed: [Errno 6] Device not configured)
Reconnecting to /dev/cu.usbmodem101 .    Connected!
```

The USB serial flags are missing. This chip has **no separate USB-to-UART
chip**, so `Serial` has to be routed over the built-in USB peripheral. You need
**both** of these in `platformio.ini`:

```ini
build_flags =
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1
```

Only one of them (or neither) produces exactly this loop. They're already set
in this repo — if you see this, check you didn't edit them out.

---

## `'Serial' was not declared in this scope`

Same root cause as above, opposite half: you have
`ARDUINO_USB_CDC_ON_BOOT=1` **without** `ARDUINO_USB_MODE=1`. Add the missing
one.

---

## The screen is completely black

**First — is it running at all?** Check the serial monitor:

- **`[oled] ready on SDA=5 SCL=6 addr=0x3C`** → the screen is alive and being
  written to. Your problem is drawing logic, not hardware. Skip to the next
  section.
- **`[oled] NO DISPLAY FOUND`** → the board genuinely can't reach the panel.
  If the auto-scan (which tries every pin pair) found nothing, that points at
  the board itself, not your code. Try another board and tell an organiser.
- **Nothing at all printed** → serial flags problem, see above.

If you've written your own display setup code, the classic mistake is using
**GPIO8/9** because the vendor pinout labels them SDA/SCL. **The onboard
screen is on GPIO5 (SDA) and GPIO6 (SCL).**

---

## The image is cut off at one edge / shifted sideways

The 0.42" panel shows a 72-pixel-wide window sitting inside the controller's
128-column memory, and the firmware has to know where that window starts.

Change **only this number** in `platformio.ini`:

```ini
-DSSD1306_PANEL72_COL_OFFSET=28    ; correct value for these panels
```

- Losing pixels off the **right** → the number is **too big**, try 26 or 27
- Blank strip on the **right** → the number is **too small**, try 29 or 30

Re-flash after each change. `28` is right for the workshop boards.

---

## Text is missing or cut in half

The screen fits **12 characters per line** in the default font (6 px each,
72 px wide). Longer text doesn't wrap — it just runs off the edge and
disappears, which looks like a logic bug but isn't.

Count your characters, or measure before drawing:

```cpp
int widthPx = strlen(myText) * 6;
if (widthPx > 72) { /* too long -- shorten or scroll it */ }
```

---

## My sensor does nothing

Check in this order — it's almost always #2 or #3.

**1. Is it powered?** Many modules have a power LED. No light usually means
VCC or GND isn't connected. Confirm VCC goes to **V3**, not to a GPIO.

**2. Which output pin did you actually wire?** Modules with both **DO**
(digital) and **AO** (analog) look identical at a glance. Whichever you used,
`SENSOR_KIND` must match:

| You wired | `SENSOR_KIND` must be |
|---|---|
| DO / OUT / S | `SENSOR_DIGITAL` |
| AO / A0 | `SENSOR_ANALOG` |

**3. Is `SENSOR_PIN` the pin it's actually in?** Easy to change the wire and
forget the code (or the reverse).

**4. Is it on a legal pin?** GPIO5, 6, 9, 18, 19 will never work. Use
**GPIO0–4, 7, 8 or 10**. Analog needs **GPIO0–4** specifically.

**5. Is it just backwards?** Some modules idle LOW and go HIGH when triggered.
Try:

```cpp
#define SENSOR_KIND   SENSOR_DIGITAL_ACTIVE_HIGH
```

**6. Is the threshold wrong (analog only)?** Lower `SENSOR_THRESHOLD` to make
it more sensitive:

```cpp
#define SENSOR_THRESHOLD  10   // was 25
```

**Still stuck?** Prove the pin works with a plain button first — a button
module on the same pin with `SENSOR_DIGITAL` is a two-minute test that tells
you whether the problem is the module or everything else.

---

## Sensor fires constantly / OHMIE is permanently alarmed

- **Digital:** the module's trigger is inverted. Switch between
  `SENSOR_DIGITAL` and `SENSOR_DIGITAL_ACTIVE_HIGH`.
- **Digital, floating:** if a module's DO isn't actually connected, the pin
  picks up noise. Check the jumper is really seated.
- **Analog:** raise `SENSOR_THRESHOLD` (try 40 or 50).
- **Trim pot:** many modules have a small screw potentiometer that sets their
  own trigger point. Turn it slowly with a small screwdriver while watching
  the module's trigger LED.

---

## The button feels unresponsive

If you edited `loop()`, check you haven't broken these two things:

1. **`pollButton()` must run every pass** through `loop()`, *before* the frame
   gate. Frames are 25 ms apart, and a quick tap can start and finish inside
   that gap — polling only once per frame silently drops taps.
2. **No long `delay()` in `loop()`.** Every `delay(100)` is 100 ms where no
   button press can be seen. Use the `millis()` pattern from
   [05-extending-ohmie.md](05-extending-ohmie.md#level-2--giving-ohmie-a-voice)
   instead.

---

## The animation is choppy or laggy

- **`display.display()` should be called once per frame**, at the end. It's
  the expensive call — every extra one costs you a full frame push.
- **Check the I²C bus speed.** After `display.begin()` succeeds the code raises
  the bus to 800 kHz. At the 100 kHz used for probing, a single frame takes
  ~32 ms, which alone caps you around 30fps. If you rewrote the setup, put the
  `Wire.setClock(800000)` back.
- **Something is blocking.** A `delay()`, a slow sensor read, or a
  `Preferences` write inside the frame loop.

---

## I broke it and want to start over

```bash
git diff                 # see everything you changed
git checkout src/main.cpp   # undo one file
git checkout .           # undo ALL your changes (careful!)
```

Nuclear option — wipe the build cache and rebuild from scratch:

```bash
rm -rf .pio
pio run
```

---

## Still stuck?

Grab an organiser, and have these three things ready:

1. **The exact error text** (copy-paste beats a photo, but a photo beats a
   paraphrase)
2. **What the serial monitor prints** right after you press RST
3. **A photo of your wiring**

If you're working with an AI agent, give it the same three things plus a
pointer to [AGENTS.md](../AGENTS.md) — it has the full pin map and the known
quirks of this exact board.
