// Host unit tests: g++ -std=c++11 -Wall -Wextra -I../../src test_host.cpp -o test_host && ./test_host
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "SuccessLCD_SevenSegment.h"

using SuccessLCD::SevenSegment;

static uint8_t fromSegments(const char *segs) {
  uint8_t p = 0;
  for (; *segs; ++segs) {
    if (*segs >= 'a' && *segs <= 'g') p |= static_cast<uint8_t>(1U << (*segs - 'a'));
    if (*segs == '.') p |= 0x80;
  }
  return p;
}

static void expectBuf(const uint8_t *buf, const char *text, uint8_t digits) {
  uint8_t ref[16];
  SevenSegment::encodeText(text, ref, digits);
  if (memcmp(buf, ref, digits) != 0) {
    printf("FAIL expected \"%s\"\n", text);
    assert(false);
  }
}

int main() {
  // Character table, checked against explicit segment lists.
  struct { char c; const char *segs; } table[] = {
    {'0', "abcdef"}, {'1', "bc"}, {'2', "abdeg"}, {'3', "abcdg"}, {'4', "bcfg"},
    {'5', "acdfg"}, {'6', "acdefg"}, {'7', "abc"}, {'8', "abcdefg"}, {'9', "abcdfg"},
    {'A', "abcefg"}, {'b', "cdefg"}, {'C', "adef"}, {'c', "deg"}, {'d', "bcdeg"},
    {'E', "adefg"}, {'F', "aefg"}, {'G', "acdef"}, {'H', "bcefg"}, {'h', "cefg"},
    {'I', "bc"}, {'i', "e"}, {'J', "bcde"}, {'L', "def"}, {'n', "ceg"},
    {'O', "abcdef"}, {'o', "cdeg"}, {'P', "abefg"}, {'q', "abcfg"}, {'r', "eg"},
    {'S', "acdfg"}, {'t', "defg"}, {'U', "bcdef"}, {'u', "cde"}, {'y', "bcdfg"},
    {'-', "g"}, {'_', "d"}, {'=', "dg"}, {' ', ""},
  };
  for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); ++i) {
    assert(SevenSegment::encode(table[i].c) == fromSegments(table[i].segs));
    assert(SevenSegment::canShow(table[i].c));
  }
  // Published hex codes.
  const uint8_t digitsHex[16] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,
                                 0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71};
  for (uint8_t v = 0; v < 16; ++v) assert(SevenSegment::encodeDigit(v) == digitsHex[v]);
  assert(SevenSegment::encodeDigit(16) == 0);
  assert(SevenSegment::encode('H') == 0x76 && SevenSegment::encode('L') == 0x38);
  assert(SevenSegment::encode('o') == 0x5C && SevenSegment::encode('P') == 0x73);
  assert(SevenSegment::encode('r') == 0x50 && SevenSegment::encode('U') == 0x3E);
  assert(SuccessLCD::SEG7_DEGREE == fromSegments("abfg"));
  // Letters that cannot be shown.
  const char *bad = "KMVWXZkmvwxz!?";
  for (const char *p = bad; *p; ++p) {
    assert(SevenSegment::encode(*p) == 0);
    assert(!SevenSegment::canShow(*p));
  }

  uint8_t buf[8];
  // Text with decimal points.
  assert(SevenSegment::encodeText("12.5", buf, 4) == 3);
  assert(buf[0] == 0x06 && buf[1] == (0x5B | 0x80) && buf[2] == 0x6D && buf[3] == 0);
  assert(SevenSegment::encodeText(".5", buf, 4) == 2);
  assert(buf[0] == 0x80 && buf[1] == 0x6D);
  assert(SevenSegment::encodeText("1..", buf, 4) == 2);
  assert(buf[0] == (0x06 | 0x80) && buf[1] == 0x80);
  assert(SevenSegment::encodeText("1234.", buf, 4) == 4);
  assert(buf[3] == (0x66 | 0x80));
  assert(SevenSegment::encodeText("12345", buf, 4) == 4);
  assert(buf[3] == 0x66);
  assert(SevenSegment::encodeText(NULL, buf, 4) == 0 && buf[0] == 0 && buf[3] == 0);
  assert(SevenSegment::encodeText("Err", buf, 4) == 3);
  assert(buf[0] == 0x79 && buf[1] == 0x50 && buf[2] == 0x50);

  // Integers.
  assert(SevenSegment::encodeInt(0, buf, 4));        expectBuf(buf, "   0", 4);
  assert(SevenSegment::encodeInt(42, buf, 4));       expectBuf(buf, "  42", 4);
  assert(SevenSegment::encodeInt(9999, buf, 4));     expectBuf(buf, "9999", 4);
  assert(!SevenSegment::encodeInt(10000, buf, 4));   expectBuf(buf, "----", 4);
  assert(SevenSegment::encodeInt(-42, buf, 4));      expectBuf(buf, " -42", 4);
  assert(SevenSegment::encodeInt(-999, buf, 4));     expectBuf(buf, "-999", 4);
  assert(!SevenSegment::encodeInt(-1000, buf, 4));   expectBuf(buf, "----", 4);
  assert(SevenSegment::encodeInt(42, buf, 4, true)); expectBuf(buf, "0042", 4);
  assert(SevenSegment::encodeInt(-42, buf, 4, true)); expectBuf(buf, "-042", 4);
  assert(SevenSegment::encodeInt(7, buf, 1));        expectBuf(buf, "7", 1);
  assert(!SevenSegment::encodeInt(-7, buf, 1));      expectBuf(buf, "-", 1);
  assert(!SevenSegment::encodeInt(5, buf, 0));
  assert(!SevenSegment::encodeInt(LONG_MIN, buf, 8));
  assert(SevenSegment::encodeInt(-9999999L, buf, 8)); expectBuf(buf, "-9999999", 8);

  // Fixed point.
  assert(SevenSegment::encodeFixed(-125, 1, buf, 4)); expectBuf(buf, "-12.5", 4);
  assert(SevenSegment::encodeFixed(5, 2, buf, 4));    expectBuf(buf, " 0.05", 4);
  assert(SevenSegment::encodeFixed(0, 1, buf, 4));    expectBuf(buf, "  0.0", 4);
  assert(SevenSegment::encodeFixed(2345, 2, buf, 4)); expectBuf(buf, "23.45", 4);
  assert(!SevenSegment::encodeFixed(5, 4, buf, 4));   expectBuf(buf, "----", 4);
  assert(SevenSegment::encodeFixed(5, 3, buf, 4));    expectBuf(buf, "0.005", 4);
  assert(!SevenSegment::encodeFixed(-5, 3, buf, 4));  expectBuf(buf, "----", 4);
  assert(SevenSegment::encodeFixed(-5, 1, buf, 4, true)); expectBuf(buf, "-00.5", 4);

  // Hex.
  assert(SevenSegment::encodeHex(0x1AFUL, buf, 4));   expectBuf(buf, "01AF", 4);
  assert(SevenSegment::encodeHex(0xBEEFUL, buf, 4));  expectBuf(buf, "bEEF", 4);
  assert(!SevenSegment::encodeHex(0x10000UL, buf, 4)); expectBuf(buf, "----", 4);

  // Remap.
  assert(SevenSegment::toMax7219(0x01) == 0x40);  // a
  assert(SevenSegment::toMax7219(0x40) == 0x01);  // g
  assert(SevenSegment::toMax7219(0x80) == 0x80);  // dp
  assert(SevenSegment::toMax7219(0x3F) == 0x7E);  // 0
  assert(SevenSegment::toMax7219(0x06) == 0x30);  // 1
  const uint8_t dropDp[8] = {0, 1, 2, 3, 4, 5, 6, SuccessLCD::SEG_UNUSED};
  assert(SevenSegment::remap(0xFF, dropDp) == 0x7F);
  const uint8_t identity[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  for (int p = 0; p < 256; ++p) assert(SevenSegment::remap(static_cast<uint8_t>(p), identity) == p);

  printf("all tests passed\n");
  return 0;
}
