#!/usr/bin/env python3
"""Focused checks for Unity 3.0.2 map rules and decoded map data (Batch 12)."""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data/stage1/unity_302_map_catalog.json"
HEADER = ROOT / "include/minidayz/generated/unity_302_map_catalog.hpp"
RULES = ROOT / "include/minidayz/source_unity_map_rules.hpp"
DATA_API = ROOT / "include/minidayz/source_unity_map_data.hpp"
WORLD = ROOT / "source/world.cpp"
WORLD_HPP = ROOT / "include/minidayz/world.hpp"


def main():
    subprocess.run(
        [sys.executable,
         str(ROOT / "tools/stage2/build_unity_302_map_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    payload = json.loads(DATA.read_text(encoding="utf-8"))
    assert payload["source_maps_sha256"] == (
        "d1f291a58d27d6f83ce098d74150679647cf5d4b362015403fd710f08c670f61"
    )
    assert set(payload["maps"]) == {"chernarus64"}
    rules = payload["map_rules"]
    assert rules["setup_event_uids"] == [3859276903081638, 6153349823496056]
    assert rules["menu_extract_event_uid"] == 224857992938750
    assert rules["menu_extract_buttons"] == {
        "off": 2676013457186248, "on": 7671680824088492,
    }
    assert rules["map_update_event_uid"] == 3554353293430330
    assert rules["round29_refresh_event_uid"] == 8775954312446556
    assert rules["defaults"]["map_big"] == 0
    assert rules["defaults"]["map_loc_mult"] == 2
    assert rules["defaults"]["isle_roll_lvl"] == -1
    assert rules["defaults"]["mp_loc_prev"] == 2
    assert rules["map_size_by_big"] == {"0": 16, "1": 32, "2": 64}
    assert rules["static_maps"] == ["chernarus64"]
    assert rules["extract_selection"] == {
        "map_static": "chernarus64", "mdz_extract": 1, "map_big": 2,
        "map_loc_mult": 1, "SEED_pubg": 0, "isle_roll_lvl": -1,
        "perk_tarkov": 1,
    }
    assert rules["layouts"]["old_map"] == {"width": 36850, "height": 20000}
    assert rules["layouts"]["unity_map"] == {
        "width": 102400, "height": 70140,
    }
    assert rules["layouts"]["mapgen_cell_stride"] == 1020
    assert rules["layouts"]["mapgen_hotspot_origin_x"] == 700
    assert rules["layouts"]["mapgen_hotspot_origin_y"] == 320
    assert rules["terminal"] == {
        "sprite": 1113, "x": 17291, "min_y": 1000, "base_max_y": 16500,
        "requires_isle_split": 1, "requires_map_three": 0,
    }
    world = payload["maps"]["chernarus64"]
    assert world["id"] == "chernarus64" and world["name"] == "Chernarus"
    assert world["version"] == 3 and world["size"] == 64
    assert world["sea"] == 900 and world["draftRev"] == 7
    assert world["baked"] == {"from": "one generated world", "at": "2026-11-07"}
    assert len(world["cells"]) == 64
    assert all(len(row) == 64 for row in world["cells"])
    assert len(world["names"]) == 114
    assert world["names"][0] == {
        "id": "Chernogorsk", "ru": "Черногорск", "type": "Capital",
        "col": 28, "row": 54,
    }
    assert len(world["places"]) == 3200
    elements = [e for p in world["places"].values() for e in p.get("els", [])]
    tiles = [t for p in world["places"].values() for t in p.get("tiles", [])]
    assert len(elements) == 63319 and len(tiles) == 77794
    assert sum(len(e) == 5 for e in elements) == 36
    assert all(e[4] == 0 and (len(e) == 5 or e[5] <= 6)
               for e in elements)
    assert all(t[0] == 1066 for t in tiles)
    assert sum(p.get("design") == "r47"
               for p in world["places"].values()) == 389
    assert sum(p.get("tpl") == "airfield"
               for p in world["places"].values()) == 8
    assert world["places"]["49,11"]["tpl"] == "airfield"
    assert "design" not in world["places"]["49,11"]
    assert world["places"]["20,1"]["design"] == "r47"
    assert world["r47"] == {
        "plan": "2026-11-07", "blocks": 100, "edges": 99, "loops": 4,
        "gas": 14, "bars": 7, "hamlets": 30, "towns": "2026-11-07",
        "cells": 233,
        "added": {
            "village building": 1026, "fence": 904,
            "shed / garage": 333, "tree": 1222, "garden": 539,
            "power pole": 362, "water pump": 114, "bench": 186,
            "trash bin": 249, "parked car": 252, "church": 18,
            "city building": 722, "road joined to a town": 139,
            "road wreck": 29,
        },
    }

    header = HEADER.read_text(encoding="utf-8")
    for needle in (
            "kUnity302MapSetupEventUid = 3859276903081638ULL",
            "kUnity302MapMenuExtractEventUid = 224857992938750ULL",
            "kUnity302MapUpdateEventUid = 3554353293430330ULL",
            "kUnity302MapDefaultMapLocMult = 2",
            "kUnity302MapDefaultMpLocPrev = 2",
            "kUnity302MapUnityWidth = 102400",
            "kUnity302MapUnityHeight = 70140",
            "kUnity302MapOldWidth = 36850",
            "kUnity302MapOldHeight = 20000",
            "kUnity302MapGenCellStride = 1020",
            "kUnity302MapGenHotspotOriginX = 700",
            "kUnity302MapGenHotspotOriginY = 320",
            "kUnity302MapAcidThreshold = 34",
            "kUnity302MapTerminalSprite = 1113",
            "kUnity302MapWorldCount = 1",
            'inline constexpr Unity302MapName kUnity302Chernarus64Names[114]',
            '"Chernogorsk","Черногорск","Capital",28,54',
            'inline constexpr Unity302MapElement kUnity302Chernarus64Elements[63319]',
            '{4,9,-270,-70,0,0}',
            '{7,128,-260,100,0,0}',
            'inline constexpr Unity302MapTile kUnity302Chernarus64Tiles[77794]',
            '{1066,430,-110,15}',
            'inline constexpr Unity302MapPlace kUnity302Chernarus64Places[3200]',
            '{49,11,',
            'kUnity302Chernarus64R47Added, 14',
            'kUnity302Chernarus64Elements, 63319',
            'kUnity302Chernarus64Tiles, 77794'):
        assert needle in header, needle
    assert header.count("\n") > 100000

    rules_text = RULES.read_text(encoding="utf-8")
    for needle in (
            "kSourceMapStaticChernarus64",
            "kSourceUnityMapUnityWidth = 102400",
            "kSourceUnityMapUnityHeight = 70140",
            "kSourceUnityMapOldWidth = 36850",
            "kSourceUnityMapOldHeight = 20000",
            "source_unity_map_static_name",
            "source_unity_map_menu_apply",
            "source_unity_map_menu_cycle",
            "source_unity_map_round29_refresh",
            "source_unity_map_wide_update",
            "source_unity_map_layout_width",
            "source_unity_map_static_procedural_allowed",
            "224857992938750"):
        assert needle in rules_text, needle
    data_api = DATA_API.read_text(encoding="utf-8")
    for needle in (
            "unity_302_map_find_world",
            "unity_302_map_chernarus64",
            "unity_302_map_cell",
            "unity_302_map_find_name",
            "unity_302_map_find_place",
            "unity_302_map_place_elements",
            "unity_302_map_place_tiles",
            "unity_302_map_place_design_name",
            "unity_302_map_place_tpl_name"):
        assert needle in data_api, needle
    world_text = WORLD.read_text(encoding="utf-8")
    for needle in (
            "unity_302_map_chernarus64()",
            "generate_static_map_proposals",
            "source_unity_map_layout_width(source_map_options_)",
            "source_unity_map_static_procedural_allowed("):
        assert needle in world_text, needle
    main_text = (ROOT / "source/main.cpp").read_text(encoding="utf-8")
    for needle in (
            "BootPage::world_map", "source_unity_map_menu_cycle",
            "source_unity_map_menu_apply", "kMapSetupStartButton",
            "set_source_map_options(active_map_options_)",
            "active_map_options_ = map_menu_.options"):
        assert needle in main_text, needle
    world_hpp = WORLD_HPP.read_text(encoding="utf-8")
    assert "kMaxSourceMapMarkers" in world_hpp
    save_text = (ROOT / "source/save_game.cpp").read_text(encoding="utf-8")
    assert "kMapOptionsPrefix" in save_text
    assert "source_map_options" in save_text

    workflow = (ROOT / ".github/workflows/player-tests.yml").read_text(
        encoding="utf-8")
    root_workflow = (
        ROOT / ".github/workflows/validate-root-world-tables.yml"
    ).read_text(encoding="utf-8")
    makefile = (ROOT / "Makefile").read_text(encoding="utf-8")
    for text in (workflow, root_workflow, makefile):
        assert "build_unity_302_map_catalog.py" in text
    assert "tests/unity_302_map_tests.cpp" in workflow
    assert "tests/unity_302_map_tests.cpp" in root_workflow
    assert "test_unity_302_map_source.py" in workflow
    tracker = (ROOT / "docs/IMPLEMENTATION_VERIFICATION_TRACKER.md").read_text(
        encoding="utf-8")
    assert "batch 12" in tracker.lower()
    print("Unity 3.0.2 map source checks PASS")


if __name__ == "__main__":
    main()
