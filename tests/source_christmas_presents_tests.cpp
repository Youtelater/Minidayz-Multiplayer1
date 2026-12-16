#include "minidayz/source_christmas_presents.hpp"
#include "minidayz/item_use_runtime.hpp"
#include "minidayz/player.hpp"

#include <cassert>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    // Header table comes from original shengdan_box branches randy 1..20.
    static_assert(sizeof(kSourceChristmasPresentsDrops) /
                  sizeof(kSourceChristmasPresentsDrops[0]) == 36);
    constexpr std::size_t expected_counts[21] = {
        0, 3, 1, 2, 3, 1, 2, 3, 1, 6, 1, 1, 1, 3, 1, 1, 1, 2, 1, 1, 1
    };
    for (std::uint8_t roll = 0; roll <= 20; ++roll) {
        const auto drops = source_christmas_presents_drops(roll);
        if (roll == 0) {
            assert(drops.count == 0 && drops.first == nullptr);
        } else {
            assert(drops.count == expected_counts[roll]);
        }
    }

    // Construct choose(1..20) mapping from a 32-bit source draw.
    assert(source_christmas_presents_roll(0u) == 1);
    assert(source_christmas_presents_roll(0x80000000u) == 11);
    assert(source_christmas_presents_roll(0xffffffffu) == 20);

    // Variable 1 is count for stackable items, condition for single items.
    {
        const auto drops = source_christmas_presents_drops(1);
        assert(drops.count == 3);
        const auto first = source_christmas_presents_item(drops.first[0]);
        assert(first.item_id == 49 && first.count == 1 &&
               first.condition == kUseSourceItemCondition);
        const auto second = source_christmas_presents_item(drops.first[1]);
        assert(second.item_id == 49 && second.count == 1);
    }
    {
        const auto map = source_christmas_presents_item(
            source_christmas_presents_drops(2).first[0]);
        assert(map.item_id == 113 && map.count == 1);
        const auto drops = source_christmas_presents_drops(3);
        assert(drops.count == 2);
        assert(drops.first[0].item == 60 && drops.first[1].item == 71);
    }
    {
        const auto drops = source_christmas_presents_drops(4);
        assert(drops.count == 3);
        const auto pepper = source_christmas_presents_item(drops.first[0]);
        assert(pepper.item_id == 48 && pepper.count == 1 && pepper.condition == 100);
        const auto zucchini = source_christmas_presents_item(drops.first[1]);
        assert(zucchini.item_id == 68 && zucchini.condition == 100);
        const auto tomato = source_christmas_presents_item(drops.first[2]);
        assert(tomato.item_id == 47 && tomato.condition == 100);
    }
    {
        const auto drops = source_christmas_presents_drops(9);
        assert(drops.count == 6);
        const auto ammo = source_christmas_presents_item(drops.first[0]);
        assert(ammo.item_id == 17 && ammo.count == 10 &&
               ammo.condition == kUseSourceItemCondition);
        const auto last_ammo = source_christmas_presents_item(drops.first[5]);
        assert(last_ammo.item_id == 11 && last_ammo.count == 10);
    }
    {
        const auto flare = source_christmas_presents_item(
            source_christmas_presents_drops(10).first[0]);
        assert(flare.item_id == 20 && flare.count == 5);
        const auto mre = source_christmas_presents_item(
            source_christmas_presents_drops(12).first[0]);
        assert(mre.item_id == 85 && mre.count == 1 && mre.condition == 100);
        const auto sticks = source_christmas_presents_item(
            source_christmas_presents_drops(14).first[0]);
        assert(sticks.item_id == 38 && sticks.count == 1);
        const auto bottle = source_christmas_presents_item(
            source_christmas_presents_drops(15).first[0]);
        assert(bottle.item_id == 54 && bottle.count == 1 && bottle.condition == 1);
        const auto grenade = source_christmas_presents_item(
            source_christmas_presents_drops(17).first[0]);
        assert(grenade.item_id == 105 && grenade.count == 2);
    }
    {
        // Roll 8 source quirk uses object 34; native keeps player position
        // with the same +5/+15 offsets.
        const auto drink = source_christmas_presents_item(
            source_christmas_presents_drops(8).first[0]);
        assert(drink.item_id == 63 && drink.count == 1);
        const auto row = source_christmas_presents_drops(8).first[0];
        assert(row.dx == 5 && row.dy == 15);
    }
    {
        // Roll 20 Spawn_drop(366) creates Awesome Hoodie at the player
        // position with the original source wear pool.
        const auto drops = source_christmas_presents_drops(20);
        assert(drops.count == 1);
        const auto row = drops.first[0];
        assert(row.item == 366 && row.dx == 0 && row.dy == 0 &&
               row.variable1 == kChristmasPresentsRandomCondition);
        const auto low = source_christmas_presents_item(row, 0u);
        assert(low.item_id == 366 && low.count == 1 && low.condition == 25);
        const auto mid = source_christmas_presents_item(row, 0x80000000u);
        assert(mid.condition == 50);
        const auto high = source_christmas_presents_item(row, 0xffffffffu);
        assert(high.condition == 100);
    }

    // Two-second using_item action, with the reusable item as pending id.
    ItemUseRuntime action;
    assert(action.begin_christmas_presents());
    assert(action.busy() && action.using_item_animation());
    assert(action.remaining() == ItemUseRuntime::kChristmasPresentsSeconds);
    assert(action.consume_elapsed() == 0.0f);
    ItemUseRuntime restored;
    assert(restored.restore(action.snapshot()));
    assert(restored.busy() &&
           restored.snapshot().pending_medical_item_id ==
               ItemUseRuntime::kChristmasPresentsItemId);
    PlayerSystem player(PlayerState{});
    std::uint16_t completed = 0;
    action.update(ItemUseRuntime::kChristmasPresentsSeconds, player, nullptr, nullptr,
        [](void* context, std::uint16_t id, bool secondary) noexcept {
            assert(!secondary);
            *static_cast<std::uint16_t*>(context) = id;
            return true;
        }, &completed);
    assert(completed == ItemUseRuntime::kChristmasPresentsItemId);
    assert(!action.busy());
    assert(action.begin_christmas_presents()); // reusable after completion.
    return 0;
}
