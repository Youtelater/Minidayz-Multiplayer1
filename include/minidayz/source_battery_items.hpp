#pragma once

#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Source-backed 9V Battery 22 and powered-device state.
//
// Source evidence from data.deobfuscated.js:
// - Player object 181 variable 7 stores the equipped headgear type. The
//   headgear equip events set:
//     12 = "headtorch"          (item 706, legacy catalog item 260, object 92)
//     17 = "nv goggles"         (item 707, legacy catalog item 265, object 105)
//     27 = "tuji2 helmet"       (item 275, object 1171)
//     28 = "tuji3 helmet"       (item 276, object 1172)
//     29 = "gorka m2 ys helmet" (item 277, object 1428; native catalog calls
//          item 277 NV Altyn Helmet)
//   tuji0 (25) and tuji1 (26) are NOT accepted by item 22.
// - Family 1030 is the source item/equipment family. The equipped instance is
//   selected by player object 181 variable 8. Its variables used here:
//     var 3  = battery charge (0..100), also loaded ammo on firearms
//     var 6  = item condition
//     var 7  = device on/off state (0 off, 1 on)
//     var 20 = battery-present flag (0/1), saved through global perk_dc
//     var 21 = attached NVG item condition, saved through global nvg_nj
// - Item 22 branch UID 658944334041181 only runs when player object 181 var 7
//   is 12, 17, 27, 28 or 29 and the selected equip instance has var 3 <= 0.
//   It sets var 20 = 1, sets var 3 = item_activate parameter 1 (the 9V
//   Battery condition), returns -1 and runs items_update. The item_activate
//   caller removes the selected battery because return <= 0. If var 3 > 0 the
//   branch returns "Mismatch", logs code 38 and the battery is not removed.
//   An unsupported headgear type returns "Mismatch" and logs code 39.
//   The branch does not test var 20; only var 3 controls acceptance.
// - Eject Battery submenu event UID 2291753330891572 requires selected equip
//   var 20 == 1. It calls Check_space_inventory(-1, 22, equip var 3), then sets
//   var 3 = 0 and var 20 = 0. It ignores a full-bag failure, so the battery is
//   lost if InventorySystem::add fails.
// - Toggle NVG function UID 6284485061111712 requires equip var 3 > 0 and
//   var 6 > 0. With var 7 == 0, event 451945293055055 sets var 7 = 1 and
//   creates light object 707 on layer "nvg". With var 7 == 1, event
//   172197390706351 destroys object 707 and sets var 7 = 0. The source guards
//   do not compare player var 7; the overlay/art effects are not modeled here.
// - Radio 75 branch UID 313155155494256 uses its activation value as radio
//   charge. Positive charge scans and consumes 10 charge. Charge 1..10 scans,
//   returns source string "zero" and calls Check_space_inventory(-1, 22, -1)
//   to add a 9V Battery with the source default condition (100). Charge 0 logs
//   code 83 and returns "zero" without scanning. Negative charge also attempts
//   to add a 9V Battery, logs code 83 and returns "zero". The caller removes
//   the radio slot for the "zero" return. Radio_scan itself lives in the map
//   reveal system and is not duplicated here.
// - Underbarrel Flashlight 146 sets weapon var 20 to 7 or 8 (root item branch
//   UID 4384671249684069; non-quick primary weapons). Pistol Flashlight 723
//   sets weapon var 20 to 1 on quick pistols (branch UID 624868649661750).
//   Player stats sets global shoudian = 1 when perk_cn == 0 and:
//     event 327322555400006: player var 3 == 1 and primary weapon var 20 >= 7
//       and <= 8 (values 7 or 8);
//     event 427029385591355: player var 3 == 2 and quick weapon object
//       selected by player var 43 has var 20 == 1.
//   No source event found tests weapon var 20 together with a battery charge
//   or drains a separate flashlight charge. Do not invent that link.
// - Generator item 214 is placed as ground object 1179 (branch
//   845954463825688) with var 5 = -1. Event 501840403244857 toggles var 5:
//   var 5 == 404 -> 888, otherwise 404. Active generators have var 5 == 888.
// - Item 22 used on generator via item_activate2 branch 688944617393756 needs:
//   player overlap with object 1179, source distance <= 20, generator var 5 ==
//   888, and battery activation condition < 100. It locks player var 21 = 1,
//   calls Wpn_cooldown(5), Wait(5), clears var 21 = 0, calls
//   Check_space_inventory(-1, 22, 100) and logs code 213. No 189:272 return
//   action runs, so the selected old battery is consumed by the caller even if
//   the inventory is full. Battery condition >= 100 returns "lol", logs code
//   233 and keeps the item. Inactive/not-near/too-far paths return "lol" and
//   log code 232.
// - Generator context submenu option "cd" event 135918728267131 also needs
//   overlap, distance <= 20, generator var 5 == 888 and an equipped primary
//   weapon selected by player var 2. It locks player var 21 for 5 seconds,
//   then sets primary weapon var 11 = 100 and logs code 213. It does not
//   consume item 22, does not test weapon var 20, and does not test a prior
//   charge. Weapon var 11 is persisted through global bow_ammo; the source
//   also writes it for other weapon states, so this header records the exact
//   writes and does not assign an invented drain rule.

