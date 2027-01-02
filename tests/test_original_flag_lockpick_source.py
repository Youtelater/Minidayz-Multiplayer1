#!/usr/bin/env python3
"""Verify focused Unity 3.0.2 wiring for Lockpick 795 and Flag Pole Kit 796."""
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
import flag_cloth_dye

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
    "kSourceFlagClothAnimation=\"wave\"",
    "kSourceFlagClothFrames=3",
    "kSourceFlagClothFps=4.0f",
    "kSourceFlagHangRange=60.0f",
    "kSourceFlagToolRange=80.0f",
    "kSourceFlagMaxDye=13",
    "kSourceFlagHangDelay=3.0f",
    "kSourceFlagTakeDelay=2.0f",
    "kSourceFlagDismantleDelay=5.0f",
    '"Hang a flag: use 3 rags at the pole. Take the pole down with a shovel or a pickaxe."',
    '"Long press the button to take the flag down."',
    '"Long press the button to take the pole down."',
    '"Stand at a flag pole with a flag to dye it."',
    'kSourceFlagToolHintMessage',
    '"Stand at a flag pole with a flag to dye it."',
    '"Flag taken down."',
    '"Flag pole taken down."',
    'kSourceFlagClothSyncEvent=7013934960280697ULL',
    'kSourceFlagToolCheckEvent=4075344300850402ULL',
    'kSourceFlagDyeSubmenuEvent=502757236571405ULL',
    'kSourceFlagHangSubmenuEvent=3107532927280261ULL',
    'kSourceFlagTakeFlowEvent=2512317779226554ULL',
    'kSourceFlagLongEvent=7859796480357922ULL',
    'kSourceFlagShortEvent=2794309938204872ULL',
    'kSourceFlagDismantleFlowEvent=487422144529602ULL',
    'source_flag_range_ok(',
    'source_flag_dye_next(',
    'struct SourceFlagClothColor',
    'source_flag_cloth_color(',
    'source_flag_cloth_frame(',
    'kSourceFlagClothWidth=14',
    'kSourceFlagClothHeight=13',
    'kSourceFlagClothAtlasSheet="source_flag_cloth_dye"',
    'source_flag_cloth_atlas_frame(',
))
require(ROOT / "include/minidayz/source_gate_codelock.hpp", (
    "kSourceGateObject=1527",
    "kSourceGateCodelockItem=84",
    "kSourceGateDigitalCodelockItem=150",
    "kSourceGateSolidObject=348",
    "kSourceGateNearRange=55.0f",
    "kSourceGateInteractRange=90.0f",
    "kSourceGateBatteryDays=7",
    "kSourceGateOpenEvent=2420586229751696ULL",
    "kSourceGateCloseEvent=6896008975457843ULL",
    "kSourceGateSetEvent=5762194276290681ULL",
    "kSourceGateRemoveLockEvent=6500187344757719ULL",
    "kSourceGateInteractEvent=5363547427260422ULL",
    "kSourceGateDigitalSetEvent=440858697381349ULL",
    "kSourceGateDigitalGuestEvent=1083366320662222ULL",
    "kSourceGateDigitalTryEvent=2247691583859553ULL",
    '"Open the window from the inside."',
    '"Stand at a shut gate without a lock to put the codelock on."',
    '"4-dial Codelock"',
    '"Digital Codelock"',
    '"Set a 4-digit code"',
    '"Enter the code"',
    '"Enter a new code: 4 to 6 digits"',
    '"Enter a guest code: 4 to 6 digits"',
    '"Codelock set."',
    '"Codelock removed."',
    '"Gate unlocked."',
    '"Wrong code."',
    '"This gate already has a lock."',
    '"Enter 4 to 6 digits."',
    '"Keypad locked. Try again in "',
    '"Guest code set."',
    '"Guest code removed."',
    '"The guest code cannot remove the lock."',
    '"Only the owner\'s code can set a guest code."',
    "kSourceGateAnimationCount=22",
    '"wood","metal","wood_v","metal_v","tent","tent_dmg"',
    '"wood_win","metal_win","wood_win_v","metal_win_v"',
    '"metal_o1_v","metal_o2_v","metal_o3_v"',
    "source_gate_animation_frame_valid(",
    "source_gate_frame_geometry(",
    "source_gate_window_inside(",
    "source_gate_lockable(",
    "source_gate_open_cue(",
    "source_gate_close_cue(",
    "source_gate_classic_code(",
    "source_gate_digital_code(",
    "source_gate_digital_try(",
    "source_gate_battery_next(",
))
require(ROOT / "include/minidayz/world.hpp", (
    "struct SourceGate {",
    "bool add_source_gate(float x,float y,std::uint8_t animation=0,",
    "bool open_source_gate(std::size_t index) noexcept;",
    "bool close_source_gate(std::size_t index) noexcept;",
    "bool set_source_gate_lock(",
    "bool remove_source_gate_lock(std::size_t index) noexcept;",
    "bool set_source_gate_guest(",
    "source_gate_try_code(",
    "tick_source_gate_battery(",
    "std::vector<SourceGate> capture_source_gates() const;",
    "const std::vector<SourceGate>& gates={}",
    "source_constructed_gate",
    "source_gate_battery_timestamp",
    "source_gate_guest_code",
))
require(ROOT / "source/world.cpp", (
    "world_source::kSourceGateObject",
    "std::size_t WorldSystem::append_source_gate(",
    "bool WorldSystem::add_source_gate(",
    "bool WorldSystem::open_source_gate(",
    "bool WorldSystem::close_source_gate(",
    "bool WorldSystem::set_source_gate_lock(",
    "bool WorldSystem::remove_source_gate_lock(",
    "bool WorldSystem::set_source_gate_guest(",
    "WorldSystem::source_gate_try_code(",
    "WorldSystem::tick_source_gate_battery(",
    "WorldSystem::capture_source_gates(",
    "WorldSystem::restore_source_gates(",
    "source_gate_animation_frame_valid(animation,frame)",
))
require(ROOT / "source/world_visual_save.cpp", (
    "kGateVersion=8u",
    "kMaxSavedGates=512u",
    "encode_gate(",
    "decode_gate(",
    "capture_source_gates()",
    "restore_source_constructed_state(beds,poles,gates)",
))
require(ROOT / "include/minidayz/stage2_audio.hpp", (
    "zippero, trapBear0, sksClose1, shotgunOpen",
))
require(ROOT / "source/stage2_audio.cpp", (
    '"romfs:/wav/sks_close_1.wav"',
    '"romfs:/wav/shotgun_open.wav"',
))
require(ROOT / "source/main.cpp", (
    '#include "minidayz/source_gate_codelock.hpp"',
    "kSourceGateCodelockItem",
    "use_source_codelock_item(",
    "request_source_gate_interaction(",
    "source_codelock_.active",
    "open_source_codelock(",
    "update_source_codelock(input)",
    "render_source_codelock(renderer)",
    "world_.open_source_gate(",
    "world_.close_source_gate(",
    "world_.set_source_gate_lock(",
    "world_.remove_source_gate_lock(",
    "world_.set_source_gate_guest(",
    "world_.source_gate_try_code(",
    "world_.tick_source_gate_battery(",
    "source_gate_window_inside(",
    "kSourceGateInsideWindowMessage",
    "kSourceGateItemHintMessage",
    "OriginalWorldSound::sksClose1",
    "OriginalWorldSound::shotgunOpen",
    "update_source_gate_batteries();",
))
require(ROOT / "tools/stage1/build_sprite_catalog.py", (
    "import flag_cloth_dye",
    "source_flag_cloth_dye.t3x",
    "source_flag_cloth_dye.sha256",
    "dye_cloth_image(",
    "cloth_{dye:02d}_{frame}.png",
))
require(ROOT / "include/minidayz/engine.hpp", (
    "bool draw_source_flag_cloth(",
))
require(ROOT / "source/engine.cpp", (
    '#include "minidayz/source_flag_pole.hpp"',
    "bool Renderer::draw_source_flag_cloth(",
    "acquire_source_sprite_page(kSourceFlagClothAtlasSheet)",
    "source_flag_cloth_atlas_frame(dye,wave)",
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
    "use_source_flag_rags_hang(",
    "use_source_flag_dye(",
    "request_source_flag_interaction(",
    "advance_source_flag_wait(",
    "nearest_source_flag_pole(",
    "remove_source_flag_rags(",
    "add_source_flag_item(",
    "source_flag_wait_.runtime_uid",
    "source_flag_cloth_elapsed_",
    "renderer.draw_source_flag_cloth(",
    "placement->source_variable_4,wave",
    "kSourceFlagClothOffsetX",
    "kSourceFlagClothOffsetY",
    "world_.set_source_flag_pole_raised(",
    "world_.cycle_source_flag_pole_dye(",
    "world_.dismantle_source_flag_pole(",
    "OriginalWorldSound::zippero",
    "OriginalWorldSound::trapBear0",
    "kSourceFlagDyeItem",
    "kSourceFlagRagItem",
))
require(ROOT / "include/minidayz/world.hpp", (
    "bool add_source_flag_pole(float x,float y) noexcept;",
    "bool open_source_picked_gate(std::size_t index,std::uint64_t uid) noexcept;",
    "struct SourceFlagPole {",
    "bool set_source_flag_pole_raised(std::size_t index,bool raised) noexcept;",
    "bool cycle_source_flag_pole_dye(std::size_t index) noexcept;",
    "bool dismantle_source_flag_pole(std::size_t index) noexcept;",
    "std::vector<SourceFlagPole> capture_source_flag_poles() const;",
    "bool restore_source_flag_poles(",
    "bool restore_source_constructed_state(",
    "source_variable_4",
))
require(ROOT / "source/world.cpp", (
    '#include "minidayz/source_flag_pole.hpp"',
    "bool WorldSystem::add_source_flag_pole(",
    "world_source::kSourceFlagPoleObject",
    "world_source::kSourceLockpickGate",
    "bool WorldSystem::open_source_picked_gate(",
    "append_source_flag_pole(",
    "bool WorldSystem::set_source_flag_pole_raised(",
    "bool WorldSystem::cycle_source_flag_pole_dye(",
    "bool WorldSystem::dismantle_source_flag_pole(",
    "std::vector<SourceFlagPole> WorldSystem::capture_source_flag_poles(",
    "bool WorldSystem::restore_source_constructed_state(",
    "bool WorldSystem::restore_source_flag_poles(",
))
require(ROOT / "source/world_visual_save.cpp", (
    "kFlagVersion=7u",
    "kMaxConstructedFlagPoles=256u",
    "encode_flag_pole(",
    "decode_flag_pole(",
    "capture_source_flag_poles()",
    "restore_source_constructed_state(",
))
require(ROOT / "include/minidayz/stage2_audio.hpp", (
    "zippero, trapBear0",
))
require(ROOT / "source/stage2_audio.cpp", (
    '"romfs:/wav/zippero.wav"',
    '"romfs:/wav/trap_bear_0.wav"',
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
# Object 1527 decoded art sheets are still absent from the committed catalog.
assert 1527 not in objects

# Decoded hsladjust shader: exact dye triangles and processed cloth pixels.
assert flag_cloth_dye.source_flag_cloth_color(0) == (0.0, 0.0, 160.0)
assert flag_cloth_dye.source_flag_cloth_color(1) == (0.0, 100.0, 100.0)
assert flag_cloth_dye.source_flag_cloth_color(7) == (50.0, 100.0, 100.0)
assert flag_cloth_dye.source_flag_cloth_color(13) == (0.0, 0.0, 45.0)
assert flag_cloth_dye.source_flag_cloth_color(99) == (0.0, 0.0, 160.0)
base_pixel = (178, 45, 36, 255)
expected = {
    0: (255, 255, 255, 255),
    1: (178, 45, 36, 255),
    2: (178, 116, 36, 255),
    4: (98, 178, 36, 255),
    7: (36, 169, 178, 255),
    13: (0, 0, 0, 255),
}
for dye, rgb in expected.items():
    got = flag_cloth_dye.apply_hsladjust(*base_pixel, dye)
    assert got == rgb, (dye, got, rgb)
assert flag_cloth_dye.apply_hsladjust(120, 29, 22, 255, 0) == (224, 224, 224, 255)
assert flag_cloth_dye.apply_hsladjust(0, 0, 0, 0, 7) == (0, 0, 0, 0)
assert flag_cloth_dye.apply_hsladjust(178, 45, 36, 128, 13)[3] == 128
from PIL import Image
with Image.open(ROOT / "assets/gfx/flag_cloth.png") as cloth:
    dye7 = flag_cloth_dye.dye_cloth_image(cloth, 7)
    assert dye7.size == (42, 13)
    assert dye7.getpixel((0, 3)) == (36, 169, 178, 255)
    assert dye7.getpixel((7, 0)) == (0, 0, 0, 0)
    dye1 = flag_cloth_dye.dye_cloth_image(cloth, 1)
    assert dye1.tobytes() == cloth.convert("RGBA").tobytes()

catalog = json.loads((ROOT / "data/stage1/unity_302_item_catalog.json").read_text(encoding="utf-8"))
items = {int(row["item_id"]): row for row in catalog["items"]}
assert items[795]["name"] == "Lockpick"
assert "shut house door" in items[795]["description"]
assert items[796]["name"] == "Flag Pole Kit"
assert "flag pole" in items[796]["description"]
print("PASS Unity 3.0.2 Lockpick 795 and Flag Pole Kit 796 source contract")
