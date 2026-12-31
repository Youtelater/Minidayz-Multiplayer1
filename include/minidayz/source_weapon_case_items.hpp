#pragma once

#include "minidayz/inventory.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace minidayz::items {

// Original root item_activate / item_activate2 source behavior for:
//   Weapon Case 755 (ground object 1160)
//   Pistol Holster 756 (ground object 1180)
//
// Weapon Case:
// - item_activate branch 853205780864862 (event 811558802683107) stores the
//   equipped primary firearm object 1030 inside the case. Primary weapon type
//   player var1 must not be 0, 13, 14 or 52. The object is selected by
//   player var2. Unity 3.0.2 branch 811558802683107 replaces the old decimal
//   pack with a mixed-radix pack:
//     item * 1e13 + 7350000000000 + condition * 19699848000 +
//     ammo * 65448000 + var17 * 4363200 + var18 * 363600 +
//     var19 * 60600 + var20 * 2020 + var21 * 202 + var22 * 2 + box_x.
//   Each field is clamped to its source range; var18 12 maps to 9 first.
//   var16 is the item id, var6 the condition, var3 loaded ammunition and
//   var17..var21 the five stored firearm attachment/state values. Its new
//   var22 and global box_x stay 0 in the old base. The source wraps var6
//   with system expression 237 (truncating to an integer), so a fractional
//   condition is not stored in the case. The branch clears
//   player var2=-1 and var1=0, clears objects 768/769/774/949, destroys
//   object1030, locks player var21, calls Wpn_cooldown(2), waits 2 seconds,
//   unlocks var21 and calls Switch_to_melee.
// - The item_activate caller stores positive return values into the selected
//   slot condition. The case stays in the inventory with the packed value.
//   Unity 3.0.2 unpack event 561322014160491 still decodes the old decimal
//   format (packed <= 999999999999999) and the new mixed-radix format, so
//   old native saves keep working.
// - If the guards fail, event 645478208203052 returns string "lol" and logs
//   code 186. The item stays unchanged.
// - item_activate2 branch 561322014160491 (event 561322014160491) retrieves
//   the stored firearm. It unpacks param1 into globals box_a..box_j. New
//   values use the 7.35e12 marker and mixed-radix fields; old decimal values
//   keep the old floor/divide unpack. Unity 3.0.2 then calls box_weapon,
//   which restores var6, var3, var17..var22 on object 1030.
//   It returns string "zero" (still continuing its actions), spawns the
//   firearm box_a at the player with Spawn_drop(x, y, -1, -1, -1), waits 0.05,
//   restores object1030 var6=box_b, var3=box_c, var17=box_d, var18=box_e,
//   var19=box_f, var20=box_g, var21=box_h, calls checkpile and plays
//   "pick_rifle". The caller "zero" branch resets the selected slot condition
//   to 0 and keeps the empty Weapon Case item.
// - Drop_slot branch 424917427845568 creates ground object 1160 on
//   "items_on_ground" at player x and player y + 15, with object1160 var1 set
//   to the dropped weapon-case condition/payload.
//
// Pistol Holster:
// - item_activate branch 792794779399908 calls xx_tuoqiangtao, waits 0.02
//   seconds, then sets global perk_qiangtao=1. It has no return action, so the
//   caller default return 0 removes the selected item 756 (the holster is
//   equipped into the belt system).
// - xx_tuoqiangtao (UID 726190491621724):
//   * event 550440005212482: if player var44 == 0, waits 0.1 seconds and calls
//     Switch_to_melee;
//   * event 822255165081668: if global perk_qiangtao == 1, clears the global,
//     calls Check_space_inventory(-1, 756, 0) (return ignored; full bag loses
//     the returned holster), calls Spawn_drop(global perk_pistol0, player x,
//     player y, -1, -1, -1), waits 0.01, calls qiehuangsq, then clears globals
//     perk_pistol0..perk_pistol6.
// - xiexiasq event 497146514004378 selects the held quick pistol object1030
//   by player var43, clears player var43=-1 and var44=0, destroys objects
//   1231/1232/1233, waits 0.02, calls Items_update, copies object1030 fields
//   to globals perk_pistol0..6 (var16, var6, var3, var18, var19, var20,
//   var21; var17 is not copied), then destroys object1030.
// - qiehuangsq (UID 489542117351180) restores a holstered pistol:
//   * event 256903847699856 creates object1030 at the player, pins it to the
//     player, sets player var43 to its UID, sets var6=perk_pistol1,
//     var3=perk_pistol2, var18=perk_pistol3, var19=perk_pistol4,
//     var20=perk_pistol5, var21=perk_pistol6, calls Items_update,
//     animation_redraw and set_wpn_dispersion_p, and plays "pick_pistol".
//   * event 700739445251418 (perk_qiangtao == 0) restores the same six fields
//     on a dropped ground weapon object1030 whose var16 equals perk_pistol0,
//     var0==0 and var5==-1, then calls Items_update and checkpile.
//   * qiehuangsq also maps object1030 var10 weapon names to player var44:
//     fnx pistol=1, colt pistol=2, magnum=3, glock=4, amphibia=5,
//     sawed_izh=6, sawed_mosin=7, rare colt pistol=8, mac10=9,
//     sawed_repeater=10, pm_pistol=11, pb_pistol=12, deagle_pistol=13,
//     m79=14, sawed_blaze=15, Thompson=16, uzi=17, 3g_pistol=18.
// - Drop_slot event 424917 (case) and Spawn_drop_from_player event 883614 /
//   208901 use the source ground objects 1160/1180. Ground condition payloads
//   for item 755 do not fit the legacy uint8 condition, so callers must keep
//   the packed uint64 payload in a sidecar or source-compatible field.

