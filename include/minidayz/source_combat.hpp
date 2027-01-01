#pragma once

#include "minidayz/generated/source_combat_catalog.hpp"
#include "minidayz/generated/source_ballistics_catalog.hpp"
#include "minidayz/generated/unity_302_weapon_catalog.hpp"
#include "minidayz/source_combat_aim.hpp"
#include "minidayz/source_weapon_attachment.hpp"
#include "minidayz/unity_302_melee.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace minidayz::items {

// Step 5 combat rules backed by the original data:
//  - weapon spread, aim speed, recoil, run penalty, fire delay and wear come
//    from the verified original item descriptions (build_source_combat_catalog.py);
//  - bullet damage, speed, pellet count, range, headshot class and scope
//    bonuses come from the decoded original firing events and bullet templates
//    (build_source_ballistics_catalog.py);
//  - aim modifiers and the weapon guard table come from source_combat_aim.hpp;
//  - bullet damage uses the decoded hit expression in Bullets_dmg_deal:
//      dmg = floor(bullet var0 + random(-var0/4, +var0/4))
//    headshot doubles dmg; Sharpshooter level 2 then adds 30% (dmg/100*30).
struct SourceCombatAim {
    SourceAimParameters parameters{};
    bool source_table_row{};
};

// Unity 3.0.2 wrappers keep the original generated tables intact for older
// callers while adding Batch 11 weapons 850-879 and the filtered rules
// (removed scope/attachment rows, new aim rows, dynamic capacities).
constexpr const SourceFirearmStats* source_firearm_stats_302(
        std::uint16_t item) noexcept {
    if (const auto* old = source_firearm_stats(item)) return old;
    return unity_302_firearm_stats(item);
}
constexpr const SourceMeleeStats* source_melee_stats_302(
        std::uint16_t item) noexcept {
    if (const auto* old = source_melee_stats(item)) return old;
    return unity_302_melee_stats(item);
}
constexpr const SourceBallisticsRow* source_ballistics_302(
        std::uint16_t item, std::uint16_t ammo = 0) noexcept {
    return unity_302_ballistics(item, ammo);
}
constexpr std::uint8_t source_scope_headshot_bonus_302(
        std::uint16_t item, std::uint8_t scope_var,
        std::uint8_t silencer_var) noexcept {
    return unity_302_scope_headshot_bonus(item, scope_var, silencer_var);
}
inline float source_bullet_range_px_302(std::uint16_t item, bool quick,
                                        std::uint8_t scope_var) noexcept {
    float weapon_r = source_long_range_weapon(item, quick) ||
                     unity_302_long_range_weapon(item, quick) ? 600.0f : 400.0f;
    if (!quick) {
        if (scope_var == 5 || scope_var == 14) weapon_r *= 1.5f;
        else if (scope_var == 12 || scope_var == 13) weapon_r *= 1.75f;
        else if (scope_var == 10) weapon_r *= 1.2f;
        else if ((scope_var == 2 || scope_var == 3 || scope_var == 4) &&
                 (item == 177 || item == 199)) weapon_r *= 1.2f;
        else if (scope_var == 6 || scope_var == 7) weapon_r *= 1.1f;
    }
    return weapon_r + 40.0f;
}

constexpr float source_clamp_aim(float value, float low, float high) noexcept {
    return value < low ? low : (value > high ? high : value);
}

