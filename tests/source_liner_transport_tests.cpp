// Regression for the root reinforced CBRN suit liner (var20).
//
// Root events 232516318587852 / 756145068997474 / 137428321251603 copy
// item415 var6 into the new suit's liner. The liner must travel with the
// suit, never with its armor condition, and must gate protection at 50.
#include "minidayz/equipment.hpp"
#include "minidayz/inventory.hpp"
#include "minidayz/source_chemical_protection.hpp"
#include <cassert>
#include <cstdint>

using namespace minidayz::items;

namespace {

constexpr std::uint16_t kKevlarCbrn = 410;   // M Kevlar CBRN Suit
constexpr std::uint16_t kCbrnSuit = 415;     // CBRN Suit (liner source)

void test_item_transport() {
    InventorySystem bag;
    assert(bag.add(kKevlarCbrn, 1, 0, 75, 0, {}, ChemicalLiner{5000}));
    const auto* slot = bag.slot(0);
    assert(slot && slot->liner.hundredths == 5000);
    assert(slot->condition == 75);

    GroundItem ground;
    assert(bag.drop(0, 0, ground));
    assert(ground.item_id == kKevlarCbrn && ground.liner.hundredths == 5000);
    assert(ground.condition == 75);

    assert(bag.pickup(ground));
    assert(bag.slot(0) && bag.slot(0)->liner.hundredths == 5000);
    assert(bag.slot(0)->condition == 75);
}

void test_equip_and_unequip() {
    InventorySystem bag;
    bag.set_capacity(15);
    EquipmentSystem gear;
    assert(bag.add(kKevlarCbrn, 1, 0, 60, 0, {}, ChemicalLiner{5000}));
    assert(gear.equip_from_inventory(bag, 0, EquipmentSlot::vest));
    assert(gear.equipped(EquipmentSlot::vest) == kKevlarCbrn);
    assert(gear.source_vest_liner_hundredths() == 5000);

    // Protection uses the liner, not the armor condition.
    const auto ready = source_chemical_protection(
        gear.equipped(EquipmentSlot::vest), 6000,
        gear.source_vest_liner_hundredths(), true);
    assert(ready.radiation && ready.isolation);

    // The liner must survive the trip back to the bag.
    assert(gear.unequip_to_inventory(bag, EquipmentSlot::vest, 1));
    assert(gear.equipped(EquipmentSlot::vest) == 0);
    assert(gear.source_vest_liner_hundredths() == -1);
    assert(bag.slot(1) && bag.slot(1)->item_id == kKevlarCbrn);
    assert(bag.slot(1)->liner.hundredths == 5000);
}

void test_liner_threshold() {
    InventorySystem bag;
    bag.set_capacity(15);
    EquipmentSystem gear;
    assert(bag.add(kKevlarCbrn, 1, 0, 100, 0, {}, ChemicalLiner{4999}));
    assert(gear.equip_from_inventory(bag, 0, EquipmentSlot::vest));
    const auto under = source_chemical_protection(
        gear.equipped(EquipmentSlot::vest), 10000,
        gear.source_vest_liner_hundredths(), true);
    assert(!under.isolation && !under.radiation);

    // 100% armor does not stand in for the liner.
    assert(!source_chemical_protection(kKevlarCbrn, 10000, -1, true).isolation);
    // An initialized suit takes no second copy (source guard var5 == -1).
    assert(!gear.set_source_vest_liner_hundredths(5000));

    InventorySystem exact_bag;
    exact_bag.set_capacity(15);
    EquipmentSystem exact_gear;
    assert(exact_bag.add(kKevlarCbrn, 1, 0, 100, 0, {},
        ChemicalLiner{5000}));
    assert(exact_gear.equip_from_inventory(exact_bag, 0, EquipmentSlot::vest));
    const auto exact = source_chemical_protection(
        exact_gear.equipped(EquipmentSlot::vest), 10000,
        exact_gear.source_vest_liner_hundredths(), true);
    assert(exact.isolation && exact.radiation);
}

void test_unknown_and_ordinary() {
    InventorySystem bag;
    bag.set_capacity(15);
    EquipmentSystem gear;

    // A suit stored without a liner stays unknown until the source copy
    // fills it. 100% armor must never stand in for a missing liner.
    assert(bag.add(kKevlarCbrn, 1));
    assert(gear.equip_from_inventory(bag, 0, EquipmentSlot::vest));
    assert(gear.source_vest_liner_hundredths() == -1);
    assert(!source_chemical_protection(kKevlarCbrn, 10000, -1, true).isolation);
    assert(gear.set_source_vest_liner_hundredths(5000));
    assert(gear.source_vest_liner_hundredths() == 5000);
    // Source guard var5 == -1: a filled suit takes no second copy.
    assert(!gear.set_source_vest_liner_hundredths(6000));
    assert(gear.source_vest_liner_hundredths() == 5000);
    assert(!gear.set_source_vest_liner_hundredths(10001));
    assert(!gear.set_source_vest_liner_hundredths(-1));

    // Ordinary CBRN 415 uses armor var6 and has no separate liner.
    assert(bag.add(kCbrnSuit, 1, 0, 100));
    assert(gear.equip_from_inventory(bag, 0, EquipmentSlot::vest));
    assert(gear.source_vest_liner_hundredths() == -1);
    assert(!gear.set_source_vest_liner_hundredths(5000));
    assert(source_chemical_protection(kCbrnSuit, 5000, -1, true).radiation);
}

void test_save_roundtrip() {
    EquipmentSnapshot saved{};
    const auto vest = static_cast<std::size_t>(EquipmentSlot::vest);
    saved.item_ids[vest] = kKevlarCbrn;
    saved.conditions[vest] = 80;
    EquipmentFractionSnapshot fractions{};
    EquipmentLinerSnapshot liner{};
    liner.vest_hundredths = 5000;

    EquipmentSystem gear;
    assert(gear.restore_with_liner(saved, fractions, liner));
    assert(gear.source_vest_liner_hundredths() == 5000);

    liner.vest_hundredths = 10001;
    assert(!gear.restore_with_liner(saved, fractions, liner));

    liner.vest_hundredths = -2;
    assert(!gear.restore_with_liner(saved, fractions, liner));

    // A liner on an ordinary suit is invalid source data.
    saved.item_ids[vest] = kCbrnSuit;
    liner.vest_hundredths = 5000;
    assert(!gear.restore_with_liner(saved, fractions, liner));
    liner.vest_hundredths = -1;
    assert(gear.restore_with_liner(saved, fractions, liner));
}

} // namespace

int main() {
    test_item_transport();
    test_equip_and_unequip();
    test_liner_threshold();
    test_unknown_and_ordinary();
    test_save_roundtrip();
    return 0;
}
