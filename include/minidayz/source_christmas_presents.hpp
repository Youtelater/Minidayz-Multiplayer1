#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/source_spawn_condition.hpp"

#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Original root item 749 branch 460910954182967:
// set player var21 = 1, Wpn_cooldown(2), Wait(2), call shengdan_box,
// set player var21 = 0. The branch has no 189:272 return action. The
// item_activate caller treats the default return <= 0 as inventory slot
// removal, so using the source action consumes one Christmas Presents item.
//
// shengdan_box (function UID 517995587672141) sets global randy with
// choose(1..20), then runs one direct branch for every roll 1..20.
// Rolls 1..19 place items on items_on_ground at:
//   x = player x + dx, y = player y + 15
// and may set instance variable 1 on the new item. Source Spawn_drop
// semantics treat variable 1 as count for stackable items and as
// condition/charge for single-instance items.
//
// Roll 8 is a source quirk: its Create expressions read object 34 (the
// Banana template) instead of player object 193. Native uses the player's
// position for that roll so the drop stays reachable and is not lost at
// world origin.
//
// Roll 20 calls Spawn_drop(366, player x, player y, -1, -1, -1). Source
// Spawn_drop branch 366 creates Awesome Hoodie item 366 at the player
// position with variable 6 from choose(25, 25, 50, 50, 75, 100), which is
// source_spawn_condition(366, draw). The branch also creates source visual
// child objects 228 and 236 for colour layers; native ground items do not
// store those appearance layers, so only the item and its random condition
// are represented.
inline constexpr std::uint16_t kChristmasPresentsItemId = 749;
inline constexpr float kChristmasPresentsSeconds = 2.0f;
inline constexpr std::uint8_t kChristmasPresentsRolls = 20;
inline constexpr std::size_t kChristmasPresentsMaxDrops = 6;
inline constexpr std::int16_t kChristmasPresentsUnset = -1;
inline constexpr std::int16_t kChristmasPresentsRandomCondition = -2;

struct SourceChristmasPresentsDrop {
    std::uint8_t roll;
    std::uint16_t item;
    std::int8_t dx;
    std::int8_t dy;
    std::int16_t variable1;
};

inline constexpr SourceChristmasPresentsDrop kSourceChristmasPresentsDrops[] = {
    {1, 49, 5, 15, kChristmasPresentsUnset},
    {1, 49, -5, 15, kChristmasPresentsUnset},
    {1, 49, 0, 15, kChristmasPresentsUnset},
    {2, 113, 5, 15, kChristmasPresentsUnset},
    {3, 60, -5, 15, kChristmasPresentsUnset},
    {3, 71, 0, 15, kChristmasPresentsUnset},
    {4, 48, -5, 15, 100},
    {4, 68, 0, 15, 100},
    {4, 47, 5, 15, 100},
    {5, 77, 5, 15, kChristmasPresentsUnset},
    {6, 63, 5, 15, kChristmasPresentsUnset},
    {6, 63, -5, 15, kChristmasPresentsUnset},
    {7, 22, -5, 15, 100},
    {7, 22, 5, 15, 100},
    {7, 22, 0, 15, 100},
    {8, 63, 5, 15, kChristmasPresentsUnset},
    {9, 17, -5, 15, 10},
    {9, 58, -5, 15, 10},
    {9, 16, -5, 15, 10},
    {9, 12, -5, 15, 10},
    {9, 15, -5, 15, 10},
    {9, 11, -5, 15, 10},
    {10, 20, -5, 15, 5},
    {11, 91, -5, 15, kChristmasPresentsUnset},
    {12, 85, -5, 15, 100},
    {13, 82, -5, 15, kChristmasPresentsUnset},
    {13, 39, 0, 15, kChristmasPresentsUnset},
    {13, 50, 5, 15, kChristmasPresentsUnset},
    {14, 38, -5, 15, 1},
    {15, 54, -5, 15, 1},
    {16, 83, -5, 15, kChristmasPresentsUnset},
    {17, 105, -5, 15, 2},
    {17, 106, -5, 15, 2},
    {18, 116, -5, 15, kChristmasPresentsUnset},
    {19, 45, -5, 15, kChristmasPresentsUnset},
    {20, 366, 0, 0, kChristmasPresentsRandomCondition},
};

struct SourceChristmasPresentsRoll {
    const SourceChristmasPresentsDrop* first{};
    std::size_t count{};
};

inline constexpr std::uint8_t source_christmas_presents_roll(
    std::uint32_t draw) noexcept {
    return static_cast<std::uint8_t>(
        1u + ((static_cast<std::uint64_t>(draw) * kChristmasPresentsRolls) >> 32));
}

inline constexpr SourceChristmasPresentsRoll source_christmas_presents_drops(
    std::uint8_t roll) noexcept {
    constexpr std::size_t total =
        sizeof(kSourceChristmasPresentsDrops) / sizeof(kSourceChristmasPresentsDrops[0]);
    std::size_t first = 0;
    while (first < total && kSourceChristmasPresentsDrops[first].roll < roll) ++first;
    std::size_t count = 0;
    while (first + count < total &&
           kSourceChristmasPresentsDrops[first + count].roll == roll) ++count;
    return count ? SourceChristmasPresentsRoll{&kSourceChristmasPresentsDrops[first], count}
                 : SourceChristmasPresentsRoll{};
}

inline GroundItem source_christmas_presents_item(
    const SourceChristmasPresentsDrop& row, std::uint32_t random_draw = 0u) noexcept {
    GroundItem item{row.item, 1, kUseSourceItemCondition};
    if (row.variable1 == kChristmasPresentsRandomCondition) {
        item.condition = source_spawn_condition(row.item, random_draw);
    } else if (row.variable1 >= 0) {
        if (source_max_stack(row.item) > 1)
            item.count = static_cast<std::uint16_t>(row.variable1);
        else
            item.condition = static_cast<std::uint8_t>(row.variable1);
    }
    return item;
}

} // namespace minidayz::items
