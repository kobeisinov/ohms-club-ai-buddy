# 05 · Extending OHMIE

Ideas for after the basics work, roughly easiest first. Each one is
self-contained — pick whatever sounds fun.

**Two rules that will save you pain:**

1. **Make one change at a time and re-flash.** When something breaks you'll
   know exactly what did it.
2. **Get it working, then make it nice.** An ugly version that runs beats an
   elegant one that doesn't compile.

---

## Level 1 · A new expression

Covered in the run sheet, but here it is again as reference. In
`src/ohmie_face.h`:

```cpp
// 1. add to the enum
MOOD_DIZZY,

// 2. add to moodName()
case MOOD_DIZZY: return "dizzy";

// 3. add to drawEyes()
case MOOD_DIZZY:
  display.drawCircle(cx - dx, ey, 2, SSD1306_WHITE);
  display.drawCircle(cx + dx, ey, 2, SSD1306_WHITE);
  break;
```

The drawing tools you have (all from Adafruit_GFX):

```cpp
display.drawPixel(x, y, SSD1306_WHITE);
display.drawLine(x0, y0, x1, y1, SSD1306_WHITE);
display.drawCircle(x, y, r, SSD1306_WHITE);     // outline
display.fillCircle(x, y, r, SSD1306_WHITE);     // solid
display.drawRect(x, y, w, h, SSD1306_WHITE);
display.fillRect(x, y, w, h, SSD1306_WHITE);
display.drawFastHLine(x, y, w, SSD1306_WHITE);  // horizontal line
display.drawFastVLine(x, y, h, SSD1306_WHITE);  // vertical line
```

`SSD1306_BLACK` erases — useful for cutting a shape out of another shape,
which is exactly how OHMIE's omega body is made.

---

## Level 2 · Giving OHMIE a voice

The kit has two buzzers, and they are **not** interchangeable:

| Module | What it is | How to drive it |
|---|---|---|
| **#16 Active buzzer** | One fixed pitch, built-in oscillator | `digitalWrite()` — on or off |
| **#18 Passive buzzer** | Plays any note you want | `tone()` — needs a frequency |

Wire either one: `VCC → V3`, `GND → GD`, `I/O → GPIO3`.

**Active buzzer — a simple beep:**

```cpp
#define BUZZER_PIN 3

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}
```

**Passive buzzer — an actual happy noise:**

```cpp
void happyChirp() {
  tone(BUZZER_PIN, 880, 80);   // A5 for 80ms
  delay(90);
  tone(BUZZER_PIN, 1175, 120); // D6
}
```

⚠️ **Careful with `delay()`.** Anything longer than a few milliseconds inside
`loop()` freezes the animation and makes the button unresponsive. For a beep
that doesn't block, remember when it started and turn it off later:

```cpp
uint32_t beepUntil = 0;

// to start a beep:
digitalWrite(BUZZER_PIN, HIGH);
beepUntil = millis() + 100;

// once per frame in loop():
if (beepUntil && millis() > beepUntil) {
  digitalWrite(BUZZER_PIN, LOW);
  beepUntil = 0;
}
```

---

## Level 3 · A mood light

