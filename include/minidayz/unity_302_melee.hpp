#pragma once
#include <cstdint>
#include "minidayz/generated/source_combat_catalog.hpp"

namespace minidayz::items {

// Unity 3.0.2 melee rows absent from the original 19-row table.
// 219 Yamato Katana: decoded category 23 base damage 85 (+/-25% => 63..106),
// crit 35%, block 25%, 1.0 s interval, wear per attack 1% from its description.
// 1406 6x4 Bayonet and 1407 M9 Bayonet: 30..50, crit 25%, block 10%,
// 0.8 s interval, skinning blades; their descriptions list no wear per attack.
inline constexpr SourceMeleeStats kUnity302MeleeStats[] = {
    {219, 63, 106, 35, 25, 1000, 100},
    {1406, 30, 50, 25, 10, 800, 0},
    {1407, 30, 50, 25, 10, 800, 0},
};

constexpr const SourceMeleeStats* unity_302_melee_stats(
    std::uint16_t item) noexcept {
    for (const auto& row : kUnity302MeleeStats)
        if (row.item == item) return &row;
    return nullptr;
}

} // namespace minidayz::items
