/* ============================================================
 *  sensor_ultrasonic.h  --  HC-SR04 distance driver
 * ============================================================
 *
 *  You don't need to edit this file. Set SENSOR_KIND to
 *  SENSOR_ULTRASONIC in sensors.h and tune the numbers there.
 *
 *  HOW THE MODULE WORKS
 *
 *  The two silver cans are a tiny speaker and a tiny microphone.
 *  Measuring a distance is three steps:
 *
 *    1. We pulse TRIG high for 10 microseconds. That tells the module
 *       "go".
 *    2. The module chirps 8 clicks of ultrasound -- too high for you to
 *       hear -- and then holds ECHO high.
 *    3. ECHO drops back to low the moment the echo returns. So the
 *       *length* of that high pulse is how long the sound was flying.
 *
 *  Sound travels ~343 m/s, which is ~29 microseconds per centimetre. The
 *  pulse covers the distance twice (there and back), so:
 *
 *      centimetres = microseconds / 29 / 2  =  microseconds / 58
 *
 *  That 58 is the only magic number here, and now it isn't magic.
 * ============================================================
 */

#pragma once
#include <Arduino.h>

// If no echo comes back within this long, there's nothing in range.
// 12000 us of flight time is about 2 metres -- plenty for a desk pet, and
// short enough that a missed reading doesn't stall the animation.
#define ULTRA_TIMEOUT_US   12000

// The datasheet asks for at least 60 ms between chirps, so the echo of the
// last one has died away before we listen again. We draw at 40fps (every
// 25 ms), so we simply reuse the previous reading in between.
#define ULTRA_GAP_MS       60

inline void ultrasonicBegin(uint8_t trigPin, uint8_t echoPin) {
  pinMode(trigPin, OUTPUT);
  digitalWrite(trigPin, LOW);   // resting state: silent
  pinMode(echoPin, INPUT);
}

// Returns distance in centimetres, or -1 when nothing is in range.
// Safe to call as often as you like -- it paces itself internally.
inline int ultrasonicReadCm(uint8_t trigPin, uint8_t echoPin) {
  static uint32_t lastPing = 0;
  static int lastCm = -1;

  if (lastPing != 0 && (millis() - lastPing) < ULTRA_GAP_MS) return lastCm;
  lastPing = millis();

  // The 10 us "go" pulse, with a clean low in front of it.
  digitalWrite(trigPin, LOW);
  delayMicroseconds(3);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // pulseIn waits for ECHO to go high, then times how long it stays high.
  // It returns 0 if that never happens before the timeout.
  uint32_t us = pulseIn(echoPin, HIGH, ULTRA_TIMEOUT_US);
  lastCm = (us == 0) ? -1 : (int)(us / 58);
  return lastCm;
}
