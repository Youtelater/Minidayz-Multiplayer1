#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace minidayz::items {

// Original item_activate branch for Knives 42, 43 and 44.
// The item branch conditions are an OR block on the three item IDs. The
// branch has two actions in this exact order:
//   1. Function return value "lol" (189:272).
//   2. Call baopi (189:69).
// The return string is not <= 0, so the item_activate caller does not remove
// the selected knife. The branch does not change the knife condition/count and
// does not write perk_bishou0 or perk_bishou1. Those globals belong to the
// separate sheath/quick-skin submenu events (qubishou).
//
// Source UID note: both the item_activate branch and the baopi function event
// carry UID 559040119760527 in the original project data.
inline constexpr std::uint64_t kSourceKnifeItemBranchUid = 559040119760527ULL;
inline constexpr std::uint64_t kSourceBaopiFunctionUid = 559040119760527ULL;
inline constexpr std::uint16_t kSourceKnifeItemIds[] = {42, 43, 44, 1406, 1407};
inline constexpr const char* kSourceKnifeReturnValue = "lol";

// baopi guard and result log codes.
inline constexpr std::int16_t kSourceBaopiVehicleLogCode = 90;
inline constexpr std::int16_t kSourceBaopiNoCorpseLogCode = 61;
inline constexpr std::int16_t kSourceBaopiSuccessLogCode = 60;

// Common successful skinning actions before drops:
//   player var21 = 1; Wpn_cooldown(3); Wait(3); player var21 = 0.
inline constexpr float kSourceBaopiCooldownSeconds = 3.0f;
inline constexpr float kSourceBaopiWaitSeconds = 3.0f;

// Child bonus event: global perk_hunter > 1 AND choose(1,2) == 1.
inline constexpr std::uint8_t kSourceBaopiHunterBonusMinimumExclusive = 1;
// Child achievement event: global SEED_RUN == 0.
inline constexpr std::int32_t kSourceBaopiSeedRunRequired = 0;

struct SourceKnifeActivation {
    bool starts_baopi{};
    bool preserves_knife{};
    const char* return_value{};
    bool writes_perk_bishou{};
};

inline constexpr SourceKnifeActivation source_knife_activate(
    std::uint16_t item_id) noexcept {
    const bool knife = item_id == 42 || item_id == 43 || item_id == 44 ||
                       item_id == 1406 || item_id == 1407;
    return {knife, knife, knife ? kSourceKnifeReturnValue : nullptr, false};
}

enum class SourceKnifeCorpseKind : std::uint8_t {
    deer_480,
    rare_deer_1000,
    rabbit_617,
    chicken_1223,
    pig_1223,
    wolf_477,
    bear_477,
    human_813,
    human_833
};

// One raw Check_space_inventory(-1, item_id[, third_argument]) call from
// baopi. The source passes a third argument only for Egg 718 (value 1). The
// helper preserves that argument without guessing whether the function treats
// it as count or condition; the caller can hand it to the existing inventory
// transaction.
struct SourceKnifeDrop {
    std::uint16_t item_id{};
    bool has_third_argument{};
    std::int32_t third_argument{};
};

struct SourceKnifeCorpseRule {
    SourceKnifeCorpseKind kind{};
    std::uint16_t corpse_object{};
    const char* required_animation{};  // nullptr: no animation condition
    std::uint16_t leftover_object{};   // 0: source creates no leftover object
    const char* leftover_animation{};  // nullptr: source does not call SetAnimation
    bool leftover_frame_one_after_log{}; // rare deer 481:72 frame=1 after log60
    bool achievement_before_bonus{};   // child event order in the source
    bool achievement_eligible{};       // has SEED_RUN child event
    std::uint16_t bonus_item_id{};     // hunter child Check_space_inventory item
    std::array<SourceKnifeDrop, 3> drops{};
    std::uint8_t drop_count{};
};

#define MINIDAYZ_KNIFE_DROP_ITEM(id) SourceKnifeDrop{(id), false, 0}
#define MINIDAYZ_KNIFE_DROP_ARG(id, arg) SourceKnifeDrop{(id), true, (arg)}

