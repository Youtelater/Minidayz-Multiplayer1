#include "minidayz/source_weapon_case_items.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>

using namespace minidayz::items;

namespace {

SourceFirearmState sample_firearm() {
    return {1234, 87, 12, 3, 4, 5, 6, 7};
}

void fill_inventory(InventorySystem& inventory) {
    assert(inventory.set_capacity(kInventorySlotCount));
    for (std::uint16_t id = 1; id <= 5 && inventory.occupied_slots() <
            inventory.capacity(); ++id) {
        if (id == kSourcePistolHolsterItemId) continue;
        (void)inventory.add(id, 1);
    }
    while (inventory.occupied_slots() < inventory.capacity()) {
        (void)inventory.add(1, 1);
    }
    assert(inventory.occupied_slots() == inventory.capacity());
    assert(inventory.add(999, 1) == false);
    assert(inventory.count(kSourcePistolHolsterItemId) == 0);
}

} // namespace

int main() {
    // Exact pack formula and unpack roundtrip for Weapon Case.
    {
        const auto firearm = sample_firearm();
        const auto packed = source_weapon_case_pack(firearm);
        assert(packed == 1234ULL * 10000000000000ULL +
                        7350000000000ULL +
                        87ULL * 19699848000ULL +
                        12ULL * 65448000ULL +
                        3ULL * 4363200ULL +
                        4ULL * 363600ULL +
                        5ULL * 60600ULL +
                        6ULL * 2020ULL +
                        7ULL * 202ULL);
        const auto boxes = source_weapon_case_unpack(packed);
        assert(boxes.box_a == 1234);
        assert(boxes.box_b == 87);
        assert(boxes.box_c == 12);
        assert(boxes.box_d == 3);
        assert(boxes.box_e == 4);
        assert(boxes.box_f == 5);
        assert(boxes.box_g == 6);
        assert(boxes.box_h == 7);
        const auto restored =
            source_weapon_case_restore_firearm(boxes);
        assert(restored.item_id == firearm.item_id);
        assert(restored.condition == firearm.condition);
        assert(restored.loaded_ammo == firearm.loaded_ammo);
        assert(restored.attachment_var17 == firearm.attachment_var17);
        assert(restored.attachment_var18 == firearm.attachment_var18);
        assert(restored.attachment_var19 == firearm.attachment_var19);
        assert(restored.attachment_var20 == firearm.attachment_var20);
        assert(restored.attachment_var21 == firearm.attachment_var21);
        assert(restored.attachment_var22 == 0);
        assert(boxes.box_i == 0 && boxes.box_j == 0);
        assert(source_weapon_case_pack(restored) == packed);
    }

    // Unity 3.0.2 still decodes old saved decimal payloads.
    {
        const std::uint64_t legacy =
            151ULL * 1000000000000ULL + 50ULL * 1000000000ULL +
            5ULL * 1000000ULL + 1ULL * 100000ULL + 2ULL * 10000ULL +
            3ULL * 1000ULL + 4ULL * 10ULL + 5ULL;
        const auto boxes = source_weapon_case_unpack(legacy);
        assert(boxes.box_a == 151 && boxes.box_b == 50);
        assert(boxes.box_c == 5 && boxes.box_d == 1 && boxes.box_e == 2);
        assert(boxes.box_f == 3 && boxes.box_g == 4 && boxes.box_h == 5);
    }

    // New pack clamps fields and maps var18 12 -> 9 before packing.
    {
        SourceFirearmState firearm{151, 999, 999, 99, 12, 99, 99, 99, 0};
        const auto packed = source_weapon_case_pack(firearm);
        const auto boxes = source_weapon_case_unpack(packed);
        assert(boxes.box_a == 151);
        assert(boxes.box_b == 100);
        assert(boxes.box_c == 300);
        assert(boxes.box_d == 14);
        assert(boxes.box_e == 9);
        assert(boxes.box_f == 5);
        assert(boxes.box_g == 29);
        assert(boxes.box_h == 9);
        const auto restored = source_weapon_case_restore_firearm(boxes);
        assert(restored.attachment_var18 == 9);
    }

    // New var22 and box_x occupy the final radix slots.
    {
        const std::uint64_t packed =
            151ULL * 10000000000000ULL + 7350000000000ULL +
            7ULL * 2ULL + 1ULL;
        const auto boxes = source_weapon_case_unpack(packed);
        assert(boxes.box_a == 151 && boxes.box_b == 0);
        assert(boxes.box_i == 7 && boxes.box_j == 1);
    }

    // Source primary type exclusions are exact: 0, 13, 14 and 52.
    for (const int excluded : {0, 13, 14, 52}) {
        assert(!source_weapon_case_primary_allowed(excluded));
        const auto result = source_weapon_case_store(
            excluded, 77, true, 77, sample_firearm());
        assert(result.status ==
               SourceWeaponCaseStoreStatus::excluded_primary_type);
        assert(result.returned_lol);
        assert(result.log_code == 186);
        assert(result.packed_condition == 0);
        assert(!result.caller_stores_condition);
        assert(result.case_remains_in_inventory);
        assert(result.player_primary_uid_after == -1);
        assert(!result.switch_to_melee);
    }
    for (const int allowed : {1, 2, 3, 12, 15, 51, 53}) {
        assert(source_weapon_case_primary_allowed(allowed));
    }

    // Missing/mismatched primary firearm returns "lol" and logs 186.
    {
        auto result = source_weapon_case_store(
            2, 77, false, 77, sample_firearm());
        assert(result.status ==
               SourceWeaponCaseStoreStatus::no_primary_firearm);
        assert(result.returned_lol && result.log_code == 186);
        assert(!result.caller_stores_condition);
        assert(result.player_primary_type_after == 0);

        result = source_weapon_case_store(
            2, 77, true, 78, sample_firearm());
        assert(result.status ==
               SourceWeaponCaseStoreStatus::no_primary_firearm);
        assert(result.returned_lol);
    }

    // Successful store: case keeps packed condition, firearm is cleared and
    // destroyed with the exact two-second lock/cooldown and melee switch.
    {
        const auto firearm = sample_firearm();
        const auto result = source_weapon_case_store(
            2, 77, true, 77, firearm);
        assert(result.status == SourceWeaponCaseStoreStatus::stored);
        assert(!result.returned_lol);
        assert(result.packed_condition >
               1000000000000ULL);
        assert(result.caller_stores_condition);
        assert(result.case_remains_in_inventory);
        assert(result.player_primary_type_after == 0);
        assert(result.player_primary_uid_after == -1);
        assert(result.clears_weapon_objects);
        assert(result.destroys_object1030);
        assert(result.locks_player_var21);
        assert(result.cooldown_seconds == 2.0f);
        assert(result.lock_seconds == 2.0f);
        assert(result.switch_to_melee);
    }

    // Retrieve: returns string "zero" (continuing actions), resets case
    // condition to 0, keeps the empty case, spawns/restores the firearm.
    {
        const auto packed = source_weapon_case_pack(sample_firearm());
        const auto result = source_weapon_case_retrieve(packed);
        assert(result.returned_string_zero);
        assert(result.caller_resets_case_condition_to_zero);
        assert(result.case_remains_in_inventory);
        assert(result.spawns_ground_firearm_at_player);
        assert(result.wait_seconds == 0.05f);
        assert(result.restores_spawned_firearm);
        assert(result.checkpile_called);
        assert(result.plays_pick_rifle);
        assert(result.boxes.box_a == 1234);
        assert(result.restored_firearm.item_id == 1234);
        assert(result.restored_firearm.condition == 87);
        assert(result.restored_firearm.loaded_ammo == 12);
        assert(result.restored_firearm.attachment_var17 == 3);
        assert(result.restored_firearm.attachment_var18 == 4);
        assert(result.restored_firearm.attachment_var19 == 5);
        assert(result.restored_firearm.attachment_var20 == 6);
        assert(result.restored_firearm.attachment_var21 == 7);

        const auto empty = source_weapon_case_retrieve(0);
        assert(empty.returned_string_zero);
        assert(!empty.spawns_ground_firearm_at_player);
        assert(empty.caller_resets_case_condition_to_zero);
        assert(empty.case_remains_in_inventory);
    }

    // Ground Drop_slot path for Weapon Case 755.
    {
        const auto placement =
            source_drop_weapon_case_from_inventory(
                123456789012345ULL, 40.0f, 90.0f);
        assert(placement.x == 40.0f);
        assert(placement.y == 105.0f);
        assert(placement.stored_condition == 123456789012345ULL);
        assert(kSourceWeaponCaseGroundObject == 1160);
        assert(kSourcePistolHolsterGroundObject == 1180);
    }

    // qiehuangsq weapon-name to player var44 mapping.
    {
        assert(source_pistol_class_for_name("fnx pistol") == 1);
        assert(source_pistol_class_for_name("colt pistol") == 2);
        assert(source_pistol_class_for_name("magnum") == 3);
        assert(source_pistol_class_for_name("glock") == 4);
        assert(source_pistol_class_for_name("amphibia") == 5);
        assert(source_pistol_class_for_name("sawed_izh") == 6);
        assert(source_pistol_class_for_name("sawed_mosin") == 7);
        assert(source_pistol_class_for_name("rare colt pistol") == 8);
        assert(source_pistol_class_for_name("mac10") == 9);
        assert(source_pistol_class_for_name("sawed_repeater") == 10);
        assert(source_pistol_class_for_name("pm_pistol") == 11);
        assert(source_pistol_class_for_name("pb_pistol") == 12);
        assert(source_pistol_class_for_name("deagle_pistol") == 13);
        assert(source_pistol_class_for_name("m79") == 14);
        assert(source_pistol_class_for_name("sawed_blaze") == 15);
        assert(source_pistol_class_for_name("Thompson") == 16);
        assert(source_pistol_class_for_name("uzi") == 17);
        assert(source_pistol_class_for_name("3g_pistol") == 18);
        assert(source_pistol_class_for_name("unknown") == 0);
        assert(source_pistol_class_for_name("thompson") == 0);
    }

    // Holster activation with no stored pistol: empty hand/class triggers
    // 0.1s Switch_to_melee, then Wait 0.02 and equipping holster consumes 756.
    {
        InventorySystem inventory;
        SourcePistolHolsterState state{};
        const auto result = source_holster_activate(&inventory, state);
        assert(result.unequip.switch_to_melee_after_wait);
        assert(result.unequip.switch_wait_seconds == 0.1f);
        assert(!result.unequip.holster_unequipped);
        assert(result.wait_after_call_seconds == 0.02f);
        assert(result.equips_holster);
        assert(result.item_consumed);
        assert(result.final_equipped);
        assert(state.equipped);
        assert(inventory.count(kSourcePistolHolsterItemId) == 0);
    }

    // Store held quick pistol into holster globals: var17 is intentionally
    // dropped; var16/6/3/18/19/20/21 are kept; var43/44 clear to -1/0.
    {
        SourcePistolHolsterState state{};
        state.equipped = true;
        state.quick_pistol_uid = 9001;
        state.quick_pistol_class = 4;
        const auto result =
            source_holster_store_quick_pistol(state, sample_firearm());
        assert(result.stored);
        assert(result.clears_quick_uid_and_class);
        assert(result.destroys_display_objects);
        assert(result.destroys_object1030);
        assert(result.wait_seconds == 0.02f);
        assert(result.items_update_called);
        assert(state.quick_pistol_uid == -1);
        assert(state.quick_pistol_class == 0);
        assert(state.stored.item_id == 1234);
        assert(state.stored.condition == 87);
        assert(state.stored.loaded_ammo == 12);
        assert(state.stored.attachment_var18 == 4);
        assert(state.stored.attachment_var19 == 5);
        assert(state.stored.attachment_var20 == 6);
        assert(state.stored.attachment_var21 == 7);
    }

    // Drawing stored pistol when holstered: creates object1030, pins it,
    // sets new var43 and class from var10 name, plays pick_pistol, preserves
    // stored globals, and leaves var17 at 0.
    {
        SourcePistolHolsterState state{};
        state.equipped = true;
        state.quick_pistol_uid = -1;
        state.quick_pistol_class = 0;
        (void)source_holster_store_quick_pistol(state, sample_firearm());
        const auto result =
            source_holster_draw_stored_pistol(state, 9002, "colt pistol");
        assert(result.drew);
        assert(result.creates_object1030);
        assert(result.pins_to_player);
        assert(result.new_quick_pistol_uid == 9002);
        assert(result.items_update_called);
        assert(result.animation_redraw_called);
        assert(result.dispersion_update_called);
        assert(result.plays_pick_pistol);
        assert(state.quick_pistol_uid == 9002);
        assert(state.quick_pistol_class == 2);
        assert(state.stored.present());
        assert(result.pistol.item_id == 1234);
        assert(result.pistol.condition == 87);
        assert(result.pistol.loaded_ammo == 12);
        assert(result.pistol.attachment_var17 == 0);
        assert(result.pistol.attachment_var18 == 4);
        assert(result.pistol.attachment_var19 == 5);
        assert(result.pistol.attachment_var20 == 6);
        assert(result.pistol.attachment_var21 == 7);

        // Cannot draw when not equipped or when storage is empty.
        SourcePistolHolsterState not_equipped{};
        not_equipped.stored = state.stored;
        assert(!source_holster_draw_stored_pistol(
                    not_equipped, 1, "colt pistol").drew);
        SourcePistolHolsterState empty{};
        empty.equipped = true;
        assert(!source_holster_draw_stored_pistol(
                    empty, 1, "colt pistol").drew);
    }

    // Unequip via xx_tuoqiangtao: returned holster is added with condition 0,
    // stored pistol drops at player with restored condition/ammo/attachments
    // and qiehuangsq event 700739 restores fields before globals clear.
    {
        InventorySystem inventory;
        SourcePistolHolsterState state{};
        state.equipped = true;
        state.quick_pistol_uid = 9003;
        state.quick_pistol_class = 3;
        (void)source_holster_store_quick_pistol(state, sample_firearm());
        assert(state.stored.present());
        const auto result = source_xx_tuoqiangtao(&inventory, state);
        assert(result.switch_to_melee_after_wait);
        assert(result.switch_wait_seconds == 0.1f);
        assert(result.holster_unequipped);
        assert(!state.equipped);
        assert(result.return_item_attempted);
        assert(result.return_item_added);
        assert(!result.return_item_lost_no_space);
        assert(result.stored_pistol_dropped);
        assert(result.restore_drop_event_ran);
        assert(result.clears_stored_globals);
        assert(!state.stored.present());
        assert(result.dropped_pistol.item_id == 1234);
        assert(result.dropped_pistol.condition == 87);
        assert(result.dropped_pistol.loaded_ammo == 12);
        assert(result.dropped_pistol.attachment_var17 == 0);
        assert(result.dropped_pistol.attachment_var18 == 4);
        assert(result.dropped_pistol.attachment_var19 == 5);
        assert(result.dropped_pistol.attachment_var20 == 6);
        assert(result.dropped_pistol.attachment_var21 == 7);
        assert(inventory.count(kSourcePistolHolsterItemId) == 1);
        bool found_zero_condition = false;
        for (std::size_t i = 0; i < inventory.capacity(); ++i) {
            const auto* slot = inventory.slot(i);
            if (slot && slot->item_id == kSourcePistolHolsterItemId) {
                assert(slot->condition == 0);
                found_zero_condition = true;
            }
        }
        assert(found_zero_condition);
    }

    // Full bag: Check_space_inventory failure is ignored, so the holster is
    // lost while the stored pistol still drops and globals clear.
    {
        InventorySystem inventory;
        fill_inventory(inventory);
        SourcePistolHolsterState state{};
        state.equipped = true;
        state.quick_pistol_class = 2;
        (void)source_holster_store_quick_pistol(state, sample_firearm());
        const auto result = source_xx_tuoqiangtao(&inventory, state);
        assert(result.holster_unequipped);
        assert(result.return_item_attempted);
        assert(!result.return_item_added);
        assert(result.return_item_lost_no_space);
        assert(result.stored_pistol_dropped);
        assert(result.restore_drop_event_ran);
        assert(result.clears_stored_globals);
        assert(inventory.count(kSourcePistolHolsterItemId) == 0);
        assert(!state.stored.present());
    }

    // Activating another holster while one is equipped: xx_tuoqiangtao first
    // unequips/returns the old holster and drops its stored pistol, then the
    // branch equips the new holster and consumes the selected item 756.
    {
        InventorySystem inventory;
        SourcePistolHolsterState state{};
        state.equipped = true;
        state.quick_pistol_class = 1;
        (void)source_holster_store_quick_pistol(state, sample_firearm());
        const auto result = source_holster_activate(&inventory, state);
        assert(result.unequip.holster_unequipped);
        assert(result.unequip.return_item_added);
        assert(result.unequip.stored_pistol_dropped);
        assert(result.final_equipped);
        assert(state.equipped);
        assert(inventory.count(kSourcePistolHolsterItemId) == 1);
        assert(!state.stored.present());
        assert(result.wait_after_call_seconds == 0.02f);
        assert(result.item_consumed);
    }

    // The dropped-pistol helper applies the same six restored fields.
    {
        SourceHolsteredPistol stored{};
        stored.item_id = 1234;
        stored.condition = 55;
        stored.loaded_ammo = 9;
        stored.attachment_var18 = 4;
        stored.attachment_var19 = 5;
        stored.attachment_var20 = 6;
        stored.attachment_var21 = 7;
        const auto pistol = source_holster_restore_dropped_pistol(stored);
        assert(pistol.item_id == 1234);
        assert(pistol.condition == 55);
        assert(pistol.loaded_ammo == 9);
        assert(pistol.attachment_var17 == 0);
        assert(pistol.attachment_var18 == 4);
        assert(pistol.attachment_var19 == 5);
        assert(pistol.attachment_var20 == 6);
        assert(pistol.attachment_var21 == 7);
    }

    return 0;
}
