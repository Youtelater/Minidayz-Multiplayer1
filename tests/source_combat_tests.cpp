#include "minidayz/source_combat.hpp"
#include <cassert>
#include <cmath>

using namespace minidayz::items;

int main() {
    // Generated catalog comes from the verified original descriptions.
    assert(kSourceFirearmStatsCount == 81);
    assert(kSourceMeleeStatsCount == 19);
    assert(kSourceCombatAimBindingCount == 81);
    const auto* fnx = source_firearm_stats(151);
    assert(fnx && fnx->damage_min == 21 && fnx->damage_max == 35);
    assert(fnx->spread_max == 20 && fnx->spread_min == 6);
    assert(fnx->aim_speed_x10 == 40 && fnx->recoil_x10 == 90);
    assert(fnx->run_penalty_x10 == 20 && fnx->wear_hundredths == 50);
    assert(fnx->shot_delay_ms == 150);
    const auto* mosin = source_firearm_stats(156);
    assert(mosin && mosin->damage_min == 79 && mosin->damage_max == 131);
    assert(mosin->spread_max == 25 && mosin->spread_min == 3);
    assert(mosin->shot_delay_ms == 1300 && mosin->wear_hundredths == 40);
    const auto* m4 = source_firearm_stats(158);
    assert(m4 && m4->shot_delay_ms == 100); // 600 RPM
    const auto* izh = source_firearm_stats(154);
    assert(izh && izh->spread_max == 30 && izh->spread_min == 13);
    assert(izh->shot_delay_ms == 0 && izh->wear_hundredths == 50);
    const auto* bow = source_firearm_stats(163);
    assert(bow && bow->damage_min == 37 && bow->damage_max == 94);
    // Combined source item (wood axe/shotgun 244 and variant 785) exposes
    // its verified melee block; the description has no ranged wear row.
    assert(source_firearm_stats(244) == nullptr);
    const auto* axe = source_melee_stats(202);
    assert(axe && axe->damage_min == 38 && axe->damage_max == 63);
    assert(axe->crit_percent == 25 && axe->block_percent == 25);
    assert(axe->attack_speed_ms == 1500 && axe->wear_hundredths == 50);
    const auto* knife = source_melee_stats(42);
    assert(knife && knife->attack_speed_ms == 800 && knife->wear_hundredths == 100);
    const auto* combined = source_melee_stats(785);
    assert(combined && combined->damage_min == 38 && combined->damage_max == 63);
    assert(combined->wear_hundredths == 0);
    const auto* torch = source_melee_stats(216);
    assert(torch && torch->wear_hundredths == 0);

    // Aim binding and modifiers use the original aim tables.
    const auto* b151 = source_combat_aim_binding(151);
    assert(b151 && b151->quick && b151->code == 1);
    const auto* b156 = source_combat_aim_binding(156);
    assert(b156 && !b156->quick && b156->code == 2);
    SourceAimModifiers none{};
    const auto aim151 = source_combat_aim_for(151, true, none);
    assert(aim151.source_table_row);
    assert(std::fabs(aim151.parameters.maximum - 20.0f) < 0.001f);
    assert(std::fabs(aim151.parameters.resting - 6.0f) < 0.001f);
    assert(std::fabs(aim151.parameters.recovery - 4.0f) < 0.001f);
    assert(std::fabs(aim151.parameters.per_shot - 9.0f) < 0.001f);
    assert(std::fabs(aim151.parameters.moving - 2.0f) < 0.001f);
    SourceAimModifiers quick_scope{};
    quick_scope.var18 = 1;
    const auto aim151_scope = source_combat_aim_for(151, true, quick_scope);
    assert(std::fabs(aim151_scope.parameters.resting - 4.0f) < 0.001f);
    // Scope 77 sets primary variable 17=2, which reduces resting by 2.
    SourceAimModifiers scope2{};
    scope2.var17 = 2;
    const auto aim156_scope = source_combat_aim_for(156, false, scope2);
    assert(aim156_scope.source_table_row);
    assert(std::fabs(aim156_scope.parameters.resting - 1.0f) < 0.001f);
    // Grip var20=3 applies the source 0.7x recoil branch.
    SourceAimModifiers grip3{};
    grip3.var20 = 3;
    const auto aim156_grip = source_combat_aim_for(156, false, grip3);
    assert(std::fabs(aim156_grip.parameters.per_shot - 14.0f) < 0.001f);
    // Fallback path still uses the description spread fields.
    const auto aim_no_row = source_combat_aim_for(153, false, none);
    assert(!aim_no_row.source_table_row);
    assert(std::fabs(aim_no_row.parameters.maximum - 20.0f) < 0.001f);

    // Dispersion starts at maximum and recovers toward resting; shots add
    // per_shot; moving uses resting + run penalty.
    SourceCombatDispersion dispersion;
    assert(dispersion.update(151, true, 0.0f, false, none));
    assert(std::fabs(dispersion.current() - 20.0f) < 0.001f);
    assert(dispersion.update(151, true, 1.0f, false, none));
    assert(std::fabs(dispersion.current() - 16.0f) < 0.001f);
    assert(dispersion.update(151, true, 3.0f, false, none));
    assert(std::fabs(dispersion.current() - 6.0f) < 0.001f);
    assert(dispersion.update(151, true, 1.0f, true, none));
    assert(std::fabs(dispersion.current() - 8.0f) < 0.001f);
    assert(std::fabs(dispersion.shot_spread(151, true, none) - 8.0f) < 0.001f);
    assert(std::fabs(dispersion.current() - 17.0f) < 0.001f);
    assert(std::fabs(dispersion.shot_spread(151, true, none) - 17.0f) < 0.001f);
    assert(std::fabs(dispersion.current() - 20.0f) < 0.001f); // clamped
    dispersion.clear();
    assert(dispersion.update(156, false, 22.0f, false, none));
    assert(std::fabs(dispersion.current() - 3.0f) < 0.001f);

    // Decoded bullet damage expression and headshot branches.
    assert(source_firearm_base_damage(*fnx, 0.0f) == 21.0f);
    assert(source_firearm_base_damage(*fnx, 0.999f) == 35.0f);
    assert(source_bullet_hit_damage(40.0f, 0.0f, false, 0) == 30.0f);
    assert(source_bullet_hit_damage(40.0f, 0.5f, false, 0) == 40.0f);
    assert(source_bullet_hit_damage(40.0f, 1.0f, false, 0) == 50.0f);
    assert(source_bullet_hit_damage(40.0f, 0.5f, true, 0) == 80.0f);
    assert(source_bullet_hit_damage(40.0f, 0.5f, true, 1) == 80.0f);
    assert(source_bullet_hit_damage(40.0f, 0.5f, true, 2) == 104.0f);
    assert(source_bullet_hit_damage(0.0f, 0.5f, true, 2) == 0.0f);
    assert(source_headshot_chance_percent(0.0f, 0) == 0);
    assert(source_headshot_chance_percent(0.0f, 0, true) == 20);
    assert(source_headshot_chance_percent(0.0f, 1) == 10);
    assert(source_headshot_chance_percent(15.0f, 1) == 25);
    assert(source_headshot_chance_percent(15.0f, 1, true) == 45);
    assert(source_headshot_chance_percent(100.0f, 2) == 100);
    assert(source_headshot_chance_percent(100.0f, 2, true) == 100);
    assert(source_scope_headshot_bonus(744, false, 0, 0) == 15.0f);
    assert(source_scope_headshot_bonus(159, false, 3, 0) == 15.0f);
    assert(source_scope_headshot_bonus(158, false, 1, 0) == 5.0f);
    assert(source_scope_headshot_bonus(158, false, 0, 0) == 0.0f);

    // Melee uses the description's damage, crit chance and weapon speed;
    // source event 8812533622820611 doubles critical damage, Puncher level 1
    // adds 10% crit chance and level 2 adds 30% of the doubled value.
    assert(source_melee_base_damage(*knife, 0.0f) == 15.0f);
    assert(source_melee_base_damage(*knife, 0.5f) == 20.0f);
    const auto normal = source_melee_hit(*knife, 0.5f, 0.14f, 0);
    assert(normal.damage == 40.0f && normal.critical);
    const auto no_crit = source_melee_hit(*knife, 0.5f, 0.15f, 0);
    assert(no_crit.damage == 20.0f && !no_crit.critical);
    const auto puncher1 = source_melee_hit(*knife, 0.5f, 0.20f, 1);
    assert(puncher1.critical && puncher1.damage == 40.0f);
    const auto puncher2 = source_melee_hit(*knife, 0.5f, 0.10f, 2);
    assert(puncher2.critical && puncher2.damage == 52.0f);
    const auto axe_hit = source_melee_hit(*axe, 0.999f, 0.0f, 0);
    assert(axe_hit.critical && axe_hit.damage == 126.0f);

    // Source Mag_reload callers shorten the Wait when gun var19 matches the
    // attachment value: ammo belt (item 83, value 1) or rubber magazine pull
    // (item 89, values 2 and 3). Without the matching attachment the base
    // Wait stays active.
    const auto* m4_rule = source_reload_rule(175, 138);
    assert(m4_rule && m4_rule->seconds == 2.5f && m4_rule->fast_var19 == 3);
    assert(source_reload_seconds(*m4_rule, 0) == 2.5f);
    assert(source_reload_seconds(*m4_rule, 2) == 2.5f);
    assert(source_reload_seconds(*m4_rule, 3) == 1.75f);
    const auto* aks_rule = source_reload_rule(159, 14);
    assert(aks_rule && source_reload_seconds(*aks_rule, 2) == 1.75f);
    assert(source_reload_seconds(*aks_rule, 3) == 2.5f);
    const auto* mosin_rule = source_reload_rule(156, 13);
    assert(mosin_rule && source_reload_seconds(*mosin_rule, 1) == 2.8f);
    assert(source_reload_seconds(*mosin_rule, 0) == 4.0f);
    const auto* fn_rule = source_reload_rule(151, 12);
    assert(fn_rule && fn_rule->fast_var19 == 0);
    assert(source_reload_seconds(*fn_rule, 1) == 2.0f);
    // The spinner timeline uses the shortened Wait and finishes on time.
    SourceReloadTimeline short_timeline;
    unsigned cues = 0;
    const float short_seconds = source_reload_seconds(*m4_rule, 3);
    assert(short_timeline.begin(*m4_rule, false, short_seconds,
        [&](unsigned, unsigned step) { assert(step == cues); ++cues; }));
    short_timeline.update(short_seconds * 0.5f, [&](unsigned, unsigned) { ++cues; });
    assert(cues == 2 && short_timeline.frame() == 9);
    short_timeline.update(short_seconds, [&](unsigned, unsigned) { ++cues; });
    assert(cues == 3 && !short_timeline.busy());
    return 0;
}
