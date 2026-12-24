// CounterDirectDrive: counts 0 to F on one LED seven-segment digit wired
// straight to eight pins, each through its own series resistor.
//
// SEGMENT_PINS lists the pins for segments a, b, c, d, e, f, g and the
// decimal point, in that order. Set COMMON_ANODE to true for a
// common-anode digit.

#include <SuccessLCD_SevenSegment.h>

using SuccessLCD::SevenSegment;

const uint8_t SEGMENT_PINS[8] = {2, 3, 4, 5, 6, 7, 8, 9};
const bool COMMON_ANODE = false;

uint8_t value = 0;

void writeDigit(uint8_t pattern) {
  for (uint8_t i = 0; i < 8; ++i) {
    const bool on = (pattern & (1U << i)) != 0;
    digitalWrite(SEGMENT_PINS[i], (on != COMMON_ANODE) ? HIGH : LOW);
  }
}

void setup() {
  for (uint8_t i = 0; i < 8; ++i) {
    pinMode(SEGMENT_PINS[i], OUTPUT);
  }
  writeDigit(SuccessLCD::SEG7_BLANK);
}

void loop() {
  uint8_t pattern = SevenSegment::encodeDigit(value);
  if (value & 1) {
    pattern |= SuccessLCD::SEG_DP;  // decimal point on odd values
  }
  writeDigit(pattern);
  value = (value + 1) & 0x0F;
  delay(500);
}
