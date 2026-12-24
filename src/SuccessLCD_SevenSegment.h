/*
 * SuccessLCD_SevenSegment
 * Seven-segment character encoding for LED digits and segment LCDs.
 *
 * Bit order of every pattern: bit 0 = a, bit 1 = b, bit 2 = c, bit 3 = d,
 * bit 4 = e, bit 5 = f, bit 6 = g, bit 7 = decimal point.
 *
 * Copyright (c) 2026 Hong Kong Success Intelligence Company Limited
 * MIT License, see LICENSE.
 */
#ifndef SUCCESSLCD_SEVENSEGMENT_H
#define SUCCESSLCD_SEVENSEGMENT_H

#include <stddef.h>
#include <stdint.h>

namespace SuccessLCD {

const uint8_t SEG_A = 0x01;
const uint8_t SEG_B = 0x02;
const uint8_t SEG_C = 0x04;
const uint8_t SEG_D = 0x08;
const uint8_t SEG_E = 0x10;
const uint8_t SEG_F = 0x20;
const uint8_t SEG_G = 0x40;
const uint8_t SEG_DP = 0x80;

const uint8_t SEG7_BLANK = 0x00;
const uint8_t SEG7_MINUS = 0x40;
const uint8_t SEG7_DEGREE = 0x63;
const uint8_t SEG7_ALL = 0x7F;

// Value for a remap() table entry whose segment is not connected.
const uint8_t SEG_UNUSED = 0xFF;

// remap() table for the MAX7219 / MAX7221 in no-decode mode
// (bit 7 = dp, bit 6 = a ... bit 0 = g).
const uint8_t MAP_MAX7219[8] = {6, 5, 4, 3, 2, 1, 0, 7};

class SevenSegment {
public:
  // Pattern for one character. Returns SEG7_BLANK for a space and for
  // characters a seven-segment digit cannot show (K, M, V, W, X, Z and
  // most punctuation). Use canShow() to tell the two cases apart.
  static uint8_t encode(char c) {
    switch (c) {
      case '0': case 'O': return 0x3F;
      case '1': case 'I': return 0x06;
      case '2': return 0x5B;
      case '3': return 0x4F;
      case '4': return 0x66;
      case '5': case 'S': case 's': return 0x6D;
      case '6': return 0x7D;
      case '7': return 0x07;
      case '8': return 0x7F;
      case '9': return 0x6F;
      case 'A': case 'a': return 0x77;
      case 'B': case 'b': return 0x7C;
      case 'C': return 0x39;
      case 'c': return 0x58;
      case 'D': case 'd': return 0x5E;
      case 'E': case 'e': return 0x79;
      case 'F': case 'f': return 0x71;
      case 'G': case 'g': return 0x3D;
      case 'H': return 0x76;
      case 'h': return 0x74;
      case 'i': return 0x10;
      case 'J': case 'j': return 0x1E;
      case 'L': case 'l': return 0x38;
      case 'N': case 'n': return 0x54;
      case 'o': return 0x5C;
      case 'P': case 'p': return 0x73;
      case 'Q': case 'q': return 0x67;
      case 'R': case 'r': return 0x50;
      case 'T': case 't': return 0x78;
      case 'U': return 0x3E;
      case 'u': return 0x1C;
      case 'Y': case 'y': return 0x6E;
      case '-': return 0x40;
      case '_': return 0x08;
      case '=': return 0x48;
      default: return SEG7_BLANK;
    }
  }

  // True for a space and for every character encode() can draw.
  static bool canShow(char c) {
    return c == ' ' || encode(c) != SEG7_BLANK;
  }

  // Pattern for a value 0 to 15 (0-9, A, b, C, d, E, F).
  // Values above 15 return SEG7_BLANK.
  static uint8_t encodeDigit(uint8_t value) {
    if (value < 10) {
      return encode(static_cast<char>('0' + value));
    }
    switch (value) {
      case 10: return 0x77;
      case 11: return 0x7C;
      case 12: return 0x39;
      case 13: return 0x5E;
      case 14: return 0x79;
      case 15: return 0x71;
      default: return SEG7_BLANK;
    }
  }

