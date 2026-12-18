#pragma once

#include "minidayz/inventory.hpp"

#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Original root item 88 branch 691460972135190 (child 127677387037558):
// set player var21, Wpn_cooldown(1), Wait(1), Save_run_progress,
// Questbox_crack, clear var21, Update_Stats.
//
// Questbox_crack (function UID 824255588114194) sets global randy with
// choose(1..20), then runs one direct Create branch for randy 1..19.
// There is no branch for randy 20, so that roll spawns nothing.
// Each Create action places an item on layer items_on_ground at:
//   x = player x + dx (or player x - 5 for subtract expressions)
//   y = player y + 15
// and may then Set instance variable 1 on the new item. Source Spawn_drop
// semantics treat variable 1 as count for stackable items and as
// condition/charge for single-instance items.
//
// Roll 8 is a source quirk: its Create expressions read object 34 (the
// Banana template) instead of player object 193. Native uses the player's
// position for that roll so the drop stays reachable and is not lost at
// world origin.
inline constexpr std::uint16_t kProtectiveCaseItemId = 88;
inline constexpr float kProtectiveCaseSeconds = 1.0f;
inline constexpr std::uint8_t kProtectiveCaseRolls = 20;
inline constexpr std::size_t kProtectiveCaseMaxDrops = 6;
inline constexpr std::int16_t kProtectiveCaseUnset = -1;

// Questbox_crack child 846964004012561: if global Q_task_id == 0, call
// Karma(perk_neiceng1 == 136 ? 0 : -10).
// Questbox_crack child 752229582177300: if global Q_task_id == 3, set global
// Q_status = 2, then call Karma(perk_neiceng1 == 136 ? 0 : -20).
// perk_neiceng1 mirrors the equipped inner head mask item ID 133..136 and is
// reset to 0 when the mask is removed. Native has no quest system, so its
// always-default Q_task_id is 0. Karma() adds its argument to global
// karma_points; unlock thresholds (>= 89, <= -111) are outside Step 4B.
inline constexpr std::int32_t kProtectiveCaseClownMaskId = 136;
inline constexpr std::int32_t kProtectiveCaseDefaultTaskId = 0;
inline constexpr std::int32_t kProtectiveCaseClownTaskId = 3;
inline constexpr std::int32_t kProtectiveCaseClownTaskStatus = 2;

struct SourceProtectiveCaseKarma {
    bool applies{};
    std::int32_t delta{};
    bool sets_q_status{};
    std::int32_t q_status{};
};

inline constexpr std::int32_t source_protective_case_mask_code(
    std::uint16_t underlayer_item_id) noexcept {
    return underlayer_item_id >= 133 && underlayer_item_id <= 136
        ? static_cast<std::int32_t>(underlayer_item_id) : 0;
}

inline constexpr SourceProtectiveCaseKarma source_protective_case_karma(
    std::int32_t q_task_id, std::int32_t mask_code) noexcept {
    if (q_task_id == kProtectiveCaseDefaultTaskId)
        return {true,
                mask_code == kProtectiveCaseClownMaskId ? 0 : -10,
                false, 0};
    if (q_task_id == kProtectiveCaseClownTaskId)
        return {true,
                mask_code == kProtectiveCaseClownMaskId ? 0 : -20,
                true, kProtectiveCaseClownTaskStatus};
    return {};
}

struct SourceProtectiveCaseDrop {
    std::uint8_t roll;
    std::uint16_t item;
    std::int8_t dx;
    std::int8_t dy;
    std::int16_t variable1;
};

inline constexpr SourceProtectiveCaseDrop kSourceProtectiveCaseDrops[] = {
    {1, 49, 5, 15, kProtectiveCaseUnset},
    {1, 49, -5, 15, kProtectiveCaseUnset},
    {1, 49, 0, 15, kProtectiveCaseUnset},
    {2, 113, 5, 15, kProtectiveCaseUnset},
    {3, 60, -5, 15, kProtectiveCaseUnset},
    {3, 71, 0, 15, kProtectiveCaseUnset},
    {4, 48, -5, 15, 100},
    {4, 68, 0, 15, 100},
    {4, 47, 5, 15, 100},
    {5, 77, 5, 15, kProtectiveCaseUnset},
    {6, 63, 5, 15, kProtectiveCaseUnset},
    {6, 63, -5, 15, kProtectiveCaseUnset},
    {7, 22, -5, 15, 100},
    {7, 22, 5, 15, 100},
    {7, 22, 0, 15, 100},
    {8, 63, 5, 15, kProtectiveCaseUnset},
    {9, 17, -5, 15, 10},
    {9, 58, -5, 15, 10},
    {9, 16, -5, 15, 10},
    {9, 12, -5, 15, 10},
    {9, 15, -5, 15, 10},
    {9, 11, -5, 15, 10},
    {10, 20, -5, 15, 5},
    {11, 91, -5, 15, kProtectiveCaseUnset},
    {12, 85, -5, 15, 100},
    {13, 82, -5, 15, kProtectiveCaseUnset},
    {13, 39, 0, 15, kProtectiveCaseUnset},
    {13, 50, 5, 15, kProtectiveCaseUnset},
    {14, 38, -5, 15, 1},
    {15, 54, -5, 15, 1},
    {16, 83, -5, 15, kProtectiveCaseUnset},
    {17, 105, -5, 15, 2},
    {17, 106, -5, 15, 2},
    {18, 116, -5, 15, kProtectiveCaseUnset},
    {19, 45, -5, 15, kProtectiveCaseUnset},
};

struct SourceProtectiveCaseRoll {
    const SourceProtectiveCaseDrop* first{};
    std::size_t count{};
};

inline constexpr std::uint8_t source_protective_case_roll(
    std::uint32_t draw) noexcept {
    return static_cast<std::uint8_t>(
        1u + ((static_cast<std::uint64_t>(draw) * kProtectiveCaseRolls) >> 32));
}

inline constexpr SourceProtectiveCaseRoll source_protective_case_drops(
    std::uint8_t roll) noexcept {
    constexpr std::size_t total =
        sizeof(kSourceProtectiveCaseDrops) / sizeof(kSourceProtectiveCaseDrops[0]);
    std::size_t first = 0;
    while (first < total && kSourceProtectiveCaseDrops[first].roll < roll) ++first;
    std::size_t count = 0;
    while (first + count < total &&
           kSourceProtectiveCaseDrops[first + count].roll == roll) ++count;
    return count ? SourceProtectiveCaseRoll{&kSourceProtectiveCaseDrops[first], count}
                 : SourceProtectiveCaseRoll{};
}

inline GroundItem source_protective_case_item(
    const SourceProtectiveCaseDrop& row) noexcept {
    GroundItem item{row.item, 1, kUseSourceItemCondition};
    if (row.variable1 >= 0) {
        if (source_max_stack(row.item) > 1)
            item.count = static_cast<std::uint16_t>(row.variable1);
        else
            item.condition = static_cast<std::uint8_t>(row.variable1);
    }
    return item;
}

} // namespace minidayz::items
