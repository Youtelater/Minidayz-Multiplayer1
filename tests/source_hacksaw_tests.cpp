#include "minidayz/source_hacksaw.hpp"
#include "minidayz/item_use_runtime.hpp"
#include "minidayz/player.hpp"
#include "minidayz/source_reload.hpp"

#include <cassert>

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

bool equip_weapon(InventorySystem& inventory, EquipmentSystem& equipment,
                  std::uint16_t id, std::uint8_t condition,
                  std::uint8_t fraction, WeaponItemState state) {
    if (!inventory.add(id, 1, 0, condition, fraction, state)) return false;
    const auto slot = find_item(inventory, id);
    if (slot >= inventory.capacity()) return false;
    return equipment.equip_from_inventory(inventory, slot, EquipmentSlot::weapon);
}

} // namespace

int main() {
    // Source item 82 branch 829450273651425 uses the four primary firearms.
    static_assert(sizeof(kSourceHacksawRules) / sizeof(kSourceHacksawRules[0]) == 4);
    const auto* mosin = source_hacksaw_rule(156);
    assert(mosin && mosin->result == 172 && mosin->detach_count == 1 &&
           mosin->detach[0] == 19);
    const auto* izh = source_hacksaw_rule(154);
    assert(izh && izh->result == 171 && izh->detach_count == 1 &&
           izh->detach[0] == 19);
    const auto* repeater = source_hacksaw_rule(167);
    assert(repeater && repeater->result == 180 && repeater->detach_count == 1 &&
           repeater->detach[0] == 19);
    const auto* blaze = source_hacksaw_rule(231);
    assert(blaze && blaze->result == 235 && blaze->detach_count == 3 &&
           blaze->detach[0] == 20 && blaze->detach[1] == 17 &&
           blaze->detach[2] == 19);
    assert(source_hacksaw_rule(158) == nullptr);
    assert(source_hacksaw_rule(82) == nullptr);
    assert(kHacksawItemId == 82 && kHacksawSeconds == 2.0f &&
           kHacksawDropDy == 15.0f);

    // The four sawed firearms keep the verified reload rule for their ammo.
    assert(source_reload_rule(156, 13)->capacity ==
           source_reload_rule(172, 13)->capacity);
    assert(source_reload_rule(154, 17)->capacity ==
           source_reload_rule(171, 17)->capacity);
    assert(source_reload_rule(167, 16)->capacity ==
           source_reload_rule(180, 16)->capacity);
    assert(source_reload_rule(231, 138)->capacity ==
           source_reload_rule(235, 138)->capacity);

    // Mosin-Nagant: condition, fractional wear and loaded rounds are copied
    // to the ground Mosin Obrez. Only the belt is detached; the scope is lost.
    {
        InventorySystem inventory;
        EquipmentSystem equipment;
        GroundLootSystem ground;
        assert(inventory.add(82, 1, 0, 100));
        WeaponItemState state{};
        state.loaded = {13, 3};
        state.scope = 2; // Mosin scope value 2 is item 77.
        state.belt = 1;
        assert(equip_weapon(inventory, equipment, 156, 73, 25, state));
        assert(equipment.equipped(EquipmentSlot::weapon) == 156);
        assert(equipment.weapon_state(false).loaded.count == 3);
        assert(source_hacksaw_cut_weapon(inventory, equipment, ground, 100.0f, 200.0f));
        assert(equipment.equipped(EquipmentSlot::weapon) == 0);
        assert(equipment.weapon_state(false).empty());
        assert(equipment.loaded_ammo(false).count == 0);
        assert(inventory.count(82) == 1); // Hacksaw is not consumed.
        assert(inventory.count(83) == 1); // Detach_belt returned item 83.
        assert(inventory.count(77) == 0); // Scope was not detached.
        assert(ground.count() == 1);
        const auto* entry = ground.entry(0);
        assert(entry && entry->item.item_id == 172 && entry->item.count == 1);
        assert(entry->item.condition == 73 && entry->item.fractional_loss == 25);
        assert(entry->item.weapon.loaded.ammo == 13 &&
               entry->item.weapon.loaded.count == 3);
        assert(entry->item.weapon.scope == 0 && entry->item.weapon.belt == 0);
        assert(entry->x == 100.0f && entry->y == 215.0f);
    }

    // IZh-43 and M92 Repeater create their shortened items on the ground.
    {
        InventorySystem inventory;
        EquipmentSystem equipment;
        GroundLootSystem ground;
        assert(inventory.add(82, 1, 0, 100));
        WeaponItemState state{};
        state.loaded = {17, 2};
        assert(equip_weapon(inventory, equipment, 154, 90, 0, state));
        assert(source_hacksaw_cut_weapon(inventory, equipment, ground, 10.0f, 20.0f));
        assert(ground.entry(0)->item.item_id == 171);
        assert(ground.entry(0)->item.condition == 90);
        assert(ground.entry(0)->item.weapon.loaded.count == 2);
    }
    {
        InventorySystem inventory;
        EquipmentSystem equipment;
        GroundLootSystem ground;
        assert(inventory.add(82, 1, 0, 100));
        WeaponItemState state{};
        state.loaded = {16, 7};
        state.belt = 1;
        assert(equip_weapon(inventory, equipment, 167, 85, 50, state));
        assert(source_hacksaw_cut_weapon(inventory, equipment, ground, 10.0f, 20.0f));
        assert(ground.entry(0)->item.item_id == 180);
        assert(ground.entry(0)->item.condition == 85 &&
               ground.entry(0)->item.fractional_loss == 50);
        assert(ground.entry(0)->item.weapon.loaded.ammo == 16 &&
               ground.entry(0)->item.weapon.loaded.count == 7);
        assert(inventory.count(83) == 1);
    }

    // Blaze calls Detach_grip, Detach_scope and Detach_belt in source order.
    {
        InventorySystem inventory;
        EquipmentSystem equipment;
        GroundLootSystem ground;
        assert(inventory.add(82, 1, 0, 100));
        WeaponItemState state{};
        state.loaded = {138, 2};
        state.scope = 2; // Blaze scope value 2 is item 77.
        state.grip = 6;
        state.belt = 1;
        assert(equip_weapon(inventory, equipment, 231, 61, 12, state));
        assert(source_hacksaw_cut_weapon(inventory, equipment, ground, 55.0f, 66.0f));
        assert(ground.entry(0)->item.item_id == 235);
        assert(ground.entry(0)->item.condition == 61 &&
               ground.entry(0)->item.fractional_loss == 12);
        assert(ground.entry(0)->item.weapon.loaded.ammo == 138 &&
               ground.entry(0)->item.weapon.loaded.count == 2);
        assert(ground.entry(0)->item.weapon.scope == 0 &&
               ground.entry(0)->item.weapon.grip == 0 &&
               ground.entry(0)->item.weapon.belt == 0);
        assert(inventory.count(124) == 1); // grip value 6
        assert(inventory.count(77) == 1);  // scope value 2
        assert(inventory.count(83) == 1);  // belt value 1
        assert(ground.entry(0)->x == 55.0f && ground.entry(0)->y == 81.0f);
    }

    // Unsupported or missing firearms refuse without changing any state.
    {
        InventorySystem inventory;
        EquipmentSystem equipment;
        GroundLootSystem ground;
        assert(inventory.add(82, 1, 0, 100));
        assert(!source_hacksaw_cut_weapon(inventory, equipment, ground, 1.0f, 2.0f));
        WeaponItemState state{};
        assert(equip_weapon(inventory, equipment, 158, 80, 0, state));
        assert(!source_hacksaw_cut_weapon(inventory, equipment, ground, 1.0f, 2.0f));
        assert(equipment.equipped(EquipmentSlot::weapon) == 158);
        assert(ground.count() == 0);
        assert(inventory.count(82) == 1);
    }

    // The native bounded ground list refuses before destroying the firearm.
    {
        InventorySystem inventory;
        EquipmentSystem equipment;
        GroundLootSystem ground;
        assert(inventory.add(82, 1, 0, 100));
        WeaponItemState state{};
        state.loaded = {17, 2};
        assert(equip_weapon(inventory, equipment, 154, 90, 0, state));
        const GroundItem filler(49, 1, kUseSourceItemCondition);
        for (std::size_t i = 0; i < kMaximumGroundLootItems; ++i)
            assert(ground.add(filler, 0.0f, 0.0f));
        assert(!source_hacksaw_cut_weapon(inventory, equipment, ground, 1.0f, 2.0f));
        assert(equipment.equipped(EquipmentSlot::weapon) == 154);
        assert(inventory.count(82) == 1);
        assert(ground.count() == kMaximumGroundLootItems);
    }

    // Two-second player action with using_item animation and save restore.
    {
        ItemUseRuntime action;
        assert(action.begin_hacksaw());
        assert(action.busy() && action.using_item_animation());
        assert(action.remaining() == ItemUseRuntime::kHacksawSeconds);
        assert(action.consume_elapsed() == 0.0f);
        ItemUseRuntime restored;
        assert(restored.restore(action.snapshot()));
        assert(restored.busy() && restored.using_item_animation());
        assert(restored.snapshot().pending_medical_item_id ==
               ItemUseRuntime::kHacksawItemId);
        auto invalid = action.snapshot();
        invalid.seconds_remaining = 2.001f;
        assert(!restored.restore(invalid));
        PlayerSystem player(PlayerState{});
        action.update(1.0f, player);
        assert(action.busy() && action.remaining() == 1.0f);
        assert(action.consume_elapsed() == 1.0f);
        action.update(1.0f, player);
        assert(!action.busy());
        assert(!action.using_item_animation());
    }
    return 0;
}
