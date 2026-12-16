#pragma once

#include "minidayz/inventory.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace minidayz::items {

// Source item_activate branch 3371617421403587 for Rope 41:
//   call xx_tuoyao; Wait(0.02); set global perk_yao = 1.
// The branch has no 189:272 return action, so the item_activate caller
// removes the selected Rope item after this branch.
inline constexpr std::uint16_t kSourceRopeItemId = 41;
inline constexpr std::uint64_t kSourceRopeItemBranchUid = 3371617421403587ULL;
inline constexpr std::uint64_t kSourceXxTuoyaoFunctionUid = 226158501833153ULL;
inline constexpr std::uint64_t kSourceRopeUnequipEventUid = 240085670160943ULL;
inline constexpr std::uint64_t kSourceXiexiajzFunctionUid = 4755387740411929ULL;
inline constexpr std::uint64_t kSourceQiehuangjzFunctionUid = 782330625809870ULL;
inline constexpr float kSourceRopeEquipWaitSeconds = 0.02f;
inline constexpr float kSourceRopeReturnWaitSeconds = 0.01f;
inline constexpr float kSourceMeleeCaptureWaitSeconds = 0.02f;

// Check_space_inventory(-1, 41, 0) returns the old rope at condition 0.
inline constexpr std::uint8_t kSourceRopeReturnCondition = 0;

// Spawn_drop(perk_melee0, player x, player y, -1, -1, -1). The source does
// not pass perk_melee1 as the condition argument.
inline constexpr std::int16_t kSourceMeleeDropConditionArgument = -1;

// Source xiexiajz refusal log codes. The rules inspect player var45 (vehicle)
// and player var4 (melee weapon category).
inline constexpr int kSourceMeleeInVehicleLogCode = 90;
inline constexpr int kSourceMeleeRestrictedLogCode = 142;
inline constexpr int kSourceMeleeEmptyLogCode = 143;

inline constexpr std::array<std::uint8_t, 5>
    kSourceMeleeRestrictedCategories{7, 8, 9, 20, 21};

constexpr bool source_melee_category_is_restricted(std::uint8_t category) noexcept {
    for (const auto value : kSourceMeleeRestrictedCategories) {
        if (category == value) return true;
    }
    return false;
}

// Source qiehuangjz maps object1030 variable 10 (weapon name) to player
// variable 4 and GUI object 19 frame. These are the 15 decoded branches.
struct SourceMeleeCardRule {
    std::string_view source_weapon_name;
    std::uint8_t player_var4;
    std::uint16_t gui_object19_frame;
};

inline constexpr std::array<SourceMeleeCardRule, 15> kSourceMeleeCardRules{{
    {"Split Axe", 1, 1},
    {"Baseball Bat", 4, 4},
    {"Baseball Bat+", 18, 16},
    {"Fireaxe", 5, 5},
    {"Crowbar", 6, 6},
    {"Pickaxe", 10, 10},
    {"Pitchfork", 11, 11},
    {"sword", 15, 13},
    {"dianju", 19, 17},
    {"fire m", 22, 20},
    {"katana", 17, 15},
    {"pan", 16, 14},
    {"Sledgehammer", 12, 12},
    {"Pipe Wrench", 3, 3},
    {"shovel", 2, 2},
}};

constexpr const SourceMeleeCardRule* source_melee_card_rule(
    std::string_view source_weapon_name) noexcept {
    for (const auto& row : kSourceMeleeCardRules) {
        if (row.source_weapon_name == source_weapon_name) return &row;
    }
    return nullptr;
}

// Saved equivalent of globals perk_yao / perk_melee0 / perk_melee1.
struct SourceMeleeSlingState {
    bool rope_equipped{};
    std::uint16_t slung_item_id{};
    std::uint8_t slung_condition{};
};

// Caller-provided equivalent of the active held melee object1030 selected by
// player var5 and its player var4 category / object1030 var10 weapon name.
struct SourceHeldMelee {
    bool object_exists{};
    std::uint16_t item_id{};
    std::uint8_t condition{};
    std::uint8_t weapon_category{};  // player var4
    std::string_view source_weapon_name{};  // object1030 var10
};

