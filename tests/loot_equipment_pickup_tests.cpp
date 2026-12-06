#include "minidayz/equipment.hpp"
#include "minidayz/ground_loot.hpp"
#include "minidayz/source_loot_reach.hpp"
#include "minidayz/terrain_source_collision.hpp"

#include <cassert>

using namespace minidayz::items;

static void pickup_respects_solid_walls() {
    using namespace minidayz;
    // Actual tent foundation mask has solid side walls and an open entrance.
    struct Scene {
        WorldPoint player{-27, 0};
        WorldPlacement wall{};
    } scene;
    scene.wall.object = 398;
    scene.wall.width = 49;
    scene.wall.height = 65;
    scene.wall.origin_x = 25.0f / 49;
    scene.wall.origin_y = 33.0f / 65;
    scene.wall.scale_x = 1;
    const GroundLootAccess access{&scene,
        [](const void* context, const GroundLootEntry& item) noexcept {
            const auto& world = *static_cast<const Scene*>(context);
            return source_loot_path_is_clear(world.player.x, world.player.y,
                item.x, item.y, [&world](float x, float y) noexcept {
                    return terrain::source_world_solid_mask_contains(world.wall, x, y);
                });
        }};
    EquipmentSystem gear;
    InventorySystem bag;
    GroundLootSystem ground;
    assert(ground.add({352, 1}, -18, 0));
    assert(ground.add({1, 1}, -41, 0));
    assert(!access.allows(*ground.entry(0)));
    assert(access.allows(*ground.entry(1)));
    assert(!ground.equip_or_pickup_at(bag, gear, 0, scene.player.x, scene.player.y,
                                     kSourceLootReach, access));
    assert(gear.equipped(EquipmentSlot::outerwear) == 0 && ground.count() == 2);
    assert(ground.equip_or_pickup_nearest(bag, gear, scene.player.x, scene.player.y,
                                          kSourceLootReach, access));
    assert(bag.count(1) == 1 && ground.count() == 1 && ground.entry(0)->item.item_id == 352);
    assert(!ground.equip_or_pickup_nearest(bag, gear, scene.player.x, scene.player.y,
                                           kSourceLootReach, access));

    // The same physical mask leaves a path through the entrance.
    ground.clear();
    scene.player = {0, 39};
    assert(ground.add({352, 1}, 0, 24));
    assert(ground.equip_or_pickup_at(bag, gear, 0, scene.player.x, scene.player.y,
                                    kSourceLootReach, access));
    assert(gear.equipped(EquipmentSlot::outerwear) == 352 && ground.count() == 0);
}

static void tear_equipped_source_action(){
    EquipmentSystem gear;
    InventorySystem bag;
    GroundLootSystem ground;
    bag.bind_source_storage(gear.clothing_pockets());
    assert(ground.add({352,1,50},10,10));
    assert(ground.equip_or_pickup_at(bag,gear,0,10,10,20));
    assert(gear.can_tear_equipped(EquipmentSlot::outerwear));
    assert(bag.add_to_slot(0,1,1));
    assert(bag.add_to_slot(9,2,1));
    assert(gear.tear_equipped(bag,ground,EquipmentSlot::outerwear,10,10));
    assert(!gear.equipped(EquipmentSlot::outerwear));
    assert(!bag.slot_enabled(0) && bag.count(1)==0 && bag.count(2)==1);
    assert(ground.count()==2 && ground.entry(0)->item.item_id==1 &&
           ground.entry(1)->item.item_id==26);
    assert(!gear.tear_equipped(bag,ground,EquipmentSlot::outerwear,10,10));
    assert(ground.add({256,1},10,10));
    assert(ground.equip_or_pickup_at(bag,gear,2,10,10,20));
    assert(!gear.can_tear_equipped(EquipmentSlot::head));
    assert(!gear.tear_equipped(bag,ground,EquipmentSlot::head,10,10));
    assert(gear.equipped(EquipmentSlot::head)==256);
}
int main() {
    tear_equipped_source_action();
    pickup_respects_solid_walls();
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
