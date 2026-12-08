#include "minidayz/equipment.hpp"
#include "minidayz/ground_loot.hpp"
#include "minidayz/generated/original_initial_building_loot.hpp"
#include "minidayz/source_inventory_gui_icons.hpp"
#include <memory>
#include <new>

namespace minidayz::items {

// Original Sub_menu events 4137902571418443 and 8700590125288799
// offer Tear for outerwear GUI frames 2,3,11,1,4,15 and Rags_helmet
// for helmet frame 18. Resolve using the exact Pick_player_item GUI mapping.
bool EquipmentSystem::can_tear_equipped(EquipmentSlot slot) const noexcept {
    const auto id=equipped(slot);
    if(!id)return false;
    const auto icon=ui::original_gui_icon(id);
    if(slot==EquipmentSlot::head)return icon.object==5 && icon.frame==18;
    if(slot!=EquipmentSlot::outerwear || icon.object!=9)return false;
    switch(icon.frame){
    case 2: case 3: case 11: case 1: case 4: case 15: return true;
    default:return false;
    }
}

bool EquipmentSystem::tear_equipped(InventorySystem& inventory,GroundLootSystem& ground,
    EquipmentSlot slot,float x,float y) noexcept {
    if(!can_tear_equipped(slot))return false;
    auto next_inventory=inventory;
    auto next_equipment=*this;
    // Use heap for the native bounded ground list; no large stack copy.
    auto next_ground=std::unique_ptr<GroundLootSystem>(
        new(std::nothrow) GroundLootSystem(ground));
    if(!next_ground)return false;
    // Tear parent 4543372843486774 calls Drop_slot(1..3,Outerwear).
    // Do not relocate or destroy pocket contents when the shirt is torn.
    if(slot==EquipmentSlot::outerwear)
        for(std::size_t i=0;i<3;++i){
            const auto* item=next_inventory.slot(i);
            if(item && !item->empty() &&
                !next_ground->drop_from_inventory(next_inventory,i,0,x,y))return false;
        }
    const auto index=static_cast<std::size_t>(slot);
    next_equipment.state_.item_ids[index]=0;
    next_equipment.state_.conditions[index]=100;
    next_equipment.fractions_.fractional_loss[index]=0;
    if(!next_inventory.change_clothing_pockets(next_equipment.clothing_pockets()))return false;
    // Original events 1712694223552946 / 2208237799005683 return one rag
    // through Check_space_inventory. Preserve the result if storage is full.
    if(!next_inventory.add(26,1) &&
       !next_ground->add({26,1,kUseSourceItemCondition},x,y))return false;
    inventory=next_inventory;
    ground=*next_ground;
    *this=next_equipment;
    return true;
}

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
    else if (item.item_id != kSourceUnspawnableItem && !source_inner_headgear(item.item_id) &&
             EquipmentSystem::source_slot_for_item(item.item_id, slot))
        picked = equipment.equip_from_ground(inventory, item, slot);
    else
        picked = inventory.pickup(item);
    if (!picked) return false;
    finish_pickup(index, item);
    return true;
}

} // namespace minidayz::items
