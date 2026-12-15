# MeshCore integration plan

Research from 2026-12-14. Nothing here is implemented or tested on a device.

## Proposed pin

| | |
| --- | --- |
| Project | <https://github.com/meshcore-dev/MeshCore> |
| Tag | `companion-v1.19.0` (2026-12-03) |
| Commit | `a2921870ce519bc05db29e1a8aa6d717ba19624c` |

This release already has a `variants/thinknode_m9` board: LR1110 pins, RF
switch table, TCXO voltage, GPS and display. It does not use the keyboard.

## Licences

| Component | Licence |
| --- | --- |
| MeshCore | MIT |
| ed25519 (bundled in MeshCore) | zlib style |
| RadioLib 7.8.1 | MIT |
| rweather/Crypto | not confirmed, check before a release |
| RTClib, Melopero RV3028, CayenneLPP | not checked; may not be needed |

MIT requires keeping the copyright notice, so releases need a third party
notices file. Meshtastic firmware is GPL: use it for hardware facts only and
do not copy its code.

## Approach

1. Subclass MeshCore's `BaseChatMesh`, which handles contacts, direct
   messages, channels and acknowledgments.
2. Wrap it in a class that implements `mesh::ITransport`, replacing
   `NullTransport` in `src/esp32/main.cpp`.
3. Store the device identity and channels in NVS.

## Things to settle

- MeshCore builds with `espressif32@6.11.0`; this project pins `6.9.0`.
- The radio, LCD and microSD share one SPI bus, so access must be serialized.
- MeshCore defaults to 869.618 MHz, 62.5 kHz, SF8. The region must be set
  before the first transmission.
- `getIRQGpio()` in MeshCore's M9 board returns GPIO 41, which is BUSY. IRQ is
  GPIO 42. This could affect waking from sleep on a packet.
- `ITransport` has no acknowledgment or contact discovery events yet.
- Per Meshtastic, some M9 units shipped with LR1110 firmware `0x0303`, which
  cannot receive 500 kHz LoRa. The default 62.5 kHz is not affected.
