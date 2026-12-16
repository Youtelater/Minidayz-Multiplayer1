#pragma once

#include "minidayz/inventory.hpp"

#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Source root item_activate branches:
//   132 (UID 3244294075300293) creates ground object 799 on
//     "items_on_ground", sets object799 var6 = item_activate param1
//     (the selected condition), then calls checkpile.
//   785 (UID 194400566705092) has the same actions with ground object 1391.
//     The shared branch also covers items 730..746. If player variable45
//     (in-vehicle state) is true, it returns "lol" and logs code 90 instead.
// Neither branch has a 189:272 return action, so the item_activate caller
// removes the selected item after the branch.
//
// Pickup:
//   Frying Pan 132: UID 5831303946950427 (GUI "shouhui") overlaps ground
//     object 799, calls Check_space_inventory(-1, 132, object799 var6),
//     clears player variables 4 and 5, destroys 799, and calls checkpile.
//   Romero 77 Hatchet 785: UID 837716563443743 (GUI "pistol-18") uses
//     family 1030 (objects 39, 71, 56, ... 1391, 799; object 1391 is a
//     member of families 1030 and 1039). It calls Check_space_inventory
//     (-1, 785, picked family1030 object var6), destroys that picked
//     object, clears player variables 43 and 44, and runs Eject_pistol,
//     xiexiapj and Switch_to_melee.
//
// Both pickup events ignore the Check_space_inventory return value and still
// destroy the ground object. The source therefore loses the ground item when
// the bag has no space. This API reports that outcome without creating a
// duplicate item. Fractional loss is not copied: only condition var6 is
// passed to Check_space_inventory.

inline constexpr std::uint16_t kSourceFryingPanItemId = 132;
inline constexpr std::uint16_t kSourceFryingPanGroundObject = 799;
inline constexpr std::uint16_t kSourceRomeroHatchetItemId = 785;
inline constexpr std::uint16_t kSourceRomeroHatchetGroundObject = 1391;

inline constexpr std::uint64_t kSourceFryingPanPlaceBranch = 3244294075300293ULL;
inline constexpr std::uint64_t kSourceFryingPanPickupEvent = 5831303946950427ULL;
inline constexpr std::uint64_t kSourceRomeroPlaceBranch = 194400566705092ULL;
inline constexpr std::uint64_t kSourceRomeroInVehicleGuardEvent = 315499429416988ULL;
inline constexpr std::uint64_t kSourceRomeroPlaceEvent = 484495978342060ULL;
inline constexpr std::uint64_t kSourceRomeroPickupMenuEvent = 837716563443743ULL;

inline constexpr std::uint8_t kSourceGroundConditionVariable = 6;
inline constexpr std::uint8_t kSourcePlayerVariable4 = 4;
inline constexpr std::uint8_t kSourcePlayerVariable5 = 5;
inline constexpr std::uint8_t kSourcePlayerInVehicleVariable = 45;
inline constexpr std::uint8_t kSourcePlayerVariable43 = 43;
inline constexpr std::uint8_t kSourcePlayerVariable44 = 44;
inline constexpr std::uint8_t kSourceRomeroBlockedLogCode = 90;

constexpr bool source_ground_place_item(std::uint16_t item_id) noexcept {
    return item_id == kSourceFryingPanItemId ||
           item_id == kSourceRomeroHatchetItemId;
}

constexpr std::uint16_t source_ground_object_for_item(
    std::uint16_t item_id) noexcept {
    return item_id == kSourceFryingPanItemId
        ? kSourceFryingPanGroundObject
        : item_id == kSourceRomeroHatchetItemId
            ? kSourceRomeroHatchetGroundObject
            : 0;
}

constexpr std::uint16_t source_item_for_ground_object(
    std::uint16_t ground_object) noexcept {
    return ground_object == kSourceFryingPanGroundObject
        ? kSourceFryingPanItemId
        : ground_object == kSourceRomeroHatchetGroundObject
            ? kSourceRomeroHatchetItemId
            : 0;
}

enum class SourceGroundPlaceOutcome : std::uint8_t {
    none,
    placed,
    refused_in_vehicle,
    invalid_item
};

struct SourcePlacedGroundItem {
    std::uint16_t item_id{};
    std::uint16_t ground_object{};
    std::uint8_t condition{};
    bool occupied{};
};

// Source order: item_activate branch places the ground object and sets its
// condition, then the caller removes the selected inventory item. The pan
// branch has no var45 guard; the hatchet branch logs code 90 and does not
// consume or place the item when in_vehicle is true.
inline SourceGroundPlaceOutcome source_place_ground_item(
    InventorySystem& inventory, std::size_t slot, bool in_vehicle,
    SourcePlacedGroundItem& ground) noexcept {
    ground = {};
    const auto* item = inventory.slot(slot);
    if (!item || item->empty() || item->count != 1 ||
        !source_ground_place_item(item->item_id))
        return SourceGroundPlaceOutcome::invalid_item;
    const auto item_id = item->item_id;
    const auto condition = item->condition;
    if (item_id == kSourceRomeroHatchetItemId && in_vehicle)
        return SourceGroundPlaceOutcome::refused_in_vehicle;
    if (!inventory.remove(slot, 1))
        return SourceGroundPlaceOutcome::none;
    ground = {item_id, source_ground_object_for_item(item_id),
              condition, true};
    return SourceGroundPlaceOutcome::placed;
}

enum class SourceGroundPickupOutcome : std::uint8_t {
    none,
    picked_up,
    lost_no_space
};

// Pickup adds the item with the saved condition (fractional loss 0), then
// clears the ground object unconditionally, matching both source events that
// ignore the Check_space_inventory return value.
inline SourceGroundPickupOutcome source_pickup_ground_item(
    SourcePlacedGroundItem& ground, InventorySystem& inventory) noexcept {
    if (!ground.occupied || ground.item_id == 0 ||
        ground.ground_object != source_ground_object_for_item(ground.item_id))
        return SourceGroundPickupOutcome::none;
    const bool added = inventory.add(
        ground.item_id, 1, 0, ground.condition, 0);
    ground = {};
    return added ? SourceGroundPickupOutcome::picked_up
                 : SourceGroundPickupOutcome::lost_no_space;
}

} // namespace minidayz::items
