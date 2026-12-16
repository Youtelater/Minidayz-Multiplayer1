#pragma once

#include "minidayz/inventory.hpp"

#include <cstdint>

namespace minidayz::items {

// Original root item_activate branches:
//   item 86 (Spinning Fishing Rod) UID 673515105243562
//   item 87 (Simple Fishing Rod)   UID 893465764341177
//
// Common source flow:
//   1. If PlayerBase boolean variable 45 is true, return "lol" and log
//      event 544 code 90 (red). Nothing is consumed and no cooldown starts.
//   2. If item_activate parameter 1 is < 10 (rod 86) or < 25 (rod 87),
//      return "lol" and log event 911 code 624 (red). Nothing is consumed.
//   3. Otherwise require a picked object 835 overlapping PlayerBase 181.
//      No overlapping object returns "lol" and logs event 544 code 133 (red).
//      A picked object 835 with neither boolean variable 0 nor 1 true has no
//      return action: the function default 0 makes the item_activate caller
//      clear the selected inventory slot.
//   4. Object 835 boolean variable 0 (pond fish) is checked before variable 1
//      (ocean fish). A match executes the same action sequence for both rods:
//        return value: if (param1 - cost) == 0 then string "zero", else
//                      param1 - cost;
//        set PlayerBase 181 variable 21 = 1;
//        destroy object 835;
//        call Wpn_cooldown(4);
//        Wait(0.4);
//        set PlayerBase 181 variable 21 = 0.
//      Then the event sub-branches run:
//        choose(1,2,3,4,5) == 1: log event 544 code 141 (red), no fish;
//        else: Check_space_inventory(-1, choose(...fish...)) and log event 544
//        code 140 (green). Check_space_inventory plays the source pickup sound
//        only when the fish is added; a full bag loses the fish and still
//        logs 140.
//
// Stock fish choices:
//   rod 86 or 87 + pond 835.var0: choose(93,93,93,93,94) = Ruffe / Perch
//   rod 86 or 87 + ocean 835.var1: choose(91,91,91,91,92) = Herring / Salmon
//
// Source item_activate caller UID 1985734093454272:
//   return > 0        -> store the numeric return in inventory condition 389;
//   return <= 0       -> clear inventory item 388 and condition 389 (remove);
//   return == "zero"  -> set condition 389 to 0, keeping item ID 388;
//   any other string  -> no caller branch changes the slot.
//
// Rod use cost is parameter 1 minus 10/25, so a rod starts at condition 100
// and the exact-threshold successful use returns the source token "zero".
//
// Fish object 835 is created in two source places:
//   - Pond map location (object 514 variable 0 == 3) creates one pond fish
//     through two nested choose(1,2) calls at one of four offsets relative to
//     (location X - 500, location Y - 500). It stores location variable 151
//     in fish variable 2 and sets fish boolean variable 0 = true.
//   - Interaction group UID 242175450357689 runs every 20 seconds on the
//     "Map" layout when inRaid == 0: destroys every fish with variable 1
//     true, then spawns an ocean fish at x=500 when player x < 1000, or at
//     x=17283 when player x > 16500. Its y is player y + choose(-100,0,100)
//     and it sets fish boolean variable 1 = true.
//
// Neither rod branch tests a terrain/water tile. Pond and ocean placement
// above are the source's water/shore availability model. The caller must
// supply the actual PlayerBase 181 / object 835 overlap result and map flags;
// this header does not invent a shore radius or tile check.

inline constexpr std::uint16_t kSourceFishingRodSpinning = 86;
inline constexpr std::uint16_t kSourceFishingRodSimple = 87;
inline constexpr std::uint16_t kSourceFishingFishObject = 835;
inline constexpr std::uint16_t kSourceFishingPondLocationObject = 514;
inline constexpr std::uint16_t kSourceFishingPondLocationCode = 3;
inline constexpr std::uint16_t kSourceFishingHerring = 91;
inline constexpr std::uint16_t kSourceFishingSalmon = 92;
inline constexpr std::uint16_t kSourceFishingRuffe = 93;
inline constexpr std::uint16_t kSourceFishingPerch = 94;
inline constexpr std::uint8_t kSourceFishingSpinningCost = 10;
inline constexpr std::uint8_t kSourceFishingSimpleCost = 25;
inline constexpr float kSourceFishingWaitSeconds = 0.4f;
inline constexpr float kSourceFishingCooldownSeconds = 4.0f;
inline constexpr float kSourceFishingOceanPeriodSeconds = 20.0f;
inline constexpr float kSourceFishingWestEdgeX = 1000.0f;
inline constexpr float kSourceFishingWestSpawnX = 500.0f;
inline constexpr float kSourceFishingEastEdgeX = 16500.0f;
inline constexpr float kSourceFishingEastSpawnX = 17283.0f;

inline constexpr std::uint16_t kSourceFishingPondCatch[] = {
    kSourceFishingRuffe, kSourceFishingRuffe, kSourceFishingRuffe,
    kSourceFishingRuffe, kSourceFishingPerch};
inline constexpr std::uint16_t kSourceFishingOceanCatch[] = {
    kSourceFishingHerring, kSourceFishingHerring, kSourceFishingHerring,
    kSourceFishingHerring, kSourceFishingSalmon};
inline constexpr float kSourceFishingOceanYOffsets[] = {-100.0f, 0.0f, 100.0f};

inline constexpr std::uint8_t source_fishing_use_cost(
    std::uint16_t rod_item) noexcept {
    return rod_item == kSourceFishingRodSpinning
        ? kSourceFishingSpinningCost
        : (rod_item == kSourceFishingRodSimple
               ? kSourceFishingSimpleCost
               : 0);
}

inline constexpr bool source_is_fishing_pond_location(
    std::uint16_t location_code) noexcept {
    return location_code == kSourceFishingPondLocationCode;
}

// Deterministic uint32 source draw to choose(n) index. This is the same
// multiply-high mapping used by the other source-backed choose() helpers.
inline constexpr std::uint32_t source_fishing_choose_index(
    std::uint32_t draw, std::uint32_t count) noexcept {
    return count == 0
        ? 0u
        : static_cast<std::uint32_t>(
              (static_cast<std::uint64_t>(draw) * count) >> 32);
}

inline constexpr std::uint8_t source_fishing_chance_roll(
    std::uint32_t draw) noexcept {
    return static_cast<std::uint8_t>(
        1u + source_fishing_choose_index(draw, 5));
}

enum class SourceFishingFishKind : std::uint8_t { none, pond, ocean };
enum class SourceFishingReturnKind : std::uint8_t {
    default_none, lol, number, zero_token
};
enum class SourceFishingLogKind : std::uint8_t {
    none, busy, too_worn, no_fish, nothing_caught, catch_check
};
enum class SourceFishingLogColor : std::uint8_t { none, red, green, yellow };

struct SourceFishingLog {
    SourceFishingLogKind kind{SourceFishingLogKind::none};
    SourceFishingLogColor color{SourceFishingLogColor::none};
    std::uint16_t group{};
    std::uint16_t code{};
};

struct SourceFishingTarget {
    // Caller-supplied result of PlayerBase 181 overlapping and picking object
    // 835, plus the picked instance's boolean variables.
    bool player_overlaps_fish{};
    bool fish_var0{};
    bool fish_var1{};
};

struct SourceFishingStart {
    bool action_started{};
    SourceFishingReturnKind return_kind{
        SourceFishingReturnKind::default_none};
    std::uint16_t return_number{};
    std::uint16_t next_condition{};
    bool caller_updates_condition{};
    bool caller_removes_item{};
    SourceFishingLog log{};
    bool player_var21_set{};
    bool destroys_fish{};
    float wait_seconds{};
    float cooldown_seconds{};
    SourceFishingFishKind fish_kind{SourceFishingFishKind::none};
    bool pending_catch{};
};

inline SourceFishingStart source_fishing_begin(
    std::uint16_t rod_item, std::uint8_t item_condition,
    bool player_busy_var45, const SourceFishingTarget& target) noexcept {
    SourceFishingStart result{};
    const auto cost = source_fishing_use_cost(rod_item);
    if (cost == 0) return result;
    result.next_condition = item_condition;

    if (player_busy_var45) {
        result.return_kind = SourceFishingReturnKind::lol;
        result.log = {SourceFishingLogKind::busy,
                      SourceFishingLogColor::red, 544, 90};
        return result;
    }
    if (item_condition < cost) {
        result.return_kind = SourceFishingReturnKind::lol;
        result.log = {SourceFishingLogKind::too_worn,
                      SourceFishingLogColor::red, 911, 624};
        return result;
    }
    if (!target.player_overlaps_fish) {
        result.return_kind = SourceFishingReturnKind::lol;
        result.log = {SourceFishingLogKind::no_fish,
                      SourceFishingLogColor::red, 544, 133};
        return result;
    }

    if (target.fish_var0)
        result.fish_kind = SourceFishingFishKind::pond;
    else if (target.fish_var1)
        result.fish_kind = SourceFishingFishKind::ocean;
    else {
        // Parent overlap guard passed, both fish child guards failed and no
        // 189:272 action ran. The caller sees default return 0 and removes
        // the selected item.
        result.return_kind = SourceFishingReturnKind::default_none;
        result.caller_removes_item = true;
        return result;
    }

    const std::uint16_t difference =
        static_cast<std::uint16_t>(item_condition - cost);
    result.return_kind = difference == 0
        ? SourceFishingReturnKind::zero_token
        : SourceFishingReturnKind::number;
    result.return_number = difference;
    result.next_condition = difference;
    result.caller_updates_condition = true;
    result.action_started = true;
    result.player_var21_set = true;
    result.destroys_fish = true;
    result.wait_seconds = kSourceFishingWaitSeconds;
    result.cooldown_seconds = kSourceFishingCooldownSeconds;
    result.pending_catch = true;
    return result;
}

inline constexpr std::uint16_t source_fishing_species(
    std::uint16_t rod_item, SourceFishingFishKind kind,
    std::uint32_t species_draw) noexcept {
    if (kind == SourceFishingFishKind::pond &&
        (rod_item == kSourceFishingRodSpinning ||
         rod_item == kSourceFishingRodSimple)) {
        constexpr std::uint32_t count =
            sizeof(kSourceFishingPondCatch) /
            sizeof(kSourceFishingPondCatch[0]);
        return kSourceFishingPondCatch[
            source_fishing_choose_index(species_draw, count)];
    }
    if (kind == SourceFishingFishKind::ocean &&
        (rod_item == kSourceFishingRodSpinning ||
         rod_item == kSourceFishingRodSimple)) {
        constexpr std::uint32_t count =
            sizeof(kSourceFishingOceanCatch) /
            sizeof(kSourceFishingOceanCatch[0]);
        return kSourceFishingOceanCatch[
            source_fishing_choose_index(species_draw, count)];
    }
    return 0;
}

struct SourceFishingCatch {
    bool resolved{};
    bool nothing_caught{};
    bool catch_attempted{};
    std::uint16_t caught_item{};
    bool added_to_inventory{};
    bool pickup_sound{};
    SourceFishingLog log{};
};

class SourceFishingTimeline;

inline SourceFishingCatch source_fishing_complete(
    std::uint16_t rod_item, SourceFishingFishKind kind,
    InventorySystem& inventory, std::uint32_t chance_draw,
    std::uint32_t species_draw) noexcept {
    SourceFishingCatch result{};
    if (kind == SourceFishingFishKind::none ||
        source_fishing_use_cost(rod_item) == 0)
        return result;
    result.resolved = true;
    if (source_fishing_chance_roll(chance_draw) == 1) {
        result.nothing_caught = true;
        result.log = {SourceFishingLogKind::nothing_caught,
                      SourceFishingLogColor::red, 544, 141};
        return result;
    }
    result.catch_attempted = true;
    result.caught_item =
        source_fishing_species(rod_item, kind, species_draw);
    // Check_space_inventory(-1, chosen_fish) has no third condition argument.
    // InventorySystem::add(item, 1) uses the source default condition and
    // reports whether Check_space_inventory could add the fish.
    result.added_to_inventory = inventory.add(result.caught_item, 1);
    // The source ignores the Check_space_inventory result and always logs 140.
    result.log = {SourceFishingLogKind::catch_check,
                  SourceFishingLogColor::green, 544, 140};
    // Check_space_inventory plays the original pickup sound only on success.
    result.pickup_sound = result.added_to_inventory;
    return result;
}

// Stateful timing model for one rod use. Wait(0.4) keeps PlayerBase var21
// locked and clears it at completion; Wpn_cooldown(4) starts at the same time
// and continues after the 0.4 second wait.
class SourceFishingTimeline {
public:
    struct Snapshot {
        std::uint16_t rod_item{};
        SourceFishingFishKind pending_kind{SourceFishingFishKind::none};
        float wait_remaining{};
        float cooldown_remaining{};
        bool player_var21{};
    };
    Snapshot snapshot() const noexcept {
        return {rod_item_, pending_kind_, wait_remaining_, cooldown_remaining_,
                player_var21_};
    }
    void restore(const Snapshot& s) noexcept {
        rod_item_ = s.rod_item;
        pending_kind_ = s.pending_kind;
        wait_remaining_ = s.wait_remaining;
        cooldown_remaining_ = s.cooldown_remaining;
        player_var21_ = s.player_var21;
    }