// Exact branch order inside baopi's OR/overlap parent:
//   480, 1000, 617, 1223 (die1 then pig_die1),
//   477 (die1 then bear_die1), 813, 833.
inline constexpr SourceKnifeCorpseRule kSourceKnifeCorpseRules[] = {
    {SourceKnifeCorpseKind::deer_480, 480, nullptr, 481, nullptr, false,
     true, true, 60,
     {MINIDAYZ_KNIFE_DROP_ITEM(60), MINIDAYZ_KNIFE_DROP_ITEM(60),
      MINIDAYZ_KNIFE_DROP_ITEM(714)}, 3},
    {SourceKnifeCorpseKind::rare_deer_1000, 1000, nullptr, 481, nullptr, true,
     false, true, 60,
     {MINIDAYZ_KNIFE_DROP_ITEM(60), MINIDAYZ_KNIFE_DROP_ITEM(60),
      MINIDAYZ_KNIFE_DROP_ITEM(714)}, 3},
    {SourceKnifeCorpseKind::rabbit_617, 617, nullptr, 618, nullptr, false,
     false, true, 71,
     {MINIDAYZ_KNIFE_DROP_ITEM(71)}, 1},
    {SourceKnifeCorpseKind::chicken_1223, 1223, "die1", 1224, nullptr, false,
     false, true, 719,
     {MINIDAYZ_KNIFE_DROP_ITEM(719), MINIDAYZ_KNIFE_DROP_ARG(718, 1)}, 2},
    {SourceKnifeCorpseKind::pig_1223, 1223, "pig_die1", 1224, "pig", false,
     false, true, 60,
     {MINIDAYZ_KNIFE_DROP_ITEM(60)}, 1},
    {SourceKnifeCorpseKind::wolf_477, 477, "die1", 1387, nullptr, false,
     false, true, 780,
     {MINIDAYZ_KNIFE_DROP_ITEM(780)}, 1},
    {SourceKnifeCorpseKind::bear_477, 477, "bear_die1", 1387, "bear", false,
     false, true, 782,
     {MINIDAYZ_KNIFE_DROP_ITEM(782), MINIDAYZ_KNIFE_DROP_ITEM(784)}, 2},
    {SourceKnifeCorpseKind::human_813, 813, nullptr, 0, nullptr, false,
     false, false, 750,
     {MINIDAYZ_KNIFE_DROP_ITEM(750)}, 1},
    {SourceKnifeCorpseKind::human_833, 833, nullptr, 0, nullptr, false,
     false, false, 750,
     {MINIDAYZ_KNIFE_DROP_ITEM(750)}, 1},
};

#undef MINIDAYZ_KNIFE_DROP_ITEM
#undef MINIDAYZ_KNIFE_DROP_ARG

inline constexpr const SourceKnifeCorpseRule* source_knife_rule_for(
    std::uint16_t corpse_object, std::string_view animation) noexcept {
    for (const auto& rule : kSourceKnifeCorpseRules) {
        if (rule.corpse_object != corpse_object) continue;
        if (rule.required_animation == nullptr) return &rule;
        if (animation == rule.required_animation) return &rule;
    }
    return nullptr;
}

inline constexpr bool source_knife_choose_1of2(std::uint32_t draw) noexcept {
    // Same multiply-high choice as the other source choose() helpers:
    // a uint32 draw maps uniformly to index 0 or 1.
    return ((static_cast<std::uint64_t>(draw) * 2u) >> 32) == 0u;
}

struct SourceKnifeSkinInput {
    bool in_vehicle{};
    bool has_corpse{};
    std::uint16_t corpse_object{};
    std::string_view corpse_animation{};
    bool seed_run_is_zero{};
    std::uint8_t perk_hunter{};
    std::uint32_t bonus_random_draw{};
};

enum class SourceKnifeSkinOutcome : std::uint8_t {
    refused_in_vehicle,
    no_corpse,
    skinned
};

using SourceKnifeAddItem = bool (*)(void* context,
                                    const SourceKnifeDrop& drop) noexcept;

struct SourceKnifeSkinResult {
    SourceKnifeSkinOutcome outcome{SourceKnifeSkinOutcome::no_corpse};
    std::int16_t log_code{};
    bool knife_preserved{};
    bool player_var21_locked{};
    bool player_var21_cleared{};
    float cooldown_seconds{};
    float wait_seconds{};
    SourceKnifeCorpseKind kind{};
    std::uint16_t corpse_object{};
    bool corpse_destroyed{};
    std::uint16_t leftover_object{};
    const char* leftover_animation{};
    bool leftover_frame_one_after_log{};
    bool achievement_unlock_called{};
    bool object176_var2_set_one{};
    bool achievement_before_bonus{};
    bool bonus_roll_evaluated{};
    bool bonus_drop_attempted{};
    bool bonus_drop_added{};
    std::uint8_t drop_count{};
    std::uint8_t drops_added{};
    std::uint8_t drops_lost{};
    std::array<SourceKnifeDrop, 4> drops{};
};

