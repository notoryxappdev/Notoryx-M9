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

1. **Keyboard coprocessor address** (`kbd.address`). Assumed `0x5F`. Needs an
   I2C scan on a real unit.
2. **Keyboard protocol** (`kbd.protocol`). Assumed one byte per key press,
   `0x00` when idle, arrows as `0xB4` to `0xB7`. Needs a logic analyzer
   capture. All protocol details are isolated in `decodeKeyboardByte()`.
3. **Key legends** for the Fn layer. The current mapping is a placeholder.
4. **LCD init sequence** (`lcd.init`). Generic ST7789 sequence with
   inversion on and landscape MADCTL `0x60`. Rotation and inversion need a
   check on the panel.
5. **Flash partitions and PSRAM mode** on the shipping unit.
6. **Factory firmware recovery**: how to restore the stock image.

When a fact is confirmed, change its status in `verification.h` and record
the evidence here.
