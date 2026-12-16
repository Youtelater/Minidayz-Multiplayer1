#include "minidayz/source_glove_swap.hpp"

#include <cassert>

using namespace minidayz;
using namespace minidayz::items;

namespace {

std::size_t find_item(const InventorySystem& inventory, std::uint16_t id) {
    for (std::size_t i = 0; i < inventory.capacity(); ++i) {
        const auto* slot = inventory.slot(i);
        if (slot && !slot->empty() && slot->item_id == id) return i;
    }
    return inventory.capacity();
}

void fill_inventory(InventorySystem& inventory) {
    for (std::uint16_t id = 151;; ++id) {
        if (!inventory.add(id, 1, 0, 100)) break;
    }
}

} // namespace

int main() {
    static_assert(kSourceGloveReturnCondition == 0);
    static_assert(source_glove_perk_value(701) == 1);
    static_assert(source_glove_perk_value(137) == 2);
    static_assert(source_glove_perk_value(757) == 3);
    static_assert(source_glove_perk_value(700) == 0);
    static_assert(source_glove_item_for_perk(1) == 701);
    static_assert(source_glove_item_for_perk(2) == 137);
    static_assert(source_glove_item_for_perk(3) == 757);
    static_assert(source_glove_item_for_perk(0) == 0);
    static_assert(source_glove_item_for_perk(4) == 0);
    static_assert(source_accessory_slot(757) == 0);

    // First glove equip: no old item, no return sound, selected item removed.
    {
        InventorySystem inventory;
        assert(inventory.add(757, 1, 0, 88, 12));
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, 0, {}, next, result));
        assert(next.item == 757 && next.condition == 88 &&
               next.fraction == 12);
        assert(!result.returned_old && result.returned_item == 0);
        assert(inventory.count(757) == 0);
    }

    // Work Gloves equip while NBC Gloves are worn: old 701 is returned with
    // source condition 0 and the pickup sound flag becomes true.
    {
        InventorySystem inventory;
        assert(inventory.add(757, 1, 0, 100));
        SourceAccessory old{701, 82, 44};
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, 0, old, next, result));
        assert(next.item == 757 && next.condition == 100);
        assert(result.returned_old && result.returned_item == 701);
        assert(inventory.count(757) == 0 && inventory.count(701) == 1);
        const auto slot = find_item(inventory, 701);
        assert(slot < inventory.capacity());
        const auto* item = inventory.slot(slot);
        assert(item->condition == 0 && item->fractional_loss == 0);
    }

    // Combat Gloves equip returns Work Gloves 757 with condition 0.
    {
        InventorySystem inventory;
        assert(inventory.add(137, 1, 0, 100));
        SourceAccessory old{757, 100, 0};
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, 0, old, next, result));
        assert(next.item == 137);
        assert(result.returned_old && result.returned_item == 757);
        const auto slot = find_item(inventory, 757);
        assert(slot < inventory.capacity());
        assert(inventory.slot(slot)->condition == 0);
    }

    // Source order: old glove is returned before selected glove removal.
    // A full bag loses the old glove, then frees the selected glove slot.
    {
        InventorySystem inventory;
        assert(inventory.add(137, 1, 0, 100));
        const auto selected = find_item(inventory, 137);
        fill_inventory(inventory);
        SourceAccessory old{757, 100, 0};
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, static_cast<int>(selected),
                                 old, next, result));
        assert(next.item == 137);
        assert(result.returned_item == 757 && !result.returned_old);
        assert(inventory.count(757) == 0 && inventory.count(137) == 0);
        assert(find_item(inventory, 137) == inventory.capacity());
    }

    // Removing worn Work Gloves returns item 757 with condition 0.
    {
        InventorySystem inventory;
        SourceAccessory old{757, 100, 0};
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, -1, old, next, result));
        assert(next.item == 0);
        assert(result.returned_old && result.returned_item == 757);
        const auto slot = find_item(inventory, 757);
        assert(slot < inventory.capacity());
        assert(inventory.slot(slot)->condition == 0);
    }

    // Removing into a full bag loses the old glove, as source ignores a
    // failed Check_space_inventory.
    {
        InventorySystem inventory;
        fill_inventory(inventory);
        SourceAccessory old{701, 100, 0};
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, -1, old, next, result));
        assert(next.item == 0);
        assert(result.returned_item == 701 && !result.returned_old);
        assert(inventory.count(701) == 0);
    }

    // A non-glove selected slot is refused without changing the inventory.
    {
        InventorySystem inventory;
        assert(inventory.add(49, 1, 0, 100));
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(!source_glove_swap(inventory, 0, {701, 100, 0}, next, result));
        assert(next.item == 0 && result.returned_item == 0);
        assert(inventory.count(49) == 1 && inventory.count(701) == 0);
    }
    return 0;
}
