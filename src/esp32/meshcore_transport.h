#pragma once
// MeshCore on the ThinkNode M9's LR1110 radio, behind ::mesh::ITransport.
// Device build only.
//
// MeshCore (MIT, see THIRD_PARTY_NOTICES.md) does the mesh work: identity,
// adverts, routing, encryption, the Public channel and acknowledgments.
// This file only adapts it to the NOTORYX core:
//   - the radio stays off until a region is chosen (m9/mesh/region.h)
//   - the device identity is created once and kept in NVS
//   - received messages and adverts are queued for the app to poll
//
// Radio set up follows MeshCore's variants/thinknode_m9 (pins, TCXO voltage,
// RF switch table). None of it has been checked on a physical unit yet.

#include <Arduino.h>
#include <SPI.h>

#include <RadioLib.h>
#include <helpers/AdvertDataHelpers.h>
#include <helpers/ChannelDetails.h>
#include <helpers/ArduinoHelpers.h>
#include <helpers/BaseChatMesh.h>
#include <helpers/SimpleMeshTables.h>
#include <helpers/StaticPoolPacketManager.h>
#include <helpers/radiolib/RadioLibWrappers.h>

#include <cstring>
#include <deque>
#include <string>
#include <vector>

#include "m9/hw/pins.h"
#include "m9/mesh/region.h"
#include "m9/mesh/transport.h"
#include "m9/storage/kv_store.h"
#include "meshcore_target/target.h"

namespace m9::esp32 {

// Shared with MeshCore's companion firmware, so NOTORYX users meet other
// MeshCore users on the same Public channel.
inline constexpr const char* kPublicChannelPsk = "izOH6cXN6mrJ5e26oRXNcg==";
inline constexpr const char* kIdentityKey = "mesh.identity";
inline constexpr std::size_t kInboxLimit = 16;

class NotoryxMesh final : public BaseChatMesh {
 public:
  NotoryxMesh(::mesh::Radio& radio, ::mesh::RNG& rng, ::mesh::RTCClock& rtc, SimpleMeshTables& tables)
      : BaseChatMesh(radio, millis_, rng, rtc, packets_, tables) {}

  std::deque<m9::mesh::IncomingMessage> inbox;
  std::deque<m9::mesh::DiscoveredContact> heard;

  ::mesh::LocalIdentity& identity() { return self_id; }
  uint32_t now() { return getRTCClock()->getCurrentTimeUnique(); }

  void advertise(const char* name) {
    if (::mesh::Packet* pkt = createSelfAdvert(name)) sendFlood(pkt);
  }

 protected:
  void onDiscoveredContact(ContactInfo& contact, bool, uint8_t, const uint8_t*) override {
    m9::mesh::DiscoveredContact c;
    std::memcpy(c.id.key.data(), contact.id.pub_key, c.id.key.size());
    c.name = std::string(contact.name, strnlen(contact.name, sizeof(contact.name)));
    c.lastHeard = contact.last_advert_timestamp;
    push(heard, c);
  }

  ContactInfo* processAck(const uint8_t*) override { return nullptr; }
  void onContactPathUpdated(const ContactInfo&) override {}

  void onMessageRecv(const ContactInfo& from, ::mesh::Packet* pkt, uint32_t timestamp, const char* text) override {
    m9::mesh::IncomingMessage m;
    m9::mesh::ContactId id;
    std::memcpy(id.key.data(), from.id.pub_key, id.key.size());
    m.from = m9::mesh::Conversation::direct(id);
    m.text = text;
    m.timestamp = timestamp;
    m.snr = static_cast<std::int8_t>(pkt->getSNR());
    push(inbox, m);
  }

  void onChannelMessageRecv(const ::mesh::GroupChannel& channel, ::mesh::Packet* pkt, uint32_t timestamp,
                            const char* text) override {
    const int idx = findChannelIdx(channel);
    if (idx < 0) return;
    m9::mesh::IncomingMessage m;
    m.from = m9::mesh::Conversation::onChannel(static_cast<std::uint8_t>(idx));
    m.text = text;  // MeshCore puts "sender: " in front of the text
    m.timestamp = timestamp;
    m.snr = static_cast<std::int8_t>(pkt->getSNR());
    push(inbox, m);
  }

