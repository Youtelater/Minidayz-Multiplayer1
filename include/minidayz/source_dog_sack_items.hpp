#pragma once

#include "minidayz/inventory.hpp"

#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Source root item_activate branches:
//   716 Spiked Collar  (508872989381940):
//     dog_zb1 == 1 -> return "lol", log code 165.
//     perk_dog == 0 -> return "lol", log code 158.
//     perk_dog == 1 && dog_zb1 == 0 -> dog_zb1 = 1, create object 1074
//     on "Zeds" from dog animation object 893, copy its current animation
//     and pin 1074 to dog object 895. No 189:272 return action: caller
//     removes the selected collar on success.
//   717 Saddlebag (907332182397162):
//     same checks with dog_zb2, visual object 1075 and log codes 165/158.
//   40 Burlap Sack:
//     item_activate branch 137464373450207 captures a chicken:
//       nearest object 1221 with var7 != "pig_", distance <= 100,
//       object 608 var0 == object 1222 UID; mark spawner 216 var0 = 1;
//       destroy 1221/1222/608/609; player var21 = 1; Wpn_cooldown(1);
//       Wait(1); player var21 = 0; Check_space_inventory(-1,778,0).
//     item_activate2 branch 3890676334551161 child item40 679128882362671
//     captures a pig with var7 == "pig_", same distance/link/action chain
//     and Check_space_inventory(-1,779,0). No return action on success;
//     failure child 576452258862957 returns "lol" and logs code 249.
//     The caller removes one empty sack on success. Check_space_inventory
//     add failure is ignored: the animal and sack are still lost.
//   778 Burlap Sack (Chicken) (517505656754438) and
//   779 Burlap Sack (Pig) (226802731055607):
//     spawn animal objects 1221/1222 on "zed_resp"/"Zeds", link their UIDs,
//     set species variables, create sack visuals 608/609 on "Rain" pinned to
//     1222 and 608, then Check_space_inventory(-1,40,0). The captured sack
//     is consumed by the caller; failure to add the empty sack is ignored.
//
// Dog collection source (Game_events "Player stats", Timer "Dog"):
//   117971375851853: dog_item == 0, perk_cn == 0, dog 895 overlaps ground
//     object 1033, object1033 var3 == 0 and is visible -> dog_item1 =
//     object1033 var1 (count), dog_item10 = object1033 var2 (item id),
//     object1033 var3 = 901, opacity 0.
//   683555076047762: object1033 var3 == 901 -> dog_item = 1 and attach.
//   300178509805777: dog_item == 1, dog_zb2 == 1, perk_cn == 0,
//     car_box == 0, same item id as dog_item10, nearest object1033 to dog
//     895 and distance <= 200 -> var3 = 901 and opacity 0. Source does not
//     increment dog_item1 here.
//   958795824925771: dog_item10 != 0, 113 and 126 -> create carried ground
//     object 1033 with var1 = dog_item1, var2 = dog_item10, var3 = 901,
//     opacity 0.
//   928486056231519: source dog-absence condition and dog_item == 0 ->
//     clear dog_item1 and dog_item10.
//
// Dog GUI menu (submenu "s_dog"):
//   Recall event 536631359865988: reveal carried object1033 (opacity 100),
//     destroy dog895 and visuals 1074/1075, Check_space_inventory(-1,709,0),
//     then 716 if dog_zb1 and 717 if dog_zb2 (condition 0), ignore add
//     failures, clear perk_dog/dog_zb1/dog_zb2/dog_zb3. Source does not
//     clear dog_item/dog_item1/dog_item10 in this event.
//   Unequip collar event (duplicate source UID 548761573356789): destroy
//     1074, try add 716 condition 0, clear dog_zb1.
//   Unequip saddlebag event 391511529948164 child 867577109321829: destroy
//     1075, try add 717 condition 0, clear dog_zb2; if carried object1033
//     var3 == 901, reveal it (opacity 100) and set var3 = 0 first.
//   Command toggle event (duplicate source UID 548761573356789 for
//     "s_dog_zb3"): dog_zb3 = !dog_zb3.

