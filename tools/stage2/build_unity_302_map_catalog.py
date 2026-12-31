#!/usr/bin/env python3
"""Build the Unity 3.0.2 map rule and baked map data header.

Reads data/stage1/unity_302_map_catalog.json, which contains the decoded
Unity 3.0.2 map rules and the decoded maps_decoded.json chernarus64 data.
No gameplay values or art are invented here. Use --check to verify that the
generated header matches the checked-in data.
"""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DATA_PATH = ROOT / "data/stage1/unity_302_map_catalog.json"
HEADER_PATH = ROOT / "include/minidayz/generated/unity_302_map_catalog.hpp"

DESIGN_CODES = {None: 0, "r47": 1}
TPL_CODES = {None: 0, "airfield": 1}


def c_string(value):
    out = ['"']
    for ch in str(value):
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\r":
            out.append("\\r")
        elif ch == "\t":
            out.append("\\t")
        elif ord(ch) < 32 or ord(ch) == 127:
            out.append("\\%03o" % ord(ch))
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


def load_data():
    data = json.loads(DATA_PATH.read_text(encoding="utf-8"))
    assert data["source_maps_sha256"] == (
        "d1f291a58d27d6f83ce098d74150679647cf5d4b362015403fd710f08c670f61"
    )
    rules = data["map_rules"]
    assert rules["setup_event_uids"] == [3859276903081638, 6153349823496056]
    assert rules["menu_extract_event_uid"] == 224857992938750
    assert rules["menu_extract_buttons"] == {
        "off": 2676013457186248,
        "on": 7671680824088492,
    }
    assert rules["menu_cycle_event_uids"] == [
        8891602108231515,
        8461146660057108,
    ]
    assert rules["map_update_event_uid"] == 3554353293430330
    assert rules["round29_refresh_event_uid"] == 8775954312446556
    assert rules["scaled_profile_event_uids"] == [
        3854740437275218,
        7151969850732377,
    ]
    assert rules["poi_bonus_event_uid"] == 475915567392596
    assert rules["bunker_event_uid"] == 367378369903919
    assert rules["radiation_event_uid"] == 389956509163909
    assert rules["terminal_event_uid"] == 737222181568007
    defaults = rules["defaults"]
    assert defaults == {
        "map_big": 0, "map_loc_mult": 2, "SEED_pubg": 0, "map_fs": 0,
        "map_static": "", "mdz_extract": 0, "ng_extract": 0,
        "mp_no_acid": 0, "isle_rad_roll": 0, "isle_roll_lvl": -1,
        "perk_tarkov": 0, "map_rows": 16, "map_kx": 1, "map_dy": 0,
        "map_dx": 0, "map_left_end": 15, "map_right_start": 17,
        "map_three": 0, "map_ext": 0, "mp_loc_prev": 2,
    }
    assert rules["map_size_by_big"] == {"0": 16, "1": 32, "2": 64}
    assert rules["static_maps"] == ["chernarus64"]
    assert rules["extract_selection"] == {
        "map_static": "chernarus64", "mdz_extract": 1, "map_big": 2,
        "map_loc_mult": 1, "SEED_pubg": 0, "isle_roll_lvl": -1,
        "perk_tarkov": 1,
    }
    assert rules["acid"] == {
        "threshold": 34, "random_max": 100, "mp_no_acid_default": 0,
    }
    assert rules["poi_bonus"] == {
        "first_half_base": 12, "second_half_base": 10,
        "map_kx_scaled": True,
    }
    assert rules["radiation_half_repeat"] == {
        "base": 3, "perk_dao_base": 6, "map_kx_scaled": True,
    }
    assert rules["terminal"] == {
        "sprite": 1113, "x": 17291, "min_y": 1000, "base_max_y": 16500,
        "requires_isle_split": 1, "requires_map_three": 0,
    }
    assert rules["layouts"] == {
        "old_map": {"width": 36850, "height": 20000},
        "old_td": {"width": 36850, "height": 20000},
        "unity_map": {"width": 102400, "height": 70140},
        "unity_td": {"width": 36850, "height": 20000},
        "mapgen_cell_stride": 1020,
        "mapgen_hotspot_origin_x": 700,
        "mapgen_hotspot_origin_y": 320,
    }
    assert set(data["maps"]) == {"chernarus64"}
    return data


