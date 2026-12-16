#pragma once

#include "minidayz/equipment.hpp"
#include "minidayz/ground_loot.hpp"

#include <cstdint>

namespace minidayz::items {

// Original root item_activate branch 829450273651425 selects Hacksaw 82.
// The branch does not consume the hacksaw. It guards the equipped primary
// firearm type through player variable 1 (values 2, 4, 17 and 43), calls the
// matching Detach_* functions and Switch_to_melee, then creates the sawed
// firearm on items_on_ground at player x, y + 15 with:
//   variable 6 = old firearm variable 6 (condition)
//   variable 5 = -1
//   variable 3 = old firearm variable 3 (loaded magazine count)
// It clears player variables 2 and 1, destroys object 1030 (the firearm),
// sets player var21 = 1, then runs Wpn_cooldown(2), Wait(2), var21 = 0 and
// checkpile. The four created objects resolve to items 172, 171, 180 and 235.
// Attachments not named by the matching Detach_* calls are not copied to
// the sawed firearm, so they are lost with the destroyed original.
inline constexpr std::uint16_t kHacksawItemId = 82;
inline constexpr float kHacksawSeconds = 2.0f;
inline constexpr float kHacksawDropDy = 15.0f;

struct SourceHacksawRule {
    std::uint16_t weapon;
    std::uint16_t result;
    const std::uint8_t* detach;
    std::uint8_t detach_count;
};

// Detach_belt checks firearm variable 19 and returns item 83 for value 1,
// item 89 for values 2 and 3. Detach_grip checks variable 20 (and returns a
// loaded launcher grenade 105/106 through variable 21). Detach_scope checks
// variable 17. The existing detach_to_inventory helper already maps these
// source variables to the verified attachment items.
inline constexpr std::uint8_t kSourceHacksawBelt[] = {19};
// Branch 839981195452057 calls Detach_grip, Detach_scope, Detach_belt.
inline constexpr std::uint8_t kSourceHacksawBlaze[] = {20, 17, 19};

inline constexpr SourceHacksawRule kSourceHacksawRules[] = {
    {156, 172, kSourceHacksawBelt, 1},  // Mosin-Nagant -> Mosin Obrez
    {154, 171, kSourceHacksawBelt, 1},  // IZh-43 -> Sawn-Off IZh-43
    {167, 180, kSourceHacksawBelt, 1},  // M92 Repeater -> Mare's Leg
    {231, 235, kSourceHacksawBlaze, 3}, // Blaze -> Obrez Blaze
};

constexpr const SourceHacksawRule* source_hacksaw_rule(
    std::uint16_t weapon) noexcept {
    for (const auto& rule : kSourceHacksawRules)
        if (rule.weapon == weapon) return &rule;
    return nullptr;
}

// Apply the verified branch 238359033822958 transaction after the caller
// verifies item 82, the player lock and the 2-second action. A full bag makes
// detach_to_inventory refuse; the source Detach_* functions clear the
// attachment variable after Check_space_inventory, so that attachment is
// still lost with the destroyed firearm.
inline bool source_hacksaw_cut_weapon(
    InventorySystem& inventory, EquipmentSystem& equipment,
    GroundLootSystem& ground, float x, float y) noexcept {
    const auto weapon = equipment.equipped(EquipmentSlot::weapon);
    const auto* rule = source_hacksaw_rule(weapon);
    if (!rule) return false;
    constexpr auto weapon_index = static_cast<std::size_t>(EquipmentSlot::weapon);
    auto next_inventory = inventory;
    auto next_equipment = equipment;
    for (std::uint8_t i = 0; i < rule->detach_count; ++i)
        (void)next_equipment.detach_to_inventory(
            next_inventory, rule->detach[i], false);
    const auto& snapshot = next_equipment.snapshot();
    const auto& fractions = next_equipment.fraction_snapshot();
    WeaponItemState result_state{};
    result_state.loaded = next_equipment.loaded_ammo(false);
    const GroundItem dropped{
        rule->result, 1, snapshot.conditions[weapon_index],
        fractions.fractional_loss[weapon_index], result_state};
    const float drop_y = y + kHacksawDropDy;
    if (!ground.can_add(dropped, x, drop_y)) return false;
    if (!next_equipment.discard_weapon(false)) return false;
    if (!ground.add(dropped, x, drop_y)) return false;
    inventory = next_inventory;
    equipment = next_equipment;
    return true;
}

} // namespace minidayz::items
