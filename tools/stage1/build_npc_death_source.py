#!/usr/bin/env python3
"""Verify the decoded root NPC death rules used by source_npc_death.hpp.

Reads the tracked root data.deobfuscated.js and, when the reference checkout
is present, the Unity 3.0.2 project_decoded.json. Fails if the raw event no
longer matches the decoded values documented in the header.
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
UNITY = ROOT.parent / "unity_apk" / "project_decoded.json"
EVENT_UID = 5981886151615424


def load_old():
    raw = (ROOT / "data.deobfuscated.js").read_bytes().decode("utf-8-sig")
    raw = re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-", raw)
    return json.loads(raw)["project"]


def load_new():
    if not UNITY.exists():
        return None
    return json.loads(UNITY.read_text(encoding="utf-8"))["project"]


def norm(value):
    if isinstance(value, float) and value.is_integer():
        return int(value)
    if isinstance(value, list):
        return [norm(v) for v in value]
    if isinstance(value, dict):
        return {k: norm(v) for k, v in value.items()}
    if isinstance(value, str) and re.fullmatch(r"\d{10,}", value):
        return int(value)
    return value


def uid(value):
    try:
        return int(value)
    except Exception:
        return value


def index_project(project):
    sheets = {name: entries for name, entries in project[6]}

    def walk(events, sheet):
        for event in events if isinstance(events, list) else []:
            if isinstance(event, list) and len(event) >= 7 and event[0] == 0:
                yield sheet, event
                yield from walk(event[7] if len(event) > 7 else [], sheet)

    found = {}
    for sheet, events in sheets.items():
        for sheet_name, event in walk(events, sheet):
            found.setdefault(uid(event[4]), (sheet_name, event))
    return found


def event_tree(project, event_uid=EVENT_UID):
    return index_project(project)[event_uid][1]


def walk_tree(event):
    yield event
    for child in event[7] if len(event) > 7 and isinstance(event[7], list) else []:
        if isinstance(child, list) and len(child) >= 7 and child[0] == 0:
            yield from walk_tree(child)


def controllers(event):
    result = {}
    for child in event[7]:
        if not (isinstance(child, list) and len(child) >= 7 and child[0] == 0):
            continue
        for action in child[6]:
            if isinstance(action, list) and len(action) > 5 and norm(action[1]) == 325:
                result[norm(action[0])] = child
    return result


def corpses(event):
    mapping = {}
    for controller, branch in controllers(event).items():
        stack = list(branch[7])
        while stack:
            node = stack.pop(0)
            if not (isinstance(node, list) and len(node) >= 7 and node[0] == 0):
                continue
            zed_type = None
            for condition in node[5]:
                if not (isinstance(condition, list) and len(condition) > 9):
                    continue
                if norm(condition[0]) != 1062 or norm(condition[1]) != 71:
                    continue
                params = norm(condition[9])
                if params[0] == [10, 3] and params[1] == [8, 0]:
                    zed_type = int(params[2][1][1])
                elif params[0] == [10, 3] and params[1] == [8, 5]:
                    zed_type = ">=30"
            if zed_type is not None:
                for action in node[6]:
                    if not (isinstance(action, list) and len(action) > 5):
                        continue
                    if norm(action[0]) == 1062 and norm(action[1]) == 73:
                        mapping[(controller, zed_type)] = int(norm(action[5])[0][1])
            stack.extend(
                child
                for child in (node[7] if len(node) > 7 and isinstance(node[7], list) else [])
                if isinstance(child, list) and len(child) >= 7 and child[0] == 0
            )
    return mapping


OLD_CORPSES = {
    (256, 1): 219, (256, 2): 598, (256, 3): 599, (256, 4): 594,
    (256, 5): 596, (256, 6): 601, (256, 12): 717, (256, 18): 933,
    (256, 19): 957, (256, 20): 983,
    (720, 13): 721,
    (279, 6): 222, (279, 7): 595, (279, 8): 592, (279, 9): 1251,
    (400, 9): 403, (400, 10): 606, (400, 11): 607, (400, 16): 782,
    (400, 21): 1317, (400, 22): 1332, (400, 24): 1415,
    (719, 14): 731, (719, 15): 733, (719, 17): 887,
    (719, 20): 965, (719, 23): 1378,
}
NEW_EXTRA_CORPSES = {(279, 26): 1888, (400, 25): 1883, (400, ">=30"): 1863}
MARKER_LOOKUP = {256: 1, 720: 1, 279: 1, 400: 1, 719: 2}
DROP719 = {
    1: (39, 12, 126), 2: (71, 12, 126), 3: (113, 69, 126),
    4: (52, 15, 0), 5: (54, 15, 0), 6: (53, 14, 0),
    7: (45, 11, 0), 8: (112, 69, 0), 9: (117, 12, 0),
    10: (70, 17, 0), 11: (140, 100, 0),
}
POOL_CHOICES = [
    [2, 6, 33, 8, 9, 30, 20, 2, 6, 33, 8, 9, 30, 26, 20, 13, 58, 16, 17, 138],
    [2, 6, 33, 8, 9, 30, 18, 20, 2, 6, 33, 8, 9, 30, 26, 20, 13, 58, 16, 17, 138],
    [3, 11, 12, 14, 15, 69, 21, 20, 43, 34, 58, 100],
    [2, 6, 33, 8, 9, 30, 26, 20, 2, 6, 33, 8, 9, 30, 18, 20, 13, 58, 16, 17, 138],
    [11, 13, 14, 15, 17, 101, 138, 105, 106],
]


def check_project(label, project, expect_extra):
    event = event_tree(project)
    text = json.dumps(norm(event), separators=(",", ":"))
    assert norm(event[5])[0][0] == 1062
    assert norm(event[5])[0][9][0] == [10, 0]
    assert norm(event[5])[0][9][1] == [8, 3]
    assert norm(event[5])[0][9][2] == [7, [0, 0]]
    assert norm(event[5])[1][0] == -1 and norm(event[5])[1][1] == 90
    assert norm(event[5])[1][9] == [[4, 1062]]
    found = corpses(event)
    expected = dict(OLD_CORPSES)
    if expect_extra:
        expected.update(NEW_EXTRA_CORPSES)
    assert found == expected, (label, found, expected)
    assert "Turret" in text and "[256,325" in text
    # Controllers, marker release decrement and marker lookup index.
    found_controllers = controllers(event)
    assert sorted(found_controllers) == [256, 279, 400, 719, 720]
    for controller, branch in found_controllers.items():
        branch_text = json.dumps(norm(branch), separators=(",", ":"))
        assert "[216,87,null," in branch_text, (label, controller)
        assert f"[21,{controller},false,null,{MARKER_LOOKUP[controller]}]" in branch_text, (
            label, controller)
    assert "[608,53,null," in text  # hp bar 608 destroyed on link match
    assert "[1414,53,null," in text  # linked 1414 cleanup under controller 400
    assert "[216,88,null," in text  # marker state reset under 400 type21
    # Kill stats and XP expression.
    assert '"Stats_Zeds_killed"' in text and '"expierence_points"' in text
    assert "[18,[12,[21,1062,false,null,3],[0,21]],[0,150]," \
           "[18,[12,[21,1062,false,null,3],[0,21]],[0,50],[0,8]]]" in text
    assert '"char_unlock_4_progress"' in text
    assert '"unlock_char_4"' in text and '"saiga12_unlock_progress"' in text
    assert '"unlock_wpn_saiga12"' in text
    for difficulty in ("Veteran", "Regular", "Legend"):
        assert f'[2,"{difficulty}"]' in text, difficulty
    assert '"ach_dyyk2"' in text and '"ach_dyyk3"' in text
    if expect_extra:
        assert '"fanger_next"' in text
    # Marker 216 is the Spawn_drop/Spawn_NPC marker; Spawn_drop function UID.
    assert 5418835019314848 in index_project(project)
    assert '"Spawn_drop"' in text and '"Player_check_targets"' in text
    # Choose(pool list) fallback expressions.
    for index, pools in enumerate(POOL_CHOICES):
        if index == 4 and not expect_extra:
            continue  # Unity 3.0.2 controller 400 type 25 list
        expr = "[19,82,[" + ",".join(f"[0,{p}]" for p in pools) + "]]"
        assert expr in text, (label, expr)
    # Controller 719 var8 keyed ground drops and Spawn_drop pools.
    for var8, (obj, pool3, pool10) in DROP719.items():
        pattern = (
            r"\[719,71,null,0,false,false,false,\d+,false,"
            r"\[\[10,8\],\[8,0\],\[7,\[0," + str(var8) + r"\]\]\]\]"
        )
        assert re.search(pattern, text), (label, var8)
        for needle in (f"[4,{obj}]", f"[{obj},88,null,"):
            assert needle in text, (label, var8, needle)
        def pool_needle(pool):
            if expect_extra:
                return f"[0,-1],[0,{pool}]]"
            return f"[7,[0,{pool}]]"
        if pool3:
            assert pool_needle(pool3) in text, (label, var8, pool3)
        if pool10:
            assert pool_needle(pool10) in text, (label, var8, pool10)
    # Unity wraps every death Spawn_drop pool in (fr_on==1 ? -1 : pool).
    if expect_extra:
        fr_wrapped = text.count("[18,[12,[23,\"fr_on\"],[0,1]],[0,-1],")
        assert fr_wrapped > 0, fr_wrapped
        assert '"ws_"' in text
    else:
        assert '"fr_on"' not in text
    print(f"PASS: {label} NPC death event matches decoded header values")


def main():
    check_project("old data.deobfuscated.js", load_old(), False)
    new = load_new()
    if new is None:
        print("SKIP: unity_apk/project_decoded.json not present")
    else:
        check_project("Unity 3.0.2 project_decoded.json", new, True)


if __name__ == "__main__":
    main()