  // Encodes text into out[0..digits-1], left aligned, and blanks the rest.
  // A '.' sets the decimal point of the digit before it, so "12.5" uses
  // three digits. Returns the number of digits used.
  static uint8_t encodeText(const char *text, uint8_t *out, uint8_t digits) {
    uint8_t pos = 0;
    bool pointFree = false;
    if (text != NULL) {
      for (; *text != '\0'; ++text) {
        if (*text == '.') {
          if (pointFree) {
            out[pos - 1] |= SEG_DP;
            pointFree = false;
            continue;
          }
          if (pos >= digits) {
            break;
          }
          out[pos++] = SEG_DP;
          continue;
        }
        if (pos >= digits) {
          break;
        }
        out[pos++] = encode(*text);
        pointFree = true;
      }
    }
    for (uint8_t i = pos; i < digits; ++i) {
      out[i] = SEG7_BLANK;
    }
    return pos;
  }

  // Right-aligned signed integer. If the value does not fit, every digit
  // is set to a minus sign and the function returns false.
  static bool encodeInt(long value, uint8_t *out, uint8_t digits,
                        bool leadingZeros = false) {
    return encodeFixed(value, 0, out, digits, leadingZeros);
  }

  // Right-aligned fixed-point number: value is the reading multiplied by
  // 10^decimals. encodeFixed(-125, 1, buf, 4) shows "-12.5".
  static bool encodeFixed(long value, uint8_t decimals, uint8_t *out,
                          uint8_t digits, bool leadingZeros = false) {
    const bool negative = value < 0;
    unsigned long magnitude = negative
        ? static_cast<unsigned long>(-(value + 1)) + 1UL
        : static_cast<unsigned long>(value);
    uint8_t pos = digits;
    uint8_t count = 0;
    while (pos > 0 && (magnitude > 0 || count <= decimals)) {
      --pos;
      out[pos] = encodeDigit(static_cast<uint8_t>(magnitude % 10UL));
      magnitude /= 10UL;
      if (decimals > 0 && count == decimals) {
        out[pos] |= SEG_DP;
      }
      ++count;
    }
    bool fits = (magnitude == 0) && (count > decimals);
    if (fits && negative && pos == 0) {
      fits = false;
    }
    if (!fits) {
      for (uint8_t i = 0; i < digits; ++i) {
        out[i] = SEG7_MINUS;
      }
      return false;
    }
    if (leadingZeros) {
      const uint8_t first = negative ? 1 : 0;
      while (pos > first) {
        out[--pos] = 0x3F;
      }
      if (negative) {
        out[--pos] = SEG7_MINUS;
      }
    } else {
      if (negative) {
        out[--pos] = SEG7_MINUS;
      }
      while (pos > 0) {
        out[--pos] = SEG7_BLANK;
      }
    }
    return true;
  }

  // Right-aligned hexadecimal value, padded with zeros. If the value does
  // not fit, every digit is set to a minus sign and the function returns
  // false.
  static bool encodeHex(unsigned long value, uint8_t *out, uint8_t digits) {
    uint8_t pos = digits;
    while (pos > 0) {
      out[--pos] = encodeDigit(static_cast<uint8_t>(value & 0x0FUL));
      value >>= 4;
    }
    if (value != 0 || digits == 0) {
      for (uint8_t i = 0; i < digits; ++i) {
        out[i] = SEG7_MINUS;
      }
      return false;
    }
    return true;
  }

  // Moves each segment bit to the position a driver or a glass pin map
  // expects. map[0] is the destination bit for segment a, map[1] for b,
  // ... map[6] for g and map[7] for the decimal point. Use SEG_UNUSED for
  // a segment that is not connected.
  static uint8_t remap(uint8_t pattern, const uint8_t map[8]) {
    uint8_t result = 0;
    for (uint8_t i = 0; i < 8; ++i) {
      if ((pattern & static_cast<uint8_t>(1U << i)) != 0 && map[i] < 8) {
        result |= static_cast<uint8_t>(1U << map[i]);
      }
    }
    return result;
  }

  // Pattern in MAX7219 / MAX7221 no-decode bit order.
  static uint8_t toMax7219(uint8_t pattern) {
    return remap(pattern, MAP_MAX7219);
  }
};

}  // namespace SuccessLCD

#endif  // SUCCESSLCD_SEVENSEGMENT_H
