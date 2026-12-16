#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/source_survival_state.hpp"

#include <cstdint>

namespace minidayz::items {

// Root item_activate branch 316013471203573 selects Work Gloves 757 and
// calls xx_tuoshoutao (function UID 304593263081717), then sets global
// perk_shoutao = 3. Glove branches 701 and 137 call the same function and
// set perk_shoutao to 1 and 2.
//
// xx_tuoshoutao checks global perk_shoutao for 1, 2 or 3. On a match it
// sets perk_shoutao to 0 and calls Check_space_inventory(-1, old_item, 0).
// The third argument is the source condition value, so the returned old
// glove has condition 0. Check_space_inventory also plays original pick1 or
// pick2 sound when it adds the item. The source ignores the function return,
// so the old glove is lost when no inventory slot is free.
//
// The selected glove is still in the inventory while xx_tuoshoutao runs.
// The item_activate caller removes it only after the branch returns (the
// branch has no 189:272 return action, so the default return is <= 0).
// Therefore a full inventory loses the old glove before the selected slot is
// freed, matching the source order.
inline constexpr std::uint8_t kSourceGloveReturnCondition = 0;

constexpr std::uint8_t source_glove_perk_value(std::uint16_t item) noexcept {
    return item == 701 ? 1u : item == 137 ? 2u : item == 757 ? 3u : 0u;
}

constexpr std::uint16_t source_glove_item_for_perk(std::uint8_t value) noexcept {
    return value == 1 ? 701 : value == 2 ? 137 : value == 3 ? 757 : 0;
}

struct SourceGloveSwap {
    bool returned_old{};
    std::uint16_t returned_item{};
};

inline bool source_glove_swap(InventorySystem& inventory, int inventory_slot,
                              const SourceAccessory& old,
                              SourceAccessory& next,
                              SourceGloveSwap& result) noexcept {
    next = {};
    result = {};
    bool equip = false;
    SourceAccessory incoming{};
    if (inventory_slot >= 0) {
        const auto slot = static_cast<std::size_t>(inventory_slot);
        const auto* item = inventory.slot(slot);
        if (!item || item->empty() || item->count != 1 ||
            source_accessory_slot(item->item_id) != 0) return false;
        incoming = {item->item_id, item->condition, item->fractional_loss};
        equip = true;
    }

    const auto returned =
        source_glove_item_for_perk(source_glove_perk_value(old.item));
    if (returned != 0 && returned == old.item) {
        result.returned_item = returned;
        // Source tries Check_space_inventory before the selected glove is
        // removed. Failure is ignored and the old glove is lost.
        if (inventory.add(returned, 1, 0, kSourceGloveReturnCondition, 0))
            result.returned_old = true;
    }
    if (equip) {
        // The item_activate caller clears the selected slot after branch 757.
        if (!inventory.remove(static_cast<std::size_t>(inventory_slot), 1))
            return false;
        next = incoming;
    }
    return true;
}

} // namespace minidayz::items
