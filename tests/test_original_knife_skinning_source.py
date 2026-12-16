#!/usr/bin/env python3
"""Pin original Knives 42/43/44 branch and baopi function source."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "stage1"))
from audit_original_world_exhaustive import decode, strings  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
KNIFE_BRANCH = 559040119760527
BAOPI_UID = 559040119760527
KNIVES = (42, 43, 44)
OBJECTS = (480, 617, 1000, 1223, 477, 813, 833)


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def conditions(event):
    return event[5] if isinstance(event[5], list) else []


def actions(event):
    return event[6] if isinstance(event[6], list) else []


def children(event):
    return event[7] if len(event) > 7 and isinstance(event[7], list) else []


def find_uid(nodes, uid):
    for event in walk(nodes):
        if event[4] == uid:
            return event
    raise AssertionError(f"event UID {uid} missing")


def call_parts(action):
    assert action[:2] == [189, 69], action
    args = action[5]
    assert args[0][0] == 1 and args[0][1][0] == 2, action
    return args[0][1][1], args[1:]


def call_arguments(action):
    parts = []
    for arg in call_parts(action)[1]:
        if isinstance(arg, list) and arg and arg[0] == 13:
            parts = arg[1:]
            break
    return parts


def check_call(action, name):
    assert call_parts(action)[0] == name, action
    return call_arguments(action)


def is_return(action):
    return action[:2] == [189, 272]


def return_literal(action):
    return action[5][0][1][1]


data = decode((ROOT / "data.deobfuscated.js").read_bytes())
events = [event for _, sheet in data[6] for event in walk(sheet)]

# ---- item_activate branch 559040119760527 (items 42/43/44) ----
item_root = find_uid(events, ITEM_ACTIVATE)
assert item_root[4] == ITEM_ACTIVATE
branch = find_uid(children(item_root), KNIFE_BRANCH)
assert branch[2] is True, "knife selectors must be an OR condition block"
selectors = []
for cond in conditions(branch):
    assert cond[:2] == [189, 112], cond
    selectors.append(cond[9][2][1][1])
assert sorted(selectors) == list(KNIVES), selectors

branch_actions = actions(branch)
assert len(branch_actions) == 2, branch_actions
assert is_return(branch_actions[0])
assert return_literal(branch_actions[0]) == "lol"
assert check_call(branch_actions[1], "baopi") == []
assert not any(a[0] == 1030 or a[:2] == [181, 88] for a in branch_actions)
assert not any("perk_bishou" in strings(a) for a in branch_actions)

# Separate sheath/quick-skin events own perk_bishou0/1; baopi must not write it.
for event in events:
    if event[4] == BAOPI_UID:
        assert "perk_bishou" not in json.dumps(event, separators=(",", ":"))

# ---- baopi function 559040119760527 ----
funcs = []
for event in events:
    for cond in conditions(event):
        if (isinstance(cond, list) and len(cond) > 9 and
                cond[:2] == [189, 40] and
                "baopi" in strings(cond[9:])):
            funcs.append(event)
assert len(funcs) == 1, funcs
baopi = funcs[0]
assert baopi[4] == BAOPI_UID
assert not actions(baopi)

# Guard: player var45 true logs 90 and stops; Else contains the skinning tree.
guard = find_uid(children(baopi), 886213677440087)
assert conditions(guard)[0][0:2] == [181, 91]
assert conditions(guard)[0][9] == [[10, 45]]
assert actions(guard)[0][0:2] == [189, 69]
assert call_parts(actions(guard)[0])[0] == "client_log"
assert json.dumps(actions(guard)[0], separators=(",", ":")).count("[0,90]") == 1

else_node = find_uid(children(baopi), 909126986145646)
assert conditions(else_node) == [[-1, 70, None, 0, False, False, False,
                                 609403943188923, False]]
outer = find_uid(children(else_node), 432188154858345)
assert outer[2] is True
outer_objects = []
for cond in conditions(outer):
    assert cond[:2] == [181, 108], cond
    outer_objects.append(cond[9][0][1])
assert sorted(outer_objects) == sorted(OBJECTS), outer_objects
else_branch = find_uid(children(else_node), 678534858126201)
assert call_parts(actions(else_branch)[0])[0] == "client_log"
assert json.dumps(actions(else_branch)[0], separators=(",", ":")).count("[0,61]") == 1

# Expected rule table, in source child order.
EXPECTED = {
    480: (481, None, False, True, True, 60, [(60, None), (60, None), (714, None)]),
    1000: (481, None, True, False, True, 60,
           [(60, None), (60, None), (714, None)]),
    617: (618, None, False, False, True, 71, [(71, None)]),
    1223: None,  # two animation branches
    477: None,   # two animation branches
    813: (0, None, False, False, False, 750, [(750, None)]),
    833: (0, None, False, False, False, 750, [(750, None)]),
}
ANIM_RULES = {
    (1223, "die1"): (1224, None, False, False, True, 719, [(719, None), (718, 1)]),
    (1223, "pig_die1"): (1224, "pig", False, False, True, 60, [(60, None)]),
    (477, "die1"): (1387, None, False, False, True, 780, [(780, None)]),
    (477, "bear_die1"): (1387, "bear", False, False, True, 782,
                         [(782, None), (784, None)]),
}

seen = set()
for node in children(outer):
    if not isinstance(node, list) or not node or node[0] != 0:
        continue
    conds = conditions(node)
    assert conds and conds[-1][:2] == [-1, 124], conds
    obj = conds[-1][9][0][1]
    animation = None
    if len(conds) > 1:
        assert conds[0][0] == obj and conds[0][1] == 143, conds[0]
        animation = conds[0][9][0][1][1]
    else:
        assert obj in (480, 617, 1000, 813, 833), (obj, conds)
    acts = actions(node)

    # Common prefix: var21=1, Wpn_cooldown(3), Wait(3), var21=0.
    assert acts[0][:2] == [181, 88] and acts[0][5] == [[10, 21], [7, [0, 1]]]
    assert check_call(acts[1], "Wpn_cooldown") == [[7, [0, 3]]]
    assert acts[2][:2] == [-1, 54] and acts[2][5] == [[0, [0, 3]]]
    assert acts[3][:2] == [181, 88] and acts[3][5] == [[10, 21], [7, [0, 0]]]

    if animation is None:
        leftover, leftover_anim, frame_after, achievement_first, eligible, bonus, drops = EXPECTED[obj]
    else:
        leftover, leftover_anim, frame_after, achievement_first, eligible, bonus, drops = ANIM_RULES[(obj, animation)]
        assert obj in (1223, 477)

    # Create leftover object if source has one.
    cursor = 4
    if leftover:
        create = acts[cursor]
        assert create[0] == obj and create[1] == 73, create
        assert create[5][0] == [4, leftover]
        assert create[5][1] == [5, [2, "items_on_ground"]]
        cursor += 1
        if leftover_anim is not None:
            set_anim = acts[cursor]
            assert set_anim[0] == leftover and set_anim[1] == 160, set_anim
            assert set_anim[5] == [[1, [2, leftover_anim]], [3, 1]]
            cursor += 1
    else:
        assert not any(a[1] == 73 for a in acts)

    source_drops = []
    for action in acts:
        if action[:2] != [189, 69]:
            continue
        name, = [call_parts(action)[0]]
        if name != "Check_space_inventory":
            continue
        args = call_arguments(action)
        assert len(args) in (2, 3), args
        item_id = args[1][1][1]
        third = None if len(args) == 2 else args[2][1][1]
        source_drops.append((item_id, third))
    assert source_drops == drops, (obj, animation, source_drops, drops)

    # Destroy corpse and log60; rare deer 481 frame1 is after log.
    destroy = next(a for a in acts if a[1] == 53)
    assert destroy[0] == obj, destroy
    log = next(a for a in acts if a[:2] == [189, 69] and
               call_parts(a)[0] == "client_log")
    assert json.dumps(log, separators=(",", ":")).count("[0,60]") == 1
    frame_actions = [a for a in acts if a[1] == 72 and a[0] == leftover]
    if frame_after:
        assert len(frame_actions) == 1
        assert acts.index(frame_actions[0]) > acts.index(log)
        assert frame_actions[0][5] == [[0, [0, 1]]]
    else:
        assert frame_actions == []

    # Child events: achievement SEED_RUN==0 and hunter perk_hunter>1 + choose 1/2.
    child_kinds = []
    for child in children(node):
        if not isinstance(child, list) or not child or child[0] != 0:
            continue
        cc = conditions(child)
        if cc[0][0] == -1 and cc[0][1] == 46 and cc[0][9][0] == [11, "SEED_RUN"]:
            assert cc[0][9] == [[11, "SEED_RUN"], [8, 0], [7, [0, 0]]], cc[0]
            ca = actions(child)
            assert ca[0][0:2] == [176, 83]
            assert ca[0][5] == [[10, 2], [7, [0, 1]]]
            assert call_parts(ca[1])[0] == "Check_ach_unlocks"
            child_kinds.append("achievement")
        elif cc[0][0] == -1 and cc[0][1] == 46 and cc[0][9][0] == [11, "perk_hunter"]:
            assert cc[0][9] == [[11, "perk_hunter"], [8, 4], [7, [0, 1]]], cc[0]
            assert len(cc) == 2 and cc[1][0:2] == [-1, 51], cc
            expression = cc[1][9]
            assert expression[0] == [7, [19, 82, [[0, 1], [0, 2]]]], expression
            assert expression[1:] == [[8, 0], [7, [0, 1]]], expression
            ca = actions(child)
            assert len(ca) == 1
            args = check_call(ca[0], "Check_space_inventory")
            assert args[1][1][1] == bonus and len(args) == 2, args
            child_kinds.append("hunter")
        else:
            raise AssertionError(("unexpected baopi child", cc))

    if eligible:
        assert child_kinds == (["achievement", "hunter"] if achievement_first
                               else ["hunter", "achievement"]), (obj, child_kinds)
    else:
        assert child_kinds == ["hunter"], (obj, child_kinds)
    assert leftover_anim in (None, "pig", "bear")
    seen.add((obj, animation))
    print(f"  baopi {obj}/{animation or '*'} drops={drops} leftover={leftover}/{leftover_anim}")

assert len(seen) == 9, seen

# Leftover object animation names must exist in the source project objects.
for object_id, animation in ((1224, "pig"), (1387, "bear")):
    obj = data[3][object_id]
    names = [entry[0] for entry in obj[7]]
    assert animation in names, (object_id, names)
    assert "Default" in names, (object_id, names)
print("knife 42/43/44 and baopi source: PASS")