inline constexpr std::uint16_t kSourceWeaponCaseItemId = 755;
inline constexpr std::uint16_t kSourcePistolHolsterItemId = 756;
inline constexpr std::uint16_t kSourceWeaponCaseGroundObject = 1160;
inline constexpr std::uint16_t kSourcePistolHolsterGroundObject = 1180;

inline constexpr std::uint64_t kSourceWeaponCaseStoreBranchUid = 853205780864862ULL;
inline constexpr std::uint64_t kSourceWeaponCaseStoreGuardUid = 811558802683107ULL;
inline constexpr std::uint64_t kSourceWeaponCaseStoreFailUid = 645478208203052ULL;
inline constexpr std::uint64_t kSourceWeaponCaseRetrieveBranchUid = 561322014160491ULL;
inline constexpr std::uint64_t kSourceWeaponCaseDropSlotUid = 424917427845568ULL;
inline constexpr std::uint64_t kSourceWeaponCaseSpawnDropUid = 883614687042429ULL;
inline constexpr std::uint64_t kSourcePistolHolsterActivateBranchUid = 792794779399908ULL;
inline constexpr std::uint64_t kSourcePistolHolsterSpawnDropUid = 208901489850124ULL;
inline constexpr std::uint64_t kSourcePistolHolsterSpawnDropGenericUid = 872871119179373ULL;
inline constexpr std::uint64_t kSourcePistolHolsterUnequipFunctionUid = 726190491621724ULL;
inline constexpr std::uint64_t kSourcePistolHolsterStoreFunctionUid = 714338869457695ULL;
inline constexpr std::uint64_t kSourcePistolHolsterRestoreFunctionUid = 489542117351180ULL;
inline constexpr std::uint64_t kSourcePistolHolsterStoreEventUid = 497146514004378ULL;
inline constexpr std::uint64_t kSourcePistolHolsterRestoreEventUid = 256903847699856ULL;
inline constexpr std::uint64_t kSourcePistolHolsterRestoreDropEventUid = 700739445251418ULL;

inline constexpr float kSourceWeaponCaseCooldownSeconds = 2.0f;
inline constexpr float kSourceWeaponCaseLockSeconds = 2.0f;
inline constexpr float kSourceWeaponCaseRetrieveWaitSeconds = 0.05f;
inline constexpr float kSourcePistolHolsterActivateWaitSeconds = 0.02f;
inline constexpr float kSourcePistolHolsterUnequipWaitSeconds = 0.01f;
inline constexpr float kSourcePistolHolsterStoreWaitSeconds = 0.02f;
inline constexpr float kSourcePistolHolsterMeleeWaitSeconds = 0.1f;
inline constexpr float kSourceWeaponCaseDropYOffset = 15.0f;
inline constexpr int kSourceWeaponCaseFailLogCode = 186;
inline constexpr int kSourceWeaponCaseBlockedLogCode = 90;

