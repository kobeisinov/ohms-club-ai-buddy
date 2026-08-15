/* ============================================================
 *  sensors.h  --  where you plug your sensor in
 * ============================================================
 *
 *  THIS IS THE FILE YOU EDIT AT THE WORKSHOP.
 *
 *  The idea: OHMIE reacts to the world. A sensor's job is to answer two
 *  questions each time round the loop:
 *
 *      1. "Is something happening?"   -> senseEvent()
 *      2. "How much?"                 -> senseLevel()  (0..100, optional)
 *
 *  main.cpp calls these and decides how OHMIE should feel. You do not
 *  need to touch main.cpp to add a sensor.
 *
 *  HOW TO ADD YOUR SENSOR (3 steps):
 *
 *    1. Pick a free pin from docs/03-hardware-reference.md.
 *       Good choices: GPIO0, GPIO1, GPIO2, GPIO3, GPIO4, GPIO10.
 *       AVOID: GPIO5 and GPIO6 (the screen), GPIO9 (the BOOT button),
 *              GPIO18/19 (USB).
 *
 *    2. Set SENSOR_KIND and SENSOR_PIN below.
 *
 *    3. If your sensor isn't in the list, add a case to senseEvent().
 *       Ask your AI agent -- docs/04-sensor-catalog.md describes every
 *       module in the kit and which kind each one is.
 * ============================================================
 */

#pragma once
#include <Arduino.h>

// ---- 1. WHAT KIND OF SENSOR DID YOU PLUG IN? -----------------------
//
//   SENSOR_NONE     nothing connected yet (OHMIE just idles) -- default
//   SENSOR_DIGITAL  module has a DO pin that goes LOW when triggered.
//                   Covers MOST of the kit: button, tilt, shock/vibration,
//                   tap, reed switch, IR obstacle, line tracker, flame,
//                   sound (digital out), light (digital out), hall, touch.
//   SENSOR_DIGITAL_ACTIVE_HIGH  same, but goes HIGH when triggered.
//   SENSOR_ANALOG   module has an AO pin. Reads 0..4095, mapped to 0..100.
//                   Covers: LDR/photoresistor, microphone AO, soil moisture,
//                   water level, potentiometer, joystick axis, flame AO.
//
#define SENSOR_KIND   SENSOR_NONE

// ---- 2. WHICH PIN IS IT ON? ----------------------------------------
#define SENSOR_PIN    2

// ---- 3. TUNING ------------------------------------------------------
// For SENSOR_ANALOG: how far above the resting level counts as "an event".
// Raise this if OHMIE reacts to nothing; lower it if he ignores you.
#define SENSOR_THRESHOLD  25

// How long OHMIE stays excited after one trigger, in milliseconds.
#define SENSOR_REACT_MS   2500

// --------------------------------------------------------------------
// You normally don't need to read below this line.
// --------------------------------------------------------------------

#define SENSOR_NONE                0
#define SENSOR_DIGITAL             1
#define SENSOR_DIGITAL_ACTIVE_HIGH 2
#define SENSOR_ANALOG              3

inline void sensorBegin() {
#if SENSOR_KIND == SENSOR_DIGITAL
  pinMode(SENSOR_PIN, INPUT_PULLUP);
  Serial.printf("[sensor] digital (active LOW) on GPIO%d\n", SENSOR_PIN);
#elif SENSOR_KIND == SENSOR_DIGITAL_ACTIVE_HIGH
  pinMode(SENSOR_PIN, INPUT_PULLDOWN);
  Serial.printf("[sensor] digital (active HIGH) on GPIO%d\n", SENSOR_PIN);
#elif SENSOR_KIND == SENSOR_ANALOG
  analogReadResolution(12);
  Serial.printf("[sensor] analog on GPIO%d\n", SENSOR_PIN);
#else
  Serial.println("[sensor] none configured -- edit src/sensors.h to add one");
#endif
}

// Returns 0..100. Meaningless for digital sensors (always 0 or 100).
inline int senseLevel() {
#if SENSOR_KIND == SENSOR_ANALOG
  int raw = analogRead(SENSOR_PIN);
  return (int)((long)raw * 100 / 4095);
#elif SENSOR_KIND == SENSOR_DIGITAL
  return digitalRead(SENSOR_PIN) == LOW ? 100 : 0;
#elif SENSOR_KIND == SENSOR_DIGITAL_ACTIVE_HIGH
  return digitalRead(SENSOR_PIN) == HIGH ? 100 : 0;
#else
  return 0;
#endif
}

// Returns true on the moment something happens (not continuously).
inline bool senseEvent() {
#if SENSOR_KIND == SENSOR_NONE
  return false;
#elif SENSOR_KIND == SENSOR_ANALOG
  // Compare against a slow-moving average of recent readings, so the
  // sensor self-calibrates to the room instead of needing a fixed number.
  static float baseline = -1;
  int level = senseLevel();
  if (baseline < 0) baseline = level;
  bool event = (level - baseline) > SENSOR_THRESHOLD ||
               (baseline - level) > SENSOR_THRESHOLD;
  baseline = baseline * 0.99f + level * 0.01f; // drifts slowly
  return event;
#else
  // Digital: report only the transition into the triggered state,
  // debounced, so holding a button down isn't a thousand events.
  static bool last = false;
  static uint32_t lastChange = 0;
  bool now = senseLevel() > 50;
  if (now != last && (millis() - lastChange) > 40) {
    lastChange = millis();
    last = now;
    return now; // fired only when it BECOMES triggered
  }
  return false;
#endif
}