// Execute the pure source behavior of baopi. Check_space_inventory return values
// are ignored by the source: failed adds lose the item and play no pickup sound.
// The caller supplies a hook so inventory transactions stay in one place. The
// hook is also called for the hunter bonus item.
inline SourceKnifeSkinResult source_skin_corpse(
    const SourceKnifeSkinInput& input,
    SourceKnifeAddItem add_item = nullptr,
    void* context = nullptr) noexcept {
    SourceKnifeSkinResult result{};
    result.knife_preserved = true;

    // baopi first checks player var45. The item branch has already returned
    // "lol", so the knife stays even when this guard refuses.
    if (input.in_vehicle) {
        result.outcome = SourceKnifeSkinOutcome::refused_in_vehicle;
        result.log_code = kSourceBaopiVehicleLogCode;
        return result;
    }

    const SourceKnifeCorpseRule* rule = input.has_corpse
        ? source_knife_rule_for(input.corpse_object, input.corpse_animation)
        : nullptr;
    if (!rule) {
        result.outcome = SourceKnifeSkinOutcome::no_corpse;
        result.log_code = kSourceBaopiNoCorpseLogCode;
        return result;
    }

    result.outcome = SourceKnifeSkinOutcome::skinned;
    result.log_code = kSourceBaopiSuccessLogCode;
    result.player_var21_locked = true;
    result.player_var21_cleared = true;
    result.cooldown_seconds = kSourceBaopiCooldownSeconds;
    result.wait_seconds = kSourceBaopiWaitSeconds;
    result.kind = rule->kind;
    result.corpse_object = rule->corpse_object;
    result.corpse_destroyed = true;
    result.leftover_object = rule->leftover_object;
    result.leftover_animation = rule->leftover_animation;
    result.leftover_frame_one_after_log = rule->leftover_frame_one_after_log;
    result.achievement_before_bonus = rule->achievement_before_bonus;

    auto attempt = [&](const SourceKnifeDrop& drop) noexcept {
        const std::uint8_t index = result.drop_count++;
        result.drops[index] = drop;
        const bool added = !add_item || add_item(context, drop);
        if (added) {
            ++result.drops_added;
        } else {
            ++result.drops_lost;
        }
        return added;
    };

    // Common successful actions: lock, cooldown, Wait(3), clear lock,
    // SpawnAnotherObject(leftover), drops in source order, destroy corpse,
    // log60, then rare-deer 481 frame1 after the log.
    for (std::uint8_t i = 0; i < rule->drop_count; ++i)
        (void)attempt(rule->drops[i]);

    // Children run after the parent event's actions finish. Only Hunter level 2
    // (global perk_hunter > 1) evaluates choose(1,2). The random condition is
    // short-circuited by the global condition in source order.
    const bool hunter_bonus = input.perk_hunter >
        kSourceBaopiHunterBonusMinimumExclusive;
    if (rule->achievement_before_bonus) {
        if (rule->achievement_eligible &&
            input.seed_run_is_zero ==
                (kSourceBaopiSeedRunRequired == 0)) {
            result.achievement_unlock_called = true;
            result.object176_var2_set_one = true;
        }
        if (hunter_bonus) {
            result.bonus_roll_evaluated = true;
            if (source_knife_choose_1of2(input.bonus_random_draw)) {
                result.bonus_drop_attempted = true;
                result.bonus_drop_added = attempt(
                    SourceKnifeDrop{rule->bonus_item_id, false, 0});
            }
        }
    } else {
        if (hunter_bonus) {
            result.bonus_roll_evaluated = true;
            if (source_knife_choose_1of2(input.bonus_random_draw)) {
                result.bonus_drop_attempted = true;
                result.bonus_drop_added = attempt(
                    SourceKnifeDrop{rule->bonus_item_id, false, 0});
            }
        }
        if (rule->achievement_eligible &&
            input.seed_run_is_zero ==
                (kSourceBaopiSeedRunRequired == 0)) {
            result.achievement_unlock_called = true;
            result.object176_var2_set_one = true;
        }
    }
    return result;
}

} // namespace minidayz::items