inline constexpr std::uint16_t kSourceSpikedCollarItemId = 716;
inline constexpr std::uint16_t kSourceSaddlebagItemId = 717;
inline constexpr std::uint16_t kSourceKennelItemId = 709;
inline constexpr std::uint16_t kSourceEmptyBurlapSackItemId = 40;
inline constexpr std::uint16_t kSourceChickenSackItemId = 778;
inline constexpr std::uint16_t kSourcePigSackItemId = 779;

inline constexpr std::uint16_t kSourceDogObject = 895;
inline constexpr std::uint16_t kSourceDogAnimationSourceObject = 893;
inline constexpr std::uint16_t kSourceDogCollarVisualObject = 1074;
inline constexpr std::uint16_t kSourceDogSaddlebagVisualObject = 1075;
inline constexpr std::uint16_t kSourceDogGroundItemObject = 1033;

inline constexpr std::uint16_t kSourceAnimalActorObject = 1221;
inline constexpr std::uint16_t kSourceAnimalSpriteObject = 1222;
inline constexpr std::uint16_t kSourceAnimalSackVisualObject = 608;
inline constexpr std::uint16_t kSourceAnimalTiedVisualObject = 609;
inline constexpr std::uint16_t kSourceAnimalSpawnerMarkerObject = 216;

inline constexpr std::uint64_t kSourceCollarBranchUid = 508872989381940ULL;
inline constexpr std::uint64_t kSourceSaddlebagBranchUid = 907332182397162ULL;
inline constexpr std::uint64_t kSourceEmptySackChickenBranchUid = 137464373450207ULL;
inline constexpr std::uint64_t kSourceEmptySackPigBranchUid = 679128882362671ULL;
inline constexpr std::uint64_t kSourceChickenReleaseBranchUid = 517505656754438ULL;
inline constexpr std::uint64_t kSourcePigReleaseBranchUid = 226802731055607ULL;

inline constexpr std::uint64_t kSourceDogRecallMenuUid = 536631359865988ULL;
inline constexpr std::uint64_t kSourceDogUnequipCollarMenuUid = 548761573356789ULL;
inline constexpr std::uint64_t kSourceDogUnequipSaddlebagMenuUid = 391511529948164ULL;
inline constexpr std::uint64_t kSourceDogToggleCommandMenuUid = 548761573356789ULL;
inline constexpr std::uint64_t kSourceDogFirstPickupUid = 117971375851853ULL;
inline constexpr std::uint64_t kSourceDogAttachPickupUid = 683555076047762ULL;
inline constexpr std::uint64_t kSourceDogSaddlebagPickupUid = 300178509805777ULL;
inline constexpr std::uint64_t kSourceDogCarriedItemObjectUid = 958795824925771ULL;
inline constexpr std::uint64_t kSourceDogEmptyCarryResetUid = 928486056231519ULL;

inline constexpr int kSourceDogAlreadyInstalledLogCode = 165;
inline constexpr int kSourceDogMissingDogLogCode = 158;
inline constexpr int kSourceEmptySackNoTargetLogCode = 249;

inline constexpr int kSourceDogItemHiddenState = 901;
inline constexpr int kSourceDogItemVisibleState = 0;
inline constexpr int kSourceDogItemHiddenOpacity = 0;
inline constexpr int kSourceDogItemVisibleOpacity = 100;
inline constexpr std::uint16_t kSourceDogSaddlebagRange = 200;
inline constexpr std::uint16_t kSourceSackCaptureRange = 100;
// Dog creation event 908538787882003 action [895,173,"run",[0,140]]
// sets the source Bullet run speed to 140 px/s. The native stop radius 40 px
// remains a native adaptation; the source uses overlap/collision events.
inline constexpr float kSourceDogFollowSpeed = 140.0f;
inline constexpr float kSourceDogFollowStopDistance = 40.0f;
inline constexpr float kSourceSackCaptureLockSeconds = 1.0f;
inline constexpr float kSourceSackCaptureCooldownSeconds = 1.0f;

