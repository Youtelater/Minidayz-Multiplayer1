#pragma once

#include "minidayz/generated/source_combat_catalog.hpp"
#include "minidayz/source_combat_aim.hpp"
#include "minidayz/source_weapon_attachment.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace minidayz::items {

// Step 5 combat rules backed by the original data:
//  - weapon damage, spread, aim speed, recoil, run penalty, fire delay and
//    wear come from the verified original item descriptions
//    (build_source_combat_catalog.py);
//  - aim modifiers and the weapon guard table come from source_combat_aim.hpp;
//  - bullet damage uses the decoded hit expression in Bullets_dmg_deal
//    (UID 316279485063072):
//      dmg = floor(bullet_damage + random(-bullet_damage/4,
//                                         bullet_damage/4))
//    headshot doubles dmg; Sharpshooter level 2 then adds 30% (dmg/100*30).
struct SourceCombatAim {
    SourceAimParameters parameters{};
    bool source_table_row{};
};

constexpr float source_clamp_aim(float value, float low, float high) noexcept {
    return value < low ? low : (value > high ? high : value);
}

inline SourceCombatAim source_combat_aim_for(std::uint16_t item, bool quick,
        SourceAimModifiers modifiers) noexcept {
    const auto* stats = source_firearm_stats(item);
    if (!stats) return {};
    SourceAimParameters aim{
        static_cast<float>(stats->spread_max),
        static_cast<float>(stats->spread_min),
        static_cast<float>(stats->aim_speed_x10) / 10.0f,
        static_cast<float>(stats->recoil_x10) / 10.0f,
        static_cast<float>(stats->run_penalty_x10) / 10.0f,
    };
    SourceCombatAim result{};
    const auto* binding = source_combat_aim_binding(item);
    if (binding && binding->code && binding->quick == quick &&
        source_aim_parameters(quick, binding->code, modifiers, result.parameters)) {
        result.source_table_row = true;
    } else {
        // The description fields are the same five numbers held by the
        // original aim tables. Apply the same decoded modifier order when no
        // exact row guard matched (for example older quick pistols whose
        // final spread differs by one unit).
        result.parameters = aim;
        if (quick) {
            if (modifiers.var18 == 1) result.parameters.resting -= 2.0f;
        } else {
            if (modifiers.var18 == 3) {
                result.parameters.resting -= 8.0f;
                result.parameters.maximum -= 8.0f;
            }
            constexpr float reductions[] = {0, 1, 2, 2, 2, 3, 2, 2, 1};
            if (modifiers.var17 < 9)
                result.parameters.resting -= reductions[modifiers.var17];
            if (modifiers.var20 == 3 || modifiers.var20 == 4 ||
                modifiers.var20 == 9 || modifiers.var20 == 10)
                result.parameters.per_shot *= 0.7f;
            if (modifiers.perk_gunjiaojia) result.parameters.per_shot *= 0.2f;
            if (modifiers.var20 == 5 || modifiers.var20 == 6 ||
                modifiers.var20 == 9 || modifiers.var20 == 10)
                result.parameters.recovery *= 1.3f;
        }
    }
    result.parameters.resting = std::max(0.0f, result.parameters.resting);
    result.parameters.maximum = std::max(result.parameters.resting,
                                         result.parameters.maximum);
    result.parameters.per_shot = std::max(0.0f, result.parameters.per_shot);
    result.parameters.moving = std::max(0.0f, result.parameters.moving);
    result.parameters.recovery = std::max(0.1f, result.parameters.recovery);
    return result;
}

// Native 3DS aim interpolation over the original dispersion fields. A shot
// adds per_shot (decoded Firearm shooting action 122). While not firing the
// cone moves toward resting with recovery points per second; moving adds the
// source Run Penalty field to that resting target. Values clamp to maximum.
class SourceCombatDispersion {
public:
    void clear() noexcept {
        item_ = 0;
        quick_ = false;
        angle_ = 0.0f;
        initialized_ = false;
    }
    bool update(std::uint16_t item, bool quick, float dt, bool moving,
                SourceAimModifiers modifiers) noexcept {
        const auto aim = source_combat_aim_for(item, quick, modifiers);
        const auto* stats = source_firearm_stats(item);
        if (!stats) {
            clear();
            return false;
        }
        if (!initialized_ || item_ != item || quick_ != quick) {
            item_ = item;
            quick_ = quick;
            angle_ = aim.parameters.maximum;
            initialized_ = true;
        }
        const float step = std::isfinite(dt) && dt > 0.0f ? dt : 0.0f;
        const float target = moving
            ? std::min(aim.parameters.maximum,
                       aim.parameters.resting + aim.parameters.moving)
            : aim.parameters.resting;
        const float delta = step * aim.parameters.recovery;
        if (angle_ < target) angle_ = std::min(target, angle_ + delta);
        else if (angle_ > target) angle_ = std::max(target, angle_ - delta);
        angle_ = source_clamp_aim(angle_, 0.0f, std::max(
            aim.parameters.maximum, aim.parameters.resting));
        return true;
    }
    float shot_spread(std::uint16_t item, bool quick,
                      SourceAimModifiers modifiers) noexcept {
        const auto aim = source_combat_aim_for(item, quick, modifiers);
        if (!source_firearm_stats(item)) return 0.0f;
        if (!initialized_ || item_ != item || quick_ != quick) {
            item_ = item;
            quick_ = quick;
            angle_ = aim.parameters.maximum;
            initialized_ = true;
        }
        const float spread = source_clamp_aim(
            angle_ < 0.0f ? 0.0f : angle_,
            0.0f, std::max(aim.parameters.maximum, aim.parameters.resting));
        const float maximum = std::max(aim.parameters.maximum,
                                       aim.parameters.resting);
        angle_ = std::min(maximum, spread + aim.parameters.per_shot);
        return spread;
    }
    float current() const noexcept { return angle_; }
private:
    std::uint16_t item_{};
    bool quick_{};
    bool initialized_{};
    float angle_{};
};

