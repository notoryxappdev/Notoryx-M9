#pragma once
// Radio region presets.
//
// The radio stays off until a region is chosen, so the device never
// transmits on a band that is not allowed where it is used. Values are the
// MeshCore community presets:
//   USA/Canada: 910.525 MHz, 62.5 kHz, SF7, CR5 (MeshCore FAQ "Recommended")
//   EU/UK:      869.618 MHz, 62.5 kHz, SF8, CR8 (MeshCore firmware default)
// Check local rules before transmitting. See docs/meshcore.md.

#include <cstdint>
#include <vector>

namespace m9::mesh {

enum class Region : std::uint8_t {
  Unset = 0,
  UsCanada = 1,
  EuUk = 2,
};

inline constexpr std::uint8_t kRegionCount = 3;

struct RadioPreset {
  float frequencyMHz;
  float bandwidthKHz;
  std::uint8_t spreadingFactor;
  std::uint8_t codingRate;  // 5 to 8, meaning 4/5 to 4/8
};

inline const char* regionName(Region r) {
  switch (r) {
    case Region::Unset: return "not set";
    case Region::UsCanada: return "USA/Canada";
    case Region::EuUk: return "EU/UK";
  }
  return "not set";
}

// False for Unset: there is no preset and the radio must stay off.
inline bool regionPreset(Region r, RadioPreset& out) {
  switch (r) {
    case Region::UsCanada: out = RadioPreset{910.525f, 62.5f, 7, 5}; return true;
    case Region::EuUk: out = RadioPreset{869.618f, 62.5f, 8, 8}; return true;
    case Region::Unset: break;
  }
  return false;
}

// Next region in the settings cycle: not set -> USA/Canada -> EU/UK -> not set.
inline Region nextRegion(Region r) {
  return static_cast<Region>((static_cast<std::uint8_t>(r) + 1) % kRegionCount);
}

// Stored as a single byte. Anything unknown reads back as Unset.
inline std::vector<std::uint8_t> encodeRegion(Region r) { return {static_cast<std::uint8_t>(r)}; }

inline Region decodeRegion(const std::vector<std::uint8_t>& bytes) {
  if (bytes.size() != 1 || bytes[0] >= kRegionCount) return Region::Unset;
  return static_cast<Region>(bytes[0]);
}

inline constexpr const char* kRegionKey = "radio.region";

}  // namespace m9::mesh
