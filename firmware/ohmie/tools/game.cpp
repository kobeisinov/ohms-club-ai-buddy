/* ============================================================
 *  game.cpp  --  OHM RUN
 *  a one-hand game for the HC-SR04 + 72x40 OLED
 * ============================================================
 *
 *      pio run -e game --target upload --target monitor   <- play
 *      pio run --target upload --target monitor           <- back to OHMIE
 *
 *  HOW TO PLAY
 *    Hold your hand over the sensor. Closer = OHMIE flies UP,
 *    further = he sinks DOWN. Steer him through the gaps.
 *    Tap BOOT to start, and to try again after you crash.
 *
 *  WHY THIS WORKS AS A GAME
 *    Most sensors in the kit only answer yes/no. The ultrasonic gives you
 *    a *number*, 16 times a second -- so it can be a steering wheel, not
 *    just a button. That's the whole idea here.
 *
 *  TUNING
 *    All the numbers worth playing with are in the block below. Change
 *    one, reflash, see what it does to the feel. That's the fun part.
 * ============================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH  72
#define SCREEN_HEIGHT 40

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#include "../src/sensor_ultrasonic.h"

// ---- pins (same board as OHMIE) -------------------------------------
#define OLED_SDA  5
#define OLED_SCL  6
#define BOOT_PIN  9
#define TRIG_PIN  2
#define ECHO_PIN  3

// ====================================================================
//  TUNING -- change these numbers
// ====================================================================

// The hand range you want to use, in cm. Anything closer than NEAR counts
// as "top of screen", anything past FAR as "bottom". A 25 cm span is
// comfortable; shrink it for twitchier steering.
#define HAND_NEAR_CM   8
#define HAND_FAR_CM    33

// How quickly OHMIE follows your hand. 1.0 = instant (and jittery),
// 0.25 = smooth but laggy. This is what makes the controls feel good.
#define FOLLOW         0.35f

#define GAP_START      17    // gap height in pixels at score 0
#define GAP_MIN        11    // it never gets tighter than this
#define SPEED_START    0.9f  // pixels per frame
#define SPEED_MAX      2.2f
#define SPEED_STEP     0.04f // added each time you clear a wall

#define WALL_W         6
#define WALL_SPACING   34    // pixels between walls
#define PLAYER_X       14
#define PLAYER_R       3

#define FRAME_MS       25    // 40 fps

// ====================================================================

enum State { READY, PLAYING, DEAD };
State state = READY;

struct Wall { float x; int gapY; bool scored; };
Wall walls[3];

float playerY = SCREEN_HEIGHT / 2.0f;
float speed   = SPEED_START;
int   score   = 0;
int   best    = 0;
int   gapH    = GAP_START;

bool tapLatched = false;

// ---- button: polled fast, latched for the next frame ----------------
void pollButton() {
  static bool lastRaw = HIGH, stable = HIGH;
  static uint32_t lastChange = 0;

  bool raw = digitalRead(BOOT_PIN);
  uint32_t t = millis();
  if (raw != lastRaw) { lastChange = t; lastRaw = raw; }

  if ((t - lastChange) > 15 && raw != stable) {
    stable = raw;
    if (stable == LOW) tapLatched = true;   // BOOT is active LOW
  }
}

// ---- where is the player's hand, as a screen row? -------------------
// Returns the y OHMIE should aim for, or -1 if the hand isn't in range.
int handTargetY() {
  int cm = ultrasonicReadCm(TRIG_PIN, ECHO_PIN);
  if (cm < 0) return -1;                       // nothing there
  if (cm < HAND_NEAR_CM) cm = HAND_NEAR_CM;    // clamp into our range
  if (cm > HAND_FAR_CM)  cm = HAND_FAR_CM;

  // Near hand -> small y (top of screen). Leave a player-sized margin at
  // each edge so he can't be steered half off the display.
  int span = HAND_FAR_CM - HAND_NEAR_CM;
  int usable = SCREEN_HEIGHT - 2 * PLAYER_R - 2;
  return PLAYER_R + 1 + (cm - HAND_NEAR_CM) * usable / span;
}

void resetGame() {
  score = 0;
  speed = SPEED_START;
  gapH  = GAP_START;
  playerY = SCREEN_HEIGHT / 2.0f;
  // Space the walls out ahead, starting off the right edge so you get a
  // moment to find your hand position before the first one arrives.
  for (int i = 0; i < 3; i++) {
    walls[i].x = SCREEN_WIDTH + 20 + i * WALL_SPACING;
    walls[i].gapY = random(2, SCREEN_HEIGHT - gapH - 2);
    walls[i].scored = false;
  }
}

void drawPlayer() {
  display.fillCircle(PLAYER_X, (int)playerY, PLAYER_R, SSD1306_WHITE);
  // One black pixel for an eye, so he reads as a face and not a dot.
  display.drawPixel(PLAYER_X + 1, (int)playerY - 1, SSD1306_BLACK);
}

void drawWalls() {
  for (int i = 0; i < 3; i++) {
    int x = (int)walls[i].x;
    if (x > SCREEN_WIDTH || x + WALL_W < 0) continue;
    display.fillRect(x, 0, WALL_W, walls[i].gapY, SSD1306_WHITE);
    int below = walls[i].gapY + gapH;
    display.fillRect(x, below, WALL_W, SCREEN_HEIGHT - below, SSD1306_WHITE);
  }
}

// Text is 6px per character, so 12 characters is the absolute maximum
// that fits across 72 pixels. Centre by measuring the string.
void centreText(const char *s, int y) {
  int w = strlen(s) * 6;
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.print(s);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Ohm's Club :: OHM RUN ===");

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(100000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[oled] not found -- see docs/06-troubleshooting.md");
    while (true) delay(100);
  }
  // Slow while probing, fast once we're talking to the real panel.
  Wire.setClock(800000);
  Serial.println("[oled] ready on SDA=5 SCL=6");

  // Claim BOOT after the display is up -- I2C setup can disturb GPIO9.
  pinMode(BOOT_PIN, INPUT_PULLUP);

  ultrasonicBegin(TRIG_PIN, ECHO_PIN);
  Serial.printf("[game] hand range %d-%d cm\n", HAND_NEAR_CM, HAND_FAR_CM);

  randomSeed(esp_random());
  resetGame();
}

void loop() {
  pollButton();                     // every pass, so no tap is missed

  static uint32_t nextFrame = 0;
  uint32_t now = millis();
  if (nextFrame == 0) nextFrame = now;
  if ((int32_t)(now - nextFrame) < 0) { delay(1); return; }
  nextFrame += FRAME_MS;
  if ((int32_t)(now - nextFrame) > 100) nextFrame = now + FRAME_MS;

  // ---- steering: always live, even on the menu, so you can find your
  // ---- hand position before the walls start coming.
  int target = handTargetY();
  if (target >= 0) playerY += (target - playerY) * FOLLOW;

  // ---- state machine ------------------------------------------------
  if (state == READY) {
    if (tapLatched) { tapLatched = false; resetGame(); state = PLAYING; }
  }
  else if (state == DEAD) {
    if (tapLatched) { tapLatched = false; state = READY; }
  }
  else {  // PLAYING
    tapLatched = false;

    for (int i = 0; i < 3; i++) {
      walls[i].x -= speed;

      // Off the left edge: recycle it to the back of the queue.
      if (walls[i].x + WALL_W < 0) {
        float furthest = 0;
        for (int j = 0; j < 3; j++)
          if (walls[j].x > furthest) furthest = walls[j].x;
        walls[i].x = furthest + WALL_SPACING;
        walls[i].gapY = random(2, SCREEN_HEIGHT - gapH - 2);
        walls[i].scored = false;
      }

      // Cleared it -- score, speed up, tighten the gap a little.
      if (!walls[i].scored && walls[i].x + WALL_W < PLAYER_X - PLAYER_R) {
        walls[i].scored = true;
        score++;
        if (speed < SPEED_MAX) speed += SPEED_STEP;
        if (gapH > GAP_MIN && score % 4 == 0) gapH--;
        Serial.printf("[game] score %d\n", score);
      }

      // Crash? Only test the wall we're actually inside, horizontally.
      int px0 = PLAYER_X - PLAYER_R, px1 = PLAYER_X + PLAYER_R;
      int wx0 = (int)walls[i].x,     wx1 = wx0 + WALL_W;
      if (px1 >= wx0 && px0 <= wx1) {
        int py0 = (int)playerY - PLAYER_R, py1 = (int)playerY + PLAYER_R;
        if (py0 < walls[i].gapY || py1 > walls[i].gapY + gapH) {
          if (score > best) best = score;
          state = DEAD;
          Serial.printf("[game] crashed on %d (best %d)\n", score, best);
        }
      }
    }
  }

  // ---- draw ----------------------------------------------------------
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (state == READY) {
    drawPlayer();
    centreText("OHM RUN", 4);
    centreText(target < 0 ? "SHOW HAND" : "TAP TO GO", 28);
  }
  else if (state == PLAYING) {
    drawWalls();
    drawPlayer();
    // Score sits top-right, away from the player at the left.
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", score);
    display.setCursor(SCREEN_WIDTH - strlen(buf) * 6 - 1, 1);
    display.print(buf);
  }
  else {  // DEAD
    char buf[16];
    centreText("CRASH", 3);
    snprintf(buf, sizeof(buf), "SCORE %d", score);
    centreText(buf, 15);
    snprintf(buf, sizeof(buf), "BEST %d", best);
    centreText(buf, 25);
  }

  display.display();   // the expensive call -- exactly once per frame
}
