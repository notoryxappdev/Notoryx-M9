# NOTORYX M9

Independent firmware for the **Elecrow ThinkNode M9**, the ESP32-S3 handheld
with a full keyboard and a 2.4 inch 320 x 240 LCD. It replaces the stock
interface with the NOTORYX **BLACKOUT** interface and comes in two editions:

| Edition | What it is |
| --- | --- |
| **NOTORYX Core** | Messaging, contacts and channels on the mesh |
| **NOTORYX Pro** | Everything in Core plus network diagnostics, repeater admin, signal monitoring, surveys and export |

![BLACKOUT home screen concept](docs/images/blackout-home.svg)

> **Status: pre-alpha.** The application core is built and tested on a
> computer. It has **not** been flashed to a physical M9 yet. MeshCore is
> built in but has never sent or received a packet on real hardware, and the
> keyboard protocol is unconfirmed. Do not flash this to a device you rely on.

## What works today

Everything below is covered by the host test suite (56 tests, run in CI for
both editions), unless it says device build:

- BLACKOUT palette and screens: home, messages, conversation, compose,
  contacts, channels, settings, diagnostics (Pro), about
- Screen navigation and menus, with Pro only screens left out of Core
- Keyboard pipeline: STC8H driver, byte decoder, event queue, Shift and Fn
  layers with one shot and lock
- Message composition with a cursor, and validation (UTF-8, control
  characters, 160 byte limit, 142 on channels to leave room for the sender)
- Send queue that holds messages while the mesh is offline and sends them
  when it comes back
- Incoming messages go into a bounded history with unread counts; unknown
  senders become contacts
- Contact book with persistence through a versioned, checksummed record
  format; damaged records are rejected, never half loaded
- RGB565 framebuffer with dirty region tracking and an ST7789 driver that
  only sends what changed
- ESP32 NVS storage backend
- Radio region setting (Settings > Radio region): not set, USA/Canada or
  EU/UK. The radio stays off until a region is chosen
- Contacts announced on the mesh are added with their names
- Device build: MeshCore (pinned to `companion-v1.19.0`) on the LR1110, with
  the Public channel, direct messages, adverts and an identity kept in NVS.
  Compiles; untested on hardware, so only `_dev` builds turn the radio on
- A hardware verification gate: release builds refuse to start any driver
  that depends on an unverified hardware fact

## What is not done

- Testing MeshCore on a real M9: sending, receiving, region changes
- Delivery confirmations and send failure reports in the UI
- Saving MeshCore's contact table (routes) across restarts; NOTORYX's own
  contact list is saved
- GPS, battery monitoring, microSD, Bluetooth, buzzer
- Confirmation of the keyboard coprocessor protocol, and of the
  LCD init sequence, on a real unit
- Physical device testing and any release

The full checklist is in [docs/roadmap.md](docs/roadmap.md).

## Building

### Host build and tests

Needs CMake 3.16+ and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Pro edition: add `-DM9_EDITION_PRO=ON` to the first command.

### Firmware

Needs [PlatformIO](https://platformio.org).

```bash
pio run -e m9_core
```

| Environment | Edition | Unverified drivers |
| --- | --- | --- |
| `m9_core` | Core | blocked |
| `m9_pro` | Pro | blocked |
| `m9_core_dev` | Core | allowed, for bring up |
| `m9_pro_dev` | Pro | allowed, for bring up |

Release environments currently start with the LCD and keyboard blocked,
because their facts are not verified yet. The serial log says which driver
was blocked and why. Use a `_dev` environment on a bench unit to test them.

## Layout

```
include/m9/
  app/       application controller
  data/      contacts, message history
  gfx/       framebuffer
  hal/       hardware interfaces (display, keyboard, I2C)
  hw/        M9 pins, verification gate, LCD and keyboard drivers
  input/     key events, queue, Shift/Fn processing
  mesh/      payload checks, transport interface, send queue
  storage/   key value interface, record codec, contact persistence
  ui/        palette, layout, font, navigation, menu, composer, screens
src/         implementations; src/esp32 is device only
tests/       host test suite
docs/        hardware facts, architecture, roadmap
```

See [docs/architecture.md](docs/architecture.md) for how the pieces fit and
[docs/hardware.md](docs/hardware.md) for every hardware fact and where it
came from.

## BLACKOUT design

Clean, tactical and monochrome. No blue or orange accents, no cell tower
imagery, no cellular signal bars.

| Name | Hex | Role |
| --- | --- | --- |
| Matte Black | `#080808` | background |
| Tactical Charcoal | `#242424` | surfaces, status bar |
| Gunmetal Gray | `#484848` | borders |
| Industrial Steel | `#888888` | secondary text |
| Frost White | `#E8E8E8` | text, selection |

A test renders the home screen and checks that every pixel is one of these
neutrals.

## Hardware references

- Elecrow ThinkNode M9 hardware repository:
  <https://github.com/Elecrow-RD/ThinkNode_M9_Communication_Terminal_with_Full_Keyboard_2.4inch_LCD>
- MeshCore: <https://meshcore.io>
- Third party licences: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