inline constexpr std::uint8_t kSourceFirearmItemIdVar = 16;
inline constexpr std::uint8_t kSourceFirearmConditionVar = 6;
inline constexpr std::uint8_t kSourceFirearmLoadedAmmoVar = 3;
inline constexpr std::uint8_t kSourceFirearmAttachmentVar17 = 17;
inline constexpr std::uint8_t kSourceFirearmAttachmentVar18 = 18;
inline constexpr std::uint8_t kSourceFirearmAttachmentVar19 = 19;
inline constexpr std::uint8_t kSourceFirearmAttachmentVar20 = 20;
inline constexpr std::uint8_t kSourceFirearmAttachmentVar21 = 21;

inline constexpr std::uint16_t kSourceWeaponCaseClearObject768 = 768;
inline constexpr std::uint16_t kSourceWeaponCaseClearObject769 = 769;
inline constexpr std::uint16_t kSourceWeaponCaseClearObject774 = 774;
inline constexpr std::uint16_t kSourceWeaponCaseClearObject949 = 949;

inline constexpr std::uint16_t kSourceQuickPistolStoreObject1231 = 1231;
inline constexpr std::uint16_t kSourceQuickPistolStoreObject1232 = 1232;
inline constexpr std::uint16_t kSourceQuickPistolStoreObject1233 = 1233;

// Source primary weapon type codes excluded from Weapon Case storage.
// var1=0 has no primary firearm, 13/14 are the bow/crossbow families and
// 52 is the m134 category.
inline constexpr std::array<int, 4> kSourceWeaponCaseExcludedPrimaryTypes{
    0, 13, 14, 52};

constexpr bool source_weapon_case_primary_allowed(int primary_type) noexcept {
    for (const int excluded : kSourceWeaponCaseExcludedPrimaryTypes) {
        if (primary_type == excluded) return false;
    }
    return true;
}

// Object 1030 fields serialized by the Weapon Case. var17..var21 are the
// source's five attachment/state slots. var6 is condition and var3 is loaded
// ammunition. Native callers can copy these from WeaponItemState.
struct SourceFirearmState {
    std::uint32_t item_id{};              // object1030 var16
    std::uint32_t condition{};            // object1030 var6
    std::uint32_t loaded_ammo{};          // object1030 var3
    std::uint32_t attachment_var17{};     // object1030 var17
    std::uint32_t attachment_var18{};     // object1030 var18
    std::uint32_t attachment_var19{};     // object1030 var19
    std::uint32_t attachment_var20{};    // object1030 var20
    std::uint32_t attachment_var21{};    // object1030 var21
    std::uint32_t attachment_var22{};    // object1030 var22 (Unity 3.0.2, old base 0)
};

struct SourceWeaponCaseBoxes {
    std::uint32_t box_a{};   // weapon item id (object1030 var16)
    std::uint32_t box_b{};   // condition (var6)
    std::uint32_t box_c{};   // loaded ammunition (var3)
    std::uint32_t box_d{};   // attachment var17
    std::uint32_t box_e{};   // attachment var18
    std::uint32_t box_f{};   // attachment var19
    std::uint32_t box_g{};   // attachment var20
    std::uint32_t box_h{};   // attachment var21
    std::uint32_t box_i{};   // attachment var22 (Unity 3.0.2)
    std::uint32_t box_j{};   // global box_x (Unity 3.0.2)
};