inline SourceCombatAim source_combat_aim_for(std::uint16_t item, bool quick,
        SourceAimModifiers modifiers) noexcept {
    const auto* stats = source_firearm_stats_302(item);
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
    } else if (const auto* unity_binding = unity_302_aim_binding(item);
               unity_binding && unity_binding->code &&
               unity_binding->quick == quick &&
               source_aim_parameters(quick, unity_binding->code, modifiers,
                                     result.parameters)) {
        result.source_table_row = true;
    } else {
        // The description fields are the same five numbers held by the
        // original aim tables. Apply the same decoded modifier order when no
        // exact row guard matched (for example older quick pistols whose
        // final spread differs by one unit).
        result.parameters = aim;
        source_apply_aim_modifiers(quick, modifiers, result.parameters);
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
        const auto* stats = source_firearm_stats_302(item);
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
        if (!source_firearm_stats_302(item)) return 0.0f;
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
    // Source descendant event 344105724413273 tests
    // dispersion_angle == dispersion_default to set bullet var8.
    bool at_resting(std::uint16_t item, bool quick,
                    SourceAimModifiers modifiers) const noexcept {
        if (!initialized_ || item_ != item || quick_ != quick) return false;
        const auto aim = source_combat_aim_for(item, quick, modifiers);
        return std::fabs(angle_ - aim.parameters.resting) < 0.001f;
    }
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

// Decoded Range_less_power (UID 861407724846314 group): bullet var2 starts
// 3 and decreases to 2 at distance >= 100 and to 1 at distance >= 220.
// HS_power is 15/10/5 for classes 3/2/1.
inline std::uint8_t source_bullet_hs_class_for_distance(
        float distance_px) noexcept {
    if (distance_px >= 220.0f) return 1;
    if (distance_px >= 100.0f) return 2;
    return 3;
}

inline std::uint8_t source_hs_power_for_class(std::uint8_t hs_class) noexcept {
    if (hs_class < 1u) hs_class = 1u;
    if (hs_class > 3u) hs_class = 3u;
    return static_cast<std::uint8_t>(hs_class * 5u);
}

// Decoded original HS_power (Bullets_dmg_deal group): the hit roll is
// floor(random(100)) < HS_power + bullet variable 9 (scope bonus).
// Sharpshooter (perk_header > 0) adds 10 to HS_power and the active
// stimulant (perk_ssxs, UID 9820426092173208) adds 20. HS_power comes from
// bullet var2 class 3/2/1 = 15/10/5 after Range_less_power distance checks.
inline std::uint8_t source_headshot_chance_percent(
        float scope_bonus_percent, std::uint8_t sharpshooter_level,
        bool stimulant_active = false, std::uint8_t hs_class = 3) noexcept {
    float chance = static_cast<float>(source_hs_power_for_class(hs_class)) +
                   scope_bonus_percent;
    if (sharpshooter_level >= 1u) chance += 10.0f;
    if (stimulant_active) chance += 20.0f;
    chance = std::max(0.0f, std::min(100.0f, chance));
    return static_cast<std::uint8_t>(std::lround(chance));
}

// Decoded Player_check_targets range rules (UID 6778344140084263):
// weapon_r is 600 for primary categories 2,8,17,18,28,29,37,43,45,50 and
// quick category 16 (item 236); otherwise 400. Scope var17 == 5 gives 1.5x,
// var17 in {2,3,4} on AUG items 177/199 gives 1.2x, var17 in {6,7} gives
// 1.1x. Range_destroy removes player bullets at distance >= weapon_r + 40.
inline float source_bullet_range_px(std::uint16_t item, bool quick,
                                    std::uint8_t scope_var) noexcept {
    float weapon_r = source_long_range_weapon(item, quick) ? 600.0f : 400.0f;
    if (!quick) {
        if (scope_var == 5) weapon_r *= 1.5f;
        else if ((scope_var == 2 || scope_var == 3 || scope_var == 4) &&
                 (item == 177 || item == 199)) weapon_r *= 1.2f;
        else if (scope_var == 6 || scope_var == 7) weapon_r *= 1.1f;
    }
    return weapon_r + 40.0f;
}

struct SourceMeleeHit {
    float damage{};
    bool critical{};
};

// Decoded melee swing (Melee_2_auto): obj204 var0 = P4 category base value
// rolled with the same +/-25% expression as bullets. Knife submenu callbacks
// map items 42/43/44 to P4 8/9/7. Source crit clones hold fixed crit percent
// plus Crit_bonus. Puncher level 1 sets it to 10; Unity 3.0.2 glove
// perk_shoutao {3,5} sets it to 5 (event 692888748279660). Event UID
// 8812533622820611 doubles a critical hit and child UID 6448953256031301
// adds 30% of the doubled value when Puncher level 2 is owned. crit_bonus < 0
// the old Puncher-only rule for existing callers.
inline SourceMeleeHit source_melee_hit(std::uint16_t item,
                                       const SourceMeleeStats& stats,
                                       float damage_unit, float crit_unit,
                                       std::uint8_t puncher_level,
                                       int crit_bonus = -1) noexcept {
    SourceMeleeHit hit{};
    const auto* decoded = source_melee_base(item);
    if (decoded) {
        const float base = static_cast<float>(decoded->base_damage);
        const float clamped = std::max(0.0f, std::min(1.0f, damage_unit));
        const float quarter = base * 0.25f;
        hit.damage = std::max(0.0f,
            std::floor(base + (-quarter + 2.0f * quarter * clamped)));
    } else {
        hit.damage = source_melee_base_damage(stats, damage_unit);
    }
    unsigned chance = stats.crit_percent;
    if (decoded && decoded->crit_percent != 255u)
        chance = decoded->crit_percent;
    if (crit_bonus >= 0)
        chance += static_cast<unsigned>(crit_bonus);
    else if (puncher_level >= 1u)
        chance += 10u;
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