  // Commands, remote CLI, signed room messages and requests are not used yet.
  void onCommandDataRecv(const ContactInfo&, ::mesh::Packet*, uint32_t, const char*) override {}
  void onCLICommandRecv(const ContactInfo&, ::mesh::Packet*, uint32_t, const char*, char* reply) override {
    reply[0] = 0;
  }
  void onSignedMessageRecv(const ContactInfo&, ::mesh::Packet*, uint32_t, const uint8_t*, const char*) override {}
  uint8_t onContactRequest(const ContactInfo&, uint32_t, const uint8_t*, uint8_t, uint8_t*) override { return 0; }
  void onContactResponse(const ContactInfo&, const uint8_t*, uint8_t) override {}
  void onSendTimeout() override {}

  // Same timeouts as MeshCore's companion firmware.
  uint32_t calcFloodTimeoutMillisFor(uint32_t airtime) const override { return 500 + 16.0f * airtime; }
  uint32_t calcDirectTimeoutMillisFor(uint32_t airtime, uint8_t pathLen) const override {
    return 500 + (airtime * 6.0f + 250) * ((pathLen & 63) + 1);
  }

 private:
  template <typename T>
  static void push(std::deque<T>& q, const T& v) {
    if (q.size() >= kInboxLimit) q.pop_front();  // keep the newest
    q.push_back(v);
  }

  ArduinoMillis millis_;
  StaticPoolPacketManager packets_{16};
};

class MeshCoreTransport final : public m9::mesh::ITransport {
 public:
  explicit MeshCoreTransport(storage::IKeyValueStore& store) : store_(store) {}

  // Starts the radio on the region's preset. Returns false, with the radio
  // off, for Region::Unset or when the LR1110 does not answer.
  bool begin(m9::mesh::Region region) {
    m9::mesh::RadioPreset p{};
    if (!m9::mesh::regionPreset(region, p)) return false;
    if (initialised_) {  // region changed, or radio turned back on
      radio_.standby();
      driver_.setParams(p.frequencyMHz, p.bandwidthKHz, p.spreadingFactor, p.codingRate);
      driver_.begin();
      started_ = true;
      mesh_.advertise(name_.c_str());
      return true;
    }

    SPI.begin(pins::kSpiSck, pins::kSpiMiso, pins::kSpiMosi);
    const int status = radio_.begin(p.frequencyMHz, p.bandwidthKHz, p.spreadingFactor, p.codingRate,
                                    RADIOLIB_LR11X0_LORA_SYNC_WORD_PRIVATE, kTxPowerDbm, 16, kTcxoVolts);
    if (status != RADIOLIB_ERR_NONE) {
      Serial.printf("[m9] LR1110 start failed: %d\n", status);
      return false;
    }
    radio_.setCRC(2);
    radio_.explicitHeader();
    radio_.setRfSwitchTable(kRfSwitchDios, kRfSwitchTable);

    rtc_.begin();
    rng_.begin(driver_.getRngSeed());
    loadOrCreateIdentity();
    mesh_.begin();
    mesh_.addChannel("Public", kPublicChannelPsk);
    // After begin, as MeshCore's companion firmware does.
    driver_.setParams(p.frequencyMHz, p.bandwidthKHz, p.spreadingFactor, p.codingRate);
    driver_.setTxPower(kTxPowerDbm);
    initialised_ = started_ = true;
    mesh_.advertise(name_.c_str());
    return true;
  }

  // Region set back to "not set": the radio sleeps and nothing is sent.
  void stop() {
    if (!started_) return;
    driver_.powerOff();
    started_ = false;
  }

  void loop() {
    if (started_) mesh_.loop();
  }

  const std::string& name() const { return name_; }

  bool ready() const override { return started_; }

  bool send(const m9::mesh::OutgoingMessage& msg) override {
    if (!started_) return false;
    const uint32_t ts = mesh_.now();
    if (msg.to.isChannel) {
      ChannelDetails ch;
      if (!mesh_.getChannel(msg.to.channel, ch)) return dropped("unknown channel");
      if (!mesh_.sendGroupMessage(ts, ch.channel, name_.c_str(), msg.text.c_str(),
                                  static_cast<int>(msg.text.size()))) {
        return false;  // no packet free: retry on the next flush
      }
      return true;
    }
    ContactInfo* to = mesh_.lookupContactByPubKey(msg.to.peer.key.data(), PUB_KEY_SIZE);
    if (to == nullptr) to = addContact(msg.to.peer);
    if (to == nullptr) return dropped("contact table full");
    uint32_t ack = 0;
    uint32_t timeout = 0;
    return mesh_.sendMessage(*to, ts, 0, msg.text.c_str(), ack, timeout) != MSG_SEND_FAILED;
  }