// Exact branch 853205780864862 return expression. The source computes this
// with double arithmetic and wraps var6 with expression 237 (integer/floor).
inline std::uint64_t source_weapon_case_pack(
    const SourceFirearmState& firearm) noexcept {
    const auto clamp_field = [](double value, double high) noexcept {
        return value < 0.0 ? 0.0 : (value > high ? high : value);
    };
    const double condition = clamp_field(
        std::floor(static_cast<double>(firearm.condition)), 100.0);
    const double ammo = clamp_field(
        static_cast<double>(firearm.loaded_ammo), 300.0);
    const double var17 = clamp_field(
        static_cast<double>(firearm.attachment_var17), 14.0);
    const double var18_raw = firearm.attachment_var18 == 12u
        ? 9.0 : static_cast<double>(firearm.attachment_var18);
    const double var18 = clamp_field(var18_raw, 11.0);
    const double var19 = clamp_field(
        static_cast<double>(firearm.attachment_var19), 5.0);
    const double var20 = clamp_field(
        static_cast<double>(firearm.attachment_var20), 29.0);
    const double var21 = clamp_field(
        static_cast<double>(firearm.attachment_var21), 9.0);
    const double var22 = clamp_field(
        static_cast<double>(firearm.attachment_var22), 100.0);
    const double box_x = 0.0; // old base has no box_x global
    const double packed =
        static_cast<double>(firearm.item_id) * 10000000000000.0 +
        7350000000000.0 +
        condition * 19699848000.0 +
        ammo * 65448000.0 +
        var17 * 4363200.0 +
        var18 * 363600.0 +
        var19 * 60600.0 +
        var20 * 2020.0 +
        var21 * 202.0 +
        var22 * 2.0 + box_x;
    return static_cast<std::uint64_t>(packed);
}

// Exact event 561322014160491 unpack expressions. The Unity 3.0.2 branch
// decodes both the old decimal format (packed <= 999999999999999) and the
// new mixed-radix format with base 7,350,000,000,000.
inline SourceWeaponCaseBoxes source_weapon_case_unpack(
    std::uint64_t packed_value) noexcept {
    const double packed = static_cast<double>(packed_value);
    if (packed <= 999999999999999.0) {
        const double a = std::floor(packed / 1000000000000.0);
        const double b = std::floor(
            (packed - a * 1000000000000.0) / 1000000000.0);
        const double c = std::floor(
            (packed - a * 1000000000000.0 - b * 1000000000.0) /
            1000000.0);
        const double d = std::floor(
            (packed - a * 1000000000000.0 - b * 1000000000.0 -
             c * 1000000.0) /
            100000.0);
        const double e = std::floor(
            (packed - a * 1000000000000.0 - b * 1000000000.0 -
             c * 1000000.0 - d * 100000.0) /
            10000.0);
        const double f = std::floor(
            (packed - a * 1000000000000.0 - b * 1000000000.0 -
             c * 1000000.0 - d * 100000.0 - e * 10000.0) /
            1000.0);
        const double g = std::floor(
            (packed - a * 1000000000000.0 - b * 1000000000.0 -
             c * 1000000.0 - d * 100000.0 - e * 10000.0 - f * 1000.0) /
            10.0);
        const double h = std::floor(
            packed - a * 1000000000000.0 - b * 1000000000.0 -
            c * 1000000.0 - d * 100000.0 - e * 10000.0 - f * 1000.0 -
            g * 10.0);
        return {
            static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(b),
            static_cast<std::uint32_t>(c), static_cast<std::uint32_t>(d),
            static_cast<std::uint32_t>(e), static_cast<std::uint32_t>(f),
            static_cast<std::uint32_t>(g), static_cast<std::uint32_t>(h),
            0, 0};
    }
    SourceWeaponCaseBoxes boxes{};
    const double a = std::floor(packed / 10000000000000.0);
    const double rest = packed - a * 10000000000000.0;
    boxes.box_a = static_cast<std::uint32_t>(a);
    if (rest > 7349999999999.0) {
        const double payload = rest - 7350000000000.0;
        boxes.box_b = static_cast<std::uint32_t>(
            std::floor(payload / 19699848000.0));
        boxes.box_c = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 65448000.0), 301.0));
        boxes.box_d = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 4363200.0), 15.0));
        boxes.box_e = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 363600.0), 12.0));
        boxes.box_f = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 60600.0), 6.0));
        boxes.box_g = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 2020.0), 30.0));
        boxes.box_h = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 202.0), 10.0));
        boxes.box_i = static_cast<std::uint32_t>(
            std::fmod(std::floor(payload / 2.0), 101.0));
        boxes.box_j = static_cast<std::uint32_t>(std::fmod(payload, 2.0));
        return boxes;
    }
    // Unity 3.0.2 middle fallback branch for values above 1e15 without the
    // 7.35e12 marker. Old base items stay in the legacy branch above.
    const double q100 = std::floor(rest / 72720000000.0);
    const double q10 = std::floor(rest / 72720000.0);
    const double q1 = std::floor(rest / 3636000.0);
    const double q01 = std::floor(rest / 363600.0);
    const double q001 = std::floor(rest / 60600.0);
    const double q0001 = std::floor(rest / 2020.0);
    const double q00001 = std::floor(rest / 202.0);
    const double q000001 = std::floor(rest / 2.0);
    boxes.box_b = static_cast<std::uint32_t>(q100);
    boxes.box_c = static_cast<std::uint32_t>(q10 - q100 * 1000.0);
    boxes.box_d = static_cast<std::uint32_t>(q1 - q10 * 20.0);
    boxes.box_e = static_cast<std::uint32_t>(q01 - q1 * 10.0);
    boxes.box_f = static_cast<std::uint32_t>(q001 - q01 * 6.0);
    boxes.box_g = static_cast<std::uint32_t>(q0001 - q001 * 30.0);
    boxes.box_h = static_cast<std::uint32_t>(q00001 - q0001 * 10.0);
    boxes.box_i = static_cast<std::uint32_t>(q000001 - q00001 * 101.0);
    boxes.box_j = static_cast<std::uint32_t>(
        std::floor(rest) - q000001 * 2.0);
    return boxes;
}

