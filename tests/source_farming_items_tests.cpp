#include "minidayz/source_farming_items.hpp"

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

} // namespace

int main() {
    static_assert(kSourceFertilizerItemId == 123);
    static_assert(kSourceFarmPlotObject == 1061);
    static_assert(kSourceBerryBushObject == 296);
    static_assert(kSourceFertilizerConditionStep == 25);
    static_assert(kSourceFertilizerFarmGrowth == 500);
    static_assert(kSourceFarmGrowthTick == 20);
    static_assert(kSourceFarmFieldGrowthTick == 1);
    static_assert(kSourceFarmFrameDivisor == 240);
    static_assert(kSourceFarmWitherProgress == 540);
    static_assert(kSourceFarmMatureProgress == 1440);
    static_assert(kSourceFarmFrameMature == 6);
    static_assert(kSourceFarmFrameDead == 7);
    static_assert(kSourceFertilizerCooldownSeconds == 2.0f);
    static_assert(kSourceFertilizerWaitSeconds == 2.0f);
    static_assert(kSourceBerryFrameEmpty == 0);
    static_assert(kSourceBerryFrameRipe == 1);

    // Exact source 189:272 return expression: only zero stays numeric zero.
    static_assert(source_fertilizer_return_condition(100) == 75);
    static_assert(source_fertilizer_return_condition(75) == 50);
    static_assert(source_fertilizer_return_condition(50) == 25);
    static_assert(source_fertilizer_return_condition(25) == 0);
    static_assert(source_fertilizer_return_condition(10) == -15);

    // Berry color, spawn category and harvest table.
    static_assert(source_berry_rule(SourceBerryColor::red).yield_item == 27);
    static_assert(source_berry_rule(SourceBerryColor::yellow).yield_item == 73);
    static_assert(source_berry_rule(SourceBerryColor::blue).yield_item == 74);
    static_assert(source_berry_rule(SourceBerryColor::black).yield_item == 114);
    SourceBerryColor color{};
    assert(source_berry_color_for_category(1, color) &&
           color == SourceBerryColor::red);
    assert(source_berry_color_for_category(3, color) &&
           color == SourceBerryColor::blue);
    assert(source_berry_color_for_category(4, color) &&
           color == SourceBerryColor::yellow);
    assert(source_berry_color_for_category(5, color) &&
           color == SourceBerryColor::black);
    assert(!source_berry_color_for_category(2, color));

    // Fertilizer farm: four uses at 25 decrement. Threshold 1440 matures and
    // stops Timer "grow"; frame 6 and var1 true.
    {
        InventorySystem inventory;
        assert(inventory.add(123, 1, 0, 100));
        const auto slot = find_item(inventory, 123);
        assert(slot < inventory.capacity());
        SourceFarmPlot plot{};
        plot.growth = 1000;
        SourceFertilizerEffects effects{};
        assert(source_apply_fertilizer_farm(inventory, slot, plot, effects));
        assert(plot.growth == 1500);
        assert(plot.frame == 6 && plot.mature && !plot.dead);
        assert(!plot.grow_timer_running);
        assert(!plot.fade_started);
        assert(effects.applied && effects.returned_condition == 75);
        assert(effects.condition_updated && !effects.consumed);
        assert(effects.farm_grown && effects.farm_matured);
        assert(effects.farm_frame_set && effects.farm_grow_timer_stopped);
        assert(effects.player_var21_toggled);
        assert(effects.wpn_cooldown_seconds == 2.0f);
        assert(effects.wait_seconds == 2.0f);
        assert(effects.update_stats);
        assert(inventory.slot(slot)->item_id == 123);
        assert(inventory.slot(slot)->condition == 75);
        // Already mature: reject without consuming another use.
        assert(!source_apply_fertilizer_farm(inventory, slot, plot, effects));
        assert(inventory.slot(slot)->condition == 75);
        assert(plot.growth == 1500);
    }

    // Fourth use returns numeric 0, which the item_activate caller treats as
    // remove one selected item.
    {
        InventorySystem inventory;
        assert(inventory.add(123, 1, 0, 25));
        const auto slot = find_item(inventory, 123);
        assert(slot < inventory.capacity());
        SourceFarmPlot plot{};
        plot.growth = 500;
        SourceFertilizerEffects effects{};
        assert(source_apply_fertilizer_farm(inventory, slot, plot, effects));
        assert(plot.growth == 1000 && !plot.mature);
        assert(effects.returned_condition == 0);
        assert(effects.consumed && !effects.condition_updated);
        assert(find_item(inventory, 123) == inventory.capacity());
    }

    // Dead or wasted plot rejects fertilizer.
    {
        InventorySystem inventory;
        assert(inventory.add(123, 1, 0, 100));
        const auto slot = find_item(inventory, 123);
        SourceFarmPlot plot{};
        plot.growth = 540;
        plot.dead = true;
        plot.frame = 7;
        plot.fade_started = true;
        plot.grow_timer_running = false;
        SourceFertilizerEffects effects{};
        assert(!source_apply_fertilizer_farm(inventory, slot, plot, effects));
        assert(inventory.slot(slot)->condition == 100);
        assert(plot.growth == 540 && plot.dead && !plot.mature);
    }

    // Berry fertilizer: frame 0 -> frame 1, color unchanged, same condition
    // decrement/fourth-use removal. Frame 1 rejects without consuming.
    {
        InventorySystem inventory;
        assert(inventory.add(123, 1, 0, 100));
        const auto slot = find_item(inventory, 123);
        SourceBerryBush bush{SourceBerryColor::blue, 0};
        SourceFertilizerEffects effects{};
        assert(source_apply_fertilizer_berry(inventory, slot, bush, effects));
        assert(bush.color == SourceBerryColor::blue &&
               bush.frame == kSourceBerryFrameRipe);
        assert(effects.applied && effects.berry_frame_set);
        assert(effects.returned_condition == 75);
        assert(inventory.slot(slot)->condition == 75);
        assert(!source_apply_fertilizer_berry(inventory, slot, bush, effects));
        assert(inventory.slot(slot)->condition == 75);
    }
    {
        InventorySystem inventory;
        assert(inventory.add(123, 1, 0, 25));
        const auto slot = find_item(inventory, 123);
        SourceBerryBush bush{SourceBerryColor::yellow, 0};
        SourceFertilizerEffects effects{};
        assert(source_apply_fertilizer_berry(inventory, slot, bush, effects));
        assert(bush.frame == 1);
        assert(effects.returned_condition == 0 && effects.consumed);
        assert(find_item(inventory, 123) == inventory.capacity());
    }

    // Timer "grow" tick: +20, frame = growth / 240. At growth 540,
    // choose(1..4)==1 withers; other rolls keep growing. >=1440 matures.
    {
        SourceFarmPlot plot{};
        const auto first = source_farm_growth_tick(plot, 0);
        assert(first.ran && plot.growth == 20 && plot.frame == 0);
        assert(!first.matured && !first.withered);
        plot.growth = 520;
        const auto death_roll = source_farm_growth_tick(plot, 1);
        assert(death_roll.ran && death_roll.wither_roll_evaluated &&
               death_roll.wither_roll_matched && death_roll.withered);
        assert(plot.growth == 540 && plot.frame == 7);
        assert(plot.dead && !plot.mature && plot.fade_started);
        assert(!plot.grow_timer_running);
        assert(!source_farm_fertilizer_eligible(plot));
        assert(!source_farm_growth_tick(plot, 0).ran);
    }
    {
        SourceFarmPlot plot{};
        plot.growth = 520;
        const auto live_roll = source_farm_growth_tick(plot, 2);
        assert(live_roll.ran && live_roll.wither_roll_evaluated &&
               !live_roll.wither_roll_matched && !live_roll.withered);
        assert(plot.growth == 540 && plot.frame == 2);
        assert(!plot.dead && plot.grow_timer_running);
        // Missing source choose result at exact 540 must not silently reroll.
        plot.growth = 520;
        const auto missing_roll = source_farm_growth_tick(plot, 0);
        assert(!missing_roll.ran && plot.growth == 520);
        plot.growth = 1420;
        const auto mature = source_farm_growth_tick(plot, 0);
        assert(mature.ran && mature.matured && !mature.withered);
        assert(plot.growth == 1440 && plot.frame == 6 && plot.mature);
        assert(!plot.grow_timer_running && !plot.dead);
        assert(!source_farm_growth_tick(plot, 0).ran);
        assert(source_farm_harvest_ready(plot));
    }

    // Player stats field event: Every 2 seconds adds 1 when 1176 overlaps.
    {
        SourceFarmPlot plot{};
        plot.growth = 1439;
        assert(!source_farm_field_tick(plot, false));
        assert(plot.growth == 1439);
        assert(source_farm_field_tick(plot, true));
        assert(plot.growth == 1440);
        // The field event has no threshold or mature guard in source.
        assert(!plot.mature);
        assert(source_farm_field_tick(plot, true));
        assert(plot.growth == 1441);
    }

    // Farm harvest from crop type variable4, plus mature/dead state changes.
    {
        SourceFarmPlot plot{};
        plot.mature = true;
        plot.crop_type = 1;
        plot.frame = 6;
        const auto harvest = source_farm_harvest(plot);
        assert(harvest.harvested && harvest.yield_item == 5 &&
               harvest.yield_count == 2);
        assert(plot.frame == 7 && plot.dead && !plot.mature);
        assert(!plot.grow_timer_running && plot.fade_started);
        assert(harvest.stop_grow_timer && harvest.fade_started);
        assert(harvest.player_var21_toggled);
        assert(harvest.wpn_cooldown_seconds == 3.0f);
        assert(harvest.wait_seconds == 3.0f);
        assert(!source_farm_harvest(plot).harvested);
        SourceFarmPlot type2{};
        type2.mature = true;
        type2.crop_type = 2;
        const auto yield2 = source_farm_harvest(type2);
        assert(yield2.yield_item == 32 && yield2.yield_count == 2 &&
               yield2.yield_calls == 1);
        SourceFarmPlot type3{};
        type3.mature = true;
        type3.crop_type = 3;
        const auto yield3 = source_farm_harvest(type3);
        assert(yield3.yield_item == 31 && yield3.yield_count == 1 &&
               yield3.yield_calls == 2);
    }

    // Berry harvest: frame1 required; sets frame0, yields per color, cooldown3
    // and wait3.
    {
        SourceBerryBush bush{SourceBerryColor::black, 1};
        const auto harvest = source_berry_harvest(bush);
        assert(harvest.harvested && harvest.yield_item == 114 &&
               harvest.yield_count == 1);
        assert(bush.frame == 0 && harvest.animation_frame_after == 0);
        assert(harvest.player_var21_toggled);
        assert(harvest.wpn_cooldown_seconds == 3.0f);
        assert(harvest.wait_seconds == 3.0f);
        assert(!source_berry_harvest(bush).harvested);
        assert(bush.frame == 0);
        // Fertilizer can then grow the empty bush back to frame1.
        bush.color = SourceBerryColor::red;
        InventorySystem inventory;
        assert(inventory.add(123, 1, 0, 100));
        SourceFertilizerEffects effects{};
        assert(source_apply_fertilizer_berry(inventory, 0, bush, effects));
        assert(bush.frame == 1 && bush.color == SourceBerryColor::red);
        assert(source_berry_harvest(bush).yield_item == 27);
    }

    return 0;
}
