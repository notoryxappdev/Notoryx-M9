# Architecture

The firmware is split so that almost everything runs and is tested on a
normal computer. Only `src/esp32` touches Arduino or ESP-IDF.

```
 keyboard coprocessor          LR1110 radio (future MeshCore)
        |  I2C                         |
  hw::I2cKeyboard                mesh::ITransport
        |  RawKey                      |
  input::RingQueue            mesh::TransportAdapter  (validated send queue)
        |                              |
  input::KeyProcessor  --KeyEvent-->  app::AppController  <-- data::ContactBook
                                       |      |              data::MessageHistory
                                       |      +--> storage::saveContacts --> IKeyValueStore (NVS)
                                       v
                               ui screens draw into gfx::Framebuffer
                                       |
                               hw::St7789Lcd  (sends only the dirty region)
                                       |  SPI
                                     LCD
```

## Rules the code follows

- **Interfaces at every hardware edge.** `hal::II2CBus`, `hal::IDisplayBus`,
  `hal::IKeyboard`, `mesh::ITransport` and `storage::IKeyValueStore` each
  have a fake in `tests/fakes.h`.
- **No pretending.** The device build uses `mesh::NullTransport`, which is
  never ready, until native MeshCore is wired in. Messages wait in the queue
  and the status bar says OFFLINE.
- **Hardware gate.** A driver only starts when its facts pass
  `hw::driverAllowed()`. Unknown fact ids block, so a typo cannot open it.
- **Storage never half loads.** Records carry magic, version, type, length
  and CRC-32. A bad record is reported and the in-memory data is left as it
  was.
- **Editions at build time.** `NOTORYX_EDITION_PRO` selects Pro. Pro only
  screens are filtered out of Core menus and refused by the navigator.
- **Bounded memory.** Queues, history, contacts and the navigation stack all
  have fixed limits.

## Component map

The original development history had 31 pull requests. This table shows
where each piece lives now.

| # | Component | Location |
| --- | --- | --- |
| 1 | Firmware foundation, CMake, CI | `CMakeLists.txt`, `.github/workflows/ci.yml` |
| 2 | Keyboard and display abstraction | `include/m9/hal/` |
| 3 | BLACKOUT screen navigation | `include/m9/ui/navigation.h` |
| 4 | Mesh transport interface | `include/m9/mesh/transport.h` |
| 5 | Hardware and navigation contract tests | `tests/test_foundation.cpp`, `tests/test_app.cpp` |
| 6 | Core and Pro editions | `include/m9/edition.h` |
| 7 | Message payload validation | `include/m9/mesh/payload.h` |
| 8 | Hardware verification docs | `docs/hardware.md` |
| 9 | ESP32-S3 builds for Core and Pro | `platformio.ini` |
| 10 | Keyboard event queue | `include/m9/input/event_queue.h` |
| 11 | BLACKOUT palette | `include/m9/ui/palette.h` |
| 12 | Send validation and connection checks | `include/m9/mesh/send_check.h` |
| 13 | Framebuffer | `include/m9/gfx/framebuffer.h` |
| 14 | In-memory contacts | `include/m9/data/contacts.h` |
| 15 | Keyboard event processing | `include/m9/input/key_processor.h` |
| 16 | Storage serialization | `include/m9/storage/codec.h` |
| 17 | Layout and display boundaries | `include/m9/ui/layout.h` |
| 18 | Bounded message history | `include/m9/data/history.h` |
| 19 | Persistent storage interface | `include/m9/storage/kv_store.h` |
| 20 | BLACKOUT home screen | `src/ui/home_screen.cpp` |
| 21 | Message composition | `include/m9/ui/composer.h` |
| 22 | Mesh transport adapter | `include/m9/mesh/transport_adapter.h` |
| 23 | Application controller | `src/app/controller.cpp` |
| 24 | Menu selection | `include/m9/ui/menu.h` |
| 25 | Hardware verification gate | `include/m9/hw/verification.h` |
| 26 | ESP32 NVS backend | `src/esp32/nvs_store.h` |
| 27 | README and BLACKOUT concept | `README.md`, `docs/images/` |
| 28 | Keyboard bus and decoder | `include/m9/hw/keyboard_i2c.h` |
| 29 | LCD adapter | `include/m9/hw/lcd_st7789.h` |
| 30 | Contact identifier persistence | `src/storage/contact_store.cpp` |
| 31 | Incoming messages into history | `AppController::tick()` |
