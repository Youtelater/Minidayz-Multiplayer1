#include "minidayz/source_ground_place_items.hpp"

#include <cassert>
#include <cstdint>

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
    static_assert(kSourceFryingPanItemId == 132);
    static_assert(kSourceFryingPanGroundObject == 799);
    static_assert(kSourceRomeroHatchetItemId == 785);
    static_assert(kSourceRomeroHatchetGroundObject == 1391);
    static_assert(source_ground_place_item(132));
    static_assert(source_ground_place_item(785));
    static_assert(!source_ground_place_item(132 + 1));
    static_assert(source_ground_object_for_item(132) == 799);
    static_assert(source_ground_object_for_item(785) == 1391);
    static_assert(source_item_for_ground_object(799) == 132);
    static_assert(source_item_for_ground_object(1391) == 785);

    // Pan placement consumes one item and saves the exact condition.
    {
        InventorySystem inventory;
        assert(inventory.add(132, 1, 0, 73, 12));
        SourcePlacedGroundItem ground{};
        assert(source_place_ground_item(inventory, 0, true, ground) ==
               SourceGroundPlaceOutcome::placed);
        assert(ground.occupied && ground.item_id == 132 &&
               ground.ground_object == 799 && ground.condition == 73);
        assert(inventory.count(132) == 0);

        // Pickup returns the same condition and clears the ground object.
        assert(source_pickup_ground_item(ground, inventory) ==
               SourceGroundPickupOutcome::picked_up);
        assert(!ground.occupied && ground.item_id == 0);
        const auto slot = find_item(inventory, 132);
        assert(slot < inventory.capacity());
        const auto* item = inventory.slot(slot);
        assert(item->count == 1 && item->condition == 73 &&
               item->fractional_loss == 0);
    }

    // Hatchet placement obeys player var45: in vehicle refuses without
    // consuming the item or creating a ground object.
    {
        InventorySystem inventory;
        assert(inventory.add(785, 1, 0, 64, 33));
        SourcePlacedGroundItem ground{};
        assert(source_place_ground_item(inventory, 0, true, ground) ==
               SourceGroundPlaceOutcome::refused_in_vehicle);
        assert(!ground.occupied && ground.item_id == 0);
        assert(inventory.count(785) == 1);

        assert(source_place_ground_item(inventory, 0, false, ground) ==
               SourceGroundPlaceOutcome::placed);
        assert(ground.occupied && ground.item_id == 785 &&
               ground.ground_object == 1391 && ground.condition == 64);
        assert(inventory.count(785) == 0);

        assert(source_pickup_ground_item(ground, inventory) ==
               SourceGroundPickupOutcome::picked_up);
        const auto slot = find_item(inventory, 785);
        assert(slot < inventory.capacity());
        assert(inventory.slot(slot)->condition == 64 &&
               inventory.slot(slot)->fractional_loss == 0);
    }

    // Source pickup ignores Check_space_inventory failure and destroys the
    // ground object when the bag is full. The item is lost, not duplicated.
    {
        InventorySystem inventory;
        fill_inventory(inventory);
        SourcePlacedGroundItem ground{785, 1391, 88, true};
        assert(source_pickup_ground_item(ground, inventory) ==
               SourceGroundPickupOutcome::lost_no_space);
        assert(!ground.occupied && ground.item_id == 0);
        assert(inventory.count(785) == 0);
    }

    // Invalid item and mismatched ground object are refused atomically.
    {
        InventorySystem inventory;
        assert(inventory.add(49, 1, 0, 100));
        SourcePlacedGroundItem ground{};
        assert(source_place_ground_item(inventory, 0, false, ground) ==
               SourceGroundPlaceOutcome::invalid_item);
        assert(!ground.occupied && inventory.count(49) == 1);

        SourcePlacedGroundItem bad{132, 1391, 50, true};
        assert(source_pickup_ground_item(bad, inventory) ==
               SourceGroundPickupOutcome::none);
        assert(bad.occupied && inventory.count(132) == 0);
    }
    return 0;
}