  bool poll(m9::mesh::IncomingMessage& out) override { return take(mesh_.inbox, out); }
  bool pollContact(m9::mesh::DiscoveredContact& out) override { return take(mesh_.heard, out); }

 private:
  static constexpr int8_t kTxPowerDbm = 22;  // LORA_TX_POWER in MeshCore's M9 variant
  static constexpr float kTcxoVolts = 3.3f;
  static constexpr uint32_t kRfSwitchDios[Module::RFSWITCH_MAX_PINS] = {
      RADIOLIB_LR11X0_DIO5, RADIOLIB_LR11X0_DIO6, RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC};
  static constexpr Module::RfSwitchMode_t kRfSwitchTable[] = {
      // mode                  DIO5  DIO6
      {LR11x0::MODE_STBY, {LOW, LOW}},  {LR11x0::MODE_RX, {HIGH, LOW}},    {LR11x0::MODE_TX, {HIGH, HIGH}},
      {LR11x0::MODE_TX_HP, {LOW, HIGH}}, {LR11x0::MODE_TX_HF, {LOW, LOW}}, {LR11x0::MODE_GNSS, {LOW, LOW}},
      {LR11x0::MODE_WIFI, {LOW, LOW}},  END_OF_MODE_TABLE,
  };

  template <typename T>
  static bool take(std::deque<T>& q, T& out) {
    if (q.empty()) return false;
    out = q.front();
    q.pop_front();
    return true;
  }

  // A message that can never go out is dropped rather than left blocking
  // the queue. ITransport has no failure report yet, so it is only logged.
  static bool dropped(const char* why) {
    Serial.printf("[m9] message dropped: %s\n", why);
    return true;
  }

  // Contacts kept by NOTORYX survive a restart; MeshCore's table does not.
  // A message to a contact MeshCore has not heard yet goes out by flood.
  ContactInfo* addContact(const m9::mesh::ContactId& id) {
    ContactInfo c;
    std::memset(&c, 0, sizeof(c));
    std::memcpy(c.id.pub_key, id.key.data(), PUB_KEY_SIZE);
    c.type = ADV_TYPE_CHAT;
    c.out_path_len = OUT_PATH_UNKNOWN;
    if (!mesh_.addContact(c)) return nullptr;
    return mesh_.lookupContactByPubKey(id.key.data(), PUB_KEY_SIZE);
  }

  void loadOrCreateIdentity() {
    std::vector<std::uint8_t> bytes;
    if (store_.get(kIdentityKey, bytes) && bytes.size() == PRV_KEY_SIZE + PUB_KEY_SIZE) {
      mesh_.identity().readFrom(bytes.data(), bytes.size());
      Serial.println("[m9] mesh identity loaded");
    } else {
      RadioNoiseListener noise(radio_);
      mesh_.identity() = ::mesh::LocalIdentity(&noise);
      bytes.assign(PRV_KEY_SIZE + PUB_KEY_SIZE, 0);
      const size_t n = mesh_.identity().writeTo(bytes.data(), bytes.size());
      bytes.resize(n);
      const bool saved = n == PRV_KEY_SIZE + PUB_KEY_SIZE && store_.put(kIdentityKey, bytes);
      Serial.printf("[m9] new mesh identity created%s\n", saved ? "" : " (not saved)");
    }
    char hex[9];
    ::mesh::Utils::toHex(hex, mesh_.identity().pub_key, 4);
    name_ = std::string(m9::mesh::kNodeNamePrefix) + hex;  // kNodeNameBytes long
  }

  storage::IKeyValueStore& store_;
  CustomLR1110& radio_ = radio;
  CustomLR1110Wrapper& driver_ = radio_driver;
  ESP32RTCClock rtc_;
  StdRNG rng_;
  SimpleMeshTables tables_;
  NotoryxMesh mesh_{driver_, rng_, rtc_, tables_};
  std::string name_;
  bool initialised_ = false;
  bool started_ = false;
};

}  // namespace m9::esp32
