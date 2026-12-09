#pragma once
// Menu selection with wrap around and a scrolling window.

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "m9/ui/navigation.h"

namespace m9::ui {

struct MenuItem {
  std::string label;
  ScreenId target;
};

class Menu {
 public:
  Menu(std::vector<MenuItem> items, std::size_t pageSize)
      : items_(std::move(items)), pageSize_(pageSize == 0 ? 1 : pageSize) {}

  void next() {
    if (items_.empty()) return;
    selected_ = (selected_ + 1) % items_.size();
    follow();
  }
  void previous() {
    if (items_.empty()) return;
    selected_ = (selected_ + items_.size() - 1) % items_.size();
    follow();
  }

  const MenuItem* current() const { return items_.empty() ? nullptr : &items_[selected_]; }
  std::size_t selected() const { return selected_; }
  std::size_t firstVisible() const { return first_; }
  std::size_t visibleCount() const { return std::min(pageSize_, items_.size() - first_); }
  std::size_t size() const { return items_.size(); }
  const std::vector<MenuItem>& items() const { return items_; }

 private:
  void follow() {
    if (selected_ < first_) first_ = selected_;
    if (selected_ >= first_ + pageSize_) first_ = selected_ + 1 - pageSize_;
  }

  std::vector<MenuItem> items_;
  std::size_t pageSize_;
  std::size_t selected_ = 0;
  std::size_t first_ = 0;
};

// Main menu for an edition. Pro only entries are left out of Core.
inline std::vector<MenuItem> mainMenuItems(Edition e) {
  std::vector<MenuItem> items = {
      {"Messages", ScreenId::Messages},
      {"Contacts", ScreenId::Contacts},
      {"Channels", ScreenId::Channels},
  };
  if (screenAvailable(ScreenId::Diagnostics, e)) items.push_back({"Diagnostics", ScreenId::Diagnostics});
  items.push_back({"Settings", ScreenId::Settings});
  items.push_back({"About", ScreenId::About});
  return items;
}

}  // namespace m9::ui