inline constexpr std::uint16_t kSourceChickenSpriteVar2 = 5;
inline constexpr std::uint16_t kSourcePigSpriteVar2 = 20;
inline constexpr std::uint16_t kSourcePigSpriteVar7 = 20;
inline constexpr std::uint16_t kSourceChickenAttackRadius = 40;
inline constexpr std::uint16_t kSourcePigAttackRadius = 30;
inline constexpr std::uint16_t kSourceAnimalLineOfSight = 100;

inline constexpr const char* kSourceDogVisualLayer = "Zeds";
inline constexpr const char* kSourceAnimalActorLayer = "zed_resp";
inline constexpr const char* kSourceAnimalSpriteLayer = "Zeds";
inline constexpr const char* kSourceAnimalVisualLayer = "Rain";
inline constexpr const char* kSourcePigAnimationPrefix = "pig_";
inline constexpr const char* kSourceChickenAnimationPrefix = "";

struct SourceDogState {
    bool perk_dog{};   // global perk_dog: dog active
    bool dog_zb1{};    // collar installed
    bool dog_zb2{};    // saddlebag installed
    bool dog_zb3{};    // dog command toggle from s_dog_zb3
    bool dog_item{};   // carrying flag set by event 683555076047762
    std::uint16_t dog_item1{};   // carried count
    std::uint16_t dog_item10{};  // carried item id
};

enum class SourceDogEquipResult : std::uint8_t {
    none,
    installed,
    already_installed,
    no_dog,
    invalid_item
};

struct SourceDogEquipOutcome {
    SourceDogEquipResult result{SourceDogEquipResult::none};
    std::uint16_t item_id{};
    std::uint16_t visual_object{};
    int log_code{};
    bool consumed{};
    bool spawn_visual{};
    bool copies_dog_animation{};
    bool pinned_to_dog{};
};

inline SourceDogEquipOutcome source_install_dog_item(
    InventorySystem& inventory, std::size_t slot,
    SourceDogState& dog) noexcept {
    SourceDogEquipOutcome outcome{};
    const auto* item = inventory.slot(slot);
    if (!item || item->empty() || item->count == 0 ||
        (item->item_id != kSourceSpikedCollarItemId &&
         item->item_id != kSourceSaddlebagItemId)) {
        outcome.result = SourceDogEquipResult::invalid_item;
        return outcome;
    }
    outcome.item_id = item->item_id;
    const bool collar = item->item_id == kSourceSpikedCollarItemId;
    const bool& installed = collar ? dog.dog_zb1 : dog.dog_zb2;
    if (installed) {
        outcome.result = SourceDogEquipResult::already_installed;
        outcome.log_code = kSourceDogAlreadyInstalledLogCode;
        return outcome;
    }
    if (!dog.perk_dog) {
        outcome.result = SourceDogEquipResult::no_dog;
        outcome.log_code = kSourceDogMissingDogLogCode;
        return outcome;
    }
    if (!inventory.remove(slot, 1)) {
        outcome.result = SourceDogEquipResult::none;
        return outcome;
    }
    if (collar) dog.dog_zb1 = true;
    else dog.dog_zb2 = true;
    outcome.result = SourceDogEquipResult::installed;
    outcome.visual_object = collar ? kSourceDogCollarVisualObject
                                   : kSourceDogSaddlebagVisualObject;
    outcome.consumed = true;
    outcome.spawn_visual = true;
    outcome.copies_dog_animation = true;
    outcome.pinned_to_dog = true;
    return outcome;
}

enum class SourceDogUnequipResult : std::uint8_t {
    none,
    unequipped,
    not_installed,
    invalid_item
};

struct SourceDogUnequipOutcome {
    SourceDogUnequipResult result{SourceDogUnequipResult::none};
    std::uint16_t item_id{};
    std::uint16_t destroyed_visual_object{};
    bool returned_to_inventory{};
    bool revealed_carried_item{};
};

