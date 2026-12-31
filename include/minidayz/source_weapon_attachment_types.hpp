#pragma once
#include <cstdint>

namespace minidayz::items {
// Shared attachment rule layout used by the original table and the generated
// Unity 3.0.2 additions.
struct SourceAttachmentRule {
    std::uint16_t item, weapon;
    std::uint8_t variable, value;
    bool quick;
};
} // namespace minidayz::items
