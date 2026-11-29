#pragma once

#include <algorithm>
#include <cstdint>

namespace minidayz::items {

// item_activate Bottle 2935021370517704 and Canteen 3850113947702584
// subtract 25 charge per full sip. A bottle holds half as much water.
constexpr unsigned source_water_charge_per_unit(std::uint16_t id) noexcept {
    return id == 54 ? 2 : id == 55 ? 1 : 0;
}

inline constexpr unsigned kWaterSipCharge = 25;
inline constexpr float kWaterUseSeconds = 2.0f;

struct SourceWaterRefill {
    unsigned pump_used{};
    unsigned new_charge{};
};

constexpr SourceWaterRefill source_water_refill(
    std::uint16_t id, unsigned charge, unsigned pump_water) noexcept {
    const auto factor = source_water_charge_per_unit(id);
    if (!factor || charge >= 100) return {0, charge};
    // item_activate2 events 5723072407978811 / 6460581177424641 and
    // their partial-fill branches consume only the missing water.
    const auto used = std::min(pump_water, (100 - charge + factor - 1) / factor);
    // Native pump volume is integral. Round a half-unit debit up rather
    // than leave an odd bottle charge permanently stuck at 99%.
    return {used, std::min(100u, charge + used * factor)};
}

} // namespace minidayz::items