inline float source_shot_unit(std::uint32_t draw) noexcept {
    return static_cast<float>(static_cast<double>(draw) / 4294967296.0);
}

inline float source_firearm_base_damage(const SourceFirearmStats& stats,
                                        float unit) noexcept {
    const float clamped = std::max(0.0f, std::min(0.999999f, unit));
    const float span = static_cast<float>(stats.damage_max - stats.damage_min + 1u);
    return static_cast<float>(stats.damage_min) + std::floor(clamped * span);
}

inline float source_melee_base_damage(const SourceMeleeStats& stats,
                                      float unit) noexcept {
    const float clamped = std::max(0.0f, std::min(0.999999f, unit));
    const float span = static_cast<float>(stats.damage_max - stats.damage_min + 1u);
    return static_cast<float>(stats.damage_min) + std::floor(clamped * span);
}

inline float source_bullet_hit_damage(float base_damage, float unit,
                                      bool headshot,
                                      std::uint8_t sharpshooter_level) noexcept {
    if (!std::isfinite(base_damage) || base_damage <= 0.0f) return 0.0f;
    const float clamped = std::max(0.0f, std::min(1.0f, unit));
    const float quarter = base_damage * 0.25f;
    float damage = std::floor(base_damage + (-quarter + 2.0f * quarter * clamped));
    if (damage < 0.0f) damage = 0.0f;
    if (headshot) {
        damage *= 2.0f;
        if (sharpshooter_level >= 2u) {
            damage += (damage / 100.0f) * 30.0f;
        }
    }
    return std::floor(damage);
}

// Decoded original HS_power (Bullets_dmg_deal group): the hit roll is
// floor(random(100)) < HS_power + bullet variable 9 (scope bonus).
// Sharpshooter (perk_header > 0) adds 10 to HS_power and the active
// stimulant (perk_ssxs, UID 9820426092173208) adds 20. The per-bullet caliber
// class base (5/10/15) has no decoded native source class yet, so it stays
// out of the native chance instead of being guessed.
inline std::uint8_t source_headshot_chance_percent(
        float scope_bonus_percent, std::uint8_t sharpshooter_level,
        bool stimulant_active = false) noexcept {
    float chance = scope_bonus_percent;
    if (sharpshooter_level >= 1u) chance += 10.0f;
    if (stimulant_active) chance += 20.0f;
    chance = std::max(0.0f, std::min(100.0f, chance));
    return static_cast<std::uint8_t>(std::lround(chance));
}

// Original scope descriptions: Red Dot / PSO-style sight +5%, 4x optics +15%.
// Item 744 has an integrated scope with the description's +15% headshot row.
inline float source_scope_headshot_bonus(std::uint16_t weapon, bool quick,
                                         std::uint8_t scope_var,
                                         std::uint8_t silencer_var) noexcept {
    (void)silencer_var;
    if (weapon == 744) return 15.0f;
    if (quick || !scope_var) return 0.0f;
    const std::uint16_t scope = source_attached_item(
        weapon, false, 17, scope_var);
    if (!scope) return 0.0f;
    switch (scope) {
    case 76: case 77: return 5.0f;
    case 78: case 79: return 15.0f;
    default: return 0.0f;
    }
}

struct SourceMeleeHit {
    float damage{};
    bool critical{};
};

// Melee descriptions supply crit chance and Puncher (meleeatk) raises it by
// 10% at level 1. Source event UID 8812533622820611 doubles a critical hit
// (action obj204:83 adds var204[0] to itself) and child UID 6448953256031301
// then adds 30% of that doubled value when Puncher level 2 is owned.
inline SourceMeleeHit source_melee_hit(const SourceMeleeStats& stats,
                                       float damage_unit, float crit_unit,
                                       std::uint8_t puncher_level) noexcept {
    SourceMeleeHit hit{};
    hit.damage = source_melee_base_damage(stats, damage_unit);
    unsigned chance = stats.crit_percent;
    if (puncher_level >= 1u) chance += 10u;
    if (chance > 100u) chance = 100u;
    const float clamped = std::max(0.0f, std::min(0.999999f, crit_unit));
    hit.critical = static_cast<unsigned>(std::floor(clamped * 100.0f)) < chance;
    if (hit.critical) {
        hit.damage += hit.damage;
        if (puncher_level >= 2u) {
            hit.damage += std::floor((hit.damage / 100.0f) * 30.0f);
        }
    }
    return hit;
}

} // namespace minidayz::items
