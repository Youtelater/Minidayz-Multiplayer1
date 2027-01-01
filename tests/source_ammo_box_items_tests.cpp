#include "minidayz/source_ammo_box_items.hpp"
#include "minidayz/unity_302_ammo_boxes.hpp"

#include <cassert>
#include <cstdint>

using namespace minidayz;
using namespace minidayz::items;

namespace {

std::uint16_t encode_rounds(std::uint16_t rounds) {
    const auto whole = static_cast<std::uint8_t>((rounds + 99u) / 100u);
    const auto fraction = static_cast<std::uint8_t>(whole * 100u - rounds);
    return static_cast<std::uint16_t>((whole << 8u) | fraction);
}

void fill_with_other_items(InventorySystem& inventory, std::size_t keep_slot) {
    std::uint16_t id = 151;
    for (std::size_t i = 0; i < inventory.capacity(); ++i) {
        if (i == keep_slot) continue;
        while (!inventory.add(id, 1, 0, 100)) {
            ++id;
            assert(id < 700);
        }
        ++id;
    }
}

} // namespace

int main() {
    static_assert(kSourceEmptyAmmoBoxItemId == 761);
    static_assert(kSourceFirstLoadedAmmoBoxItemId == 762);
    static_assert(kSourceLastLoadedAmmoBoxItemId == 776);
    static_assert(sizeof(kSourceAmmoBoxRows) / sizeof(kSourceAmmoBoxRows[0]) == 15);
    static_assert(source_ammo_box_ammo_item(762) == 11);
    static_assert(source_ammo_box_max_stack(762) == 50);
    static_assert(source_ammo_box_ammo_item(776) == 106);
    static_assert(source_ammo_box_max_stack(776) == 10);
    static_assert(source_ammo_box_ammo_item(761) == 0);

    for (const auto& row : kSourceAmmoBoxRows) {
        assert(is_ammo_box(row.box_id));
        assert(source_max_stack(row.ammo_id) == row.ammo_max);
        const auto whole = static_cast<std::uint8_t>((row.ammo_max + 99u) / 100u);
        const auto fraction = static_cast<std::uint8_t>(
            whole * 100u - row.ammo_max);
        InventorySlot slot{row.box_id, 1, whole, fraction};
        assert(ammo_box_rounds(slot) == row.ammo_max);
    }
    assert(is_ammo_box(kSourceEmptyAmmoBoxItemId));

    {
        const auto plan = source_ammo_box_use_plan(762, 50);
        assert(plan.kind == SourceAmmoBoxUseKind::unpack_all);
        assert(plan.ammo_id == 11 && plan.ammo_max == 50);
        assert(plan.added_empty_box_id == 761);
        assert(plan.added_empty_box_condition == 0);
        assert(plan.added_ammo_count == 50);
        assert(plan.removes_box && plan.returned_value == 0);
        assert(plan.plays_eject_sound);
    }
    {
        const auto plan = source_ammo_box_use_plan(762, 51);
        assert(plan.kind == SourceAmmoBoxUseKind::unpack_one_stack);
        assert(plan.added_empty_box_id == 0);
        assert(plan.added_ammo_count == 50);
        assert(!plan.removes_box && plan.returned_value == 1);
        assert(plan.plays_eject_sound);
    }
    {
        const auto plan = source_ammo_box_use_plan(763, 120);
        assert(plan.kind == SourceAmmoBoxUseKind::unpack_one_stack);
        assert(plan.ammo_id == 12 && plan.ammo_max == 60);
        assert(plan.added_ammo_count == 60 && plan.returned_value == 60);
    }
    {
        const auto plan = source_ammo_box_use_plan(776, 9);
        assert(plan.kind == SourceAmmoBoxUseKind::unpack_all);
        assert(plan.ammo_id == 106 && plan.added_ammo_count == 9);
        assert(plan.removes_box);
    }
    {
        const auto plan = source_ammo_box_use_plan(761, 10);
        assert(plan.kind == SourceAmmoBoxUseKind::invalid_box);
        assert(!plan.plays_eject_sound && !plan.removes_box);
    }

    // Unpack all: add empty box first, then loose ammo, then remove box.
    {
        InventorySystem inventory;
        const auto encoded = encode_rounds(50);
        assert(inventory.add_to_slot(0, 762, 1, 0,
            static_cast<std::uint8_t>(encoded >> 8u),
            static_cast<std::uint8_t>(encoded & 0xffu)));
        assert(apply_source_ammo_box_use(inventory, 0));
        assert(inventory.count(762) == 0);
        assert(inventory.count(761) == 1);
        assert(inventory.count(11) == 50);
    }
    // Partial unload: box remains with param1 - ammo_max.
    {
        InventorySystem inventory;
        const auto encoded = encode_rounds(120);
        assert(inventory.add_to_slot(0, 762, 1, 0,
            static_cast<std::uint8_t>(encoded >> 8u),
            static_cast<std::uint8_t>(encoded & 0xffu)));
        assert(apply_source_ammo_box_use(inventory, 0));
        assert(inventory.count(11) == 50);
        assert(inventory.count(762) == 1);
        assert(ammo_box_rounds(*inventory.slot(0)) == 70);
        assert(inventory.count(761) == 0);
    }
    // Source ignores a full-bag add failure. Partial unload still reduces box.
    {
        InventorySystem inventory;
        const auto encoded = encode_rounds(120);
        assert(inventory.add_to_slot(0, 762, 1, 0,
            static_cast<std::uint8_t>(encoded >> 8u),
            static_cast<std::uint8_t>(encoded & 0xffu)));
        fill_with_other_items(inventory, 0);
        assert(inventory.occupied_slots() == inventory.capacity());
        assert(apply_source_ammo_box_use(inventory, 0));
        assert(inventory.count(11) == 0);
        assert(ammo_box_rounds(*inventory.slot(0)) == 70);
    }
    // Source ignores a full-bag add failure and removes the box on return <= 0.
    {
        InventorySystem inventory;
        const auto encoded = encode_rounds(50);
        assert(inventory.add_to_slot(0, 762, 1, 0,
            static_cast<std::uint8_t>(encoded >> 8u),
            static_cast<std::uint8_t>(encoded & 0xffu)));
        fill_with_other_items(inventory, 0);
        assert(apply_source_ammo_box_use(inventory, 0));
        assert(inventory.count(762) == 0);
        assert(inventory.count(761) == 0);
        assert(inventory.count(11) == 0);
    }
    // Item 761 has no source item_activate branch and is not consumed here.
    {
        InventorySystem inventory;
        assert(inventory.add_to_slot(0, 761, 1, 0, 0, 0));
        assert(!apply_source_ammo_box_use(inventory, 0));
        assert(inventory.count(761) == 1);
    }
    // Unity 3.0.2 ammo boxes 1433/1434 (ammo 854/855, max stack 50).
    {
        static_assert(kUnity302AmmoBoxRows[0].box_id == 1433 &&
                      kUnity302AmmoBoxRows[0].ammo_id == 854 &&
                      kUnity302AmmoBoxRows[0].ammo_max == 50);
        static_assert(kUnity302AmmoBoxRows[1].box_id == 1434 &&
                      kUnity302AmmoBoxRows[1].ammo_id == 855 &&
                      kUnity302AmmoBoxRows[1].ammo_max == 50);
        assert(unity_302_is_ammo_box(1433) && unity_302_is_ammo_box(1434));
        assert(!unity_302_is_ammo_box(761) && !unity_302_is_ammo_box(1435));
        const auto plan = unity_302_ammo_box_use_plan(1433, 50);
        assert(plan.kind == SourceAmmoBoxUseKind::unpack_all &&
               plan.ammo_id == 854 && plan.added_ammo_count == 50 &&
               plan.added_empty_box_id == 761 && plan.removes_box &&
               plan.plays_eject_sound);
        const auto part = unity_302_ammo_box_use_plan(1434, 120);
        assert(part.kind == SourceAmmoBoxUseKind::unpack_one_stack &&
               part.ammo_id == 855 && part.returned_value == 70 &&
               !part.removes_box);
        InventorySystem inventory;
        const auto encoded = encode_rounds(100);
        assert(inventory.add_to_slot(0, 1433, 1, 0,
            static_cast<std::uint8_t>(encoded >> 8u),
            static_cast<std::uint8_t>(encoded & 0xffu)));
        assert(apply_unity_302_ammo_box_use(inventory, 0));
        assert(inventory.count(854) == 50 && inventory.count(1433) == 1 &&
               ammo_box_rounds(*inventory.slot(0)) == 50);
        assert(apply_unity_302_ammo_box_use(inventory, 0));
        assert(inventory.count(854) == 100 && inventory.count(761) == 1 &&
               inventory.count(1433) == 0);
    }
    return 0;
}
