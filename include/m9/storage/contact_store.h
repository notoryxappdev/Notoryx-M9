#pragma once
// Contact identifier persistence: saves and restores the contact book
// through any IKeyValueStore using the versioned record format.

#include "m9/data/contacts.h"
#include "m9/storage/codec.h"
#include "m9/storage/kv_store.h"

namespace m9::storage {

inline constexpr const char* kContactsKey = "contacts";

bool saveContacts(const data::ContactBook& book, IKeyValueStore& store);

// Replaces the book's contents only when the stored record decodes cleanly.
// Returns Ok, or the reason it was rejected; a missing record is TooShort.
DecodeError loadContacts(data::ContactBook& book, const IKeyValueStore& store);

}  // namespace m9::storage
