#include "minidayz/inventory.hpp"
#include "minidayz/generated/item_catalog.hpp"
#include "minidayz/generated/item_source_catalog.hpp"
#include "minidayz/generated/item_sprite_catalog.hpp"
#include "minidayz/unity_302_items.hpp"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <cstring>
#include <cstdint>

int main() {
    using namespace minidayz::items;
    static_assert(kInventorySlotCount == 15);
    static_assert(kLegacyInventorySlotCount == 32);
    static_assert(kMaximumInventorySlotCount == 56);
    static_assert(kItemDefinitionCount == 405);
    static_assert(kSourceItemDefinitionCount == 405);
    static_assert(kItemSpriteDefinitionCount > 0);
    assert(kItemDefinitions[0].id == 0);
    assert(kItemDefinitions[1].id == 1);
    assert(kItemDefinitions[1].name[0] != '\0');
    const auto* fallback_begin=std::begin(kInventorySlotIconIds);
    const auto* fallback_end=std::end(kInventorySlotIconIds);
    assert(fallback_end-fallback_begin==70);
    for (const auto id : {115, 118, 730, 762, 776, 778, 788})
        assert(std::binary_search(fallback_begin,fallback_end,id));
    for (const auto id : {0, 1, 66, 67, 351, 461, 999})
        assert(!std::binary_search(fallback_begin,fallback_end,id));
    // Every named item must resolve to original icon art: its own Construct
    // sprite, the Supplies Stash card, or the original Pickpile inventory-slot
    // frame. Only 66/67 (shop entries) and 351 (no source object, 65535) can
    // be absent. A new gap breaks this loop.
    std::size_t without_icon = 0;
    for (std::size_t i = 1; i < kItemDefinitionCount; ++i) {
        const auto item_id = kItemDefinitions[i].id;
        if (kItemDefinitions[i].name[0] == '\0') continue;
        const bool own_sprite = source_sprite_object(item_id) != 65535;
        const bool stash_card = item_id == 461;
        const bool slot_frame = std::binary_search(fallback_begin,fallback_end,item_id);
        if (own_sprite || stash_card || slot_frame) continue;
        assert(item_id == 66 || item_id == 67 || item_id == 351);
        ++without_icon;
    }
    assert(without_icon == 3);
    static_assert(kSuppliesStashIconFrame == 12);
    assert(kItemSpriteDefinitionCount == 329);
    assert(source_construct_object(1) != 65535);
    assert(source_sprite_object(1) != 65535);
    assert(source_construct_object(999) == 65535);
    assert(source_sprite_object(0) == 65535);
    for (std::size_t i = 1; i < kSourceItemDefinitionCount; ++i) {
        assert(kSourceItemDefinitions[i - 1].id < kSourceItemDefinitions[i].id);
    }
    for (std::size_t i = 0; i < kItemSpriteDefinitionCount; ++i) {
        const auto item_id = kItemSpriteDefinitions[i].item_id;
        assert(source_sprite_object(item_id) == source_construct_object(item_id));
        assert(source_sprite_object(item_id) != 65535);
        if (i > 0)
            assert(kItemSpriteDefinitions[i - 1].item_id < item_id);
    }

    // Source-backed baseline limits from the original Check_stack_size event.
    assert(source_max_stack(11) == 50);
    assert(source_max_stack(18) == 3);
    assert(source_max_stack(73) == 5);
    assert(source_max_stack(138) == 40);
    assert(source_max_stack(12) == 60);
    assert(source_max_stack(24) == 10);
    assert(source_max_stack(17) == 30);
    assert(source_max_stack(854) == 50);
    assert(source_max_stack(855) == 50);
    assert(source_max_stack(58) == 80);
    assert(source_max_stack(1) == 1);
    assert(source_max_stack(18, true) == UINT16_MAX);
    assert(source_max_stack(1, true) == UINT16_MAX);

    // The original perk raises Check_stack_size to 31,415,926. Ground
    // transfers must accept the same effective cap rather than silently
    // falling back to the non-perk baseline stack limit.
    InventorySystem perk_ground;
    assert(perk_ground.add(18, 4, source_max_stack(18, true)));
    GroundItem perk_drop{};
    assert(!perk_ground.drop(0, 0, perk_drop));
    assert(perk_ground.drop(0, 0, perk_drop, source_max_stack(18, true)));
    assert(perk_drop.count == 4);
    InventorySystem baseline_pickup;
    GroundItem baseline_pile{18, 4, 100};
    assert(baseline_pickup.pickup(baseline_pile));
    assert(baseline_pickup.count(18) == 4);
    assert(baseline_pickup.slot(0)->count == 3);
    assert(baseline_pickup.slot(1)->count == 1);

    InventorySystem perk_pickup;
    GroundItem perk_pile{18, 4, 100};
    assert(perk_pickup.pickup(perk_pile, source_max_stack(18, true)));
    assert(perk_pickup.count(18) == 4);
    assert(perk_pickup.slot(0)->count == 4);

    // Item labels always come from the original root English localization.
    assert(source_item_name(1) != nullptr);
    assert(std::strcmp(source_item_name(1), "Canned Beans") == 0);
    assert(std::strcmp(source_item_name(454), "Improvised Sling Bag") == 0);
    assert(std::strcmp(source_item_name(455), "Improvised Backpack") == 0);
    assert(source_item_name(0) == nullptr);
    assert(source_item_name(65535) == nullptr);
    // Unity 3.0.2 new accessory rows from l_eng_items.xml.
    assert(source_item_exists(1398));
    assert(source_item_exists(1400));
    assert(source_item_exists(1401));
    assert(source_item_exists(1411));
    assert(source_item_exists(1412));
    assert(source_item_exists(1413));
    assert(source_item_exists(1414));
    assert(source_item_exists(1415));
    assert(source_item_exists(1416));
    assert(std::strcmp(source_item_name(1398), "Wool Gloves") == 0);
    assert(std::strcmp(source_item_name(1400), "Combat Boots") == 0);
    assert(std::strcmp(source_item_name(1401), "Rain Boots") == 0);
    assert(std::strcmp(source_item_name(1411), "Surgical Gloves") == 0);
    assert(std::strcmp(source_item_name(1412), "Hiking Boots") == 0);
    assert(std::strcmp(source_item_name(1413), "Work Boots") == 0);
    assert(std::strcmp(source_item_name(1414), "Winter Boots") == 0);
    assert(std::strcmp(source_item_name(1415), "Service Gloves") == 0);
    assert(std::strcmp(source_item_name(1416), "Padded Gloves") == 0);
    assert(source_sprite_object(1398) == 1898);
    assert(source_construct_object(1398) == 1898);
    assert(source_sprite_object(1400) == 1900);
    assert(source_sprite_object(1401) == 1901);
    assert(source_sprite_object(1411) == 1092);
    assert(source_sprite_object(1412) == 1108);
    assert(source_sprite_object(1413) == 1109);
    assert(source_sprite_object(1414) == 1128);
    assert(source_sprite_object(1415) == 1129);
    assert(source_sprite_object(1416) == 1364);
    assert(source_item_exists(1402));
    assert(source_item_exists(1403));
    assert(source_item_exists(1404));
    assert(source_item_exists(1405));
    assert(std::strcmp(source_item_name(1402), "Canned Yellow Peaches") == 0);
    assert(std::strcmp(source_item_name(1403), "Canned Spaghetti") == 0);
    assert(std::strcmp(source_item_name(1404), "Unknown Can") == 0);
    assert(std::strcmp(source_item_name(1405), "Canned Crab Meat") == 0);
    assert(source_sprite_object(1402) == 1902);
    assert(source_construct_object(1402) == 1902);
    assert(source_sprite_object(1403) == 1903);
    assert(source_sprite_object(1404) == 1904);
    assert(source_sprite_object(1405) == 1905);
    assert(source_sprite_object(1399) == 65535);
    assert(minidayz::items::unity_302_item(1398)->sprite_frame == 0);
    assert(minidayz::items::unity_302_item(1400)->sprite_frame == 0);
    assert(minidayz::items::unity_302_item(1401)->sprite_frame == 0);
    assert(minidayz::items::unity_302_item(1411)->sprite_frame == 1);
    assert(minidayz::items::unity_302_item(1412)->sprite_frame == 1);
    assert(minidayz::items::unity_302_item(1413)->sprite_frame == 1);
    assert(minidayz::items::unity_302_item(1414)->sprite_frame == 1);
    assert(minidayz::items::unity_302_item(1415)->sprite_frame == 1);
    assert(minidayz::items::unity_302_item(1416)->sprite_frame == 1);
    assert(minidayz::items::unity_302_item(1402)->sprite_frame == 0);
    assert(minidayz::items::unity_302_item(1403)->sprite_frame == 0);
    assert(minidayz::items::unity_302_item(1404)->sprite_frame == 0);
    assert(minidayz::items::unity_302_item(1405)->sprite_frame == 0);
    // Unity 3.0.2 bulk item additions: source names, objects and frames.
    static_assert(kUnity302ItemAdditionCount == 532);
    for (std::size_t i = 0; i < kUnity302ItemAdditionCount; ++i) {
        const auto& row = kUnity302ItemAdditions[i];
        assert(row.item_id != 1399 && row.name && row.name[0] &&
               row.description && row.description[0]);
        assert(source_item_exists(row.item_id));
        assert(std::strcmp(source_item_name(row.item_id), row.name) == 0);
        assert(source_sprite_object(row.item_id) == row.sprite_object);
        assert(source_construct_object(row.item_id) == row.sprite_object);
        if (i > 0) assert(kUnity302ItemAdditions[i - 1].item_id < row.item_id);
    }
    assert(source_item_exists(84));
    assert(std::strcmp(source_item_name(84), "4-dial Codelock") == 0);
    assert(source_item_exists(1001));
    assert(std::strcmp(source_item_name(1001), "Rusty Bolts") == 0);
    assert(source_sprite_object(1001) == 1831);
    assert(unity_302_item(1001)->sprite_frame == 0);
    assert(unity_302_item(1393)->sprite_frame == 392);
    assert(std::strcmp(source_item_name(1417), "DryBag Backpack (Yellow)") == 0);
    assert(source_sprite_object(1433) == 1374);
    assert(!source_item_exists(1399));
    assert(source_item_name(1399) == nullptr);

    InventorySystem inventory;
    assert(inventory.occupied_slots() == 0);
    assert(inventory.capacity() == kInventorySlotCount);
    assert(!inventory.set_capacity(kMaximumInventorySlotCount + 1));

    // Original bandages cap at three; four items use two slots.
    assert(inventory.add(18, 4));
    assert(inventory.count(18) == 4);
    assert(inventory.slot(0)->count == 3);
    assert(inventory.slot(1)->count == 1);
    assert(inventory.occupied_slots() == 2);

    // Explicit stack limit can be used by a source-specific override.
    assert(inventory.add(1, 3, 10));
    assert(inventory.add(1, 9, 10));
    assert(inventory.count(1) == 12);
    assert(inventory.slot(2)->count == 10);
    assert(inventory.slot(3)->count == 2);

    assert(inventory.remove(0, 2));
    assert(inventory.slot(0)->count == 1);
    assert(!inventory.remove(0, 2));
    assert(!inventory.add(1399, 1));
    assert(!inventory.add(0, 1));
    assert(inventory.add(1, 1)); // source default is one per slot

    // Empty destinations must also respect the source stack limit,
    // including stacks imported with an explicit non-source override.
    InventorySystem stack_guard;
    assert(stack_guard.add(18, 4, 10));
    assert(stack_guard.slot(0)->count == 4);
    assert(!stack_guard.move(0, 1)); // default source cap is three
    assert(stack_guard.slot(0)->count == 4);
    assert(stack_guard.slot(1)->empty());

    // Explicit split, bounded merge, and full-stack swap.
    assert(inventory.move(3, 5, 1, 10));
    assert(inventory.slot(3)->count == 1);
    assert(inventory.slot(5)->count == 1);
    assert(!inventory.move(3, 5, 1, 1));
    assert(inventory.move(3, 5, 1, 10));
    assert(inventory.slot(3)->empty());
    assert(inventory.slot(5)->count == 2);

    assert(inventory.add(18, 1));
    assert(!inventory.move(2, 0, 1, 10));
    assert(inventory.move(2, 0));
    assert(inventory.slot(2)->item_id == 18);
    assert(inventory.slot(0)->item_id == 1);

    assert(!inventory.move(15, 0));
    assert(!inventory.move(0, 0));
    inventory.clear();
    assert(inventory.occupied_slots() == 0);
    assert(inventory.count(1) == 0);

    InventorySystem full;
    for (std::uint16_t id = 1; id <= 15; ++id)
        assert(full.add(id, 1));
    assert(!full.add(18, 1));
    assert(full.occupied_slots() == 15);
    assert(full.count(18) == 0);

    // Original item variable 6 has item-specific defaults in the source map:
    // these three non-wearable IDs start at zero; ordinary items start at 100.
    assert(source_default_condition(1) == 0);
    assert(source_default_condition(75) == 0);
    assert(source_default_condition(320) == 100); // Not an original localized item ID.
    assert(source_default_condition(18) == 100);
    InventorySystem source_condition_defaults;
    assert(source_condition_defaults.add(1, 1));
    assert(source_condition_defaults.slot(0)->condition == 0);
    GroundItem default_condition_ground{1, 1};
    assert(source_condition_defaults.pickup(default_condition_ground));
    assert(source_condition_defaults.slot(1)->condition == 0);

    // Original item variable 6 is condition; it must survive stacking,
    // moving, ground transfers, backpack swaps and save snapshots.
    InventorySystem condition_inventory;
    assert(condition_inventory.add(18, 2, 0, 40));
    assert(condition_inventory.slot(0)->condition == 40);
    assert(condition_inventory.add(18, 1, 0, 100));
    assert(condition_inventory.slot(1)->condition == 100);
    assert(condition_inventory.slot(0)->count == 2);
    assert(!condition_inventory.add_to_slot(0, 18, 1, 0, 100));
    assert(condition_inventory.move(0, 2));
    assert(condition_inventory.slot(2)->condition == 40);
    GroundItem conditioned_ground{};
    assert(condition_inventory.drop(2, 1, conditioned_ground));
    assert(conditioned_ground.condition == 40);
    assert(!condition_inventory.drop(1, 1, conditioned_ground));
    assert(condition_inventory.pickup(conditioned_ground));
    assert(conditioned_ground.empty());
    assert(condition_inventory.slot(2)->condition == 40);

    const auto conditioned_snapshot = condition_inventory.snapshot();
    InventorySystem condition_restored;
    assert(condition_restored.restore(conditioned_snapshot));
    assert(condition_restored.slot(2)->condition == 40);
    assert(condition_restored.slot(1)->condition == 100);
    auto bad_condition_snapshot = conditioned_snapshot;
    bad_condition_snapshot.slots[2].condition = 101;
    assert(!condition_restored.restore(bad_condition_snapshot));

    InventorySystem conditioned_pack;
    assert(conditioned_pack.add(450, 1, 0, 55));
    assert(conditioned_pack.equip_backpack_from_slot(0));
    assert(conditioned_pack.equipped_backpack_condition() == 55);
    auto pack_snapshot = conditioned_pack.snapshot();
    InventorySystem pack_restored;
    assert(pack_restored.restore(pack_snapshot));
    assert(pack_restored.equipped_backpack_condition() == 55);
    assert(pack_restored.unequip_backpack_to_slot(0));
    assert(pack_restored.slot(0)->condition == 55);

    // Exact wearable backpack IDs from the original MDZItemTable.
    assert(is_backpack_item(450));
    assert(is_backpack_item(754));
    assert(!is_backpack_item(456)); // Civilian Tent
    assert(!is_backpack_item(461)); // Supplies Stash
    assert(is_backpack_item(462)); // Wearable fuel reservoir, zero storage slots
    assert(!is_backpack_item(1));
    // The original Items_update function exposes Backpack storage slots 1-11.
    assert(source_backpack_capacity(450) == 20);
    assert(source_backpack_capacity(451) == 22);
    assert(source_backpack_capacity(452) == 26);
    assert(source_backpack_capacity(453) == 18);
    assert(source_backpack_capacity(454) == 18); // 3 original improvised bag slots
    assert(source_backpack_capacity(455) == 20); // 5 original improved bag slots
    assert(source_backpack_capacity(457) == 24);
    assert(source_backpack_capacity(458) == 17);
    assert(source_backpack_capacity(459) == 16);
    assert(source_backpack_capacity(460) == 16);
    assert(source_backpack_capacity(462) == 15);
    assert(source_backpack_capacity(752) == 17);
    assert(source_backpack_capacity(753) == 16);
    assert(source_backpack_capacity(754) == 16);
    assert(source_backpack_capacity(456) == 0);
    assert(source_backpack_capacity(461) == 0);
    assert(source_backpack_capacity(1) == 0);
    for (std::uint16_t id = 1417; id <= 1421; ++id) {
        assert(is_backpack_item(id));
        assert(source_backpack_capacity(id) == 31);
    }
    assert(!is_backpack_item(1001));
    assert(source_backpack_capacity(1001) == 0);
    const std::uint16_t backpack_ids[] = {
        450, 451, 452, 453, 454, 455, 457, 458, 459, 460, 462, 752, 753, 754
    };
    for (const auto id : backpack_ids) {
        assert(source_construct_object(id) != 65535);
        assert(source_sprite_object(id) != 65535);
    }

    InventorySystem drybag;
    assert(drybag.add(1417, 1));
    assert(drybag.equip_backpack_from_slot(0));
    assert(drybag.capacity() == 31);
    assert(drybag.unequip_backpack_to_slot(0));
    assert(drybag.slot(0)->item_id == 1417);

    // Unity 3.0.2 ALICE Backpack 463 grants +33 slots (3 pages) for 48
    // total slots. The runtime grid holds all of them plus a satchel.
    assert(is_backpack_item(463));
    assert(source_backpack_capacity(463) == 48);
    InventorySystem alice;
    assert(alice.add(463, 1));
    assert(alice.equip_backpack_from_slot(0));
    assert(alice.equipped_backpack() == 463);
    assert(alice.capacity() == 48);
    assert(alice.add_to_slot(47, 49, 1, 0, 77));
    assert(alice.slot(47)->item_id == 49 && alice.slot(47)->condition == 77);
    assert(!alice.add_to_slot(48, 1, 1));
    InventorySystem alice_restored;
    assert(alice_restored.restore(alice.snapshot()));
    assert(alice_restored.capacity() == 48);
    assert(alice_restored.equipped_backpack() == 463);
    assert(alice_restored.slot(47)->item_id == 49);
    assert(!alice.unequip_backpack_to_slot(0));
    assert(alice.remove(47, 1));
    assert(alice.unequip_backpack_to_slot(0));
    assert(alice.capacity() == kInventorySlotCount);
    assert(alice.slot(0)->item_id == 463);
    InventorySystem alice_satchel;
    assert(alice_satchel.add(463, 1));
    assert(alice_satchel.equip_backpack_from_slot(0));
    assert(alice_satchel.add(459, 1));
    assert(alice_satchel.equip_satchel_from_slot(0));
    assert(alice_satchel.capacity() == 52);
    assert(alice_satchel.add_to_slot(51, 42, 1));
    assert(alice_satchel.is_exclusive_satchel_slot(51));
    InventorySystem alice_satchel_restored;
    assert(alice_satchel_restored.restore_with_satchel(
        alice_satchel.snapshot(), alice_satchel.satchel_snapshot()));
    assert(alice_satchel_restored.capacity() == 52);
    assert(alice_satchel_restored.slot(51)->item_id == 42);

    InventorySystem fuel_pack;
    assert(fuel_pack.add(462, 1));
    assert(fuel_pack.equip_backpack_from_slot(0));
    assert(fuel_pack.capacity() == kInventorySlotCount);
    assert(fuel_pack.equipped_backpack() == 462);
    assert(fuel_pack.unequip_backpack_to_slot(0));
    assert(fuel_pack.slot(0)->item_id == 462);

    InventorySystem backpack;
    assert(backpack.add(1, 1));
    assert(backpack.add(450, 1));
    assert(!backpack.equip_backpack_from_slot(0));
    assert(backpack.add(456, 1)); // Civilian Tent is not wearable.
    assert(!backpack.equip_backpack_from_slot(2));
    assert(backpack.remove(2, 1));
    assert(backpack.equip_backpack_from_slot(1));
    assert(backpack.slot(1)->empty());
    assert(backpack.equipped_backpack() == 450);
    assert(backpack.capacity() == 20);
    assert(!backpack.unequip_backpack_to_slot(0)); // target occupied

    // A backpack is one equipment instance, never a multi-count stack.
    InventorySystem stacked_backpack;
    assert(stacked_backpack.add(450, 2, 2));
    assert(!stacked_backpack.equip_backpack_from_slot(0));
    assert(stacked_backpack.count(450) == 2);
    assert(stacked_backpack.capacity() == kInventorySlotCount);
    assert(!stacked_backpack.equip_backpack_from_slot(32));

    // Replacing a pack returns the old pack to the same inventory slot.
    assert(backpack.add(451, 1));
    assert(backpack.equip_backpack_from_slot(1));
    assert(backpack.equipped_backpack() == 451);
    assert(backpack.capacity() == 22);
    assert(backpack.slot(1)->item_id == 450);
    assert(backpack.slot(1)->count == 1);

    // Extended slots block unequip until their contents have been moved out.
    InventorySystem extended;
    assert(extended.add(450, 1));
    assert(extended.equip_backpack_from_slot(0));
    for (std::uint16_t id = 1; id <= 15; ++id)
        assert(extended.add(id, 1));
    assert(extended.add(16, 1));
    assert(extended.slot(15)->item_id == 16);
    assert(!extended.unequip_backpack_to_slot(15)); // backpack storage is not a base destination
    assert(extended.remove(14, 1));
    assert(!extended.unequip_backpack_to_slot(14));
    assert(extended.remove(15, 1));
    assert(extended.unequip_backpack_to_slot(14));
    assert(extended.capacity() == kInventorySlotCount);
    assert(extended.equipped_backpack() == 0);
    assert(extended.slot(14)->item_id == 450);

    // Source tutorial lists smaller capacities for improvised packs. Check
    // expansion, downsizing rejection, rollback and save/restore precisely.
    InventorySystem small_pack;
    assert(small_pack.add(454, 1));
    assert(small_pack.equip_backpack_from_slot(0));
    assert(small_pack.capacity() == 18);
    assert(!small_pack.add_to_slot(18, 1, 1));
    assert(small_pack.add(455, 1));
    assert(small_pack.equip_backpack_from_slot(0));
    assert(small_pack.capacity() == 20);
    assert(small_pack.slot(0)->item_id == 454);
    assert(small_pack.add_to_slot(19, 1, 1));
    assert(!small_pack.equip_backpack_from_slot(0));
    assert(small_pack.capacity() == 20);
    assert(small_pack.equipped_backpack() == 455);
    assert(small_pack.slot(19)->item_id == 1);
    assert(small_pack.remove(19, 1));
    assert(small_pack.equip_backpack_from_slot(0));
    assert(small_pack.capacity() == 18);
    assert(small_pack.equipped_backpack() == 454);
    assert(small_pack.slot(0)->item_id == 455);
    InventorySystem small_restored;
    assert(small_restored.restore(small_pack.snapshot()));
    assert(small_restored.capacity() == 18);

    // Replacing a pack from an extended slot preserves the old pack atomically.
    InventorySystem replacement;
    assert(replacement.add(450, 1, 0, 55));
    assert(replacement.equip_backpack_from_slot(0));
    for (std::uint16_t id = 1; id <= 16; ++id) assert(replacement.add(id, 1));
    assert(replacement.add(451, 1, 0, 65));
    assert(replacement.slot(16)->item_id == 451);
    assert(replacement.equip_backpack_from_slot(16));
    assert(replacement.capacity() == 22);
    assert(replacement.equipped_backpack() == 451);
    assert(replacement.equipped_backpack_condition() == 65);
    assert(replacement.slot(16)->item_id == 450);
    assert(replacement.slot(16)->condition == 55);
    assert(replacement.count(450) == 1);

    // Replacing a backpack from the last extended slot must work even when
    // every other inventory slot is occupied: the outgoing backpack can use
    // the incoming backpack's vacated slot. This is an important no-free-slot
    // atomic replacement edge case.
    InventorySystem full_replacement;
    assert(full_replacement.add(452, 1, 0, 55));
    assert(full_replacement.equip_backpack_from_slot(0));
    for (std::uint16_t id = 1; id <= 25; ++id)
        assert(full_replacement.add(id, 1));
    assert(full_replacement.occupied_slots() == 25);
    assert(full_replacement.add(452, 1, 0, 65));
    assert(full_replacement.slot(25)->item_id == 452);
    assert(full_replacement.occupied_slots() == 26);
    assert(full_replacement.equip_backpack_from_slot(25));
    assert(full_replacement.equipped_backpack() == 452);
    assert(full_replacement.equipped_backpack_condition() == 65);
    assert(full_replacement.slot(25)->item_id == 452);
    assert(full_replacement.slot(25)->condition == 55);
    assert(full_replacement.occupied_slots() == 26);

    // Save snapshots round-trip all slots, capacity, and equipped backpack.
    InventorySystem persisted;
    assert(persisted.add(450, 1));
    assert(persisted.equip_backpack_from_slot(0));
    assert(persisted.add(18, 2));
    const auto saved_inventory = persisted.snapshot();
    InventorySystem restored;
    assert(restored.restore(saved_inventory));
    assert(restored.capacity() == 20);
    assert(restored.equipped_backpack() == 450);
    assert(restored.count(18) == 2);
    auto corrupt_snapshot = saved_inventory;
    corrupt_snapshot.slots[26] = {1, 1};
    assert(!restored.restore(corrupt_snapshot));
    assert(restored.capacity() == 20);
    corrupt_snapshot = saved_inventory;
    corrupt_snapshot.slots[0] = {9999, 1};
    assert(!restored.restore(corrupt_snapshot));
    corrupt_snapshot = saved_inventory;
    corrupt_snapshot.slots[0].count =
        static_cast<std::uint16_t>(source_max_stack(18) + 1);
    assert(!restored.restore(corrupt_snapshot));
    assert(restored.capacity() == 20);
    assert(restored.count(18) == 2);

    // Legacy guessed capacities migrate to the exact source-defined backpack grid.
    auto legacy_pack_save = saved_inventory;
    legacy_pack_save.capacity = 26;
    InventorySystem migrated_pack;
    assert(migrated_pack.restore(legacy_pack_save));
    assert(migrated_pack.capacity() == 20);
    legacy_pack_save.slots[20] = {1, 1}; // old oversized storage position
    assert(migrated_pack.restore(legacy_pack_save));
    assert(migrated_pack.capacity() == 20);
    assert(migrated_pack.count(1) == 1);
    assert(migrated_pack.snapshot().slots[20].empty());
    // The original item-condition grouping must be respected when merging
    // overflow into a surviving partially filled stack.
    auto merge_legacy = legacy_pack_save;
    merge_legacy.slots[0] = {20, 3, 67};
    merge_legacy.slots[20] = {20, 2, 67};
    assert(migrated_pack.restore(merge_legacy));
    assert(migrated_pack.slot(0)->count == 5);
    assert(migrated_pack.slot(0)->condition == 67);
    assert(migrated_pack.snapshot().slots[20].empty());
    assert(migrated_pack.restore(legacy_pack_save));
    // A full surviving grid must reject the old oversized save rather
    // than deleting or overwriting any original item.
    auto overflowing = legacy_pack_save;
    for (std::size_t i = 0; i < 20; ++i)
        overflowing.slots[i] = {1, 1, 100};
    const auto before_failed_migration = migrated_pack.snapshot();
    assert(!migrated_pack.restore(overflowing));
    assert(migrated_pack.snapshot().capacity == before_failed_migration.capacity);
    assert(migrated_pack.count(1) == 1);

    InventorySnapshot stale_empty_expansion{};
    stale_empty_expansion.capacity = 20;
    InventorySystem migrated_empty;
    assert(migrated_empty.restore(stale_empty_expansion));
    assert(migrated_empty.capacity() == kInventorySlotCount);
    stale_empty_expansion.slots[16] = {20, 2, 67};
    assert(migrated_empty.restore(stale_empty_expansion));
    assert(migrated_empty.capacity() == kInventorySlotCount);
    assert(migrated_empty.slot(0)->item_id == 20);
    assert(migrated_empty.slot(0)->count == 2);
    assert(migrated_empty.slot(0)->condition == 67);
    assert(migrated_empty.snapshot().slots[16].empty());

    InventorySystem wear_inventory;
    assert(wear_inventory.add(251, 1, 0, 65));
    assert(wear_inventory.damage_condition(0, 20));
    assert(wear_inventory.slot(0)->condition == 45);
    assert(wear_inventory.damage_condition(0, 45));
    assert(wear_inventory.slot(0)->empty());
    assert(!wear_inventory.damage_condition(0, 1));

    // Native lower-touchscreen half-stack split preserves the exact source
    // item condition and does not mutate the inventory on a failed split.
    InventorySystem split_inventory;
    assert(split_inventory.add_to_slot(0, 20, 5, 0, 72));
    assert(split_inventory.split_half(0, 7));
    assert(split_inventory.slot(0)->count == 3);
    assert(split_inventory.slot(7)->count == 2);
    assert(split_inventory.slot(7)->condition == 72);
    const auto split_before = split_inventory.snapshot();
    assert(!split_inventory.split_half(0, 7));
    assert(!split_inventory.split_half(7, 7));
    assert(!split_inventory.split_half(0, 99));
    assert(split_inventory.slot(0)->count == split_before.slots[0].count);
    assert(split_inventory.slot(7)->count == split_before.slots[7].count);
    assert(split_inventory.split_half(0, 8));
    assert(split_inventory.slot(0)->count == 2);
    assert(split_inventory.slot(8)->count == 1);
    assert(!split_inventory.split_half(8, 9));

    // Ground pickup/drop mirrors the original inventory transfer flow.
    InventorySystem ground_inventory;
    GroundItem ground_pile{18, 4};
    assert(ground_inventory.pickup(ground_pile));
    assert(ground_pile.empty());
    assert(ground_inventory.count(18) == 4);
    assert(ground_inventory.drop(0, 2, ground_pile));
    assert(ground_pile.item_id == 18 && ground_pile.count == 2);
    assert(ground_inventory.slot(0)->count == 1);
    assert(ground_inventory.drop(1, 1, ground_pile));
    assert(ground_pile.count == 3);
    assert(!ground_inventory.drop(0, 1, ground_pile)); // original stack cap
    assert(ground_inventory.slot(0)->count == 1);
    assert(ground_inventory.pickup(ground_pile));
    assert(ground_pile.empty());
    assert(ground_inventory.count(18) == 4);

    InventorySystem no_room;
    for (std::uint16_t id = 1; id <= 15; ++id)
        assert(no_room.add(id, 1));
    GroundItem uncollected{18, 1};
    assert(!no_room.pickup(uncollected));
    assert(uncollected.item_id == 18 && uncollected.count == 1);
    assert(!no_room.drop(0, 1, uncollected)); // different item type
    assert(no_room.slot(0)->item_id == 1);

    // Capacity cannot be fabricated by a caller: only equipping an
    // original wearable backpack grants its source-defined extra slots.
    InventorySystem expanded;
    assert(!expanded.set_capacity(20));
    assert(expanded.capacity() == kInventorySlotCount);
    for (std::uint16_t id = 1; id <= kInventorySlotCount; ++id)
        assert(expanded.add(id, 1));
    assert(!expanded.add(16, 1));
    assert(expanded.occupied_slots() == kInventorySlotCount);
    assert(expanded.set_capacity(kInventorySlotCount));
    expanded.clear();
    assert(expanded.capacity() == kInventorySlotCount);
    assert(expanded.add(450, 1));
    assert(expanded.equip_backpack_from_slot(0));
    assert(!expanded.set_capacity(kInventorySlotCount));
    assert(expanded.set_capacity(20));
    assert(expanded.capacity() == 20);

    // Exact-slot placement is used when returning equipment to the backpack.
    InventorySystem exact_slot;
    assert(exact_slot.add_to_slot(4, 251, 1));
    assert(exact_slot.slot(4)->item_id == 251);
    assert(!exact_slot.add_to_slot(4, 303, 1));
    assert(!exact_slot.add_to_slot(15, 251, 1));
    assert(!exact_slot.add_to_slot(4, 251, 1)); // non-stackable headgear
    assert(exact_slot.add_to_slot(5, 18, 1));
    assert(exact_slot.add_to_slot(5, 18, 1));
    assert(exact_slot.slot(5)->count == 2);
    // Source-driven durability repair accepts only a validated higher value.
    InventorySystem repair_inventory;
    assert(repair_inventory.add(251, 1, 0, 40));
    assert(repair_inventory.restore_condition(0, 75));
    assert(repair_inventory.slot(0)->condition == 75);
    assert(!repair_inventory.restore_condition(0, 75));
    assert(!repair_inventory.restore_condition(0, 39));
    assert(!repair_inventory.restore_condition(0, 101));
    assert(!repair_inventory.restore_condition(15, 100));
    assert(repair_inventory.count(251) == 1);
    assert(repair_inventory.damage_condition(0, 74));
    assert(repair_inventory.slot(0)->condition == 1);
    assert(repair_inventory.damage_condition(0, 1));
    assert(repair_inventory.count(251) == 0);
    assert(!repair_inventory.restore_condition(0, 100));

    // The original backpack repair menu supports duct tape (+15) and epoxy glue (+25).
    InventorySystem backpack_repair;
    assert(backpack_repair.add(450, 1, 0, 40, 25));
    assert(backpack_repair.add(39, 1));
    assert(backpack_repair.add(122, 1));
    assert(backpack_repair.equip_backpack_from_slot(0));
    assert(backpack_repair.repair_equipped_backpack_from_inventory_slot(1));
    assert(backpack_repair.equipped_backpack_condition() == 55);
    assert(backpack_repair.equipped_backpack_fractional_loss() == 25);
    assert(backpack_repair.count(39) == 0);
    assert(backpack_repair.repair_equipped_backpack_from_inventory_slot(2));
    assert(backpack_repair.equipped_backpack_condition() == 80);
    assert(backpack_repair.count(122) == 0);
    assert(!backpack_repair.repair_equipped_backpack_from_inventory_slot(2));

    InventorySystem full_backpack_repair;
    assert(full_backpack_repair.add(450, 1, 0, 100));
    assert(full_backpack_repair.add(39, 1));
    assert(full_backpack_repair.equip_backpack_from_slot(0));
    assert(!full_backpack_repair.repair_equipped_backpack_from_inventory_slot(1));
    assert(full_backpack_repair.count(39) == 1);

    InventorySystem wrong_backpack_repair;
    assert(wrong_backpack_repair.add(450, 1, 0, 40));
    assert(wrong_backpack_repair.add(35, 1));
    assert(wrong_backpack_repair.equip_backpack_from_slot(0));
    assert(!wrong_backpack_repair.repair_equipped_backpack_from_inventory_slot(1));
    assert(wrong_backpack_repair.count(35) == 1);

    InventorySystem broken_backpack_repair;
    assert(broken_backpack_repair.add(450, 1, 0, 0));
    assert(broken_backpack_repair.add(39, 1));
    assert(broken_backpack_repair.equip_backpack_from_slot(0));
    assert(!broken_backpack_repair.repair_equipped_backpack_from_inventory_slot(1));
    assert(broken_backpack_repair.count(39) == 1);

    // Original satchel and ordinary backpack coexist. The Army/Medical
    // three exclusive cells enforce exact Construct source item categories.
    InventorySystem dual_pack;
    assert(dual_pack.add(450, 1, 0, 74));
    assert(dual_pack.equip_backpack_from_slot(0));
    assert(dual_pack.capacity() == 20);
    assert(dual_pack.add(458, 1, 0, 81));
    assert(dual_pack.equip_satchel_from_slot(0));
    assert(dual_pack.capacity() == 22);
    assert(dual_pack.equipped_backpack() == 450);
    assert(dual_pack.equipped_satchel() == 458);
    assert(dual_pack.equipped_satchel_condition() == 81);
    assert(dual_pack.add(11, 1));
    auto both_saved = dual_pack.snapshot();
    auto satchel_saved = dual_pack.satchel_snapshot();
    InventorySystem both_restored;
    assert(both_restored.restore_with_satchel(both_saved, satchel_saved));
    assert(both_restored.capacity() == 22);
    assert(both_restored.equipped_backpack() == 450);
    assert(both_restored.equipped_satchel() == 458);
    assert(both_restored.count(11) == 1);
    const auto crafting_rollback = both_restored.snapshot();
    assert(both_restored.restore(crafting_rollback));
    assert(both_restored.equipped_satchel() == 458);
    assert(both_restored.equipped_satchel_condition() == 81);
    assert(both_restored.capacity() == 22);

    // General Satchel slot 21 contains an item invalid for Army's first
    // restricted cell: swapping must reject, never delete cargo.
    assert(both_restored.add(459, 1, 0, 76));
    assert(both_restored.add_to_slot(21, 12, 1));
    assert(!both_restored.equip_satchel_from_slot(1));
    assert(both_restored.equipped_satchel() == 458);
    assert(both_restored.slot(1)->item_id == 459);
    assert(both_restored.slot(21)->item_id == 12);
    assert(both_restored.remove(21, 1));
    assert(both_restored.equip_satchel_from_slot(1));
    assert(both_restored.equipped_satchel() == 459);
    assert(both_restored.capacity() == 24);
    assert(both_restored.slot(1)->item_id == 458);
    assert(!both_restored.is_exclusive_satchel_slot(20));
    for (std::size_t slot = 21; slot < 24; ++slot)
        assert(both_restored.is_exclusive_satchel_slot(slot));
    assert(!both_restored.slot_accepts(21, 18)); // medical only
    assert(both_restored.slot_accepts(21, 24));  // matches, original Army EDC
    assert(!both_restored.add_to_slot(21, 18, 1));
    assert(both_restored.add_to_slot(21, 24, 1));
    assert(both_restored.move(21, 22));
    assert(both_restored.move(22, 21));
    assert(both_restored.slot(21)->item_id == 24);
    const auto army_saved = both_restored.snapshot();
    InventorySystem army_reloaded;
    assert(army_reloaded.restore_with_satchel(
        army_saved, both_restored.satchel_snapshot()));
    assert(army_reloaded.slot(21)->item_id == 24);
    auto corrupt_slots = army_saved;
    corrupt_slots.slots[21] = {18, 1, 100};
    assert(!army_reloaded.restore_with_satchel(
        corrupt_slots, both_restored.satchel_snapshot()));
    assert(army_reloaded.slot(21)->item_id == 24);

    auto legacy_army = army_saved;
    legacy_army.capacity = 26;
    for (std::size_t i = 1; i < 21; ++i) legacy_army.slots[i] = {1, 1};
    legacy_army.slots[0] = {};
    legacy_army.slots[24] = {24, 1, 67, 8};
    legacy_army.slots[25] = {18, 1, 80};
    assert(army_reloaded.restore_with_satchel(
        legacy_army, both_restored.satchel_snapshot()));
    assert(army_reloaded.capacity() == 24);
    assert(army_reloaded.slot(0)->item_id == 18);
    assert(army_reloaded.slot(22)->item_id == 24);
    assert(army_reloaded.slot(22)->condition == 67);
    assert(army_reloaded.slot(22)->fractional_loss == 8);

    legacy_army.slots[0] = {1, 1};
    assert(!army_reloaded.restore_with_satchel(
        legacy_army, both_restored.satchel_snapshot()));
    assert(army_reloaded.slot(0)->item_id == 18);
    assert(army_reloaded.slot(22)->fractional_loss == 8);

    // A Medical Satchel accepts Bandages etc, not Army-only matches.
    assert(both_restored.add(460, 1, 0, 66));
    assert(!both_restored.equip_satchel_from_slot(2));
    assert(both_restored.equipped_satchel() == 459);
    assert(both_restored.slot(21)->item_id == 24);
    assert(both_restored.remove(21, 1));
    assert(both_restored.equip_satchel_from_slot(2));
    assert(both_restored.equipped_satchel() == 460);
    assert(both_restored.capacity() == 24);
    assert(both_restored.slot(2)->item_id == 459);
    assert(both_restored.slot_accepts(21, 18));
    assert(!both_restored.slot_accepts(21, 24));
    assert(both_restored.add_to_slot(21, 18, 1));
    assert(both_restored.move(21, 22));
    assert(both_restored.move(22, 21));
    assert(!both_restored.unequip_satchel_to_slot(3));
    assert(both_restored.remove(21, 1));
    assert(both_restored.unequip_satchel_to_slot(3));
    assert(both_restored.equipped_satchel() == 0);
    assert(both_restored.capacity() == 20);
    assert(both_restored.slot(2)->item_id == 459);
    assert(both_restored.slot(3)->item_id == 460);
    auto invalid_satchel = satchel_saved;
    invalid_satchel.item_id = 461;
    assert(!both_restored.restore_with_satchel(both_saved, invalid_satchel));
    assert(both_restored.equipped_satchel() == 0);

    // A secondary Army Satchel remains equipped and retains all of its
    // original cells when the independent main backpack is removed.
    InventorySystem shift_satchel;
    assert(shift_satchel.add(450, 1, 0, 73));
    assert(shift_satchel.equip_backpack_from_slot(0));
    assert(shift_satchel.add(459, 1, 0, 82));
    assert(shift_satchel.equip_satchel_from_slot(0));
    assert(shift_satchel.capacity() == 24);
    assert(shift_satchel.add_to_slot(19, 12, 1));
    assert(shift_satchel.add_to_slot(20, 12, 1));
    assert(shift_satchel.add_to_slot(21, 24, 1));
    // Never lose an occupied MAIN backpack slot when shrinking its capacity.
    assert(!shift_satchel.unequip_backpack_to_slot(0));
    assert(shift_satchel.equipped_backpack() == 450);
    assert(shift_satchel.slot(20)->item_id == 12);
    assert(shift_satchel.slot(21)->item_id == 24);
    assert(shift_satchel.remove(19, 1));
    assert(shift_satchel.unequip_backpack_to_slot(0));
    assert(shift_satchel.capacity() == 19);
    assert(shift_satchel.equipped_backpack() == 0);
    assert(shift_satchel.equipped_satchel() == 459);
    assert(shift_satchel.slot(0)->item_id == 450);
    assert(shift_satchel.slot(0)->condition == 73);
    assert(shift_satchel.slot(15)->item_id == 12);
    assert(shift_satchel.slot(16)->item_id == 24);
    assert(shift_satchel.slot(16)->condition ==
           source_default_condition(24));
    assert(shift_satchel.is_exclusive_satchel_slot(16));
    assert(!shift_satchel.slot_accepts(16, 18));
    InventorySystem reloaded_shift;
    assert(reloaded_shift.restore_with_satchel(
        shift_satchel.snapshot(), shift_satchel.satchel_snapshot()));
    assert(reloaded_shift.slot(15)->item_id == 12);
    assert(reloaded_shift.slot(16)->item_id == 24);
    assert(reloaded_shift.equipped_satchel_condition() == 82);

    // Swapping between differently sized main backpacks must move all
    // independent Army Satchel cells, keeping their logical item restrictions.
    InventorySystem resize_with_satchel;
    assert(resize_with_satchel.add(450, 1, 0, 61));
    assert(resize_with_satchel.equip_backpack_from_slot(0));
    assert(resize_with_satchel.add(459, 1, 0, 87));
    assert(resize_with_satchel.equip_satchel_from_slot(0));
    assert(resize_with_satchel.capacity() == 24);
    assert(resize_with_satchel.add_to_slot(20, 12, 1));
    assert(resize_with_satchel.add_to_slot(21, 24, 1, 0, 33));
    assert(resize_with_satchel.add(451, 1, 0, 79));
    assert(resize_with_satchel.equip_backpack_from_slot(0));
    assert(resize_with_satchel.capacity() == 26);
    assert(resize_with_satchel.equipped_backpack() == 451);
    assert(resize_with_satchel.slot(0)->item_id == 450);
    assert(resize_with_satchel.slot(0)->condition == 61);
    assert(resize_with_satchel.slot(22)->item_id == 12);
    assert(resize_with_satchel.slot(23)->item_id == 24);
    assert(resize_with_satchel.slot(23)->condition == 33);
    assert(resize_with_satchel.is_exclusive_satchel_slot(23));
    assert(resize_with_satchel.equip_backpack_from_slot(0));
    assert(resize_with_satchel.capacity() == 24);
    assert(resize_with_satchel.equipped_backpack() == 450);
    assert(resize_with_satchel.slot(0)->item_id == 451);
    assert(resize_with_satchel.slot(0)->condition == 79);
    assert(resize_with_satchel.slot(20)->item_id == 12);
    assert(resize_with_satchel.slot(21)->item_id == 24);
    assert(resize_with_satchel.slot(21)->condition == 33);
    InventorySystem swap_reloaded;
    assert(swap_reloaded.restore_with_satchel(
        resize_with_satchel.snapshot(), resize_with_satchel.satchel_snapshot()));
    assert(swap_reloaded.slot(21)->item_id == 24);
    assert(swap_reloaded.equipped_satchel_condition() == 87);

    // Wearing an Army Satchel before finding any main backpack must also
    // keep its original cell contents when the main bag is equipped later.
    InventorySystem satchel_first;
    assert(satchel_first.add(459, 1, 0, 69));
    assert(satchel_first.equip_satchel_from_slot(0));
    assert(satchel_first.capacity() == 19);
    assert(satchel_first.add_to_slot(15, 12, 1));
    assert(satchel_first.add_to_slot(16, 24, 1));
    assert(satchel_first.add(450, 1, 0, 81));
    assert(satchel_first.equip_backpack_from_slot(0));
    assert(satchel_first.capacity() == 24);
    assert(satchel_first.slot(20)->item_id == 12);
    assert(satchel_first.slot(21)->item_id == 24);
    assert(satchel_first.equipped_backpack_condition() == 81);
    assert(satchel_first.unequip_backpack_to_slot(0));
    assert(satchel_first.capacity() == 19);
    assert(satchel_first.slot(15)->item_id == 12);
    assert(satchel_first.slot(16)->item_id == 24);
    assert(satchel_first.equipped_satchel_condition() == 69);

    {
    // GUI_layout source has one hand cell, no free backpack cells.
    InventorySystem strict;
    strict.bind_source_storage({false,false,false});
    assert(strict.available_slots()==1);
    assert(strict.slot_enabled(9) && !strict.slot_enabled(10));
    assert(!strict.add_to_slot(10,18,1));
    assert(strict.add_to_slot(9,450,1));
    assert(strict.equip_backpack_from_slot(9));
    const auto capacity=source_backpack_capacity(450);
    assert(strict.available_slots()==1+capacity-kInventorySlotCount);
    for(std::size_t i=kInventorySlotCount;i<capacity;++i)assert(strict.slot_enabled(i));
    assert(strict.unequip_backpack_to_slot(9));
    assert(strict.available_slots()==1 && !strict.slot_enabled(15));
    // An old save's extra carried items are still recoverable, not deleted.
    InventorySystem legacy;
    assert(legacy.add_to_slot(10,18,1));
    InventorySystem recovered;
    assert(recovered.restore(legacy.snapshot()));
    recovered.bind_source_storage({false,false,false});
    assert(!recovered.slot_enabled(10) && recovered.slot(10)->item_id==18);
    assert(recovered.move(10,9));
    assert(recovered.slot(10)->empty() && recovered.slot(9)->item_id==18);
    }
    {
    // Gasoline Can item 53 condition 100 is four 25-unit pours; the
    // fourth pour destroys the empty can.
    InventorySystem can;
    assert(can.add(53,1));
    assert(can.slot(0) && can.slot(0)->condition==100 &&
           can.slot(0)->fractional_loss==0);
    for(int use=0;use<3;++use){
        assert(can.damage_condition_hundredths(0,2500));
        assert(can.slot(0) && can.slot(0)->item_id==53);
        assert(can.slot(0)->condition==75-use*25);
        assert(can.slot(0)->fractional_loss==0);
    }
    assert(can.damage_condition_hundredths(0,2500));
    assert(!can.slot(0) || can.slot(0)->empty());
    assert(can.count(53)==0);
    }
    return 0;
}
