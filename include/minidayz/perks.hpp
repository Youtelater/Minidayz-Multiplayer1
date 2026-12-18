#pragma once
#include "minidayz/item_use.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Original Game_events globals: perk_hamster, perk_camel,
// expierence_points, perk_cost and perks_learnt_count.
// Both item bonuses are applied only at the source's level == 2.
// All sixteen original Perks and stats menu variables. Source menu indices
// 3=camel, 4=hamster, 7=regen are verified against the Construct click guards.
enum class SourcePerk : std::uint8_t {
    camel, hamster, header, spotter, runner, snowborn, farmer, regen,
    hunter, meleeatk, meleedef, trunkster, sweethome, metabolism, eye, agronom
};
inline constexpr std::size_t kOriginalPerkCount = 16;
inline constexpr std::size_t kOtherPerkCount = kOriginalPerkCount - 2;
inline constexpr SourcePerk kOriginalPerkMenuOrder[kOriginalPerkCount] = {
    SourcePerk::header, SourcePerk::spotter, SourcePerk::runner,
    SourcePerk::camel, SourcePerk::hamster, SourcePerk::snowborn,
    SourcePerk::farmer, SourcePerk::regen, SourcePerk::meleedef,
    SourcePerk::meleeatk, SourcePerk::trunkster, SourcePerk::hunter,
    SourcePerk::sweethome, SourcePerk::metabolism, SourcePerk::eye,
    SourcePerk::agronom
};
// Original l_eng_ui.xml text 400..415, in the source perk menu order.
// These are the real localized names, not variable-name labels.
inline constexpr const char* kOriginalPerkMenuLabels[kOriginalPerkCount] = {
    "Sharpshooter", "Scout", "Sprinter", "Camel", "Hamster", "Snowborn",
    "Bullet Farmer", "Survivalist", "Blocker", "Puncher", "Trunk Digger",
    "Hunter", "Sweet home", "Red+", "Vigilance", "Agronomist"
};
inline constexpr const char* kOriginalPerkMenuDescriptions[kOriginalPerkCount] = {
    "Sharpshooter\nlvl 1: Increased chance to make a headshot with ranged weapon by 10%.\nlvl 2: Increased headshot damage by 30%.",
    "Scout\nlvl 1: You can spot other survivors from a greater distance.\nlvl 2: You can detect the hostility of other survivors.",
    "Sprinter\nlvl 1: Movement speed increased by 5%\nlvl 2: Movement speed increased to a total of 10%",
    "Camel\nlvl 1: Thirst rate decreases by 10%.\nlvl 2: All canned drinks gives additionaly +10 Water.",
    "Hamster\nlvl 1: Hunger rate decreases by 10%.\nlvl 2: All canned goods gives additionaly +10 Food.",
    "Snowborn\nlvl 1: Raining and snowing drains heat 50% slower.\nlvl 2: You get +2 heat constantly.",
    "Bullet Farmer\nlvl 1: All found weapons will contain at least one bullet.\nlvl 2: All ammo stacks you find will contain 10 more bullets.",
    "Survivalist\nlvl 1: Regeneration speed doubles if your health drops under 50%.\nlvl 2: You get +10% movement speed if your health drops under 20%.",
    "Blocker\nlvl 1: Increased chance to block enemy attacks in melee fight by 5%.\nlvl 2: Increased chance to block enemy attacks in melee fight by a total of 10%.",
    "Puncher\nlvl 1: Increased chance to deal critical hits in melee fight by 10%.\nlvl 2: Increased critical hit damage in melee fight by 30%.",
    "Trunk Digger\nlvl 1: +20% chance to find loot in car trunks.\nlvl 2: Adds 10% chance to find 2 items in car trunks.",
    "Hunter\nlvl 1: Animals have a smaller chance to spot you.\nlvl 2: You get 50% chance to get additional meat when skinning animals.",
    "Sweet home\nlvl 1: Staying inside buildings adds 50% more heat.\nlvl 2: When sleeping your hunger and thirst are reduced by 30%.",
    "Red+\nlvl 1: Lowers the blood loss when bleeding by 50%.\nlvl 2: Bleeding stops 2 times faster.",
    "Vigilance\nLv 1: You can spot hidden enemies more easily.\nLv 2: You see a little better in the night.",
    "Agronomist\nlvl 1: You get 50% chance to get more berries when gathering wild berries.\nlvl 2: You get 50% chance to get more harvest from your plants."
};