inline SourceFirearmState source_weapon_case_restore_firearm(
    const SourceWeaponCaseBoxes& boxes) noexcept {
    SourceFirearmState firearm{};
    firearm.item_id = boxes.box_a;
    firearm.condition = boxes.box_b;
    firearm.loaded_ammo = boxes.box_c;
    firearm.attachment_var17 = boxes.box_d;
    firearm.attachment_var18 = boxes.box_e == 9u &&
            boxes.box_a >= 858u && boxes.box_a <= 860u
        ? 12u : boxes.box_e;
    firearm.attachment_var19 = boxes.box_f;
    firearm.attachment_var20 = boxes.box_g;
    firearm.attachment_var21 = boxes.box_h;
    firearm.attachment_var22 = boxes.box_i;
    return firearm;
}

enum class SourceWeaponCaseStoreStatus : std::uint8_t {
    stored,
    excluded_primary_type,
    no_primary_firearm
};

struct SourceWeaponCaseStoreResult {
    SourceWeaponCaseStoreStatus status{
        SourceWeaponCaseStoreStatus::stored};
    bool returned_lol{};
    int log_code{};
    std::uint64_t packed_condition{};
    bool caller_stores_condition{};
    bool case_remains_in_inventory{true};
    int player_primary_type_after{};
    std::int64_t player_primary_uid_after{-1};
    bool clears_weapon_objects{};
    bool destroys_object1030{};
    bool locks_player_var21{};
    float cooldown_seconds{};
    float lock_seconds{};
    bool switch_to_melee{};
};

