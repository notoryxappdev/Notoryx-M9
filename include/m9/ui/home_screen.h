#pragma once
// BLACKOUT screens: pure drawing from a view model into a framebuffer.

#include <cstddef>
#include <string>
#include <vector>

#include "m9/edition.h"
#include "m9/gfx/framebuffer.h"
#include "m9/ui/menu.h"

namespace m9::ui {

struct StatusModel {
  Edition edition = kEdition;
  bool meshOnline = false;
  std::size_t unread = 0;
  int batteryPercent = -1;  // -1 when battery monitoring is not available
  std::size_t pendingSends = 0;
};

// Status bar shared by every screen.
void drawStatusBar(gfx::Framebuffer& fb, const StatusModel& status);

// Footer with key hints, for example "ENTER open  HOME back".
void drawFooter(gfx::Framebuffer& fb, const std::string& hints);

// Home: wordmark plus the main menu.
void drawHome(gfx::Framebuffer& fb, const StatusModel& status, const Menu& menu);

// Generic list screen used by Messages, Contacts and Channels.
struct ListScreenModel {
  std::string title;
  std::vector<std::string> rows;
  std::size_t selected = 0;
  std::string emptyText = "Nothing here yet";
};
void drawList(gfx::Framebuffer& fb, const StatusModel& status, const ListScreenModel& model);

// Compose screen: destination, text with cursor, bytes left.
void drawCompose(gfx::Framebuffer& fb, const StatusModel& status, const std::string& to,
                 const std::string& text, std::size_t cursor, std::size_t remaining,
                 const std::string& notice);

}  // namespace m9::ui
