#pragma once
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 decoded canned-food item activations (events 950551353699945,
// 468535675962086, 649484275334448 and 479563244425284). Each activation
// plays EatingSoft_0 at -10 dB, locks variable21 for two seconds and then
// applies hunger (var13), thirst (var14) and, for Unknown Can, resistance
// (var50) deltas. perk_hamster level >= 2 adds +10 hunger to all four.
struct Unity302ConsumableRow {
    std::uint16_t item_id;
    bool secondary;
    float hunger;
    float thirst;
    std::uint16_t random_hunger_max;
    std::uint16_t random_thirst_max;
    std::uint16_t random_resistance_max;
    float hamster_hunger_bonus;
    std::uint64_t event_uid;
};

inline constexpr Unity302ConsumableRow kUnity302Consumables[] = {
    {821, false, 20.0f, 0.0f, 0, 0, 0, 0.0f, 1139218753767709ULL},
    {822, false, 20.0f, 5.0f, 0, 0, 0, 10.0f, 5595532917100483ULL},
    {880, false, 15.0f, 5.0f, 0, 0, 0, 0.0f, 5453559302393981ULL},
    {881, false, 15.0f, 5.0f, 0, 0, 0, 0.0f, 4953349434146964ULL},
    {1402, false, 15.0f, 20.0f, 0, 0, 0, 10.0f, 950551353699945ULL},
    {1403, false, 25.0f, 10.0f, 0, 0, 0, 10.0f, 468535675962086ULL},
    {1404, false, 0.0f, 0.0f, 40, 20, 20, 10.0f, 649484275334448ULL},
    {1405, false, 15.0f, 10.0f, 0, 0, 0, 10.0f, 479563244425284ULL},
};
inline constexpr std::size_t kUnity302ConsumableCount =
    sizeof(kUnity302Consumables) / sizeof(kUnity302Consumables[0]);

constexpr const Unity302ConsumableRow* unity_302_consumable(
    std::uint16_t item_id) noexcept {
    for (const auto& row : kUnity302Consumables)
        if (row.item_id == item_id) return &row;
    return nullptr;
}

// c2runtime random(0,max) returns 0..max floating point, and [19,80] floor
// turns it into 0..max-1. The source consumes one 32-bit RNG draw per call.
constexpr std::uint16_t unity_302_random_floor(
    std::uint32_t draw, std::uint16_t max) noexcept {
    return max == 0 ? 0u
        : static_cast<std::uint16_t>((static_cast<std::uint64_t>(draw) * max) >> 32);
}

} // namespace minidayz::items
