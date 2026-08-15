# 02 · Workshop run sheet

**Format:** half day, roughly 3½ hours including breaks
**Audience:** mixed, mostly beginners — assume no embedded experience
**Outcome:** everyone leaves with a working AI buddy that reacts to a sensor
they wired themselves, and code they've personally changed

This page is written so **participants can follow it themselves** at their own
pace. Organiser notes are in blockquotes like this:

> 📋 **Organiser:** notes for whoever is running the room.

---

## Before you arrive

> 📋 **Organiser:** send this the day before. Every minute of setup done at
> home is a minute of building at the workshop. Expect ~30% to arrive without
> it done anyway — that's what Part 0 is for.

1. Install PlatformIO → [01-setup-toolchain.md](01-setup-toolchain.md)
2. Clone this repo
3. Bring a **USB-C cable that carries data** (not a charge-only one)
4. Run `pio run` once inside `firmware/ohmie/` so the big download happens on
   your home wifi, not ours

---

## Timetable

| Time | Part | What happens |
|---|---|---|
| 0:00 – 0:25 | **0 · Setup rescue** | Get everyone's toolchain working |
| 0:25 – 0:40 | **1 · Meet the board** | What you're holding, what the pins are |
| 0:40 – 1:10 | **2 · Bring OHMIE to life** | First flash — the intro plays |
| 1:10 – 1:20 | ☕ Break | |
| 1:20 – 1:50 | **3 · Make him yours** | Rename, change his face, add a mood |
| 1:50 – 2:40 | **4 · Give him senses** | Wire a sensor, make him react |
| 2:40 – 2:50 | ☕ Break | |
| 2:50 – 3:20 | **5 · Personality** | Give him an inner life that persists |
| 3:20 – 3:35 | **6 · Show and tell** | Everyone demos their buddy |

---

## Part 0 · Setup rescue (25 min)

> 📋 **Organiser:** don't teach anything yet. Walk the room and unblock. The
> three failures you'll see, in order of frequency:
>
> 1. **`command not found: pio`** — installed but not on PATH.
>    Fix: `~/.platformio/penv/bin/pio`, or `python3 -m platformio`.
> 2. **`externally-managed-environment`** on macOS — pip refused to install.
>    Fix: `pip3 install --break-system-packages -U platformio`, or pipx.
> 3. **Board not detected** — charge-only USB cable. Keep 5 known-good
>    cables on the table and swap rather than debug.
>
> Have a couple of pre-flashed boards ready. If someone's laptop is genuinely
> broken, pair them up rather than losing them for the session.

**You are done with this part when:**

```bash
cd firmware/ohmie
pio run
```

ends in `[SUCCESS]`, and `ls /dev/cu.*` (macOS) shows a `usbmodem` entry.

---

## Part 1 · Meet the board (15 min)

> 📋 **Organiser:** hold a board up. Keep this short and physical — people
> want to plug things in, not hear a lecture.

Look at your board and find: the **USB-C port**, the **tiny screen**, the
**BOOT** and **RST** buttons, and the **gold pins** along the edges.

Three facts that will save you time all day:

1. **The screen is 72 × 40 pixels.** That's about 12 characters of text per
   line. Anything longer silently falls off the edge.
2. **Only BOOT can be read by your code.** RST is hardwired to the chip's
   reset — pressing it reboots the board, and your program can never see it.
3. **GPIO5 and GPIO6 are already used** by the screen, and **GPIO9** is the
   BOOT button. Free pins for your sensors: **GPIO0, 1, 2, 3, 4, 7, 8, 10**.

> 📋 **Organiser:** point out that the vendor's pinout diagram labels GPIO8/9
> as "SDA/SCL". That's the chip default, not this board's screen wiring — the
> screen is on 5/6. People who go looking at the diagram will otherwise get
> confused later.

Full detail: [03-hardware-reference.md](03-hardware-reference.md)

---

## Part 2 · Bring OHMIE to life (30 min)

Plug the board in and run:

```bash
cd firmware/ohmie
pio run --target upload --target monitor
```

Watch the screen: the **Ohm's Club Ω** wipes in, the wordmark blinks, then the
omega **grows, sparks and opens its eyes** — that's OHMIE waking up. He types
his name and says hello.

The terminal shows what he's thinking:

```
[oled] ready on SDA=5 SCL=6 addr=0x3C
[intro] Ohm's Club -> OHMIE
[mood] happy
```

**Play with him:**

- **Tap BOOT** → you pet him and he steps to the next mood. Keep tapping to
  go all the way round: happy → sleepy → curious → thinking → alert → idle
- **Wait 20 s** → the `press boot` arrow reappears in the top-right corner
- **Wait 25 s** → he starts thinking
- **Wait 60 s** → he gets sleepy
- **Hold BOOT ~1 s** → he sleeps, with z's. Hold again to wake.
- **Press RST** → reboot, intro plays again

> 📋 **Organiser:** this is the moment the room lights up. Give it space. Then
> ask: *"who wants to change his name?"* and go straight into Part 3.

---

## Part 3 · Make him yours (30 min)

Three changes, increasing in difficulty. Do them in order, and **re-flash
after each one** so you always know which change broke things.

### 3a · Rename him

In `src/main.cpp`:

```cpp
#define BUDDY_NAME "OHMIE"   // <- change this. Keep it under 12 characters!
```

### 3b · Change his face

In `src/ohmie_face.h`, near the top:

```cpp
#define OHMIE_R      11   // his overall size
#define OHMIE_THICK   3   // how chunky his body is
#define OHMIE_EYE_DX  5   // how far apart his eyes are
```

