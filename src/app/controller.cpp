#include "m9/app/controller.h"

#include "m9/ui/home_screen.h"

namespace m9::app {

using input::KeyCode;
using ui::ScreenId;

AppController::AppController(mesh::TransportAdapter& mesh, data::ContactBook& contacts,
                             data::MessageHistory& history, Edition edition)
    : mesh_(mesh),
      contacts_(contacts),
      history_(history),
      edition_(edition),
      nav_(edition),
      menu_(ui::mainMenuItems(edition), kHomeMenuPage) {}

void AppController::go(ScreenId s) {
  if (nav_.push(s)) {
    selection_ = 0;
    notice_.clear();
  }
}

void AppController::handleKey(const input::KeyEvent& e) {
  if (e.code == KeyCode::None) return;
  redraw_ = true;

  if (e.code == KeyCode::Escape) {
    nav_.pop();
    selection_ = 0;
    notice_.clear();
    return;
  }

  switch (nav_.current()) {
    case ScreenId::Home: handleHome(e); break;
    case ScreenId::Conversation: handleConversation(e); break;
    case ScreenId::Compose: handleCompose(e); break;
    default: handleList(e); break;
  }
}

void AppController::handleHome(const input::KeyEvent& e) {
  if (e.code == KeyCode::Down) menu_.next();
  else if (e.code == KeyCode::Up) menu_.previous();
  else if (e.code == KeyCode::Enter && menu_.current() != nullptr) go(menu_.current()->target);
}

void AppController::handleList(const input::KeyEvent& e) {
  const std::size_t n = listSize();
  if (e.code == KeyCode::Down && n > 0) {
    selection_ = (selection_ + 1) % n;
    return;
  }
  if (e.code == KeyCode::Up && n > 0) {
    selection_ = (selection_ + n - 1) % n;
    return;
  }
  if (e.code != KeyCode::Enter || n == 0) return;

  switch (nav_.current()) {
    case ScreenId::Messages: openConversation(history_.conversations()[selection_]); break;
    case ScreenId::Contacts: openConversation(mesh::Conversation::direct(contacts_.all()[selection_].id)); break;
    case ScreenId::Channels: openConversation(mesh::Conversation::onChannel(kPublicChannel)); break;
    case ScreenId::Settings:
      if (selection_ == kSettingsRegionRow) {
        region_ = mesh::nextRegion(region_);
        regionChanged_ = true;
        notice_ = std::string("Region: ") + mesh::regionName(region_);
      }
      break;
    default: break;
  }
}

void AppController::handleConversation(const input::KeyEvent& e) {
  if (e.code == KeyCode::Enter) {
    go(ScreenId::Compose);
  } else if (e.code == KeyCode::Char) {
    go(ScreenId::Compose);
    composer_.handle(e);  // typing starts a reply straight away
  }
}

void AppController::handleCompose(const input::KeyEvent& e) {
  if (e.code == KeyCode::Enter) {
    send();
    return;
  }
  if (composer_.handle(e)) notice_.clear();
}

void AppController::send() {
  const auto result = mesh_.queue(conversation_, composer_.text());
  if (result.status != mesh::SendStatus::Queued) {
    notice_ = mesh::describe(result.status);
    return;
  }
  data::HistoryEntry entry;
  entry.conversation = conversation_;
  entry.outgoing = true;
  entry.text = composer_.text();
  entry.timestamp = now_;
  entry.localId = result.localId;
  history_.add(entry);
  composer_.clear();
  notice_ = mesh_.online() ? "sent" : "waiting for mesh";
  nav_.pop();  // back to the conversation
}

void AppController::openConversation(const mesh::Conversation& c) {
  conversation_ = c;
  composer_.setLimit(mesh::maxTextBytes(c));
  history_.markRead(c);
  if (nav_.current() != ScreenId::Conversation) nav_.push(ScreenId::Conversation);
  selection_ = 0;
  redraw_ = true;
}

bool AppController::tick(std::uint32_t nowSeconds) {
  now_ = nowSeconds;
  bool changed = false;
  mesh::IncomingMessage msg;
  while (mesh_.receive(msg)) {
    data::HistoryEntry entry;
    entry.conversation = msg.from;
    entry.text = msg.text;
    entry.timestamp = msg.timestamp != 0 ? msg.timestamp : nowSeconds;
    // Already read if the user is looking at that conversation.
    entry.read = nav_.current() == ScreenId::Conversation && conversation_ == msg.from;
    history_.add(entry);
    if (!msg.from.isChannel) contacts_.upsert(msg.from.peer, "", entry.timestamp);
    changed = true;
  }
  mesh::DiscoveredContact found;
  while (mesh_.receiveContact(found)) {
    contacts_.upsert(found.id, found.name, found.lastHeard != 0 ? found.lastHeard : nowSeconds);
    changed = true;
  }
  const std::size_t before = mesh_.pending();
  if (mesh_.flush() > 0 || mesh_.pending() != before) changed = true;
  if (changed) redraw_ = true;
  return changed;
}

std::size_t AppController::listSize() const {
  switch (nav_.current()) {
    case ScreenId::Messages: return history_.conversations().size();
    case ScreenId::Contacts: return contacts_.size();
    case ScreenId::Channels: return 1;
    default: return listRows().size();
  }
}

std::string AppController::conversationName(const mesh::Conversation& c) const {
  if (c.isChannel) return c.channel == kPublicChannel ? "Public" : "Channel " + std::to_string(c.channel);
  return contacts_.displayName(c.peer);
}

std::vector<std::string> AppController::listRows() const {
  std::vector<std::string> rows;
  switch (nav_.current()) {
    case ScreenId::Messages:
      for (const auto& c : history_.conversations()) {
        const std::size_t unread = history_.unread(c);
        rows.push_back(conversationName(c) + (unread > 0 ? "  (" + std::to_string(unread) + ")" : ""));
      }
      break;
    case ScreenId::Contacts:
      for (const auto& c : contacts_.all()) rows.push_back(contacts_.displayName(c.id));
      break;
    case ScreenId::Channels:
      rows.push_back("Public");
      break;
    case ScreenId::Settings:
      rows = {"Display brightness", std::string("Radio region: ") + mesh::regionName(region_), "Device name"};
      break;
    case ScreenId::Diagnostics:
      rows = {"Mesh: " + std::string(mesh_.online() ? "online" : "offline"),
              std::string("Region: ") + mesh::regionName(region_),
              "Queued sends: " + std::to_string(mesh_.pending()),
              "Sent this session: " + std::to_string(mesh_.totalSent()),
              "Stored messages: " + std::to_string(history_.size())};
      break;
    case ScreenId::About:
      rows = {editionName(edition_), std::string("Firmware ") + kFirmwareVersion, "ThinkNode M9"};
      break;
    default:
      break;
  }
  return rows;
}

void AppController::render(gfx::Framebuffer& fb) const {
  ui::StatusModel status;
  status.edition = edition_;
  status.meshOnline = mesh_.online();
  status.unread = history_.unreadTotal();
  status.batteryPercent = battery_;
  status.pendingSends = mesh_.pending();

  switch (nav_.current()) {
    case ScreenId::Home:
      ui::drawHome(fb, status, menu_);
      return;
    case ScreenId::Compose:
      ui::drawCompose(fb, status, conversationName(conversation_), composer_.text(), composer_.cursor(),
                      composer_.remaining(), notice_);
      return;
    case ScreenId::Conversation: {
      ui::ListScreenModel m;
      m.title = conversationName(conversation_);
      for (const auto* e : history_.conversation(conversation_)) {
        m.rows.push_back((e->outgoing ? "> " : "") + e->text);
      }
      m.selected = m.rows.empty() ? 0 : m.rows.size() - 1;
      m.emptyText = "No messages. Type to start.";
      ui::drawList(fb, status, m);
      return;
    }
    default: {
      ui::ListScreenModel m;
      m.title = ui::screenTitle(nav_.current());
      m.rows = listRows();
      m.selected = selection_;
      ui::drawList(fb, status, m);
      return;
    }
  }
}

}  // namespace m9::app