// Branch 853205780864862. player_primary_type is player var1 and
// player_primary_uid is player var2. firearm_uid is object1030's linked UID.
// The native caller must provide the selected primary firearm fields.
inline SourceWeaponCaseStoreResult source_weapon_case_store(
    int player_primary_type, std::int64_t player_primary_uid,
    bool firearm_present, std::int64_t firearm_uid,
    const SourceFirearmState& firearm) noexcept {
    SourceWeaponCaseStoreResult result{};
    if (!source_weapon_case_primary_allowed(player_primary_type)) {
        result.status = SourceWeaponCaseStoreStatus::excluded_primary_type;
        result.returned_lol = true;
        result.log_code = kSourceWeaponCaseFailLogCode;
        return result;
    }
    if (!firearm_present || firearm_uid != player_primary_uid) {
        result.status = SourceWeaponCaseStoreStatus::no_primary_firearm;
        result.returned_lol = true;
        result.log_code = kSourceWeaponCaseFailLogCode;
        return result;
    }
    result.status = SourceWeaponCaseStoreStatus::stored;
    result.packed_condition = source_weapon_case_pack(firearm);
    result.caller_stores_condition = true;
    result.case_remains_in_inventory = true;
    result.player_primary_type_after = 0;
    result.player_primary_uid_after = -1;
    result.clears_weapon_objects = true;
    result.destroys_object1030 = true;
    result.locks_player_var21 = true;
    result.cooldown_seconds = kSourceWeaponCaseCooldownSeconds;
    result.lock_seconds = kSourceWeaponCaseLockSeconds;
    result.switch_to_melee = true;
    return result;
}

struct SourceWeaponCaseRetrieveResult {
    SourceWeaponCaseBoxes boxes{};
    SourceFirearmState restored_firearm{};
    bool returned_string_zero{};
    bool caller_resets_case_condition_to_zero{};
    bool case_remains_in_inventory{true};
    bool spawns_ground_firearm_at_player{};
    float wait_seconds{};
    bool restores_spawned_firearm{};
    bool checkpile_called{};
    bool plays_pick_rifle{};
};

// Branch 561322014160491. The source's 189:272 return action writes string
// "zero" without stopping the remaining actions.
inline SourceWeaponCaseRetrieveResult source_weapon_case_retrieve(
    std::uint64_t packed_condition) noexcept {
    SourceWeaponCaseRetrieveResult result{};
    result.boxes = source_weapon_case_unpack(packed_condition);
    result.restored_firearm =
        source_weapon_case_restore_firearm(result.boxes);
    result.returned_string_zero = true;
    result.caller_resets_case_condition_to_zero = true;
    result.case_remains_in_inventory = true;
    result.spawns_ground_firearm_at_player =
        result.boxes.box_a != 0;
    result.wait_seconds = kSourceWeaponCaseRetrieveWaitSeconds;
    result.restores_spawned_firearm = true;
    result.checkpile_called = true;
    result.plays_pick_rifle = true;
    return result;
}

// Drop_slot branch 424917427845568: object1160 is created at player x,
// player y + 15 and var1 receives the dropped condition/packed payload.
struct SourceWeaponCaseGroundPlacement {
    float x{};
    float y{};
    std::uint64_t stored_condition{};
};

inline SourceWeaponCaseGroundPlacement source_drop_weapon_case_from_inventory(
    std::uint64_t packed_condition, float player_x,
    float player_y) noexcept {
    return {player_x, player_y + kSourceWeaponCaseDropYOffset,
            packed_condition};
}

// qiehuangsq weapon-name rows mapping object1030 var10 to player var44.
struct SourcePistolClassRow {
    std::string_view source_weapon_name;
    std::uint8_t player_var44;
};

inline constexpr std::array<SourcePistolClassRow, 18>
    kSourcePistolClassRows{{
        {"fnx pistol", 1},
        {"colt pistol", 2},
        {"magnum", 3},
        {"glock", 4},
        {"amphibia", 5},
        {"sawed_izh", 6},
        {"sawed_mosin", 7},
        {"rare colt pistol", 8},
        {"mac10", 9},
        {"sawed_repeater", 10},
        {"pm_pistol", 11},
        {"pb_pistol", 12},
        {"deagle_pistol", 13},
        {"m79", 14},
        {"sawed_blaze", 15},
        {"Thompson", 16},
        {"uzi", 17},
        {"3g_pistol", 18},
    }};

constexpr std::uint8_t source_pistol_class_for_name(
    std::string_view source_weapon_name) noexcept {
    for (const auto& row : kSourcePistolClassRows) {
        if (row.source_weapon_name == source_weapon_name)
            return row.player_var44;
    }
    return 0;
}