struct SourcePerkSnapshot {
    std::uint32_t experience_points{};
    std::uint32_t perk_cost{100};
    std::uint16_t perks_learnt_count{};
    std::uint8_t camel_level{};
    std::uint8_t hamster_level{};
    // The original fourteen other perk variables use the same 0/1/2 levels.
    // Stored after the legacy v8 fields so v8 save migration stays exact.
    std::array<std::uint8_t, kOtherPerkCount> other_levels{};
};

class SourcePerkSystem {
public:
    const SourcePerkSnapshot& snapshot() const noexcept { return state_; }
    bool restore(const SourcePerkSnapshot& candidate) noexcept;
    // A reset must retain the original first-purchase threshold of 100 XP.
    void clear() noexcept { state_ = SourcePerkSnapshot{}; }
    // Experience is awarded only by a translated original XP event;
    // never award arbitrary XP from elapsed time.
    bool award_experience(std::uint32_t source_award) noexcept;
    // Call only after a matching original Construct event guard fires.
    // Unknown or context-dependent XP actions are rejected, not guessed.
    bool award_original_xp_event(std::uint64_t source_event_uid) noexcept;
    bool can_buy(SourcePerk perk) const noexcept;
    bool buy(SourcePerk perk) noexcept;
    std::uint8_t level(SourcePerk perk) const noexcept;
    ItemUsePerks item_use_flags() const noexcept {
        return {state_.hamster_level == 2, state_.camel_level == 2};
    }
    // The following are exact original conditional event outputs, not
    // unconditional combat/bleeding timers. The caller must satisfy the
    // original attack, wound or storage event before applying them.
    // Original runner events 462218097561396 / 756237149504407
    // add respectively +5 / +15 to original player object 193 variable 3.
    // Only apply during the actual source movement event, not to NPCs.
    std::uint8_t source_runner_speed_bonus() const noexcept {
        const auto acquired = level(SourcePerk::runner);
        return acquired >= 2 ? 15 : acquired == 1 ? 5 : 0;
    }
    // Original farmer's crop growth action explicitly adds ten to
    // source crop object variable 1 when perk_farmer >= 1. Not a global
    // instant crop yield increase; callers must meet the source event.
    std::uint8_t source_farmer_growth_bonus() const noexcept {
        return level(SourcePerk::farmer) > 0 ? 10 : 0;
    }
    // Melee defense events 692233337832379 / 417286342579831
    // ADD 5/15 to global def_percent for levels 1/2.
    std::uint8_t source_melee_defense_percent_bonus() const noexcept {
        const auto acquired = level(SourcePerk::meleedef);
        return acquired >= 2 ? 15 : acquired == 1 ? 5 : 0;
    }
    // Crit_bonus global SET 10 at event 8638551322453103,
    // if original perk_meleeatk > 0.
    std::uint8_t source_melee_critical_bonus() const noexcept {
        return level(SourcePerk::meleeatk) > 0 ? 10 : 0;
    }
    // Trunk_bonus global SET 10 at events 792853637969588 and
    // 960702164997405 when source perk_trunkster > 0.
    std::uint8_t source_trunk_bonus() const noexcept {
        return level(SourcePerk::trunkster) > 0 ? 10 : 0;
    }
    // Wound timers from event 791147402355693 / 507447921773060:
    // ternary perk_metabolism == 2 ? 30 seconds : 60 seconds.
    std::uint8_t source_bleeding_timer_seconds() const noexcept {
        return level(SourcePerk::metabolism) == 2 ? 30 : 60;
    }
    // Sweethome event 376072841791098 adds 0.15 to each of hunger
    // and thirst in its guarded player-home context, only above level 1.
    float source_sweethome_needs_gain() const noexcept {
        return level(SourcePerk::sweethome) >= 2 ? 0.15f : 0.0f;
    }

private:
    SourcePerkSnapshot state_{};
};

} // namespace minidayz::items
