#pragma once

#include <algorithm>
#include <cstdint>

namespace minidayz::items {

// item_activate Bottle 2935021370517704 and Canteen 3850113947702584
// subtract 25 charge per full sip. A bottle holds half as much water.
constexpr unsigned source_water_charge_per_unit(std::uint16_t id) noexcept {
    // Game_events 2935021370517704 and 2695635266670719 explicitly
    // group both water-filter IDs with the Water Bottle.
    return id == 54 || id == 759 || id == 760 ? 2 : id == 55 ? 1 : 0;
}

// Spawn_drop 9380488863862899 / 4108206521136634 choose one of
// five equiprobable initial charges, only for newly spawned bottles/canteens.
constexpr bool source_has_random_water_charge(std::uint16_t id) noexcept {
    return id == 54 || id == 55;
}
constexpr std::uint8_t source_initial_water_charge(std::uint32_t draw) noexcept {
    return static_cast<std::uint8_t>(((static_cast<std::uint64_t>(draw)*5u)>>32)*25u);
}

// Spawn_drop 5819175706699192 sets gasoline can (53) instance
// variable 1 with choose(0,25,50,100). Unlike bottles it has no 75 row.
constexpr bool source_has_random_container_charge(std::uint16_t id) noexcept {
    return id == 53 || source_has_random_water_charge(id);
}
constexpr std::uint8_t source_initial_container_charge(std::uint16_t id,
                                                       std::uint32_t draw) noexcept {
    constexpr std::uint8_t fuel[]{0,25,50,100};
    if(id==53) return fuel[(static_cast<std::uint64_t>(draw)*4u)>>32];
    return source_initial_water_charge(draw);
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
    // Legacy whole-unit compatibility helper. Runtime uses the exact scaled helper below.
    return {used, std::min(100u, charge + used * factor)};
}

// Charge is measured in hundredths, pump volume in 1/200 units. This
// represents the original bottle's half-unit subtraction without rounding.
constexpr SourceWaterRefill source_water_refill_scaled(
    std::uint16_t id,unsigned charge,unsigned pump_water) noexcept {
    const auto factor=source_water_charge_per_unit(id);
    if(!factor || charge>=10000u)return {0,charge};
    const auto needed=(10000u-charge)*2u/factor;
    // Factor 1 needs pairs of 1/200 units to fit the existing item save.
    const auto used=std::min(pump_water,needed)/(2u/factor)*(2u/factor);
    return {used,charge+used*factor/2u};
}

} // namespace minidayz::items
