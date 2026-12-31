#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/source_survival_state.hpp"

#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 remaps the glove perks. Item 757 now sets perk_shoutao = 7,
// item 701 sets 6 and item 137 sets 5 (events 316013471203573, 6716569286583282
// and 972228349677216). New items 1411/1415/1416/1398 set perks 1..4
// (events 700026623652614, 5565800769563594, 7295631476463576 and
// 305557836851636). Function 304593263081717 returns these items by perk.
//
// Root item_activate branches call xx_tuoshoutao (function UID 304593263081717).
// The function checks global perk_shoutao and calls Check_space_inventory(-1,
// old_item, 0). Old glove items 137/701/757 return themselves for perks 5/6/7.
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
    return item == 1411 ? 1u : item == 1415 ? 2u : item == 1416 ? 3u :
           item == 1398 ? 4u : item == 137 ? 5u : item == 701 ? 6u :
           item == 757 ? 7u : 0u;
}

// Startup migration event 5152916296606546 (r62_gb==0): old saved
// perk_shoutao values 1/2/3 become 6/5/7 (NBC/Combat/Work Gloves).
constexpr std::uint8_t source_glove_perk_after_startup_migration(
        std::uint8_t saved_perk, bool r62_gb_done) noexcept {
    if (r62_gb_done) return saved_perk;
    if (saved_perk == 1u) return 6u;
    if (saved_perk == 2u) return 5u;
    if (saved_perk == 3u) return 7u;
    return saved_perk;
}

constexpr std::uint16_t source_glove_item_for_perk(std::uint8_t value) noexcept {
    return value == 1 ? 1411 : value == 2 ? 1415 : value == 3 ? 1416 :
           value == 4 ? 1398 : value == 5 ? 137 : value == 6 ? 701 :
           value == 7 ? 757 : 0;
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
