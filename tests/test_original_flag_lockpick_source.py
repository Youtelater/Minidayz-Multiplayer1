#!/usr/bin/env python3
"""Verify focused Unity 3.0.2 wiring for Lockpick 795 and Flag Pole Kit 796."""
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def require(path: Path, needles: tuple[str, ...]) -> None:
    text = path.read_text(encoding="utf-8")
    for needle in needles:
        if needle not in text:
            raise SystemExit(f"Missing {needle!r} in {path.relative_to(ROOT)}")

require(ROOT / "include/minidayz/source_lockpick.hpp", (
    "kSourceLockpickItem=795",
    "kSourceLockpickGate=1527",
    "kSourceLockpickHouseDoor=349",
    "kSourceLockpickGateRange=70.0f",
    "kSourceLockpickHouseDoorRange=80.0f",
    "kSourceLockpickMoveSeconds=3.0f",
    "kSourceLockpickTotalSeconds=6.0f",
    "kSourceLockpickSuccessMax=30",
    "kSourceLockpickHeldMax=65",
    "kSourceLockpickUseBranch=4012124506376063ULL",
    "kSourceLockpickGateBranch=7637695833833194ULL",
    "kSourceLockpickHouseDoorBranch=7323522734354263ULL",
    "kSourceLockpickRollFunction=163239068755214ULL",
    '"A digital codelock can\'t be picked."',
    '"Lock picked! The codelock broke off."',
    '"The lock held."',
    '"The lockpick broke."',
    '"Stand at a locked gate, a tent door or a shut house door to use the lockpick."',
    "SourceLockpickRoll source_lockpick_roll(",
    "bool source_lockpick_gate_target(",
    "bool source_lockpick_gate_digital_refusal(",
    "bool source_lockpick_door_target(",
    "SourceHouseDoorLockAction source_lockpick_door_action(",
))
require(ROOT / "include/minidayz/source_flag_pole.hpp", (
    "kSourceFlagPoleKitItem=796",
    "kSourceFlagPoleObject=1539",
    "kSourceFlagClothObject=1540",
    "kSourceFlagGhostObject=573",
    "kSourceFlagGhostFrame=22",
    "kSourceFlagGhostWidth=15.0f",
    "kSourceFlagGhostHeight=8.0f",
    "kSourceFlagGhostOriginX=0.3f",
    "kSourceFlagGhostOriginY=0.7f",
    "kSourceFlagPlaceRadius=100.0f",
    "kSourceFlagBuildDelay=1.0f",
    "kSourceFlagBuildVariant=4",
    "kSourceFlagUseBranchPrimary=7438328442608170ULL",
    "kSourceFlagPlacementEvent=2900014501960360ULL",
    "kSourceFlagCancelRefundEvent=7330696568217781ULL",
    '"pole"',
    '"flag"',
    '"Buildings"',
    "source_flag_pole_site_within_range(",
    "source_flag_dismantle_tool_ok(",
))
require(ROOT / "source/main.cpp", (
    '#include "minidayz/source_lockpick.hpp"',
    '#include "minidayz/source_flag_pole.hpp"',
    "item_id==minidayz::world_source::kSourceLockpickItem",
    "item_id==minidayz::world_source::kSourceFlagPoleKitItem",
    "use_source_lockpick(slot)",
    "use_source_flag_pole_kit(slot)",
    "id==minidayz::world_source::kSourceLockpickItem ||",
    "advance_source_lockpick(dt)",
    "source_lockpick_.active",
    "source_lockpick_gate_target(",
    "source_lockpick_target_in_range(true,d)",
    "source_lockpick_target_in_range(false,d)",
    "source_lockpick_gate_digital_refusal(",
    "source_lockpick_roll(roll)",
    "source_lockpick_door_action(locked)",
    "source_house_door_locked(p->runtime_uid)",
    "world_.open_source_picked_gate(",
    "world_.add_source_flag_pole(x,y)",
    "refund_source_flag_pole_kit(build.wire_slot)",
    "kSourceFlagBuildVariant",
    "kSourceFlagGhostFrame",
    "flag_pole_site_valid(",
    "source_flag_pole_site_within_range(",
))
require(ROOT / "include/minidayz/world.hpp", (
    "bool add_source_flag_pole(float x,float y) noexcept;",
    "bool open_source_picked_gate(std::size_t index,std::uint64_t uid) noexcept;",
))
require(ROOT / "source/world.cpp", (
    '#include "minidayz/source_flag_pole.hpp"',
    "bool WorldSystem::add_source_flag_pole(",
    "world_source::kSourceFlagPoleObject",
    "world_source::kSourceLockpickGate",
    "bool WorldSystem::open_source_picked_gate(",
))
require(ROOT / "include/minidayz/save_game.hpp", (
    "source_locked_house_doors",
    "const std::vector<std::uint64_t>* source_locked_house_doors",
))
require(ROOT / "source/save_game.cpp", (
    "constexpr int kHouseDoorLocksPrefix=0x3c;",
    "house_door_locks_valid(",
    "write_house_door_lock_trailer(file,save)",
    "next==kHouseDoorLocksPrefix",
    "candidate.source_locked_house_doors",
))
require(ROOT / "source/main.cpp", (
    "source_locked_house_doors",
    "saved_house_door_locks_",
    "restore_source_house_door_locks();",
    "&world.source_map_options(),door_locks",
))

payload = json.loads((ROOT / "data/stage1/unity_302_sprite_objects.json").read_text(encoding="utf-8"))
objects = {int(row["object"]): row for row in payload["objects"]}
ghost = objects[573]["animations"][0]["frames"]
assert len(ghost) >= 23
f22 = ghost[22]
assert (f22["sheet"], f22["x"], f22["y"], f22["w"], f22["h"]) == (
    "images/build_ghost_obstacle-sheet0.png", 52, 1, 15, 8), f22
assert abs(f22["origin_x"] - 0.3) < 1e-6 and abs(f22["origin_y"] - 0.7) < 1e-6
pole = objects[1539]["animations"]
assert [(a["name"], len(a["frames"])) for a in pole] == [("pole", 1), ("flag", 1)]
assert pole[0]["frames"][0]["sheet"] == "images/mdz_r17/flag_pole.png"
assert (pole[0]["frames"][0]["x"], pole[1]["frames"][0]["x"]) == (0, 32)
cloth = objects[1540]["animations"][0]
assert cloth["name"] == "wave" and cloth["loop"] and len(cloth["frames"]) == 3
assert all(f["sheet"] == "images/mdz_r17/flag_cloth.png" and f["w"] == 14 and f["h"] == 13
           for f in cloth["frames"])

def png_size(path: Path) -> tuple[int, int]:
    data = path.read_bytes()[:24]
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"Not a PNG: {path}")
    return struct.unpack(">II", data[16:24])

assert png_size(ROOT / "assets/gfx/flag_pole.png") == (64, 43)
assert png_size(ROOT / "assets/gfx/flag_cloth.png") == (42, 13)

catalog = json.loads((ROOT / "data/stage1/unity_302_item_catalog.json").read_text(encoding="utf-8"))
items = {int(row["item_id"]): row for row in catalog["items"]}
assert items[795]["name"] == "Lockpick"
assert "shut house door" in items[795]["description"]
assert items[796]["name"] == "Flag Pole Kit"
assert "flag pole" in items[796]["description"]
print("PASS Unity 3.0.2 Lockpick 795 and Flag Pole Kit 796 source contract")
