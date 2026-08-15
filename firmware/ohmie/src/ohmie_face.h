/* ============================================================
 *  ohmie_face.h  --  how OHMIE is drawn
 * ============================================================
 *
 *  OHMIE is the Ohm's Club omega mark (the "Ω" in Ω's) turned into a
 *  little creature:
 *
 *        .           <- the apostrophe from "Ohm's" became an antenna
 *        |
 *      #####
 *     ##   ##
 *     ##   ##        <- the omega arch is the head/body
 *     ## o o ##      <- eyes live inside the arch
 *     ##     ##
 *    ###     ###
 *   ####     ####    <- the omega's own feet, kept as his feet
 *
 *  Nothing here is a bitmap. Everything is drawn with Adafruit_GFX
 *  primitives (circles / rectangles), which means you can change his
 *  size, position and expression with numbers instead of redrawing art.
 *  That's on purpose -- it makes him easy for workshop participants
 *  (and their AI agents) to modify.
 *
 *  The one function you'll use most:
 *      drawOhmie(cx, cy, mood, frameCounter)
 * ============================================================
 */

#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Every feeling OHMIE can have. Add your own to the end of this list,
// then add a matching `case` in drawEyes() below.
enum OhmieMood {
  MOOD_IDLE = 0,   // calm, round eyes
  MOOD_HAPPY,      // ^ ^ eyes -- use when something good happened
  MOOD_SLEEPY,     // half-closed eyes, drifting
  MOOD_CURIOUS,    // one eye wide, one small -- "huh?"
  MOOD_THINKING,   // eyes look up, dots above the head
  MOOD_ALERT,      // wide eyes -- a sensor just tripped
  MOOD_COUNT
};

// Human-readable names, handy for Serial output and for showing the
// current mood on screen.
inline const char *moodName(OhmieMood m) {
  switch (m) {
    case MOOD_IDLE:     return "idle";
    case MOOD_HAPPY:    return "happy";
    case MOOD_SLEEPY:   return "sleepy";
    case MOOD_CURIOUS:  return "curious";
    case MOOD_THINKING: return "thinking";
    case MOOD_ALERT:    return "alert";
    default:            return "?";
  }
}

// ---- geometry ------------------------------------------------------
// Tweak these to change how OHMIE is built. OHMIE_R is his overall size.
#define OHMIE_R      11   // radius of the omega arch
#define OHMIE_THICK   3   // how thick the arch stroke is
#define OHMIE_EYE_DX  5   // horizontal distance from center to each eye

// Drawn on `display`, which main.cpp declares.
extern Adafruit_SSD1306 display;

// ---- eyes ----------------------------------------------------------
// Draws just the eyes, centered on (cx, ey). Split out from the body so
// adding a new expression means editing only this function.
inline void drawEyes(int cx, int ey, OhmieMood mood, bool blinking) {
  const int dx = OHMIE_EYE_DX;

  if (blinking) { // a blink overrides whatever mood is active
    display.drawFastHLine(cx - dx - 2, ey, 5, SSD1306_WHITE);
    display.drawFastHLine(cx + dx - 2, ey, 5, SSD1306_WHITE);
    return;
  }

  switch (mood) {
    case MOOD_HAPPY:
      // two little carets: ^ ^
      for (int i = 0; i < 3; i++) {
        display.drawPixel(cx - dx - 2 + i, ey + 2 - i, SSD1306_WHITE);
        display.drawPixel(cx - dx + 2 - i, ey + 2 - i, SSD1306_WHITE);
        display.drawPixel(cx + dx - 2 + i, ey + 2 - i, SSD1306_WHITE);
        display.drawPixel(cx + dx + 2 - i, ey + 2 - i, SSD1306_WHITE);
      }
      break;

    case MOOD_SLEEPY:
      display.drawFastHLine(cx - dx - 2, ey + 1, 5, SSD1306_WHITE);
      display.drawFastHLine(cx + dx - 2, ey + 1, 5, SSD1306_WHITE);
      display.drawPixel(cx - dx - 2, ey, SSD1306_WHITE);
      display.drawPixel(cx + dx + 2, ey, SSD1306_WHITE);
      break;

    case MOOD_CURIOUS:
      display.fillCircle(cx - dx, ey, 2, SSD1306_WHITE);
      display.fillCircle(cx + dx, ey, 1, SSD1306_WHITE);
      break;

    case MOOD_THINKING:
      // pupils rolled upward
      display.fillCircle(cx - dx, ey - 1, 2, SSD1306_WHITE);
      display.fillCircle(cx + dx, ey - 1, 2, SSD1306_WHITE);
      break;

    case MOOD_ALERT:
      display.fillCircle(cx - dx, ey, 3, SSD1306_WHITE);
      display.fillCircle(cx + dx, ey, 3, SSD1306_WHITE);
      display.drawPixel(cx - dx, ey, SSD1306_BLACK);
      display.drawPixel(cx + dx, ey, SSD1306_BLACK);
      break;

    case MOOD_IDLE:
    default:
      display.fillCircle(cx - dx, ey, 2, SSD1306_WHITE);
      display.fillCircle(cx + dx, ey, 2, SSD1306_WHITE);
      break;
  }
}

