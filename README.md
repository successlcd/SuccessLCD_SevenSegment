# SuccessLCD_SevenSegment

Seven-segment character encoding for LED digits and segment LCDs, as an Arduino library.

It turns characters and numbers into segment patterns and nothing else: it does not talk to any hardware, so it works with whatever drives your digits, whether that is GPIO pins, a shift register, a MAX7219, a TM1637, an HT16K33, an HT1621 or the segment driver in your MCU.

Header only. No dependencies. Works on every architecture.

## Bit order

Every pattern is one byte:

| Bit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Segment | a | b | c | d | e | f | g | decimal point |

`a` is the top bar, `b` and `c` run down the right side, `d` is the bottom bar, `e` and `f` run up the left side and `g` is the middle bar. The digit 2 lights a, b, d, e and g, which is `0x5B`.

The same patterns, drawn out as a chart, are in the SuccessLCD guide to [7-segment fonts and character codes](https://successlcd.com/digital-7-segment-font-lcd/).

## Quick start

```cpp
#include <SuccessLCD_SevenSegment.h>

using SuccessLCD::SevenSegment;

uint8_t frame[4];

void setup() {
  SevenSegment::encodeFixed(-125, 1, frame, 4);  // "-12.5"
  // frame[0] = 0x40, frame[1] = 0x06, frame[2] = 0xDB, frame[3] = 0x6D
  // Send frame[] to your display driver.
}

void loop() {}
```

## Functions

All functions are static members of `SuccessLCD::SevenSegment`.

| Function | What it does |
|---|---|
| `encode(char c)` | Pattern for one character. Returns 0 for a space and for characters that cannot be shown. |
| `canShow(char c)` | True for a space and for every character `encode()` can draw. |
| `encodeDigit(uint8_t value)` | Pattern for 0 to 15 (0-9, A, b, C, d, E, F). |
| `encodeText(text, out, digits)` | Left-aligned text. A `.` sets the decimal point of the digit before it. Returns the digits used. |
| `encodeInt(value, out, digits, leadingZeros)` | Right-aligned signed integer. |
| `encodeFixed(value, decimals, out, digits, leadingZeros)` | Right-aligned fixed-point value, for example tenths of a degree. |
| `encodeHex(value, out, digits)` | Right-aligned hex value, padded with zeros. |
| `remap(pattern, map)` | Moves each segment bit to the position your driver or glass expects. |
| `toMax7219(pattern)` | Pattern in MAX7219 / MAX7221 no-decode bit order. |

`encodeInt()`, `encodeFixed()` and `encodeHex()` return `false` and fill the buffer with minus signs when the value does not fit.

## Characters

| Characters | Notes |
|---|---|
| `0` to `9` | |
| `A b C c d E F G H h I i J L n O o P q r S t U u y` | The other case of a letter maps to the same shape where only one shape exists, so `B` shows as `b`. `C`/`c`, `H`/`h`, `O`/`o` and `U`/`u` are distinct. `I` is drawn like 1, `O` like 0 and `S` like 5. |
| `-` `_` `=` and space | |
| `SEG7_DEGREE` | Degree sign (a, b, f, g), as a constant. |

K, M, V, W, X and Z cannot be shown clearly on seven segments and return 0. Use a 14- or 16-segment digit or a dot-matrix display for full text.

## Driver bit order and segment LCD pin maps

Drivers do not all use the a-to-g bit order, and on a segment LCD the order is set by the glass. `remap()` takes a table of eight destination bits, one for each of a, b, c, d, e, f, g and the decimal point:

```cpp
// MAX7219 no-decode mode: bit 7 = dp, bit 6 = a ... bit 0 = g
const uint8_t MAX7219_ORDER[8] = {6, 5, 4, 3, 2, 1, 0, 7};
uint8_t raw = SevenSegment::remap(SevenSegment::encode('2'), MAX7219_ORDER);  // 0x6D
```

Use `SuccessLCD::SEG_UNUSED` for a segment that is not connected.

On custom segment LCD glass, each digit's segments are spread across the COM and SEG lines in the order that suited the ITO routing, so build the table from the pin map on the LCD drawing. Background reading:

- [Segment LCD design and COM/SEG pin maps](https://successlcd.com/segment-lcd-design-pin-map/)
- [Segment LCD duty and bias](https://successlcd.com/segment-lcd-duty-bias/)
- [7-segment LCD displays: digit heights and which letters each format can show](https://successlcd.com/7-segment-lcd-display/)

## Examples

- `SerialChart`: prints the character table and draws readings as text art in the Serial Monitor. Needs no display.
- `CounterDirectDrive`: counts 0 to F on one LED digit wired to eight pins.

## Testing

The encoding tables and the number formatting are covered by host unit tests in `extras/test/test_host.cpp` (built with g++, C++11). Both examples have been compiled and run on a PC against a stub of the Arduino API. They have not been run on a board by us yet; if you find a problem on your hardware, please open an issue.

## About

Written by the engineering team at [SuccessLCD](https://successlcd.com/), a supplier of custom segment LCDs, monochrome LCD modules and TFT modules for OEM products. If you are turning a seven-segment mock-up into real glass, see [custom segment LCD displays](https://successlcd.com/segment-lcd-display/).

MIT License.
