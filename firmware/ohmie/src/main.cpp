/* ============================================================
 *  OHMIE  --  the Ohm's Club AI buddy
 *  ohmsclub · hardware workshop
 * ============================================================
 *
 *  Board : ESP32-C3 (4MB flash) with an onboard 0.42" 72x40 OLED
 *  Screen: SSD1306 over I2C -- SDA = GPIO5, SCL = GPIO6
 *  Button: BOOT = GPIO9 (the only button you can read from code)
 *
 *  WHAT THIS PROGRAM DOES
 *    1. Plays a short intro: the Ohm's Club mark appears, then the
 *       omega "wakes up" and becomes OHMIE, your buddy.
 *    2. OHMIE lives on screen with a mood that changes over time.
 *    3. Tap BOOT to step him through his moods. Hold BOOT to put him to
 *       sleep / wake him. An arrow points at the button until you find it.
 *    4. If you wire up a sensor (see src/sensors.h) he reacts to it.
 *
 *  WHERE TO MAKE CHANGES
 *    src/sensors.h     <- add your sensor here (workshop part 3)
 *    src/ohmie_face.h  <- change how he looks / add expressions
 *    BUDDY_NAME below  <- name your buddy
 *
 *  Full instructions: ../../docs/00-START-HERE.md
 * ============================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH  72
#define SCREEN_HEIGHT 40

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#include "logo_bitmaps.h"
#include "ohmie_face.h"
#include "sensors.h"

// ---- name your buddy ------------------------------------------------
#define BUDDY_NAME "OHMIE"

// ---- pins -----------------------------------------------------------
// These are correct for the Ohm's Club workshop board. The scan below
// double-checks them anyway, so a different board still works.
#define OLED_SDA 5
#define OLED_SCL 6
#define BOOT_PIN 9

bool foundDisplay = false;

// ====================================================================
//  Display bring-up
// ====================================================================

bool i2cProbe(int8_t sda, int8_t scl, uint8_t addr) {
  Wire.end();
  Wire.begin(sda, scl);
  Wire.setClock(100000);
  Wire.setTimeOut(5);
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

bool startDisplayOn(int8_t sda, int8_t scl, uint8_t addr) {
  if (!i2cProbe(sda, scl, addr)) return false;
  if (!display.begin(SSD1306_SWITCHCAPVCC, addr)) return false;
  // Probing runs slow on purpose (a wrong pin should fail fast). Now
  // that we're talking to the real panel, speed the bus up -- a full
  // frame is ~360 bytes, which is ~32ms at 100kHz but only ~4ms here.
  Wire.setClock(800000);
  Wire.setTimeOut(50);
  Serial.printf("[oled] ready on SDA=%d SCL=%d addr=0x%02X\n", sda, scl, addr);
  return true;
}

bool findDisplay() {
  // The known-good wiring for this board comes first.
  if (startDisplayOn(OLED_SDA, OLED_SCL, 0x3C)) return true;
  if (startDisplayOn(OLED_SDA, OLED_SCL, 0x3D)) return true;

  Serial.println("[oled] not on the expected pins -- scanning everything...");
  const int8_t pins[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 20, 21};
  const size_t n = sizeof(pins) / sizeof(pins[0]);
  for (size_t i = 0; i < n; i++)
    for (size_t j = 0; j < n; j++) {
      if (i == j) continue;
      if (startDisplayOn(pins[i], pins[j], 0x3C)) return true;
      if (startDisplayOn(pins[i], pins[j], 0x3D)) return true;
    }

  Serial.println("[oled] NO DISPLAY FOUND.");
  Serial.println("       See docs/06-troubleshooting.md");
  return false;
}

// ====================================================================
//  Button -- debounced, polled fast, latched for the next frame
// ====================================================================

bool tapLatched = false;
bool holdLatched = false;

void pollButton() {
  static bool lastRaw = HIGH, stable = HIGH;
  static uint32_t lastChange = 0, pressedAt = 0;
  static bool holdFired = false;

  bool raw = digitalRead(BOOT_PIN);
  uint32_t t = millis();
  if (raw != lastRaw) { lastChange = t; lastRaw = raw; }

  if ((t - lastChange) > 15 && raw != stable) {
    stable = raw;
    if (stable == LOW) {            // pressed (BOOT is active-low)
      pressedAt = t;
      holdFired = false;
    } else {                        // released
      if (!holdFired && (t - pressedAt) < 700) tapLatched = true;
    }
  }
  // long-press fires while still held down
  if (stable == LOW && !holdFired && (t - pressedAt) >= 700) {
    holdFired = true;
    holdLatched = true;
  }
}

// ====================================================================
//  Small drawing helpers
// ====================================================================

void printCentered(const char *s, int y) {
  display.setCursor((SCREEN_WIDTH - (int)strlen(s) * 6) / 2, y);
  display.print(s);
}

void drawCenteredBitmap(const unsigned char *bmp, int w, int h, int yOff = 0) {
  display.drawBitmap((SCREEN_WIDTH - w) / 2, (SCREEN_HEIGHT - h) / 2 + yOff,
                     bmp, w, h, SSD1306_WHITE);
}

// ====================================================================
//  THE INTRO
//  The Ohm's Club mark appears, the omega wakes up, and OHMIE is born.
// ====================================================================

void introLogo() {
  // Wipe the Ω's mark in from the left, like it's being drawn.
  for (int w = 0; w <= OHMSICON_W; w += 3) {
    display.clearDisplay();
    drawCenteredBitmap(ohmsIcon, OHMSICON_W, OHMSICON_H, -2);
    // mask off everything to the right of the wipe edge
    int x0 = (SCREEN_WIDTH - OHMSICON_W) / 2 + w;
    display.fillRect(x0, 0, SCREEN_WIDTH - x0, SCREEN_HEIGHT, SSD1306_BLACK);
    display.display();
    delay(18);
  }
  delay(450);
}

void introWordmark() {
  display.clearDisplay();
  drawCenteredBitmap(ohmsWordmark, OHMSWORDMARK_W, OHMSWORDMARK_H, 0);
  display.display();
  delay(1100);

  // blink the wordmark out
  for (int i = 0; i < 2; i++) {
    display.clearDisplay(); display.display(); delay(90);
    display.clearDisplay();
    drawCenteredBitmap(ohmsWordmark, OHMSWORDMARK_W, OHMSWORDMARK_H, 0);
    display.display(); delay(120);
  }
}

void introWakeUp() {
  // The omega grows into OHMIE: arch first, then the antenna sparks,
  // then the eyes open. This is the "logo becomes a pet" moment.
  const int cx = SCREEN_WIDTH / 2, cy = 18;

  for (int r = 3; r <= OHMIE_R; r++) {
    display.clearDisplay();
    display.fillCircle(cx, cy, r, SSD1306_WHITE);
    display.fillCircle(cx, cy, r - OHMIE_THICK, SSD1306_BLACK);
    int gapW = (r * 85) / 100;
    display.fillRect(cx - gapW / 2, cy + r / 2, gapW, r + 2, SSD1306_BLACK);
    display.display();
    delay(45);
  }

  // antenna sparks to life
  for (int i = 0; i < 3; i++) {
    display.clearDisplay();
    drawOhmie(cx, cy, MOOD_SLEEPY, 0, false);
    if (i % 2 == 0) {
      display.drawCircle(cx, cy - OHMIE_R - 4, 3, SSD1306_WHITE);
      display.drawCircle(cx, cy - OHMIE_R - 4, 5, SSD1306_WHITE);
    }
    display.display();
    delay(140);
  }

  // eyes open
  display.clearDisplay(); drawOhmie(cx, cy, MOOD_SLEEPY,  0, false); display.display(); delay(200);
  display.clearDisplay(); drawOhmie(cx, cy, MOOD_CURIOUS, 0, false); display.display(); delay(300);
  display.clearDisplay(); drawOhmie(cx, cy, MOOD_HAPPY,   0, false); display.display(); delay(500);
}

void introName() {
  const int cx = SCREEN_WIDTH / 2;
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // type the name out one letter at a time
  for (size_t n = 1; n <= strlen(BUDDY_NAME); n++) {
    display.clearDisplay();
    drawOhmie(cx, 15, MOOD_HAPPY, 0, false);
    char partial[16] = {0};
    strncpy(partial, BUDDY_NAME, n);
    printCentered(partial, 31);
    display.display();
    delay(110);
  }
  delay(700);

  display.clearDisplay();
  drawOhmie(cx, 15, MOOD_HAPPY, 0, false);
  printCentered("hello!", 31);
  display.display();
  delay(900);
}

void playIntro() {
  Serial.println("[intro] Ohm's Club -> " BUDDY_NAME);
  introLogo();
  introWordmark();
  introWakeUp();
  introName();
}

// ====================================================================
//  OHMIE's little brain
// ====================================================================

// How long a mood you picked with the button sticks before he drifts back
// to idle on his own. Turn this up if moods feel like they vanish too fast.
#define MOOD_HOLD_MS 6000

// The "press boot" prompt shows until the button is first pressed, then
// comes back after this long with nobody touching him.
#define CTA_IDLE_MS 20000

OhmieMood mood = MOOD_IDLE;
uint32_t moodUntil = 0;      // when a temporary mood expires
uint32_t lastInteraction = 0;
bool asleep = false;
uint32_t petCount = 0;

OhmieMood manualMood = MOOD_IDLE;  // how far tap-cycling has got
bool ctaDismissed = false;         // has BOOT ever been pressed?

// Show a mood for a while, then drift back to idle on its own.
void setMood(OhmieMood m, uint32_t holdMs) {
  mood = m;
  moodUntil = millis() + holdMs;
  Serial.printf("[mood] %s\n", moodName(m));
}

void updateBrain() {
  uint32_t now = millis();

  if (asleep) {
    mood = MOOD_SLEEPY;
    return;
  }

  // a temporary mood wearing off
  if (moodUntil && now > moodUntil) {
    moodUntil = 0;
    mood = MOOD_IDLE;
  }

  // bored after a while alone -> gets sleepy, then dozes off
  uint32_t alone = now - lastInteraction;
  if (!moodUntil) {
    if (alone > 60000)      mood = MOOD_SLEEPY;
    else if (alone > 25000) mood = MOOD_THINKING;
    else                    mood = MOOD_IDLE;
  }
}

// ====================================================================

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Ohm's Club :: " BUDDY_NAME " ===");

  // IMPORTANT: the fallback scan may briefly reconfigure GPIO9, which is
  // also the BOOT button. Claim the pin AFTER the display is up.
  foundDisplay = findDisplay();
  pinMode(BOOT_PIN, INPUT_PULLUP);

  sensorBegin();

  if (foundDisplay) playIntro();

  lastInteraction = millis();
}

void loop() {
  pollButton();                   // polled every pass so no tap is missed

  if (!foundDisplay) {            // keep trying, in case it was unplugged
    static uint32_t retry = 0;
    if (millis() - retry > 2000) {
      retry = millis();
      foundDisplay = findDisplay();
      pinMode(BOOT_PIN, INPUT_PULLUP);
      if (foundDisplay) playIntro();
    }
    delay(50);
    return;
  }

  // ---- fixed 25ms frame (40fps), steady regardless of draw time ----
  static uint32_t nextFrame = 0;
  uint32_t now = millis();
  if (nextFrame == 0) nextFrame = now;
  if ((int32_t)(now - nextFrame) < 0) { delay(1); return; }
  nextFrame += 25;
  if ((int32_t)(now - nextFrame) > 100) nextFrame = now + 25;

  // ---- react to the world ------------------------------------------
  if (tapLatched) {
    tapLatched = false;
    lastInteraction = now;
    ctaDismissed = true;
    if (asleep) {
      // A tap while he's asleep just wakes him -- it doesn't also burn a
      // mood step, or you'd never see the one you woke him into.
      asleep = false;
      setMood(MOOD_CURIOUS, 1500);
      Serial.println("[wake] good morning");
    } else {
      petCount++;
      // Step to the next feeling. This is the button "controlling" him:
      // idle -> happy -> sleepy -> curious -> thinking -> alert -> idle...
      // Starting from idle means your first tap still lands on happy.
      manualMood = (OhmieMood)((manualMood + 1) % MOOD_COUNT);
      setMood(manualMood, MOOD_HOLD_MS);
      Serial.printf("[pet] petted %lu times\n", (unsigned long)petCount);
    }
  }

  if (holdLatched) {
    holdLatched = false;
    lastInteraction = now;
    ctaDismissed = true;
    asleep = !asleep;
    Serial.printf("[sleep] %s\n", asleep ? "going to sleep" : "waking up");
    if (!asleep) setMood(MOOD_CURIOUS, 1500);
  }

  if (!asleep && senseEvent()) {
    lastInteraction = now;
    setMood(MOOD_ALERT, SENSOR_REACT_MS);
    Serial.printf("[sensor] event! level=%d\n", senseLevel());
  }

  updateBrain();

  // ---- draw ---------------------------------------------------------
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  drawOhmie(SCREEN_WIDTH / 2, 17, mood, now, !asleep);

  // Nudge people toward the button they can't see from the screen: until
  // BOOT has ever been pressed, and again once he's been left alone.
  bool showCta = !ctaDismissed || (now - lastInteraction) > CTA_IDLE_MS;

  if (asleep) {
    // little z's drifting up
    // These own the top-right corner, which is also where the CTA arrow
    // goes -- so the sleep screen wins and the arrow stays hidden here.
    for (int i = 0; i < 3; i++) {
      if (((now / 500) % 4) > (uint32_t)i)
        display.setCursor(52 + i * 4, 12 - i * 5), display.print("z");
    }
  } else if (showCta) {
    drawPressBootCta(now);
  } else {
    printCentered(moodName(mood), 32);
  }

  display.display();
}
