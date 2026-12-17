# ThinkNode M9 hardware facts

Every driver depends on facts about the board. Each fact has a status, and
the same list lives in code in `include/m9/hw/verification.h`, where the
firmware uses it to decide which drivers may start.

| Status | Meaning |
| --- | --- |
| Verified | Confirmed on a physical M9 or in Elecrow's schematic |
| From reference | Taken from another project's working board support |
| Unverified | An assumption; release builds will not rely on it |

Nothing is marked Verified yet: no physical unit has been tested.

## Main parts

| Part | Detail | Status |
| --- | --- | --- |
| MCU | ESP32-S3, 16 MB flash, octal PSRAM | From reference |
| Display | ST7789, 320 x 240 landscape, SPI | From reference |
| Radio | Semtech LR1110, TCXO 3.3 V, DIO as RF switch | From reference |
| Keyboard | Separate coprocessor on its own I2C bus | From reference |
| GPS | Quectel L76K | From reference |
| RTC | PCF8563 at I2C 0x51 | From reference |
| Storage | microSD on the shared SPI bus | From reference |

## Pins

Source: the ThinkNode M9 variant in MeshCore (`variants/thinknode_m9`).

| Function | GPIO |
| --- | --- |
| SPI SCK / MOSI / MISO | 40 / 47 / 38 |
| LCD CS / DC / RST / TE | 16 / 15 / 14 / 19 |
| LCD backlight (active low) | 17 |
| LoRa CS / RST / BUSY / IRQ | 39 / 45 / 41 / 42 |
| Keyboard SDA / SCL / INT | 20 / 21 / 12 |
| Keyboard LED | 46 |
| I2C SDA / SCL (RTC, sensors) | 7 / 6 |
| GPS TX / RX / EN / RESET / PPS | 3 / 2 / 11 / 5 / 4 |
| Buzzer | 9 |
| Battery sense | 13 |
| microSD CS | 48 |
| Peripheral power (VEXT, active low) | 18 |

## Open questions

These block a release build from enabling the matching driver.

1. **Keyboard coprocessor address** (`kbd.address`). The driver tries
   `0x6C` (V1), then `0x6D` (V2). From reference, see "Keyboard findings".
2. **Keyboard protocol** (`kbd.protocol`). The driver waits for a rising
   edge on GPIO 12, then reads the key code from register `0x01`. The register
   needs a check on a real unit; a `_dev` build logs every code it reads. All
   decoding is isolated in `decodeKeyboardByte()`.
3. **Key legends** for the Fn layer. The current mapping is a placeholder.
4. **LCD init sequence** (`lcd.init`). Generic ST7789 sequence with
   inversion on and landscape MADCTL `0x60`. Rotation and inversion need a
   check on the panel.
5. **Flash partitions and PSRAM mode** on the shipping unit.
6. **Factory firmware recovery**: how to restore the stock image.

When a fact is confirmed, change its status in `verification.h` and record
the evidence here.

## Keyboard findings

Source: Meshtastic's ThinkNode M9 support, commit `2c64d7eca7e2`, read on
2026-12-14. The driver follows it, but it is not checked on a
physical unit.

- The coprocessor is an STC8H at I2C `0x6C` on board V1 and `0x6D` on V2.
- GPIO 12 idles low and rises when a key is pressed.
- The key code is read from register `0x01`. Meshtastic's header and comments
  say `0x05`, but its code reads `0x01`. Check this first on a real unit.
- Writing a big endian millisecond value to register `0x03` sets the long
  press time (Meshtastic uses 700).
- Printable keys arrive as ASCII. Arrows are `0xB4` left, `0xB5` up, `0xB6`
  down, `0xB7` right; `0x0D` enter, `0x08` delete.
- Special keys: `0x81` mute, `0x82` home, `0x83` time, `0x84` flashlight and
  GPS, `0x85` FM, `0x86` FM long press, `0x87` preset, `0x88` invalid, `0x89`
  delete long press.
- There is no Escape key, so the driver uses Home (`0x82`) as "back".
- Meshtastic handles no separate Shift or Fn codes, so the coprocessor
  probably applies those itself. Our Shift and Fn layers may be unused.
- The GPS enable pin (GPIO 11) is active low on V1 and active high on V2.
