#include "minidayz/source_fishing_items.hpp"

#include <cassert>
#include <cstdint>

using namespace minidayz;
using namespace minidayz::items;

namespace {

void fill_inventory(InventorySystem& inventory) {
    for (std::uint16_t id = 151;; ++id) {
        if (!inventory.add(id, 1, 0, 100)) break;
    }
}

} // namespace

int main() {
    static_assert(kSourceFishingRodSpinning == 86);
    static_assert(kSourceFishingRodSimple == 87);
    static_assert(kSourceFishingFishObject == 835);
    static_assert(kSourceFishingPondLocationCode == 3);
    static_assert(kSourceFishingSpinningCost == 10);
    static_assert(kSourceFishingSimpleCost == 25);
    static_assert(kSourceFishingCooldownSeconds == 4.0f);
    static_assert(source_is_fishing_pond_location(3));
    static_assert(!source_is_fishing_pond_location(4));
    static_assert(source_fishing_use_cost(86) == 10);
    static_assert(source_fishing_use_cost(87) == 25);
    static_assert(source_fishing_use_cost(132) == 0);
    static_assert(source_fishing_chance_roll(0) == 1);
    static_assert(source_fishing_chance_roll(0x40000000u) == 2);
    static_assert(source_fishing_chance_roll(0xF0000000u) == 5);

    // Pond spawn uses two choose(1,2) draws in exact source order.
    {
        const auto a = source_spawn_pond_fish(1000.0f, 2000.0f, 77, 0u, 0u);
        assert(a.spawned && a.pond_var0 && !a.ocean_var1);
        assert(a.x == 669.0f && a.y == 1999.0f);
        assert(a.source_location_id == 77);

        const auto b = source_spawn_pond_fish(
            1000.0f, 2000.0f, 77, 0u, 0x80000000u);
        assert(b.x == 1285.0f && b.y == 1999.0f);

        const auto c = source_spawn_pond_fish(
            1000.0f, 2000.0f, 77, 0x80000000u, 0u);
        assert(c.x == 989.0f && c.y == 1655.0f);

        const auto d = source_spawn_pond_fish(
            1000.0f, 2000.0f, 77, 0x80000000u, 0x80000000u);
        assert(d.x == 989.0f && d.y == 2283.0f);
    }

    // Ocean ticks: every 20 s on Map while not in raid. Existing ocean fish
    // are cleared before the edge check; y draw is consumed only on spawn.
    {
        const auto none = source_fishing_ocean_tick(
            false, false, 999.0f, 5000.0f, 0u);
        assert(!none.group_executed && !none.clears_ocean_fish &&
               !none.spawned);
        const auto raid = source_fishing_ocean_tick(
            true, true, 999.0f, 5000.0f, 0u);
        assert(!raid.group_executed && !raid.spawned);

        const auto middle = source_fishing_ocean_tick(
            true, false, 1000.0f, 5000.0f, 0u);
        assert(middle.group_executed && middle.clears_ocean_fish &&
               !middle.spawned);

        const auto west_low = source_fishing_ocean_tick(
            true, false, 999.0f, 5000.0f, 0u);
        assert(west_low.spawned && west_low.ocean_var1);
        assert(west_low.x == 500.0f && west_low.y == 4900.0f);

        const auto west_mid = source_fishing_ocean_tick(
            true, false, 999.0f, 5000.0f, 0x80000000u);
        assert(west_mid.x == 500.0f && west_mid.y == 5000.0f);

        const auto west_high = source_fishing_ocean_tick(
            true, false, 999.0f, 5000.0f, 0xF0000000u);
        assert(west_high.x == 500.0f && west_high.y == 5100.0f);

        const auto east_edge = source_fishing_ocean_tick(
            true, false, 16500.0f, 5000.0f, 0u);
        assert(east_edge.group_executed && east_edge.clears_ocean_fish &&
               !east_edge.spawned);
        const auto east = source_fishing_ocean_tick(
            true, false, 16501.0f, 5000.0f, 0u);
        assert(east.spawned && east.x == 17283.0f && east.y == 4900.0f);
    }

    // Source guards: busy variable 45 first, then worn threshold, then fish
    // overlap. Refusals return "lol" and leave the item unchanged.
    {
        const SourceFishingTarget pond{true, true, false};
        const auto busy = source_fishing_begin(86, 100, true, pond);
        assert(busy.return_kind == SourceFishingReturnKind::lol);
        assert(busy.log.group == 544 && busy.log.code == 90 &&
               busy.log.color == SourceFishingLogColor::red);
        assert(!busy.pending_catch && !busy.caller_removes_item &&
               busy.next_condition == 100);

        const auto worn_spin = source_fishing_begin(86, 9, false, pond);
        assert(worn_spin.return_kind == SourceFishingReturnKind::lol);
        assert(worn_spin.log.group == 911 && worn_spin.log.code == 624);
        const auto worn_simple = source_fishing_begin(87, 24, false, pond);
        assert(worn_simple.return_kind == SourceFishingReturnKind::lol);
        assert(worn_simple.log.group == 911 &&
               worn_simple.log.code == 624);

        const auto no_fish = source_fishing_begin(
            86, 100, false, SourceFishingTarget{false, false, false});
        assert(no_fish.return_kind == SourceFishingReturnKind::lol);
        assert(no_fish.log.group == 544 && no_fish.log.code == 133);
        assert(!no_fish.pending_catch && no_fish.next_condition == 100);
    }

    // Successful starts: exact return token/expression, var21, destroy,
    // cooldown 4 and wait 0.4. Exact threshold returns "zero" and keeps the
    // item ID with condition 0 in the source caller.
    {
        const SourceFishingTarget pond{true, true, false};
        const auto exact = source_fishing_begin(86, 10, false, pond);
        assert(exact.action_started && exact.pending_catch);
        assert(exact.return_kind == SourceFishingReturnKind::zero_token);
        assert(exact.return_number == 0 && exact.next_condition == 0);
        assert(exact.caller_updates_condition &&
               !exact.caller_removes_item);
        assert(exact.player_var21_set && exact.destroys_fish);
        assert(exact.wait_seconds == 0.4f &&
               exact.cooldown_seconds == 4.0f);
        assert(exact.fish_kind == SourceFishingFishKind::pond);

        const auto spin = source_fishing_begin(86, 100, false, pond);
        assert(spin.return_kind == SourceFishingReturnKind::number);
        assert(spin.return_number == 90 && spin.next_condition == 90);
        assert(spin.caller_updates_condition &&
               !spin.caller_removes_item && spin.pending_catch);

        const auto simple_exact =
            source_fishing_begin(87, 25, false, pond);
        assert(simple_exact.return_kind ==
               SourceFishingReturnKind::zero_token);
        assert(simple_exact.next_condition == 0);
        const auto simple = source_fishing_begin(87, 100, false, pond);
        assert(simple.return_kind == SourceFishingReturnKind::number);
        assert(simple.next_condition == 75);

        // Pond flag 0 is evaluated before ocean flag 1.
        const auto both = source_fishing_begin(
            86, 100, false, SourceFishingTarget{true, true, true});
        assert(both.fish_kind == SourceFishingFishKind::pond);
        const auto ocean = source_fishing_begin(
            87, 100, false, SourceFishingTarget{true, false, true});
        assert(ocean.fish_kind == SourceFishingFishKind::ocean);
    }

    // Picked fish with neither source flag true executes no return action:
    // default 0 removes the selected item in the source caller.
    {
        const auto bare = source_fishing_begin(
            86, 100, false, SourceFishingTarget{true, false, false});
        assert(bare.return_kind == SourceFishingReturnKind::default_none);
        assert(bare.caller_removes_item && !bare.action_started &&
               !bare.pending_catch);
        assert(bare.log.kind == SourceFishingLogKind::none);
    }

    // Completion RNG order and fruit tables. The chance draw comes first;
    // species draw is consumed only if the roll is not 1.
    {
        InventorySystem inventory;
        const auto nothing = source_fishing_complete(
            86, SourceFishingFishKind::pond, inventory, 0u, 0xF0000000u);
        assert(nothing.resolved && nothing.nothing_caught &&
               !nothing.catch_attempted && nothing.caught_item == 0);
        assert(nothing.log.group == 544 && nothing.log.code == 141 &&
               nothing.log.color == SourceFishingLogColor::red);
        assert(inventory.count(93) == 0 && inventory.count(94) == 0);

        const auto spin_common = source_fishing_complete(
            86, SourceFishingFishKind::pond, inventory,
            0x40000000u, 0u);
        assert(spin_common.catch_attempted && !spin_common.nothing_caught);
        assert(spin_common.caught_item == 93 &&
               spin_common.added_to_inventory && spin_common.pickup_sound);
        assert(spin_common.log.code == 140 &&
               spin_common.log.color == SourceFishingLogColor::green);
        assert(inventory.count(93) == 1);

        const auto spin_rare = source_fishing_complete(
            86, SourceFishingFishKind::pond, inventory,
            0x40000000u, 0xF0000000u);
        assert(spin_rare.caught_item == 94 && inventory.count(94) == 1);

        const auto simple_a = source_fishing_complete(
            87, SourceFishingFishKind::pond, inventory,
            0x40000000u, 0u);
        assert(simple_a.caught_item == 93 && inventory.count(93) == 2);
        const auto simple_b = source_fishing_complete(
            87, SourceFishingFishKind::pond, inventory,
            0x40000000u, 0xE0000000u);
        assert(simple_b.caught_item == 94 && inventory.count(94) == 2);

        const auto ocean_common = source_fishing_complete(
            86, SourceFishingFishKind::ocean, inventory,
            0x40000000u, 0u);
        assert(ocean_common.caught_item == 91);
        const auto ocean_rare = source_fishing_complete(
            87, SourceFishingFishKind::ocean, inventory,
            0x40000000u, 0xF0000000u);
        assert(ocean_rare.caught_item == 92 &&
               inventory.count(92) == 1);
    }

    // A full bag loses the fish: Check_space_inventory fails, the source
    // ignores the result, still logs 140, and plays no pickup sound.
    {
        InventorySystem inventory;
        fill_inventory(inventory);
        const auto full = source_fishing_complete(
            86, SourceFishingFishKind::pond, inventory,
            0x40000000u, 0u);
        assert(full.resolved && full.catch_attempted &&
               !full.nothing_caught);
        assert(full.caught_item == 93);
        assert(!full.added_to_inventory && !full.pickup_sound);
        assert(full.log.code == 140);
        assert(inventory.count(93) == 0);
    }

    // Timeline keeps var21 true for the 0.4 s wait, clears it at completion,
    // and keeps the separate 4 s cooldown active afterwards.
    {
        SourceFishingTimeline timeline;
        InventorySystem inventory;
        const auto start = timeline.begin(
            86, 100, false, SourceFishingTarget{true, true, false});
        assert(start.pending_catch);
        assert(timeline.waiting() && timeline.player_var21() &&
               timeline.cooldown_active());
        assert(timeline.wait_remaining() == 0.4f);
        assert(timeline.cooldown_remaining() == 4.0f);
        const auto early = timeline.resolve(inventory, 0u, 0u);
        assert(!early.resolved);

        timeline.advance(0.2f);
        assert(timeline.waiting() && timeline.player_var21());
        assert(timeline.wait_remaining() == 0.2f);
        assert(timeline.cooldown_remaining() == 3.8f);
        timeline.advance(0.2f);
        assert(!timeline.waiting() && timeline.ready_to_resolve());
        assert(!timeline.player_var21() && timeline.cooldown_active());
        assert(timeline.cooldown_remaining() == 3.6f);

        const auto caught =
            timeline.resolve(inventory, 0x40000000u, 0u);
        assert(caught.resolved && caught.caught_item == 93);
        assert(inventory.count(93) == 1);
        assert(!timeline.ready_to_resolve());
        assert(timeline.cooldown_active());
        timeline.advance(4.0f);
        assert(!timeline.cooldown_active());
        assert(!timeline.resolve(inventory, 0u, 0u).resolved);
    }

    return 0;
}
