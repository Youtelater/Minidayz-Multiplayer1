#include "minidayz/source_combat.hpp"
#include "minidayz/source_combat_extra.hpp"
#include "minidayz/source_combat_sounds.hpp"
#include "minidayz/source_player_altmove.hpp"
#include <cassert>
#include <cmath>
#include <cstring>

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

    // Decoded ballistics catalog from firing events and bullet templates.
    assert(kSourceBallisticsCount == 66);
    assert(kSourceScopeBonusCount == 119);
    assert(kSourceMeleeBaseCount == 18);
    const auto* fnx_bullet = source_ballistics(151);
    assert(fnx_bullet && fnx_bullet->bullet == 186 && fnx_bullet->damage == 28);
    assert(fnx_bullet->speed == 600 && fnx_bullet->pellets == 1);
    assert(fnx_bullet->hs_class == 3 && fnx_bullet->headshot_at_rest);
    const auto* mosin_bullet = source_ballistics(156);
    assert(mosin_bullet && mosin_bullet->bullet == 188 && mosin_bullet->damage == 105);
    assert(mosin_bullet->speed == 1000 && mosin_bullet->hs_class == 3);
    const auto* izh_bullet = source_ballistics(154);
    assert(izh_bullet && izh_bullet->bullet == 227 && izh_bullet->damage == 30);
    assert(izh_bullet->speed == 700 && izh_bullet->pellets == 5);
    assert(!izh_bullet->headshot_at_rest && izh_bullet->var9_rest_neg1);
    const auto* bow_crafted = source_ballistics(163, 51);
    const auto* bow_composite = source_ballistics(163, 52);
    assert(bow_crafted && bow_crafted->bullet == 394 && bow_crafted->damage == 50);
    assert(bow_crafted->speed == 500);
    assert(bow_composite && bow_composite->bullet == 395 && bow_composite->damage == 75);
    assert(bow_composite->speed == 550);
    const auto* svd_bullet = source_ballistics(168);
    assert(svd_bullet && svd_bullet->bullet == 563 && svd_bullet->damage == 95);
    const auto* osv_bullet = source_ballistics(242);
    assert(osv_bullet && osv_bullet->bullet == 1370 && osv_bullet->damage == 340);
    const auto* blaze_bullet = source_ballistics(231);
    assert(blaze_bullet && blaze_bullet->bullet == 563 && blaze_bullet->damage == 95);
    const auto* longhorn_bullet = source_ballistics(236);
    assert(longhorn_bullet && longhorn_bullet->bullet == 188 &&
           longhorn_bullet->damage == 105);
    const auto* romero_bullet = source_ballistics(244);
    assert(romero_bullet && romero_bullet->bullet == 563 &&
           romero_bullet->damage == 95);
    assert(source_ballistics(230) == nullptr); // grenade launcher uses object 947

    // Decoded scope headshot bonus tables (bullet var9).
    assert(source_scope_headshot_bonus(156, 5, 0) == 25);
    assert(source_scope_headshot_bonus(156, 2, 0) == 15);
    assert(source_scope_headshot_bonus(156, 0, 0) == 0);
    assert(source_scope_headshot_bonus(159, 7, 0) == 12);
    assert(source_scope_headshot_bonus(168, 7, 0) == 12);
    assert(source_scope_headshot_bonus(151, 0, 1) == 10);
    assert(source_scope_headshot_bonus(151, 0, 0) == 0);
    assert(source_scope_headshot_bonus(187, 0, 0) == 5);
    assert(source_scope_headshot_bonus(199, 0, 0) == 15);
    assert(source_scope_headshot_bonus(236, 0, 0) == 25);

    // Decoded range and bullet headshot distance class.
    assert(source_bullet_range_px(156, false, 0) == 640.0f);
    assert(source_bullet_range_px(156, false, 5) == 940.0f);
    assert(source_bullet_range_px(177, false, 2) == 520.0f);
    assert(source_bullet_range_px(156, false, 7) == 700.0f);
    assert(source_bullet_range_px(158, false, 0) == 440.0f);
    assert(source_bullet_range_px(236, true, 0) == 640.0f);
    assert(source_bullet_range_px(151, true, 0) == 440.0f);
    assert(source_bullet_hs_class_for_distance(99.0f) == 3);
    assert(source_bullet_hs_class_for_distance(100.0f) == 2);
    assert(source_bullet_hs_class_for_distance(219.0f) == 2);
    assert(source_bullet_hs_class_for_distance(220.0f) == 1);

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
    assert(source_headshot_chance_percent(0.0f, 0, false, 3) == 15);
    assert(source_headshot_chance_percent(0.0f, 0, true, 3) == 35);
    assert(source_headshot_chance_percent(0.0f, 1, false, 3) == 25);
    assert(source_headshot_chance_percent(0.0f, 0, false, 2) == 10);
    assert(source_headshot_chance_percent(0.0f, 0, false, 1) == 5);
    assert(source_headshot_chance_percent(25.0f, 1, false, 2) == 45);
    assert(source_headshot_chance_percent(25.0f, 1, true, 1) == 60);
    assert(source_headshot_chance_percent(100.0f, 2, false, 3) == 100);
    assert(source_headshot_chance_percent(100.0f, 2, true, 1) == 100);

    // Decoded melee swing values (obj204 var0) and source crit guards.
    assert(source_melee_base(42)->base_damage == 20);
    assert(source_melee_base(43)->base_damage == 19);
    assert(source_melee_base(44)->base_damage == 21);
    assert(source_melee_base(43)->crit_percent == 10);
    assert(source_melee_base(44)->crit_percent == 20);
    assert(source_melee_base(202) && source_melee_base(202)->base_damage == 50);
    assert(source_melee_base(204) && source_melee_base(204)->base_damage == 60);
    assert(source_melee_base(209) && source_melee_base(209)->base_damage == 75);
    assert(source_melee_base(208) && source_melee_base(208)->crit_percent == 40);
    assert(source_melee_base_damage(*knife, 0.0f) == 15.0f);
    assert(source_melee_base_damage(*knife, 0.5f) == 20.0f);
    const auto normal = source_melee_hit(42, *knife, 0.5f, 0.14f, 0);
    assert(normal.damage == 40.0f && normal.critical);
    const auto no_crit = source_melee_hit(42, *knife, 0.5f, 0.15f, 0);
    assert(no_crit.damage == 20.0f && !no_crit.critical);
    const auto puncher1 = source_melee_hit(42, *knife, 0.5f, 0.20f, 1);
    assert(puncher1.critical && puncher1.damage == 40.0f);
    const auto puncher2 = source_melee_hit(42, *knife, 0.5f, 0.10f, 2);
    assert(puncher2.critical && puncher2.damage == 52.0f);
    const auto axe_hit = source_melee_hit(202, *axe, 0.999f, 0.0f, 0);
    assert(axe_hit.critical && axe_hit.damage == 124.0f);
    const auto* army = source_melee_stats(43);
    assert(army != nullptr);
    const auto army_hit = source_melee_hit(43, *army, 0.0f, 0.05f, 0);
    assert(army_hit.critical && army_hit.damage == 28.0f);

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

    // DecodedStep 5 extras: GL object 947, Romero alt, flamethrower, fire
    // modes, melee object 204 arc and Player_get_hit.
    assert(source_gl_launcher(230) && source_gl_launcher(234));
    assert(!source_gl_launcher(184) && source_gl_alt_weapon(184));
    assert(source_romero_alt_weapon(244) && source_romero_alt_weapon(785));
    assert(source_gl_ammo(230) == 105 && source_gl_ammo(234) == 105);
    assert(source_gl_pox_round(794) && !source_gl_pox_round(105));
    assert(SourceGrenadeLauncher::kPoxObject == 1445);
    assert(SourceGrenadeLauncher::kPoxVisualObject == 1446);
    assert(SourceGrenadeLauncher::kPoxAmmo == 794);
    assert(SourceGrenadeLauncher::kObject == 947);
    assert(SourceGrenadeLauncher::kSpeed == 350.0f);
    assert(SourceGrenadeLauncher::kFragments == 12);
    assert(SourceGrenadeLauncher::kFragmentDamage == 45.0f);
    assert(SourceGrenadeLauncher::kFragmentSpread == 4);
    assert(SourceGrenadeLauncher::kFragmentArcDegrees == 90.0f);
    assert(SourceRomeroAlt::kPellets == 5);
    assert(SourceRomeroAlt::kPelletDamage == 30);
    assert(SourceRomeroAlt::kPelletSpeed == 700);

    assert(source_weapon_needs_fuel_pack(243));
    assert(std::fabs(source_fuel_after_tick(0.25f) - 0.15f) < 0.0001f);
    assert(source_fuel_after_tick(0.05f) == 0.0f);
    assert(std::fabs(source_fuel_refuel(100.0f, 25.0f) - 125.0f) < 0.001f);
    assert(source_fuel_refuel(180.0f, 25.0f) == 200.0f);
    assert(source_fuel_refuel(195.0f, 10.0f) == 200.0f);
    assert(std::fabs(source_fuel_refuel(190.0f, 5.0f) - 195.0f) < 0.001f);
    assert(source_fuel_refuel(200.0f, 25.0f) == 200.0f);
    // Gasoline Can 53 keeps its remainder; one pour is min(can, 25, room).
    const auto pour_full = source_fuel_refuel_once(100.0f, 100.0f);
    assert(pour_full.fuel == 125.0f && pour_full.can_fuel == 75.0f &&
           pour_full.poured == 25.0f);
    const auto pour_part = source_fuel_refuel_once(190.0f, 100.0f);
    assert(pour_part.fuel == 200.0f && pour_part.can_fuel == 90.0f &&
           pour_part.poured == 10.0f);
    const auto pour_last = source_fuel_refuel_once(100.0f, 10.0f);
    assert(pour_last.fuel == 110.0f && pour_last.can_fuel == 0.0f &&
           pour_last.poured == 10.0f);
    const auto pour_empty = source_fuel_refuel_once(100.0f, 0.0f);
    assert(pour_empty.fuel == 100.0f && pour_empty.poured == 0.0f);
    assert(source_alt_arm_ammo(184) == 106);
    assert(source_alt_arm_ammo(244) == 17 && source_alt_arm_ammo(785) == 17);
    assert(source_alt_arm_ammo(0) == 0 && source_alt_arm_ammo(230) == 0);

    SourceFireModeState modes;
    assert(modes.burst_size(188, 5) == 1);
    assert(modes.toggle(188) && modes.is_auto(188));
    assert(modes.burst_size(188, 5) == 2);
    assert(modes.burst_size(188, 1) == 1);
    assert(modes.toggle(191) && modes.burst_size(191, 5) == 3);
    assert(modes.burst_size(191, 2) == 2 && modes.burst_size(191, 1) == 1);
    assert(modes.toggle(232) && modes.burst_size(232, 3) == 3);
    assert(!modes.toggle(151));
    assert(SourceFireModeState::kBurstSpacingSeconds == 0.05f);
    modes.clear();
    assert(!modes.is_auto(188) && !modes.is_auto(191) && !modes.is_auto(232));
    assert(std::strcmp(source_fire_mode_action_label(188, false),
                       "Full-auto mode") == 0);
    assert(std::strcmp(source_fire_mode_action_label(188, true),
                       "Semi / burst mode") == 0);
    assert(source_fire_mode_action_label(151, true) == nullptr);
    // Unity 3.0.2 removes the "moshi" row from weapon Call_sub_menu.
    assert(source_fire_mode_submenu_label(188, false) == nullptr);
    assert(source_fire_mode_submenu_label(188, true) == nullptr);
    assert(source_fire_mode_submenu_label(191, false) == nullptr);
    assert(source_fire_mode_submenu_label(232, true) == nullptr);
    assert(source_fire_mode_submenu_label(151, true) == nullptr);
    SourcePlayerHitInput gloves{};
    assert(source_player_def_percent(gloves) == 0);
    gloves.perk_shoutao_2 = true;
    assert(source_player_def_percent(gloves) == 5);
    gloves.perk_xie_3 = true;
    assert(source_player_def_percent(gloves) == 10);
    gloves.perk_shoutao_2 = false;
    assert(source_player_def_percent(gloves) == 5);
    // Unity 3.0.2 glove crit event 692888748279660: perk_shoutao {3,5}
    // sets Crit_bonus=5 after Puncher's 10.
    static_assert(source_melee_crit_bonus(3, 0) == 5u);
    static_assert(source_melee_crit_bonus(5, 1) == 5u);
    static_assert(source_melee_crit_bonus(2, 1) == 10u);
    static_assert(source_melee_crit_bonus(0, 0) == 0u);
    {
        const auto* knife_crit = source_melee_stats(42);
        assert(knife_crit != nullptr);
        const auto glove_hit = source_melee_hit(42, *knife_crit, 0.5f,
            0.22f, 1, static_cast<int>(source_melee_crit_bonus(5, 1)));
        assert(!glove_hit.critical); // knife 15 + gloves 5 = 20 < 22
        const auto glove_low = source_melee_hit(42, *knife_crit, 0.5f,
            0.18f, 1, static_cast<int>(source_melee_crit_bonus(5, 1)));
        assert(glove_low.critical); // 20 > 18
        const auto no_glove_hit = source_melee_hit(42, *knife_crit, 0.5f,
            0.22f, 1, static_cast<int>(source_melee_crit_bonus(0, 1)));
        assert(no_glove_hit.critical); // knife 15 + Puncher 10 = 25 > 22
    }

    assert(source_melee_arc_contains(40.0f, 0.0f, 0.0f));
    assert(!source_melee_arc_contains(40.0f, 18.0f, 0.0f));
    assert(!source_melee_arc_contains(-40.0f, 0.0f, 0.0f));
    assert(source_melee_arc_contains(0.0f, 40.0f, 1.5707963f));
    assert(!source_melee_arc_contains(18.0f, 40.0f, 1.5707963f));
    static_assert(SourceMeleeSwing::kQuick3gBaseDamage == 40);
    static_assert(SourceMeleeSwing::kQuick3gCooldownMs == 800.0f);
    assert(source_melee_base_override(244) == 40);
    assert(source_melee_base_override(0) == 10);
    const auto quick_hit = source_melee_hit_with_override(
        244, source_melee_stats(244), 0.5f, 0.9f, 0);
    assert(quick_hit.damage == 40.0f && !quick_hit.critical);
    const auto fist_hit = source_melee_hit_with_override(
        0, nullptr, 0.5f, 0.0f, 2);
    assert(fist_hit.damage == 10.0f && !fist_hit.critical);
    const auto torch_hit = source_melee_hit_with_override(
        216, source_melee_stats(216), 0.5f, 0.0f, 0);
    assert(torch_hit.damage == 10.0f);

    assert(source_helmet_category(259) == 3);
    assert(source_outerwear_category(355) == 10);
    assert(source_pants_category(306) == 7);
    assert(source_vest_category(402) == 2);
    assert(source_helmet_category(278) == 36);
    assert(source_helmet_category(297) == 51);
    assert(source_helmet_category(875) == 62);
    assert(source_helmet_category(876) == 63);
    assert(source_vest_category(416) == 17);
    {
        SourcePlayerHitInput armor_in{};
        armor_in.helmet_category = 31;
        assert(source_player_def_percent(armor_in) == 5);
        armor_in.helmet_category = 38;
        assert(source_player_def_percent(armor_in) == 5);
        armor_in.helmet_category = 58;
        assert(source_player_def_percent(armor_in) == 5);
        armor_in.helmet_category = 61;
        assert(source_player_def_percent(armor_in) == 8);
        armor_in.helmet_category = 62;
        assert(source_player_def_percent(armor_in) == 9);
        armor_in.helmet_category = 48;
        assert(source_player_def_percent(armor_in) == 10);
        armor_in.helmet_category = 63;
        assert(source_player_def_percent(armor_in) == 10);
        armor_in.helmet_category = 59;
        assert(source_player_def_percent(armor_in) == 12);
        armor_in.helmet_category = 60;
        assert(source_player_def_percent(armor_in) == 12);
        armor_in.helmet_category = 0;
        armor_in.vest_category = 17;
        assert(source_player_def_percent(armor_in) == 10);
    }
    minidayz::PlayerArmorProtection armor{};
    armor.helmet = 2; armor.outerwear = 3; armor.vest = 4; armor.pants = 1;
    assert(source_player_hit_damage(10.0f, armor) == 2.0f);
    assert(source_player_hit_damage(11.0f, armor) == 1.0f);
    assert(source_player_hit_damage(20.0f, armor) == 10.0f);
    assert(source_player_hit_damage(0.0f, armor) == 0.0f);
    SourcePlayerHitInput hit_in{};
    hit_in.bullet = true;
    hit_in.outerwear_category = 10;
    hit_in.perk_ssxs_1 = true;
    assert(source_player_def_percent(hit_in) == 0);
    hit_in = SourcePlayerHitInput{};
    hit_in.helmet_category = 3;
    hit_in.outerwear_category = 10;
    hit_in.pants_category = 8;
    hit_in.vest_category = 9;
    hit_in.active_melee_category = 5;
    hit_in.perk_meleedef = 2;
    hit_in.perk_ssxs_1 = true;
    hit_in.perk_shoutao_2 = true;
    hit_in.has_item_1024 = true;
    hit_in.perk_pilao_2 = true;
    assert(source_player_def_percent(hit_in) == 100);
    hit_in.quick_category_18 = true;
    hit_in.active_melee_category = 0;
    assert(source_player_def_percent(hit_in) == 95);
    hit_in.quick_category_18 = false;
    hit_in.active_melee_category = 19;
    hit_in.perk_dianju = true;
    assert(source_player_def_percent(hit_in) == 115);
    SourcePlayerHitInput bayonet_def{};
    const int base_def = source_player_def_percent(bayonet_def);
    bayonet_def.bayonet_attached = true;
    assert(source_player_def_percent(bayonet_def) == base_def + 10);
    assert(!source_player_hit_lands(0, 0.0f));
    assert(source_player_hit_lands(0, 0.1f));
    assert(!source_player_hit_lands(30, 29.9f));
    assert(source_player_hit_lands(30, 30.1f));

    // perk_gunjiaojia bipod: stand four 1 s ticks on supported aim codes.
    SourceBipodState bipod;
    assert(source_bipod_aim_code(22) && source_bipod_aim_code(53));
    assert(source_bipod_aim_code(64) && source_bipod_aim_code(65));
    assert(!source_bipod_aim_code(2) && !source_bipod_aim_code(0));
    bipod.update(1.0f, true, false, false, 22);
    assert(bipod.timer() == 1 && !bipod.active());
    bipod.update(3.0f, true, false, false, 22);
    assert(bipod.active() && bipod.timer() == 0);
    bipod.update(0.05f, true, true, false, 22);
    assert(!bipod.active());
    bipod.update(0.95f, true, false, false, 22);
    assert(bipod.timer() == 1);
    bipod.update(3.0f, true, false, false, 22);
    assert(bipod.active());
    bipod.update(0.01f, true, false, false, 2);
    assert(!bipod.active() && bipod.timer() == 0);
    SourceBipodState unsupported;
    unsupported.update(4.0f, true, false, false, 2);
    assert(!unsupported.active());

    // perk_pilao fatigue from World Rule: Blood Bath and Timer_ALL.
    SourceFatigueState fatigue;
    fatigue.tick(true, 1139);
    assert(fatigue.level() == 0);
    fatigue.tick(true, 1140);
    assert(fatigue.level() == 1 && !fatigue.fatigued());
    fatigue.tick(true, 359);
    assert(fatigue.level() == 1);
    fatigue.tick(true, 360);
    assert(fatigue.level() == 2 && fatigue.fatigued());
    assert(source_fatigue_speed_penalty(fatigue.level()) == 10.0f);
    fatigue.reset();
    fatigue.tick(false, 1140);
    fatigue.tick(false, 360);
    assert(fatigue.level() == 0);
    minidayz::stage1::SourcePlayerAltMoveModifiers fatigue_speed{};
    fatigue_speed.fatigue_penalty = 10.0f;
    assert(std::fabs(minidayz::stage1::source_player_altmove_max_speed(
        fatigue_speed) - 90.0f) < 0.001f);

    // Shell 523/524 and muzzle dust 526 particle metadata.
    assert(kSourceShotParticles[0].object == 523 &&
           kSourceShotParticles[0].frames == 7 &&
           kSourceShotParticles[0].frames_per_second == 10.0f);
    assert(kSourceShotParticles[1].object == 524 &&
           kSourceShotParticles[1].frames == 7);
    assert(kSourceShotParticles[2].object == 526 &&
           kSourceShotParticles[2].frames == 1);
    assert(source_shell_object(17) == 524);
    assert(source_shell_object(101) == 523);

    // NPC_get_damage body: event 865556630856137 scales family 1062 (all
    // six walker bodies) and 716/849/934 by byt_hp; fs_buff active uses
    // 0.5x, fs_buff inactive uses full byt_hp (branches 392876742857508 /
    // 491742047374310).
    for (const std::uint16_t walker : {600u, 206u, 582u, 583u, 586u, 587u}) {
        assert(source_npc_damage_family(walker) == 1062u);
        assert(source_npc_damage_multiplier(walker, false, 2.0f).multiplier == 2.0f);
        assert(source_npc_damage_multiplier(walker, true, 2.0f).multiplier == 1.0f);
    }
    assert(source_npc_damage_multiplier(1062, true, 2.0f).multiplier == 1.0f);
    assert(source_npc_damage_multiplier(1062, false, 2.0f).multiplier == 2.0f);
    assert(source_npc_damage_multiplier(716, true, 1.5f).multiplier == 0.75f);
    assert(source_npc_damage_multiplier(849, false, 1.5f).multiplier == 1.5f);
    assert(source_npc_damage_multiplier(934, true, 3.0f).multiplier == 1.5f);
    assert(source_npc_damage_multiplier(9999, false, 3.0f).multiplier == 1.0f);
    // Unity 3.0.2: 1062.var3 == 31 adds a 0.75x damage factor.
    assert(source_npc_type_damage_factor(31) == 0.75f);
    assert(source_npc_type_damage_factor(30) == 1.0f);
    assert(source_npc_damage_multiplier(1062, false, 2.0f, 31).multiplier == 1.5f);
    assert(source_npc_damage_multiplier(1062, true, 2.0f, 31).multiplier == 0.75f);
    assert(source_npc_damage_multiplier(716, false, 2.0f, 31).multiplier == 2.0f);
    assert(source_npc_damage_multiplier(1062, false, 2.0f, 30).multiplier == 2.0f);

    // Every generated firearm has a firing-event sound except the three
    // special launchers/flamethrower with dedicated paths; aliases resolve.
    for (std::uint16_t item = 151; item <= 246; ++item) {
        if (!source_firearm_stats(item)) continue;
        const char* sound = source_firearm_sound_name(item, false, 0);
        if (item == 230 || item == 234 || item == 243) {
            assert(sound == nullptr);
        } else {
            assert(sound != nullptr);
        }
    }
    assert(std::strcmp(source_firearm_sound_name(177, false, 0),
                       "steyraug_shot_0") == 0);
    assert(std::strcmp(source_firearm_sound_name(179, false, 1),
                       "mac10_2") == 0);
    assert(std::strcmp(source_firearm_sound_name(180, false, 0),
                       "repeater") == 0);
    assert(std::strcmp(source_firearm_sound_name(161, false, 0),
                       "ak74_3") == 0);
    assert(std::strcmp(source_firearm_sound_name(730, false, 0),
                       "fnx_1") == 0);
    assert(std::strcmp(source_firearm_sound_name(745, false, 0),
                       "mac10_1") == 0);
    assert(std::strcmp(source_firearm_sound_name(785, false, 0),
                       "mosin_1") == 0);

    // Romero alternate spread/recoil/wear constants from the verified item
    // description and event 875054325568454.
    assert(SourceRomeroAlt::kSpreadMax == 25.0f);
    assert(SourceRomeroAlt::kSpreadMin == 12.0f);
    assert(SourceRomeroAlt::kAimSpeed == 3.0f);
    assert(SourceRomeroAlt::kRecoilPerShot == 10.0f);
    assert(SourceRomeroAlt::kRunPenalty == 2.0f);
    assert(SourceRomeroAlt::kWearHundredths == 25.0f);

    // Grayscale 20 while fatigued (944079452724415).
    assert(source_fatigue_grayscale(0) == 0.0f);
    assert(source_fatigue_grayscale(1) == 0.0f);
    assert(source_fatigue_grayscale(2) == 20.0f);
    assert(std::fabs(source_grayscale_opacity(20.0f) - 0.2f) < 0.0001f);
    assert(source_grayscale_opacity(0.0f) == 0.0f);
    assert(source_grayscale_opacity(150.0f) == 1.0f);

    // Low-health Grayscale = 50 - health (Update_Stats 7751202014703412,
    // Else 1040284189867764); hit Grayscale 50 and Hit_effect 100 for 0.2 s
    // (3858777444767401); hit flash ends at the next Update_Stats (5 s).
    assert(source_low_health_grayscale(0.0f) == 0.0f);
    assert(source_low_health_grayscale(1.0f) == 49.0f);
    assert(source_low_health_grayscale(25.0f) == 25.0f);
    assert(source_low_health_grayscale(49.5f) == 0.5f);
    assert(source_low_health_grayscale(50.0f) == 0.0f);
    assert(source_low_health_grayscale(80.0f) == 0.0f);
    assert(std::fabs(source_screen_grayscale_opacity(50.0f, 100.0f) -
                     1.0f) < 0.0001f);
    assert(std::fabs(source_screen_grayscale_opacity(50.0f, 0.0f) -
                     0.5f) < 0.0001f);
    assert(source_screen_grayscale_opacity(0.0f, 0.0f) == 0.0f);
    SourceScreenEffectState screen;
    screen.reset();
    assert(screen.grayscale_value(true, 100.0f, 2) == 20.0f);
    assert(screen.grayscale_value(true, 25.0f, 0) == 25.0f);
    assert(screen.grayscale_value(true, 25.0f, 2) == 25.0f);
    assert(screen.grayscale_value(false, 25.0f, 2) == 0.0f);
    assert(screen.hit_effect_value() == 0.0f);
    screen.on_player_hit();
    assert(screen.grayscale_value(true, 100.0f, 0) == 50.0f);
    assert(screen.hit_effect_value() == 100.0f);
    screen.tick(0.1f);
    assert(screen.hit_effect_value() == 100.0f);
    screen.tick(0.11f);
    assert(screen.hit_effect_value() == 0.0f);
    assert(screen.grayscale_value(true, 100.0f, 0) == 50.0f);
    screen.update_stats();
    assert(screen.grayscale_value(true, 100.0f, 0) == 0.0f);
    screen.on_player_hit();
    screen.on_player_dead();
    assert(screen.grayscale_value(false, 100.0f, 0) == 0.0f);
    screen.reset();
    screen.on_player_hit();
    screen.tick(1.0f);
    assert(screen.hit_effect_value() == 0.0f && screen.hit_grayscale());
    screen.update_stats();
    assert(!screen.hit_grayscale());

    // Muzzle flash 527 (3 frames at 24 fps) and ground hit 591 (6 at 10 fps).
    assert(kSourceShotParticles[3].object == 527 &&
           kSourceShotParticles[3].frames == 3 &&
           kSourceShotParticles[3].frames_per_second == 24.0f);
    assert(kSourceShotParticles[4].object == 591 &&
           kSourceShotParticles[4].frames == 6 &&
           kSourceShotParticles[4].frames_per_second == 10.0f);
    assert(std::fabs(source_shot_particle_lifetime(527) - 0.125f) < 0.0001f);
    assert(std::fabs(source_shot_particle_lifetime(591) - 0.6f) < 0.0001f);
    assert(std::fabs(source_shot_particle_lifetime(523) - 0.7f) < 0.0001f);
    assert(source_shot_particle_frame(527, 0.0f) == 0u);
    assert(source_shot_particle_frame(527, 0.05f) == 1u);
    assert(source_shot_particle_frame(527, 0.09f) == 2u);
    assert(source_shot_particle_frame(527, 5.0f) == 2u);
    assert(source_shot_particle_frame(591, 0.25f) == 2u);
    assert(source_shot_particle_frame(526, 0.25f) == 0u);

    // Weekly Blood Bath event perk_xieyue (744639604461086/485413767876191).
    SourceBloodBathEvent blood_bath;
    blood_bath.tick(true, 1139, 0);
    assert(!blood_bath.active());
    blood_bath.tick(true, 1140, 0);
    assert(blood_bath.active() && blood_bath.vow_day() == 0);
    blood_bath.tick(true, 1080, 0);
    assert(blood_bath.active());
    blood_bath.tick(true, 359, 1);
    assert(blood_bath.active());
    // 485413767876191 clears inside 360..1079 without checking perk_xgzz.
    blood_bath.tick(false, 360, 1);
    assert(!blood_bath.active() && blood_bath.vow_day() == 8);
    blood_bath.tick(true, 1140, 7);
    assert(!blood_bath.active());
    blood_bath.tick(true, 1140, 8);
    assert(blood_bath.active());
    blood_bath.tick(true, 360, 9);
    assert(!blood_bath.active() && blood_bath.vow_day() == 16);
    blood_bath.tick(false, 1140, 16);
    assert(!blood_bath.active());
    blood_bath.reset();
    assert(!blood_bath.active() && blood_bath.vow_day() == 0);

    // perk_byt byt_hp and map_fs radiation buff objects.
    assert(source_byt_hp_for_level(false, 2) == 1.0f);
    assert(source_byt_hp_for_level(true, 1) == 1.0f);
    assert(std::fabs(source_byt_hp_for_level(true, 2) - 0.666f) < 0.0001f);
    assert(source_byt_hp_for_level(true, 4) == 0.5f);
    assert(source_npc_radiation_buff(716));
    assert(source_npc_radiation_buff(1222));
    assert(!source_npc_radiation_buff(206));

    // Vehicle 1067 occupancy and perk_cn decode.
    assert(kSourceVehicleObject == 1067);
    assert(source_perk_cn(true) && !source_perk_cn(false));
    assert(source_vehicle_enter_distance(29.9f));
    assert(!source_vehicle_enter_distance(30.0f));
    assert(std::strcmp(source_vehicle_engine_prefix(1), "uaz_engine_") == 0);
    assert(std::strcmp(source_vehicle_engine_prefix(2), "volga_engine_") == 0);
    assert(std::strcmp(source_vehicle_engine_prefix(3), "hammer_engine_") == 0);
    assert(std::strcmp(source_vehicle_engine_prefix(4), "uaz_engine_") == 0);
    assert(std::strcmp(source_vehicle_engine_prefix(5), "hammer_engine_") == 0);
    assert(source_vehicle_engine_prefix(0) == nullptr);
    assert(source_drivable_vehicle(4) && !source_drivable_vehicle(0));
    return 0;
}
