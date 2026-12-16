#include "minidayz/source_dog_sack_items.hpp"

#include <cassert>
#include <string_view>

using namespace minidayz;
using namespace minidayz::items;

namespace {

std::size_t find_item(const InventorySystem& inventory, std::uint16_t id) {
    for (std::size_t i = 0; i < inventory.capacity(); ++i) {
        const auto* slot = inventory.slot(i);
        if (slot && !slot->empty() && slot->item_id == id) return i;
    }
    return inventory.capacity();
}


void fill_inventory(InventorySystem& inventory) {
    for (std::size_t attempt = 0;
         inventory.occupied_slots() < inventory.capacity() &&
         attempt < inventory.capacity() * 2; ++attempt) {
        (void)inventory.add(132, 1, 1);
    }
    assert(inventory.occupied_slots() == inventory.capacity());
}

} // namespace

int main() {
    static_assert(kSourceSpikedCollarItemId == 716);
    static_assert(kSourceSaddlebagItemId == 717);
    static_assert(kSourceKennelItemId == 709);
    static_assert(kSourceEmptyBurlapSackItemId == 40);
    static_assert(kSourceChickenSackItemId == 778);
    static_assert(kSourcePigSackItemId == 779);
    static_assert(kSourceDogObject == 895);
    static_assert(kSourceDogCollarVisualObject == 1074);
    static_assert(kSourceDogSaddlebagVisualObject == 1075);
    static_assert(kSourceAnimalActorObject == 1221);
    static_assert(kSourceAnimalSpriteObject == 1222);
    static_assert(kSourceAnimalSackVisualObject == 608);
    static_assert(kSourceAnimalTiedVisualObject == 609);
    static_assert(kSourceDogAlreadyInstalledLogCode == 165);
    static_assert(kSourceDogMissingDogLogCode == 158);
    static_assert(kSourceEmptySackNoTargetLogCode == 249);
    static_assert(kSourceDogItemHiddenState == 901);
    static_assert(kSourceDogSaddlebagRange == 200);
    static_assert(kSourceSackCaptureRange == 100);
    static_assert(kSourceChickenSpriteVar2 == 5);
    static_assert(kSourcePigSpriteVar2 == 20);
    static_assert(kSourcePigSpriteVar7 == 20);
    static_assert(kSourceChickenAttackRadius == 40);
    static_assert(kSourcePigAttackRadius == 30);

    // Collar 716: no dog returns "lol" log 158 without consuming.
    {
        InventorySystem inventory;
        assert(inventory.add(716, 1, 0, 100));
        SourceDogState dog{};
        SourceDogEquipOutcome out =
            source_install_dog_item(inventory, find_item(inventory, 716), dog);
        assert(out.result == SourceDogEquipResult::no_dog);
        assert(out.log_code == kSourceDogMissingDogLogCode);
        assert(!out.consumed && !out.spawn_visual);
        assert(inventory.count(716) == 1 && !dog.dog_zb1);
    }

    // Collar 716: active dog installs collar, consumes item and spawns 1074.
    {
        InventorySystem inventory;
        assert(inventory.add(716, 1, 0, 100));
        SourceDogState dog{};
        dog.perk_dog = true;
        const auto slot = find_item(inventory, 716);
        SourceDogEquipOutcome out = source_install_dog_item(inventory, slot, dog);
        assert(out.result == SourceDogEquipResult::installed);
        assert(dog.perk_dog && dog.dog_zb1 && !dog.dog_zb2);
        assert(out.item_id == 716 && out.visual_object == 1074);
        assert(out.consumed && out.spawn_visual && out.copies_dog_animation &&
               out.pinned_to_dog);
        assert(inventory.count(716) == 0);
        // Already installed: log 165, second collar not consumed.
        assert(inventory.add(716, 1, 0, 100));
        out = source_install_dog_item(inventory, find_item(inventory, 716), dog);
        assert(out.result == SourceDogEquipResult::already_installed);
        assert(out.log_code == kSourceDogAlreadyInstalledLogCode);
        assert(!out.consumed && !out.spawn_visual);
        assert(inventory.count(716) == 1);
    }

    // Saddlebag 717: same guards and visual 1075.
    {
        InventorySystem inventory;
        assert(inventory.add(717, 1, 0, 100));
        SourceDogState dog{};
        SourceDogEquipOutcome out =
            source_install_dog_item(inventory, find_item(inventory, 717), dog);
        assert(out.result == SourceDogEquipResult::no_dog && out.log_code == 158);
        assert(inventory.count(717) == 1);
        dog.perk_dog = true;
        out = source_install_dog_item(inventory, find_item(inventory, 717), dog);
        assert(out.result == SourceDogEquipResult::installed);
        assert(dog.dog_zb2 && out.visual_object == 1075 && out.consumed);
        assert(inventory.count(717) == 0);
        assert(inventory.add(717, 1, 0, 100));
        out = source_install_dog_item(inventory, find_item(inventory, 717), dog);
        assert(out.result == SourceDogEquipResult::already_installed &&
               out.log_code == 165 && inventory.count(717) == 1);
    }

    // Invalid slot does nothing.
    {
        InventorySystem inventory;
        assert(inventory.add(40, 1));
        SourceDogState dog{};
        dog.perk_dog = true;
        const auto out = source_install_dog_item(inventory, find_item(inventory, 40), dog);
        assert(out.result == SourceDogEquipResult::invalid_item);
        assert(!out.consumed && !dog.dog_zb1 && !dog.dog_zb2);
    }

    // Unequip collar returns item 716 with condition 0.
    {
        InventorySystem inventory;
        assert(inventory.add(716, 1, 0, 100));
        SourceDogState dog{};
        dog.perk_dog = true;
        assert(source_install_dog_item(inventory, 0, dog).consumed);
        const auto out = source_unequip_dog_item(dog, inventory, 716);
        assert(out.result == SourceDogUnequipResult::unequipped);
        assert(out.destroyed_visual_object == 1074);
        assert(out.returned_to_inventory && !out.revealed_carried_item);
        assert(!dog.dog_zb1);
        const auto slot = find_item(inventory, 716);
        assert(slot < inventory.capacity());
        assert(inventory.slot(slot)->condition == 0 &&
               inventory.slot(slot)->fractional_loss == 0);
        // Not installed now: source menu cannot duplicate it.
        const auto again = source_unequip_dog_item(dog, inventory, 716);
        assert(again.result == SourceDogUnequipResult::not_installed);
        assert(inventory.count(716) == 1);
    }

    // Full bag loses returned collar but still clears dog_zb1.
    {
        InventorySystem inventory;
        assert(inventory.add(716, 1, 0, 100));
        SourceDogState dog{};
        dog.perk_dog = true;
        assert(source_install_dog_item(inventory, 0, dog).consumed);
        fill_inventory(inventory);
        const auto out = source_unequip_dog_item(dog, inventory, 716);
        assert(out.result == SourceDogUnequipResult::unequipped);
        assert(!out.returned_to_inventory && !dog.dog_zb1);
        assert(find_item(inventory, 716) == inventory.capacity());
    }

    // Unequip saddlebag while carrying reveals carried item, returns 717.
    {
        InventorySystem inventory;
        assert(inventory.add(717, 1, 0, 100));
        SourceDogState dog{};
        dog.perk_dog = true;
        dog.dog_item = true;
        dog.dog_item1 = 3;
        dog.dog_item10 = 12;
        assert(source_install_dog_item(inventory, 0, dog).consumed);
        const auto out = source_unequip_dog_item(dog, inventory, 717);
        assert(out.result == SourceDogUnequipResult::unequipped);
        assert(out.destroyed_visual_object == 1075);
        assert(out.revealed_carried_item && out.returned_to_inventory);
        assert(!dog.dog_zb2);
        // Source event does not clear carrying fields here.
        assert(dog.dog_item && dog.dog_item1 == 3 && dog.dog_item10 == 12);
        const auto slot = find_item(inventory, 717);
        assert(slot < inventory.capacity() && inventory.slot(slot)->condition == 0);
    }

    // Dog command toggle and recall returns items in source order with cond 0.
    {
        InventorySystem inventory;
        SourceDogState dog{};
        dog.perk_dog = true;
        dog.dog_zb1 = true;
        dog.dog_zb2 = true;
        assert(!dog.dog_zb3);
        assert(source_toggle_dog_command(dog));
        assert(dog.dog_zb3);
        assert(!source_toggle_dog_command(dog));
        dog.dog_item = true;
        dog.dog_item1 = 2;
        dog.dog_item10 = 40;
        const auto out = source_recall_dog(dog, inventory);
        assert(out.kennel_returned && out.collar_returned &&
               out.saddlebag_returned);
        assert(out.revealed_carried_item && out.destroyed_dog &&
               out.destroyed_collar_visual && out.destroyed_saddlebag_visual);
        assert(!dog.perk_dog && !dog.dog_zb1 && !dog.dog_zb2 && !dog.dog_zb3);
        assert(dog.dog_item && dog.dog_item1 == 2 && dog.dog_item10 == 40);
        for (std::uint16_t id : {std::uint16_t(709), std::uint16_t(716),
                                 std::uint16_t(717)}) {
            const auto slot = find_item(inventory, id);
            assert(slot < inventory.capacity());
            assert(inventory.slot(slot)->condition == 0);
        }
    }

    // Recall with a full bag loses all returned items but still resets dog.
    {
        InventorySystem inventory;
        fill_inventory(inventory);
        SourceDogState dog{};
        dog.perk_dog = true;
        dog.dog_zb1 = true;
        dog.dog_zb2 = true;
        const auto out = source_recall_dog(dog, inventory);
        assert(!out.kennel_returned && !out.collar_returned &&
               !out.saddlebag_returned);
        assert(!dog.perk_dog && !dog.dog_zb1 && !dog.dog_zb2);
        assert(inventory.count(709) == 0 && inventory.count(716) == 0 &&
               inventory.count(717) == 0);
    }

    // Dog first pickup: requires no cargo, no perk_cn, overlap and visible.
    {
        SourceDogState dog{};
        SourceDogGroundItem item{4, 12, 0, 100, 10.0f, 20.0f, true};
        assert(!source_dog_pickup_first(dog, item, false, true));
        assert(!source_dog_pickup_first(dog, item, true, true, true));
        item.state = 901;
        assert(!source_dog_pickup_first(dog, item, true, true));
        item.state = 0;
        assert(source_dog_pickup_first(dog, item, true, true));
        assert(dog.dog_item && dog.dog_item1 == 4 && dog.dog_item10 == 12);
        assert(item.state == 901 && item.opacity == 0);
        assert(!source_dog_pickup_first(dog, item, true, true));
    }

    // Saddlebag collect: same item id, dog_item==1, dog_zb2==1, 200 range,
    // no perk_cn/car_box; hides item without changing carried count.
    {
        SourceDogState dog{};
        dog.perk_dog = true;
        dog.dog_zb1 = true;
        dog.dog_zb2 = true;
        dog.dog_item = true;
        dog.dog_item1 = 2;
        dog.dog_item10 = 12;
        SourceDogGroundItem item{1, 12, 0, 100, 200.0f, 0.0f, true};
        assert(source_dog_saddlebag_collect(dog, item, 0.0f, 0.0f, true));
        assert(item.state == 901 && item.opacity == 0);
        assert(dog.dog_item1 == 2);
        SourceDogGroundItem other{1, 17, 0, 100, 10.0f, 0.0f, true};
        assert(!source_dog_saddlebag_collect(dog, other, 0.0f, 0.0f, true));
        SourceDogGroundItem too_far{1, 12, 0, 100, 200.1f, 0.0f, true};
        assert(!source_dog_saddlebag_collect(dog, too_far, 0.0f, 0.0f, true));
        SourceDogGroundItem good{1, 12, 0, 100, 1.0f, 0.0f, true};
        assert(!source_dog_saddlebag_collect(dog, good, 0.0f, 0.0f, false));
        assert(!source_dog_saddlebag_collect(dog, good, 0.0f, 0.0f, true, true));
        assert(!source_dog_saddlebag_collect(dog, good, 0.0f, 0.0f, true, false, true));
        dog.dog_zb2 = false;
        assert(!source_dog_saddlebag_collect(dog, good, 0.0f, 0.0f, true));
        dog.dog_zb2 = true;
        dog.dog_item = false;
        assert(!source_dog_saddlebag_collect(dog, good, 0.0f, 0.0f, true));
    }

    // Carried object recreation and empty carry reset.
    {
        SourceDogState dog{};
        dog.dog_item1 = 5;
        dog.dog_item10 = 12;
        SourceDogGroundItem out{};
        assert(source_dog_carried_ground_item(dog, out));
        assert(out.count == 5 && out.item_id == 12 && out.state == 901 &&
               out.opacity == 0 && out.visible);
        for (std::uint16_t excluded : {std::uint16_t(0), std::uint16_t(113),
                                       std::uint16_t(126)}) {
            dog.dog_item10 = excluded;
            assert(!source_dog_carried_ground_item(dog, out));
        }
        dog.dog_item10 = 12;
        dog.dog_item = true;
        assert(!source_dog_clear_empty_carry_fields(dog, true));
        assert(dog.dog_item1 == 5 && dog.dog_item10 == 12);
        dog.dog_item = false;
        assert(!source_dog_clear_empty_carry_fields(dog, false));
        assert(dog.dog_item1 == 5);
        assert(source_dog_clear_empty_carry_fields(dog, true));
        assert(dog.dog_item1 == 0 && dog.dog_item10 == 0);
    }

    // Empty sack 40 primary captures chicken, consumes sack, adds 778.
    {
        InventorySystem inventory;
        assert(inventory.add(40, 1));
        const SourceSackTarget targets[] = {
            {SourceSackSpecies::chicken, 20.0f, 0.0f, true, 0},
            {SourceSackSpecies::chicken, 101.0f, 0.0f, true, 0},
            {SourceSackSpecies::pig, 5.0f, 0.0f, false, 0},
        };
        const SourceSackCaptureResult out = source_capture_animal_with_sack(
            inventory, find_item(inventory, 40), SourceSackUseChannel::primary,
            0.0f, 0.0f, targets, 3);
        assert(out.outcome == SourceSackCaptureOutcome::captured);
        assert(out.consumed_empty_sack && out.animal_removed &&
               out.visuals_destroyed && out.capture_item_added);
        assert(out.capture_item_id == 778 && out.player_var21_lock);
        assert(out.lock_seconds == 1.0f && out.cooldown_seconds == 1.0f);
        assert(inventory.count(40) == 0 && inventory.count(778) == 1);
        assert(inventory.slot(find_item(inventory, 778))->condition == 0);
    }

    // Secondary channel captures pig and returns 779; marker uid is recorded.
    {
        InventorySystem inventory;
        assert(inventory.add(40, 1));
        const SourceSackTarget targets[] = {
            {SourceSackSpecies::pig, 0.0f, 0.0f, true, 216},
            {SourceSackSpecies::pig, 50.0f, 0.0f, true, 216},
            {SourceSackSpecies::chicken, 1.0f, 0.0f, true, 216},
        };
        const SourceSackCaptureResult out = source_capture_animal_with_sack(
            inventory, find_item(inventory, 40), SourceSackUseChannel::secondary,
            0.0f, 0.0f, targets, 3);
        assert(out.outcome == SourceSackCaptureOutcome::captured);
        assert(out.capture_item_id == 779 && out.capture_item_added);
        assert(out.marked_spawn_marker && out.spawn_marker_uid == 216);
        assert(inventory.count(40) == 0 && inventory.count(779) == 1);
    }

    // Wrong channel, out of range or unlinked visual refuses without consuming.
    {
        InventorySystem inventory;
        assert(inventory.add(40, 1));
        const auto slot = find_item(inventory, 40);
        const SourceSackTarget pig{SourceSackSpecies::pig, 10.0f, 0.0f, true, 0};
        assert(source_capture_animal_with_sack(
                   inventory, slot, SourceSackUseChannel::primary,
                   0.0f, 0.0f, &pig, 1).outcome == SourceSackCaptureOutcome::refused);
        assert(inventory.count(40) == 1);
        const SourceSackTarget far{SourceSackSpecies::chicken, 100.1f, 0.0f, true, 0};
        assert(source_capture_animal_with_sack(
                   inventory, slot, SourceSackUseChannel::primary,
                   0.0f, 0.0f, &far, 1).outcome == SourceSackCaptureOutcome::refused);
        const SourceSackTarget unlinked{SourceSackSpecies::chicken, 10.0f, 0.0f, false, 0};
        assert(source_capture_animal_with_sack(
                   inventory, slot, SourceSackUseChannel::primary,
                   0.0f, 0.0f, &unlinked, 1).outcome == SourceSackCaptureOutcome::refused);
        assert(inventory.count(40) == 1);
    }

    // Full bag: capture check runs before caller removes empty sack, so the
    // animal capture item is lost, then the sack is consumed.
    {
        InventorySystem inventory;
        assert(inventory.add(40, 1));
        fill_inventory(inventory);
        const SourceSackTarget chicken{SourceSackSpecies::chicken, 10.0f, 0.0f, true, 0};
        const SourceSackCaptureResult out = source_capture_animal_with_sack(
            inventory, find_item(inventory, 40), SourceSackUseChannel::primary,
            0.0f, 0.0f, &chicken, 1);
        assert(out.outcome == SourceSackCaptureOutcome::captured);
        assert(out.consumed_empty_sack && !out.capture_item_added);
        assert(inventory.count(40) == 0 && inventory.count(778) == 0);
        assert(inventory.occupied_slots() + 1 == inventory.capacity());
    }

    // Release 778 chicken: empty sack check runs before caller removes 778.
    {
        InventorySystem inventory;
        assert(inventory.add(778, 1, 0, 0));
        const auto out = source_release_captured_sack(
            inventory, find_item(inventory, 778));
        assert(out.outcome == SourceSackReleaseOutcome::released);
        assert(out.consumed_captured_sack && out.empty_sack_added);
        assert(out.animal.species == SourceSackSpecies::chicken);
        assert(out.animal.actor_object == 1221 &&
               out.animal.sprite_object == 1222);
        assert(out.animal.sack_visual_object == 608 &&
               out.animal.tied_visual_object == 609);
        assert(out.animal.sprite_var2 == 5 && out.animal.sprite_var7 == 0);
        assert(out.animal.attack_radius == 40 &&
               out.animal.line_of_sight == 100);
        assert(out.animal.actors_linked_by_uid &&
               out.animal.visuals_pinned_to_sprite &&
               out.animal.tied_visual_pinned_to_sack &&
               out.animal.visual_linked_to_sprite_uid);
        assert(std::string_view(out.animal.animation_prefix).empty());
        assert(inventory.count(778) == 0 && inventory.count(40) == 1);
        assert(inventory.slot(find_item(inventory, 40))->condition == 0);
    }

    // Release 779 pig fields and full-bag loss.
    {
        InventorySystem inventory;
        assert(inventory.add(779, 1, 0, 0));
        const auto out = source_release_captured_sack(
            inventory, find_item(inventory, 779));
        assert(out.outcome == SourceSackReleaseOutcome::released);
        assert(out.animal.species == SourceSackSpecies::pig);
        assert(std::string_view(out.animal.animation_prefix) == "pig_");
        assert(out.animal.sprite_var2 == 20 && out.animal.sprite_var7 == 20);
        assert(out.animal.attack_radius == 30);
        assert(out.empty_sack_added && inventory.count(40) == 1);
    }
    {
        InventorySystem inventory;
        assert(inventory.add(778, 1, 0, 0));
        fill_inventory(inventory);
        const auto out = source_release_captured_sack(
            inventory, find_item(inventory, 778));
        assert(out.outcome == SourceSackReleaseOutcome::released);
        assert(out.consumed_captured_sack && !out.empty_sack_added);
        assert(inventory.count(778) == 0 && inventory.count(40) == 0);
        assert(inventory.occupied_slots() + 1 == inventory.capacity());
    }

    // Wrong item is rejected without inventory changes.
    {
        InventorySystem inventory;
        assert(inventory.add(132, 1));
        const auto out = source_release_captured_sack(inventory, 0);
        assert(out.outcome == SourceSackReleaseOutcome::invalid_item);
        assert(!out.consumed_captured_sack && inventory.count(132) == 1);
    }

    return 0;
}
