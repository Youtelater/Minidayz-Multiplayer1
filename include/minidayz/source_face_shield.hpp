#pragma once
#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 item_activate branches 2284721427223126 (1426 Vulkan Face
// Shield) and 7403500938562397 (1427 Vulkan Armored Face Shield). Both
// branches require equipped player var7 == 49 or 50 (Vulkan 291/292), return
// -1 to consume one shield, spawn the upgraded helmet on items_on_ground at
// the player with copied var6 condition, destroy the old equipped helmet,
// clear player var8/var7, call Wpn_cooldown(1), Wait(0.01), checkpile and
// Update_Stats.
inline constexpr std::uint16_t kSourceFaceShieldClearItem = 1426;
inline constexpr std::uint16_t kSourceFaceShieldArmoredItem = 1427;
inline constexpr float kSourceFaceShieldCooldownSeconds = 1.0f;
inline constexpr float kSourceFaceShieldLockSeconds = 0.01f;

constexpr std::uint16_t source_face_shield_upgrade(
    std::uint16_t item_id, int player_var7) noexcept {
    if (item_id == kSourceFaceShieldClearItem) {
        if (player_var7 == 49) return 293;
        if (player_var7 == 50) return 294;
        return 0;
    }
    if (item_id == kSourceFaceShieldArmoredItem) {
        if (player_var7 == 49) return 295;
        if (player_var7 == 50) return 296;
        return 0;
    }
    return 0;
}

constexpr bool source_face_shield_item(std::uint16_t item_id) noexcept {
    return item_id == kSourceFaceShieldClearItem ||
           item_id == kSourceFaceShieldArmoredItem;
}

} // namespace minidayz::items
