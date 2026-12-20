#!/usr/bin/env python3
"""Verify Step 5 combat catalog and native wiring against source data."""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    subprocess.run(
        [sys.executable, str(ROOT / "tools/stage2/build_source_combat_catalog.py"),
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
    runtime = (ROOT / "source/main.cpp").read_text()
    for needle in (
            '#include "minidayz/source_combat.hpp"',
            "source_combat_update(input,dt);",
            "input.pressed & KEY_ZR",
            "input.pressed & KEY_ZL",
            "input.pressed & KEY_B) (void)try_reload_active();",
            "try_reload_active()",
            "source_stimulant_.active()?20.0f:0.0f",
            "source_reload_seconds(",
            "consume_loaded_ammo(quick)",
            "damage_quick_pistol_hundredths(stats->wear_hundredths)",
            "source_combat_reset();"):
        if needle not in runtime:
            raise SystemExit(f"Missing native combat wiring: {needle}")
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
        "empty_click", "punch_swipes_0", "punch_swipes_1")
    missing = [name for name in used if f"{name}.wav" not in available]
    if missing:
        raise SystemExit("Missing original combat WAV files: " + ", ".join(missing))
    workflow = (ROOT / ".github/workflows/player-tests.yml").read_text()
    if "build_source_combat_catalog.py --check" not in workflow:
        raise SystemExit("Step 5 combat verification missing from CI workflow")
    print("Step 5 source combat contract OK")


if __name__ == "__main__":
    main()
