#!/usr/bin/env python3
"""Verify Unity 3.0.2 Batch 11 weapon, ammo and rule catalog wiring."""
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
}


def main():
    subprocess.run(
        [sys.executable,
         str(ROOT / "tools/stage2/build_unity_302_weapon_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    data = json.loads(JSON_PATH.read_text())
    assert len(data["firearms"]) == 17
    assert len(data["ammo"]) == 2
    assert {row["item"] for row in data["ammo"]} == {854, 855}
    assert len(data["ballistics"]) == 83
    assert len(data["scope_bonus"]) == 384
    assert len(data["aim_rows"]) == 17
    assert len(data["aim_bindings"]) == 17
    assert data["long_range_weapons"] == [850, 856, 857, 858, 859, 860]
    assert len(data["reload_rules"]) == 16
    assert len(data["dynamic_capacities"]) == 1
    assert len(data["attachment_rules"]) == 386
    assert len(data["attachment_removals"]) == 12
    assert len(data["drum_conversions"]) == 3
    assert len(data["sounds"]) == 17
    assert data["firearms"][0]["item"] == 850
    assert {row["item"] for row in data["firearms"]} == {
        850, 851, 852, 853, 856, 857, 858, 859, 860, 861,
        862, 863, 864, 865, 877, 878, 879,
    }
    assert not any(row["weapon"] == 861 for row in data["reload_rules"])
    assert next(row for row in data["ballistics"]
                if row["item"] == 187)["damage"] == 75
    assert all(row["item"] < 880 or row["item"] in (187, 850)
               for row in data["ballistics"])
    removals = {(row["item"], row["weapon"], row["variable"], row["value"])
                for row in data["attachment_removals"]}
    assert len(removals) == 12 and all(r[0] == 98 and r[2:] == (17, 5)
                                       for r in removals)
    rules = {(row["item"], row["weapon"], row["variable"], row["value"])
             for row in data["attachment_rules"]}
    assert (704, 851, 19, 4) in rules
    assert (866, 159, 18, 4) in rules and (866, 863, 18, 4) in rules
    assert (867, 858, 18, 12) in rules and (867, 860, 18, 12) in rules
    assert not any(row["item"] in (149, 816, 1397, 797)
                   for row in data["attachment_rules"])
    assert not any(row["item"] in (868, 875, 876, 247, 248, 249, 1410)
                   for row in data["firearms"])
    assert {row["code"] for row in data["aim_rows"]} == set(range(60, 77))

    header = HEADER_PATH.read_text()
    for needle in (
            "kUnity302FirearmStatsCount = 17",
            "kUnity302BallisticsCount = 83",
            "kUnity302ScopeBonusCount = 384",
            "kUnity302AimRows[]",
            "kUnity302ReloadRuleCount = 16",
            "kUnity302AttachmentRuleCount = 386",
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
            "source_reload_capacity(*rule,"):
        assert needle in main_cpp, needle
    equipment = (ROOT / "source/equipment.cpp").read_text()
    assert "unity_302_firearm_stats(id) != nullptr" in equipment
    assert "source_reload_capacity(*rule," in equipment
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
