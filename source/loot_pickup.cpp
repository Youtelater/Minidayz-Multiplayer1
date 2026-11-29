#include "minidayz/equipment.hpp"
#include "minidayz/ground_loot.hpp"
#include "minidayz/generated/original_initial_building_loot.hpp"

namespace minidayz::items {

bool GroundLootSystem::equip_or_pickup_nearest(
    InventorySystem& inventory, EquipmentSystem& equipment,
    float x, float y, float radius, GroundLootAccess access) noexcept {
    const auto* item = nearest(x, y, radius, access);
    return item && equip_or_pickup_at(inventory, equipment,
        static_cast<std::size_t>(item - entries_.data()), x, y, radius, access);
}

bool GroundLootSystem::equip_or_pickup_at(
    InventorySystem& inventory, EquipmentSystem& equipment,
    std::size_t index, float x, float y, float radius, GroundLootAccess access) noexcept {
    if (!reachable(index, x, y, radius) || !access.allows(entries_[index])) return false;
    auto item = entries_[index].item;
    EquipmentSlot slot{};
    bool picked;
    // Source picky separates world equipment from carryable inventory items.
    // Shirt 351 has no world object and can only occur in test or older data.
    if (is_backpack_item(item.item_id))
        picked = inventory.equip_bag_from_ground(item);
    else if (item.item_id != kSourceUnspawnableItem &&
             EquipmentSystem::source_slot_for_item(item.item_id, slot))
        picked = equipment.equip_from_ground(inventory, item, slot);
    else
        picked = inventory.pickup(item);
    if (!picked) return false;
    finish_pickup(index, item);
    return true;
}

} // namespace minidayz::items