Use an RGB LED module (**#12** or **#25**) so OHMIE's colour matches his mood.

Wire: `R → GPIO0`, `G → GPIO1`, `B → GPIO2`, and the common pin to `GD`
(common cathode) or `V3` (common anode — then the values are inverted).

```cpp
#define LED_R 0
#define LED_G 1
#define LED_B 2

void setupLed() {
  ledcAttach(LED_R, 5000, 8);   // pin, frequency, 8-bit resolution
  ledcAttach(LED_G, 5000, 8);
  ledcAttach(LED_B, 5000, 8);
}

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  ledcWrite(LED_R, r);
  ledcWrite(LED_G, g);
  ledcWrite(LED_B, b);
}

void colorForMood(OhmieMood m) {
  switch (m) {
    case MOOD_HAPPY:  setColor(0, 200, 60);   break;  // green
    case MOOD_ALERT:  setColor(255, 40, 0);   break;  // red
    case MOOD_SLEEPY: setColor(20, 20, 80);   break;  // dim blue
    default:          setColor(40, 70, 120);  break;  // Ohm blue-ish
  }
}
```

Call `colorForMood(mood)` once per frame in `loop()`.

> **Ohm's Club blue is `#6F9CCB`** = `setColor(0x6F, 0x9C, 0xCB)`. Nice touch
> for the idle colour.

---

## Level 4 · An inner life

This is what turns an animation into a pet. The trick is a value that changes
**slowly on its own**, not just in response to input.

```cpp
int energy = 100;    // 0..100
uint32_t lastTick = 0;

void updateEnergy() {
  if (millis() - lastTick < 1000) return;   // once a second
  lastTick = millis();

  energy -= 1;                              // drains over ~100 seconds
  if (energy < 0) energy = 0;
}
```

Then let it drive behaviour, in `updateBrain()`:

```cpp
if (energy < 20 && !moodUntil) mood = MOOD_SLEEPY;
```

And let petting matter:

```cpp
// in the tap handler
energy += 15;
if (energy > 100) energy = 100;
```

**Now he needs you.** Extensions:

- A **hunger** value that drains faster than energy
- A **bond** counter that only ever goes up
- A mood that requires two things at once: `energy < 30 && lightLevel < 20`
- A rare **`MOOD_EXCITED`** that only appears if you pet him five times in
  ten seconds

---

## Level 5 · Remembering across reboots

Right now everything resets when the board loses power. `Preferences` writes
to flash, which survives:

```cpp
#include <Preferences.h>
Preferences prefs;

void setup() {
  prefs.begin("ohmie", false);
  petCount = prefs.getUInt("pets", 0);   // load, default 0
}

// when something worth remembering happens:
prefs.putUInt("pets", petCount);
```

⚠️ **Don't write every frame.** Flash wears out after many thousands of
writes, and the write itself takes milliseconds and will stutter your
animation. Save on meaningful events only — a new record, or every 10th pet.

---

## Level 6 · Wi-Fi

The chip has Wi-Fi. Leave this until everything else works, because blocking
network calls are the easiest way to make a responsive program feel broken.

Sensible first projects:

- Fetch the weather and give OHMIE a matching mood (rainy = sad)
- Serve a tiny web page showing his current state
- Sync time via NTP so he sleeps at night and wakes in the morning

```cpp
#include <WiFi.h>
WiFi.begin("ssid", "password");
```

**The catch:** `WiFi.begin()` and any HTTP request block for potentially
seconds. Either accept a pause at startup only, or learn `millis()`-based
non-blocking patterns first. Ask your AI agent for "non-blocking HTTP fetch on
ESP32 Arduino" and mention that your `loop()` runs at 40fps.

---

## Ideas worth stealing

- **Dice** — vibration sensor + random number, shows a big digit
- **Reaction timer** — screen flashes, tap BOOT, shows your milliseconds
- **Plant monitor** — soil moisture (#43); OHMIE looks thirsty when it's dry
- **Night light** — photoresistor (#30) + RGB LED, glows in the dark
- **Door alarm** — reed switch (#26) + buzzer, OHMIE looks shocked
- **Pomodoro pet** — 25 minutes of work, then he does a happy dance
- **Mood ring** — analog hall (#34); wave a magnet to change his colour
- **Step counter** — gyroscope (#42), OHMIE gets more energetic as you move

---

## Working with your AI agent

This repo ships an [AGENTS.md](../AGENTS.md) that teaches the agent the pin
map, the panel quirks and the house style. Open the **repo root** (not just the
`src` folder) so it gets picked up.

**Good prompts are specific about the hardware:**

> *"Add a `MOOD_HUNGRY` expression with droopy eyes, and a hunger value that
> drains over 5 minutes. Petting him with BOOT should reset it. Keep the
> animation at 40fps — don't add blocking delays."*

> *"I wired a photoresistor's AO pin to GPIO3. Make OHMIE fall asleep when the
> room goes dark and wake up when the light comes back."*

**Then always ask it to compile before you flash:**

> *"Run `pio run` and fix anything that breaks."*
