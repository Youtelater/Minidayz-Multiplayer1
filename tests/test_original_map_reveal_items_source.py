#!/usr/bin/env python3
"""Verify the original Map Notes 113 and Radio 75 / Radio_scan source."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode, strings


def find_uid(events, uid):
    for event in events if isinstance(events, list) else []:
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        if event[4] == uid:
            return event
        if len(event) > 7 and isinstance(event[7], list):
            found = find_uid(event[7], uid)
            if found is not None:
                return found
    return None


def find_function(project, name):
    hits = []

    def visit(events):
        for event in events if isinstance(events, list) else []:
            if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
                continue
            for condition in event[5] if isinstance(event[5], list) else []:
                if (isinstance(condition, list) and len(condition) > 9 and
                        condition[:2] == [189, 40] and
                        name in strings(condition[9:])):
                    hits.append(event)
            if len(event) > 7 and isinstance(event[7], list):
                visit(event[7])

    for sheet in project[6]:
        visit(sheet[1])
    assert len(hits) == 1, (name, len(hits))
    return hits[0]


def children(event):
    return event[7] if len(event) > 7 and isinstance(event[7], list) else []


def actions(event):
    return event[6] if isinstance(event[6], list) else []


def has_action(event, obj, cmd, params):
    return any(a[:2] == [obj, cmd] and a[5] == params for a in actions(event))


project = decode((ROOT / "data.deobfuscated.js").read_bytes())

# Item_activate root lives under Game_events.
item_root = project[6][0][1][484][7][9][7][2]
assert item_root[4] == 8381242860269222

# ---- Map Notes 113 branch UID 845025823057917 ----
notes = find_uid([item_root], 845025823057917)
assert notes is not None
assert notes[5] == [[189, 112, None, 0, False, False, False,
                     951338993794662, False,
                     [[0, [0, 0]], [8, 0], [7, [0, 113]]]]]
assert all(a[:2] != [189, 272] for a in actions(notes)), \
    "Map Notes branch must have no return action (caller default removes item)"
notes_body = find_uid(children(notes), 371672079964962)
assert notes_body is not None and notes_body[5] == []
assert not any(c[:2] == [-1, 70] for c in notes_body[5])

# SetBoolInstanceVar action 161 writes exact object variable flags to true.
for obj, var in [(1067, 6), (621, 0), (785, 0), (344, 2),
                 (434, 3), (519, 0)]:
    assert has_action(notes_body, obj, 161, [[10, var], [3, 1]]), (obj, var)
assert has_action(notes_body, -1, 41,
                  [[11, "secret_location_revealed"], [7, [0, 1]]])
# Spawn object 689 on object 629's layer expression at imagepoint 1.
assert has_action(notes_body, 629, 73,
                  [[4, 689], [5, [20, 629, 98, True, None]], [7, [0, 1]]])
assert has_action(notes_body, 689, 99, [[0, [0, 4]]])
assert has_action(notes_body, -1, 41,
                  [[11, "New_game_minimap_tip"], [7, [0, 0]]])
assert has_action(notes_body, -1, 41,
                  [[11, "Pad_last_tab"], [7, [0, 4]]])

# Child checks CurrentLevel >= 4 (opcode 5 is >=), then sets 1113.var0=1.
level_child = find_uid(children(notes), 891016014652532)
assert level_child is not None
assert level_child[5] == [[-1, 46, None, 0, False, False, False,
                           668166308322559, False,
                           [[11, "CurrentLevel"], [8, 5], [7, [0, 4]]]]]
assert has_action(level_child, 1113, 88, [[10, 0], [7, [0, 1]]])

# Map generation persistent reveal event UID 136733379912713.
gen = find_uid(project[6][0][1], 136733379912713)
assert gen is not None
assert gen[5] == [[-1, 46, None, 0, False, False, False,
                   470284600055515, False,
                   [[11, "map_dao"], [8, 1], [7, [0, 0]]]]]
for obj, var in [(1067, 6), (621, 0), (785, 0), (344, 2), (434, 3),
                 (519, 0)]:
    assert has_action(gen, obj, 161, [[10, var], [3, 1]])
assert has_action(gen, -1, 41,
                  [[11, "secret_location_revealed"], [7, [0, 1]]])
assert has_action(gen, 1113, 88, [[10, 0], [7, [0, 1]]])
assert has_action(gen, -1, 41, [[11, "map_dao"], [7, [0, 0]]])
assert not has_action(gen, 629, 73,
                      [[4, 689], [5, [20, 629, 98, True, None]], [7, [0, 1]]])

# ---- Radio 75 branch UID 313155155494256 ----
radio = find_uid([item_root], 313155155494256)
assert radio is not None
assert radio[5] == [[189, 112, None, 0, False, False, False,
                     829786622565210, False,
                     [[0, [0, 0]], [8, 0], [7, [0, 75]]]]]
positive = find_uid(children(radio), 301358271370597)
assert positive is not None
assert positive[5] == [[189, 112, None, 0, False, False, False,
                        301678308041715, False,
                        [[0, [0, 1]], [8, 4], [7, [0, 0]]]]]  # charge > 0
low = find_uid(children(positive), 623455999807429)
assert low is not None
assert low[5] == [[189, 112, None, 0, False, False, False,
                   464936339685562, False,
                   [[0, [0, 1]], [8, 3], [7, [0, 10]]]]]  # charge <= 10
assert actions(low)[0][:2] == [189, 69] and \
    strings(actions(low)[0][5:]) == ["Radio_scan"]
assert actions(low)[1][:2] == [189, 272] and \
    actions(low)[1][5] == [[7, [2, "zero"]]]
assert actions(low)[2] == [189, 69, None, 319732023399336, False,
                           [[1, [2, "Check_space_inventory"]],
                            [13, [7, [0, -1]], [7, [0, 22]], [7, [0, -1]]]]]
high = find_uid(children(positive), 370599476459963)
assert high is not None and high[5][0][:2] == [-1, 70]
assert actions(high)[0][:2] == [189, 69] and \
    strings(actions(high)[0][5:]) == ["Radio_scan"]
assert actions(high)[1] == [189, 272, None, 769672313665306, False,
                            [[7, [18, [12, [5, [20, 189, 93, False, None,
                                              [[0, 1]]], [0, 10]], [0, 0]],
                                      [2, "zero"],
                                      [5, [20, 189, 93, False, None,
                                           [[0, 1]]], [0, 10]]]]]]
zero = find_uid(children(radio), 347098045399921)
assert zero is not None
assert zero[5] == [[189, 112, None, 0, False, False, False,
                    143817018878815, False,
                    [[0, [0, 1]], [8, 0], [7, [0, 0]]]]]  # charge == 0
assert actions(zero)[0][:2] == [189, 69] and \
    "83" in json.dumps(actions(zero)[0][5], separators=(",", ":"))
assert actions(zero)[1][:2] == [189, 272] and \
    actions(zero)[1][5] == [[7, [2, "zero"]]]
assert not any(a[:2] == [189, 69] and strings(a[5:]) == ["Radio_scan"]
               for a in actions(zero))
negative = find_uid(children(radio), 174110638886708)
assert negative is not None
assert negative[5] == [[189, 112, None, 0, False, False, False,
                        844991256244263, False,
                        [[0, [0, 1]], [8, 2], [7, [0, 0]]]]]  # charge < 0
assert actions(negative)[0][:2] == [189, 69] and \
    actions(negative)[0][5] == [[1, [2, "Check_space_inventory"]],
                                [13, [7, [0, -1]], [7, [0, 22]],
                                 [7, [0, -1]]]]
assert "83" in json.dumps(actions(negative)[1][5], separators=(",", ":"))
assert actions(negative)[2][:2] == [189, 272] and \
    actions(negative)[2][5] == [[7, [2, "zero"]]]

# ---- Radio_scan function UID 366744068234562 ----
scan = find_function(project, "Radio_scan")
assert scan[4] == 366744068234562
scan_children = children(scan)
assert any(isinstance(c, list) and c[1] == "smth_found"
           for c in scan_children)
scan_branches = [c for c in scan_children
                 if isinstance(c, list) and len(c) >= 7 and c[0] == 0]

def distance_branch(obj):
    for event in scan_branches:
        cond = event[5][0] if event[5] else []
        if (len(cond) > 9 and cond[:2] == [-1, 89] and
                cond[9][0] == [4, obj] and cond[9][2] == [8, 3] and
                cond[9][3] == [7, [0, 5000]]):
            return event
    raise AssertionError(obj)

b344 = distance_branch(344)
b434 = distance_branch(434)
b434_again = None
distance_hits = []
for event in scan_branches:
    cond = event[5][0] if event[5] else []
    if (len(cond) > 9 and cond[:2] == [-1, 89] and
            isinstance(cond[9][2], list) and cond[9][2][0] == 8):
        distance_hits.append((cond[9][0], cond[9][2], cond[9][3]))
assert distance_hits == [([4, 344], [8, 3], [7, [0, 5000]]),
                         ([4, 434], [8, 3], [7, [0, 5000]]),
                         ([4, 434], [8, 3], [7, [0, 5000]])], distance_hits
assert not any(cond == [4, 785] for cond, _, _ in distance_hits)

for branch, marker, var, pin in [(b344, 344, 2, True),
                                 (b434, 434, 3, True)]:
    assert has_action(branch, 629, 73,
                      [[4, 689], [5, [20, 629, 98, True, None]], [7, [0, 1]]])
    assert has_action(branch, 689, 99, [[0, [0, 4]]])
    assert has_action(branch, -1, 41,
                      [[11, "New_game_minimap_tip"], [7, [0, 0]]])
    assert any(a[:2] == [187, 81] and "radio_noise" in
               json.dumps(a[5], separators=(",", ":")) for a in actions(branch))
    assert has_action(branch, -1, 41, [[11, "smth_found"], [7, [0, 1]]])
    pick = find_uid(children(branch), 278696269640490 if marker == 344
                    else 207069640246117)
    assert pick is not None
    assert pick[5][0][:2] == [-1, 90] and pick[5][0][9] == [[4, marker]]
    assert has_action(pick, marker, 161, [[10, var], [3, 1]])

# Third distance branch is object 434 again and writes 785.var0 with no pin.
b785 = scan_branches[2]
assert has_action(b785, 785, 161, [[10, 0], [3, 1]])
assert has_action(b785, -1, 41,
                  [[11, "New_game_minimap_tip"], [7, [0, 0]]])
assert any(a[:2] == [187, 81] and "radio_noise" in
           json.dumps(a[5], separators=(",", ":")) for a in actions(b785))
assert has_action(b785, -1, 41, [[11, "smth_found"], [7, [0, 1]]])
assert not any(a[:2] == [629, 73] for a in actions(b785))

final_found = find_uid(children(scan), 680810724519189)
assert final_found is not None
assert final_found[5][0][9] == [[11, "smth_found"], [8, 0], [7, [0, 1]]]
assert "85" in json.dumps(actions(final_found)[0][5],
                          separators=(",", ":"))
assert any(a[:2] == [187, 81] and "radio_noise" in
           json.dumps(a[5], separators=(",", ":"))
           for a in actions(final_found))
final_else = find_uid(children(scan), 637280146525225)
assert final_else is not None and final_else[5][0][:2] == [-1, 70]
assert "84" in json.dumps(actions(final_else)[0][5],
                          separators=(",", ":"))
assert any(a[:2] == [187, 81] and "radio_noise" in
           json.dumps(a[5], separators=(",", ":"))
           for a in actions(final_else))

# Header binds the same source facts.
header = (ROOT / "include/minidayz/source_map_reveal_items.hpp").read_text()
for literal in [
    "kSourceMapNotesItemId = 113",
    "kSourceRadioItemId = 75",
    "kSourceBatteryItemId = 22",
    "kSourceRadioScanRange = 5000.0f",
    "kSourceRadioScanCost = 10",
    "kSourceMapNotesPadTab = 4",
    "kSourceMapNotesPinFrame = 4",
    "kSourceMapNotesLevelThreshold = 4",
    "apply_source_map_notes",
    "apply_source_map_generation_reveal",
    "source_radio_scan",
    "source_radio_use",
]:
    assert literal in header, literal

print("map notes 113 / radio 75 source: PASS "
      "(reveal flags, level>=4 terminal, pin frame4, scan 344/434 typo, charge/battery)")
