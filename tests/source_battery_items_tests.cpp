#include "minidayz/source_battery_items.hpp"

#include <cassert>
#include <initializer_list>

using namespace minidayz::items;

static void test_source_constants_and_mapping() {
    assert(kSourceBatteryItemId == 22);
    assert(kSourceHeadlampItemId == 706);
    assert(kSourceNvgItemId == 707);
    assert(kSourceLegacyHeadlampItemId == 260);
    assert(kSourceLegacyNvgItemId == 265);
    assert(kSourceRadioItemId == 75);
    assert(kSourceUnderbarrelFlashlightItemId == 146);
    assert(kSourcePistolFlashlightItemId == 723);
    assert(kSourceGeneratorItemId == 214);
    assert(kSourceBatteryBranchUid == 658944334041181ULL);
    assert(kSourceEjectBatteryUid == 2291753330891572ULL);
    assert(kSourceGeneratorDeployUid == 845954463825688ULL);
    assert(kSourceGeneratorRechargeBatteryUid == 688944617393756ULL);
    assert(kSourceGeneratorRechargeWeaponUid == 135918728267131ULL);
    assert(kSourceBatteryDefaultCondition == 100);
    assert(kSourceGeneratorStateInitial == -1);
    assert(kSourceGeneratorStateOff == 404);
    assert(kSourceGeneratorStateActive == 888);
    assert(kSourceGeneratorUseDistance == 20.0f);
    assert(kSourceGeneratorRechargeSeconds == 5.0f);

    assert(source_headgear_accepts_9v_battery(12));
    assert(source_headgear_accepts_9v_battery(17));
    assert(source_headgear_accepts_9v_battery(27));
    assert(source_headgear_accepts_9v_battery(28));
    assert(source_headgear_accepts_9v_battery(29));
    assert(!source_headgear_accepts_9v_battery(1));
    assert(!source_headgear_accepts_9v_battery(11));
    assert(!source_headgear_accepts_9v_battery(14));
    assert(!source_headgear_accepts_9v_battery(25));
    assert(!source_headgear_accepts_9v_battery(26));

    const auto* torch = source_headgear_mapping(12);
    assert(torch && torch->kind == SourceHeadgearBatteryKind::headtorch);
    assert(torch->equip_object == 92 && torch->source_item == 706 &&
           torch->legacy_item == 260);
    const auto* nvg = source_headgear_mapping(17);
    assert(nvg && nvg->kind == SourceHeadgearBatteryKind::nv_goggles);
    assert(nvg->equip_object == 105 && nvg->source_item == 707 &&
           nvg->legacy_item == 265);
    const auto* tuji2 = source_headgear_mapping(27);
    assert(tuji2 && tuji2->kind == SourceHeadgearBatteryKind::tuji2_helmet);
    assert(tuji2->equip_object == 1171 && tuji2->source_item == 275 &&
           tuji2->legacy_item == 0);
    const auto* tuji3 = source_headgear_mapping(28);
    assert(tuji3 && tuji3->kind == SourceHeadgearBatteryKind::tuji3_helmet);
    assert(tuji3->equip_object == 1172 && tuji3->source_item == 276);
    const auto* gorka = source_headgear_mapping(29);
    assert(gorka && gorka->kind ==
                       SourceHeadgearBatteryKind::gorka_m2_ys_helmet);
    assert(gorka->equip_object == 1428 && gorka->source_item == 277);
}

