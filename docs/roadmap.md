# Roadmap

Where development resumes, in order:

1. Flash a `_dev` build to a bench M9 and confirm the open hardware facts in
   [hardware.md](hardware.md)
2. Test MeshCore on the bench M9: adverts, Public channel and direct
   messages against a second MeshCore device
3. First physically tested Core alpha
4. Pro features

## Hardware integration

- [ ] Verify official Elecrow hardware documentation
- [ ] Verify ESP32-S3 board configuration
- [ ] Verify keyboard coprocessor protocol
- [x] I2C keyboard reader and decoder (protocol assumed, gated)
- [ ] Confirm Shift, Fn and symbol key legends
- [x] LCD controller driver (init sequence unverified, gated)
- [x] Display brightness and backlight control
- [x] LoRa radio driver (MeshCore LR1110 wrapper, untested, gated)
- [ ] GPS/GNSS support
- [ ] Battery monitoring and charging indicators
- [ ] microSD support
- [ ] USB connectivity
- [ ] Buzzer and notifications
- [ ] Verify flash partitions and PSRAM configuration
- [ ] Verify factory firmware recovery

## BLACKOUT user interface

- [x] Graphical home screen
- [x] Status bar (battery shows `--%` until monitoring exists)
- [x] Conversation screens
- [x] Contact list
- [x] Channel list (Public only for now)
- [ ] Settings screen that changes settings
- [ ] Keyboard shortcuts
- [x] Scrolling in lists and menus
- [x] Unread indicators
- [ ] Startup and splash screen
- [ ] Display sleep and wake on inactivity
- [ ] Real device screenshots

## MeshCore integration

- [x] Select and pin a MeshCore revision ([meshcore.md](meshcore.md))
- [x] Review upstream licensing ([THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md))
- [x] Native MeshCore protocol (builds; untested on hardware)
- [x] Radio connected to MeshCore (untested on hardware)
- [x] Direct messages (untested on hardware)
- [x] Channel messages, Public only (untested on hardware)
- [x] Contact discovery (adverts; untested on hardware)
- [ ] Message acknowledgments
- [ ] Retry handling
- [ ] Repeater discovery
- [ ] Network configuration
- [x] Regional radio settings (USA/Canada, EU/UK)
- [ ] Encryption and interoperability checks

## Persistent data and reliability

- [x] Contact records
- [ ] Message history
- [ ] Channel configuration
- [ ] Device identity and settings
- [x] Record versioning (migration code still to write)
- [x] Corrupted data detection
- [ ] Backup and restore
- [ ] Crash recovery and watchdog
- [ ] Memory and battery tuning

## NOTORYX Pro

- [x] Diagnostics screen (basic counters)
- [ ] Repeater administration
- [ ] Signal strength, SNR and RSSI
- [ ] Network topology
- [ ] Coverage mapping and GPS surveys
- [ ] Offline maps
- [ ] Network logging
- [ ] CSV and GPX export
- [ ] Advanced radio configuration
- [ ] NOTORYX ecosystem integration

## Testing and release

- [x] Automated host tests in CI for both editions
- [x] Firmware build artifacts from CI
- [ ] Physical keyboard and LCD tests
- [ ] Live mesh tests
- [ ] Power cycle persistence tests
- [ ] Battery endurance and long run stability
- [ ] Interoperability tests
- [ ] Checksums and safe install instructions
- [ ] Recovery procedure
- [ ] Core alpha, Pro alpha, betas, release candidates, 1.0.0
