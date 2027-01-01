#!/usr/bin/env python3
"""Verify Step 5 combat catalog and native wiring against source data."""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def verify_original_screen_effects():
    """Re-read the Construct source for grayscale, Hit_effect and 527/591."""
    sys.path.insert(0, str(ROOT / "tools/stage1"))
    from audit_original_world_exhaustive import decode
    project = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = dict(project[6])["Game_events"]

    def walk(nodes):
        for e in nodes if isinstance(nodes, list) else []:
            if isinstance(e, list) and len(e) in (7, 8) and isinstance(e[4], int):
                yield e
                yield from walk(e[7] if len(e) > 7 else [])

    by_uid = {}
    for e in walk(events):
        by_uid.setdefault(e[4], []).append(e)

    def actions(uid):
        return [a for e in by_uid[uid] for a in e[6]]

    def layer_write(action):
        return action[:2] == [-1, 133] and action[5][1:] == [
            [0, [0, 0]], action[5][2]]

    # Update_Stats child: 0 < health < 50 writes Grayscale 50 - health.
    low = by_uid[7751202014703412][0]
    assert [c[9] for c in low[5]] == [
        [[10, 15], [8, 2], [7, [0, 50]]],
        [[10, 15], [8, 4], [7, [0, 0]]]], low[5]
    assert layer_write(low[6][0]) and low[6][0][5] == [
        [1, [2, "Grayscale"]], [0, [0, 0]],
        [0, [5, [0, 50], [21, 181, False, None, 15]]]], low[6]
    assert layer_write(actions(1040284189867764)[0]) and \
        actions(1040284189867764)[0][5][2] == [0, [0, 0]]
    # Hit_effect function: 100, Wait 0.2 s, 0.
    hit_fn = actions(3858777444767401)
    assert layer_write(hit_fn[0]) and hit_fn[0][5][2] == [0, [0, 100]]
    assert hit_fn[1][:2] == [-1, 54] and hit_fn[1][5] == [[0, [1, 0.2]]]
    assert layer_write(hit_fn[2]) and hit_fn[2][5][2] == [0, [0, 0]]
    # Hit branches call Hit_effect, Update_Stats and write Grayscale 50.
    for uid in (908305907388678, 682686209618980, 786774070765635,
                455693047057376):
        assert any(a[:2] == [189, 69] and a[5][0] == [1, [2, "Hit_effect"]]
                   for a in actions(uid)), uid
        assert any(a[:2] == [189, 69] and a[5][0] == [1, [2, "Update_Stats"]]
                   for a in actions(uid)), uid
        assert any(a[:2] == [-1, 133] and a[5][1:] == [
            [0, [0, 0]], [0, [0, 50]]] for a in actions(uid)), uid
    assert any(a[:2] == [189, 69] and a[5][0] == [1, [2, "Hit_effect"]]
               for a in actions(507277126763612))
    # Death writes 0; Start resets Hit_effect to 0.
    for uid in (892927892695847, 614361148276564, 985744813862478):
        assert any(layer_write(a) and a[5][2] == [0, [0, 0]]
                   for a in actions(uid)), uid
    assert any(layer_write(a) and a[5][:2] == [[1, [2, "Hit_effect"]],
                                               [0, [0, 0]]] and
               a[5][2] == [0, [0, 0]]
               for a in actions(8520771380755414))
    # 527 is destroyed on animation finished; 527/591 frame data.
    destroy = actions(6160644876156223)
    assert len(destroy) == 1 and destroy[0][:2] == [527, 109]
    anims = {obj: project[3][obj][7][0] for obj in (523, 524, 527, 591)}
    assert (anims[523][0], anims[523][1], len(anims[523][7])) == (
        "Default", 10, 7)
    assert (anims[527][0], anims[527][1], len(anims[527][7])) == (
        "Default", 24, 3)
    assert (anims[591][0], anims[591][1], len(anims[591][7])) == (
        "a1", 10, 6)
    for uid in (4409896220240209, 422269110892851, 3748289937195899):
        creates = [a[5][0] for a in actions(uid) if a[1] == 73]
        assert [4, 591] in creates and [4, 526] in creates, uid