inline constexpr std::uint16_t kSourceBatteryItemId = 22;
inline constexpr std::uint16_t kSourceRadioItemId = 75;
inline constexpr std::uint16_t kSourceUnderbarrelFlashlightItemId = 146;
inline constexpr std::uint16_t kSourceGeneratorItemId = 214;
inline constexpr std::uint16_t kSourceLegacyHeadlampItemId = 260;
inline constexpr std::uint16_t kSourceLegacyNvgItemId = 265;
inline constexpr std::uint16_t kSourceHeadlampItemId = 706;
inline constexpr std::uint16_t kSourceNvgItemId = 707;
inline constexpr std::uint16_t kSourcePistolFlashlightItemId = 723;

inline constexpr std::uint64_t kSourceBatteryBranchUid = 658944334041181ULL;
inline constexpr std::uint64_t kSourceHeadlampEquipUid = 639951083289351ULL;
inline constexpr std::uint64_t kSourceNvgEquipUid = 9166409710292369ULL;
inline constexpr std::uint64_t kSourceTuji2EquipUid = 627890011671391ULL;
inline constexpr std::uint64_t kSourceTuji3EquipUid = 502775514589110ULL;
inline constexpr std::uint64_t kSourceGorkaYsEquipUid = 806009787195590ULL;
inline constexpr std::uint64_t kSourceEjectBatteryUid = 2291753330891572ULL;
inline constexpr std::uint64_t kSourceToggleNvgFunctionUid = 6284485061111712ULL;
inline constexpr std::uint64_t kSourceToggleNvgOnUid = 451945293055055ULL;
inline constexpr std::uint64_t kSourceToggleNvgOffUid = 172197390706351ULL;
inline constexpr std::uint64_t kSourceRadioBranchUid = 313155155494256ULL;
inline constexpr std::uint64_t kSourceUnderbarrelFlashlightBranchUid = 4384671249684069ULL;
inline constexpr std::uint64_t kSourcePistolFlashlightBranchUid = 624868649661750ULL;
inline constexpr std::uint64_t kSourcePrimaryLightStatsUid = 327322555400006ULL;
inline constexpr std::uint64_t kSourceQuickLightStatsUid = 427029385591355ULL;
inline constexpr std::uint64_t kSourceGeneratorDeployUid = 845954463825688ULL;
inline constexpr std::uint64_t kSourceGeneratorToggleUid = 501840403244857ULL;
inline constexpr std::uint64_t kSourceGeneratorRechargeBatteryUid = 688944617393756ULL;
inline constexpr std::uint64_t kSourceGeneratorRechargeFullUid = 676883430852419ULL;
inline constexpr std::uint64_t kSourceGeneratorRechargeInactiveUid = 750718106001808ULL;
inline constexpr std::uint64_t kSourceGeneratorRechargeWeaponUid = 135918728267131ULL;