// Global perk_pistol0..perk_pistol6 storage. xiexiasq copies object1030
// var16, var6, var3, var18, var19, var20 and var21. var17 is not stored.
struct SourceHolsteredPistol {
    std::uint32_t item_id{};             // perk_pistol0 (var16)
    std::uint32_t condition{};           // perk_pistol1 (var6)
    std::uint32_t loaded_ammo{};         // perk_pistol2 (var3)
    std::uint32_t attachment_var18{};    // perk_pistol3 (var18)
    std::uint32_t attachment_var19{};    // perk_pistol4 (var19)
    std::uint32_t attachment_var20{};    // perk_pistol5 (var20)
    std::uint32_t attachment_var21{};    // perk_pistol6 (var21)

    constexpr bool present() const noexcept { return item_id != 0; }
};

struct SourcePistolHolsterState {
    bool equipped{};                     // global perk_qiangtao
    SourceHolsteredPistol stored{};
    std::int64_t quick_pistol_uid{-1};   // player var43
    std::uint8_t quick_pistol_class{};   // player var44 (0..18)
};

struct SourceHolsterUnequipResult {
    bool switch_to_melee_after_wait{};
    float switch_wait_seconds{};
    bool holster_unequipped{};
    bool return_item_attempted{};
    bool return_item_added{};
    bool return_item_lost_no_space{};
    bool stored_pistol_dropped{};
    SourceFirearmState dropped_pistol{};
    bool restore_drop_event_ran{};
    bool clears_stored_globals{};
};

// xx_tuoqiangtao (UID 726190491621724). The calls to Check_space_inventory
// and Spawn_drop ignore failure, so a full bag loses the returned holster.
// A dropped stored pistol is restored by qiehuangsq event 700739445251418.
inline SourceHolsterUnequipResult source_xx_tuoqiangtao(
    InventorySystem* inventory, SourcePistolHolsterState& state) noexcept {
    SourceHolsterUnequipResult result{};
    if (state.quick_pistol_class == 0) {
        result.switch_to_melee_after_wait = true;
        result.switch_wait_seconds =
            kSourcePistolHolsterMeleeWaitSeconds;
    }
    if (!state.equipped) return result;
    state.equipped = false;
    result.holster_unequipped = true;
    result.return_item_attempted = true;
    result.return_item_added = inventory &&
        inventory->add(kSourcePistolHolsterItemId, 1, 0, 0, 0);
    result.return_item_lost_no_space = !result.return_item_added;
    if (state.stored.present()) {
        const auto& stored = state.stored;
        SourceFirearmState dropped{};
        dropped.item_id = stored.item_id;
        dropped.condition = stored.condition;
        dropped.loaded_ammo = stored.loaded_ammo;
        // Holster globals do not include object1030 var17.
        dropped.attachment_var17 = 0;
        dropped.attachment_var18 = stored.attachment_var18;
        dropped.attachment_var19 = stored.attachment_var19;
        dropped.attachment_var20 = stored.attachment_var20;
        dropped.attachment_var21 = stored.attachment_var21;
        result.dropped_pistol = dropped;
        result.stored_pistol_dropped = true;
        result.restore_drop_event_ran = true;
    }
    state.stored = {};
    result.clears_stored_globals = true;
    return result;
}

struct SourceHolsterActivateResult {
    SourceHolsterUnequipResult unequip;
    float wait_after_call_seconds{};
    bool equips_holster{};
    bool item_consumed{};
    bool final_equipped{};
};

// Root item_activate branch 792794779399908. It calls xx_tuoqiangtao first,
// waits 0.02, sets perk_qiangtao=1, and the default return 0 removes item 756.
inline SourceHolsterActivateResult source_holster_activate(
    InventorySystem* inventory, SourcePistolHolsterState& state) noexcept {
    SourceHolsterActivateResult result{};
    result.unequip = source_xx_tuoqiangtao(inventory, state);
    result.wait_after_call_seconds =
        kSourcePistolHolsterActivateWaitSeconds;
    state.equipped = true;
    result.equips_holster = true;
    result.item_consumed = true;
    result.final_equipped = state.equipped;
    return result;
}

struct SourceHolsterStoreResult {
    bool stored{};
    bool clears_quick_uid_and_class{};
    bool destroys_display_objects{};
    bool destroys_object1030{};
    float wait_seconds{};
    bool items_update_called{};
};

