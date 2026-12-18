#pragma once

#include "minidayz/fractional_wear.hpp"
#include "minidayz/generated/source_wear_catalog.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// This is an ACTION dispatcher, not an event-condition interpreter. The
// original nested Construct group/ancestor/event guards must all have
// succeeded before callers pass source_guards_satisfied=true. No item-name
// approximations, per-frame wear or guessed values are applied.
inline const SourceWearAction* source_wear_action(
    std::uint64_t group_uid,
    std::uint64_t event_uid,
    std::uint64_t action_uid) noexcept {
    for (std::size_t i=0; i<kSourceWearActionCount; ++i) {
        const auto& action=kSourceWearActions[i];
        if (action.group_uid==group_uid &&
            action.event_uid==event_uid &&
            action.action_uid==action_uid &&
            action.branch_uid==0)
            return &action;
    }
    return nullptr;
}

// Cloned source branches can reuse one action UID with different amounts.
// Callers that proved the source branch identity pass its immediate parent
// event UID (for example firearm weapon category 23/52/53).
inline const SourceWearAction* source_wear_action_in_branch(
    std::uint64_t group_uid,
    std::uint64_t event_uid,
    std::uint64_t action_uid,
    std::uint64_t branch_uid) noexcept {
    if (branch_uid == 0) return source_wear_action(
        group_uid,event_uid,action_uid);
    for (std::size_t i=0; i<kSourceWearActionCount; ++i) {
        const auto& action=kSourceWearActions[i];
        if (action.group_uid==group_uid &&
            action.event_uid==event_uid &&
            action.action_uid==action_uid &&
            action.branch_uid==branch_uid)
            return &action;
    }
    return nullptr;
}

enum class SourceWearResultKind : std::uint8_t { none, wear, set_zero };

struct SourceWearEvaluation {
    SourceWearResultKind kind{SourceWearResultKind::none};
    std::uint16_t loss_hundredths{};
};

// Exact source expression evaluation with one consumed random draw.
// fixed: literal source amount; random_floor: floor(random(min,max)) from
// [19,80,[[19,95,[[0,min],[0,max]]]]], with Construct's 32-bit Math.random
// unit interval; set_zero: action 88 sets item condition variable 6 to 0.
inline constexpr SourceWearEvaluation evaluate_source_wear(
    const SourceWearAction& action, bool perk_wxnj_active,
    std::uint32_t random_draw = 0u) noexcept {
    if (action.cancel_when_wxnj_active && perk_wxnj_active)
        return {};
    if (action.kind == SourceWearKind::set_to_zero)
        return {SourceWearResultKind::set_zero, 0};
    if (action.kind == SourceWearKind::fixed)
        return action.loss_hundredths == 0
            ? SourceWearEvaluation{}
            : SourceWearEvaluation{SourceWearResultKind::wear,
                                   action.loss_hundredths};
    if (action.kind == SourceWearKind::random_floor) {
        if (action.max_hundredths <= action.loss_hundredths) return {};
        const double unit =
            static_cast<double>(random_draw) / 4294967296.0;
        const double span = static_cast<double>(
            action.max_hundredths - action.loss_hundredths);
        const auto value = static_cast<std::uint32_t>(
            static_cast<double>(action.loss_hundredths) +
            std::floor(unit * span));
        if (value == 0) return {};
        return {SourceWearResultKind::wear,
                static_cast<std::uint16_t>(value)};
    }
    return {};
}

// Uses fractional hundredths, so original 0.15/0.25/0.5 etc are not rounded
// away. perk_wxnj level one suppresses wear exactly where the source action
// explicitly has the perk_wxnj ternary; elsewhere it is never presumed.
inline bool apply_verified_source_wear(
    std::uint64_t group_uid,
    std::uint64_t event_uid,
    std::uint64_t action_uid,
    bool source_guards_satisfied,
    bool perk_wxnj_active,
    SourceFractionalWear& condition) noexcept {
    if (!source_guards_satisfied) return false;
    const auto* source=source_wear_action(
        group_uid,event_uid,action_uid);
    if (!source || source->kind != SourceWearKind::fixed) return false;
    const auto outcome = evaluate_source_wear(
        *source, perk_wxnj_active, 0u);
    if (outcome.kind != SourceWearResultKind::wear) return false;
    return condition.wear(outcome.loss_hundredths);
}

inline bool apply_verified_source_wear_draw(
    std::uint64_t group_uid,
    std::uint64_t event_uid,
    std::uint64_t action_uid,
    bool source_guards_satisfied,
    bool perk_wxnj_active,
    std::uint32_t random_draw,
    SourceFractionalWear& condition) noexcept {
    if (!source_guards_satisfied) return false;
    const auto* source=source_wear_action(
        group_uid,event_uid,action_uid);
    if (!source) return false;
    const auto outcome = evaluate_source_wear(
        *source, perk_wxnj_active, random_draw);
    if (outcome.kind != SourceWearResultKind::wear) return false;
    return condition.wear(outcome.loss_hundredths);
}

} // namespace minidayz::items
