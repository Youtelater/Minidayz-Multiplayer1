#!/usr/bin/env python3
"""Pin the original Protective Case (item 88) and Questbox_crack loot.

Item 88 branch 691460972135190 sets player var21, calls Wpn_cooldown(1),
waits one second, calls Save_run_progress, calls Questbox_crack, clears
var21 and calls Update_Stats. Questbox_crack chooses global randy from
1..20 and has direct Create branches for randy 1..19 only. This test
re-reads those source events and compares every item, offset and variable
1 write with include/minidayz/source_protective_case.hpp.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
CASE_BRANCH = 691460972135190
CASE_CHILD = 127677387037558
QUESTBOX = 824255588114194


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def child(event, uid):
    found = [c for c in event[7] if isinstance(c, list) and c[0] == 0 and c[4] == uid]
    assert len(found) == 1, f"expected one child {uid}, got {len(found)}"
    return found[0]


def call_name(action):
    assert action[0] == 189 and action[1] == 69, action
    return action[5][0][1][1]


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]

    roots = [e for e in events if e[4] == ITEM_ACTIVATE]
    assert len(roots) == 1, "item_activate root missing or repeated"
    branch = child(roots[0], CASE_BRANCH)
    selector = [c for c in branch[5]
                if isinstance(c, list) and c[0] == 189 and c[1] == 112]
    assert len(selector) == 1 and selector[0][9][2] == [7, [0, 88]], (
        "case branch must select item 88")

    body = child(branch, CASE_CHILD)
    actions = body[6]
    assert actions[0][:2] == [189, 272], "source log action changed"
    assert actions[1][:2] == [181, 88] and actions[1][5] == [[10, 21], [7, [0, 1]]]
    assert call_name(actions[2]) == "Wpn_cooldown"
    assert actions[2][5][1] == [13, [7, [0, 1]]]
    assert actions[3][:2] == [-1, 54] and actions[3][5] == [[0, [0, 1]]]
    assert call_name(actions[4]) == "Save_run_progress"
    assert call_name(actions[5]) == "Questbox_crack"
    assert actions[6][:2] == [181, 88] and actions[6][5] == [[10, 21], [7, [0, 0]]]
    assert call_name(actions[7]) == "Update_Stats"
    assert len(actions) == 8

    funcs = {}
    for event in events:
        for condition in event[5] if isinstance(event[5], list) else []:
            if isinstance(condition, list) and condition[:2] == [189, 40]:
                try:
                    funcs[condition[9][0][1][1]] = event
                except (IndexError, TypeError):
                    pass
    quest = funcs.get("Questbox_crack")
    assert quest is not None and quest[4] == QUESTBOX, "Questbox_crack missing"
    rand = quest[6][0]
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
    for node in quest[7]:
        if not isinstance(node, list) or node[0] != 0:
            continue
        cond = json.dumps(node[5], separators=(",", ":"))
        match = re.search(r'\[11,"randy"\],\[8,0\],\[7,\[0,(\d+)\]\]', cond)
        if not match:
            continue
        roll = int(match.group(1))
        rolls.append(roll)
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
    assert rolls == list(range(1, 20)), f"unexpected randy branches {rolls}"
    assert 20 not in rolls

    header = (ROOT / "include/minidayz/source_protective_case.hpp").read_text(
        encoding="utf-8")
    assert re.search(r"kProtectiveCaseItemId\s*=\s*88\s*;", header)
    assert re.search(r"kProtectiveCaseSeconds\s*=\s*1\.0f\s*;", header)
    table_match = re.search(
        r"kSourceProtectiveCaseDrops\[\]\s*=\s*\{(.*?)\n\};", header, re.S)
    assert table_match, "source table missing"
    header_rows = []
    for match in re.finditer(
            r"\{\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?\d+),\s*(kProtectiveCaseUnset|-?\d+)\s*\}",
            table_match.group(1)):
        value = -1 if match.group(5) == "kProtectiveCaseUnset" else int(match.group(5))
        header_rows.append((int(match.group(1)), int(match.group(2)),
                            int(match.group(3)), int(match.group(4)), value))
    assert header_rows == source_rows, (
        f"header table drifted:\nheader={header_rows}\nsource={source_rows}")

    print(f"protective case source: PASS ({len(source_rows)} drops, rolls 1..19, "
          "roll 20 empty)")


if __name__ == "__main__":
    main()
