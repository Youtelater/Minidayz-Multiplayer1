#include "minidayz/source_protective_case.hpp"
#include "minidayz/item_use_runtime.hpp"
#include "minidayz/player.hpp"

#include <cassert>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    // Header table comes from original Questbox_crack branches randy 1..19.
    static_assert(sizeof(kSourceProtectiveCaseDrops) /
                  sizeof(kSourceProtectiveCaseDrops[0]) == 35);
    constexpr std::size_t expected_counts[21] = {
        0, 3, 1, 2, 3, 1, 2, 3, 1, 6, 1, 1, 1, 3, 1, 1, 1, 2, 1, 1, 0
    };
    for (std::uint8_t roll = 0; roll <= 20; ++roll) {
        const auto drops = source_protective_case_drops(roll);
        if (roll == 0) {
            assert(drops.count == 0 && drops.first == nullptr);
        } else {
            assert(drops.count == expected_counts[roll]);
        }
    }
    // No source branch for randy 20: it spawns nothing.
    assert(source_protective_case_drops(20).count == 0);
    assert(source_protective_case_drops(20).first == nullptr);

    // Construct choose(1..20) mapping from a 32-bit source draw.
    assert(source_protective_case_roll(0u) == 1);
    assert(source_protective_case_roll(0x80000000u) == 11);
    assert(source_protective_case_roll(0xffffffffu) == 20);

    // Variable 1 is count for stackable items, condition for single items.
    {
        const auto drops = source_protective_case_drops(1);
        const auto first = source_protective_case_item(drops.first[0]);
        assert(first.item_id == 49 && first.count == 1 &&
               first.condition == kUseSourceItemCondition);
    }
    {
        const auto drops = source_protective_case_drops(4);
        assert(drops.count == 3);
        const auto pepper = source_protective_case_item(drops.first[0]);
        assert(pepper.item_id == 48 && pepper.count == 1 && pepper.condition == 100);
        const auto zucchini = source_protective_case_item(drops.first[1]);
        assert(zucchini.item_id == 68 && zucchini.condition == 100);
        const auto tomato = source_protective_case_item(drops.first[2]);
        assert(tomato.item_id == 47 && tomato.condition == 100);
    }
    {
        const auto drops = source_protective_case_drops(9);
        assert(drops.count == 6);
        const auto ammo = source_protective_case_item(drops.first[0]);
        assert(ammo.item_id == 17 && ammo.count == 10 &&
               ammo.condition == kUseSourceItemCondition);
        const auto last_ammo = source_protective_case_item(drops.first[5]);
        assert(last_ammo.item_id == 11 && last_ammo.count == 10);
    }
    {
        const auto flare = source_protective_case_item(
            source_protective_case_drops(10).first[0]);
        assert(flare.item_id == 20 && flare.count == 5);
        const auto mre = source_protective_case_item(
            source_protective_case_drops(12).first[0]);
        assert(mre.item_id == 85 && mre.count == 1 && mre.condition == 100);
        const auto sticks = source_protective_case_item(
            source_protective_case_drops(14).first[0]);
        assert(sticks.item_id == 38 && sticks.count == 1);
        const auto bottle = source_protective_case_item(
            source_protective_case_drops(15).first[0]);
        assert(bottle.item_id == 54 && bottle.count == 1 && bottle.condition == 1);
        const auto grenade = source_protective_case_item(
            source_protective_case_drops(17).first[0]);
        assert(grenade.item_id == 105 && grenade.count == 2);
    }
    {
        // Roll 8 source quirk uses object 34; native keeps player position
        // with the same +5/+15 offsets.
        const auto drink = source_protective_case_item(
            source_protective_case_drops(8).first[0]);
        assert(drink.item_id == 63 && drink.count == 1);
    }

    // One-second using_item action, with the consumed case as pending id.
    ItemUseRuntime action;
    assert(action.begin_protective_case());
    assert(action.busy() && action.using_item_animation());
    assert(action.remaining() == ItemUseRuntime::kProtectiveCaseSeconds);
    assert(action.consume_elapsed() == 0.0f);
    ItemUseRuntime restored;
    assert(restored.restore(action.snapshot()));
    assert(restored.busy() &&
           restored.snapshot().pending_medical_item_id ==
               ItemUseRuntime::kProtectiveCaseItemId);
    PlayerSystem player(PlayerState{});
    std::uint16_t completed = 0;
    action.update(ItemUseRuntime::kProtectiveCaseSeconds, player, nullptr, nullptr,
        [](void* context, std::uint16_t id, bool secondary) noexcept {
            assert(!secondary);
            *static_cast<std::uint16_t*>(context) = id;
            return true;
        }, &completed);
    assert(completed == ItemUseRuntime::kProtectiveCaseItemId);
    assert(!action.busy());
    return 0;
}