static void test_attach_9v_battery() {
    SourceHeadgearBatteryState state{};
    state.player_var7 = 12;
    state.condition_var6 = 100;
    state.battery_charge_var3 = 0;
    state.battery_present_var20 = false;
    state.device_on_var7 = true;
    state.nvg_condition_var21 = 37;

    const auto attached = source_attach_9v_battery(state, 55);
    assert(attached.accepted && attached.consumed_battery);
    assert(!attached.already_charged && !attached.mismatch_log_38 &&
           !attached.mismatch_log_39);
    assert(attached.play_items_update);
    assert(attached.installed_condition == 55);
    assert(state.battery_present_var20);
    assert(state.battery_charge_var3 == 55);
    assert(state.device_on_var7); // source branch does not touch var 7
    assert(state.nvg_condition_var21 == 37);

    // A positive var 3 rejects the battery before installing it. var 20 is not
    // checked by the source branch.
    SourceHeadgearBatteryState charged{};
    charged.player_var7 = 17;
    charged.battery_charge_var3 = 1;
    charged.battery_present_var20 = false;
    const auto rejected = source_attach_9v_battery(charged, 100);
    assert(!rejected.accepted && !rejected.consumed_battery);
    assert(rejected.already_charged && rejected.mismatch_log_38);
    assert(!rejected.mismatch_log_39 && rejected.play_items_update);
    assert(charged.battery_charge_var3 == 1);
    assert(!charged.battery_present_var20);

    // Battery condition 0 is still installed and the selected battery is still
    // consumed, because the source gate is var 3 <= 0 and sets var 3 = param 1.
    SourceHeadgearBatteryState empty_battery{};
    empty_battery.player_var7 = 27;
    const auto zero = source_attach_9v_battery(empty_battery, 0);
    assert(zero.accepted && zero.consumed_battery && zero.installed_condition == 0);
    assert(empty_battery.battery_present_var20);
    assert(empty_battery.battery_charge_var3 == 0);

    // Every other accepted headgear type uses the same source branch.
    for (int type : {17, 27, 28, 29}) {
        SourceHeadgearBatteryState s{};
        s.player_var7 = type;
        const auto ok = source_attach_9v_battery(s, 70);
        assert(ok.accepted && ok.consumed_battery);
        assert(s.battery_present_var20 && s.battery_charge_var3 == 70);
    }

    // Unsupported headgear types return Mismatch with log code 39 and do not
    // consume the battery.
    for (int type : {0, 1, 11, 14, 25, 26}) {
        SourceHeadgearBatteryState s{};
        s.player_var7 = type;
        s.battery_charge_var3 = 0;
        const auto no = source_attach_9v_battery(s, 80);
        assert(!no.accepted && !no.consumed_battery);
        assert(!no.already_charged && !no.play_items_update);
        assert(no.mismatch_log_39 && !no.mismatch_log_38);
        assert(s.battery_charge_var3 == 0);
        assert(!s.battery_present_var20);
    }
}

static void test_eject_battery() {
    SourceHeadgearBatteryState state{};
    state.player_var7 = 28;
    state.battery_present_var20 = true;
    state.battery_charge_var3 = 63;
    state.device_on_var7 = true;

    const auto ejected = source_eject_9v_battery(state, true);
    assert(ejected.attempted && ejected.returned_battery);
    assert(!ejected.battery_lost_full_bag && ejected.state_cleared);
    assert(ejected.returned_condition == 63);
    assert(state.battery_charge_var3 == 0);
    assert(!state.battery_present_var20);
    assert(state.device_on_var7); // source Eject Battery leaves var 7 alone

    SourceHeadgearBatteryState full{};
    full.player_var7 = 12;
    full.battery_present_var20 = true;
    full.battery_charge_var3 = 44;
    const auto lost = source_eject_9v_battery(full, false);
    assert(lost.attempted && !lost.returned_battery);
    assert(lost.battery_lost_full_bag && lost.state_cleared);
    assert(lost.returned_condition == 44);
    assert(full.battery_charge_var3 == 0 && !full.battery_present_var20);

    SourceHeadgearBatteryState none{};
    none.player_var7 = 12;
    none.battery_charge_var3 = 90;
    const auto no = source_eject_9v_battery(none, true);
    assert(!no.attempted && !no.returned_battery && !no.state_cleared);
    assert(!no.battery_lost_full_bag);
    assert(none.battery_charge_var3 == 90);
}

static void test_toggle_equipped_device() {
    SourceHeadgearBatteryState state{};
    state.player_var7 = 17;
    state.condition_var6 = 100;
    state.battery_charge_var3 = 10;
    state.device_on_var7 = false;

    assert(source_toggle_equipped_device(state) ==
           SourceDeviceToggleOutcome::turned_on);
    assert(state.device_on_var7);
    assert(source_toggle_equipped_device(state) ==
           SourceDeviceToggleOutcome::turned_off);
    assert(!state.device_on_var7);

    state.battery_charge_var3 = 0;
    assert(source_toggle_equipped_device(state) ==
           SourceDeviceToggleOutcome::refused);
    assert(!state.device_on_var7);
    state.battery_charge_var3 = 1;
    state.condition_var6 = 0;
    assert(source_toggle_equipped_device(state) ==
           SourceDeviceToggleOutcome::refused);
    assert(!state.device_on_var7);
}