    SourceFishingStart begin(std::uint16_t rod_item,
                             std::uint8_t item_condition,
                             bool player_busy_var45,
                             const SourceFishingTarget& target) noexcept {
        const auto start =
            source_fishing_begin(rod_item, item_condition,
                                 player_busy_var45, target);
        if (start.pending_catch) {
            rod_item_ = rod_item;
            pending_kind_ = start.fish_kind;
            wait_remaining_ = start.wait_seconds;
            cooldown_remaining_ = start.cooldown_seconds;
            player_var21_ = true;
        }
        return start;
    }

    void advance(float seconds) noexcept {
        if (!(seconds > 0.0f)) return;
        wait_remaining_ = wait_remaining_ > seconds
            ? wait_remaining_ - seconds : 0.0f;
        cooldown_remaining_ = cooldown_remaining_ > seconds
            ? cooldown_remaining_ - seconds : 0.0f;
        if (wait_remaining_ == 0.0f) player_var21_ = false;
    }

    bool waiting() const noexcept {
        return pending_kind_ != SourceFishingFishKind::none &&
               wait_remaining_ > 0.0f;
    }
    bool ready_to_resolve() const noexcept {
        return pending_kind_ != SourceFishingFishKind::none &&
               wait_remaining_ == 0.0f;
    }
    bool cooldown_active() const noexcept {
        return cooldown_remaining_ > 0.0f;
    }
    bool player_var21() const noexcept { return player_var21_; }
    float wait_remaining() const noexcept { return wait_remaining_; }
    float cooldown_remaining() const noexcept {
        return cooldown_remaining_;
    }
    SourceFishingFishKind pending_kind() const noexcept {
        return pending_kind_;
    }