inline constexpr std::uint8_t kSourceBatteryDefaultCondition = 100;
inline constexpr std::uint8_t kSourceRadioScanCost = 10;
inline constexpr std::uint8_t kSourceUnderbarrelLightMin = 7;
inline constexpr std::uint8_t kSourceUnderbarrelLightMax = 8;
inline constexpr std::uint8_t kSourcePistolLightSelector = 1;
inline constexpr std::uint8_t kSourcePrimaryWeaponSelector = 1;
inline constexpr std::uint8_t kSourceQuickWeaponSelector = 2;
inline constexpr int kSourceGeneratorStateInitial = -1;
inline constexpr int kSourceGeneratorStateOff = 404;
inline constexpr int kSourceGeneratorStateActive = 888;
inline constexpr float kSourceGeneratorUseDistance = 20.0f;
inline constexpr float kSourceGeneratorRechargeSeconds = 5.0f;

enum class SourceHeadgearBatteryKind : std::uint8_t {
    none,
    headtorch,
    nv_goggles,
    tuji2_helmet,
    tuji3_helmet,
    gorka_m2_ys_helmet,
};

struct SourceHeadgearMapping {
    int player_var7;
    SourceHeadgearBatteryKind kind;
    const char* source_name;
    std::uint16_t equip_object;
    std::uint16_t source_item;
    std::uint16_t legacy_item;
};

inline constexpr SourceHeadgearMapping kSourceHeadgearMappings[] = {
    {12, SourceHeadgearBatteryKind::headtorch, "headtorch", 92,
     kSourceHeadlampItemId, kSourceLegacyHeadlampItemId},
    {17, SourceHeadgearBatteryKind::nv_goggles, "nv goggles", 105,
     kSourceNvgItemId, kSourceLegacyNvgItemId},
    {27, SourceHeadgearBatteryKind::tuji2_helmet, "tuji2 helmet", 1171,
     275, 0},
    {28, SourceHeadgearBatteryKind::tuji3_helmet, "tuji3 helmet", 1172,
     276, 0},
    {29, SourceHeadgearBatteryKind::gorka_m2_ys_helmet,
     "gorka m2 ys helmet", 1428, 277, 0},
};

constexpr const SourceHeadgearMapping* source_headgear_mapping(
    int player_var7) noexcept {
    for (const auto& row : kSourceHeadgearMappings)
        if (row.player_var7 == player_var7) return &row;
    return nullptr;
}

constexpr bool source_headgear_accepts_9v_battery(int player_var7) noexcept {
    return source_headgear_mapping(player_var7) != nullptr;
}

struct SourceHeadgearBatteryState {
    int player_var7{};
    std::uint8_t condition_var6{};
    std::uint8_t battery_charge_var3{};
    bool battery_present_var20{};
    bool device_on_var7{};
    std::uint8_t nvg_condition_var21{};
};

struct SourceBatteryAttachOutcome {
    bool accepted{};
    bool consumed_battery{};
    bool already_charged{};
    bool mismatch_log_38{};
    bool mismatch_log_39{};
    bool play_items_update{};
    std::uint8_t installed_condition{};
};

// Caller must have selected the equipped family-1030 instance whose UID is
// player object 181 variable 8. The source branch itself does not test var 20.
constexpr SourceBatteryAttachOutcome source_attach_9v_battery(
    SourceHeadgearBatteryState& state,
    std::uint8_t battery_condition) noexcept {
    SourceBatteryAttachOutcome out{};
    if (!source_headgear_accepts_9v_battery(state.player_var7)) {
        out.mismatch_log_39 = true;
        return out;
    }
    if (state.battery_charge_var3 > 0) {
        out.already_charged = true;
        out.mismatch_log_38 = true;
        out.play_items_update = true;
        return out;
    }
    state.battery_present_var20 = true;
    state.battery_charge_var3 = battery_condition;
    out.accepted = true;
    out.consumed_battery = true;
    out.play_items_update = true;
    out.installed_condition = battery_condition;
    return out;
}

struct SourceBatteryEjectOutcome {
    bool attempted{};
    bool returned_battery{};
    bool battery_lost_full_bag{};
    bool state_cleared{};
    std::uint8_t returned_condition{};
};

