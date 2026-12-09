// Payload validation, send checks, transport adapter, contacts, history.

#include <string>

#include "fakes.h"
#include "m9/data/contacts.h"
#include "m9/data/history.h"
#include "m9/mesh/payload.h"
#include "m9/mesh/send_check.h"
#include "m9/mesh/transport_adapter.h"
#include "test_framework.h"

using namespace m9;
using namespace m9::mesh;

TEST(payload_validation) {
  CHECK(validateText("hello") == PayloadError::Ok);
  CHECK(validateText("") == PayloadError::Empty);
  CHECK(validateText("   ") == PayloadError::Empty);
  CHECK(validateText(std::string(kMaxTextBytes, 'a')) == PayloadError::Ok);
  CHECK(validateText(std::string(kMaxTextBytes + 1, 'a')) == PayloadError::TooLong);
  CHECK(validateText("line\nbreak") == PayloadError::ControlCharacter);
  CHECK(validateText("caf\xC3\xA9") == PayloadError::Ok);          // é
  CHECK(validateText("\xF0\x9F\x93\xA1") == PayloadError::Ok);     // emoji
  CHECK(validateText("bad \xC3") == PayloadError::InvalidUtf8);    // truncated
  CHECK(validateText("\xC0\xAF") == PayloadError::InvalidUtf8);    // overlong
  CHECK(validateText("\xED\xA0\x80") == PayloadError::InvalidUtf8);  // surrogate
}

TEST(send_checks) {
  const auto ch = Conversation::onChannel(0);
  const auto nobody = Conversation::direct(ContactId{});
  CHECK(checkSend(ch, PayloadError::Ok, true) == SendStatus::Queued);
  CHECK(checkSend(nobody, PayloadError::Ok, true) == SendStatus::NoDestination);
  CHECK(checkSend(ch, PayloadError::Empty, true) == SendStatus::InvalidPayload);
  CHECK(checkSend(ch, PayloadError::Ok, false) == SendStatus::QueueFull);
}

TEST(adapter_queues_offline_and_flushes_online) {
  m9test::FakeTransport t;
  t.online = false;
  TransportAdapter a(t);
  auto r = a.queue(Conversation::onChannel(0), "test");
  CHECK(r.status == SendStatus::Queued);
  CHECK(r.localId != 0);
  CHECK_EQ(a.flush(), 0u);
  CHECK_EQ(a.pending(), 1u);
  t.online = true;
  CHECK_EQ(a.flush(), 1u);
  CHECK_EQ(a.pending(), 0u);
  CHECK_EQ(t.sent.size(), 1u);
  CHECK_EQ(t.sent[0].text, std::string("test"));
}

TEST(adapter_keeps_refused_message_and_bounds_queue) {
  m9test::FakeTransport t;
  t.acceptSends = false;
  TransportAdapter a(t);
  for (std::size_t i = 0; i < TransportAdapter::kQueueSize; ++i) {
    CHECK(a.queue(Conversation::onChannel(0), "m").status == SendStatus::Queued);
  }
  CHECK(a.queue(Conversation::onChannel(0), "m").status == SendStatus::QueueFull);
  CHECK_EQ(a.flush(), 0u);
  CHECK_EQ(a.pending(), TransportAdapter::kQueueSize);
  t.acceptSends = true;
  CHECK_EQ(a.flush(), TransportAdapter::kQueueSize);
  CHECK(a.queue(Conversation::onChannel(0), "").status == SendStatus::InvalidPayload);
}

TEST(null_transport_never_sends) {
  NullTransport t;
  TransportAdapter a(t);
  a.queue(Conversation::onChannel(0), "hi");
  CHECK_EQ(a.flush(), 0u);
  CHECK(!a.online());
}

TEST(contact_book_upsert_and_limits) {
  data::ContactBook book(2);
  const auto a = m9test::makeId(1);
  const auto b = m9test::makeId(2);
  CHECK(book.upsert(a, "  Alpha  ") == data::ContactBook::AddResult::Added);
  CHECK_EQ(book.find(a)->name, std::string("Alpha"));
  CHECK(book.upsert(a, "", 50) == data::ContactBook::AddResult::Updated);
  CHECK_EQ(book.find(a)->name, std::string("Alpha"));  // empty name keeps old one
  CHECK_EQ(book.find(a)->lastHeard, 50u);
  CHECK(book.upsert(b, "Bravo") == data::ContactBook::AddResult::Added);
  CHECK(book.upsert(m9test::makeId(3), "C") == data::ContactBook::AddResult::Full);
  CHECK(book.upsert(ContactId{}, "zero") == data::ContactBook::AddResult::Invalid);
  CHECK(book.remove(a));
  CHECK(!book.remove(a));
  CHECK_EQ(book.size(), 1u);
}

TEST(contact_names_are_cleaned) {
  CHECK_EQ(data::ContactBook::cleanName("a\tb\x01" "c"), std::string("abc"));
  CHECK_EQ(data::ContactBook::cleanName(std::string(50, 'x')).size(), data::kMaxContactName);
  CHECK_EQ(data::ContactBook::cleanName("   "), std::string());
  data::ContactBook book;
  CHECK_EQ(book.displayName(m9test::makeId(0xAB)), std::string("ABACADAE"));  // unknown: key prefix
}

TEST(history_bounded_and_unread) {
  data::MessageHistory h(3);
  const auto ch = Conversation::onChannel(0);
  const auto dm = Conversation::direct(m9test::makeId(5));
  h.add({ch, false, false, "one", 1, 0});
  h.add({dm, false, false, "two", 2, 0});
  h.add({ch, true, false, "three", 3, 7});
  CHECK_EQ(h.unread(ch), 1u);  // outgoing counts as read
  CHECK_EQ(h.unreadTotal(), 2u);
  h.add({dm, false, false, "four", 4, 0});  // evicts "one"
  CHECK_EQ(h.size(), 3u);
  CHECK_EQ(h.evicted(), 1u);
  CHECK_EQ(h.conversation(ch).size(), 1u);
  CHECK_EQ(h.conversation(ch)[0]->text, std::string("three"));
  const auto convs = h.conversations();
  CHECK(convs.size() == 2 && convs[0] == dm);  // most recent first
  h.markRead(dm);
  CHECK_EQ(h.unreadTotal(), 0u);
}