def main():
    subprocess.run(
        [sys.executable, str(ROOT / "tools/stage2/build_source_combat_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    subprocess.run(
        [sys.executable, str(ROOT / "tools/stage2/build_source_ballistics_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    subprocess.run(
        [sys.executable, str(ROOT / "tools/stage2/build_unity_302_weapon_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    header = (ROOT / "include/minidayz/generated/source_combat_catalog.hpp").read_text()
    for needle in (
            "kSourceFirearmStatsCount = 81",
            "kSourceMeleeStatsCount = 19",
            "kSourceCombatAimBindingCount = 81",
            "{151,21,35,20,6,40,90,20,50,150}",
            "{154,22,188,30,13,10,200,20,50,0}",
            "{156,79,131,25,3,10,200,50,40,1300}",
            "{158,22,38,25,4,15,30,20,20,100}",
            "{163,37,94,25,6,20,0,30,50,0}",
            "{42,15,25,15,5,800,100}",
            "{202,38,63,25,25,1500,50}",
            "{244,38,63,25,25,1500,0}",
            "{785,38,63,25,25,1500,0}",
            "{151,1,true}", "{156,2,false}"):
        if needle not in header:
            raise SystemExit(f"Missing generated combat row: {needle}")
    # Combined source item 244 has no ranged wear row; it stays melee-only.
    if "{244," in header.split("kSourceFirearmStats[]", 1)[1].split("};", 1)[0]:
        raise SystemExit("Item 244 must not carry invented ranged wear")
    ballistics = (ROOT / "include/minidayz/generated/source_ballistics_catalog.hpp").read_text()
    for needle in (
            "kSourceBallisticsCount = 66",
            "kSourceScopeBonusCount = 119",
            "kSourceMeleeBaseCount = 18",
            "{151,0,186,28,600,1,3,true,false}",
            "{154,0,227,30,700,5,3,false,true}",
            "{156,0,188,105,1000,1,3,true,false}",
            "{163,51,394,50,500,1,3,true,false}",
            "{163,52,395,75,550,1,3,true,false}",
            "{164,51,394,50,500,1,3,true,false}",
            "{168,0,563,95,1000,1,3,true,false}",
            "{231,0,563,95,1000,1,3,true,false}",
            "{236,0,188,105,1000,1,3,true,false}",
            "{242,0,1370,340,1000,1,3,true,false}",
            "{243,0,1389,10,400,1,3,false,false}",
            "{244,0,563,95,1000,1,3,true,false}",
            "{156,17,5,25}",
            "{159,17,7,12}",
            "{151,18,1,10}",
            "{187,0,0,5}",
            "{199,0,0,15}",
            "{236,0,0,25}",
            "{42,8,20,255}",
            "{43,9,19,10}",
            "{44,7,21,20}",
            "{204,5,60,255}",
            "kSourceLongRangePrimaryItems[] = {156,157,167,168,185,186,195,231,233,242}",
            "kSourceLongRangeQuickItems[] = {236}"):
        if needle not in ballistics:
            raise SystemExit(f"Missing generated ballistics row: {needle}")
    extra = (ROOT / "include/minidayz/source_combat_extra.hpp").read_text()
    for needle in (
            "SourceGrenadeLauncher",
            "kFragments = 12", "kFragmentDamage = 45.0f",
            "kFragmentSpread = 4", "kFragmentArcDegrees = 90.0f",
            "374139560228209", "780678725173507",
            "SourceRomeroAlt", "kPellets = 5", "kPelletDamage = 30",
            "kPelletSpeed = 700", "875054325568454",
            "SourceFlamethrower", "kWeaponItem = 243",
            "kFuelPackItem = 462", "kFlameBulletObject = 1389",
            "kFuelPerTick = 0.1f", "kStartFuel = 100.0f",
            "kMaxFuel = 200.0f", "kFireDamage = 15.0f",
            "kFireInterval = 0.1f", "135587282793853",
            "SourceRefuelResult", "source_fuel_refuel_once",
            "source_alt_arm_ammo", "272857519327106", "630066337543509",
            "source_fire_mode_action_label", "Full-auto mode",
            "source_fire_mode_submenu_label", "Semi / burst mode",
            "384527002489662",
            "SourceFireModeState", "kBurstSpacingSeconds = 0.05f",
            "663588958587363", "970279700239217", "608318684929814",
            "SourceMeleeSwing", "kWidth = 10.0f", "kHeight = 21.0f",
            "kQuick3gBaseDamage = 40", "kQuick3gCooldownMs = 800.0f",
            "791741637642872",
            "source_player_def_percent", "560999510356077",
            "source_helmet_category", "source_outerwear_category",
            "source_pants_category", "source_vest_category",
            "SourceBipodState", "821158120822186", "489033732785477",
            "105203357334643", "918617200427244", "811521373369041",
            "code == 64 || code == 65",
            "SourceFatigueState", "853359980490513", "938478289326891",
            "944079452724415", "kEveningStart = 1140",
            "kMorningStart = 360", "kMorningEnd = 420",
            "source_fatigue_speed_penalty",
            "kSourceShotParticles", "{523,7,10.0f,true}",
            "{524,7,10.0f,true}", "{526,1,0.0f,false}",
            "source_shell_object", "source_npc_damage_multiplier",
            "865556630856137",
            "kSourceFatigueGrayscale = 20.0f", "source_fatigue_grayscale",
            "source_grayscale_opacity",
            "kSourceLowHealthHealth = 50.0f",
            "kSourceHitGrayscale = 50.0f",
            "kSourceHitEffectValue = 100.0f",
            "kSourceHitEffectSeconds = 0.2f",
            "source_low_health_grayscale",
            "source_screen_grayscale_opacity",
            "SourceScreenEffectState", "7751202014703412",
            "1040284189867764", "3858777444767401",
            "8520771380755414", "6160644876156223",
            "{527,3,24.0f,false}", "{591,6,10.0f,false}",
            "source_shot_particle_lifetime", "source_shot_particle_frame",
            "4409896220240209", "422269110892851", "3748289937195899",
            "SourceBloodBathEvent", "744639604461086", "485413767876191",
            "422434553865245", "2114731591979627", "436554923290527",
            "source_byt_hp_for_level", "524026527516036", "666354997251866",
            "source_npc_radiation_buff", "368947078411327",
            "source_npc_type_damage_factor", "npc_type == 31 ? 0.75f : 1.0f",
            "source_vehicle_engine_prefix", "174413933392514",
            "115496673766182", "228888708525498", "374779095558327",
            "source_perk_cn", "3763965325798157"):
        if needle not in extra:
            raise SystemExit(f"Missing decoded extra combat rule: {needle}")
    runtime = (ROOT / "source/main.cpp").read_text()
    for needle in (
            '#include "minidayz/source_combat.hpp"',
            '#include "minidayz/source_combat_extra.hpp"',
            '#include "minidayz/source_combat_sounds.hpp"',
            "source_firearm_sound_name(item,quick",
            "wall_sweep",
            "npcs_.noise(p.x,p.y,600.0f,true);",
            "source_throwable_.armed()",
            "SourceRomeroAlt::kSpreadMax",
            "kSourceGlCapacity = 8",
            "arm_sound", "throw_sound", "effect_sound",
            "throw_item_",
            "source_combat_update(input,dt);",
            "input.pressed & KEY_ZR",
            "input.pressed & KEY_ZL",
            "input.pressed & KEY_B) (void)try_reload_active();",
            "try_reload_active()",
            "source_stimulant_.active(),hs_class",
            "source_ballistics_302(item,loaded.ammo)",
            "source_bullet_range_px_302(",
            "source_bullet_hs_class_for_distance(hit_distance)",
            "source_dispersion_.at_resting(item,quick,mods)",
            "source_scope_headshot_bonus_302(\n            item,state.scope,state.silencer)",
            "ballistics->pellets",
            "source_melee_hit_with_override(melee_item,stats,",
            "source_melee_arc_contains(dx,dy,facing_angle)",
            "source_try_gl_launcher", "source_gl_obstacles_clear",
            "spawn_source_gl_fragments", "gl_explode",
            "source_try_romero_alt", "SourceRomeroAlt::kPellets",
            "SourceFlamethrower::kWeaponItem",
            "SourceFlamethrower::kFuelPackItem",
            "equipped_backpack()",
            "source_consume_inventory_item(17,1)",
            "source_consume_inventory_item(106,1)",
            "source_fuel_refuel_once",
            "damage_condition_hundredths(can_slot",
            "const auto glove_perk=minidayz::items::source_glove_perk_value(",
            "in.perk_shoutao_2=glove_perk==2u || glove_perk==5u ||",
            "in.perk_xie_3=minidayz::items::source_boot_perk_value(",
            "source_melee_crit_bonus(glove_perk,",
            "quick3g=melee_item==244 || melee_item==785",
            "menu.add(7,mode)",
            "source_melee_swing_seconds_",
            "SourceMeleeSwing::kObject",
            "source_spawn_flame_bullet",
            "SourceFlamethrower::kFireDamage",
            "source_fuel_after_tick", "source_fuel_refuel",
            "KEY_L) && selected_inventory_slot_<0",
            "source_fire_modes_.burst_size",
            "SourceFireModeState::kBurstSpacingSeconds",
            "source_apply_player_hit(false,damage)",
            "npc_ai.on_player_hit",
            "source_player_hit_damage(amount,armor)",
            "source_gl_launcher(firearm)",
            "SourceGrenadeLauncher::kFragments",
            "source_reload_seconds(",
            "consume_loaded_ammo(quick)",
            "damage_quick_pistol_hundredths",
            "source_combat_reset();",
            "mods.perk_gunjiaojia=source_bipod_.active();",
            "source_bipod_.update(step,!quick && firearm!=0,moving,source_perk_cn_,aim_code);",
            "source_fatigue_.tick(source_world_rule_xgzz_,",
            "source_blood_bath_.tick(source_world_rule_xgzz_,",
            "if(!source_blood_bath_.active())",
            "if(++timer>1440u){timer=0; ++source_day_survived_;}",
            "npcs_.set_all_fs_buff(source_terminal_map_fs_);",
            "source_byt_hp_",
            "source_day_survived_",
            "in.perk_pilao_2=source_fatigue_.fatigued();",
            "speed_effects.fatigue_penalty=",
            "source_spawn_shot_particles(loaded.ammo,fx,fy);",
            "source_world_rule_wxnj_",
            "source_fatigue_.reset();",
            "source_screen_effects_.reset();",
            "source_screen_effects_.on_player_hit();",
            "source_screen_effects_.tick(step);",
            "source_screen_effects_.update_stats();",
            "source_screen_effects_.on_player_dead();",
            "source_spawn_ground_impact(sx,sy);",
            "source_shot_particle_frame(",
            "source_pox_clouds_.update(step);",
            "source_spawn_pox_cloud(", "source_pox_clouds_.spawn(",
            "source_pox_clouds_.contains(",
            "source_pox_protection_gear()",
            "in_source_bunker_zone=",
            "world_.source_map_rules().map_cx",
            "source_survival_.bunker_radiation_tick(player_,preview_rules_,",
            "source_pox_in,in_source_bunker_zone,pox_protection.fangfushe)",
            "SourcePoxCloud::kVialNoiseRadius",
            "SourcePoxCloud::kGrenadeNoiseRadius",
            "SourcePoxCloud::kDamage",
            "source_gl_pox_round(loaded.ammo)",
            "source_finish_gl(gl,ix,iy)",
            "BootPage::world_rules",
            "kWorldRulesStartButton"):
        if needle not in runtime:
            raise SystemExit(f"Missing native combat wiring: {needle}")
    pox_header = (ROOT / "include/minidayz/source_pox.hpp").read_text()
    for needle in (
            "kCloudObject = 1444", "kVialBody = 1442", "kVialVisual = 1443",
            "kGrenadeBody = 1445", "kGrenadeVisual = 1446",
            "kVialItem = 793", "kGrenadeItem = 794",
            "kRadius = 115.0f", "kDamage = 4.0f", "kTickSeconds = 1.0f",
            "kFadeInSeconds = 1.0f", "kWaitSeconds = 55.0f",
            "kFadeOutSeconds = 7.0f", "kLifetimeSeconds =",
            "kVialNoiseRadius = 200.0f", "kGrenadeNoiseRadius = 300.0f",
            "pox/pox_smokegrenade_rdg2_active_loop",
            "pox/pox_smokegrenade_rdg2_end_loop",
            "damages_actor"):
        if needle not in pox_header:
            raise SystemExit(f"Missing Pox cloud rule: {needle}")
    throwable_header = (ROOT / "include/minidayz/source_throwable.hpp").read_text()
    for needle in ("kSourcePoxMode = 7", "Kind::pox_vial",
                   "Impact::Type::pox_cloud", "{793, Kind::pox_vial,",
                   "\"gren pin\"", "\"bottle_break_0\""):
        if needle not in throwable_header:
            raise SystemExit(f"Missing Pox throwable wiring: {needle}")
    reload_header = (ROOT / "include/minidayz/source_reload.hpp").read_text()
    for needle in ("{230,794,6,10,2.5f,0.0f,0}",
                   "{234,794,1,8,3.0f,0.0f,0}"):
        if needle not in reload_header:
            raise SystemExit(f"Missing Pox reload row: {needle}")
    if "source_gl_pox_round" not in extra:
        raise SystemExit("Missing Pox GL round helper")
    protection = (ROOT / "include/minidayz/source_chemical_protection.hpp").read_text()
    if "source_pox_protection" not in protection:
        raise SystemExit("Missing fanghuafu Pox protection helper")
    # Construct grayscale is a luminance-mixing layer effect. The native
    # fixed-function grey rectangle turned Hit_effect 100 + Grayscale 50 into
    # an opaque cover over both screens, so no full-screen overlay is drawn.
    if "render_source_grayscale" in runtime:
        raise SystemExit("Flat grayscale rectangle must not cover the screens")
    # Every combat WAV used by the native mappings must be in the ROM filesystem
    # under the source name (the pack uses lowercase bow_1).
    wav_dir = ROOT / "romfs/wav"
    available = {p.name.lower() for p in wav_dir.glob("*.wav")}
    used = (
        "fnx_1", "fnx_2", "colt_1", "colt_2", "magnum_single_1",
        "amph_1", "amph_2", "glock19_single_1", "glock19_single_2",
        "izh_1", "izh_2", "remington_1", "remington_2",
        "mosin_1", "mosin_2", "mosin_3", "sks_close_0", "sks_close_1",
        "m4_single_1", "m4_single_2", "akm_5", "ak74_1", "ak74_2",
        "ak74_3", "l85", "bow_1", "sporter_22", "repeater",
        "svd_single_0", "svd_single_1", "mp5k_single_0", "mp5k_single_1",
        "ump45_single_1", "ump45_single_2", "fn_fal_single_1",
        "fn_fal_single_2", "vss_shot_3", "saiga12",
        "akm_3", "steyraug_shot_0", "steyraug_shot_1", "mac10_1",
        "mac10_2", "pm_shot", "pb_shot_1", "pb_shot_2", "bizon_shot_1",
        "groza_shot_1", "groza_shot_2", "sv98_shot_1", "madsen_shot",
        "an_shot_1", "deagel_1", "deagel_2", "chigur_shot",
        "m16_shot1", "m16_shot2", "vector_1", "vector_2", "vector_3",
        "ovg", "m134", "pkm",
        "empty_click", "punch_swipes_0", "punch_swipes_1",
        "gl_shot", "gl_explode")
    missing = [name for name in used if f"{name}.wav" not in available]
    if missing:
        raise SystemExit("Missing original combat WAV files: " + ", ".join(missing))
    workflow = (ROOT / ".github/workflows/player-tests.yml").read_text()
    if "build_source_combat_catalog.py --check" not in workflow:
        raise SystemExit("Step 5 combat verification missing from CI workflow")
    if "build_source_ballistics_catalog.py --check" not in workflow:
        raise SystemExit("Step 5 ballistics verification missing from CI workflow")
    verify_original_screen_effects()
    print("Step 5 source combat contract OK")


if __name__ == "__main__":
    main()