inline SourceDogUnequipOutcome source_unequip_dog_item(
    SourceDogState& dog, InventorySystem& inventory,
    std::uint16_t item_id) noexcept {
    SourceDogUnequipOutcome outcome{};
    if (item_id != kSourceSpikedCollarItemId &&
        item_id != kSourceSaddlebagItemId) {
        outcome.result = SourceDogUnequipResult::invalid_item;
        return outcome;
    }
    outcome.item_id = item_id;
    const bool collar = item_id == kSourceSpikedCollarItemId;
    bool& installed = collar ? dog.dog_zb1 : dog.dog_zb2;
    if (!installed) {
        outcome.result = SourceDogUnequipResult::not_installed;
        return outcome;
    }
    outcome.destroyed_visual_object = collar
        ? kSourceDogCollarVisualObject : kSourceDogSaddlebagVisualObject;
    if (!collar && dog.dog_item) {
        // Source child 211874033493850 reveals carried object1033 and sets
        // var3 back to 0 before returning item 717 and clearing dog_zb2.
        outcome.revealed_carried_item = true;
    }
    // Check_space_inventory(-1, item, 0) result is ignored by the source.
    outcome.returned_to_inventory = inventory.add(item_id, 1, 0, 0, 0);
    installed = false;
    outcome.result = SourceDogUnequipResult::unequipped;
    return outcome;
}

inline bool source_toggle_dog_command(SourceDogState& dog) noexcept {
    dog.dog_zb3 = !dog.dog_zb3;
    return dog.dog_zb3;
}

struct SourceDogRecallOutcome {
    bool kennel_returned{};
    bool collar_returned{};
    bool saddlebag_returned{};
    bool revealed_carried_item{};
    bool destroyed_dog{};
    bool destroyed_collar_visual{};
    bool destroyed_saddlebag_visual{};
};

inline SourceDogRecallOutcome source_recall_dog(
    SourceDogState& dog, InventorySystem& inventory) noexcept {
    SourceDogRecallOutcome outcome{};
    outcome.revealed_carried_item = dog.dog_item;
    outcome.destroyed_dog = true;
    outcome.destroyed_collar_visual = true;
    outcome.destroyed_saddlebag_visual = true;
    outcome.kennel_returned = inventory.add(
        kSourceKennelItemId, 1, 0, 0, 0);
    if (dog.dog_zb1)
        outcome.collar_returned = inventory.add(
            kSourceSpikedCollarItemId, 1, 0, 0, 0);
    if (dog.dog_zb2)
        outcome.saddlebag_returned = inventory.add(
            kSourceSaddlebagItemId, 1, 0, 0, 0);
    dog.perk_dog = false;
    dog.dog_zb1 = false;
    dog.dog_zb2 = false;
    dog.dog_zb3 = false;
    // Source recall does not clear dog_item/dog_item1/dog_item10.
    return outcome;
}

struct SourceDogGroundItem {
    std::uint16_t count{1};      // object1033 var1
    std::uint16_t item_id{};     // object1033 var2
    int state{kSourceDogItemVisibleState}; // object1033 var3
    int opacity{kSourceDogItemVisibleOpacity};
    float x{}, y{};
    bool visible{true};
};

inline bool source_dog_pickup_first(
    SourceDogState& dog, SourceDogGroundItem& item,
    bool dog_overlaps_item, bool item_visible, bool perk_cn = false) noexcept {
    if (dog.dog_item || perk_cn || !dog_overlaps_item || !item_visible ||
        !item.visible || item.state != kSourceDogItemVisibleState)
        return false;
    dog.dog_item1 = item.count;
    dog.dog_item10 = item.item_id;
    item.state = kSourceDogItemHiddenState;
    item.opacity = kSourceDogItemHiddenOpacity;
    // Event 683555076047762 then marks the 901 object as attached.
    dog.dog_item = true;
    return true;
}

inline bool source_dog_saddlebag_collect(
    SourceDogState& dog, SourceDogGroundItem& item,
    float dog_x, float dog_y, bool item_is_nearest_to_dog,
    bool perk_cn = false, bool car_box = false) noexcept {
    if (!dog.dog_item || !dog.dog_zb2 || perk_cn || car_box ||
        item.state != kSourceDogItemVisibleState ||
        item.item_id != dog.dog_item10 || !item_is_nearest_to_dog)
        return false;
    const float dx = item.x - dog_x;
    const float dy = item.y - dog_y;
    if (dx * dx + dy * dy >
        static_cast<float>(kSourceDogSaddlebagRange) *
        static_cast<float>(kSourceDogSaddlebagRange))
        return false;
    item.state = kSourceDogItemHiddenState;
    item.opacity = kSourceDogItemHiddenOpacity;
    // Source event 300178509805777 does not increment dog_item1.
    return true;
}

