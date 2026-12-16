#pragma once

#include "minidayz/item_use.hpp"

#include <cstdint>

namespace minidayz::items {

// Root item_activate branch 354317408660719 handles loaded ammo boxes
// 762..776 through one OR condition group. Store item 761 (empty box) has no
// item_activate branch in the original event sheet.
inline constexpr std::uint16_t kSourceEmptyAmmoBoxItemId = 761;
inline constexpr std::uint16_t kSourceFirstLoadedAmmoBoxItemId = 762;
inline constexpr std::uint16_t kSourceLastLoadedAmmoBoxItemId = 776;
inline constexpr std::uint64_t kSourceAmmoBoxBranchEventUid = 354317408660719ULL;
inline constexpr std::uint64_t kSourceAmmoBoxMapEventUid = 945761972354359ULL;
inline constexpr std::uint64_t kSourceAmmoBoxAllBranchEventUid = 984700459599389ULL;
inline constexpr std::uint64_t kSourceAmmoBoxStackBranchEventUid = 509106295964166ULL;
inline constexpr std::uint64_t kSourceAmmoBoxEjectEventUid = 412626153056989ULL;
inline constexpr std::uint64_t kSourceAmmoBoxEjectActionUid = 783414452271923ULL;

// Exact original 762..776 box -> loose ammo and max-stack table from the
// mapping children of branch 354317408660719. The current native item_use.cpp
// kBoxAmmoTypes table has the same 15 ammo IDs in the same order, and
// source_max_stack() returns the same max value for each ammo ID.
struct SourceAmmoBoxRow {
    std::uint16_t box_id;
    std::uint16_t ammo_id;
    std::uint16_t ammo_max;
};

inline constexpr SourceAmmoBoxRow kSourceAmmoBoxRows[] = {
    {762, 11, 50},
    {763, 12, 60},
    {764, 13, 40},
    {765, 14, 50},
    {766, 15, 50},
    {767, 16, 50},
    {768, 17, 30},
    {769, 58, 80},
    {770, 69, 60},
    {771, 100, 60},
    {772, 101, 50},
    {773, 138, 40},
    {774, 758, 30},
    {775, 105, 10},
    {776, 106, 10},
};

inline constexpr const SourceAmmoBoxRow* source_ammo_box_row(
    std::uint16_t box_id) noexcept {
    for (const auto& row : kSourceAmmoBoxRows) {
        if (row.box_id == box_id) return &row;
    }
    return nullptr;
}

inline constexpr std::uint16_t source_ammo_box_ammo_item(
    std::uint16_t box_id) noexcept {
    const auto* row = source_ammo_box_row(box_id);
    return row ? row->ammo_id : 0;
}

inline constexpr std::uint16_t source_ammo_box_max_stack(
    std::uint16_t box_id) noexcept {
    const auto* row = source_ammo_box_row(box_id);
    return row ? row->ammo_max : 0;
}

enum class SourceAmmoBoxUseKind : std::uint8_t {
    invalid_box,
    unpack_all,
    unpack_one_stack,
};

// Result of the original item_activate branch before the caller applies the
// return value. param1 is the stored box value (remaining rounds/count).
// - param1 <= ammo_max: Check_space_inventory(-1, 761, 0) then
//   Check_space_inventory(-1, ammo_id, param1). No 189:272 return action
//   runs, so the caller default return <= 0 removes the selected box.
// - param1 > ammo_max: return param1 - ammo_max (action 189:272), then
//   Check_space_inventory(-1, ammo_id, ammo_max). The caller keeps the box
//   with the positive return value as its new stored value.
// - The sibling eject action always runs and plays the original "eject" cue.
// - Check_space_inventory results are ignored. A failed add loses items in
//   the exact source order without rolling back the box change/removal.
struct SourceAmmoBoxUsePlan {
    SourceAmmoBoxUseKind kind{SourceAmmoBoxUseKind::invalid_box};
    std::uint16_t box_id{};
    std::uint16_t ammo_id{};
    std::uint16_t ammo_max{};
    std::int64_t param1{};
    std::uint16_t added_empty_box_id{};
    std::uint32_t added_empty_box_condition{};
    std::int64_t added_ammo_count{};
    std::int64_t returned_value{};
    bool removes_box{};
    bool plays_eject_sound{};
};

inline constexpr SourceAmmoBoxUsePlan source_ammo_box_use_plan(
    std::uint16_t box_id, std::int64_t param1) noexcept {
    SourceAmmoBoxUsePlan plan{};
    plan.box_id = box_id;
    plan.param1 = param1;
    plan.plays_eject_sound = true;
    const auto* row = source_ammo_box_row(box_id);
    if (!row) {
        plan.plays_eject_sound = false;
        return plan;
    }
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

// Apply the source branch to a native InventorySystem slot. Native box slots
// use the existing condition * 100 - fractional_loss round encoding, the same
// representation read by native ammo_box_rounds(). The add order, ignored
// inventory failures, partial stack return and final caller removal match the
// original branch and caller.
inline bool apply_source_ammo_box_use(InventorySystem& inventory,
                                      std::size_t slot) noexcept {
    const auto* item = inventory.slot(slot);
    if (!item || item->empty() || item->count != 1) return false;
    const auto* row = source_ammo_box_row(item->item_id);
    if (!row) return false;
    const auto plan = source_ammo_box_use_plan(
        item->item_id, ammo_box_rounds(*item));
    if (plan.kind == SourceAmmoBoxUseKind::unpack_all) {
        (void)inventory.add(kSourceEmptyAmmoBoxItemId, 1, 0, 0, 0);
        if (plan.added_ammo_count > 0) {
            (void)inventory.add(row->ammo_id,
                static_cast<std::uint16_t>(plan.added_ammo_count));
        }
        return inventory.remove(slot, 1);
    }
    if (plan.kind == SourceAmmoBoxUseKind::unpack_one_stack) {
        (void)inventory.add(row->ammo_id, row->ammo_max);
        const auto remaining = static_cast<std::uint16_t>(plan.returned_value);
        const auto whole = static_cast<std::uint8_t>((remaining + 99u) / 100u);
        const auto fraction =
            static_cast<std::uint8_t>(whole * 100u - remaining);
        // Caller keeps the selected slot and sets its new value after the
        // function returns. Replace the native slot record with the same
        // item ID and the encoded remaining rounds, preserving slot index.
        if (!inventory.remove(slot, 1)) return false;
        return inventory.add_to_slot(slot, row->box_id, 1, 0, whole, fraction);
    }
    return false;
}

} // namespace minidayz::items