Change one number at a time and re-flash. Make him tiny. Make him
cross-eyed. Break him and change it back — that's the exercise.

### 3c · Give him a new expression

Still in `ohmie_face.h`. Two steps:

**1.** Add to the mood list:

```cpp
enum OhmieMood {
  MOOD_IDLE = 0,
  MOOD_HAPPY,
  MOOD_SLEEPY,
  MOOD_CURIOUS,
  MOOD_THINKING,
  MOOD_ALERT,
  MOOD_DIZZY,      // <-- your new mood
  MOOD_COUNT
};
```

**2.** Give it a name and a face:

```cpp
// in moodName():
case MOOD_DIZZY: return "dizzy";

// in drawEyes():
case MOOD_DIZZY:
  display.drawCircle(cx - dx, ey, 2, SSD1306_WHITE);
  display.drawCircle(cx + dx, ey, 2, SSD1306_WHITE);
  display.drawPixel(cx - dx, ey, SSD1306_WHITE);
  display.drawPixel(cx + dx, ey, SSD1306_WHITE);
  break;
```

Then make it show up — in `main.cpp`, temporarily change the pet reaction:

```cpp
setMood(MOOD_DIZZY, 2000);   // was MOOD_HAPPY
```

Flash, tap BOOT, and there he is.

> 📋 **Organiser:** this is the key teaching moment of the day — *"a mood is
> just a number, a name, and a drawing"*. Once someone gets this, Part 5
> writes itself.

---

## Part 4 · Give him senses (50 min)

The main event. OHMIE stops being an animation and starts responding to the
real world.

### 4a · Choose and wire a sensor

Pick one from the recommended list in
[04-sensor-catalog.md](04-sensor-catalog.md#recommended-for-your-first-sensor).
Good first choices: **button (#29)**, **vibration (#31)**, **tilt (#27)**,
**photoresistor (#30)**, **microphone (#35)**.

**Unplug the board from USB before wiring.** Then:

```
    Your module                  Board
    ┌──────────────┐
    │  VCC ────────┼──────────►  V3
    │  GND ────────┼──────────►  GD
    │  DO  ────────┼──────────►  GPIO2
    └──────────────┘
```

> 📋 **Organiser:** check every table's wiring before they power up. The two
> mistakes: VCC into a GPIO instead of V3, and using GPIO5/6/9. Both are
> silent failures, and one of them can cook a board.

### 4b · Tell the code about it

In `src/sensors.h` — this is the file the whole workshop is built around:

```cpp
#define SENSOR_KIND   SENSOR_DIGITAL   // or SENSOR_ANALOG
#define SENSOR_PIN    2
```

Flash. Trigger your sensor. OHMIE's eyes go wide and the terminal prints:

```
[sensor] event! level=100
```

### 4c · Choose his reaction

In `main.cpp`, find:

```cpp
if (!asleep && senseEvent()) {
  lastInteraction = now;
  setMood(MOOD_ALERT, SENSOR_REACT_MS);
  ...
}
```

Make it *yours*. Ideas:

- Use your Part 3c mood instead of `MOOD_ALERT`
- Wake him up if he's asleep: `asleep = false;`
- Count events, and after five, make him `MOOD_HAPPY` instead
- Only react if `senseLevel() > 60`

> 📋 **Organiser:** encourage swapping sensors between tables — five minutes
> re-wiring teaches more than an hour of reading.

---

## Part 5 · Personality (30 min)

An animation reacts. A *pet* remembers. This part is deliberately open-ended.

**The idea:** add a variable that changes slowly over time, and let it
influence his mood.

```cpp
// near the top of main.cpp
int energy = 100;   // 0 = exhausted, 100 = bouncing

// in updateBrain(), once a second:
//   energy drains slowly
//   petting him tops it up
//   below 20 he's sleepy no matter what else is going on
```

Take it further:

- **Hunger** that only petting fixes
- **A bond counter** that survives reboots (use `Preferences` — ask your agent)
- **Moods that need two conditions**: tired *and* dark → falls asleep
- **A "favourite thing"**: he gets happiest at one particular sensor level

> 📋 **Organiser:** this is where the AI agents earn their keep. Point people
> at [AGENTS.md](../AGENTS.md) and let them describe what they want in plain
> English. Circulate and ask *"what does your buddy do that nobody else's
> does?"*

More ideas: [05-extending-ohmie.md](05-extending-ohmie.md)

---

## Part 6 · Show and tell (15 min)

Everyone holds up their buddy and gets **60 seconds**: what's it called, what
does it react to, what's one thing you'd add with another hour?

> 📋 **Organiser:** photograph the boards for the club channel. Ask everyone
> to push their fork — a repo of 20 different personalities from one starting
> point is the best possible advert for the next workshop.

---

## Organiser checklist

**Bring:**

- [ ] Boards, pre-tested — flash one to confirm the batch works
- [ ] 5+ known-good USB-C **data** cables (the single biggest time saver)
- [ ] Sensor kits, jumper wires, a few breadboards
- [ ] 2–3 pre-flashed spare boards for laptop casualties
- [ ] A multimeter, for the "is this module dead?" question

**Have open on the projector:**

- [ ] The pin map from [03-hardware-reference.md](03-hardware-reference.md) —
      leave it up all day, people will keep looking at it
- [ ] The wiring diagram for whichever sensor most people chose

**Know in advance:**

- [ ] The three Part 0 failures and their one-line fixes (above)
- [ ] That GPIO5/6 = screen, GPIO9 = BOOT, and the silkscreen disagrees
- [ ] That the relay (#6) and ultrasonic (#39) are the 5 V modules that need
      supervision
