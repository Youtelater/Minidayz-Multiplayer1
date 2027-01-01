#!/usr/bin/env python3
"""Verify the Unity 3.0.2 equipment table for bulk item IDs."""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
JSON_PATH = ROOT / "data/stage1/unity_302_equipment_catalog.json"
HEADER_PATH = ROOT / "include/minidayz/generated/unity_302_equipment_catalog.hpp"


def main():
    subprocess.run(
        [sys.executable,
         str(ROOT / "tools/stage2/build_unity_302_equipment_catalog.py"),
         "--check"], check=True, cwd=ROOT)
    data = json.loads(JSON_PATH.read_text())
    rows = {row["item_id"]: row for row in data["rows"]}
    assert len(rows) == 32
    assert set(rows) == {
        278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290,
        291, 292, 293, 294, 295, 296, 297, 298, 299, 416, 789, 791, 792,
        875, 876, 1422, 1423, 1424, 1425,
    }
    assert rows[278] == {
        "item_id": 278, "slot": "head", "source_object": 1861,
        "player_var": 36, "warmth": 2, "helmet": 4, "outerwear": 0,
        "vest": 0, "pants": 0, "accepts_battery": False,
        "event_uid": 8412164013644874}
    assert rows[279]["player_var"] == 37 and rows[279]["accepts_battery"]
    assert rows[297]["player_var"] == 51 and rows[297]["helmet"] == 6
    assert rows[298]["player_var"] == 52 and rows[298]["accepts_battery"]
    assert rows[1424]["player_var"] == 55 and rows[1425]["player_var"] == 56
    assert rows[416]["slot"] == "vest" and rows[416]["player_var"] == 17
    assert rows[416]["vest"] == 4 and rows[416]["warmth"] == 0
    assert not rows[416]["accepts_battery"]
    assert rows[282]["player_var"] == 40 and not rows[282]["accepts_battery"]
    assert rows[283]["player_var"] == 41 and not rows[283]["accepts_battery"]
    assert rows[284]["player_var"] == 42 and rows[284]["accepts_battery"]
    assert rows[289]["player_var"] == 47 and rows[289]["accepts_battery"]
    assert rows[290]["player_var"] == 48 and not rows[290]["accepts_battery"]
    assert rows[295]["player_var"] == 59 and not rows[295]["accepts_battery"]
    assert rows[299]["player_var"] == 61 and not rows[299]["accepts_battery"]
    assert rows[875]["player_var"] == 62 and rows[875]["helmet"] == 5
    assert rows[876]["player_var"] == 63 and rows[876]["helmet"] == 3
    battery_vars = {30, 31, 32, 37, 38, 39, 42, 43, 44, 45, 46, 47,
                    51, 52, 53, 54, 55, 56}
    for item, row in rows.items():
        assert row["accepts_battery"] == (
            row["slot"] == "head" and row["player_var"] in battery_vars), item

    header = HEADER_PATH.read_text()
    for needle in (
            "kUnity302EquipmentRowCount = 32",
            "{278, 0, 1861, 36, 2.0f, 4.0f, 0.0f, 0.0f, 0.0f, false, 8412164013644874ULL}",
            "{279, 0, 2046, 37, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, true, 5916700850571350ULL}",
            "{416, 1, 2021, 17, 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, false, 987833880348558ULL}",
            "{1425, 0, 2067, 56, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 1143246187527771ULL}"):
        assert needle in header, needle


if __name__ == "__main__":
    main()
