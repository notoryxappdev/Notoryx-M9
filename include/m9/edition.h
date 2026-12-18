#pragma once
// NOTORYX Core and NOTORYX Pro edition configuration.
// The edition is chosen at build time with -D NOTORYX_EDITION_PRO=1.

#include <cstdint>

namespace m9 {

enum class Edition : std::uint8_t { Core, Pro };

#if defined(NOTORYX_EDITION_PRO) && NOTORYX_EDITION_PRO
inline constexpr Edition kEdition = Edition::Pro;
#else
inline constexpr Edition kEdition = Edition::Core;
#endif

struct EditionFeatures {
  bool messaging;
  bool contacts;
  bool channels;
  bool networkDiagnostics;
  bool repeaterAdmin;
  bool signalMonitor;
  bool surveyTools;
  bool dataExport;
};

constexpr EditionFeatures featuresFor(Edition e) {
  return e == Edition::Pro
             ? EditionFeatures{true, true, true, true, true, true, true, true}
             : EditionFeatures{true, true, true, false, false, false, false, false};
}

constexpr const char* editionName(Edition e) {
  return e == Edition::Pro ? "NOTORYX PRO" : "NOTORYX CORE";
}

constexpr const char* editionShortName(Edition e) {
  return e == Edition::Pro ? "PRO" : "CORE";
}

inline constexpr const char* kFirmwareVersion = "0.1.0-test.2";

}  // namespace m9
