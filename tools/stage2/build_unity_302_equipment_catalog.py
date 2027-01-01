#!/usr/bin/env python3
"""Build the Unity 3.0.2 equipment table for bulk item IDs.

Reads data/stage1/unity_302_equipment_catalog.json. The old 63-row
item_equipment_catalog.hpp remains unchanged; equipment.cpp uses this table
only as a fallback for new Unity 3.0.2 items.
"""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data/stage1/unity_302_equipment_catalog.json"
OUTPUT = ROOT / "include/minidayz/generated/unity_302_equipment_catalog.hpp"

EXPECTED_IDS = {
    278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291,
    292, 293, 294, 295, 296, 297, 298, 299, 416, 789, 791, 792, 875, 876,
    1422, 1423, 1424, 1425,
}
BATTERY_VARS = {30, 31, 32, 37, 38, 39, 42, 43, 44, 45, 46, 47, 51, 52, 53, 54, 55, 56}


def main():
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    rows = data["rows"]
    ids = [int(row["item_id"]) for row in rows]
    if len(ids) != len(set(ids)) or set(ids) != EXPECTED_IDS:
        raise SystemExit("Unity 3.0.2 equipment item coverage changed")
    if ids != sorted(ids):
        raise SystemExit("Unity 3.0.2 equipment rows must be sorted by item ID")
    for row in rows:
        item = int(row["item_id"])
        slot = row["slot"]
        if slot not in ("head", "vest"):
            raise SystemExit(f"Unexpected equipment slot for {item}: {slot}")
        var = int(row["player_var"])
        if slot == "head" and not (30 <= var <= 63):
            raise SystemExit(f"Unexpected headgear player var for {item}: {var}")
        if slot == "vest" and var != 17:
            raise SystemExit(f"Unexpected vest player var for {item}: {var}")
        if bool(row["accepts_battery"]) != (slot == "head" and var in BATTERY_VARS):
            raise SystemExit(f"Battery compatibility mismatch for item {item}")
        event = int(row.get("event_uid", 0))
        if event < 0 or event > (1 << 53):
            raise SystemExit(f"Event UID out of range for item {item}")
        for field in ("warmth", "helmet", "outerwear", "vest", "pants"):
            value = row[field]
            if not isinstance(value, (int, float)) or value < 0 or value > 100:
                raise SystemExit(f"Equipment value out of range for {item}: {field}")

    lines = [
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        "",
        "namespace minidayz::items {",
        "",
        "// Generated from data/stage1/unity_302_equipment_catalog.json. Do not edit.",
        "// Unity 3.0.2 equipment rows absent from the original 63-row catalog.",
        "// Slot 0=head, slot 1=vest; player_var is player var7 (helmets) or var11 (vests).",
        "struct Unity302EquipmentRow {",
        "    std::uint16_t item_id;",
        "    std::uint8_t slot;",
        "    std::uint16_t source_object;",
        "    std::uint8_t player_var;",
        "    float warmth, helmet, outerwear, vest, pants;",
        "    bool accepts_battery;",
        "    std::uint64_t event_uid;",
        "};",
        f"inline constexpr std::size_t kUnity302EquipmentRowCount = {len(rows)};",
        "inline constexpr Unity302EquipmentRow kUnity302EquipmentRows[] = {",
    ]
    for row in rows:
        lines.append(
            "    {%d, %d, %d, %d, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff, %s, %dULL}," % (
                int(row["item_id"]), 0 if row["slot"] == "head" else 1,
                int(row["source_object"]), int(row["player_var"]),
                float(row["warmth"]), float(row["helmet"]),
                float(row["outerwear"]), float(row["vest"]), float(row["pants"]),
                "true" if row["accepts_battery"] else "false",
                int(row.get("event_uid", 0))))
    lines += [
        "};",
        "} // namespace minidayz::items",
        "",
    ]
    text = "\n".join(lines)
    if "--check" in __import__("sys").argv:
        if not OUTPUT.is_file() or OUTPUT.read_text(encoding="utf-8") != text:
            raise SystemExit("Unity 3.0.2 equipment catalog is stale; run "
                             "python3 tools/stage2/build_unity_302_equipment_catalog.py")
        print(f"PASS: {len(rows)} Unity 3.0.2 equipment rows unchanged")
        return
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(text, encoding="utf-8")
    print(f"Generated {len(rows)} Unity 3.0.2 equipment rows")


if __name__ == "__main__":
    main()
