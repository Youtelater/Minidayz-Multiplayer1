#include "minidayz/equipment.hpp"
#include "minidayz/weather_source.hpp"
#include "minidayz/unity_302_equipment.hpp"
#include "minidayz/unity_302_melee.hpp"
#include "minidayz/source_battery_items.hpp"

#include <cassert>
#include <cmath>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    {
        SourceItemProtection p{};
        assert(source_item_protection(278, p));
        assert(p.warmth == 2.0f && p.helmet == 4.0f);
        assert(source_item_protection(279, p));
        assert(p.warmth == 1.0f && p.helmet == 0.0f);
        assert(source_item_protection(282, p));
        assert(p.warmth == 3.0f && p.helmet == 7.0f);
        assert(source_item_protection(416, p));
        assert(p.warmth == 0.0f && p.vest == 4.0f);
        assert(source_item_protection(875, p));
        assert(p.warmth == 2.0f && p.helmet == 5.0f);
        assert(source_item_protection(876, p));
        assert(p.warmth == 3.0f && p.helmet == 3.0f);
        EquipmentSlot slot{};
        assert(EquipmentSystem::source_slot_for_item(279, slot) &&
               slot == EquipmentSlot::head);
        assert(EquipmentSystem::source_slot_for_item(416, slot) &&
               slot == EquipmentSlot::vest);
        assert(EquipmentSystem::source_slot_for_item(219, slot) &&
               slot == EquipmentSlot::hands);
        assert(unity_302_equipment_category(280) == 38);
        assert(unity_302_equipment_category(416) == 17);
        assert(unity_302_item_accepts_9v_battery(789));
        assert(unity_302_item_accepts_9v_battery(279));
        assert(unity_302_item_accepts_9v_battery(297));
        assert(unity_302_item_accepts_9v_battery(1425));
        assert(!unity_302_item_accepts_9v_battery(278));
        assert(!unity_302_item_accepts_9v_battery(282));
        assert(!unity_302_item_accepts_9v_battery(290));
        assert(!unity_302_item_accepts_9v_battery(295));
        assert(!unity_302_item_accepts_9v_battery(299));
        assert(source_headgear_accepts_9v_battery(30));
        assert(source_headgear_accepts_9v_battery(42));
        assert(!source_headgear_accepts_9v_battery(40));
        assert(!source_headgear_accepts_9v_battery(48));
        assert(!source_headgear_accepts_9v_battery(59));
        assert(!source_headgear_accepts_9v_battery(61));
        assert(unity_302_is_ground_place_item(790));
        assert(unity_302_ground_place_target(790) == 789);
        assert(unity_302_is_ground_place_item(823));
        assert(unity_302_ground_place_target(823) == 279);
        assert(!unity_302_is_ground_place_item(789));
    }
    {
        EquipmentSystem mask;
        assert(mask.source_mask_filter_charge()==-1);
        assert(!mask.set_source_mask_filter_charge(100));
        EquipmentSnapshot snap{};
        snap.item_ids[0]=133;snap.conditions[0]=1;
        assert(mask.restore(snap));
        assert(mask.set_source_mask_filter_charge(10));
        assert(mask.source_mask_filter_charge()==10);
        assert(mask.set_source_mask_filter_charge(0));
        assert(mask.equipped(EquipmentSlot::underlayer)==133);
        assert(mask.source_mask_filter_charge()==0);
        EquipmentSystem restored;
        assert(restored.restore_with_fraction(mask.snapshot(),mask.fraction_snapshot()));
        assert(restored.equipped(EquipmentSlot::underlayer)==133);
        assert(restored.source_mask_filter_charge()==0);
        assert(restored.set_source_mask_filter_charge(5037));
        assert(restored.source_mask_filter_charge()==5037);
        assert(!restored.set_source_mask_filter_charge(10001));
        snap.item_ids[0]=256;
        assert(mask.restore(snap));
        assert(mask.source_mask_filter_charge()==-1);
    }
    {
        EquipmentSystem gear;
        InventorySystem bag;
        auto inner=EquipmentSlot::underlayer;
        auto head=EquipmentSlot::head;
        GroundItem helmet{256,1,84};
        assert(gear.equip_from_ground(bag,helmet,head));
        assert(bag.add(135,1,0,52,63));
        std::size_t slot=0;
        while(slot<bag.capacity() && bag.slot(slot)->item_id!=135)++slot;
        assert(gear.equip_from_inventory(bag,slot,inner));
        assert(gear.equipped(head)==256 && gear.source_mask_filter_charge()==5137);
        assert(gear.set_source_mask_filter_charge(3509));
        EquipmentSystem loaded;
        assert(loaded.restore_with_fraction(gear.snapshot(),gear.fraction_snapshot()));
        assert(loaded.equipped(head)==256 && loaded.equipped(inner)==135);
        GroundItem incompatible{252,1,67};
        assert(loaded.equip_from_ground(bag,incompatible,head));
        assert(incompatible.item_id==256 && incompatible.condition==84);
        assert(loaded.equipped(head)==252 && loaded.equipped(inner)==0);
        slot=0;
        while(slot<bag.capacity() && bag.slot(slot)->item_id!=135)++slot;
        assert(slot<bag.capacity());
        assert(bag.slot(slot)->condition==36 && bag.slot(slot)->fractional_loss==91);
        assert(!loaded.equip_from_inventory(bag,slot,inner));
        assert(bag.count(135)==1);
    }
    // Exact original source Game_events difficulty weather values.
    const auto& novice_cold = source_weather_cold(SurvivalDifficulty::novice);
    const auto& regular_cold = source_weather_cold(SurvivalDifficulty::regular);
    const auto& veteran_cold = source_weather_cold(SurvivalDifficulty::veteran);
    assert(novice_cold.day == 6.0f && novice_cold.night == 1.0f &&
           novice_cold.rain == 1.0f);
    assert(regular_cold.day == 7.0f && regular_cold.night == 2.0f &&
           regular_cold.rain == 2.0f);
    assert(veteran_cold.day == 8.0f && veteran_cold.night == 3.0f &&
           veteran_cold.rain == 3.0f);
    assert(kSourceWeatherCold[3].day == 9.0f); // Legend source event

    EquipmentSystem equipment;
    EquipmentSlot slot{};
    std::uint8_t repair_gain = 0;
    assert(source_item_repair_gain(39, SourceRepairTarget::pants, repair_gain) && repair_gain == 15);
    assert(source_item_repair_gain(39, SourceRepairTarget::outerwear, repair_gain) && repair_gain == 15);
    assert(source_item_repair_gain(39, SourceRepairTarget::backpack, repair_gain) && repair_gain == 15);
    assert(source_item_repair_gain(39, SourceRepairTarget::vest, repair_gain) && repair_gain == 15);
    assert(source_item_repair_gain(122, SourceRepairTarget::pants, repair_gain) && repair_gain == 25);
    assert(source_item_repair_gain(122, SourceRepairTarget::outerwear, repair_gain) && repair_gain == 25);
    assert(source_item_repair_gain(122, SourceRepairTarget::backpack, repair_gain) && repair_gain == 25);
    assert(source_item_repair_gain(122, SourceRepairTarget::vest, repair_gain) && repair_gain == 25);
    assert(source_item_repair_gain(35, SourceRepairTarget::helmet, repair_gain) && repair_gain == 50);
    assert(source_item_repair_gain(35, SourceRepairTarget::helmet_lite, repair_gain) && repair_gain == 25);
    assert(source_item_repair_gain(35, SourceRepairTarget::pants, repair_gain) && repair_gain == 50);
    assert(source_item_repair_gain(35, SourceRepairTarget::outerwear, repair_gain) && repair_gain == 50);
    assert(!source_item_repair_gain(35, SourceRepairTarget::backpack, repair_gain));
    assert(EquipmentSystem::source_slot_for_item(251, slot));
    assert(slot == EquipmentSlot::head);
    assert(EquipmentSystem::source_slot_for_item(303, slot));
    assert(slot == EquipmentSlot::pants);
    assert(EquipmentSystem::source_slot_for_item(355, slot));
    assert(slot == EquipmentSlot::outerwear);
    assert(EquipmentSystem::source_slot_for_item(402, slot));
    assert(slot == EquipmentSlot::vest);
    assert(EquipmentSystem::source_slot_for_item(158, slot));
    assert(slot == EquipmentSlot::weapon); // original firearm card
    assert(EquipmentSystem::source_slot_for_item(206, slot));
    assert(slot == EquipmentSlot::hands); // original melee/pickaxe card
    assert(EquipmentSystem::source_slot_for_item(244, slot));
    assert(EquipmentSystem::source_slot_for_item(850, slot) &&
           slot == EquipmentSlot::weapon);
    assert(EquipmentSystem::source_slot_for_item(879, slot) &&
           slot == EquipmentSlot::weapon);
    assert(!EquipmentSystem::source_slot_for_item(868, slot));
    assert(!EquipmentSystem::source_slot_for_item(866, slot));
    assert(!EquipmentSystem::source_slot_for_item(854, slot));
    assert(slot == EquipmentSlot::weapon); // Romero 77 Hatchet is a firearm
    assert(!EquipmentSystem::source_slot_for_item(137, slot)); // gloves are not a source equipment slot
    assert(!EquipmentSystem::source_slot_for_item(140, slot)); // no source footwear slot
    assert(!EquipmentSystem::source_slot_for_item(456, slot)); // civilian tent

    InventorySystem inventory;
    assert(inventory.add(251, 1));
    assert(inventory.add(264, 1));
    assert(inventory.add(18, 1));
    assert(equipment.equip_from_inventory(inventory, 0, EquipmentSlot::head));
    assert(equipment.equipped(EquipmentSlot::head) == 251);
    assert(inventory.count(251) == 0);
    assert(!equipment.equip_from_inventory(inventory, 1, EquipmentSlot::pants));

    // Replacing headgear returns the old item atomically.
    assert(equipment.equip_from_inventory(inventory, 1, EquipmentSlot::head));
    assert(equipment.equipped(EquipmentSlot::head) == 264);
    assert(inventory.count(251) == 1);
    assert(equipment.unequip_to_inventory(inventory, EquipmentSlot::head, 1));
    assert(equipment.equipped(EquipmentSlot::head) == 0);
    assert(inventory.count(264) == 1);

    const auto saved = equipment.snapshot();
    EquipmentSystem restored;
    assert(restored.restore(saved));
    auto invalid = saved;
    invalid.item_ids[static_cast<std::size_t>(EquipmentSlot::pants)] = 251;
    assert(!restored.restore(invalid));
    assert(restored.equipped(EquipmentSlot::head) == 0);

    InventorySystem pockets;
    EquipmentSystem outfit;
    pockets.bind_clothing_pockets(outfit.clothing_pockets());
    assert(pockets.available_slots()==6);
    assert(!pockets.add_to_slot(0,18,1));
    assert(pockets.add_to_slot(9,355,1,0,80,7));
    assert(outfit.equip_from_inventory(pockets,9,EquipmentSlot::outerwear));
    assert(pockets.available_slots()==9 && pockets.slot_enabled(2));
    assert(pockets.add_to_slot(0,18,1,0,100,0));
    assert(pockets.add_to_slot(1,39,1,0,100,0));
    assert(pockets.add_to_slot(2,35,1,0,100,0));
    for (std::size_t index=10;index<15;++index)
        assert(pockets.add_to_slot(index,251,1));
    assert(!outfit.unequip_to_inventory(pockets,EquipmentSlot::outerwear,9));
    assert(outfit.equipped(EquipmentSlot::outerwear)==355);
    assert(pockets.slot(0)->item_id==18 && pockets.available_slots()==9);
    for (std::size_t index=10;index<13;++index)
        assert(pockets.remove(index,1));
    assert(outfit.unequip_to_inventory(pockets,EquipmentSlot::outerwear,9));
    assert(!pockets.slot_enabled(0) && pockets.available_slots()==6);
    assert(pockets.count(18)==1 && pockets.count(39)==1 && pockets.count(35)==1);
    assert(pockets.slot(9)->condition==80 && pockets.slot(9)->fractional_loss==7);

    // A pre-pocket save can contain items in disabled cells. These stay
    // accessible for recovery after the equipped clothing is restored.
    InventorySystem old_pockets, loaded_pockets;
    assert(old_pockets.add_to_slot(1,18,1));
    assert(loaded_pockets.restore(old_pockets.snapshot()));
    loaded_pockets.bind_clothing_pockets(outfit.clothing_pockets());
    assert(loaded_pockets.slot(1)->item_id==18 && !loaded_pockets.slot_enabled(1));
    assert(!loaded_pockets.add_to_slot(1,18,1));
    assert(loaded_pockets.add_to_slot(9,1,1));
    assert(!loaded_pockets.move(1,9)); // swapping would fill a disabled pocket
    assert(loaded_pockets.slot(9)->item_id==1);
    assert(loaded_pockets.remove(9,1));
    assert(loaded_pockets.add_to_slot(9,18,1));
    assert(loaded_pockets.move(1,9));
    assert(loaded_pockets.slot(9)->count==2 && loaded_pockets.slot(1)->empty());

    assert(loaded_pockets.add_to_slot(10,303,1));
    assert(outfit.equip_from_inventory(loaded_pockets,10,EquipmentSlot::pants));
    assert(loaded_pockets.slot_enabled(3) && !loaded_pockets.slot_enabled(6));
    assert(loaded_pockets.add_to_slot(10,402,1));
    assert(outfit.equip_from_inventory(loaded_pockets,10,EquipmentSlot::vest));
    assert(loaded_pockets.slot_enabled(6) && loaded_pockets.slot_enabled(7));
    assert(!loaded_pockets.slot_enabled(8) && loaded_pockets.available_slots()==11);

    InventorySystem coat_pockets;
    EquipmentSystem coats;
    coat_pockets.bind_source_storage(coats.clothing_pockets());
    assert(coat_pockets.add_to_slot(9,352,1));
    assert(coats.equip_from_inventory(coat_pockets,9,EquipmentSlot::outerwear));
    assert(coat_pockets.slot_enabled(0) && !coat_pockets.slot_enabled(1));
    assert(coat_pockets.add_to_slot(0,18,1));
    assert(coat_pockets.add_to_slot(9,350,1));
    // A pocketless T-shirt and the retained old shirt/cargo cannot fit.
    assert(!coats.equip_from_inventory(coat_pockets,9,EquipmentSlot::outerwear));
    assert(coats.equipped(EquipmentSlot::outerwear)==352);
    assert(coat_pockets.slot(0)->item_id==18 && coat_pockets.slot(9)->item_id==350);

    InventorySystem tunic;
    EquipmentSystem garments;
    tunic.bind_source_storage(garments.clothing_pockets());
    assert(tunic.add_to_slot(9,350,1));
    assert(garments.equip_from_inventory(tunic,9,EquipmentSlot::outerwear));
    assert(tunic.available_slots()==1 && !tunic.slot_enabled(0));

    // Original map instance variables supply exact flat armor protection.
    SourceItemProtection protection{};
    assert(source_item_protection(251, protection));
    assert(protection.warmth == 2.0f);
    assert(protection.helmet == 4.0f);
    assert(source_item_protection(355, protection));
    assert(protection.warmth == 7.0f);
    assert(protection.outerwear == 2.0f);
    assert(source_item_protection(402, protection));
    assert(protection.vest == 3.0f);
    assert(source_item_protection(303, protection));
    assert(protection.warmth == 7.0f);
    assert(protection.pants == 2.0f);
    assert(source_item_protection(408, protection));
    assert(protection.vest == 20.0f);
    assert(!source_item_protection(450, protection));

    EquipmentSlot source_slot{};
    assert(EquipmentSystem::source_slot_for_item(410, source_slot));
    assert(source_slot == EquipmentSlot::vest);
    assert(EquipmentSystem::source_slot_for_item(411, source_slot));
    assert(source_slot == EquipmentSlot::vest);
    assert(EquipmentSystem::source_slot_for_item(412, source_slot));
    assert(source_slot == EquipmentSlot::vest);
    assert(source_item_protection(410, protection));
    assert(protection.vest == 10.0f);
    assert(source_item_protection(411, protection));
    assert(protection.vest == 20.0f);
    for(const auto id : {409u,413u,414u,415u}){
        assert(EquipmentSystem::source_slot_for_item(static_cast<std::uint16_t>(id),source_slot));
        assert(source_slot==EquipmentSlot::vest);
        assert(!EquipmentSystem::item_fits_slot(static_cast<std::uint16_t>(id),EquipmentSlot::outerwear));
    }
    InventorySystem cbrn_inventory;
    EquipmentSystem cbrn_equipment;
    assert(cbrn_inventory.add(410, 1));
    assert(cbrn_equipment.equip_from_inventory(
        cbrn_inventory, 0, EquipmentSlot::vest));
    assert(cbrn_equipment.protection().vest == 10.0f);

    EquipmentSystem armor;
    InventorySystem armor_inventory;
    assert(armor_inventory.add(251, 1));
    assert(armor_inventory.add(355, 1));
    assert(armor_inventory.add(402, 1));
    assert(armor_inventory.add(303, 1));
    assert(armor.equip_from_inventory(armor_inventory, 0, EquipmentSlot::head));
    assert(armor.equip_from_inventory(armor_inventory, 1, EquipmentSlot::outerwear));
    assert(armor.equip_from_inventory(armor_inventory, 2, EquipmentSlot::vest));
    assert(armor.equip_from_inventory(armor_inventory, 3, EquipmentSlot::pants));
    const auto armor_values = armor.protection();
    assert(armor_values.helmet == 4.0f);
    assert(armor_values.outerwear == 2.0f);
    assert(armor_values.vest == 3.0f);
    assert(armor_values.pants == 2.0f);
    assert(std::fabs(armor.temperature_offset() - 16.0f) < 0.0001f);
    assert(armor.day_cooling(7.0f) == -9.0f);
    assert(armor.day_cooling(6.0f) == -10.0f);

    PlayerState equipment_damage_state{};
    equipment_damage_state.health = 100.0f;
    PlayerSystem equipment_damage_player(equipment_damage_state);
    armor.apply_damage(equipment_damage_player, 20.0f);
    assert(equipment_damage_player.state().health == 91.0f);

    PlayerState protected_state{};
    protected_state.health = 100.0f;
    protected_state.alive = true;
    PlayerSystem protected_player(protected_state);
    protected_player.apply_damage(20.0f, armor_values);
    assert(protected_player.state().health == 91.0f);
    protected_player.apply_damage(5.0f, armor_values);
    assert(protected_player.state().health == 91.0f);

    // Original item warmth and protection values remain flat when the
    // separate native condition field changes; no proportional scaling exists
    // in the original Construct event logic.
    assert(armor.damage_condition(EquipmentSlot::head, 50));
    const auto worn_armor = armor.protection();
    assert(worn_armor.helmet == 4.0f);
    assert(worn_armor.outerwear == 2.0f);
    assert(worn_armor.vest == 3.0f);
    assert(worn_armor.pants == 2.0f);
    assert(std::fabs(armor.temperature_offset() - 16.0f) < 0.0001f);
    assert(armor.damage_condition(EquipmentSlot::pants, 50));
    assert(std::fabs(armor.temperature_offset() - 16.0f) < 0.0001f);
    assert(armor.damage_condition(EquipmentSlot::vest, 100));
    assert(armor.equipped(EquipmentSlot::vest) == 0);
    assert(armor.protection().vest == 0.0f);

    // Item condition survives equipping, snapshots and unequipping.
    InventorySystem condition_inventory;
    EquipmentSystem condition_equipment;
    assert(condition_inventory.add(251, 1, 0, 65));
    assert(condition_equipment.equip_from_inventory(
        condition_inventory, 0, EquipmentSlot::head));
    assert(condition_equipment.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::head)] == 65);
    EquipmentSystem condition_restored;
    const auto conditioned_equipment_snapshot = condition_equipment.snapshot();
    assert(condition_restored.restore(conditioned_equipment_snapshot));
    auto bad_equipment_condition = conditioned_equipment_snapshot;
    bad_equipment_condition.conditions[static_cast<std::size_t>(EquipmentSlot::head)] = 101;
    assert(!condition_restored.restore(bad_equipment_condition));
    assert(condition_restored.unequip_to_inventory(
        condition_inventory, EquipmentSlot::head, 0));
    assert(condition_inventory.slot(0)->condition == 65);

    assert(condition_equipment.damage_condition(EquipmentSlot::head, 25));
    assert(condition_equipment.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::head)] == 40);
    assert(condition_equipment.damage_condition(EquipmentSlot::head, 40));
    assert(condition_equipment.equipped(EquipmentSlot::head) == 0);
    assert(!condition_equipment.damage_condition(EquipmentSlot::head, 1));

    // Repair uses an absolute source-derived value and never resurrects a broken item.
    EquipmentSystem repair_equipment;
    InventorySystem repair_source;
    assert(repair_source.add(251, 1, 0, 35));
    assert(repair_equipment.equip_from_inventory(
        repair_source, 0, EquipmentSlot::head));
    assert(repair_equipment.restore_condition(EquipmentSlot::head, 80));
    assert(repair_equipment.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::head)] == 80);
    assert(!repair_equipment.restore_condition(EquipmentSlot::head, 80));
    assert(!repair_equipment.restore_condition(EquipmentSlot::head, 34));
    assert(!repair_equipment.restore_condition(EquipmentSlot::head, 101));
    assert(repair_equipment.damage_condition(EquipmentSlot::head, 80));
    assert(repair_equipment.equipped(EquipmentSlot::head) == 0);
    assert(!repair_equipment.restore_condition(EquipmentSlot::head, 100));

    // Original outerwear repair events: duct tape +15, epoxy glue +25,
    // sewing kit +50, with the source's 100-condition cap and item use.
    EquipmentSystem repaired_outerwear;
    InventorySystem repair_materials;
    assert(repair_materials.add(355, 1, 0, 40, 25));
    assert(repair_materials.add(39, 1));   // Duct Tape
    assert(repair_materials.add(122, 1));  // Epoxy Glue
    assert(repair_materials.add(35, 1));   // Sewing Kit
    assert(repaired_outerwear.equip_from_inventory(
        repair_materials, 0, EquipmentSlot::outerwear));
    assert(repaired_outerwear.repair_from_inventory(repair_materials, 1, SourceRepairTarget::outerwear));
    assert(repaired_outerwear.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::outerwear)] == 55);
    assert(repaired_outerwear.fraction_snapshot().fractional_loss[
        static_cast<std::size_t>(EquipmentSlot::outerwear)] == 25);
    assert(repair_materials.count(39) == 0);
    assert(repaired_outerwear.repair_from_inventory(repair_materials, 2, SourceRepairTarget::outerwear));
    assert(repaired_outerwear.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::outerwear)] == 80);
    assert(repair_materials.count(122) == 0);
    assert(repaired_outerwear.repair_from_inventory(repair_materials, 3, SourceRepairTarget::outerwear));
    assert(repaired_outerwear.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::outerwear)] == 100);
    assert(repaired_outerwear.fraction_snapshot().fractional_loss[
        static_cast<std::size_t>(EquipmentSlot::outerwear)] == 0);
    assert(repair_materials.count(35) == 0);
    assert(!repaired_outerwear.repair_from_inventory(repair_materials, 3, SourceRepairTarget::outerwear));

    // Repair clamps at 100 and never consumes a material for full or broken gear.
    EquipmentSystem clamped_outerwear;
    InventorySystem clamp_materials;
    assert(clamp_materials.add(355, 1, 0, 95));
    assert(clamp_materials.add(39, 1));
    assert(clamped_outerwear.equip_from_inventory(
        clamp_materials, 0, EquipmentSlot::outerwear));
    assert(clamped_outerwear.repair_from_inventory(clamp_materials, 1, SourceRepairTarget::outerwear));
    assert(clamped_outerwear.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::outerwear)] == 100);
    assert(clamp_materials.count(39) == 0);

    EquipmentSystem broken_outerwear;
    InventorySystem broken_materials;
    assert(broken_materials.add(355, 1, 0, 0));
    assert(broken_materials.add(39, 1));
    assert(broken_outerwear.equip_from_inventory(
        broken_materials, 0, EquipmentSlot::outerwear));
    assert(!broken_outerwear.repair_from_inventory(broken_materials, 1, SourceRepairTarget::outerwear));
    assert(broken_materials.count(39) == 1);

    // Source weapon repairs: Gun Cleaning Kit 36 on the firearm and
    // Whetstone 110 on the held melee item. Root item_activate
    // 6728682122612007 / 917573180028711 add 25 while the condition is
    // below 100, so a single use never passes the clamp.
    std::uint8_t weapon_gain = 0;
    assert(source_weapon_repair_gain(36, SourceRepairTarget::firearm, weapon_gain) &&
           weapon_gain == 25);
    assert(source_weapon_repair_gain(110, SourceRepairTarget::melee, weapon_gain) &&
           weapon_gain == 25);
    assert(!source_weapon_repair_gain(36, SourceRepairTarget::melee, weapon_gain));
    assert(!source_weapon_repair_gain(110, SourceRepairTarget::firearm, weapon_gain));
    assert(!source_weapon_repair_gain(35, SourceRepairTarget::firearm, weapon_gain));
    assert(!source_item_repair_gain(36, SourceRepairTarget::firearm, weapon_gain));

    EquipmentSystem gun_repair;
    InventorySystem gun_materials;
    assert(gun_materials.add(158, 1, 0, 40));
    assert(gun_materials.add(36, 1));
    assert(gun_repair.equip_from_inventory(gun_materials, 0, EquipmentSlot::weapon));
    assert(gun_repair.repair_from_inventory(
        gun_materials, 1, SourceRepairTarget::firearm));
    assert(gun_repair.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::weapon)] == 65);
    assert(gun_materials.count(36) == 0);
    // A second kit cannot push a worn weapon past the source 100 cap.
    EquipmentSystem capped_gun;
    InventorySystem capped_kit;
    assert(capped_kit.add(158, 1, 0, 90));
    assert(capped_kit.add(36, 1));
    assert(capped_gun.equip_from_inventory(capped_kit, 0, EquipmentSlot::weapon));
    assert(capped_gun.repair_from_inventory(
        capped_kit, 1, SourceRepairTarget::firearm));
    assert(capped_gun.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::weapon)] == 100);
    assert(capped_kit.count(36) == 0);

    EquipmentSystem axe_repair;
    InventorySystem axe_materials;
    assert(axe_materials.add(202, 1, 0, 40));
    assert(axe_materials.add(110, 1));
    assert(axe_repair.equip_from_inventory(axe_materials, 0, EquipmentSlot::hands));
    assert(axe_repair.repair_from_inventory(
        axe_materials, 1, SourceRepairTarget::melee));
    assert(axe_repair.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::hands)] == 65);
    assert(axe_materials.count(110) == 0);
    // The whetstone is not a firearm material and leaves the kit untouched.
    EquipmentSystem wrong_material;
    InventorySystem wrong_materials;
    assert(wrong_materials.add(158, 1, 0, 40));
    assert(wrong_materials.add(110, 1));
    assert(wrong_material.equip_from_inventory(
        wrong_materials, 0, EquipmentSlot::weapon));
    assert(!wrong_material.repair_from_inventory(
        wrong_materials, 1, SourceRepairTarget::firearm));
    assert(wrong_materials.count(110) == 1);

    // All source repair menu variants route to the proper equipment slot.
    EquipmentSystem helmet_repair;
    InventorySystem helmet_materials;
    assert(helmet_materials.add(251, 1, 0, 40));
    assert(helmet_materials.add(35, 1));
    assert(helmet_repair.equip_from_inventory(helmet_materials, 0, EquipmentSlot::head));
    assert(helmet_repair.repair_from_inventory(
        helmet_materials, 1, SourceRepairTarget::helmet));
    assert(helmet_repair.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::head)] == 90);

    EquipmentSystem light_helmet_repair;
    InventorySystem light_helmet_materials;
    assert(light_helmet_materials.add(251, 1, 0, 40));
    assert(light_helmet_materials.add(35, 1));
    assert(light_helmet_repair.equip_from_inventory(
        light_helmet_materials, 0, EquipmentSlot::head));
    assert(light_helmet_repair.repair_from_inventory(
        light_helmet_materials, 1, SourceRepairTarget::helmet_lite));
    assert(light_helmet_repair.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::head)] == 65);

    EquipmentSystem pants_repair;
    InventorySystem pants_materials;
    assert(pants_materials.add(303, 1, 0, 40));
    assert(pants_materials.add(39, 1));
    assert(pants_repair.equip_from_inventory(pants_materials, 0, EquipmentSlot::pants));
    assert(pants_repair.repair_from_inventory(
        pants_materials, 1, SourceRepairTarget::pants));
    assert(pants_repair.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::pants)] == 55);

    EquipmentSystem vest_repair;
    InventorySystem vest_materials;
    assert(vest_materials.add(402, 1, 0, 40));
    assert(vest_materials.add(122, 1));
    assert(vest_repair.equip_from_inventory(vest_materials, 0, EquipmentSlot::vest));
    assert(vest_repair.repair_from_inventory(
        vest_materials, 1, SourceRepairTarget::vest));
    assert(vest_repair.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::vest)] == 65);

    // Backpack repairs share this public equipment repair entry point but
    // mutate the backpack condition owned by InventorySystem.
    EquipmentSystem backpack_repair_dispatch;
    InventorySystem backpack_repair_inventory;
    assert(backpack_repair_inventory.add(450, 1, 0, 40));
    assert(backpack_repair_inventory.add(39, 1));
    assert(backpack_repair_inventory.add(122, 1));
    assert(backpack_repair_inventory.equip_backpack_from_slot(0));
    assert(backpack_repair_dispatch.repair_from_inventory(
        backpack_repair_inventory, 1, SourceRepairTarget::backpack));
    assert(backpack_repair_inventory.equipped_backpack_condition() == 55);
    assert(backpack_repair_inventory.count(39) == 0);
    assert(backpack_repair_dispatch.repair_from_inventory(
        backpack_repair_inventory, 2, SourceRepairTarget::backpack));
    assert(backpack_repair_inventory.equipped_backpack_condition() == 80);
    assert(backpack_repair_inventory.count(122) == 0);
    assert(!backpack_repair_dispatch.repair_from_inventory(
        backpack_repair_inventory, 2, SourceRepairTarget::backpack));

    // Failed replacement must leave both inventory and equipment unchanged.
    EquipmentSystem atomic;
    InventorySystem full;
    assert(atomic.restore(EquipmentSnapshot{{251, 0, 0, 0, 0, 0, 0}}));
    for (std::uint16_t id = 1; id <= 15; ++id) assert(full.add(id, 1));
    assert(full.add(264, 1) == false);
    // Source-authenticated subpercent damage must follow a held weapon
    // through equipping, saving and unequipping without rounding away 0.25%.
    InventorySystem fraction_inventory;
    EquipmentSystem fractional_gear;
    assert(fraction_inventory.add(244, 1, 0, 100));
    assert(fraction_inventory.damage_condition_hundredths(0, 25));
    assert(fractional_gear.equip_from_inventory(
        fraction_inventory,0,EquipmentSlot::weapon));
    const auto held=static_cast<std::size_t>(EquipmentSlot::weapon);
    assert(fractional_gear.snapshot().item_ids[held] == 244);
    assert(fractional_gear.snapshot().conditions[held] == 100);
    assert(fractional_gear.fraction_snapshot().fractional_loss[held] == 25);
    assert(!fractional_gear.apply_verified_wear_action(
        EquipmentSlot::weapon,6904772320561696ULL,875054325568454ULL,
        744011060201717ULL,false,false));
    assert(fractional_gear.apply_verified_wear_action(
        EquipmentSlot::weapon,6904772320561696ULL,875054325568454ULL,
        744011060201717ULL,true,false));
    assert(fractional_gear.fraction_snapshot().fractional_loss[held] == 50);
    assert(!fractional_gear.apply_verified_wear_action(
        EquipmentSlot::weapon,6904772320561696ULL,875054325568454ULL,
        744011060201717ULL,true,true));
    EquipmentSystem fraction_loaded;
    assert(fraction_loaded.restore_with_fraction(
        fractional_gear.snapshot(),fractional_gear.fraction_snapshot()));
    auto bad_fraction=fractional_gear.fraction_snapshot();
    bad_fraction.fractional_loss[held]=255;
    assert(!fraction_loaded.restore_with_fraction(
        fractional_gear.snapshot(),bad_fraction));
    assert(fraction_loaded.fraction_snapshot().fractional_loss[held] == 50);
    assert(fraction_loaded.unequip_to_inventory(
        fraction_inventory,EquipmentSlot::weapon,0));
    assert(fraction_inventory.slot(0)->item_id == 244);
    assert(fraction_inventory.slot(0)->condition == 100);
    assert(fraction_inventory.slot(0)->fractional_loss == 50);

    // The original inventory screenshot has a separate melee tool and
    // rifle card. Preserve BOTH across native equipment and save cycles.
    InventorySystem dual_inventory;
    EquipmentSystem dual_gear;
    assert(dual_inventory.add(206,1));
    assert(dual_inventory.add(158,1));
    assert(dual_gear.equip_from_inventory(dual_inventory,0,EquipmentSlot::hands));
    assert(dual_gear.equip_from_inventory(dual_inventory,1,EquipmentSlot::weapon));
    assert(dual_gear.equipped(EquipmentSlot::hands)==206);
    assert(dual_gear.equipped(EquipmentSlot::weapon)==158);
    EquipmentSystem dual_saved;
    assert(dual_saved.restore_with_fraction(
        dual_gear.snapshot(),dual_gear.fraction_snapshot()));
    assert(dual_saved.equipped(EquipmentSlot::hands)==206);
    assert(dual_saved.equipped(EquipmentSlot::weapon)==158);
    assert(dual_saved.unequip_to_inventory(dual_inventory,EquipmentSlot::weapon,0));
    assert(dual_inventory.count(158)==1);
    assert(dual_saved.equipped(EquipmentSlot::hands)==206);
    // Existing save v19 stored an active firearm in Hands. It must now
    // migrate to the correct source weapon slot with its fractional wear.
    EquipmentSnapshot legacy_gun{};
    legacy_gun.item_ids[static_cast<std::size_t>(EquipmentSlot::hands)]=158;
    legacy_gun.conditions[static_cast<std::size_t>(EquipmentSlot::hands)]=68;
    EquipmentFractionSnapshot legacy_wear{};
    legacy_wear.fractional_loss[static_cast<std::size_t>(EquipmentSlot::hands)]=42;
    EquipmentSystem migrated;
    assert(migrated.restore_with_fraction(legacy_gun,legacy_wear));
    assert(migrated.equipped(EquipmentSlot::hands)==0);
    assert(migrated.equipped(EquipmentSlot::weapon)==158);
    assert(migrated.snapshot().conditions[
        static_cast<std::size_t>(EquipmentSlot::weapon)]==68);
    assert(migrated.fraction_snapshot().fractional_loss[
        static_cast<std::size_t>(EquipmentSlot::weapon)]==42);

    // Some legacy native records had both firearm and melee categories
    // reversed. Restore both atomically with their independent condition
    // and sub-percent wear instead of rejecting a valid survivor save.
    EquipmentSnapshot reversed{};
    reversed.item_ids[static_cast<std::size_t>(EquipmentSlot::hands)]=158;
    reversed.conditions[static_cast<std::size_t>(EquipmentSlot::hands)]=71;
    reversed.item_ids[static_cast<std::size_t>(EquipmentSlot::weapon)]=206;
    reversed.conditions[static_cast<std::size_t>(EquipmentSlot::weapon)]=84;
    EquipmentFractionSnapshot reversed_wear{};
    reversed_wear.fractional_loss[static_cast<std::size_t>(EquipmentSlot::hands)]=23;
    reversed_wear.fractional_loss[static_cast<std::size_t>(EquipmentSlot::weapon)]=67;
    EquipmentSystem swapped;
    assert(swapped.restore_with_fraction(reversed,reversed_wear));
    assert(swapped.equipped(EquipmentSlot::hands)==206);
    assert(swapped.equipped(EquipmentSlot::weapon)==158);
    assert(swapped.snapshot().conditions[static_cast<std::size_t>(
        EquipmentSlot::hands)]==84);
    assert(swapped.snapshot().conditions[static_cast<std::size_t>(
        EquipmentSlot::weapon)]==71);
    assert(swapped.fraction_snapshot().fractional_loss[
        static_cast<std::size_t>(EquipmentSlot::hands)]==67);
    assert(swapped.fraction_snapshot().fractional_loss[
        static_cast<std::size_t>(EquipmentSlot::weapon)]==23);

    // A 99.75%-exact jacket displays as 100% with the source byte
    // compatibility field, but it is still legitimately repairable.
    EquipmentSystem subpercent_jacket;
    InventorySystem jacket_inventory;
    assert(jacket_inventory.add(350,1,0,100,25));
    assert(jacket_inventory.add(39,1));
    assert(subpercent_jacket.equip_from_inventory(
        jacket_inventory,0,EquipmentSlot::outerwear));
    assert(subpercent_jacket.repair_from_inventory(
        jacket_inventory,1,SourceRepairTarget::outerwear));
    const auto outer=static_cast<std::size_t>(EquipmentSlot::outerwear);
    assert(subpercent_jacket.snapshot().conditions[outer]==100);
    assert(subpercent_jacket.fraction_snapshot().fractional_loss[outer]==0);
    assert(jacket_inventory.count(39)==0);

    // MP quick pistol uses a THIRD independent weapon slot, whose allowed
    // item IDs are extracted from root mp_kit.js and mp_players.js.
    InventorySystem quick_bag;
    EquipmentSystem quick_gear;
    assert(quick_bag.add(151,1,0,88,37));  // source MP handgun
    assert(quick_bag.add(170,1,0,92,23));  // source MP handgun
    assert(quick_bag.add(158,1));           // rifle, not MP handgun
    assert(!quick_gear.equip_quick_pistol_from_inventory(quick_bag,2));
    assert(quick_bag.count(158)==1);
    assert(quick_gear.equip_quick_pistol_from_inventory(quick_bag,0));
    assert(quick_gear.quick_pistol()==151);
    assert(quick_gear.quick_pistol_snapshot().condition==88);
    assert(quick_gear.quick_pistol_snapshot().fractional_loss==37);
    assert(quick_gear.equip_quick_pistol_from_inventory(quick_bag,1));
    assert(quick_gear.quick_pistol()==170);
    assert(quick_bag.count(151)==1);
    assert(quick_gear.damage_quick_pistol_hundredths(625));
    assert(quick_gear.quick_pistol_snapshot().condition==86);
    assert(quick_gear.quick_pistol_snapshot().fractional_loss==48);
    EquipmentSystem restored_quick;
    assert(restored_quick.restore_quick_pistol(
        quick_gear.quick_pistol_snapshot()));
    assert(restored_quick.quick_pistol()==170);
    assert(!restored_quick.restore_quick_pistol({158,100,0}));
    assert(restored_quick.quick_pistol()==170);
    assert(!restored_quick.restore_quick_pistol({170,101,0}));
    assert(restored_quick.unequip_quick_pistol_to_inventory(quick_bag,3));
    assert(restored_quick.quick_pistol()==0);
    assert(quick_bag.count(170)==1);
    assert(quick_bag.slot(3)->condition==86);
    assert(quick_bag.slot(3)->fractional_loss==48);
    restored_quick.clear();
    assert(restored_quick.quick_pistol_snapshot().condition==100);

    {
        // Source-derived reload, partial transfer, full guard, independent
        // quick slot, no duplicate rounds on swapping/unequipping.
        InventorySystem inv;
        EquipmentSystem eq;
        assert(inv.add_to_slot(0,158,1));
        assert(eq.equip_from_inventory(inv,0,EquipmentSlot::weapon));
        assert(inv.add_to_slot(1,11,10));
        assert(!eq.reload_from_inventory(inv,0,false));
        const auto* rule=eq.reload_from_inventory(inv,1,false);
        assert(rule && eq.loaded_ammo(false).count==10 && inv.count(11)==0);
        assert(inv.add_to_slot(1,11,30));
        assert(eq.reload_from_inventory(inv,1,false));
        assert(eq.loaded_ammo(false).count==30 && inv.count(11)==10);
        assert(!eq.reload_from_inventory(inv,1,false));
        assert(inv.count(11)==10);
        assert(inv.add_to_slot(2,151,1));
        assert(eq.equip_quick_pistol_from_inventory(inv,2));
        assert(inv.add_to_slot(2,12,5));
        assert(eq.reload_from_inventory(inv,2,true));
        assert(eq.loaded_ammo(true).count==5 && eq.loaded_ammo(false).count==30);
        auto snapshot=eq.loaded_ammo_snapshot();
        assert(eq.restore_loaded_ammo(snapshot));
        auto invalid=snapshot;invalid.primary.count=65535;
        assert(!eq.restore_loaded_ammo(invalid));
        assert(eq.unequip_to_inventory(inv,EquipmentSlot::weapon,0));
        assert(eq.loaded_ammo(false).count==0 && inv.count(11)==10);
        assert(inv.slot(0)->weapon.loaded.count==30);
        assert(eq.equip_from_inventory(inv,0,EquipmentSlot::weapon));
        assert(eq.loaded_ammo(false).count==30 && inv.count(11)==10);
        assert(inv.add_to_slot(0,76,1));
        assert(eq.attach_from_inventory(inv,0,false));
        assert(eq.weapon_state(false).scope==1);
        assert(eq.unequip_to_inventory(inv,EquipmentSlot::weapon,0));
        assert(inv.slot(0)->weapon.scope==1 && inv.slot(0)->weapon.loaded.count==30);
        assert(eq.equip_from_inventory(inv,0,EquipmentSlot::weapon));
        assert(eq.detach_to_inventory(inv,17,false));
        assert(eq.weapon_state(false).scope==0 && inv.count(76)==1);
        assert(eq.loaded_ammo(true).count==5);
        // Source firing consumes one loaded round; the last round clears the
        // loaded ammo type so the existing snapshot validity stays true.
        for(int round=0;round<5;++round) assert(eq.consume_loaded_ammo(true));
        assert(eq.loaded_ammo(true).count==0 && eq.loaded_ammo(true).ammo==0);
        assert(!eq.consume_loaded_ammo(true));
        assert(eq.consume_loaded_ammo(false));
        assert(eq.loaded_ammo(false).count==29);
        auto empty_snapshot=eq.loaded_ammo_snapshot();
        assert(eq.restore_loaded_ammo(empty_snapshot));
        SourceReloadTimeline animation;
        unsigned events=0;
        assert(animation.begin(*rule,false,rule->seconds,[&](unsigned family,unsigned step){
            assert(family==rule->family && step==events);++events;
        }));
        assert(events==1 && animation.frame()==0);
        animation.update(rule->seconds*0.5f,[&](unsigned,unsigned step){
            assert(step==events);++events;
        });
        assert(events==2 && animation.frame()==9);
        animation.update(rule->seconds,[&](unsigned,unsigned step){
            assert(step==events);++events;
        });
        assert(events==3 && !animation.busy());
    }
    {
        // Batch 14: PMAG D-50 var22, Harris bipod var23 and bayonet state.
        InventorySystem inv;
        EquipmentSystem eq;
        assert(inv.add_to_slot(0,248,1));
        assert(eq.equip_from_inventory(inv,0,EquipmentSlot::weapon));
        assert(inv.add_to_slot(1,817,1));
        assert(eq.attach_from_inventory(inv,1,false));
        assert(eq.weapon_state(false).var22==1 && inv.count(817)==0);
        assert(inv.add_to_slot(2,817,1));
        assert(!eq.attach_from_inventory(inv,2,false));
        assert(inv.count(817)==1 && eq.weapon_state(false).var22==1);
        assert(inv.add_to_slot(3,138,40));
        assert(inv.add_to_slot(4,138,10));
        const auto* pmag_rule=eq.reload_from_inventory(inv,3,false);
        assert(pmag_rule && eq.loaded_ammo(false).count==40);
        assert(eq.reload_from_inventory(inv,4,false));
        assert(eq.loaded_ammo(false).count==50 && inv.count(138)==0);
        assert(eq.detach_to_inventory(inv,22,false));
        assert(eq.weapon_state(false).var22==0 && inv.count(817)==2);

        InventorySystem sr_inv;
        EquipmentSystem sr;
        assert(sr_inv.add_to_slot(0,249,1));
        assert(sr.equip_from_inventory(sr_inv,0,EquipmentSlot::weapon));
        assert(sr_inv.add_to_slot(1,820,1));
        assert(sr.attach_from_inventory(sr_inv,1,false));
        assert(sr.weapon_state(false).var23==1 && sr_inv.count(820)==0);
        assert(sr.detach_to_inventory(sr_inv,23,false));
        assert(sr.weapon_state(false).var23==0 && sr_inv.count(820)==1);

        InventorySystem bayonet_inv;
        EquipmentSystem bayonet_eq;
        assert(bayonet_inv.add_to_slot(0,159,1));
        assert(bayonet_eq.equip_from_inventory(bayonet_inv,0,EquipmentSlot::weapon));
        assert(bayonet_inv.add_to_slot(1,1406,1,0,77));
        assert(bayonet_eq.attach_from_inventory(bayonet_inv,1,false));
        assert(bayonet_eq.weapon_state(false).silencer==9 &&
               bayonet_eq.weapon_state(false).var23==77 &&
               bayonet_inv.count(1406)==0);
        assert(bayonet_eq.detach_to_inventory(bayonet_inv,18,false));
        assert(bayonet_eq.weapon_state(false).silencer==0 &&
               bayonet_eq.weapon_state(false).var23==0 &&
               bayonet_inv.count(1406)==1);
        for(std::size_t i=0;i<bayonet_inv.capacity();++i){
            const auto* blade=bayonet_inv.slot(i);
            if(blade && blade->item_id==1406){assert(blade->condition==77);break;}
        }
    }
    {
        // Batch 15: 40mm Pox Grenade 794 uses the launcher reload rows.
        assert(source_max_stack(794)==10);
        const auto* mgl=source_reload_rule(230,794);
        assert(mgl && mgl->ammo==794 && mgl->capacity==6 &&
               mgl->family==10 && mgl->seconds==2.5f);
        const auto* m79=source_reload_rule(234,794);
        assert(m79 && m79->ammo==794 && m79->capacity==1 &&
               m79->family==8 && m79->seconds==3.0f);
        InventorySystem pox_inv;
        EquipmentSystem pox_eq;
        assert(pox_inv.add_to_slot(0,230,1));
        assert(pox_eq.equip_from_inventory(pox_inv,0,EquipmentSlot::weapon));
        assert(pox_inv.add_to_slot(1,794,10));
        const auto* loaded=pox_eq.reload_from_inventory(pox_inv,1,false);
        assert(loaded && loaded->ammo==794 &&
               pox_eq.loaded_ammo(false).ammo==794 &&
               pox_eq.loaded_ammo(false).count==6 && pox_inv.count(794)==4);
        assert(pox_eq.consume_loaded_ammo(false));
        assert(pox_eq.reload_from_inventory(pox_inv,1,false));
        assert(pox_eq.loaded_ammo(false).count==6 && pox_inv.count(794)==3);

        InventorySystem m79_inv;
        EquipmentSystem m79_eq;
        assert(m79_inv.add_to_slot(0,234,1));
        assert(m79_eq.equip_from_inventory(m79_inv,0,EquipmentSlot::weapon));
        assert(m79_inv.add_to_slot(1,794,2));
        const auto* one=m79_eq.reload_from_inventory(m79_inv,1,false);
        assert(one && m79_eq.loaded_ammo(false).ammo==794 &&
               m79_eq.loaded_ammo(false).count==1 && m79_inv.count(794)==1);
    }
    return 0;
}
