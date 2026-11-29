#include "minidayz/equipment.hpp"
#include "minidayz/ground_loot.hpp"

#include <cassert>

using namespace minidayz::items;

int main() {
    EquipmentSystem equipment;
    InventorySystem inventory;
    GroundLootSystem ground;
    inventory.bind_source_storage(equipment.clothing_pockets());
    assert(inventory.add_to_slot(9, 1, 1));  // The hand slot is already occupied.

    assert(ground.add({352, 1, 73, 25}, 10, 10));
    assert(!ground.equip_or_pickup_at(inventory, equipment, 0, 10, 40, 20));
    assert(ground.equip_or_pickup_nearest(inventory, equipment, 10, 10, 20));
    assert(equipment.equipped(EquipmentSlot::outerwear) == 352);
    assert(inventory.count(352) == 0 && inventory.count(1) == 1);
    assert(inventory.slot_enabled(0));
    assert(ground.count() == 0);

    assert(ground.add({350, 1}, 10, 10));
    assert(ground.equip_or_pickup_at(inventory, equipment, 0, 10, 10, 20));
    assert(equipment.equipped(EquipmentSlot::outerwear) == 350);
    assert(inventory.count(352) == 0 && ground.count() == 1);
    assert(ground.entry(0)->item.item_id == 352);
    assert(ground.entry(0)->item.condition == 73);
    assert(ground.entry(0)->item.fractional_loss == 25);
    ground.clear();

    assert(ground.add({450, 1, 64, 25}, 10, 10));
    assert(ground.equip_or_pickup_nearest(inventory, equipment, 10, 10, 20));
    assert(inventory.equipped_backpack() == 450 && ground.count() == 0);
    assert(inventory.count(450) == 0 && inventory.equipped_backpack_condition() == 64);
    assert(inventory.add_to_slot(19, 2, 1));
    assert(ground.add({453, 1}, 10, 10));
    assert(!ground.equip_or_pickup_nearest(inventory, equipment, 10, 10, 20));
    assert(inventory.equipped_backpack() == 450 && inventory.slot(19)->item_id == 2);
    assert(ground.entry(0)->item.item_id == 453);
    assert(inventory.remove(19, 1));
    assert(ground.equip_or_pickup_nearest(inventory, equipment, 10, 10, 20));
    assert(inventory.equipped_backpack() == 453 && ground.count() == 1);
    assert(ground.entry(0)->item.item_id == 450 && ground.entry(0)->item.fractional_loss == 25);
    ground.clear();

    assert(ground.add({11, 10}, 10, 10));
    assert(ground.equip_or_pickup_nearest(inventory, equipment, 10, 10, 20));
    assert(inventory.count(11) == 10 && ground.count() == 0);
    assert(ground.add({158, 1}, 10, 10));
    assert(ground.equip_or_pickup_nearest(inventory, equipment, 10, 10, 20));
    assert(equipment.equipped(EquipmentSlot::weapon) == 158 && inventory.count(158) == 0);
}