inline bool source_dog_carried_ground_item(
    const SourceDogState& dog, SourceDogGroundItem& out) noexcept {
    out = {};
    if (dog.dog_item10 == 0 || dog.dog_item10 == 113 ||
        dog.dog_item10 == 126)
        return false;
    out.count = dog.dog_item1;
    out.item_id = dog.dog_item10;
    out.state = kSourceDogItemHiddenState;
    out.opacity = kSourceDogItemHiddenOpacity;
    out.visible = true;
    return true;
}

inline bool source_dog_clear_empty_carry_fields(
    SourceDogState& dog, bool source_dog_absence_condition) noexcept {
    if (!source_dog_absence_condition || dog.dog_item) return false;
    dog.dog_item1 = 0;
    dog.dog_item10 = 0;
    return true;
}

enum class SourceSackSpecies : std::uint8_t { chicken, pig };
enum class SourceSackUseChannel : std::uint8_t { primary, secondary };
enum class SourceSackCaptureOutcome : std::uint8_t {
    none,
    captured,
    refused,
    invalid_item
};

struct SourceSackTarget {
    SourceSackSpecies species{SourceSackSpecies::chicken};
    float x{}, y{};
    bool visual_linked{};           // object608 var0 == object1222 UID
    std::uint64_t spawn_marker_uid{}; // object1221 var3 (object216 UID)
};

struct SourceSackCaptureResult {
    SourceSackCaptureOutcome outcome{SourceSackCaptureOutcome::none};
    std::uint16_t capture_item_id{};
    bool consumed_empty_sack{};
    bool animal_removed{};
    bool visuals_destroyed{};
    bool capture_item_added{};
    bool marked_spawn_marker{};
    std::uint64_t spawn_marker_uid{};
    bool player_var21_lock{};
    float lock_seconds{};
    float cooldown_seconds{};
};

inline SourceSackCaptureResult source_capture_animal_with_sack(
    InventorySystem& inventory, std::size_t slot,
    SourceSackUseChannel channel, float player_x, float player_y,
    const SourceSackTarget* targets, std::size_t target_count) noexcept {
    SourceSackCaptureResult outcome{};
    const auto* item = inventory.slot(slot);
    if (!item || item->empty() || item->count == 0 ||
        item->item_id != kSourceEmptyBurlapSackItemId) {
        outcome.outcome = SourceSackCaptureOutcome::invalid_item;
        return outcome;
    }
    const SourceSackSpecies wanted = channel == SourceSackUseChannel::primary
        ? SourceSackSpecies::chicken : SourceSackSpecies::pig;
    const SourceSackTarget* best = nullptr;
    float best_distance = 0.0f;
    if (targets) {
        for (std::size_t i = 0; i < target_count; ++i) {
            if (targets[i].species != wanted) continue;
            const float dx = targets[i].x - player_x;
            const float dy = targets[i].y - player_y;
            const float distance = dx * dx + dy * dy;
            if (!best || distance < best_distance) {
                best = &targets[i];
                best_distance = distance;
            }
        }
    }
    const float range = static_cast<float>(kSourceSackCaptureRange);
    if (!best || best_distance > range * range) {
        // Source failure child 576452258862957 returns "lol" and logs 249;
        // the caller keeps the empty sack.
        outcome.outcome = SourceSackCaptureOutcome::refused;
        return outcome;
    }
    if (best->spawn_marker_uid != 0) {
        // Source child 193240087330354/236153215317886 selects object216 by
        // UID and sets its var0 = 1.
        outcome.marked_spawn_marker = true;
        outcome.spawn_marker_uid = best->spawn_marker_uid;
    }
    if (!best->visual_linked) {
        outcome.outcome = SourceSackCaptureOutcome::refused;
        return outcome;
    }
    outcome.capture_item_id = channel == SourceSackUseChannel::primary
        ? kSourceChickenSackItemId : kSourcePigSackItemId;
    // Check_space_inventory runs inside the branch while the empty sack is
    // still in the selected slot. Only after the branch returns does the
    // item_activate caller remove the empty sack.
    outcome.capture_item_added = inventory.add(
        outcome.capture_item_id, 1, 0, 0, 0);
    if (!inventory.remove(slot, 1)) {
        outcome.outcome = SourceSackCaptureOutcome::none;
        return outcome;
    }
    outcome.outcome = SourceSackCaptureOutcome::captured;
    outcome.consumed_empty_sack = true;
    outcome.animal_removed = true;
    outcome.visuals_destroyed = true;
    outcome.player_var21_lock = true;
    outcome.lock_seconds = kSourceSackCaptureLockSeconds;
    outcome.cooldown_seconds = kSourceSackCaptureCooldownSeconds;
    return outcome;
}