// Source event 2291753330891572. The caller supplies whether the inventory
// accepted the returned battery. The source ignores failure and still clears
// the device battery state.
constexpr SourceBatteryEjectOutcome source_eject_9v_battery(
    SourceHeadgearBatteryState& state,
    bool bag_has_space) noexcept {
    SourceBatteryEjectOutcome out{};
    if (!state.battery_present_var20) return out;
    out.attempted = true;
    out.returned_condition = state.battery_charge_var3;
    out.returned_battery = bag_has_space;
    out.battery_lost_full_bag = !bag_has_space;
    state.battery_charge_var3 = 0;
    state.battery_present_var20 = false;
    out.state_cleared = true;
    return out;
}

enum class SourceDeviceToggleOutcome : std::uint8_t {
    refused,
    turned_on,
    turned_off,
};

// Source Toggle NVG function 6284485061111712 and branches
// 451945293055055 / 172197390706351. The light overlay objects are not modeled.
constexpr SourceDeviceToggleOutcome source_toggle_equipped_device(
    SourceHeadgearBatteryState& state) noexcept {
    if (!(state.battery_charge_var3 > 0 && state.condition_var6 > 0))
        return SourceDeviceToggleOutcome::refused;
    state.device_on_var7 = !state.device_on_var7;
    return state.device_on_var7 ? SourceDeviceToggleOutcome::turned_on
                                : SourceDeviceToggleOutcome::turned_off;
}

struct SourceRadioBatteryOutcome {
    bool scanned{};
    bool returns_string_zero{};
    bool returns_numeric{};
    std::uint16_t returned_value{};
    bool battery_add_attempted{};
    bool battery_added{};
    bool battery_lost_full_bag{};
    bool log_83{};
    bool item_removed_by_caller{};
    std::uint8_t added_battery_condition{};
};

// Battery-only part of Radio 75 branch 313155155494256. Radio_scan marker work
// belongs to source_map_reveal_items.hpp. The source caller removes the radio
// slot for the "zero" return, including when the radio charge is 0.
constexpr SourceRadioBatteryOutcome source_radio_battery_action(
    int activation_value, bool bag_has_space = true) noexcept {
    SourceRadioBatteryOutcome out{};
    if (activation_value > 0) {
        out.scanned = true;
        if (activation_value <= kSourceRadioScanCost) {
            out.returns_string_zero = true;
            out.item_removed_by_caller = true;
            out.battery_add_attempted = true;
            out.battery_added = bag_has_space;
            out.battery_lost_full_bag = !bag_has_space;
            out.added_battery_condition = kSourceBatteryDefaultCondition;
        } else {
            out.returns_numeric = true;
            out.returned_value =
                static_cast<std::uint16_t>(activation_value -
                                           kSourceRadioScanCost);
        }
        return out;
    }
    out.returns_string_zero = true;
    out.item_removed_by_caller = true;
    out.log_83 = true;
    if (activation_value < 0) {
        out.battery_add_attempted = true;
        out.battery_added = bag_has_space;
        out.battery_lost_full_bag = !bag_has_space;
        out.added_battery_condition = kSourceBatteryDefaultCondition;
    }
    return out;
}

constexpr std::uint16_t source_weapon_flashlight_attached(
    bool quick, std::uint8_t weapon_var20) noexcept {
    if (!quick && weapon_var20 >= kSourceUnderbarrelLightMin &&
        weapon_var20 <= kSourceUnderbarrelLightMax)
        return kSourceUnderbarrelFlashlightItemId;
    if (quick && weapon_var20 == kSourcePistolLightSelector)
        return kSourcePistolFlashlightItemId;
    return 0;
}

constexpr bool source_player_stats_weapon_light_on(
    int player_weapon_selector, std::uint8_t primary_weapon_var20,
    std::uint8_t quick_weapon_var20, bool perk_cn_zero = true) noexcept {
    if (!perk_cn_zero) return false;
    if (player_weapon_selector == kSourcePrimaryWeaponSelector)
        return primary_weapon_var20 >= kSourceUnderbarrelLightMin &&
               primary_weapon_var20 <= kSourceUnderbarrelLightMax;
    if (player_weapon_selector == kSourceQuickWeaponSelector)
        return quick_weapon_var20 == kSourcePistolLightSelector;
    return false;
}

