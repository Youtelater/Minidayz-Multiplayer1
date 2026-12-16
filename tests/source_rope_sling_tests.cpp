#include "minidayz/source_rope_sling.hpp"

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

}  // namespace

int main() {
    static_assert(kSourceRopeItemId == 41);
    static_assert(kSourceRopeItemBranchUid == 3371617421403587ULL);
    static_assert(kSourceXxTuoyaoFunctionUid == 226158501833153ULL);
    static_assert(kSourceXiexiajzFunctionUid == 4755387740411929ULL);
    static_assert(kSourceQiehuangjzFunctionUid == 782330625809870ULL);
    static_assert(kSourceRopeReturnCondition == 0);
    static_assert(kSourceMeleeDropConditionArgument == -1);
    static_assert(kSourceMeleeInVehicleLogCode == 90);
    static_assert(kSourceMeleeRestrictedLogCode == 142);
    static_assert(kSourceMeleeEmptyLogCode == 143);
    static_assert(kSourceRopeEquipWaitSeconds == 0.02f);
    static_assert(kSourceRopeReturnWaitSeconds == 0.01f);
    static_assert(kSourceMeleeCaptureWaitSeconds == 0.02f);
    static_assert(kSourceMeleeCardRules.size() == 15);
    static_assert(source_melee_category_is_restricted(7));
    static_assert(source_melee_category_is_restricted(21));
    static_assert(!source_melee_category_is_restricted(16));
    assert(source_melee_card_rule("pan") != nullptr);
    assert(source_melee_card_rule("pan")->player_var4 == 16);
    assert(source_melee_card_rule("pan")->gui_object19_frame == 14);
    assert(source_melee_card_rule("Baseball Bat+")->player_var4 == 18);
    assert(source_melee_card_rule("Baseball Bat+")->gui_object19_frame == 16);
    assert(source_melee_card_rule("shovel")->player_var4 == 2);
    assert(source_melee_card_rule("unknown") == nullptr);

    // First equip: old xx_tuoyao does nothing, Wait(0.02), perk_yao = 1.
    // The selected Rope is consumed by the item_activate caller.
    {
        InventorySystem inventory;
        assert(inventory.add(41, 1, 0, 100));
        SourceMeleeSlingState state{};
        SourceRopeUseResult result{};
        assert(source_use_rope(inventory, 0, state, result));
        assert(state.rope_equipped);
        assert(result.equipped);
        assert(!result.unequipped_existing);
        assert(!result.old_rope_returned && !result.old_rope_lost_no_space);
        assert(!result.drop.spawn_drop_called);
        assert(!result.ui_refresh_called);
        assert(inventory.count(41) == 0);
    }

    // Using Rope while already equipped runs xx_tuoyao first: old Rope returns
    // with condition 0, slung melee is dropped with Spawn_drop condition -1,
    // UI refreshes before globals clear, then the selected Rope is consumed.
    // Net rope count stays one and perk_yao is set back to 1.
    {
        InventorySystem inventory;
        assert(inventory.add(41, 1, 0, 100));
        SourceMeleeSlingState state{};
        state.rope_equipped = true;
        state.slung_item_id = 200;
        state.slung_condition = 63;
        SourceRopeUseResult result{};
        assert(source_use_rope(inventory, 0, state, result));
        assert(state.rope_equipped);
        assert(!state.slung_item_id && !state.slung_condition);
        assert(result.unequipped_existing && result.equipped);
        assert(result.old_rope_returned && !result.old_rope_lost_no_space);
        assert(result.ui_refresh_called);
        assert(result.drop.spawn_drop_called);
        assert(result.drop.item_id == 200);
        assert(result.drop.condition_argument == -1);
        assert(inventory.count(41) == 1);
        const auto slot = find_item(inventory, 41);
        assert(slot < inventory.capacity());
    }

    // Full bag on re-equip: old Rope is lost because Check_space_inventory
    // failure is ignored, and the selected new Rope is still consumed.
    {
        InventorySystem inventory;
        assert(inventory.add(41, 1, 0, 100));
        const auto rope_slot = find_item(inventory, 41);
        fill_inventory(inventory);
        SourceMeleeSlingState state{};
        state.rope_equipped = true;
        state.slung_item_id = 202;
        state.slung_condition = 10;
        SourceRopeUseResult result{};
        assert(source_use_rope(inventory, rope_slot, state, result));
        assert(state.rope_equipped);
        assert(!state.slung_item_id && !state.slung_condition);
        assert(!result.old_rope_returned);
        assert(result.old_rope_lost_no_space);
        assert(result.drop.spawn_drop_called && result.drop.item_id == 202);
        assert(inventory.count(41) == 0);
        // The inventory slot filled after adding the selected rope; the
        // selected rope removal succeeds.
    }

    // Invalid selected slot does nothing.
    {
        InventorySystem inventory;
        assert(inventory.add(202, 1, 0, 100));
        SourceMeleeSlingState state{};
        SourceRopeUseResult result{};
        assert(!source_use_rope(inventory, 0, state, result));
        assert(!state.rope_equipped);
        assert(inventory.count(202) == 1);
    }

    // xiexiajz in vehicle: logs 90 and changes nothing.
    {
        SourceMeleeSlingState state{};
        state.slung_item_id = 202;
        state.slung_condition = 44;
        SourceHeldMelee active{true, 132, 77, 16, "pan"};
        const auto result = source_unequip_melee(state, active, true);
        assert(result.refused_in_vehicle);
        assert(result.notice_log_code == 90);
        assert(!result.old_slung_dropped && !result.active_stored);
        assert(state.slung_item_id == 202 && state.slung_condition == 44);
    }

    // Restricted categories 7,8,9,20,21 log 142 and change nothing.
    for (const std::uint8_t category : {7u, 8u, 9u, 20u, 21u}) {
        SourceMeleeSlingState state{};
        state.slung_item_id = 202;
        state.slung_condition = 44;
        SourceHeldMelee active{true, 132, 77, category, "pan"};
        const auto result = source_unequip_melee(state, active, false);
        assert(result.refused_restricted_category);
        assert(result.notice_log_code == 142);
        assert(!result.old_slung_dropped && !result.active_stored);
        assert(state.slung_item_id == 202 && state.slung_condition == 44);
    }

    // Empty hand with no slung item logs 143.
    {
        SourceMeleeSlingState state{};
        SourceHeldMelee active{};
        const auto result = source_unequip_melee(state, active, false);
        assert(result.refused_empty);
        assert(result.notice_log_code == 143);
        assert(!result.old_slung_dropped && !result.active_stored);
    }

    // Source order: drop old slung melee (wait 0.01, call qiehuangjz while
    // globals remain set, then clear) before storing active held melee
    // (wait 0.02, Items_update, save id/condition, destroy object1030).
    {
        SourceMeleeSlingState state{};
        state.rope_equipped = true;
        state.slung_item_id = 200;
        state.slung_condition = 63;
        SourceHeldMelee active{true, 132, 77, 16, "pan"};
        const auto result = source_unequip_melee(state, active, false);
        assert(!result.refused_in_vehicle && !result.refused_restricted_category &&
               !result.refused_empty);
        assert(result.notice_log_code == 0);
        assert(result.old_slung_dropped);
        assert(result.drop.spawn_drop_called);
        assert(result.drop.item_id == 200);
        assert(result.drop.condition_argument == -1);
        assert(result.refresh_ui_called);
        assert(result.refresh_before_slung_globals_clear);
        assert(result.active_stored && result.active_object_destroyed);
        assert(state.slung_item_id == 132);
        assert(state.slung_condition == 77);
        assert(state.rope_equipped);  // xiexiajz never changes perk_yao
    }

    // Active held melee with no slung item stores directly without drop/UI.
    {
        SourceMeleeSlingState state{};
        state.rope_equipped = true;
        SourceHeldMelee active{true, 204, 91, 5, "Fireaxe"};
        const auto result = source_unequip_melee(state, active, false);
        assert(!result.old_slung_dropped);
        assert(!result.drop.spawn_drop_called);
        assert(!result.refresh_ui_called);
        assert(result.active_stored && result.active_object_destroyed);
        assert(state.slung_item_id == 204 && state.slung_condition == 91);
    }

    // qiehuangjz with rope equipped and Melee card selected restores the
    // slung weapon with its saved condition, plays pickup sound, refreshes
    // UI, and applies the exact pan category/frame mapping.
    {
        SourceMeleeSlingState state{};
        state.rope_equipped = true;
        state.slung_item_id = 132;
        state.slung_condition = 77;
        SourceMeleeCardCandidate candidate{};
        candidate.object_exists = true;
        candidate.item_id = 132;
        candidate.condition = 0;
        candidate.var0 = 0;
        candidate.var5_is_minus_one = true;
        candidate.overlaps_player = true;
        candidate.source_weapon_name = "pan";
        const auto result =
            source_switch_to_melee_card(state, true, candidate);
        assert(result.outcome ==
               SourceMeleeCardOutcome::restored_slung_with_rope);
        assert(result.restored_item_id == 132);
        assert(result.restored_condition == 77);
        assert(result.pickup_sound && result.items_update_called &&
               result.animation_redraw_called);
        assert(result.category_matched);
        assert(result.player_var4 == 16);
        assert(result.gui_object19_frame == 14);
        assert(!result.condition_updated && !result.checkpile_called);
        // Source restore branch does not clear saved sling globals.
        assert(state.slung_item_id == 132 && state.slung_condition == 77);
    }

    // qiehuangjz requires rope_equipped != 0 and the Melee card in branch 1.
    {
        SourceMeleeSlingState state{};
        state.slung_item_id = 132;
        state.slung_condition = 77;
        SourceMeleeCardCandidate candidate{true, 132, 0, 0, true, true, "pan"};
        auto result = source_switch_to_melee_card(state, true, candidate);
        // Without rope, branch 2 applies: condition updates from perk_melee1
        // and object moves to player y+0.1 with checkpile.
        assert(result.outcome ==
               SourceMeleeCardOutcome::restored_candidate_condition_without_rope);
        assert(result.restored_condition == 77);
        assert(result.condition_updated && result.checkpile_called);
        assert(result.restored_y_offset == 0.1f);
        assert(!result.pickup_sound && !result.items_update_called);

        state.rope_equipped = true;
        result = source_switch_to_melee_card(state, false, candidate);
        assert(result.outcome == SourceMeleeCardOutcome::none);
    }

    // Branch 1 also requires candidate item match, var0==0, var5==-1,
    // object exists, and player overlap.
    {
        SourceMeleeSlingState state{};
        state.rope_equipped = true;
        state.slung_item_id = 132;
        state.slung_condition = 77;
        SourceMeleeCardCandidate base{true, 132, 0, 0, true, true, "pan"};
        auto bad = base;
        bad.item_id = 200;
        assert(source_switch_to_melee_card(state, true, bad).outcome ==
               SourceMeleeCardOutcome::none);
        bad = base;
        bad.var0 = 1;
        assert(source_switch_to_melee_card(state, true, bad).outcome ==
               SourceMeleeCardOutcome::none);
        bad = base;
        bad.var5_is_minus_one = false;
        assert(source_switch_to_melee_card(state, true, bad).outcome ==
               SourceMeleeCardOutcome::none);
        bad = base;
        bad.overlaps_player = false;
        assert(source_switch_to_melee_card(state, true, bad).outcome ==
               SourceMeleeCardOutcome::none);
        bad = base;
        bad.object_exists = false;
        assert(source_switch_to_melee_card(state, true, bad).outcome ==
               SourceMeleeCardOutcome::none);
    }

    return 0;
}
