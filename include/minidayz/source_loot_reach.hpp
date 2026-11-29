#pragma once

#include <cmath>

namespace minidayz::items {

// Original checkpile event 253517814133609 limits the search to 20 units.
inline constexpr float kSourceLootReach = 20.0f;

// Sample the short approach against the same solid masks used for walking.
// Do not test the player's own point, which can be on the edge of a mask
// when loading an older save. The loot point itself still has to be clear.
template <class SolidAt>
bool source_loot_path_is_clear(float from_x, float from_y,
                               float to_x, float to_y, SolidAt solid_at) noexcept {
    const float dx = to_x - from_x;
    const float dy = to_y - from_y;
    const float distance_squared = dx * dx + dy * dy;
    if (!std::isfinite(distance_squared) ||
        distance_squared > kSourceLootReach * kSourceLootReach)
        return false;

    constexpr float samples_per_unit = 2.0f;
    const int steps = static_cast<int>(std::ceil(
        std::sqrt(distance_squared) * samples_per_unit));
    for (int i = 1; i < steps; ++i) {
        const float t = static_cast<float>(i) / steps;
        if (solid_at(from_x + dx * t, from_y + dy * t)) return false;
    }
    return !solid_at(to_x, to_y);
}

} // namespace minidayz::items
