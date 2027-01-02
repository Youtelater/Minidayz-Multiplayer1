#include "minidayz/source_glove_swap.hpp"
#include "minidayz/source_boot_swap.hpp"
#include "minidayz/source_player_altmove.hpp"
#include "minidayz/source_corpse_loot.hpp"
#include "minidayz/unity_302_items.hpp"
#include "minidayz/unity_302_start_kits.hpp"

#include <cassert>
#include <cstring>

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
    static_assert(source_glove_perk_value(1411) == 1);
    static_assert(source_glove_perk_value(1415) == 2);
    static_assert(source_glove_perk_value(1416) == 3);
    static_assert(source_glove_perk_value(1398) == 4);
    static_assert(source_glove_perk_value(137) == 5);
    static_assert(source_glove_perk_value(701) == 6);
    static_assert(source_glove_perk_value(757) == 7);
    static_assert(source_glove_perk_value(700) == 0);
    static_assert(source_glove_item_for_perk(1) == 1411);
    static_assert(source_glove_item_for_perk(2) == 1415);
    static_assert(source_glove_item_for_perk(3) == 1416);
    static_assert(source_glove_item_for_perk(4) == 1398);
    static_assert(source_glove_item_for_perk(5) == 137);
    static_assert(source_glove_item_for_perk(6) == 701);
    static_assert(source_glove_item_for_perk(7) == 757);
    static_assert(source_glove_item_for_perk(0) == 0);
    static_assert(source_glove_perk_after_startup_migration(1, false) == 6);
    static_assert(source_glove_perk_after_startup_migration(2, false) == 5);
    static_assert(source_glove_perk_after_startup_migration(3, false) == 7);
    static_assert(source_glove_perk_after_startup_migration(2, true) == 2);
    static_assert(source_boot_perk_after_startup_migration(2, false) == 7);
    static_assert(source_boot_perk_after_startup_migration(3, false) == 8);
    static_assert(source_boot_perk_after_startup_migration(4, false) == 9);
    static_assert(source_boot_perk_after_startup_migration(5, false) == 5);
    static_assert(source_boot_perk_after_startup_migration(2, true) == 2);
    static_assert(source_accessory_slot(757) == 0);
    static_assert(source_accessory_slot(1411) == 0);
    static_assert(source_accessory_slot(1415) == 0);
    static_assert(source_accessory_slot(1416) == 0);
    static_assert(source_accessory_slot(1398) == 0);
    static_assert(source_accessory_slot(139) == 1);
    static_assert(source_accessory_slot(1412) == 1);
    static_assert(source_accessory_slot(1413) == 1);
    static_assert(source_accessory_slot(1414) == 1);
    static_assert(source_accessory_slot(1400) == 1);
    static_assert(source_accessory_slot(1401) == 1);
    static_assert(source_boot_perk_value(139) == 1);
    static_assert(source_boot_perk_value(140) == 2);
    static_assert(source_boot_perk_value(1412) == 2);
    static_assert(source_boot_perk_value(141) == 3);
    static_assert(source_boot_perk_value(1413) == 3);
    static_assert(source_boot_perk_value(1414) == 4);
    static_assert(source_boot_perk_value(1400) == 5);
    static_assert(source_boot_perk_value(1401) == 6);
    static_assert(source_boot_perk_value(700) == 9);
    static_assert(source_boot_item_for_perk(1) == 139);
    static_assert(source_boot_item_for_perk(2) == 1412);
    static_assert(source_boot_item_for_perk(3) == 1413);
    static_assert(source_boot_item_for_perk(4) == 1414);
    static_assert(source_boot_item_for_perk(5) == 1400);
    static_assert(source_boot_item_for_perk(6) == 1401);
    static_assert(source_boot_item_for_perk(7) == 1412);
    static_assert(source_boot_item_for_perk(8) == 1413);
    static_assert(source_boot_item_for_perk(9) == 700);
    // Unity 3.0.2 boot speed / terrain / block effect values.
    static_assert(minidayz::stage1::source_boot_speed_bonus(0) == 0.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(1) == 5.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(2) == 5.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(3) == 0.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(4) == 10.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(5) == 15.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(6) == 5.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(7) == 5.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(8) == 10.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(9) == 5.0f);
    static_assert(minidayz::stage1::source_boot_ignores_terrain_slowdown(2) == false);
    static_assert(minidayz::stage1::source_boot_ignores_terrain_slowdown(6) == true);
    static_assert(minidayz::stage1::source_boot_ignores_terrain_slowdown(7) == true);
    static_assert(minidayz::stage1::source_boot_ignores_terrain_slowdown(8) == true);
    static_assert(minidayz::stage1::source_player_var3_speed(15.0f, 5) == 15.0f);
    static_assert(minidayz::stage1::source_player_var3_speed(15.0f, 2) == 5.0f);
    static_assert(minidayz::stage1::source_player_var3_speed(15.0f, 3) == 15.0f);
    static_assert(minidayz::stage1::source_boot_speed_bonus(source_boot_perk_value(1400)) == 15.0f);
    static_assert(source_boot_perk_value(1401) == 6u &&
                  minidayz::stage1::source_boot_speed_bonus(6) == 5.0f);
    static_assert(source_boot_perk_value(1413) == 3u &&
                  minidayz::stage1::source_boot_speed_bonus(3) == 0.0f);
    assert(minidayz::stage1::source_player_terrain_slowdown(13, false, false) == 45.0f);
    assert(minidayz::stage1::source_player_terrain_slowdown(
        13, false, false, false, true) == 0.0f);
    // Corpse loot rules (group 516258804588820).
    static_assert(source_corpse_loot_health_penalty(733, 0, 0) == 5u);
    static_assert(source_corpse_loot_health_penalty(782, 0, 0) == 15u);
    static_assert(source_corpse_loot_health_penalty(1317, 0, 0) == 30u);
    static_assert(source_corpse_loot_health_penalty(1332, 0, 0) == 30u);
    static_assert(source_corpse_loot_health_penalty(733, 4, 0) == 0u);
    static_assert(source_corpse_loot_health_penalty(1317, 0, 1) == 0u);
    static_assert(source_corpse_loot_sets_var35(1317, true, 0, 0));
    static_assert(!source_corpse_loot_sets_var35(1317, true, 5, 0));
    static_assert(!source_corpse_loot_sets_var35(1317, false, 0, 0));
    static_assert(source_corpse_loot_secondary_item(717, 2, false) == 0u);
    static_assert(source_corpse_loot_secondary_item(717, 1, false) == 703u);
    static_assert(source_corpse_loot_secondary_item(717, 2, true) == 1411u);
    static_assert(source_corpse_loot_secondary_item(782, 1, true) == 1411u);
    static_assert(source_corpse_loot_secondary_item(1317, 1, false) == 711u);
    static_assert(source_corpse_loot_secondary_item(1332, 1, false) == 702u);
    // Start-kit data: skin 22 sets new accessory effects but grants none
    // of the nine new item IDs; item 876 is an unported Unity helmet.
    const auto* kit0 = unity_302_start_kit(22, 0);
    const auto* kit1 = unity_302_start_kit(22, 1);
    assert(kit0 && kit1);
    assert(kit0->perk_shoutao == 5 && kit0->perk_xie == 5);
    assert(kit0->ground_item_count == 5 && kit0->ground_item_ids[0] == 876);
    assert(kit0->inventory_grant_count == 6);
    assert(kit0->inventory_grants[0].item_id == 142 &&
           kit0->inventory_grants[5].item_id == 42);
    assert(unity_302_start_kit(21, 0) == nullptr);
    for (std::uint16_t id : {1398u, 1400u, 1401u, 1411u, 1412u,
                             1413u, 1414u, 1415u, 1416u}) {
        assert(!unity_302_start_kit_grants_new_item(*kit0, id));
        assert(!unity_302_start_kit_grants_new_item(*kit1, id));
    }
    static_assert(kUnity302ItemAdditionCount == 532);
    assert(std::strcmp(unity_302_item(1402)->name, "Canned Yellow Peaches") == 0);
    assert(std::strcmp(unity_302_item(1403)->name, "Canned Spaghetti") == 0);
    assert(std::strcmp(unity_302_item(1404)->name, "Unknown Can") == 0);
    assert(std::strcmp(unity_302_item(1405)->name, "Canned Crab Meat") == 0);
    assert(unity_302_item(1402)->sprite_object == 1902);
    assert(unity_302_item(1403)->sprite_object == 1903);
    assert(unity_302_item(1404)->sprite_object == 1904);
    assert(unity_302_item(1405)->sprite_object == 1905);
    assert(std::strcmp(unity_302_item(1398)->name, "Wool Gloves") == 0);
    assert(unity_302_item(1398)->sprite_object == 1898);
    assert(unity_302_item(1400)->sprite_object == 1900);
    assert(unity_302_item(1401)->sprite_object == 1901);
    assert(unity_302_item(1411)->sprite_object == 1092);
    assert(unity_302_item(1412)->sprite_object == 1108);
    assert(unity_302_item(1412)->sprite_frame == 1);
    assert(unity_302_item(1411)->sprite_frame == 1);
    assert(unity_302_item(1416)->sprite_frame == 1);
    assert(unity_302_item(1398)->sprite_frame == 0);
    assert(unity_302_item(1399) == nullptr);
    assert(std::strcmp(unity_302_item(247)->name, "SCAR-17") == 0);
    assert(unity_302_item(1001)->sprite_object == 1831);
    assert(unity_302_item(1001)->sprite_frame == 0);
    assert(unity_302_item(1393)->sprite_frame == 392);
    assert(unity_302_item(1433)->sprite_object == 1374);
    assert(unity_302_item(1417)->backpack_extra_slots == 16);
    assert(unity_302_item(463)->backpack_extra_slots == 33);
    assert(unity_302_item(1433)->backpack_extra_slots == 0);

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

    // Unity 3.0.2 new glove equip: perk 1 and old 757 return 757.
    {
        InventorySystem inventory;
        assert(inventory.add(1411, 1, 0, 92, 7));
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, 0, {757, 100, 0}, next, result));
        assert(next.item == 1411 && next.condition == 92 && next.fraction == 7);
        assert(result.returned_old && result.returned_item == 757);
        assert(inventory.count(1411) == 0 && inventory.count(757) == 1);
    }

    // New glove 1416 removal returns 1416 with condition 0.
    {
        InventorySystem inventory;
        SourceAccessory next{};
        SourceGloveSwap result{};
        assert(source_glove_swap(inventory, -1, {1416, 80, 20}, next, result));
        assert(next.item == 0 && result.returned_item == 1416);
        assert(result.returned_old && inventory.count(1416) == 1);
        assert(inventory.slot(find_item(inventory, 1416))->condition == 0);
    }

    // Boots: new Hiking Boots 1412 equip calls xx_tuoxie. Old Woodland
    // Boots 140 use perk 2, so the function returns 1412 with condition 0.
    {
        InventorySystem inventory;
        assert(inventory.add(1412, 1, 0, 77, 9));
        SourceAccessory next{};
        SourceBootSwap result{};
        assert(source_boot_swap(inventory, 0, {140, 100, 0}, next, result));
        assert(next.item == 1412 && next.condition == 77 && next.fraction == 9);
        assert(result.returned_old && result.returned_item == 1412);
        assert(inventory.count(1412) == 1 && inventory.count(140) == 0);
        assert(inventory.slot(find_item(inventory, 1412))->condition == 0);
    }

    // Removing Winter Boots 1414 returns 1414.
    {
        InventorySystem inventory;
        SourceAccessory next{};
        SourceBootSwap result{};
        assert(source_boot_swap(inventory, -1, {1414, 60, 0}, next, result));
        assert(next.item == 0 && result.returned_item == 1414);
        assert(result.returned_old && inventory.count(1414) == 1);
    }

    // Removing NBC Boots 700 uses perk 9 and returns 700.
    {
        InventorySystem inventory;
        SourceAccessory next{};
        SourceBootSwap result{};
        assert(source_boot_swap(inventory, -1, {700, 50, 0}, next, result));
        assert(next.item == 0 && result.returned_item == 700);
        assert(result.returned_old && inventory.count(700) == 1);
    }

    // A non-boot selected slot is refused without changing the inventory.
    {
        InventorySystem inventory;
        assert(inventory.add(757, 1, 0, 100));
        SourceAccessory next{};
        SourceBootSwap result{};
        assert(!source_boot_swap(inventory, 0, {1401, 100, 0}, next, result));
        assert(next.item == 0 && result.returned_item == 0);
        assert(inventory.count(757) == 1 && inventory.count(1401) == 0);
    }
    return 0;
}
