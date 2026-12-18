# MeshCore integration

Research from 2026-12-14; first integration 2026-12-18. The firmware builds
with MeshCore, but **nothing here has been run on a device yet**.

## Pin

| | |
| --- | --- |
| Project | <https://github.com/meshcore-dev/MeshCore> |
| Tag | `companion-v1.19.0` (2026-12-03) |
| Commit | `a2921870ce519bc05db29e1a8aa6d717ba19624c` |

The commit is pinned in `platformio.ini`. Change it only together with this
file, `lib/ed25519` and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## How it is wired

| Piece | Where |
| --- | --- |
| Region presets, codec, Settings row | `include/m9/mesh/region.h`, `src/app/controller.cpp` (host tested) |
| Contacts heard on the mesh | `ITransport::pollContact`, added to the contact book (host tested) |
| M9 board, LR1110 radio objects | `src/esp32/meshcore_target.cpp`, `src/esp32/meshcore_target/target.h` |
| MeshCore `BaseChatMesh` subclass and `ITransport` | `src/esp32/meshcore_transport.h` |
| Start, stop, region changes | `src/esp32/main.cpp` |

- **Radio gate:** the radio driver needs `lora.pins`, `lora.rf` and
  `lora.stack`. `lora.stack` is Unverified, so only `_dev` builds start the
  radio.
- **Region:** the radio stays off until a region is chosen in Settings. The
  choice is saved in NVS (`radio.region`) and applied straight away;
  choosing "not set" again puts the radio to sleep.
- **Identity:** a key pair is made from radio noise on first start and kept
  in NVS (`mesh.identity`). The node advertises as `NOTORYX-` plus the first
  four bytes of its public key, once at start and after each region change.
- **Public channel:** same key as MeshCore's companion firmware, so NOTORYX
  shares the Public channel with other MeshCore users.
- **Direct messages:** sent to MeshCore's contact for that key. A contact
  MeshCore has not heard since start up (NOTORYX's own list survives a
  restart, MeshCore's does not) is added and reached by flood.
- **`board.begin()` is not called:** MeshCore's ESP32 board would start
  `Wire` on the default pins, one of which is the M9's buzzer.
- **IRQ:** NOTORYX's board returns GPIO 42 as the radio IRQ. MeshCore's M9
  board returns 41, which is BUSY.

## Radio presets

| Region | Frequency | Bandwidth | SF | CR | Source |
| --- | --- | --- | --- | --- | --- |
| USA/Canada | 910.525 MHz | 62.5 kHz | 7 | 5 | MeshCore FAQ "USA/Canada (Recommended)" |
| EU/UK | 869.618 MHz | 62.5 kHz | 8 | 8 | MeshCore firmware defaults |

Transmit power is 22 dBm, from MeshCore's M9 variant.

There is an open discussion in the MeshCore project about whether 62.5 kHz
LoRa meets FCC part 15.247 in the US. Check local rules before
transmitting.

## Build notes

- MeshCore is used as a PlatformIO library. Its helper sources include
  `target.h` and refer to `board`, `radio_driver` and `sensors`, which
  NOTORYX provides in `src/esp32/meshcore_target`.
- MeshCore keeps ed25519 in its own `lib/` folder, which PlatformIO does not
  build for a dependency, so a copy is in `lib/ed25519`.
- `LORA_SF=8` is defined only so MeshCore's headers compile; the LR1110
  wrapper reads the spreading factor from the radio.
- MeshCore's own builds use `espressif32@6.11.0`; NOTORYX stays on `6.9.0`,
  which compiles. Revisit if the radio misbehaves.
- `lib_ldf_mode = deep+` is needed so RTClib finds Adafruit BusIO.

## Still to do

- Run it on a bench M9 against a second MeshCore device: adverts, Public
  channel both ways, direct messages both ways, region change while running
- Save MeshCore's contacts (paths) and channels across restarts
- Acknowledgments and send failures in the UI (`ITransport` has no events
  for them yet; MeshCore's `processAck` is ignored)
- Periodic adverts, device name setting, more channels
- The radio, LCD and microSD share one SPI bus. The main loop is single
  threaded and both drivers use SPI transactions, which should be enough;
  confirm on hardware
- Per Meshtastic, some M9 units shipped with LR1110 firmware `0x0303`,
  which cannot receive 500 kHz LoRa. The 62.5 kHz presets are not affected