struct SourceReleasedAnimal {
    SourceSackSpecies species{SourceSackSpecies::chicken};
    std::uint16_t actor_object{kSourceAnimalActorObject};
    std::uint16_t sprite_object{kSourceAnimalSpriteObject};
    std::uint16_t sack_visual_object{kSourceAnimalSackVisualObject};
    std::uint16_t tied_visual_object{kSourceAnimalTiedVisualObject};
    const char* actor_layer{kSourceAnimalActorLayer};
    const char* sprite_layer{kSourceAnimalSpriteLayer};
    const char* visual_layer{kSourceAnimalVisualLayer};
    const char* animation_prefix{kSourceChickenAnimationPrefix};
    std::uint16_t actor_var4{};
    std::uint16_t sprite_var2{};
    std::uint16_t sprite_var7{};
    std::uint16_t attack_radius{};
    std::uint16_t line_of_sight{kSourceAnimalLineOfSight};
    bool actors_linked_by_uid{true};
    bool visuals_pinned_to_sprite{true};
    bool tied_visual_pinned_to_sack{true};
    bool visual_linked_to_sprite_uid{true};
};

enum class SourceSackReleaseOutcome : std::uint8_t {
    none,
    released,
    invalid_item
};

struct SourceSackReleaseResult {
    SourceSackReleaseOutcome outcome{SourceSackReleaseOutcome::none};
    bool consumed_captured_sack{};
    bool empty_sack_added{};
    SourceReleasedAnimal animal{};
};

inline SourceSackReleaseResult source_release_captured_sack(
    InventorySystem& inventory, std::size_t slot) noexcept {
    SourceSackReleaseResult outcome{};
    const auto* item = inventory.slot(slot);
    if (!item || item->empty() || item->count == 0 ||
        (item->item_id != kSourceChickenSackItemId &&
         item->item_id != kSourcePigSackItemId)) {
        outcome.outcome = SourceSackReleaseOutcome::invalid_item;
        return outcome;
    }
    const bool pig = item->item_id == kSourcePigSackItemId;
    // Check_space_inventory(-1, 40, 0) runs inside the branch before the
    // caller removes the selected captured sack. A full bag therefore loses
    // the empty sack even though the caller later frees the selected slot.
    outcome.empty_sack_added = inventory.add(
        kSourceEmptyBurlapSackItemId, 1, 0, 0, 0);
    if (!inventory.remove(slot, 1)) {
        outcome.outcome = SourceSackReleaseOutcome::none;
        return outcome;
    }
    outcome.outcome = SourceSackReleaseOutcome::released;
    outcome.consumed_captured_sack = true;
    outcome.animal.species = pig ? SourceSackSpecies::pig
                                 : SourceSackSpecies::chicken;
    outcome.animal.animation_prefix = pig ? kSourcePigAnimationPrefix
                                          : kSourceChickenAnimationPrefix;
    outcome.animal.sprite_var2 = pig ? kSourcePigSpriteVar2
                                     : kSourceChickenSpriteVar2;
    outcome.animal.sprite_var7 = pig ? kSourcePigSpriteVar7 : 0;
    outcome.animal.attack_radius = pig ? kSourcePigAttackRadius
                                       : kSourceChickenAttackRadius;
    return outcome;
}

} // namespace minidayz::items