static void test_radio_battery_action() {
    const auto high = source_radio_battery_action(100, true);
    assert(high.scanned && high.returns_numeric && !high.returns_string_zero);
    assert(high.returned_value == 90 && !high.item_removed_by_caller);
    assert(!high.battery_add_attempted && !high.battery_added);
    assert(!high.log_83);

    const auto boundary = source_radio_battery_action(11, true);
    assert(boundary.scanned && boundary.returns_numeric);
    assert(boundary.returned_value == 1);
    assert(!boundary.item_removed_by_caller);

    const auto low = source_radio_battery_action(10, true);
    assert(low.scanned && low.returns_string_zero);
    assert(low.item_removed_by_caller);
    assert(low.battery_add_attempted && low.battery_added);
    assert(!low.battery_lost_full_bag);
    assert(low.added_battery_condition == 100);
    assert(!low.log_83);

    const auto low_full = source_radio_battery_action(1, false);
    assert(low_full.scanned && low_full.returns_string_zero);
    assert(low_full.item_removed_by_caller);
    assert(low_full.battery_add_attempted && !low_full.battery_added);
    assert(low_full.battery_lost_full_bag);

    const auto zero = source_radio_battery_action(0, true);
    assert(!zero.scanned && zero.returns_string_zero);
    assert(zero.item_removed_by_caller && zero.log_83);
    assert(!zero.battery_add_attempted && !zero.battery_added);

    const auto negative = source_radio_battery_action(-1, false);
    assert(!negative.scanned && negative.returns_string_zero);
    assert(negative.item_removed_by_caller && negative.log_83);
    assert(negative.battery_add_attempted && !negative.battery_added);
    assert(negative.battery_lost_full_bag);
    assert(negative.added_battery_condition == 100);
}

static void test_weapon_lights() {
    assert(source_weapon_flashlight_attached(false, 7) == 146);
    assert(source_weapon_flashlight_attached(false, 8) == 146);
    assert(source_weapon_flashlight_attached(false, 1) == 0);
    assert(source_weapon_flashlight_attached(false, 6) == 0);
    assert(source_weapon_flashlight_attached(false, 9) == 0);
    assert(source_weapon_flashlight_attached(true, 1) == 723);
    assert(source_weapon_flashlight_attached(true, 7) == 0);
    assert(source_weapon_flashlight_attached(true, 0) == 0);

    // Event 327322555400006: primary selector 1 and weapon var 20 in 7..8.
    assert(source_player_stats_weapon_light_on(1, 7, 0, true));
    assert(source_player_stats_weapon_light_on(1, 8, 0, true));
    assert(!source_player_stats_weapon_light_on(1, 6, 0, true));
    assert(!source_player_stats_weapon_light_on(1, 9, 0, true));
    assert(!source_player_stats_weapon_light_on(1, 1, 0, true));
    // Event 427029385591355: quick selector 2 and quick weapon var 20 == 1.
    assert(source_player_stats_weapon_light_on(2, 0, 1, true));
    assert(!source_player_stats_weapon_light_on(2, 0, 7, true));
    // Selector 2 checks only the quick weapon selected by player var 43.
    assert(source_player_stats_weapon_light_on(2, 8, 1, true));
    // perk_cn must be zero in every Player stats light guard.
    assert(!source_player_stats_weapon_light_on(1, 8, 0, false));
    assert(!source_player_stats_weapon_light_on(2, 0, 1, false));
    assert(!source_player_stats_weapon_light_on(0, 8, 1, true));

    SourceWeaponDeviceState weapon{};
    weapon.selector_var20 = 8;
    weapon.charge_var11 = 0;
    assert(source_weapon_flashlight_attached(false, weapon.selector_var20) == 146);
    // The state keeps var 11 separate from selector var 20.
    assert(weapon.charge_var11 == 0);
}

