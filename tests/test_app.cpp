// Navigation, menu, composer, application controller, incoming messages.

#include <string>

#include "fakes.h"
#include "m9/app/controller.h"
#include "m9/ui/composer.h"
#include "m9/ui/menu.h"
#include "m9/ui/navigation.h"
#include "test_framework.h"

using namespace m9;
using input::KeyCode;
using input::KeyEvent;
using ui::ScreenId;

namespace {
KeyEvent key(KeyCode c) { return KeyEvent{c, 0}; }
KeyEvent ch(char c) { return KeyEvent{KeyCode::Char, c}; }

struct Rig {
  m9test::FakeTransport transport;
  mesh::TransportAdapter adapter{transport};
  data::ContactBook contacts{10};
  data::MessageHistory history{50};
  app::AppController app;
  explicit Rig(Edition e = Edition::Core) : app(adapter, contacts, history, e) {}
  void type(const std::string& s) {
    for (char c : s) app.handleKey(ch(c));
  }
};
}  // namespace

TEST(navigator_stack_rules) {
  ui::Navigator nav(Edition::Core);
  CHECK(nav.current() == ScreenId::Home);
  CHECK(!nav.pop());  // never below Home
  CHECK(nav.push(ScreenId::Messages));
  CHECK(nav.push(ScreenId::Messages));  // same screen: no duplicate
  CHECK_EQ(nav.depth(), 2u);
  CHECK(!nav.push(ScreenId::Diagnostics));  // Pro only
  CHECK(nav.pop());
  for (std::size_t i = 1; i < ui::Navigator::kMaxDepth; ++i) {
    nav.push(i % 2 ? ScreenId::Contacts : ScreenId::Channels);
  }
  CHECK(!nav.push(ScreenId::Settings));  // bounded
  nav.home();
  CHECK_EQ(nav.depth(), 1u);
  ui::Navigator pro(Edition::Pro);
  CHECK(pro.push(ScreenId::Diagnostics));
}

TEST(menu_wraps_and_scrolls) {
  ui::Menu m(ui::mainMenuItems(Edition::Pro), 3);
  CHECK_EQ(m.size(), 6u);
  m.previous();  // wraps to the last item
  CHECK_EQ(m.selected(), 5u);
  CHECK_EQ(m.firstVisible(), 3u);
  m.next();
  CHECK_EQ(m.selected(), 0u);
  CHECK_EQ(m.firstVisible(), 0u);
  for (int i = 0; i < 3; ++i) m.next();
  CHECK_EQ(m.firstVisible(), 1u);
  CHECK_EQ(m.visibleCount(), 3u);
}

TEST(composer_editing) {
  ui::Composer c(5);
  CHECK(c.insert('a'));
  CHECK(c.insert('c'));
  c.left();
  CHECK(c.insert('b'));
  CHECK_EQ(c.text(), std::string("abc"));
  CHECK_EQ(c.cursor(), 2u);
  CHECK(c.backspace());
  CHECK_EQ(c.text(), std::string("ac"));
  c.right();
  c.right();  // clamps at the end
  CHECK_EQ(c.cursor(), 2u);
  CHECK(!c.insert('\n'));
  CHECK(c.insert('x') && c.insert('y') && c.insert('z'));
  CHECK(!c.insert('!'));  // full
  CHECK_EQ(c.remaining(), 0u);
  c.clear();
  CHECK(!c.canSend());
}

TEST(controller_home_to_channel_send) {
  Rig r;
  CHECK(r.app.screen() == ScreenId::Home);
  r.app.handleKey(key(KeyCode::Down));
  r.app.handleKey(key(KeyCode::Down));  // Channels
  r.app.handleKey(key(KeyCode::Enter));
  CHECK(r.app.screen() == ScreenId::Channels);
  r.app.handleKey(key(KeyCode::Enter));  // Public
  CHECK(r.app.screen() == ScreenId::Conversation);
  CHECK(r.app.conversation().isChannel);
  r.type("hi");  // typing jumps into compose
  CHECK(r.app.screen() == ScreenId::Compose);
  CHECK_EQ(r.app.composer().text(), std::string("hi"));
  r.app.handleKey(key(KeyCode::Enter));
  CHECK(r.app.screen() == ScreenId::Conversation);
  CHECK_EQ(r.history.size(), 1u);
  CHECK(r.history.entries()[0].outgoing);
  r.app.tick(10);
  CHECK_EQ(r.transport.sent.size(), 1u);
  CHECK_EQ(r.transport.sent[0].text, std::string("hi"));
}

TEST(controller_rejects_empty_send) {
  Rig r;
  r.app.openConversation(mesh::Conversation::onChannel(0));
  r.app.handleKey(key(KeyCode::Enter));  // open compose
  CHECK(r.app.screen() == ScreenId::Compose);
  r.app.handleKey(key(KeyCode::Enter));  // send nothing
  CHECK(r.app.screen() == ScreenId::Compose);
  CHECK_EQ(r.app.notice(), std::string("message not valid"));
  CHECK_EQ(r.history.size(), 0u);
}

TEST(controller_escape_returns_home) {
  Rig r;
  r.app.handleKey(key(KeyCode::Enter));  // Messages
  CHECK(r.app.screen() == ScreenId::Messages);
  r.app.handleKey(key(KeyCode::Escape));
  CHECK(r.app.screen() == ScreenId::Home);
  r.app.handleKey(key(KeyCode::Escape));
  CHECK(r.app.screen() == ScreenId::Home);
}

TEST(incoming_messages_land_in_history) {
  Rig r;
  const auto peer = m9test::makeId(42);
  mesh::IncomingMessage m;
  m.from = mesh::Conversation::direct(peer);
  m.text = "ping";
  m.timestamp = 77;
  r.transport.inbox.push_back(m);
  CHECK(r.app.tick(80));
  CHECK_EQ(r.history.size(), 1u);
  CHECK_EQ(r.history.unreadTotal(), 1u);
  CHECK(r.contacts.find(peer) != nullptr);  // unknown sender becomes a contact
  CHECK_EQ(r.contacts.find(peer)->lastHeard, 77u);
  CHECK(!r.app.tick(81));  // nothing new

  // Opening the conversation from Messages marks it read.
  r.app.handleKey(key(KeyCode::Enter));  // Messages
  r.app.handleKey(key(KeyCode::Enter));  // first conversation
  CHECK(r.app.screen() == ScreenId::Conversation);
  CHECK_EQ(r.history.unreadTotal(), 0u);

  // A message for the open conversation arrives already read.
  m.text = "pong";
  r.transport.inbox.push_back(m);
  r.app.tick(90);
  CHECK_EQ(r.history.unreadTotal(), 0u);
}

TEST(controller_renders_every_screen) {
  for (Edition e : {Edition::Core, Edition::Pro}) {
    Rig r(e);
    gfx::Framebuffer fb(320, 240);
    for (std::size_t i = 0; i < r.app.menu().size(); ++i) {
      r.app.handleKey(key(KeyCode::Enter));
      r.app.render(fb);
      CHECK(r.app.needsRedraw());
      r.app.drawn();
      CHECK(!r.app.needsRedraw());
      r.app.handleKey(key(KeyCode::Escape));
      r.app.handleKey(key(KeyCode::Down));
    }
    r.app.openConversation(mesh::Conversation::onChannel(0));
    r.app.render(fb);
    r.app.handleKey(key(KeyCode::Enter));
    r.app.render(fb);
    CHECK(r.app.screen() == ScreenId::Compose);
  }
}
