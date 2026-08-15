/* ============================================================
 *  pinscan.cpp  --  "what is actually connected to my pins?"
 * ============================================================
 *
 *  This is a DIAGNOSTIC, not part of OHMIE. Flash it when a sensor
 *  seems dead and you want to know whether the board can see it at all.
 *
 *      pio run -e pinscan --target upload --target monitor   <- scan
 *      pio run --target upload --target monitor              <- back to OHMIE
 *
 *  HOW IT DECIDES WHAT'S ON A PIN
 *
 *  The ESP32 has tiny resistors inside it that can gently tug a pin up to
 *  3.3 V or down to 0 V. We read each pin twice -- once tugged up, once
 *  tugged down -- and compare:
 *
 *    * The reading FOLLOWS the tug   -> nothing out there. The pin is
 *                                       floating, i.e. that wire isn't
 *                                       connected, or the module has no power.
 *    * The reading IGNORES the tug   -> something outside is holding the pin,
 *                                       and it's stronger than our little
 *                                       resistor. That's a real connection.
 *
 *  A wire that is plugged in but idle usually shows as DRIVEN LOW, because
 *  most modules rest with their output at ground.
 * ============================================================
 */

#include <Arduino.h>

// Every pin you're allowed to use on this board. Deliberately missing:
// GPIO5/6 (the OLED), GPIO9 (BOOT button), GPIO18/19 (USB -- probing those
// would drop your serial connection mid-scan).
static const uint8_t PINS[]     = { 0, 1, 2, 3, 4, 7, 8, 10, 20, 21 };
static const bool    IS_ADC[]   = { 1, 1, 1, 1, 1, 0, 0,  0,  0,  0 };
static const uint8_t PIN_COUNT  = sizeof(PINS);

// How long to let a pin settle after switching its internal resistor.
// Stray capacitance in the breadboard needs a moment to charge.
#define SETTLE_US  400

#define SCAN_EVERY_MS 1000

void setup() {
  Serial.begin(115200);
  delay(400);
  analogReadResolution(12);

  Serial.println("\n=== Ohm's Club :: PIN SCAN ===");
  Serial.println("floating = nothing connected (or module unpowered)");
  Serial.println("driven   = a wire is really there");
  Serial.println("Touch or unplug a wire and watch which line changes.\n");
}

void loop() {
  static uint32_t next = 0;
  if (millis() < next) { delay(5); return; }
  next = millis() + SCAN_EVERY_MS;

  Serial.println("---- pin scan ----------------------------");

  for (uint8_t i = 0; i < PIN_COUNT; i++) {
    uint8_t p = PINS[i];

    // Read it twice: tugged up, then tugged down.
    pinMode(p, INPUT_PULLUP);
    delayMicroseconds(SETTLE_US);
    bool up = digitalRead(p);

    pinMode(p, INPUT_PULLDOWN);
    delayMicroseconds(SETTLE_US);
    bool down = digitalRead(p);

    const char *verdict;
    if (up == HIGH && down == LOW)        verdict = "floating  (nothing connected)";
    else if (up == LOW && down == LOW)    verdict = "DRIVEN LOW   <- something is here";
    else if (up == HIGH && down == HIGH)  verdict = "DRIVEN HIGH  <- something is here";
    else                                  verdict = "unstable (changing fast?)";

    if (IS_ADC[i]) {
      // Let go of the internal resistors first, or we'd be measuring our
      // own tug instead of whatever is out there.
      pinMode(p, INPUT);
      delayMicroseconds(SETTLE_US);
      int raw = analogRead(p);
      Serial.printf("  GPIO%-2d  %-30s  analog %4d (%d mV)\n",
                    p, verdict, raw, raw * 3300 / 4095);
    } else {
      Serial.printf("  GPIO%-2d  %-30s\n", p, verdict);
    }

    pinMode(p, INPUT);   // leave it neutral for the next pass
  }

  Serial.println();
}
