#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/source_survival_state.hpp"

#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 xx_tuoxie function (UID 423998029655065).
// Perk mapping decoded from the function branches:
//   1->139, 2->1412, 3->1413, 4->1414, 5->1400, 6->1401,
//   7->1412, 8->1413, 9->700.
// item_activate branches set perk_xie:
//   139->1, 140->2, 141->3, 1412->2, 1413->3, 1414->4,
//   1400->5 (from the same table), 1401->6, 700->9.
// Old Woodland Boots 140 and Assault Boots 141 therefore return 1412 and
// 1413 when removed, matching the decoded function table.
inline constexpr std::uint8_t kSourceBootReturnCondition = 0;

constexpr std::uint8_t source_boot_perk_value(std::uint16_t item) noexcept {
    return item == 139 ? 1u : (item == 140 || item == 1412) ? 2u :
           (item == 141 || item == 1413) ? 3u : item == 1414 ? 4u :
           item == 1400 ? 5u : item == 1401 ? 6u : item == 700 ? 9u : 0u;
}

// Startup migration event 5152916296606546 (r62_gb==0): old saved
// perk_xie values 2/3/4 become 7/8/9 so legacy boots keep their old
// terrain-immunity effect. r62_gb==1 leaves the value unchanged.
constexpr std::uint8_t source_boot_perk_after_startup_migration(
        std::uint8_t saved_perk, bool r62_gb_done) noexcept {
    if (r62_gb_done) return saved_perk;
    if (saved_perk == 2u) return 7u;
    if (saved_perk == 3u) return 8u;
    if (saved_perk == 4u) return 9u;
    return saved_perk;
}

constexpr std::uint16_t source_boot_item_for_perk(std::uint8_t value) noexcept {
    return value == 1 ? 139 : (value == 2 || value == 7) ? 1412 :
           (value == 3 || value == 8) ? 1413 : value == 4 ? 1414 :
           value == 5 ? 1400 : value == 6 ? 1401 :
           value == 9 ? 700 : 0;
}

struct SourceBootSwap {
    bool returned_old{};
    std::uint16_t returned_item{};
};

inline bool source_boot_swap(InventorySystem& inventory, int inventory_slot,
                             const SourceAccessory& old,
                             SourceAccessory& next,
                             SourceBootSwap& result) noexcept {
    next = {};
    result = {};
    bool equip = false;
    SourceAccessory incoming{};
    if (inventory_slot >= 0) {
        const auto slot = static_cast<std::size_t>(inventory_slot);
        const auto* item = inventory.slot(slot);
        if (!item || item->empty() || item->count != 1 ||
            source_accessory_slot(item->item_id) != 1) return false;
        incoming = {item->item_id, item->condition, item->fractional_loss};
        equip = true;
    }

    const auto returned =
        source_boot_item_for_perk(source_boot_perk_value(old.item));
    if (returned != 0) {
        result.returned_item = returned;
        if (inventory.add(returned, 1, 0, kSourceBootReturnCondition, 0))
            result.returned_old = true;
    }
    if (equip) {
        // Source item_activate caller removes the selected boots after the
        // xx_tuoxie branch, including when Check_space_inventory fails.
        if (!inventory.remove(static_cast<std::size_t>(inventory_slot), 1))
            return false;
        next = incoming;
    }
    return true;
}

} // namespace minidayz::items
