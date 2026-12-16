#!/usr/bin/env python3
"""Pin source placement and pickup for Frying Pan 132 and Hatchet 785.

Uses root item_activate branches 3244294075300293 and 194400566705092,
pickup events 5831303946950427 and 837716563443743, and the player var45
in-vehicle state from vehicle overlap event 174413933392514 / exit events.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

HEADER = ROOT / "include/minidayz/source_ground_place_items.hpp"


def find(x, target, path=()):
    if isinstance(x, list):
        if len(x) >= 7 and x[4] == target:
            return path
        for i, value in enumerate(x):
            if isinstance(value, list):
                found = find(value, target, path + (i,))
                if found is not None:
                    return found
    return None


def node_at(root, path):
    value = root
    for i in path:
        value = value[i]
    return value


def compact(value):
    return json.dumps(value, separators=(",", ":"))


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    header = HEADER.read_text()

    # Root item_activate branches.
    item_root = data[6][0][1][484][7][9][7][2]
    pan = [c for c in item_root[7]
           if isinstance(c, list) and len(c) >= 7 and
           c[4] == 3244294075300293 and "[7,[0,132]]" in compact(c[5])]
    assert len(pan) == 1, "Frying Pan 132 branch missing or repeated"
    pan_actions = compact(pan[0][6])
    assert "[[4,799],[5,[2,\"items_on_ground\"]],[7,[0,0]]]" in pan_actions
    assert "[799,88,null,6372825343167757,false,[[10,6],[7,[20,189,93,false,null,[[0,1]]]]]]" in pan_actions
    assert '"checkpile"' in pan_actions
    assert "[189,272" not in pan_actions, "pan branch gained return action"

    hatchet = [c for c in item_root[7]
               if isinstance(c, list) and len(c) >= 7 and
               c[4] == 194400566705092 and "[7,[0,785]]" in compact(c[5])]
    assert len(hatchet) == 1, "Hatchet 785 branch missing or repeated"
    h = hatchet[0]
    # Guard true: return "lol" and log code 90.
    guard = [c for c in h[7] if isinstance(c, list) and c[4] == 315499429416988]
    assert len(guard) == 1
    assert "[[10,45]]" in compact(guard[0][5])
    assert "[[7,[2,\"lol\"]]]" in compact(guard[0][6])
    assert "[20,544,119,false,null,[[0,90]]]" in compact(guard[0][6])
    place = [c for c in h[7] if isinstance(c, list) and c[4] == 484495978342060]
    assert len(place) == 1
    place_actions = compact(place[0][6])
    assert "[[4,1391],[5,[2,\"items_on_ground\"]],[7,[0,0]]]" in place_actions
    assert "[1391,88,null,221559073607258,false,[[10,6],[7,[20,189,93,false,null,[[0,1]]]]]]" in place_actions
    assert '"checkpile"' in place_actions
    assert "[189,272" not in place_actions, "hatchet place event gained return action"

    # Frying Pan pickup event: Check_space_inventory(-1,132,object799.var6),
    # clear variables 4/5, destroy 799, checkpile. No check of add result.
    pan_pickup = node_at(data, find(data, 5831303946950427))
    pp = compact(pan_pickup)
    assert "[[4,799]]" in compact(pan_pickup[5])
    assert "[7,[0,-1]],[7,[0,132]],[7,[21,799,false,null,6]]" in pp
    assert "[181,88,null,8400673227000057,false,[[10,4],[7,[0,0]]]]" in pp
    assert "[181,88,null,2259105854997904,false,[[10,5],[7,[0,-1]]]]" in pp
    assert "[799,53,null,987646633154829,false]" in pp
    assert '"checkpile"' in pp

    # Romero 785 pickup is the pistol-18 menu event. Family 1030 contains
    # ground objects 799 and 1391; the picked instance's var6 condition is
    # checked against inventory space, then that instance is destroyed.
    objects = data[3]
    families = data[4]
    for obj in (799, 1391):
        member_families = [f[0] for f in families
                           if isinstance(f, list) and len(f) > 1 and obj in f[1:]]
        assert 1030 in member_families and 1039 in member_families, (
            f"object {obj} family membership changed: {member_families}")
        assert objects[obj][0].startswith("t")
    # The shared weapon-pickup event UID is repeated for pistol-1..pistol-18;
    # pistol-18 (path index 162) is the event that restores item 785.
    pickup_path = (6, 0, 1, 488, 7, 9, 7, 32, 7, 162, 7, 0)
    hatchet_pickup = node_at(data, pickup_path)
    assert hatchet_pickup[4] == 837716563443743
    hp = compact(hatchet_pickup)
    assert "[1030,92,null,0,false,false,true,666306114967768,false,[[0,[21,181,false,null,43]]]]" in compact(hatchet_pickup[5])
    assert "[7,[0,-1]],[7,[0,785]],[7,[21,1030,false,null,6]]" in hp
    assert "[1030,53,null,775246165879472,false]" in hp
    assert "[181,88,null,118499746431450,false,[[10,44],[7,[0,0]]]]" in hp
    assert "[181,88,null,171903058989267,false,[[10,43],[7,[0,-1]]]]" in hp
    assert '"Eject_pistol"' in hp and '"xiexiapj"' in hp and '"Switch_to_melee"' in hp
    # The pickup action is inside the pistol-18 submenu event.
    menu = node_at(data, pickup_path[:-2])
    assert '"pistol-18"' in compact(menu[5])
    assert node_at(data, (6, 0, 1, 488, 7, 9, 7, 32, 7, 145, 7, 0))[4] == 837716563443743

    # Player var45 is the in-vehicle boolean. Entering vehicle object1067 sets
    # it true; exit/stats state events set it false.
    enter = node_at(data, find(data, 174413933392514))
    assert "[[4,1067]]" in compact(enter[5])
    assert "[181,161,null,966006058792380,false,[[10,45],[3,1]]]" in compact(enter[6])
    for exit_uid in (835288171637660, 465795163771725,
                     228888708525498, 374779095558327):
        exit_event = node_at(data, find(data, exit_uid))
        assert "[[10,45],[3,0]]" in compact(exit_event[6]), (
            f"vehicle exit {exit_uid} no longer clears var45")

    # Header contract constants.
    for text in (
        "kSourceFryingPanItemId = 132",
        "kSourceFryingPanGroundObject = 799",
        "kSourceRomeroHatchetItemId = 785",
        "kSourceRomeroHatchetGroundObject = 1391",
        "kSourceFryingPanPlaceBranch = 3244294075300293",
        "kSourceFryingPanPickupEvent = 5831303946950427",
        "kSourceRomeroPlaceBranch = 194400566705092",
        "kSourceRomeroPickupMenuEvent = 837716563443743",
        "kSourcePlayerInVehicleVariable = 45",
        "kSourceGroundConditionVariable = 6",
        "kSourceRomeroBlockedLogCode = 90",
    ):
        assert text in header, f"missing header constant: {text}"

    print("ground place items 132/785 source: PASS "
          "(condition var6, var45 in-vehicle guard, no space loses item)")


if __name__ == "__main__":
    main()