struct SourceWeaponDeviceState {
    std::uint8_t selector_var20{};
    // Persisted by the source through global bow_ammo. The source sets 2 on
    // loaded weapons 163/164 and 100 through the generator "cd" submenu.
    // No source guard ties var 11 to var 20 or drains it for flashlight use.
    std::uint8_t charge_var11{};
};

struct SourceGeneratorRechargeContext {
    bool player_overlaps_generator{};
    float player_generator_distance{};
    int generator_state_var5{};
};

constexpr bool source_generator_active(int state_var5) noexcept {
    return state_var5 == kSourceGeneratorStateActive;
}

constexpr bool source_generator_recharge_context_valid(
    const SourceGeneratorRechargeContext& context) noexcept {
    return context.player_overlaps_generator &&
           context.player_generator_distance <= kSourceGeneratorUseDistance &&
           source_generator_active(context.generator_state_var5);
}

// Source action expression:
// [18,[12,object1179.var5,404],[0,888],[0,404]]
constexpr int source_generator_toggle_state(int state_var5) noexcept {
    return state_var5 == kSourceGeneratorStateOff
               ? kSourceGeneratorStateActive
               : kSourceGeneratorStateOff;
}

struct SourceGeneratorBatteryRechargeOutcome {
    bool accepted{};
    bool refused_inactive_or_near{};
    bool refused_full_battery{};
    bool lock_set{};
    bool waited_five_seconds{};
    bool lock_cleared{};
    bool battery_add_attempted{};
    bool battery_added{};
    bool battery_lost_full_bag{};
    bool consumed_selected_battery{};
    bool log_213{};
    bool log_233{};
    bool log_232{};
    std::uint8_t added_condition{};
};

constexpr SourceGeneratorBatteryRechargeOutcome
source_generator_recharge_9v_battery(
    int selected_battery_condition,
    const SourceGeneratorRechargeContext& context,
    bool bag_has_space = true) noexcept {
    SourceGeneratorBatteryRechargeOutcome out{};
    if (!source_generator_recharge_context_valid(context)) {
        out.refused_inactive_or_near = true;
        out.log_232 = true;
        return out;
    }
    if (selected_battery_condition >= kSourceBatteryDefaultCondition) {
        out.refused_full_battery = true;
        out.log_233 = true;
        return out;
    }
    out.accepted = true;
    out.lock_set = true;
    out.waited_five_seconds = true;
    out.lock_cleared = true;
    out.battery_add_attempted = true;
    out.battery_added = bag_has_space;
    out.battery_lost_full_bag = !bag_has_space;
    out.consumed_selected_battery = true;
    out.log_213 = true;
    out.added_condition = kSourceBatteryDefaultCondition;
    return out;
}

struct SourceGeneratorWeaponRechargeOutcome {
    bool accepted{};
    bool refused_context_or_weapon{};
    bool lock_set{};
    bool waited_five_seconds{};
    bool lock_cleared{};
    bool weapon_var11_set{};
    bool log_213{};
    bool item22_consumed{};
    bool weapon_var20_checked{};
    std::uint8_t new_charge_var11{};
};

constexpr SourceGeneratorWeaponRechargeOutcome
source_generator_recharge_weapon(
    const SourceGeneratorRechargeContext& context,
    bool primary_weapon_exists) noexcept {
    SourceGeneratorWeaponRechargeOutcome out{};
    if (!source_generator_recharge_context_valid(context) ||
        !primary_weapon_exists) {
        out.refused_context_or_weapon = true;
        return out;
    }
    out.accepted = true;
    out.lock_set = true;
    out.waited_five_seconds = true;
    out.lock_cleared = true;
    out.weapon_var11_set = true;
    out.log_213 = true;
    out.new_charge_var11 = kSourceBatteryDefaultCondition;
    return out;
}

} // namespace minidayz::items