def build_world(world_id, world):
    assert world["id"] == world_id == "chernarus64"
    assert world["version"] == 3
    assert world["name"] == "Chernarus"
    assert world["size"] == 64
    assert world["sea"] == 900
    assert world["draftRev"] == 7
    assert world["baked"] == {"from": "one generated world", "at": "2026-11-07"}
    r47 = world["r47"]
    assert r47["plan"] == "2026-11-07" and r47["towns"] == "2026-11-07"
    assert (r47["blocks"], r47["edges"], r47["loops"], r47["gas"],
            r47["bars"], r47["hamlets"], r47["cells"]) == (
        100, 99, 4, 14, 7, 30, 233)
    added = r47["added"]
    assert len(added) == 14
    assert added["village building"] == 1026
    assert added["tree"] == 1222
    assert added["road joined to a town"] == 139

    cells = world["cells"]
    assert len(cells) == world["size"] == 64
    assert all(len(row) == 64 for row in cells)
    assert all(0 <= cell <= 0xffff for row in cells for cell in row)
    assert sum(cell == world["sea"] for row in cells for cell in row) > 0

    names = world["names"]
    assert len(names) == 114
    assert names[0] == {
        "id": "Chernogorsk", "ru": "Черногорск", "type": "Capital",
        "col": 28, "row": 54,
    }
    for name in names:
        assert name["type"] in ("Village", "Marine", "City", "Camp",
                                "Local", "Capital")
        assert 0 <= name["col"] < 64 and 0 <= name["row"] < 64
        assert name["id"] and name["ru"]

    places = world["places"]
    assert len(places) == 3200
    rows = []
    total_elements = 0
    total_tiles = 0
    len5 = 0
    designs = 0
    tpls = 0
    for key, place in sorted(
            places.items(),
            key=lambda item: tuple(int(v) for v in item[0].split(","))):
        col, row = (int(v) for v in key.split(","))
        assert 0 <= col < 63 and 0 <= row < 61
        assert set(place) <= {"els", "tiles", "design", "tpl"}
        design = place.get("design")
        tpl = place.get("tpl")
        assert design in DESIGN_CODES and tpl in TPL_CODES
        designs += design == "r47"
        tpls += tpl == "airfield"
        el_offset = total_elements
        tile_offset = total_tiles
        elements = []
        for element in place.get("els", []):
            assert len(element) in (5, 6)
            if len(element) == 5:
                var1, var2, x, y, var3 = element
                var6 = 0
                len5 += 1
            else:
                var1, var2, x, y, var3, var6 = element
            assert 0 <= var1 <= 0xff and 0 <= var2 <= 0xff
            assert -2147483648 <= x <= 2147483647
            assert -2147483648 <= y <= 2147483647
            assert var3 == 0 and 0 <= var6 <= 0xff
            elements.append((var1, var2, x, y, var3, var6))
        tiles = []
        for tile in place.get("tiles", []):
            family, x, y, value = tile
            assert family == 1066
            assert -32768 <= x <= 32767 and -32768 <= y <= 32767
            assert 0 <= value <= 0xff
            tiles.append((family, x, y, value))
        total_elements += len(elements)
        total_tiles += len(tiles)
        rows.append({
            "col": col, "row": row,
            "element_offset": el_offset, "element_count": len(elements),
            "tile_offset": tile_offset, "tile_count": len(tiles),
            "design": DESIGN_CODES[design], "tpl": TPL_CODES[tpl],
            "elements": elements, "tiles": tiles,
        })
    assert total_elements == 63319 and total_tiles == 77794
    assert len5 == 36 and designs == 389 and tpls == 8
    assert rows[0]["col"] == 0 and rows[0]["row"] == 0
    p49 = next(r for r in rows if (r["col"], r["row"]) == (49, 11))
    assert p49["tpl"] == 1 and p49["design"] == 0
    assert p49["element_count"] == 74 and p49["tile_count"] == 80
    assert p49["elements"][0] == (4, 9, -270, -70, 0, 0)
    assert p49["elements"][-1] == (7, 128, -260, 100, 0, 0)
    assert p49["tiles"][0] == (1066, 430, -110, 15)
    p53 = next(r for r in rows if (r["col"], r["row"]) == (53, 11))
    assert (3, 3, -49, -70, 0, 0) in p53["elements"]
    assert len({(r["col"], r["row"]) for r in rows}) == len(rows)
    return {
        "id": world["id"], "name": world["name"],
        "version": world["version"], "size": world["size"],
        "sea": world["sea"], "baked_from": world["baked"]["from"],
        "baked_at": world["baked"]["at"], "draft_rev": world["draftRev"],
        "plan": r47["plan"], "towns": r47["towns"],
        "blocks": r47["blocks"], "edges": r47["edges"],
        "loops": r47["loops"], "gas": r47["gas"], "bars": r47["bars"],
        "hamlets": r47["hamlets"], "r47_cells": r47["cells"],
        "added": list(added.items()),
        "cells": cells, "names": names, "places": rows,
        "elements": [e for r in rows for e in r["elements"]],
        "tiles": [t for r in rows for t in r["tiles"]],
    }


