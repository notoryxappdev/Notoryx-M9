#pragma once
// Application controller: routes key events to screens, moves messages
// between the mesh adapter and history, and renders the current screen.
// No hardware access, so the whole UI flow runs in host tests.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "m9/data/contacts.h"
#include "m9/data/history.h"
#include "m9/edition.h"
#include "m9/gfx/framebuffer.h"
#include "m9/input/key_event.h"
#include "m9/mesh/region.h"
#include "m9/mesh/transport_adapter.h"
#include "m9/ui/composer.h"
#include "m9/ui/menu.h"
#include "m9/ui/navigation.h"

namespace m9::app {

class AppController {
 public:
  static constexpr std::size_t kHomeMenuPage = 5;
  static constexpr std::uint8_t kPublicChannel = 0;
  static constexpr std::size_t kSettingsRegionRow = 1;

  AppController(mesh::TransportAdapter& mesh, data::ContactBook& contacts, data::MessageHistory& history,
                Edition edition = kEdition);

  void handleKey(const input::KeyEvent& e);

  // Pulls incoming messages into history and flushes the send queue.
  // Returns true when anything visible changed.
  bool tick(std::uint32_t nowSeconds);

  void render(gfx::Framebuffer& fb) const;

  void openConversation(const mesh::Conversation& c);

  ui::ScreenId screen() const { return nav_.current(); }
  const ui::Composer& composer() const { return composer_; }
  const mesh::Conversation& conversation() const { return conversation_; }
  const std::string& notice() const { return notice_; }
  std::size_t selection() const { return selection_; }
  const ui::Menu& menu() const { return menu_; }

  // Radio region. setRegion is for the value loaded at start up; a change
  // made in Settings is reported once through takeRegionChange so the
  // device can save it and retune the radio.
  mesh::Region region() const { return region_; }
  void setRegion(mesh::Region r) {
    region_ = r;
    redraw_ = true;
  }
  bool takeRegionChange(mesh::Region& out) {
    if (!regionChanged_) return false;
    regionChanged_ = false;
    out = region_;
    return true;
  }

  bool needsRedraw() const { return redraw_; }
  void drawn() { redraw_ = false; }
  void setBatteryPercent(int pct) {
    if (pct != battery_) redraw_ = true;
    battery_ = pct;
  }

 private:
  void handleHome(const input::KeyEvent& e);
  void handleList(const input::KeyEvent& e);
  void handleConversation(const input::KeyEvent& e);
  void handleCompose(const input::KeyEvent& e);
  void send();
  void go(ui::ScreenId s);
  std::size_t listSize() const;
  std::vector<std::string> listRows() const;
  std::string conversationName(const mesh::Conversation& c) const;

  mesh::TransportAdapter& mesh_;
  data::ContactBook& contacts_;
  data::MessageHistory& history_;
  Edition edition_;
  ui::Navigator nav_;
  ui::Menu menu_;
  ui::Composer composer_{mesh::maxTextBytes(mesh::Conversation::onChannel(kPublicChannel))};
  mesh::Conversation conversation_ = mesh::Conversation::onChannel(kPublicChannel);
  std::size_t selection_ = 0;
  std::string notice_;
  std::uint32_t now_ = 0;
  int battery_ = -1;
  mesh::Region region_ = mesh::Region::Unset;
  bool regionChanged_ = false;
  bool redraw_ = true;
};

}  // namespace m9::app