// ---- the whole creature --------------------------------------------
// cx, cy  : where his head sits
// mood    : one of OhmieMood
// t       : millis(), used for blinking and small idle motion
//
// Set `bob` false if you're placing him in a fixed layout and don't want
// him drifting up and down.
inline void drawOhmie(int cx, int cy, OhmieMood mood, uint32_t t, bool bob = true) {
  // gentle breathing motion so he never looks frozen
  int dy = 0;
  if (bob) dy = (int)(sinf(t / 700.0f) * 1.5f);
  cy += dy;

  // blink about every 3s (not while asleep -- his eyes are already shut)
  bool blinking = (mood != MOOD_SLEEPY) && ((t % 3000) < 140);

  // --- the omega arch -----------------------------------------------
  // Draw a filled disc, hollow it out to make a ring, then cut away the
  // bottom middle. What's left is the Ω shape.
  display.fillCircle(cx, cy, OHMIE_R, SSD1306_WHITE);
  display.fillCircle(cx, cy, OHMIE_R - OHMIE_THICK, SSD1306_BLACK);
  int gapW = (OHMIE_R * 85) / 100;
  display.fillRect(cx - gapW / 2, cy + OHMIE_R / 2, gapW, OHMIE_R + 2, SSD1306_BLACK);

  // --- feet ----------------------------------------------------------
  const int footW = 8, footH = 3;
  int fy = cy + OHMIE_R - 1;
  display.fillRect(cx - OHMIE_R - 2, fy, footW, footH, SSD1306_WHITE);
  display.fillRect(cx + OHMIE_R + 2 - footW, fy, footW, footH, SSD1306_WHITE);

  // --- antenna (the apostrophe of "Ohm's") ---------------------------
  display.drawFastVLine(cx, cy - OHMIE_R - 3, 3, SSD1306_WHITE);
  display.fillCircle(cx, cy - OHMIE_R - 4, 1, SSD1306_WHITE);

  // --- face ----------------------------------------------------------
  drawEyes(cx, cy - 1, mood, blinking);

  // thinking bubbles float above the antenna
  if (mood == MOOD_THINKING) {
    for (int i = 0; i < 3; i++) {
      if (((t / 300) % 4) > (uint32_t)i) {
        display.fillCircle(cx + 8 + i * 4, cy - OHMIE_R - 4 - i * 2, 1, SSD1306_WHITE);
      }
    }
  }
}

// ---- "press boot" call-to-action ------------------------------------
// A diagonal arrow in the top-right corner, pointing up and out at where
// the BOOT button physically sits, plus a caption on the bottom line.
//
// Why the top-right is safe: OHMIE's arch only reaches x = cx + OHMIE_R,
// which is 47 on this screen, and his widest extra (the THINKING bubbles)
// stops at x = 54. Nothing here is drawn left of x = 56.
//
// The one place it DOES clash is the sleep animation -- those z's live in
// this same corner -- so main.cpp doesn't call this while he's asleep.
//
// t is millis(). It drives a 1px shuffle toward the corner, which catches
// the eye without a blocking delay().
inline void drawPressBootCta(uint32_t t) {
  const int n = ((t / 400) % 2) ? 1 : 0;   // 0 or 1, twice a second
  const int tipX = 69 + n, tipY = 2 - n;

  // The shaft is drawn twice, one pixel apart, so it reads as a stroke
  // instead of a hairline on a screen this small.
  display.drawLine(56 + n, 13 - n, 64 + n, 6 - n, SSD1306_WHITE);
  display.drawLine(56 + n, 14 - n, 64 + n, 7 - n, SSD1306_WHITE);

  // solid head at the top-right end
  display.fillTriangle(tipX, tipY,
                       tipX - 3, tipY + 7,
                       tipX - 8, tipY + 2, SSD1306_WHITE);

  // Caption goes on the bottom text line -- the same line the mood name
  // normally uses. 10 characters x 6px = 60px, centered in 72.
  display.setCursor((SCREEN_WIDTH - 10 * 6) / 2, 32);
  display.print("press boot");
}
