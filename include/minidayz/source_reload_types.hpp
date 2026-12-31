#pragma once
#include <cstdint>

namespace minidayz::items {
// Shared reload rule layout used by the original table and the generated
// Unity 3.0.2 additions.
struct SourceReloadRule {
    std::uint16_t weapon, ammo, capacity;
    std::uint8_t family;
    float seconds, fast_seconds;
    std::uint8_t fast_var19;
};
} // namespace minidayz::items