// xiexiasq event 497146514004378. The caller must have selected the held
// quick pistol by player var43. Only var16/6/3/18/19/20/21 are copied.
inline SourceHolsterStoreResult source_holster_store_quick_pistol(
    SourcePistolHolsterState& state,
    const SourceFirearmState& held_pistol) noexcept {
    SourceHolsterStoreResult result{};
    state.quick_pistol_uid = -1;
    state.quick_pistol_class = 0;
    result.clears_quick_uid_and_class = true;
    state.stored.item_id = held_pistol.item_id;
    state.stored.condition = held_pistol.condition;
    state.stored.loaded_ammo = held_pistol.loaded_ammo;
    state.stored.attachment_var18 = held_pistol.attachment_var18;
    state.stored.attachment_var19 = held_pistol.attachment_var19;
    state.stored.attachment_var20 = held_pistol.attachment_var20;
    state.stored.attachment_var21 = held_pistol.attachment_var21;
    result.destroys_display_objects = true;
    result.destroys_object1030 = true;
    result.wait_seconds = kSourcePistolHolsterStoreWaitSeconds;
    result.items_update_called = true;
    result.stored = state.stored.present();
    return result;
}

struct SourceHolsterDrawResult {
    bool drew{};
    SourceFirearmState pistol{};
    bool creates_object1030{};
    bool pins_to_player{};
    std::int64_t new_quick_pistol_uid{-1};
    bool items_update_called{};
    bool animation_redraw_called{};
    bool dispersion_update_called{};
    bool plays_pick_pistol{};
};

// qiehuangsq event 256903847699856 (global perk_qiangtao != 0). Creates a
// quick pistol object1030 at the player, sets player var43 to its new UID,
// restores var6/var3/var18/var19/var20/var21 from perk_pistol1..6, updates the
// inventory/animations/dispersion and plays "pick_pistol". The stored globals
// are not cleared by this event.
inline SourceHolsterDrawResult source_holster_draw_stored_pistol(
    SourcePistolHolsterState& state, std::int64_t new_quick_pistol_uid,
    std::string_view source_weapon_name) noexcept {
    SourceHolsterDrawResult result{};
    if (!state.equipped || !state.stored.present()) return result;
    result.drew = true;
    result.creates_object1030 = true;
    result.pins_to_player = true;
    result.new_quick_pistol_uid = new_quick_pistol_uid;
    state.quick_pistol_uid = new_quick_pistol_uid;
    state.quick_pistol_class =
        source_pistol_class_for_name(source_weapon_name);
    SourceFirearmState pistol{};
    pistol.item_id = state.stored.item_id;
    pistol.condition = state.stored.condition;
    pistol.loaded_ammo = state.stored.loaded_ammo;
    pistol.attachment_var17 = 0;
    pistol.attachment_var18 = state.stored.attachment_var18;
    pistol.attachment_var19 = state.stored.attachment_var19;
    pistol.attachment_var20 = state.stored.attachment_var20;
    pistol.attachment_var21 = state.stored.attachment_var21;
    result.pistol = pistol;
    result.items_update_called = true;
    result.animation_redraw_called = true;
    result.dispersion_update_called = true;
    result.plays_pick_pistol = true;
    return result;
}

// qiehuangsq event 700739445251418: restore fields on the ground pistol that
// Spawn_drop created when the holster was unequipped or dropped.
inline SourceFirearmState source_holster_restore_dropped_pistol(
    const SourceHolsteredPistol& stored) noexcept {
    SourceFirearmState pistol{};
    pistol.item_id = stored.item_id;
    pistol.condition = stored.condition;
    pistol.loaded_ammo = stored.loaded_ammo;
    pistol.attachment_var17 = 0;
    pistol.attachment_var18 = stored.attachment_var18;
    pistol.attachment_var19 = stored.attachment_var19;
    pistol.attachment_var20 = stored.attachment_var20;
    pistol.attachment_var21 = stored.attachment_var21;
    return pistol;
}

} // namespace minidayz::items
