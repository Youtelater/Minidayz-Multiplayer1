#!/usr/bin/env python3
"""Verify Unity 3.0.2 Batch 11-12 weapon, ammo and rule catalog wiring."""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
JSON_PATH = ROOT / "data/stage1/unity_302_weapon_catalog.json"
HEADER_PATH = ROOT / "include/minidayz/generated/unity_302_weapon_catalog.hpp"
MISSING_WAVS = {
    "qbz95",
    "sv98_shot_1_suppressed",
    "sv98_shot_2_suppressed",
    "scar_shot_1", "scar_shot_2", "scar_shot_3", "scar_shot_4",
    "scar_sup_1", "scar_sup_2", "scar_sup_3", "scar_sup_4",
    "spear_shot_1", "spear_sup_1",
    "m70_suppressed_shot0", "m70_suppressed_shot1",
}


def main():
    subprocess.run(
        [sys.executable,
         str(ROOT / "tools/stage2/build_unity_302_weapon_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    data = json.loads(JSON_PATH.read_text())
    assert len(data["firearms"]) == 21
    assert len(data["ammo"]) == 2
    assert {row["item"] for row in data["ammo"]} == {854, 855}
    assert len(data["ballistics"]) == 87
    assert len(data["scope_bonus"]) == 411
    assert len(data["aim_rows"]) == 21
    assert len(data["aim_bindings"]) == 21
    assert data["long_range_weapons"] == [249, 850, 856, 857, 858, 859, 860]
    assert len(data["reload_rules"]) == 20
    assert len(data["dynamic_capacities"]) == 1
    assert len(data["attachment_rules"]) == 866
    assert len(data["attachment_removals"]) == 7
    assert len(data["drum_conversions"]) == 3
    assert len(data["sounds"]) == 21
    assert data["firearms"][0]["item"] == 247
    assert {row["item"] for row in data["firearms"]} == {
        247, 248, 249, 850, 851, 852, 853, 856, 857, 858, 859, 860,
        861, 862, 863, 864, 865, 877, 878, 879, 1410,
    }
    assert not any(row["weapon"] == 861 for row in data["reload_rules"])
    assert next(row for row in data["ballistics"]
                if row["item"] == 187)["damage"] == 75
    assert all(row["item"] < 880 or row["item"] in (187, 850, 1410)
               for row in data["ballistics"])
    removals = {(row["item"], row["weapon"], row["variable"], row["value"])
                for row in data["attachment_removals"]}
    assert len(removals) == 7 and all(r[0] == 98 and r[2:] == (17, 5)
                                      for r in removals)
    rules = {(row["item"], row["weapon"], row["variable"], row["value"])
             for row in data["attachment_rules"]}
    assert (704, 851, 19, 4) in rules
    assert (866, 159, 18, 4) in rules and (866, 863, 18, 4) in rules
    assert (867, 858, 18, 12) in rules and (867, 860, 18, 12) in rules
    for item in (149, 797, 798, 809, 810, 811, 816, 817, 818, 819, 820,
                 812, 813, 814, 815, 1395, 1397, 1406, 1407):
        assert any(row["item"] == item for row in data["attachment_rules"])
    assert (98, 158, 17, 5) in rules
    assert (98, 247, 17, 5) in rules
    assert (98, 249, 17, 5) in rules
    assert (809, 247, 17, 9) in rules
    assert (810, 248, 17, 10) in rules
    assert (811, 249, 17, 11) in rules
    assert (818, 857, 17, 12) in rules
    assert (819, 858, 17, 13) in rules
    assert (1395, 879, 17, 14) in rules
    assert (797, 159, 20, 11) in rules
    assert (798, 247, 20, 12) in rules
    assert (815, 879, 20, 26) in rules
    assert (816, 248, 18, 8) in rules
    assert (817, 248, 22, 1) in rules
    assert (820, 249, 23, 1) in rules
    assert (1397, 864, 18, 11) in rules
    assert (1406, 879, 18, 9) in rules
    assert (1407, 862, 18, 10) in rules
    assert not any(row["item"] in (868, 875, 876)
                   for row in data["firearms"])
    assert {row["code"] for row in data["aim_rows"]} == set(range(60, 81))
    assert next(row for row in data["aim_bindings"]
                if row["item"] == 1410)["quick"] is True

    header = HEADER_PATH.read_text()
    for needle in (
            "kUnity302FirearmStatsCount = 21",
            "kUnity302BallisticsCount = 87",
            "kUnity302ScopeBonusCount = 411",
            "kUnity302AimRows[]",
            "kUnity302ReloadRuleCount = 20",
            "kUnity302AttachmentRuleCount = 866",
            "{247,54,90,16,3,20,40,15,15,100}",
            "{1410,18,30,20,10,30,20,0,20,60}",
            "{1410,80,true}",
            "{247,0,771,72,800,1,3,true,false}",
            "{247,138,25,2,2.20f,1.50f,3}",
            "{1410,100,20,0,2.00f,0.00f,0}",
            "{850,79,131,25,3,15,130,50,30,400}",
            "{852,26,44,25,3.5,17.5,30,25,20,110}",
            "{861,22,38,30,15,10,200,20,25,700}",
            "{704,851,19,4,false}",
            "{866,863,18,4,false}",
            "{867,858,18,12,false}",
            "sv98_shot_1_suppressed",
            "qbz95",
            "ak_silent_2"):
        assert needle in header, needle

    main_cpp = (ROOT / "source/main.cpp").read_text()
    for needle in (
            "source_firearm_stats_302(item)",
            "source_ballistics_302(item,loaded.ammo)",
            "source_bullet_range_px_302(item,quick,state.scope)",
            "source_scope_headshot_bonus_302(\n            item,state.scope,state.silencer)",
            "source_firearm_sound_name(item,quick,\n               static_cast<std::uint32_t>(random()),state.silencer)",
            "source_reload_capacity(*reload_rule,",
            "source_reload_capacity(*rule,",
            "use_source_face_shield(slot,item_id)",
            "source_swing_bayonet(",
            "mods.harris_bipod=!quick && state.var23==1",
            "in.bayonet_attached=minidayz::items::source_bayonet_attached(",
            "source_apply_weapon_capacity("):
        assert needle in main_cpp, needle
    save_game = (ROOT / "source/save_game.cpp").read_text()
    assert "kWeaponVarPrefix=0x3a" in save_game
    assert "write_weapon_var_trailer(file,save)" in save_game
    assert "next==kWeaponVarPrefix" in save_game
    equipment = (ROOT / "source/equipment.cpp").read_text()
    assert "unity_302_firearm_stats(id) != nullptr" in equipment
    assert "source_reload_capacity(*rule," in equipment
    assert "source_apply_weapon_capacity(weapon,state,capacity)" in equipment
    inventory = (ROOT / "source/inventory.cpp").read_text()
    assert "case 854: case 855:" in inventory
    sounds = (ROOT / "include/minidayz/source_combat_sounds.hpp").read_text()
    assert "std::uint8_t silencer=0" in sounds
    assert "unity_302_firearm_sound_name(item,silencer,draw)" in sounds

    available = {path.stem for path in (ROOT / "romfs/wav").glob("*.wav")}
    used = {name for row in data["sounds"]
            for name in row["unsuppressed"] + row["suppressed"]}
    missing = used - available
    assert missing == MISSING_WAVS, sorted(missing)
    tracker = (ROOT / "docs/IMPLEMENTATION_VERIFICATION_TRACKER.md").read_text()
    for name in sorted(MISSING_WAVS):
        assert name in tracker, name

    workflow = (ROOT / ".github/workflows/player-tests.yml").read_text()
    assert "build_unity_302_weapon_catalog.py --check" in workflow
    assert "tests/unity_302_weapon_tests.cpp" in workflow
    assert "tests/test_unity_302_weapon_source.py" in workflow
    print("Unity 3.0.2 Batch 11 weapon source contract OK")


if __name__ == "__main__":
    main()
