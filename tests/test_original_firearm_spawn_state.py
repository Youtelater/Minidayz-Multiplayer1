#!/usr/bin/env python3
"""Pin the original Spawn_drop instance state for items 243 and 245.

Branch 661617938346202 creates object 1388 (M-40 Flamethrower) and writes
only var6 = choose(25,25,50,50,75,100), var5 = -1 and the literal var3 = 1.
Branch 474096681487678 creates object 1425 (M134 Minigun) and writes var6 and
var11 from the same choose list, then var5 = -1; child events write the
magazine var3. No event in this export reads instance variable 11 of either
object, so the native item state must keep the draw and invent nothing.

The Construct export repeats some UIDs, so both branches are resolved through
their parent Spawn_drop 5418835019314848 instead of a global UID lookup.
"""
from pathlib import Path
import json, re

ROOT = Path(__file__).resolve().parents[1]
project = json.loads(re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-",
    (ROOT / "data.deobfuscated.js").read_text(encoding="utf-8-sig")))["project"]


def walk(events):
    for event in events:
        if isinstance(event, list) and event and event[0] == 0:
            yield event
            if len(event) > 7:
                yield from walk(event[7])


game = next(sheet[1] for sheet in project[6] if sheet[0] == "Game_events")
events = list(walk(game))
CHOOSE = [19, 82, [[0, 25], [0, 25], [0, 50], [0, 50], [0, 75], [0, 100]]]


def selector(event):
    if len(event[5]) != 1:
        return None
    condition = event[5][0]
    if not isinstance(condition, list) or condition[:2] != [189, 112]:
        return None
    params = condition[9]
    if len(params) != 3 or params[0] != [0, [0, 0]] or params[1] != [8, 0]:
        return None
    value = params[2]
    if value[0] != 7 or value[1][0] != 0:
        return None
    return value[1][1]


def set_vars(event, obj):
    result = {}
    for action in event[6] if isinstance(event[6], list) else []:
        if action[:2] != [obj, 88]:
            continue
        index = [p[1] for p in action[5] if p[0] == 10]
        value = [p[1] for p in action[5] if p[0] == 7]
        assert len(index) == 1 and len(value) == 1
        assert index[0] not in result
        result[index[0]] = value[0]
    return result


branches = {}
for event in events:
    if event[4] != 5418835019314848:
        continue
    for child in event[7] if len(event) > 7 else []:
        if not isinstance(child, list) or child[0] != 0:
            continue
        item = selector(child)
        if item is not None:
            branches.setdefault(item, child)
assert 243 in branches and 245 in branches

# Item 243: one condition draw, no var11, literal magazine var3 = 1.
flame = branches[243]
assert flame[4] == 661617938346202
assert len(flame) == 7, "flamethrower spawn branch must have no children"
assert [a[:2] for a in flame[6]] == [[-1, 94], [1388, 88], [1388, 88], [1388, 88]]
assert [a[3] for a in flame[6][1:]] == [375728932553177, 581235643608143,
                                        940204501517889]
assert flame[6][0][5][0] == [4, 1388]
assert flame[6][0][5][1] == [5, [2, "items_on_ground"]]
assert set_vars(flame, 1388) == {6: CHOOSE, 5: [0, -1], 3: [0, 1]}

# Item 245: condition var6 and independent var11 share one source list.
mini = branches[245]
assert mini[4] == 474096681487678
assert [a[:2] for a in mini[6]] == [[-1, 94], [1425, 88], [1425, 88], [1425, 88]]
assert [a[3] for a in mini[6][2:]] == [194644552557796, 581235643608143]
assert mini[6][0][5][0] == [4, 1425]
assert set_vars(mini, 1425) == {6: CHOOSE, 11: CHOOSE, 5: [0, -1]}

children = mini[7]
assert [c[4] for c in children] == [451362154700196, 937072207683970,
                                    861358885413255, 409295933223003]

roll, farmer, cond_override, mag_override = children
assert roll[5][0][9][:2] == [[7, [19, 82, [[0, 1], [0, 2]]]], [8, 0]]
assert roll[5][0][9][2] == [7, [0, 1]]
assert set_vars(roll, 1425) == {3: [19, 80, [[19, 95, [[0, 200]]]]]}

assert farmer[5][0][9] == [[11, "perk_farmer"], [8, 4], [7, [0, 0]]]
assert set_vars(farmer, 1425) == {3: [19, 247, [[19, 95, [[0, 200]]]]]}

assert set_vars(cond_override, 1425) == {6: [20, 189, 93, False, None, [[0, 3]]]}
assert set_vars(mag_override, 1425) == {3: [20, 189, 93, False, None, [[0, 4]]]}


def reads(node, obj, var=None):
    if not isinstance(node, list):
        return False
    if len(node) == 5 and node[0] == 21 and node[1] == obj:
        return var is None or node[4] == var
    return any(reads(item, obj, var) for item in node)


for event in events:
    assert not reads(event, 1425, 11), event[4]
    assert not reads(event, 1388), event[4]

compares = set()
for event in events:
    for condition in event[5] if isinstance(event[5], list) else []:
        if isinstance(condition, list) and condition[:2] == [1425, 71]:
            compares.add(condition[9][0][1])
assert compares == {3}, compares

print("PASS original firearm spawn state: 243 literal var3, 245 var11 unread")
