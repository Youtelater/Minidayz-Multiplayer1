#!/usr/bin/env python3
"""Verify focused Unity 3.0.2 Compass 1091 HUD, item and save wiring."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def require(path: Path, needles: tuple[str, ...]) -> None:
    text = path.read_text(encoding="utf-8")
    for needle in needles:
        if needle not in text:
            raise SystemExit(f"Missing {needle!r} in {path.relative_to(ROOT)}")


require(ROOT / "include/minidayz/source_compass.hpp", (
    "kItemId = 1091",
    "kHudObject = 1837",
    "kPanelObject = 1589",
    "kStaminaObject = 1590",
    "kBarObject = 2",
    "kVitalObject = 27",
    "kDarkTextObject = 1617",
    "kLightTextObject = 1618",
    "kTickSeconds = 0.06f",
    "kUseBranch = 4107279245895499ULL",
    "kUseActiveCheck = 1829291860921065ULL",
    "kUseStartBranch = 975985796492800ULL",
    "kHudTapBranch = 2888800131272595ULL",
    "kRemoveRowBranch = 3131414190307015ULL",
    '"N", "NE", "E", "SE", "S", "SW", "W", "NW"',
    '"You already use a compass."',
    '"Compass in use: your heading shows under the stamina bar. "',
    '"Tap its icon to take it off."',
    '"Remove compass"',
    '"Compass taken off."',
    "kPickRifleGain = 0.39810717f",
    "source_compass_heading_degrees(",
    "source_compass_direction(",
    "source_compass_rounded_degrees(",
    "source_compass_text(",
    "source_compass_icon_center_x(",
    "source_compass_panel_center_y(",
    "source_compass_activation_value(",
))
require(ROOT / "source/main.cpp", (
    '"minidayz/source_compass.hpp"',
    "use_source_compass(",
    "remove_source_compass(",
    "render_source_compass(",
    "update_source_compass(",
    "source_compass_active_",
    "kNavCompass",
    "kCompassRemovePopup",
    "kAlreadyUseMessage",
    "kUseMessage",
    "kTakenOffMessage",
    "kRemoveRowMessage",
    "OriginalWorldSound::compassPickRifle",
    "if(id==minidayz::source_compass::kItemId)label=\"Use\";",
    "source_compass_remove_open_",
))
require(ROOT / "include/minidayz/save_game.hpp", (
    "source_compass_active",
))
require(ROOT / "source/save_game.cpp", (
    "kCompassPrefix=0x3d",
    "write_compass_trailer",
    "next==kCompassPrefix",
    "source_compass_active",
))
require(ROOT / "include/minidayz/inventory_touch_layout.hpp", (
    "kNavCompass",
    "kCompassRemovePopup",
))
require(ROOT / "source/stage2_audio.cpp", (
    "romfs:/wav/pick_rifle.wav",
    "compassPickRifle",
    "0.39810717f",
))
require(ROOT / "include/minidayz/stage2_audio.hpp", (
    "compassPickRifle",
))
print("PASS Unity 3.0.2 Compass 1091 HUD, item and save wiring")
