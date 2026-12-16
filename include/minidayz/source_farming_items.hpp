#pragma once

#include "minidayz/inventory.hpp"

#include <cstdint>

namespace minidayz::items {

// Original root item_activate branch for Fertilizer 123:
// UID 222402211273293.
//
// The branch picks one overlapping farm object 1061 (System PickRandom -1:124)
// and accepts it only when boolean variables 1 and 3 are both false. It sets
// the function return with 189:272 to:
//   (param1 - 25) == 0 ? 0 : param1 - 25
// where param1 is the selected fertilizer condition. The original
// item_activate caller stores a return > 0 as the selected item condition,
// and removes one selected item when the return is <= 0. Thus condition 100
// gives four uses: 75, 50, 25, then removal.
//
// Success then:
//   - sets PlayerBase 181 variable 21 = 1;
//   - adds 500 to farm object 1061 variable 0;
//   - calls Wpn_cooldown(2);
//   - waits 2 seconds;
//   - sets PlayerBase 181 variable 21 = 0;
//   - calls Update_Stats.
// The child event UID 869607898689169 checks 1061 variable 0 >= 1440 and,
// when true, sets frame 6, stops Timer behavior "grow" tag "grow" (action
// 1061:251), and sets boolean variable 1 = true.
//
// If no valid overlapping farm object is found, the branch checks one
// overlapping berry bush object 296:
//   - frame 1: returns "lol" and logs code 660, so nothing is consumed;
//   - frame 0: uses the same 189:272 return expression, sets
//     PlayerBase var21 = 1, sets frame 1, calls Wpn_cooldown(2), waits 2
//     seconds, sets var21 = 0, and calls Update_Stats.
//
// There is no berry bush variable 0 in this source. Object 296 has four
// two-frame animations: red, yellow, blue and black. Frame 1 is the ripe /
// harvester-ready frame, and frame 0 is the empty frame.
//
// Source farming growth:
//   - Object 1061 has Timer behavior "grow" (type 26) and Fade (type 31). It
//     has no Sprite animation list. Action 1061:251 is Stop Timer, not an
//     animation action. Action 1061:167 is Fade.StartFade.
//   - Gardening event UID 8223935543295111 runs when Timer "grow" fires and
//     boolean variable 1 is false. It adds 20 to variable 0 and sets frame to
//     int(variable 0 / 240).
//   - Child event UID 4477707789996692 checks variable 0 == 540. Its child
//     UID 4174445368431701 checks choose(1,2,3,4) == 1 (25%). On a 1 it sets
//     frame 7, stops Timer "grow", sets boolean variable 3 = true, and starts
//     Fade.
//   - Sibling event UID 5548513134936563 checks variable 0 >= 1440. It sets
//     frame 6, stops Timer "grow", and sets boolean variable 1 = true.
//   - Player stats event UID 320213788928716 runs Every 2 seconds. When field
//     object 1176 overlaps crop 1061, it adds 1 to variable 0.
//   - Mature (var1 true) farm plots expose harvest interaction. Crop type
//     variable 4 == 1 yields item 5 x2, 2 yields item 32 x2, and 3 calls
//     item 31 x1 twice. Harvest sets frame 7, stops Timer "grow", sets var3
//     true, var1 false, and starts Fade.
//
// Tracker correction: previous notes described farm var1 in {1,3} and berry
// var0 == 0. The source actually uses boolean farm variables 1 and 3 and the
// berry bush frame (opcode 64), not variable 0.

inline constexpr std::uint16_t kSourceFertilizerItemId = 123;
inline constexpr std::uint16_t kSourceFarmPlotObject = 1061;
inline constexpr std::uint16_t kSourceBerryBushObject = 296;
inline constexpr std::uint16_t kSourceFarmFieldObject = 1176;
inline constexpr std::uint64_t kSourceFertilizerBranchUid = 222402211273293ULL;
inline constexpr std::uint64_t kSourceFertilizerFarmEventUid = 219191433669042ULL;
inline constexpr std::uint64_t kSourceFertilizerFarmApplyUid = 505204611212869ULL;
inline constexpr std::uint64_t kSourceFertilizerFarmMatureUid = 869607898689169ULL;
inline constexpr std::uint64_t kSourceFertilizerBerryEventUid = 319873366668421ULL;
inline constexpr std::uint64_t kSourceFertilizerBerryApplyUid = 554950254366986ULL;
inline constexpr std::uint64_t kSourceFarmGrowthTimerUid = 8223935543295111ULL;
inline constexpr std::uint64_t kSourceFarmWitherCheckUid = 4477707789996692ULL;
inline constexpr std::uint64_t kSourceFarmWitherEventUid = 4174445368431701ULL;
inline constexpr std::uint64_t kSourceFarmMatureEventUid = 5548513134936563ULL;
inline constexpr std::uint64_t kSourceFarmFieldTickUid = 320213788928716ULL;
inline constexpr std::uint8_t kSourceFertilizerConditionStep = 25;
inline constexpr std::int32_t kSourceFertilizerFarmGrowth = 500;
inline constexpr std::int32_t kSourceFarmGrowthTick = 20;
inline constexpr std::int32_t kSourceFarmFieldGrowthTick = 1;
inline constexpr std::int32_t kSourceFarmFrameDivisor = 240;
inline constexpr std::int32_t kSourceFarmWitherProgress = 540;
inline constexpr std::int32_t kSourceFarmMatureProgress = 1440;
inline constexpr std::uint8_t kSourceFarmWitherRollCount = 4;
inline constexpr std::uint8_t kSourceFarmWitherRoll = 1;
inline constexpr std::int16_t kSourceFarmFrameMature = 6;
inline constexpr std::int16_t kSourceFarmFrameDead = 7;
inline constexpr float kSourceFertilizerCooldownSeconds = 2.0f;
inline constexpr float kSourceFertilizerWaitSeconds = 2.0f;
inline constexpr float kSourceBerryHarvestCooldownSeconds = 3.0f;
inline constexpr float kSourceBerryHarvestWaitSeconds = 3.0f;
inline constexpr std::uint8_t kSourceBerryFrameEmpty = 0;
inline constexpr std::uint8_t kSourceBerryFrameRipe = 1;
inline constexpr std::uint8_t kSourceBerryInitialFrameChoiceCount = 2;
inline constexpr std::uint8_t kSourceFarmCropTypeOne = 1;
inline constexpr std::uint8_t kSourceFarmCropTypeTwo = 2;
inline constexpr std::uint8_t kSourceFarmCropTypeThree = 3;

enum class SourceBerryColor : std::uint8_t { red, yellow, blue, black };

struct SourceBerryRule {
    SourceBerryColor color;
    const char* animation;
    std::uint16_t yield_item;
    std::uint16_t yield_count;
    std::uint8_t source_spawn_category_var2;
};

inline constexpr SourceBerryRule kSourceBerryRules[] = {
    {SourceBerryColor::red, "red", 27, 1, 1},
    {SourceBerryColor::yellow, "yellow", 73, 1, 4},
    {SourceBerryColor::blue, "blue", 74, 1, 3},
    {SourceBerryColor::black, "black", 114, 1, 5},
};

constexpr const SourceBerryRule& source_berry_rule(
    SourceBerryColor color) noexcept {
    return kSourceBerryRules[static_cast<std::size_t>(color)];
}

// Original source Map category 3 spawn condition variable 2 values:
// 1 red, 3 blue, 4 yellow, 5 black. Other values do not spawn this family.
constexpr bool source_berry_color_for_category(std::uint8_t category_var2,
                                               SourceBerryColor& color) noexcept {
    switch (category_var2) {
    case 1: color = SourceBerryColor::red; return true;
    case 3: color = SourceBerryColor::blue; return true;
    case 4: color = SourceBerryColor::yellow; return true;
    case 5: color = SourceBerryColor::black; return true;
    default: return false;
    }
}

// The source expression is exactly:
//   [18, [12, [5, param1, 25], [0, 0]], [0, 0], [5, param1, 25]]
// It returns 0 only when param1 - 25 == 0; otherwise it returns param1 - 25.
// The caller removes the item for every numeric return <= 0.
constexpr std::int16_t source_fertilizer_return_condition(
    std::int16_t current_condition) noexcept {
    return (current_condition - kSourceFertilizerConditionStep == 0)
               ? 0
               : static_cast<std::int16_t>(
                     current_condition - kSourceFertilizerConditionStep);
}

struct SourceFarmPlot {
    std::int32_t growth{};          // source variable 0
    bool mature{};                  // source boolean variable 1
    bool dead{};                    // source boolean variable 3
    std::uint8_t crop_type{};       // source variable 4
    std::int16_t frame{};           // source Sprite frame
    bool grow_timer_running{true};  // Timer behavior "grow", tag "grow"
    bool fade_started{};            // Fade behavior StartFade
};

struct SourceBerryBush {
    SourceBerryColor color{SourceBerryColor::red};
    std::uint8_t frame{kSourceBerryFrameEmpty}; // source Sprite frame 0 or 1
};

struct SourceFarmGrowthTickResult {
    bool ran{};
    bool wither_roll_evaluated{};
    bool wither_roll_matched{};
    bool withered{};
    bool matured{};
};

struct SourceFarmHarvestResult {
    bool harvested{};
    std::uint16_t yield_item{};
    std::uint16_t yield_count{}; // per Check_space_inventory call
    std::uint8_t yield_calls{};  // crop type 3 calls item 31 x1 twice
    bool stop_grow_timer{};
    bool fade_started{};
    bool player_var21_toggled{}; // set 1, wait 3 s, set 0
    float wpn_cooldown_seconds{};
    float wait_seconds{};
};

struct SourceBerryHarvestResult {
    bool harvested{};
    std::uint16_t yield_item{};
    std::uint16_t yield_count{};
    std::uint8_t animation_frame_after{kSourceBerryFrameEmpty};
    bool player_var21_toggled{}; // set 1, wait 3 s, set 0
    float wpn_cooldown_seconds{};
    float wait_seconds{};
};

struct SourceFertilizerEffects {
    bool applied{};
    std::int16_t returned_condition{};
    bool condition_updated{};
    bool consumed{};
    bool farm_grown{};
    bool farm_matured{};
    bool farm_frame_set{};
    bool farm_grow_timer_stopped{};
    bool berry_frame_set{};
    bool player_var21_toggled{}; // set 1, wait 2 s, set 0
    float wpn_cooldown_seconds{};
    float wait_seconds{};
    bool update_stats{};
};

constexpr bool source_farm_fertilizer_eligible(
    const SourceFarmPlot& plot) noexcept {
    return !plot.mature && !plot.dead;
}

constexpr bool source_berry_fertilizer_eligible(
    const SourceBerryBush& bush) noexcept {
    return bush.frame == kSourceBerryFrameEmpty;
}

constexpr bool source_farm_harvest_ready(
    const SourceFarmPlot& plot) noexcept {
    return plot.mature && !plot.dead;
}

constexpr bool source_farm_stop_grow_timer(SourceFarmPlot& plot) noexcept {
    const bool was_running = plot.grow_timer_running;
    plot.grow_timer_running = false;
    return was_running;
}

// Original event 8223935543295111, called only when the source Timer "grow"
// tag "grow" fires. The caller supplies the source choose(1,2,3,4) result
// when the updated growth is exactly 540; other calls pass roll 0.
constexpr SourceFarmGrowthTickResult source_farm_growth_tick(
    SourceFarmPlot& plot, std::uint8_t choose_1_to_4) noexcept {
    SourceFarmGrowthTickResult result{};
    if (!plot.grow_timer_running || plot.mature) return result;
    if (plot.growth + kSourceFarmGrowthTick == kSourceFarmWitherProgress &&
        (choose_1_to_4 < 1 ||
         choose_1_to_4 > kSourceFarmWitherRollCount))
        return result;
    result.ran = true;
    plot.growth += kSourceFarmGrowthTick;
    plot.frame = static_cast<std::int16_t>(
        plot.growth / kSourceFarmFrameDivisor);
    if (plot.growth == kSourceFarmWitherProgress) {
        result.wither_roll_evaluated = true;
        if (choose_1_to_4 == kSourceFarmWitherRoll) {
            result.wither_roll_matched = true;
            result.withered = true;
            plot.frame = kSourceFarmFrameDead;
            source_farm_stop_grow_timer(plot);
            plot.dead = true;
            plot.fade_started = true;
        }
    }
    if (plot.growth >= kSourceFarmMatureProgress) {
        result.matured = true;
        plot.frame = kSourceFarmFrameMature;
        source_farm_stop_grow_timer(plot);
        plot.mature = true;
    }
    return result;
}

// Original Player stats event 320213788928716: Every 2 seconds, if field
// object 1176 overlaps crop 1061, add 1 to 1061 variable 0. The source event
// has no mature/dead guard.
constexpr bool source_farm_field_tick(SourceFarmPlot& plot,
                                      bool field_overlaps_crop) noexcept {
    if (!field_overlaps_crop) return false;
    plot.growth += kSourceFarmFieldGrowthTick;
    return true;
}

inline SourceFarmHarvestResult source_farm_harvest(
    SourceFarmPlot& plot) noexcept {
    SourceFarmHarvestResult result{};
    if (!source_farm_harvest_ready(plot)) return result;
    std::uint16_t item = 0;
    std::uint16_t count = 0;
    std::uint8_t calls = 0;
    if (plot.crop_type == kSourceFarmCropTypeOne) {
        item = 5;
        count = 2;
        calls = 1;
    } else if (plot.crop_type == kSourceFarmCropTypeTwo) {
        item = 32;
        count = 2;
        calls = 1;
    } else if (plot.crop_type == kSourceFarmCropTypeThree) {
        item = 31;
        count = 1;
        calls = 2;
    } else {
        return result;
    }
    result.harvested = true;
    result.yield_item = item;
    result.yield_count = count;
    result.yield_calls = calls;
    result.stop_grow_timer = true;
    result.fade_started = true;
    result.player_var21_toggled = true;
    result.wpn_cooldown_seconds = kSourceBerryHarvestCooldownSeconds;
    result.wait_seconds = kSourceBerryHarvestWaitSeconds;
    plot.frame = kSourceFarmFrameDead;
    source_farm_stop_grow_timer(plot);
    plot.dead = true;
    plot.mature = false;
    plot.fade_started = true;
    return result;
}

inline SourceBerryHarvestResult source_berry_harvest(
    SourceBerryBush& bush) noexcept {
    SourceBerryHarvestResult result{};
    if (bush.frame != kSourceBerryFrameRipe) return result;
    const auto& rule = source_berry_rule(bush.color);
    result.harvested = true;
    result.yield_item = rule.yield_item;
    result.yield_count = rule.yield_count;
    result.player_var21_toggled = true;
    result.wpn_cooldown_seconds = kSourceBerryHarvestCooldownSeconds;
    result.wait_seconds = kSourceBerryHarvestWaitSeconds;
    bush.frame = kSourceBerryFrameEmpty;
    result.animation_frame_after = bush.frame;
    return result;
}

// Applies the exact source return-value and caller update rule for the selected
// Fertilizer 123 inventory item. Target mutation and slot mutation are atomic:
// invalid target or slot returns false without change.
inline bool source_apply_fertilizer_farm(
    InventorySystem& inventory, std::size_t fertilizer_slot,
    SourceFarmPlot& plot, SourceFertilizerEffects& effects) noexcept {
    effects = {};
    const auto* item = inventory.slot(fertilizer_slot);
    if (!item || item->empty() || item->count == 0 ||
        item->item_id != kSourceFertilizerItemId ||
        !source_farm_fertilizer_eligible(plot))
        return false;

    const std::int16_t returned =
        source_fertilizer_return_condition(item->condition);
    SourceFarmPlot next = plot;
    next.growth += kSourceFertilizerFarmGrowth;
    const bool matured = next.growth >= kSourceFarmMatureProgress;
    if (matured) {
        next.frame = kSourceFarmFrameMature;
        next.mature = true;
        source_farm_stop_grow_timer(next);
    }
    if (returned > 0) {
        const auto exact = static_cast<unsigned>(item->condition) * 100u -
                           item->fractional_loss;
        const auto target = static_cast<unsigned>(returned) * 100u;
        if (exact <= target ||
            !inventory.damage_condition_hundredths(
                fertilizer_slot, static_cast<std::uint16_t>(exact - target)))
            return false;
        effects.condition_updated = true;
    } else {
        if (!inventory.remove(fertilizer_slot, 1)) return false;
        effects.consumed = true;
    }
    plot = next;
    effects.applied = true;
    effects.returned_condition = returned;
    effects.farm_grown = true;
    effects.farm_matured = matured;
    effects.farm_frame_set = matured;
    effects.farm_grow_timer_stopped = matured;
    effects.player_var21_toggled = true;
    effects.wpn_cooldown_seconds = kSourceFertilizerCooldownSeconds;
    effects.wait_seconds = kSourceFertilizerWaitSeconds;
    effects.update_stats = true;
    return true;
}

inline bool source_apply_fertilizer_berry(
    InventorySystem& inventory, std::size_t fertilizer_slot,
    SourceBerryBush& bush, SourceFertilizerEffects& effects) noexcept {
    effects = {};
    const auto* item = inventory.slot(fertilizer_slot);
    if (!item || item->empty() || item->count == 0 ||
        item->item_id != kSourceFertilizerItemId ||
        !source_berry_fertilizer_eligible(bush))
        return false;

    const std::int16_t returned =
        source_fertilizer_return_condition(item->condition);
    if (returned > 0) {
        const auto exact = static_cast<unsigned>(item->condition) * 100u -
                           item->fractional_loss;
        const auto target = static_cast<unsigned>(returned) * 100u;
        if (exact <= target ||
            !inventory.damage_condition_hundredths(
                fertilizer_slot, static_cast<std::uint16_t>(exact - target)))
            return false;
        effects.condition_updated = true;
    } else {
        if (!inventory.remove(fertilizer_slot, 1)) return false;
        effects.consumed = true;
    }
    bush.frame = kSourceBerryFrameRipe;
    effects.applied = true;
    effects.returned_condition = returned;
    effects.berry_frame_set = true;
    effects.player_var21_toggled = true;
    effects.wpn_cooldown_seconds = kSourceFertilizerCooldownSeconds;
    effects.wait_seconds = kSourceFertilizerWaitSeconds;
    effects.update_stats = true;
    return true;
}

} // namespace minidayz::items
