#pragma once
#include <cstdint>
#include "minidayz/generated/unity_302_equipment_catalog.hpp"

namespace minidayz::items {

constexpr std::uint8_t kUnity302EquipSlotHead = 0;
constexpr std::uint8_t kUnity302EquipSlotVest = 1;

constexpr const Unity302EquipmentRow* unity_302_equipment_row(
    std::uint16_t item_id) noexcept {
    for (const auto& row : kUnity302EquipmentRows)
        if (row.item_id == item_id) return &row;
    return nullptr;
}

constexpr std::uint8_t unity_302_equipment_category(
    std::uint16_t item_id) noexcept {
    const auto* row = unity_302_equipment_row(item_id);
    return row ? row->player_var : 0;
}

constexpr bool unity_302_headgear_var7_for_item(
    std::uint16_t item_id, int& player_var7) noexcept {
    const auto* row = unity_302_equipment_row(item_id);
    if (!row || row->slot != kUnity302EquipSlotHead) return false;
    player_var7 = row->player_var;
    return true;
}

constexpr bool unity_302_headgear_accepts_9v_battery_var7(
    int player_var7) noexcept {
    for (const auto& row : kUnity302EquipmentRows)
        if (row.slot == kUnity302EquipSlotHead &&
            row.accepts_battery &&
            static_cast<int>(row.player_var) == player_var7)
            return true;
    return false;
}

constexpr bool unity_302_item_accepts_9v_battery(
    std::uint16_t item_id) noexcept {
    int var7 = 0;
    return unity_302_headgear_var7_for_item(item_id, var7) &&
           unity_302_headgear_accepts_9v_battery_var7(var7);
}

// Ground placement variants decoded from Unity item_activate branches:
// 790 creates ground object 1429 (item 789 NVG P45), 823 creates object
// 2046 (item 279 GPNVG-18). The selected item is removed by the caller.
constexpr std::uint16_t unity_302_ground_place_target(
    std::uint16_t item_id) noexcept {
    if (item_id == 790) return 789;
    if (item_id == 823) return 279;
    return item_id;
}

constexpr bool unity_302_is_ground_place_item(std::uint16_t item_id) noexcept {
    return item_id == 790 || item_id == 823;
}

} // namespace minidayz::items