struct SourceSlingDropRequest {
    bool spawn_drop_called{};
    std::uint16_t item_id{};
    std::int16_t condition_argument{kSourceMeleeDropConditionArgument};
};

struct SourceRopeUseResult {
    bool equipped{};
    bool unequipped_existing{};
    bool old_rope_returned{};
    bool old_rope_lost_no_space{};
    bool ui_refresh_called{};
    SourceSlingDropRequest drop{};
};

// Item 41 use branch. Source order: xx_tuoyao runs first (which returns the
// old rope, calls Spawn_drop for the slung melee, waits, calls qiehuangjz and
// clears perk_melee0/1), then Wait(0.02), then perk_yao = 1. The selected
// inventory Rope is removed by the item_activate caller after this function.
inline bool source_use_rope(InventorySystem& inventory, std::size_t rope_slot,
                            SourceMeleeSlingState& state,
                            SourceRopeUseResult& result) noexcept {
    result = {};
    const auto* selected = inventory.slot(rope_slot);
    if (!selected || selected->empty() || selected->item_id != kSourceRopeItemId) {
        return false;
    }

    if (state.rope_equipped) {
        result.unequipped_existing = true;
        state.rope_equipped = false;

        // Check_space_inventory(-1, 41, 0): a full bag loses the old rope
        // because the return value is ignored by the source.
        if (inventory.add(kSourceRopeItemId, 1, 0, kSourceRopeReturnCondition, 0)) {
            result.old_rope_returned = true;
        } else {
            result.old_rope_lost_no_space = true;
        }

        // The source calls Spawn_drop unconditionally. item_id 0 has no
        // Spawn_drop branch and must be ignored by the drop executor.
        result.drop.spawn_drop_called = true;
        result.drop.item_id = state.slung_item_id;
        result.drop.condition_argument = kSourceMeleeDropConditionArgument;

        // Wait(0.01), qiehuangjz, then clear perk_melee0 and perk_melee1.
        result.ui_refresh_called = true;
        state.slung_item_id = 0;
        state.slung_condition = 0;
    }

    // Wait(0.02), then set perk_yao = 1.
    state.rope_equipped = true;
    result.equipped = true;

    // item_activate caller default return <= 0 removes the selected Rope.
    return inventory.remove(rope_slot, 1);
}

struct SourceMeleeUnequipResult {
    bool refused_in_vehicle{};
    bool refused_restricted_category{};
    bool refused_empty{};
    int notice_log_code{};
    bool old_slung_dropped{};
    bool refresh_ui_called{};
    bool refresh_before_slung_globals_clear{};
    bool active_stored{};
    bool active_object_destroyed{};
    SourceSlingDropRequest drop{};
};

// Source function xiexiajz. This is the source melee removal path that stores
// an active held melee into perk_melee0/1 and drops any previously slung melee.
inline SourceMeleeUnequipResult source_unequip_melee(
    SourceMeleeSlingState& state, const SourceHeldMelee& active,
    bool player_in_vehicle) noexcept {
    SourceMeleeUnequipResult result{};

    if (player_in_vehicle) {
        result.refused_in_vehicle = true;
        result.notice_log_code = kSourceMeleeInVehicleLogCode;
        return result;
    }

    if (source_melee_category_is_restricted(active.weapon_category)) {
        result.refused_restricted_category = true;
        result.notice_log_code = kSourceMeleeRestrictedLogCode;
        return result;
    }

    if (active.weapon_category == 0 && state.slung_item_id == 0) {
        result.refused_empty = true;
        result.notice_log_code = kSourceMeleeEmptyLogCode;
        // The source continues to the sibling branch, but there is no active
        // object1030 to store in the normal empty-hand state.
        if (!active.object_exists) return result;
    }

    // Branch 8767550855396048: if perk_melee0 != 0, drop it first.
    if (state.slung_item_id != 0) {
        result.old_slung_dropped = true;
        result.drop.spawn_drop_called = true;
        result.drop.item_id = state.slung_item_id;
        result.drop.condition_argument = kSourceMeleeDropConditionArgument;
        // Wait(0.01), call qiehuangjz while globals are still set, then clear.
        result.refresh_ui_called = true;
        result.refresh_before_slung_globals_clear = true;
        state.slung_item_id = 0;
        state.slung_condition = 0;
    }

    // Branch 2526198435034953: select held object1030 by player var5. Source
    // clears var5/var4, waits 0.02, calls Items_update, stores item id and
    // condition, then destroys object1030.
    if (active.object_exists) {
        result.active_stored = true;
        result.active_object_destroyed = true;
        state.slung_item_id = active.item_id;
        state.slung_condition = active.condition;
    }

    return result;
}

