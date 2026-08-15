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
//   SENSOR_ULTRASONIC  HC-SR04 distance module. Uses TWO pins, so it has
//                   its own settings below instead of SENSOR_PIN.
//
#define SENSOR_KIND   SENSOR_ULTRASONIC

// ---- 2. WHICH PIN IS IT ON? ----------------------------------------
#define SENSOR_PIN    2

// For SENSOR_ULTRASONIC only -- it needs one pin to chirp and one to listen.
#define SENSOR_TRIG_PIN  2
#define SENSOR_ECHO_PIN  3

// ---- 3. TUNING ------------------------------------------------------
// For SENSOR_ANALOG: how far above the resting level counts as "an event".
// Raise this if OHMIE reacts to nothing; lower it if he ignores you.
#define SENSOR_THRESHOLD  25

// For SENSOR_ULTRASONIC: how close (in cm) something has to get before
// OHMIE notices it, and how far it has to move back before he'll notice
// again. The gap between the two stops him flickering when your hand
// hovers right on the line.
#define SENSOR_NEAR_CM    20
#define SENSOR_FAR_CM     30

// Print every distance reading to the serial monitor. Turn this to 0 once
// the sensor is working -- it's here so you can see it working at all.
#define SENSOR_VERBOSE    1

// How long OHMIE stays excited after one trigger, in milliseconds.
#define SENSOR_REACT_MS   2500

// --------------------------------------------------------------------
// You normally don't need to read below this line.
// --------------------------------------------------------------------

#define SENSOR_NONE                0
#define SENSOR_DIGITAL             1
#define SENSOR_DIGITAL_ACTIVE_HIGH 2
#define SENSOR_ANALOG              3
#define SENSOR_ULTRASONIC          4

#if SENSOR_KIND == SENSOR_ULTRASONIC
#include "sensor_ultrasonic.h"
#endif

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
#elif SENSOR_KIND == SENSOR_ULTRASONIC
  ultrasonicBegin(SENSOR_TRIG_PIN, SENSOR_ECHO_PIN);
  Serial.printf("[sensor] ultrasonic TRIG=GPIO%d ECHO=GPIO%d\n",
                SENSOR_TRIG_PIN, SENSOR_ECHO_PIN);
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
#elif SENSOR_KIND == SENSOR_ULTRASONIC
  // Closer = bigger. Right at the sensor is 100, SENSOR_FAR_CM away is 0,
  // and "nothing in range" is also 0.
  {
    int cm = ultrasonicReadCm(SENSOR_TRIG_PIN, SENSOR_ECHO_PIN);
    if (cm < 0 || cm >= SENSOR_FAR_CM) return 0;
    return 100 - (cm * 100 / SENSOR_FAR_CM);
  }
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
#elif SENSOR_KIND == SENSOR_ULTRASONIC
  int cm = ultrasonicReadCm(SENSOR_TRIG_PIN, SENSOR_ECHO_PIN);

#if SENSOR_VERBOSE
  // Throttled so it's readable, not a waterfall.
  static uint32_t lastPrint = 0;
  if (millis() - lastPrint > 300) {
    lastPrint = millis();
    if (cm < 0) Serial.println("[sensor] distance: nothing in range");
    else        Serial.printf("[sensor] distance: %d cm\n", cm);
  }
#endif

  // Fire once when something ARRIVES inside SENSOR_NEAR_CM. It has to back
  // off past SENSOR_FAR_CM before it can fire again -- otherwise a hand
  // wobbling at exactly 20 cm would retrigger dozens of times a second.
  static bool near = false;
  if (cm < 0) { near = false; return false; }   // out of range = gone away
  if (!near && cm <= SENSOR_NEAR_CM) { near = true; return true; }
  if (near && cm >= SENSOR_FAR_CM)   { near = false; }
  return false;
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