    SourceFishingCatch resolve(InventorySystem& inventory,
                               std::uint32_t chance_draw,
                               std::uint32_t species_draw) noexcept {
        if (!ready_to_resolve()) return {};
        const auto result = source_fishing_complete(
            rod_item_, pending_kind_, inventory, chance_draw, species_draw);
        pending_kind_ = SourceFishingFishKind::none;
        player_var21_ = false;
        return result;
    }

private:
    std::uint16_t rod_item_{};
    SourceFishingFishKind pending_kind_{SourceFishingFishKind::none};
    float wait_remaining_{};
    float cooldown_remaining_{};
    bool player_var21_{};
};

inline constexpr bool source_fishing_choose_1of2(
    std::uint32_t draw) noexcept {
    return source_fishing_choose_index(draw, 2) == 0;
}

struct SourceFishingSpawn {
    bool spawned{};
    float x{};
    float y{};
    bool pond_var0{};
    bool ocean_var1{};
    std::uint16_t source_location_id{};
};

// Pond map creation: one fish object 835 is created for a location 514 with
// variable 0 == 3 using two nested choose(1,2) calls. Offsets are relative to
// (location_x - 500, location_y - 500):
//   outer 1, inner 1 -> (169, 499)
//   outer 1, inner 2 -> (785, 499)
//   outer 2, inner 1 -> (489, 155)
//   outer 2, inner 2 -> (489, 783)
// Fish variable 2 stores location variable 151; boolean variable 0 is true.
inline SourceFishingSpawn source_spawn_pond_fish(
    float location_x, float location_y, std::uint16_t source_location_id,
    std::uint32_t outer_draw, std::uint32_t inner_draw) noexcept {
    const bool outer_first = source_fishing_choose_1of2(outer_draw);
    const bool inner_first = source_fishing_choose_1of2(inner_draw);
    const float dx = outer_first
        ? (inner_first ? 169.0f : 785.0f) : 489.0f;
    const float dy = outer_first
        ? 499.0f : (inner_first ? 155.0f : 783.0f);
    return {true, location_x - 500.0f + dx,
            location_y - 500.0f + dy,
            true, false, source_location_id};
}

struct SourceOceanFishTick {
    bool group_executed{};
    bool clears_ocean_fish{};
    bool spawned{};
    float x{};
    float y{};
    bool ocean_var1{};
};

// Interaction group UID 242175450357689: Every 20 seconds, only when the
// current layout is "Map" and inRaid == 0. Each tick destroys fish with
// boolean variable 1 true, then spawns an ocean fish at x=500 if player
// x < 1000 or x=17283 if player x > 16500. The y draw choose(-100,0,100) is
// evaluated only when one of those x branches spawns.
inline SourceOceanFishTick source_fishing_ocean_tick(
    bool map_layout, bool in_raid, float player_x, float player_y,
    std::uint32_t y_offset_draw) noexcept {
    SourceOceanFishTick result{};
    if (!map_layout || in_raid) return result;
    result.group_executed = true;
    result.clears_ocean_fish = true;
    float x = 0.0f;
    if (player_x < kSourceFishingWestEdgeX)
        x = kSourceFishingWestSpawnX;
    else if (player_x > kSourceFishingEastEdgeX)
        x = kSourceFishingEastSpawnX;
    else
        return result;
    constexpr std::uint32_t count =
        sizeof(kSourceFishingOceanYOffsets) /
        sizeof(kSourceFishingOceanYOffsets[0]);
    const auto index = source_fishing_choose_index(y_offset_draw, count);
    result.spawned = true;
    result.x = x;
    result.y = player_y + kSourceFishingOceanYOffsets[index];
    result.ocean_var1 = true;
    return result;
}

} // namespace minidayz::items