def generate(data):
    rules = data["map_rules"]
    worlds = [build_world(world_id, world)
              for world_id, world in sorted(data["maps"].items())]
    lines = []
    add = lines.append
    add("#pragma once")
    add("// Generated by tools/stage2/build_unity_302_map_catalog.py.")
    add("// Source: data/stage1/unity_302_map_catalog.json (Unity 3.0.2 decoded map rules and chernarus64).")
    add("// Do not edit by hand; regenerate with the tool.")
    add("#include <cstddef>")
    add("#include <cstdint>")
    add("")
    add("namespace minidayz::unity302_map {")
    add("")
    add("inline constexpr std::uint64_t kUnity302MapSetupEventUid = %dULL;" % rules["setup_event_uids"][0])
    add("inline constexpr std::uint64_t kUnity302MapSetupDuplicateEventUid = %dULL;" % rules["setup_event_uids"][1])
    add("inline constexpr std::uint64_t kUnity302MapMenuExtractEventUid = %dULL;" % rules["menu_extract_event_uid"])
    add("inline constexpr std::uint64_t kUnity302MapMenuExtractOffEventUid = %dULL;" % rules["menu_extract_buttons"]["off"])
    add("inline constexpr std::uint64_t kUnity302MapMenuExtractOnEventUid = %dULL;" % rules["menu_extract_buttons"]["on"])
    add("inline constexpr std::uint64_t kUnity302MapMenuCycleEventUidA = %dULL;" % rules["menu_cycle_event_uids"][0])
    add("inline constexpr std::uint64_t kUnity302MapMenuCycleEventUidB = %dULL;" % rules["menu_cycle_event_uids"][1])
    add("inline constexpr std::uint64_t kUnity302MapUpdateEventUid = %dULL;" % rules["map_update_event_uid"])
    add("inline constexpr std::uint64_t kUnity302MapRound29EventUid = %dULL;" % rules["round29_refresh_event_uid"])
    add("inline constexpr std::uint64_t kUnity302MapScaledProfileEventUidA = %dULL;" % rules["scaled_profile_event_uids"][0])
    add("inline constexpr std::uint64_t kUnity302MapScaledProfileEventUidB = %dULL;" % rules["scaled_profile_event_uids"][1])
    add("inline constexpr std::uint64_t kUnity302MapPoiBonusEventUid = %dULL;" % rules["poi_bonus_event_uid"])
    add("inline constexpr std::uint64_t kUnity302MapBunkerEventUid = %dULL;" % rules["bunker_event_uid"])
    add("inline constexpr std::uint64_t kUnity302MapRadiationEventUid = %dULL;" % rules["radiation_event_uid"])
    add("inline constexpr std::uint64_t kUnity302MapTerminalEventUid = %dULL;" % rules["terminal_event_uid"])
    add("")
    add("inline constexpr int kUnity302MapDefaultMapBig = %d;" % rules["defaults"]["map_big"])
    add("inline constexpr int kUnity302MapDefaultMapLocMult = %d;" % rules["defaults"]["map_loc_mult"])
    add("inline constexpr int kUnity302MapDefaultSeedPubg = %d;" % rules["defaults"]["SEED_pubg"])
    add("inline constexpr int kUnity302MapDefaultMapFs = %d;" % rules["defaults"]["map_fs"])
    add("inline constexpr int kUnity302MapDefaultMdzExtract = %d;" % rules["defaults"]["mdz_extract"])
    add("inline constexpr int kUnity302MapDefaultNgExtract = %d;" % rules["defaults"]["ng_extract"])
    add("inline constexpr int kUnity302MapDefaultMapNoAcid = %d;" % rules["defaults"]["mp_no_acid"])
    add("inline constexpr int kUnity302MapDefaultIsleRadRoll = %d;" % rules["defaults"]["isle_rad_roll"])
    add("inline constexpr int kUnity302MapDefaultIsleRollLvl = %d;" % rules["defaults"]["isle_roll_lvl"])
    add("inline constexpr int kUnity302MapDefaultPerkTarkov = %d;" % rules["defaults"]["perk_tarkov"])
    add("inline constexpr int kUnity302MapDefaultMapRows = %d;" % rules["defaults"]["map_rows"])
    add("inline constexpr int kUnity302MapDefaultMapKx = %d;" % rules["defaults"]["map_kx"])
    add("inline constexpr int kUnity302MapDefaultMapDy = %d;" % rules["defaults"]["map_dy"])
    add("inline constexpr int kUnity302MapDefaultMapDx = %d;" % rules["defaults"]["map_dx"])
    add("inline constexpr int kUnity302MapDefaultMapLeftEnd = %d;" % rules["defaults"]["map_left_end"])
    add("inline constexpr int kUnity302MapDefaultMapRightStart = %d;" % rules["defaults"]["map_right_start"])
    add("inline constexpr int kUnity302MapDefaultMapThree = %d;" % rules["defaults"]["map_three"])
    add("inline constexpr int kUnity302MapDefaultMapExt = %d;" % rules["defaults"]["map_ext"])
    add("inline constexpr int kUnity302MapDefaultMpLocPrev = %d;" % rules["defaults"]["mp_loc_prev"])
    add("inline constexpr int kUnity302MapSize16 = %d;" % rules["map_size_by_big"]["0"])
    add("inline constexpr int kUnity302MapSize32 = %d;" % rules["map_size_by_big"]["1"])
    add("inline constexpr int kUnity302MapSize64 = %d;" % rules["map_size_by_big"]["2"])
    add("inline constexpr int kUnity302MapExtractMapBig = %d;" % rules["extract_selection"]["map_big"])
    add("inline constexpr int kUnity302MapExtractLocMult = %d;" % rules["extract_selection"]["map_loc_mult"])
    add("inline constexpr int kUnity302MapExtractSeedPubg = %d;" % rules["extract_selection"]["SEED_pubg"])
    add("inline constexpr int kUnity302MapExtractIsleRollLvl = %d;" % rules["extract_selection"]["isle_roll_lvl"])
    add("inline constexpr int kUnity302MapExtractPerkTarkov = %d;" % rules["extract_selection"]["perk_tarkov"])
    add("inline constexpr int kUnity302MapExtractMdzExtract = %d;" % rules["extract_selection"]["mdz_extract"])
    add("inline constexpr const char* kUnity302MapExtractStaticName = %s;" % c_string(rules["extract_selection"]["map_static"]))
    add("inline constexpr int kUnity302MapAcidThreshold = %d;" % rules["acid"]["threshold"])
    add("inline constexpr int kUnity302MapAcidRandomMax = %d;" % rules["acid"]["random_max"])
    add("inline constexpr int kUnity302MapPoiFirstHalfBase = %d;" % rules["poi_bonus"]["first_half_base"])
    add("inline constexpr int kUnity302MapPoiSecondHalfBase = %d;" % rules["poi_bonus"]["second_half_base"])
    add("inline constexpr int kUnity302MapRadiationHalfBase = %d;" % rules["radiation_half_repeat"]["base"])
    add("inline constexpr int kUnity302MapRadiationPerkDaoBase = %d;" % rules["radiation_half_repeat"]["perk_dao_base"])
    add("inline constexpr int kUnity302MapTerminalSprite = %d;" % rules["terminal"]["sprite"])
    add("inline constexpr int kUnity302MapTerminalX = %d;" % rules["terminal"]["x"])
    add("inline constexpr int kUnity302MapTerminalMinY = %d;" % rules["terminal"]["min_y"])
    add("inline constexpr int kUnity302MapTerminalBaseMaxY = %d;" % rules["terminal"]["base_max_y"])
    add("inline constexpr int kUnity302MapTerminalRequiresIsleSplit = %d;" % rules["terminal"]["requires_isle_split"])
    add("inline constexpr int kUnity302MapTerminalRequiresMapThree = %d;" % rules["terminal"]["requires_map_three"])
    add("inline constexpr int kUnity302MapOldWidth = %d;" % rules["layouts"]["old_map"]["width"])
    add("inline constexpr int kUnity302MapOldHeight = %d;" % rules["layouts"]["old_map"]["height"])
    add("inline constexpr int kUnity302MapOldTdWidth = %d;" % rules["layouts"]["old_td"]["width"])
    add("inline constexpr int kUnity302MapOldTdHeight = %d;" % rules["layouts"]["old_td"]["height"])
    add("inline constexpr int kUnity302MapUnityWidth = %d;" % rules["layouts"]["unity_map"]["width"])
    add("inline constexpr int kUnity302MapUnityHeight = %d;" % rules["layouts"]["unity_map"]["height"])
    add("inline constexpr int kUnity302MapUnityTdWidth = %d;" % rules["layouts"]["unity_td"]["width"])
    add("inline constexpr int kUnity302MapUnityTdHeight = %d;" % rules["layouts"]["unity_td"]["height"])
    add("inline constexpr int kUnity302MapGenCellStride = %d;" % rules["layouts"]["mapgen_cell_stride"])
    add("inline constexpr int kUnity302MapGenHotspotOriginX = %d;" % rules["layouts"]["mapgen_hotspot_origin_x"])
    add("inline constexpr int kUnity302MapGenHotspotOriginY = %d;" % rules["layouts"]["mapgen_hotspot_origin_y"])
    add("")
    add("inline constexpr std::size_t kUnity302MapWorldCount = %d;" % len(worlds))
    add("")
    add("struct Unity302MapName {")
    add("    const char* id;")
    add("    const char* ru;")
    add("    const char* type;")
    add("    std::uint8_t col;")
    add("    std::uint8_t row;")
    add("};")
    add("")
    add("struct Unity302MapPlace {")
    add("    std::uint8_t col;")
    add("    std::uint8_t row;")
    add("    std::uint32_t element_offset;")
    add("    std::uint32_t element_count;")
    add("    std::uint32_t tile_offset;")
    add("    std::uint32_t tile_count;")
    add("    std::uint8_t design; // 0 none, 1 r47")
    add("    std::uint8_t tpl; // 0 none, 1 airfield")
    add("};")
    add("")
    add("struct Unity302MapElement {")
    add("    std::uint8_t var1;")
    add("    std::uint8_t var2;")
    add("    std::int32_t x;")
    add("    std::int32_t y;")
    add("    std::uint8_t var3;")
    add("    std::uint8_t var6;")
    add("};")
    add("")
    add("struct Unity302MapTile {")
    add("    std::uint16_t family;")
    add("    std::int16_t x;")
    add("    std::int16_t y;")
    add("    std::uint8_t value;")
    add("};")
    add("")
    add("struct Unity302MapR47Added {")
    add("    const char* name;")
    add("    std::uint16_t count;")
    add("};")
    add("")
    add("struct Unity302MapWorldInfo {")
    add("    const char* id;")
    add("    const char* name;")
    add("    std::uint16_t version;")
    add("    std::uint8_t size;")
    add("    std::uint16_t sea;")
    add("    const char* baked_from;")
    add("    const char* baked_at;")
    add("    std::uint16_t draft_rev;")
    add("    const char* r47_plan;")
    add("    const char* r47_towns;")
    add("    std::uint16_t r47_blocks;")
    add("    std::uint16_t r47_edges;")
    add("    std::uint16_t r47_loops;")
    add("    std::uint16_t r47_gas;")
    add("    std::uint16_t r47_bars;")
    add("    std::uint16_t r47_hamlets;")
    add("    std::uint16_t r47_cells;")
    add("    const Unity302MapR47Added* r47_added;")
    add("    std::size_t r47_added_count;")
    add("    const std::uint16_t* cells;")
    add("    const Unity302MapName* names;")
    add("    std::size_t name_count;")
    add("    const Unity302MapPlace* places;")
    add("    std::size_t place_count;")
    add("    const Unity302MapElement* elements;")
    add("    std::size_t element_count;")
    add("    const Unity302MapTile* tiles;")
    add("    std::size_t tile_count;")
    add("};")
    add("")
    for world in worlds:
        prefix = "kUnity302" + world["id"].capitalize().replace("64", "64")
        add("inline constexpr std::uint16_t %sCells[%d] = {" % (
            prefix, world["size"] * world["size"]))
        flat = [cell for row in world["cells"] for cell in row]
        for i in range(0, len(flat), 32):
            add("    " + ",".join(str(v) for v in flat[i:i + 32]) + ",")
        add("};")
        add("")
        add("inline constexpr Unity302MapName %sNames[%d] = {" % (
            prefix, len(world["names"])))
        for name in world["names"]:
            add("    {%s,%s,%s,%d,%d}," % (
                c_string(name["id"]), c_string(name["ru"]),
                c_string(name["type"]), name["col"], name["row"]))
        add("};")
        add("")
        add("inline constexpr Unity302MapElement %sElements[%d] = {" % (
            prefix, len(world["elements"])))
        for e in world["elements"]:
            add("    {%d,%d,%d,%d,%d,%d}," % e)
        add("};")
        add("")
        add("inline constexpr Unity302MapTile %sTiles[%d] = {" % (
            prefix, len(world["tiles"])))
        for t in world["tiles"]:
            add("    {%d,%d,%d,%d}," % t)
        add("};")
        add("")
        add("inline constexpr Unity302MapPlace %sPlaces[%d] = {" % (
            prefix, len(world["places"])))
        for place in world["places"]:
            add("    {%d,%d,%d,%d,%d,%d,%d,%d}," % (
                place["col"], place["row"], place["element_offset"],
                place["element_count"], place["tile_offset"],
                place["tile_count"], place["design"], place["tpl"]))
        add("};")
        add("")
        add("inline constexpr Unity302MapR47Added %sR47Added[%d] = {" % (
            prefix, len(world["added"])))
        for name, count in world["added"]:
            add("    {%s,%d}," % (c_string(name), count))
        add("};")
        add("")
        add("inline constexpr Unity302MapWorldInfo %sInfo = {" % prefix)
        add("    %s," % c_string(world["id"]))
        add("    %s," % c_string(world["name"]))
        add("    %d, %d, %d," % (world["version"], world["size"], world["sea"]))
        add("    %s, %s," % (c_string(world["baked_from"]),
                             c_string(world["baked_at"])))
        add("    %d," % world["draft_rev"])
        add("    %s, %s," % (c_string(world["plan"]),
                             c_string(world["towns"])))
        add("    %d, %d, %d, %d, %d, %d, %d," % (
            world["blocks"], world["edges"], world["loops"], world["gas"],
            world["bars"], world["hamlets"], world["r47_cells"]))
        add("    %sR47Added, %d," % (prefix, len(world["added"])))
        add("    %sCells, %sNames, %d," % (
            prefix, prefix, len(world["names"])))
        add("    %sPlaces, %d," % (prefix, len(world["places"])))
        add("    %sElements, %d," % (prefix, len(world["elements"])))
        add("    %sTiles, %d" % (prefix, len(world["tiles"])))
        add("};")
        add("")
    add("inline constexpr const Unity302MapWorldInfo kUnity302MapWorlds[kUnity302MapWorldCount] = {")
    for world in worlds:
        prefix = "kUnity302" + world["id"].capitalize()
        add("    %sInfo," % prefix)
    add("};")
    add("")
    add("} // namespace minidayz::unity302_map")
    add("")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    text = generate(load_data())
    if args.check:
        current = HEADER_PATH.read_text(encoding="utf-8") if HEADER_PATH.exists() else ""
        if current != text:
            raise SystemExit("unity_302_map_catalog.hpp is out of date")
        print("unity_302_map_catalog.hpp is up to date")
        return
    HEADER_PATH.parent.mkdir(parents=True, exist_ok=True)
    HEADER_PATH.write_text(text, encoding="utf-8")
    print("Wrote", HEADER_PATH, len(text), "bytes")


if __name__ == "__main__":
    main()