static void test_generator_recharge() {
    SourceGeneratorRechargeContext context{};
    context.player_overlaps_generator = true;
    context.player_generator_distance = 20.0f;
    context.generator_state_var5 = kSourceGeneratorStateActive;
    assert(source_generator_recharge_context_valid(context));

    context.player_generator_distance = 20.01f;
    assert(!source_generator_recharge_context_valid(context));
    context.player_generator_distance = 20.0f;
    context.player_overlaps_generator = false;
    assert(!source_generator_recharge_context_valid(context));
    context.player_overlaps_generator = true;
    context.generator_state_var5 = 404;
    assert(!source_generator_recharge_context_valid(context));
    context.generator_state_var5 = -1;
    assert(!source_generator_recharge_context_valid(context));
    context.generator_state_var5 = 888;

    // Inactive/not-near branch: logs 232, keeps the battery.
    SourceGeneratorRechargeContext inactive = context;
    inactive.generator_state_var5 = 404;
    const auto refused = source_generator_recharge_9v_battery(50, inactive, true);
    assert(refused.refused_inactive_or_near && refused.log_232);
    assert(!refused.accepted && !refused.consumed_selected_battery);
    assert(!refused.battery_add_attempted && !refused.log_213);

    // Full battery branch returns "lol", logs 233 and keeps the item.
    const auto full = source_generator_recharge_9v_battery(100, context, true);
    assert(full.refused_full_battery && full.log_233);
    assert(!full.accepted && !full.consumed_selected_battery);
    assert(!full.battery_add_attempted && !full.log_213);
    const auto over = source_generator_recharge_9v_battery(150, context, true);
    assert(over.refused_full_battery && over.log_233);

    // Battery condition 99 is the highest accepted value: 5s lock, add item 22
    // with condition 100, consume the selected old battery.
    const auto ok = source_generator_recharge_9v_battery(99, context, true);
    assert(ok.accepted && ok.lock_set && ok.waited_five_seconds &&
           ok.lock_cleared);
    assert(ok.battery_add_attempted && ok.battery_added);
    assert(!ok.battery_lost_full_bag);
    assert(ok.consumed_selected_battery && ok.log_213);
    assert(!ok.refused_inactive_or_near && !ok.refused_full_battery);
    assert(!ok.log_232 && !ok.log_233);
    assert(ok.added_condition == 100);

    // Full bag: Check_space_inventory fails, but the selected battery is still
    // consumed by the caller after the branch.
    const auto lost = source_generator_recharge_9v_battery(0, context, false);
    assert(lost.accepted && lost.consumed_selected_battery);
    assert(lost.battery_add_attempted && !lost.battery_added);
    assert(lost.battery_lost_full_bag && lost.log_213);

    // Generator "cd" submenu: primary weapon var 11 becomes 100 after 5s.
    const auto weapon = source_generator_recharge_weapon(context, true);
    assert(weapon.accepted && weapon.lock_set && weapon.waited_five_seconds &&
           weapon.lock_cleared);
    assert(weapon.weapon_var11_set && weapon.log_213);
    assert(weapon.new_charge_var11 == 100);
    assert(!weapon.item22_consumed && !weapon.weapon_var20_checked);
    assert(!weapon.refused_context_or_weapon);

    // No primary weapon or invalid context does nothing.
    const auto no_weapon = source_generator_recharge_weapon(context, false);
    assert(!no_weapon.accepted && no_weapon.refused_context_or_weapon);
    assert(!no_weapon.weapon_var11_set);
    const auto bad_context = source_generator_recharge_weapon(inactive, true);
    assert(!bad_context.accepted && bad_context.refused_context_or_weapon);

    // Source toggle expression: 404 -> 888, all other values -> 404.
    assert(source_generator_toggle_state(404) == 888);
    assert(source_generator_toggle_state(888) == 404);
    assert(source_generator_toggle_state(-1) == 404);
    assert(source_generator_toggle_state(0) == 404);
}

int main() {
    test_source_constants_and_mapping();
    test_attach_9v_battery();
    test_eject_battery();
    test_toggle_equipped_device();
    test_radio_battery_action();
    test_weapon_lights();
    test_generator_recharge();
    return 0;
}
