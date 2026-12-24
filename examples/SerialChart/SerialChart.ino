// SerialChart: prints the seven-segment character table and draws readings
// as text art. No display needed. Open the Serial Monitor at 115200 baud.

#include <SuccessLCD_SevenSegment.h>

using SuccessLCD::SevenSegment;

const uint8_t DIGITS = 4;
uint8_t frame[DIGITS];
long reading = -125;  // tenths of a unit: -12.5

void printPattern(uint8_t pattern) {
  Serial.print(F("0x"));
  if (pattern < 0x10) {
    Serial.print('0');
  }
  Serial.print(pattern, HEX);
}

// Draws the digits on three text rows:  _
//                                      |_|
//                                      |_|.
void drawFrame(const uint8_t *patterns, uint8_t digits) {
  for (uint8_t row = 0; row < 3; ++row) {
    for (uint8_t i = 0; i < digits; ++i) {
      const uint8_t p = patterns[i];
      if (row == 0) {
        Serial.print(' ');
        Serial.print((p & SuccessLCD::SEG_A) ? '_' : ' ');
        Serial.print(' ');
      } else if (row == 1) {
        Serial.print((p & SuccessLCD::SEG_F) ? '|' : ' ');
        Serial.print((p & SuccessLCD::SEG_G) ? '_' : ' ');
        Serial.print((p & SuccessLCD::SEG_B) ? '|' : ' ');
      } else {
        Serial.print((p & SuccessLCD::SEG_E) ? '|' : ' ');
        Serial.print((p & SuccessLCD::SEG_D) ? '_' : ' ');
        Serial.print((p & SuccessLCD::SEG_C) ? '|' : ' ');
      }
      Serial.print((row == 2 && (p & SuccessLCD::SEG_DP)) ? '.' : ' ');
    }
    Serial.println();
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {
  }

  Serial.println(F("Character  Pattern (bit 0 = a ... bit 6 = g)"));
  const char chart[] = "0123456789AbCdEFHLoPrU-";
  for (uint8_t i = 0; chart[i] != '\0'; ++i) {
    Serial.print(chart[i]);
    Serial.print(F("          "));
    printPattern(SevenSegment::encode(chart[i]));
    Serial.println();
  }

  Serial.println(F("Text \"Err\":"));
  SevenSegment::encodeText("Err", frame, DIGITS);
  drawFrame(frame, DIGITS);

  Serial.println(F("Hex 0x1AF:"));
  SevenSegment::encodeHex(0x1AF, frame, DIGITS);
  drawFrame(frame, DIGITS);
}

void loop() {
  // One decimal place, right aligned. Shows ---- when the value no longer fits.
  SevenSegment::encodeFixed(reading, 1, frame, DIGITS);
  drawFrame(frame, DIGITS);
  reading += 25;
  if (reading > 10500) {
    reading = -125;
  }
  delay(1000);
}
