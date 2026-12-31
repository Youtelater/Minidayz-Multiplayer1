#pragma once
#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 corpse interaction group 516258804588820 (Merged pick and
// interact). Parent condition overlaps the player with a dead body object.
// Search actions set player var21, Wpn_cooldown(3), Wait(3), then apply the
// health penalty unless perk_shoutao != 0 (any glove) or perk_fanghua != 0.
// Objects 717/782/1317/1332 also call Hit_effect and may set player var35=1
// when player var51 (immune) is set. Glove reward events 6701071381041382 /
// 6180913857991425 / 1773037916277022 / 1679186129600624 use the Unity 3.0.2
// item 1411 Surgical Gloves instead of old 700/701 drops.
struct SourceCorpseLootRule {
    std::uint16_t object;
    std::uint8_t health_penalty;
    bool calls_hit_effect;
    bool sets_var35_when_immune;
    std::uint16_t primary_item;
    std::uint16_t secondary_item;
    std::uint8_t secondary_chance_die; // choose(1..die)==1, 0 = none
    std::uint16_t surgical_gloves_die; // choose(1..die)==1 gives 1411, 0 = none
};

inline constexpr SourceCorpseLootRule kSourceCorpseLootRules[] = {
    {733, 5, false, false, 99, 0, 0, 0},
    {222, 5, false, false, 40, 0, 0, 0},
    {595, 5, false, false, 133, 0, 0, 0},
    {1251, 10, false, false, 1086, 0, 0, 0},
    {717, 10, true, false, 0, 703, 2, 6},
    {782, 15, true, false, 0, 713, 2, 4},
    {1317, 30, true, true, 0, 711, 2, 0},
    {1332, 30, true, true, 0, 702, 2, 0},
};

constexpr const SourceCorpseLootRule* source_corpse_loot_rule(
        std::uint16_t object) noexcept {
    for (const auto& rule : kSourceCorpseLootRules)
        if (rule.object == object) return &rule;
    return nullptr;
}

constexpr bool source_corpse_loot_immune(std::uint8_t glove_perk,
        std::uint8_t fanghua_perk) noexcept {
    return glove_perk != 0u || fanghua_perk != 0u;
}

constexpr std::uint8_t source_corpse_loot_health_penalty(
        std::uint16_t object, std::uint8_t glove_perk,
        std::uint8_t fanghua_perk) noexcept {
    if (source_corpse_loot_immune(glove_perk, fanghua_perk)) return 0u;
    const auto* rule = source_corpse_loot_rule(object);
    return rule ? rule->health_penalty : 0u;
}

constexpr bool source_corpse_loot_sets_var35(
        std::uint16_t object, bool player_var51,
        std::uint8_t glove_perk, std::uint8_t fanghua_perk) noexcept {
    if (source_corpse_loot_immune(glove_perk, fanghua_perk)) return false;
    const auto* rule = source_corpse_loot_rule(object);
    return rule && rule->sets_var35_when_immune && player_var51;
}

// roll_one_to_die is the source choose(1..die) result in [1, die].
constexpr std::uint16_t source_corpse_loot_secondary_item(
        std::uint16_t object, std::uint8_t roll_one_to_die,
        bool surgical_gloves_roll_matched) noexcept {
    const auto* rule = source_corpse_loot_rule(object);
    if (!rule) return 0u;
    if (rule->surgical_gloves_die != 0u && surgical_gloves_roll_matched)
        return 1411u;
    if (rule->secondary_chance_die != 0u && roll_one_to_die == 1u)
        return rule->secondary_item;
    return 0u;
}

} // namespace minidayz::items
