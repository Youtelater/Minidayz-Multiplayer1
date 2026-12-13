#pragma once

#include "minidayz/generated/item_repair_catalog.hpp"

namespace minidayz::items {

enum class SourceRepairTarget : std::uint8_t {
    helmet = 0,
    helmet_lite = 1,
    outerwear = 2,
    vest = 3,
    pants = 4,
    backpack = 5,
    // Root item_activate 6728682122612007 (Gun Cleaning Kit 36) and
    // 917573180028711 (Whetstone 110): when the held item's condition is
    // below 100, add 25, then lock the player for the source Wpn_cooldown 5.
    // Both branches carry the same literal 25, so neither amount is guessed.
    firearm = 6,
    melee = 7
};

inline bool source_item_repair_gain(std::uint16_t item_id,
                                    SourceRepairTarget target,
                                    std::uint8_t& gain) noexcept {
    for (std::size_t i = 0; i < kSourceItemRepairCount; ++i) {
        const auto& repair = kSourceItemRepairs[i];
        if (repair.item_id == item_id &&
            repair.target == static_cast<std::uint8_t>(target)) {
            gain = repair.condition_gain;
            return true;
        }
    }
    return false;
}

// Source weapon repair materials. Only the exact decoded pairs are accepted:
// Gun Cleaning Kit 36 for the firearm, Whetstone 110 for the held melee item.
inline bool source_weapon_repair_gain(std::uint16_t item_id,
                                      SourceRepairTarget target,
                                      std::uint8_t& gain) noexcept {
    if ((item_id == 36 && target == SourceRepairTarget::firearm) ||
        (item_id == 110 && target == SourceRepairTarget::melee)) {
        gain = 25;
        return true;
    }
    return false;
}

} // namespace minidayz::items
