#!/usr/bin/env python3
"""Pin the original Christmas Presents (item 749) loot action.

Item 749 branch 460910954182967 sets player var21, calls Wpn_cooldown(2),
waits two seconds, calls shengdan_box, then clears var21. The branch has
no 189:272 return action, so the item_activate caller default return <= 0
removes the selected presents item.
shengdan_box chooses global randy from 1..20. Rolls 1..19 create ground
items; roll 20 calls Spawn_drop(366, player x, player y, -1, -1, -1),
which creates item 366 with the original wear condition pool. This test
re-reads those source events and compares every item, offset and variable
1 write with include/minidayz/source_christmas_presents.hpp.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
PRESENTS_BRANCH = 460910954182967
SHENGDAN_BOX = 517995587672141
SPAWN_DROP = 5418835019314848


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def call_name(action):
    assert action[0] == 189 and action[1] == 69, action
    return action[5][0][1][1]


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]

    roots = [e for e in events if e[4] == ITEM_ACTIVATE]
    assert len(roots) == 1, "item_activate root missing or repeated"
    root = roots[0]
    branches = [c for c in root[7] if isinstance(c, list) and c[0] == 0
                and c[4] == PRESENTS_BRANCH]
    assert len(branches) == 1, "item 749 branch missing or repeated"
    branch = branches[0]
    selector = [c for c in branch[5]
                if isinstance(c, list) and c[0] == 189 and c[1] == 112]
    assert len(selector) == 1 and selector[0][9][2] == [7, [0, 749]], (
        "branch must select item 749")

    actions = branch[6]
    assert len(actions) == 5, f"item 749 branch action count changed: {actions}"
    assert actions[0][:2] == [181, 88] and actions[0][5] == [[10, 21], [7, [0, 1]]]
    assert call_name(actions[1]) == "Wpn_cooldown"
    assert actions[1][5][1] == [13, [7, [0, 2]]]
    assert actions[2][:2] == [-1, 54] and actions[2][5] == [[0, [0, 2]]]
    assert call_name(actions[3]) == "shengdan_box"
    assert actions[4][:2] == [181, 88] and actions[4][5] == [[10, 21], [7, [0, 0]]]
    assert all(a[:2] != [189, 272] for a in actions), (
        "item 749 source branch gained a 189:272 return action")
    caller = [e for e in events if e[4] == 1985734093454272]
    assert len(caller) == 1, "item_activate caller missing or repeated"
    removal = [c for c in caller[0][7]
               if isinstance(c, list) and c[0] == 0 and
               '[7,[20,189,186,false,null]],[8,3],[7,[0,0]]' in
               json.dumps(c[5], separators=(",", ":"))]
    assert len(removal) == 1, "source default-return removal branch changed"
    assert removal[0][6][0][:2] == [388, 154]
    assert removal[0][6][1][:2] == [389, 154]

    funcs = {}
    for event in events:
        for condition in event[5] if isinstance(event[5], list) else []:
            if isinstance(condition, list) and condition[:2] == [189, 40]:
                try:
                    funcs[condition[9][0][1][1]] = event
                except (IndexError, TypeError):
                    pass
    box = funcs.get("shengdan_box")
    assert box is not None and box[4] == SHENGDAN_BOX, "shengdan_box missing"
    rand = box[6][0]
    assert rand[0] == -1 and rand[1] == 41 and rand[5][0] == [11, "randy"]
    choice = rand[5][1][1]
    assert choice[:2] == [19, 82], "randy must be choose(1..20)"
    assert choice[2] == [[0, i] for i in range(1, 21)], "randy list changed"

    item_by_object = {
        int(m.group(2)): int(m.group(1))
        for m in re.finditer(r"\{(\d+), \"[^\"]*\", (\d+)\}",
                             (ROOT / "include/minidayz/generated/item_source_catalog.hpp")
                             .read_text(encoding="utf-8"))
        if int(m.group(2)) != 65535
    }

    source_rows = []
    rolls = []
    roll20_call = None
    for node in box[7]:
        if not isinstance(node, list) or node[0] != 0:
            continue
        cond = json.dumps(node[5], separators=(",", ":"))
        match = re.search(r'\[11,"randy"\],\[8,0\],\[7,\[0,(\d+)\]\]', cond)
        if not match:
            continue
        roll = int(match.group(1))
        rolls.append(roll)
        if roll == 20:
            assert len(node[6]) == 1
            call = node[6][0]
            assert call_name(call) == "Spawn_drop", call
            args = call[5][1][1:]
            assert len(args) == 6, args
            assert args[0] == [7, [0, 366]]
            assert args[1] == [7, [20, 193, 65, False, None]]
            assert args[2] == [7, [20, 193, 66, False, None]]
            assert args[3:] == [[7, [0, -1]], [7, [0, -1]], [7, [0, -1]]]
            roll20_call = args
            continue
        actions = node[6]
        index = 0
        while index < len(actions):
            action = actions[index]
            if action[:2] == [-1, 94]:
                params = action[5]
                obj = params[0][1]
                xexpr = params[2][1]
                yexpr = params[3][1]
                if xexpr[0] == 20:
                    owner_expr = xexpr
                    dx = 0
                else:
                    assert xexpr[0] in (4, 5), action
                    dx = int(xexpr[2][1]) if xexpr[0] == 4 else -int(xexpr[2][1])
                    owner_expr = xexpr[1]
                assert owner_expr[0] == 20 and owner_expr[2] == 65, action
                xowner = owner_expr[1]
                assert yexpr[0] == 4 and yexpr[1][0] == 20, action
                dy = int(yexpr[2][1])
                assert yexpr[1][2] == 66, action
                yowner = yexpr[1][1]
                # Only roll 8 reads object 34 (Banana template) instead of
                # player object 193; native keeps player position.
                expected_owner = 34 if roll == 8 else 193
                assert xowner == expected_owner and yowner == expected_owner, (
                    f"roll {roll} unexpected owner {xowner}/{yowner}")
                item = item_by_object[obj]
                variable1 = -1
                if index + 1 < len(actions):
                    setter = actions[index + 1]
                    if setter[0] == obj and setter[1] == 88:
                        assert setter[5][0] == [10, 1]
                        variable1 = int(setter[5][1][1][1])
                        index += 1
                source_rows.append((roll, item, dx, dy, variable1))
            index += 1
    assert rolls == list(range(1, 21)), f"unexpected randy branches {rolls}"
    assert roll20_call is not None, "roll 20 Spawn_drop call missing"

    # Roll 20 source Spawn_drop branch 366 creates item 366 and sets its
    # condition from choose(25, 25, 50, 50, 75, 100).
    spawns = [e for e in events if e[4] == SPAWN_DROP]
    assert len(spawns) == 1, "Spawn_drop function missing or repeated"
    spawn366 = []
    for node in spawns[0][7]:
        if not isinstance(node, list) or node[0] != 0:
            continue
        cond = json.dumps(node[5], separators=(",", ":"))
        if '[[0,[0,0]],[8,0],[7,[0,366]]]' in cond:
            spawn366.append(node)
    assert len(spawn366) == 1, "Spawn_drop 366 branch missing or repeated"
    spawn_actions = spawn366[0][6]
    assert spawn_actions[0][:2] == [-1, 94], spawn_actions[0]
    assert spawn_actions[0][5][0] == [4, 147], spawn_actions[0][5][0]
    wear = None
    for action in spawn_actions:
        if action[0] == 147 and action[1] == 88 and action[5][0] == [10, 6]:
            wear = action[5][1][1][2]
    assert wear == [[0, 25], [0, 25], [0, 50], [0, 50], [0, 75], [0, 100]], (
        f"roll 20 wear pool changed: {wear}")
    assert item_by_object[147] == 366
    source_rows.append((20, 366, 0, 0, -2))

    header = (ROOT / "include/minidayz/source_christmas_presents.hpp").read_text(
        encoding="utf-8")
    assert re.search(r"kChristmasPresentsItemId\s*=\s*749\s*;", header)
    assert re.search(r"kChristmasPresentsSeconds\s*=\s*2\.0f\s*;", header)
    table_match = re.search(
        r"kSourceChristmasPresentsDrops\[\]\s*=\s*\{(.*?)\n\};", header, re.S)
    assert table_match, "source table missing"
    header_rows = []
    names = {"kChristmasPresentsUnset": -1,
             "kChristmasPresentsRandomCondition": -2}
    pattern = (r"\{\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?\d+),\s*"
               r"(kChristmasPresentsUnset|kChristmasPresentsRandomCondition|-?\d+)\s*\}")
    for match in re.finditer(pattern, table_match.group(1)):
        token = match.group(5)
        value = names[token] if token in names else int(token)
        header_rows.append((int(match.group(1)), int(match.group(2)),
                            int(match.group(3)), int(match.group(4)), value))
    assert header_rows == source_rows, (
        f"header table drifted:\nheader={header_rows}\nsource={source_rows}")

    print(f"christmas presents source: PASS ({len(source_rows)} drops, "
          "rolls 1..20, default return removes item 749)")


if __name__ == "__main__":
    main()
