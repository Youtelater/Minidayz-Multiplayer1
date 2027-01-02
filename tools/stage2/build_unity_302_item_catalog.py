#!/usr/bin/env python3
"""Generate the Unity 3.0.2 item-addition catalog from committed JSON."""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data/stage1/unity_302_item_catalog.json"
OUTPUT = ROOT / "include/minidayz/generated/unity_302_item_catalog.hpp"


def main() -> None:
    if not SOURCE.is_file():
        raise SystemExit(f"Missing Unity 3.0.2 item catalog: {SOURCE.relative_to(ROOT)}")
    payload = json.loads(SOURCE.read_text(encoding="utf-8"))
    items = payload.get("items")
    if not isinstance(items, list) or payload.get("item_count") != len(items):
        raise SystemExit("Unity 3.0.2 item catalog count mismatch")
    if len(items) != 532:
        raise SystemExit(f"Unexpected Unity 3.0.2 item addition count: {len(items)}")
    ids: list[int] = []
    rows: list[tuple[int, str, str, int, int, int]] = []
    for item in items:
        item_id = int(item["item_id"])
        name = item["name"]
        description = item["description"]
        sprite_object = int(item["sprite_object"])
        sprite_frame = int(item["sprite_frame"])
        extra_slots = int(item.get("backpack_extra_slots", 0))
        if not (0 < item_id <= 65535 and sprite_object <= 65535 and sprite_frame <= 65535):
            raise SystemExit(f"Item field out of range: {item_id}")
        if not name.strip() or not description.strip():
            raise SystemExit(f"Item {item_id} has an empty name or description")
        if item_id == 1399:
            raise SystemExit("Unported item 1399 Combat Gloves must stay absent")
        expected_extra = (33 if item_id == 463 else
                          16 if 1417 <= item_id <= 1421 else 0)
        if extra_slots != expected_extra:
            raise SystemExit(f"Unexpected backpack_extra_slots for item {item_id}: {extra_slots}")
        ids.append(item_id)
        rows.append((item_id, name, description, sprite_object, sprite_frame, extra_slots))
    if ids != sorted(set(ids)):
        raise SystemExit("Unity 3.0.2 item IDs must be strictly ascending and unique")

    lines = [
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        "",
        "namespace minidayz::items {",
        "",
        "// Generated from data/stage1/unity_302_item_catalog.json. Do not edit.",
        "// Unity 3.0.2 items absent from the original 405-row l_eng_items.xml.",
        "// Descriptions are verbatim decoded Unity l_eng_new.xml text rows;",
        "// sprite objects/frames come from decoded Unity item drop events.",
        "struct Unity302ItemAddition {",
        "    std::uint16_t item_id;",
        "    const char* name;",
        "    const char* description;",
        "    std::uint16_t sprite_object;",
        "    std::uint16_t sprite_frame;",
        "    std::uint16_t backpack_extra_slots;",
        "};",
        f"inline constexpr std::size_t kUnity302ItemAdditionCount = {len(rows)};",
        "inline constexpr Unity302ItemAddition kUnity302ItemAdditions[] = {",
    ]
    for item_id, name, description, sprite_object, sprite_frame, extra_slots in rows:
        lines.append(
            f"    {{{item_id}, {json.dumps(name, ensure_ascii=False)}, "
            f"{json.dumps(description, ensure_ascii=False)}, "
            f"{sprite_object}, {sprite_frame}, {extra_slots}}},"
        )
    lines += [
        "};",
        "} // namespace minidayz::items",
        "",
    ]
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Generated {len(rows)} Unity 3.0.2 item addition rows")


if __name__ == "__main__":
    main()
