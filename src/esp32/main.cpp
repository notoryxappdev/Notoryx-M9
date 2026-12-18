// NOTORYX M9 firmware entry point (ESP32-S3, Arduino framework).
//
// Wires the hardware independent core to the M9:
//   keyboard coprocessor -> key processor -> app controller -> framebuffer -> LCD
//   NVS <-> contact store, radio region
//   LR1110 radio <-> MeshCore <-> mesh transport adapter
// The radio starts only when its driver gate allows it and a region has been
// chosen in Settings; until then the status bar shows OFFLINE.

#include <Arduino.h>
#include <Wire.h>

#include <memory>

#include "arduino_buses.h"
#include "m9/app/controller.h"
#include "m9/hw/keyboard_i2c.h"
#include "m9/hw/lcd_st7789.h"
#include "m9/hw/pins.h"
#include "m9/hw/verification.h"
#include "m9/input/event_queue.h"
#include "m9/input/key_processor.h"
#include "m9/storage/contact_store.h"
#include "meshcore_transport.h"
#include "nvs_store.h"

namespace {

using namespace m9;

esp32::NvsStore nvs;
esp32::ArduinoLcdBus lcdBus;
esp32::ArduinoI2cBus keyboardBus(Wire1);

esp32::MeshCoreTransport transport(nvs);
m9::mesh::TransportAdapter meshAdapter(transport);
bool radioAllowed = false;
data::ContactBook contacts(100);
data::MessageHistory history(200);
app::AppController controller(meshAdapter, contacts, history);

std::unique_ptr<gfx::Framebuffer> framebuffer;
std::unique_ptr<hw::St7789Lcd> lcd;
std::unique_ptr<hw::I2cKeyboard> keyboard;
input::KeyProcessor keys;
input::RingQueue<input::RawKey, 32> rawKeys;

std::size_t savedContactCount = 0;
uint32_t lastPersistMs = 0;
uint32_t lastKeyboardProbeMs = 0;

// Set on each rising edge of the keyboard INT line.
volatile bool keyboardEdge = false;
void IRAM_ATTR onKeyboardInt() { keyboardEdge = true; }

void probeKeyboard() {
  lastKeyboardProbeMs = millis();
  if (keyboard->begin()) {
    Serial.printf("[m9] keyboard found at 0x%02X\n", keyboard->address());
  }
}

void startRadio(m9::mesh::Region region) {
  if (!radioAllowed) return;
  if (region == m9::mesh::Region::Unset) {
    transport.stop();
    Serial.println("[m9] radio off: no region chosen (Settings > Radio region)");
    return;
  }
  if (transport.begin(region)) {
    Serial.printf("[m9] radio on: %s, %s\n", m9::mesh::regionName(region), transport.name().c_str());
  }
}

bool gate(const char* name, const char* const* facts, std::size_t n) {
  const bool ok = hw::driverAllowed(facts, n);
  Serial.printf("[m9] %s driver: %s\n", name, ok ? "enabled" : "blocked (unverified hardware facts)");
  return ok;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.printf("[m9] %s %s\n", editionName(kEdition), kFirmwareVersion);

  pinMode(pins::kPeripheralPower, OUTPUT);
  digitalWrite(pins::kPeripheralPower, LOW);  // VEXT on (active low per reference)

  if (nvs.begin()) {
    const auto e = storage::loadContacts(contacts, nvs);
    Serial.printf("[m9] contacts: %s (%u)\n", storage::describe(e), static_cast<unsigned>(contacts.size()));
    savedContactCount = contacts.size();
  } else {
    Serial.println("[m9] NVS unavailable, running without persistence");
  }

  {
    std::vector<std::uint8_t> bytes;
    if (nvs.get(m9::mesh::kRegionKey, bytes)) controller.setRegion(m9::mesh::decodeRegion(bytes));
  }

  if (gate("LCD", hw::kLcdDriverFacts, sizeof(hw::kLcdDriverFacts) / sizeof(hw::kLcdDriverFacts[0]))) {
    framebuffer = std::make_unique<gfx::Framebuffer>(pins::kLcdWidth, pins::kLcdHeight);
    lcdBus.begin();
    lcd = std::make_unique<hw::St7789Lcd>(lcdBus);
    lcd->begin();
  }

  if (gate("keyboard", hw::kKeyboardDriverFacts,
           sizeof(hw::kKeyboardDriverFacts) / sizeof(hw::kKeyboardDriverFacts[0]))) {
    keyboardBus.begin(pins::kKeyboardSda, pins::kKeyboardScl);
    keyboard = std::make_unique<hw::I2cKeyboard>(keyboardBus);
    pinMode(pins::kKeyboardInt, INPUT);
    attachInterrupt(digitalPinToInterrupt(pins::kKeyboardInt), onKeyboardInt, RISING);
    probeKeyboard();
    if (!keyboard->ready()) Serial.println("[m9] keyboard not answering, will keep trying");
  }

  radioAllowed = gate("radio", hw::kRadioDriverFacts, sizeof(hw::kRadioDriverFacts) / sizeof(hw::kRadioDriverFacts[0]));
  startRadio(controller.region());
}

void loop() {
  if (keyboard) {
    if (!keyboard->ready() && millis() - lastKeyboardProbeMs > 1000) probeKeyboard();
    if (keyboardEdge) {
      keyboardEdge = false;  // clear first, so a press during the read is kept
      keyboard->notifyKeyPress();
    }
    input::RawKey raw;
    const uint32_t before = keyboard->keysRead();
    if (keyboard->poll(raw)) rawKeys.push(raw);
#if defined(M9_ALLOW_UNVERIFIED_HW) && M9_ALLOW_UNVERIFIED_HW
    // Bring up only: shows every code, including ones the decoder ignores.
    if (keyboard->keysRead() != before) Serial.printf("[m9] key code 0x%02X\n", keyboard->lastCode());
#else
    (void)before;
#endif
  }
  input::RawKey raw;
  while (rawKeys.pop(raw)) {
    if (auto ev = keys.process(raw)) controller.handleKey(*ev);
  }

  transport.loop();
  m9::mesh::Region region;
  if (controller.takeRegionChange(region)) {
    nvs.put(m9::mesh::kRegionKey, m9::mesh::encodeRegion(region));
    startRadio(region);
  }

  controller.tick(millis() / 1000);

  if (framebuffer && lcd && controller.needsRedraw()) {
    controller.render(*framebuffer);
    lcd->present(*framebuffer);
    controller.drawn();
  }

  // Persist contacts when the set changes, at most every 30 seconds.
  const uint32_t now = millis();
  if (contacts.size() != savedContactCount && now - lastPersistMs > 30000) {
    if (storage::saveContacts(contacts, nvs)) savedContactCount = contacts.size();
    lastPersistMs = now;
  }

  delay(10);
}
