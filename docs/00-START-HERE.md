# 00 · Start here

Welcome. In the next 20 minutes you'll go from an unopened board to a small
creature blinking at you. Work through this page top to bottom; don't skip
ahead, and don't worry about understanding everything yet.

If you get stuck at any step, that's normal and expected — jump to
[06-troubleshooting.md](06-troubleshooting.md) or grab an organiser.

---

## Step 1 — Look at your board

Find these things before you plug anything in. It'll make everything later
make more sense.

- **The USB-C port** at one end.
- **The tiny black rectangle** in the middle — that's the screen. It's smaller
  than your fingernail: 72 × 40 pixels, about a third the size of a postage
  stamp.
- **Two small buttons** at the other end, labelled **BOOT** and **RST**.
- **The gold pins** down both long edges. Each one is a "GPIO" — a wire you
  can control from code. This is where sensors connect later.

One thing worth knowing now, because it surprises people: **only the BOOT
button can be read by your program.** RST is wired directly to the chip's
reset line — pressing it reboots the board, like a power cycle. It's useful,
but your code can never see it.

## Step 2 — Get the toolchain

You need one tool: **PlatformIO**, which compiles your code and sends it to
the board.

👉 **[Follow 01-setup-toolchain.md](01-setup-toolchain.md), then come back.**

Check it worked:

```bash
pio --version
```

You want something like `PlatformIO Core, version 6.x`. Anything else — an
error, "command not found" — means setup isn't finished. Go back.

## Step 3 — Plug the board in

Connect the board to your laptop with a USB-C cable.

⚠️ **The cable matters more than you'd think.** Many USB-C cables (especially
ones that came with a phone charger or a power bank) carry power but no data.
The board will light up and look fine, and your computer won't see it at all.
If nothing shows up in the next check, **try a different cable first** — this
is the single most common problem at these workshops.

Confirm your computer can see it:

```bash
# macOS
ls /dev/cu.*

# Linux
ls /dev/ttyACM* /dev/ttyUSB*
```

You want a line containing **`usbmodem`** (macOS) or **`ttyACM0`** (Linux).
On Windows, open Device Manager and look under *Ports (COM & LPT)*.

Nothing there? → [troubleshooting: board not detected](06-troubleshooting.md#the-board-doesnt-show-up).

## Step 4 — Meet OHMIE

In your terminal, go to the firmware folder and run one command:

```bash
cd firmware/ohmie
pio run --target upload --target monitor
```

The first run takes a couple of minutes — it downloads the ESP32 compiler.
Later runs take seconds. You'll see a lot of scrolling text; that's normal.

**Watch the screen on the board.** You should see:

1. The **Ohm's Club Ω mark** wipe in from the left
2. The **"Ohm's Club" wordmark** appear and blink
3. The omega **grow, spark, and open its eyes** — this is OHMIE waking up
4. His name typing out, then **"hello!"**
5. Then he settles into his idle life, blinking now and then

Your terminal will also be printing what he's thinking:

```
=== Ohm's Club :: OHMIE ===
[oled] ready on SDA=5 SCL=6 addr=0x3C
[sensor] none configured -- edit src/sensors.h to add one
[intro] Ohm's Club -> OHMIE
[mood] happy
```

🎉 **That's a working AI buddy.** Press `Ctrl+C` to stop the monitor when you
want your terminal back.

## Step 5 — Play with him

- **Look for the arrow** — when he's waiting for you, an arrow points up at
  the top-right corner with `press boot` underneath. That's telling you where
  the BOOT button is on the board.
- **Tap BOOT** — you pet him, and he steps to his next mood: happy, sleepy,
  curious, thinking, alert, then back round to idle. The name of the mood is
  on the bottom line, and the terminal prints both `[pet] petted 3 times` and
  `[mood] curious`. Keep tapping to cycle all the way round.
- **Leave him alone for 20 seconds** — the arrow comes back to nudge you.
- **Leave him alone for 25 seconds** — he starts thinking (little bubbles).
- **Leave him a full minute** — he gets sleepy.
- **Hold BOOT for about a second** — he goes to sleep, with `z`'s drifting up.
  Hold again to wake him.
- **Press RST** — he reboots and you get the intro again.

## Step 6 — Make him yours

Time for your first code change. Open `firmware/ohmie/src/main.cpp` and find
this line near the top:

```cpp
#define BUDDY_NAME "OHMIE"
```

Change it to whatever you want to call your buddy — but **keep it short**.
The screen fits about 12 characters per line, and anything longer just
disappears off the edge.

Save, then run the same command again:

```bash
pio run --target upload --target monitor
```

Your buddy now has your name for him. **You just programmed hardware.**

---

## What's next

- The workshop proper: **[02-workshop-runsheet.md](02-workshop-runsheet.md)**
- Curious what else he can do: [05-extending-ohmie.md](05-extending-ohmie.md)
- Ready to wire a sensor: [04-sensor-catalog.md](04-sensor-catalog.md)

**A tip that will serve you all day:** open this repo folder in an
AI-agent-enabled editor. The [AGENTS.md](../AGENTS.md) file at the root teaches
the agent everything about this specific board, so you can describe what you
want in plain language and get code that actually fits the hardware.
