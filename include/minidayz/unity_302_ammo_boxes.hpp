#pragma once
#include <cstdint>
#include "minidayz/source_ammo_box_items.hpp"

namespace minidayz::items {

// Unity 3.0.2 item_activate branch 354317408660719 adds two loaded Ammo Box
// item IDs for the new ammo types. Child 4000897547095419 sets ammo_id=854
// and ammo_max=50; child 4005295593608263 sets ammo_id=855 and ammo_max=50.
// The old 15-row source table stays unchanged.
struct Unity302AmmoBoxRow {
    std::uint16_t box_id;
    std::uint16_t ammo_id;
    std::uint16_t ammo_max;
};

inline constexpr Unity302AmmoBoxRow kUnity302AmmoBoxRows[] = {
    {1433, 854, 50},
    {1434, 855, 50},
};

constexpr const Unity302AmmoBoxRow* unity_302_ammo_box_row(
    std::uint16_t box_id) noexcept {
    for (const auto& row : kUnity302AmmoBoxRows)
        if (row.box_id == box_id) return &row;
    return nullptr;
}

constexpr bool unity_302_is_ammo_box(std::uint16_t box_id) noexcept {
    return unity_302_ammo_box_row(box_id) != nullptr;
}

constexpr bool unity_302_ammo_box_type_allowed(std::uint16_t ammo_id) noexcept {
    for (const auto& row : kUnity302AmmoBoxRows)
        if (row.ammo_id == ammo_id) return true;
    return false;
}

constexpr std::uint16_t unity_302_loaded_ammo_box_id(
    std::uint16_t ammo_id) noexcept {
    if (ammo_id == 854) return 1433;
    if (ammo_id == 855) return 1434;
    return 0;
}

inline SourceAmmoBoxUsePlan unity_302_ammo_box_use_plan(
    std::uint16_t box_id, std::int64_t param1) noexcept {
    SourceAmmoBoxUsePlan plan{};
    plan.box_id = box_id;
    plan.param1 = param1;
    const auto* row = unity_302_ammo_box_row(box_id);
    if (!row) return plan;
    plan.plays_eject_sound = true;
    plan.ammo_id = row->ammo_id;
    plan.ammo_max = row->ammo_max;
    if (param1 <= static_cast<std::int64_t>(row->ammo_max)) {
        plan.kind = SourceAmmoBoxUseKind::unpack_all;
        plan.added_empty_box_id = kSourceEmptyAmmoBoxItemId;
        plan.added_empty_box_condition = 0;
        plan.added_ammo_count = param1;
        plan.returned_value = 0;
        plan.removes_box = true;
    } else {
        plan.kind = SourceAmmoBoxUseKind::unpack_one_stack;
        plan.added_ammo_count = row->ammo_max;
        plan.returned_value =
            param1 - static_cast<std::int64_t>(row->ammo_max);
        plan.removes_box = false;
    }
    return plan;
}

// Same source caller rules as the old 762..776 boxes, using the Unity
// 1433/1434 row. Unpack order and ignored full-bag failures are preserved.
inline bool apply_unity_302_ammo_box_use(InventorySystem& inventory,
                                         std::size_t slot) noexcept {
    const auto* item = inventory.slot(slot);
    if (!item || item->empty() || item->count != 1) return false;
    const auto* row = unity_302_ammo_box_row(item->item_id);
    if (!row) return false;
    const auto plan = unity_302_ammo_box_use_plan(
        item->item_id, ammo_box_rounds(*item));
    if (plan.kind == SourceAmmoBoxUseKind::unpack_all) {
        (void)inventory.add(kSourceEmptyAmmoBoxItemId, 1, 0, 0, 0);
        if (plan.added_ammo_count > 0)
            (void)inventory.add(row->ammo_id,
                static_cast<std::uint16_t>(plan.added_ammo_count));
        return inventory.remove(slot, 1);
    }
    if (plan.kind == SourceAmmoBoxUseKind::unpack_one_stack) {
        (void)inventory.add(row->ammo_id, row->ammo_max);
        const auto remaining = static_cast<std::uint16_t>(plan.returned_value);
        const auto whole = static_cast<std::uint8_t>((remaining + 99u) / 100u);
        const auto fraction =
            static_cast<std::uint8_t>(whole * 100u - remaining);
        if (!inventory.remove(slot, 1)) return false;
        return inventory.add_to_slot(slot, row->box_id, 1, 0, whole, fraction);
    }
    return false;
}

} // namespace minidayz::items
