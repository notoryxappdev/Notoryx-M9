// Radio region presets and the Settings row that chooses one.

#include <string>

#include "fakes.h"
#include "m9/app/controller.h"
#include "m9/mesh/region.h"
#include "test_framework.h"

using namespace m9;
using input::KeyCode;
using input::KeyEvent;
using ui::ScreenId;

namespace {
KeyEvent key(KeyCode c) { return KeyEvent{c, 0}; }

struct Rig {
  m9test::FakeTransport transport;
  mesh::TransportAdapter adapter{transport};
  data::ContactBook contacts{10};
  data::MessageHistory history{50};
  app::AppController app{adapter, contacts, history, Edition::Core};

  void openSettings() {
    for (int i = 0; i < 16 && app.menu().current()->target != ScreenId::Settings; ++i) {
      app.handleKey(key(KeyCode::Down));
    }
    app.handleKey(key(KeyCode::Enter));
  }
};
}  // namespace

TEST(region_unset_has_no_preset) {
  mesh::RadioPreset p{};
  CHECK(!mesh::regionPreset(mesh::Region::Unset, p));
}

TEST(region_presets_match_meshcore_values) {
  mesh::RadioPreset us{};
  CHECK(mesh::regionPreset(mesh::Region::UsCanada, us));
  CHECK(us.frequencyMHz > 910.52f && us.frequencyMHz < 910.53f);
  CHECK(us.bandwidthKHz == 62.5f);
  CHECK_EQ(us.spreadingFactor, 7);
  CHECK_EQ(us.codingRate, 5);

  mesh::RadioPreset eu{};
  CHECK(mesh::regionPreset(mesh::Region::EuUk, eu));
  CHECK(eu.frequencyMHz > 869.61f && eu.frequencyMHz < 869.62f);
  CHECK(eu.bandwidthKHz == 62.5f);
  CHECK_EQ(eu.spreadingFactor, 8);
  CHECK_EQ(eu.codingRate, 8);
}

TEST(region_cycle_and_codec) {
  CHECK(mesh::nextRegion(mesh::Region::Unset) == mesh::Region::UsCanada);
  CHECK(mesh::nextRegion(mesh::Region::UsCanada) == mesh::Region::EuUk);
  CHECK(mesh::nextRegion(mesh::Region::EuUk) == mesh::Region::Unset);
  for (auto r : {mesh::Region::Unset, mesh::Region::UsCanada, mesh::Region::EuUk}) {
    CHECK(mesh::decodeRegion(mesh::encodeRegion(r)) == r);
  }
  CHECK(mesh::decodeRegion({}) == mesh::Region::Unset);
  CHECK(mesh::decodeRegion({7}) == mesh::Region::Unset);
  CHECK(mesh::decodeRegion({1, 1}) == mesh::Region::Unset);
}

TEST(settings_region_row_cycles_and_reports_once) {
  Rig r;
  r.openSettings();
  CHECK(r.app.screen() == ScreenId::Settings);
  mesh::Region changed = mesh::Region::Unset;
  CHECK(!r.app.takeRegionChange(changed));

  r.app.handleKey(key(KeyCode::Enter));  // row 0 is not the region
  CHECK(r.app.region() == mesh::Region::Unset);
  CHECK(!r.app.takeRegionChange(changed));

  r.app.handleKey(key(KeyCode::Down));  // region row
  r.app.handleKey(key(KeyCode::Enter));
  CHECK(r.app.region() == mesh::Region::UsCanada);
  CHECK(r.app.takeRegionChange(changed));
  CHECK(changed == mesh::Region::UsCanada);
  CHECK(!r.app.takeRegionChange(changed));  // reported once

  r.app.handleKey(key(KeyCode::Enter));
  CHECK(r.app.region() == mesh::Region::EuUk);
}

TEST(set_region_at_start_is_not_a_change) {
  Rig r;
  r.app.setRegion(mesh::Region::EuUk);
  mesh::Region changed = mesh::Region::Unset;
  CHECK(!r.app.takeRegionChange(changed));
  CHECK(r.app.region() == mesh::Region::EuUk);
}

TEST(contacts_heard_on_the_mesh_are_added) {
  Rig r;
  mesh::DiscoveredContact c;
  c.id.key[0] = 0xAB;
  c.name = "Ridge relay";
  c.lastHeard = 1234;
  r.transport.heard.push_back(c);
  CHECK(r.app.tick(50));
  CHECK_EQ(r.contacts.size(), 1u);
  CHECK_EQ(r.contacts.displayName(c.id), std::string("Ridge relay"));
  CHECK_EQ(r.contacts.all()[0].lastHeard, 1234u);

  c.name = "Ridge relay 2";  // a later advert renames it
  r.transport.heard.push_back(c);
  r.app.tick(60);
  CHECK_EQ(r.contacts.size(), 1u);
  CHECK_EQ(r.contacts.displayName(c.id), std::string("Ridge relay 2"));
}

TEST(channel_text_leaves_room_for_meshcore_sender_prefix) {
  CHECK_EQ(std::string(mesh::kNodeNamePrefix).size() + 8, mesh::kNodeNameBytes);
  CHECK_EQ(mesh::kMaxChannelTextBytes, 142u);
  const auto ch = mesh::Conversation::onChannel(0);
  mesh::ContactId peer;
  peer.key[0] = 1;
  const auto dm = mesh::Conversation::direct(peer);
  CHECK_EQ(mesh::maxTextBytes(ch), 142u);
  CHECK_EQ(mesh::maxTextBytes(dm), 160u);

  m9test::FakeTransport t;
  mesh::TransportAdapter a{t};
  CHECK(a.queue(ch, std::string(142, 'a')).status == mesh::SendStatus::Queued);
  CHECK(a.queue(ch, std::string(143, 'a')).status == mesh::SendStatus::InvalidPayload);
  CHECK(a.queue(dm, std::string(160, 'a')).status == mesh::SendStatus::Queued);
}

TEST(composer_limit_follows_the_conversation) {
  Rig r;
  r.app.openConversation(mesh::Conversation::onChannel(0));
  CHECK_EQ(r.app.composer().limit(), 142u);
  CHECK_EQ(r.app.composer().remaining(), 142u);
  mesh::ContactId peer;
  peer.key[0] = 1;
  r.app.openConversation(mesh::Conversation::direct(peer));
  CHECK_EQ(r.app.composer().limit(), 160u);
}