enum class SourceMeleeCardOutcome : std::uint8_t {
    none,
    restored_slung_with_rope,
    restored_candidate_condition_without_rope,
};

struct SourceMeleeCardCandidate {
    bool object_exists{};
    std::uint16_t item_id{};   // object1030 var16
    std::uint8_t condition{};  // object1030 var6
    std::uint8_t var0{};       // object1030 var0
    bool var5_is_minus_one{};  // player var5 == -1
    bool overlaps_player{};
    std::string_view source_weapon_name{};  // object1030 var10
};

struct SourceMeleeCardResult {
    SourceMeleeCardOutcome outcome{SourceMeleeCardOutcome::none};
    bool pickup_sound{};
    bool items_update_called{};
    bool animation_redraw_called{};
    bool category_matched{};
    std::uint8_t player_var4{};
    std::uint16_t gui_object19_frame{};
    std::uint16_t restored_item_id{};
    std::uint8_t restored_condition{};
    bool condition_updated{};
    float restored_y_offset{};
    bool checkpile_called{};
};

// Source function qiehuangjz (Melee card sheet).
inline SourceMeleeCardResult source_switch_to_melee_card(
    const SourceMeleeSlingState& state, bool gui_object19_is_melee,
    const SourceMeleeCardCandidate& candidate) noexcept {
    SourceMeleeCardResult result{};

    // Branch 507934624484370: object19 var0 == "Melee", perk_yao != 0,
    // object1030 var16 == perk_melee0, var0 == 0, var5 == -1, overlaps player.
    if (gui_object19_is_melee && state.rope_equipped &&
        state.slung_item_id != 0 && candidate.object_exists &&
        candidate.item_id == state.slung_item_id && candidate.var0 == 0 &&
        candidate.var5_is_minus_one && candidate.overlaps_player) {
        result.outcome = SourceMeleeCardOutcome::restored_slung_with_rope;
        result.restored_item_id = state.slung_item_id;
        result.restored_condition = state.slung_condition;
        result.pickup_sound = true;
        result.items_update_called = true;
        result.animation_redraw_called = true;
        if (const auto* rule =
                source_melee_card_rule(candidate.source_weapon_name)) {
            result.category_matched = true;
            result.player_var4 = rule->player_var4;
            result.gui_object19_frame = rule->gui_object19_frame;
        }
        return result;
    }

    // Branch 700739445251418: perk_yao == 0, same candidate match. Source
    // copies perk_melee1 into object1030 var6, moves it to player x, y+0.1
    // and calls checkpile.
    if (!state.rope_equipped && state.slung_item_id != 0 &&
        candidate.object_exists && candidate.item_id == state.slung_item_id &&
        candidate.var0 == 0 && candidate.var5_is_minus_one &&
        candidate.overlaps_player) {
        result.outcome =
            SourceMeleeCardOutcome::restored_candidate_condition_without_rope;
        result.restored_item_id = state.slung_item_id;
        result.restored_condition = state.slung_condition;
        result.condition_updated = true;
        result.restored_y_offset = 0.1f;
        result.checkpile_called = true;
        return result;
    }

    return result;
}

}  // namespace minidayz::items
