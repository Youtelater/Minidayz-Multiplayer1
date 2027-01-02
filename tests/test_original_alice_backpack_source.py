#!/usr/bin/env python3
"""Verify focused Unity 3.0.2 wiring for ALICE Backpack 463 (+33 slots)."""
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def require(path: Path, needles: tuple[str, ...]) -> None:
    text = path.read_text(encoding="utf-8")
    for needle in needles:
        if needle not in text:
            raise SystemExit(f"Missing {needle!r} in {path.relative_to(ROOT)}")


require(ROOT / "include/minidayz/inventory.hpp", (
    "kLegacyInventorySlotCount = 32",
    "kMaximumInventorySlotCount = 56",
    "using LegacyInventorySnapshot=BasicInventorySnapshot<LegacyInventorySlot,kLegacyInventorySlotCount>",
))
require(ROOT / "tools/stage2/build_unity_302_item_catalog.py", (
    "33 if item_id == 463",
    "16 if 1417 <= item_id <= 1421",
))
require(ROOT / "source/save_game.cpp", (
    "kLegacyInventorySlotCount",
    "kInventoryOverflowPrefix=0x3b",
    "write_inventory_overflow_trailer(",
    "next==kInventoryOverflowPrefix",
    "write_inventory_overflow_trailer(file,save)",
))
require(ROOT / "source/main.cpp", (
    "std::array<BagPage,10> pages",
    "33 extra ALICE slots use 6 bag pages",
))

catalog = json.loads(
    (ROOT / "data/stage1/unity_302_item_catalog.json").read_text(encoding="utf-8"))
assert catalog["item_count"] == len(catalog["items"]) == 532
items = {int(row["item_id"]): row for row in catalog["items"]}
alice = items[463]
assert alice["name"] == "ALICE Backpack"
assert "Slots: +33 (3 pages)" in alice["description"]
assert "Can be dyed with the Dye Bucket." in alice["description"]
assert alice["backpack_extra_slots"] == 33
assert alice["sprite_object"] == 1833
assert alice["sprite_frame"] == 0
assert sum(1 for row in catalog["items"] if row.get("backpack_extra_slots")) == 6

payload = json.loads(
    (ROOT / "data/stage1/unity_302_sprite_objects.json").read_text(encoding="utf-8"))
objects = {int(row["object"]): row for row in payload["objects"]}
alice_animation = objects[1833]["animations"][0]
assert alice_animation["name"] == "on_ground"
frame = alice_animation["frames"][0]
assert (frame["sheet"], frame["x"], frame["y"], frame["w"], frame["h"]) == (
    "images/alice_backpack-sheet1.png", 65, 97, 18, 11), frame
art = ROOT / "assets/gfx/alice_backpack-sheet1.png"
header = art.read_bytes()[:24]
assert header[:8] == b"\x89PNG\r\n\x1a\n"
print("PASS Unity 3.0.2 ALICE Backpack 463 source contract")
