#!/usr/bin/env python3
"""Pin the original Work Gloves 757 branch and xx_tuoshoutao function.

Item 757 branch 316013471203573 calls xx_tuoshoutao, then sets global
perk_shoutao = 3. The function sets perk_shoutao = 0 and returns the old
glove through Check_space_inventory(-1, old_item, 0) for old values 1, 2
and 3 (items 701, 137 and 757). This test also checks that the source
item_activate caller removes the selected glove when no return value is set.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
WORK_GLOVES_BRANCH = 316013471203573
GLOVE_BRANCHES = {701: (5565800769563594, 1), 137: (700026623652614, 2),
                  757: (316013471203573, 3)}
GLOVE_FUNCTION = "xx_tuoshoutao"
GLOVE_FUNCTION_UID = 304593263081717
ITEM_CALLER = 1985734093454272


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

    for item_id, (uid, perk) in GLOVE_BRANCHES.items():
        branches = [c for c in root[7] if isinstance(c, list) and c[0] == 0
                    and c[4] == uid]
        assert len(branches) == 1, f"glove branch {item_id} missing"
        branch = branches[0]
        selector = [c for c in branch[5]
                    if isinstance(c, list) and c[0] == 189 and c[1] == 112]
        assert len(selector) == 1 and selector[0][9][2] == [7, [0, item_id]], (
            f"branch must select glove item {item_id}")
        actions = branch[6]
        assert len(actions) == 2, actions
        assert call_name(actions[0]) == GLOVE_FUNCTION
        assert actions[0][5][1] == [13]
        assert actions[1][0] == -1 and actions[1][1] == 41
        assert actions[1][5] == [[11, "perk_shoutao"], [7, [0, perk]]], actions[1]
        assert all(a[:2] != [189, 272] for a in actions), (
            f"glove branch {item_id} gained a 189:272 return action")
        if item_id == 757:
            assert branch[4] == WORK_GLOVES_BRANCH

    funcs = {}
    for event in events:
        for condition in event[5] if isinstance(event[5], list) else []:
            if isinstance(condition, list) and condition[:2] == [189, 40]:
                try:
                    funcs[condition[9][0][1][1]] = event
                except (IndexError, TypeError):
                    pass
    glove_fn = funcs.get(GLOVE_FUNCTION)
    assert glove_fn is not None and glove_fn[4] == GLOVE_FUNCTION_UID, (
        "xx_tuoshoutao function missing")
    children = [c for c in glove_fn[7] if isinstance(c, list) and c[0] == 0]
    assert len(children) == 3, f"expected 3 old glove branches, got {len(children)}"
    expected = {1: 701, 2: 137, 3: 757}
    seen = {}
    for node in children:
        cond = json.dumps(node[5], separators=(",", ":"))
        match = re.search(
            r'\[11,"perk_shoutao"\],\[8,0\],\[7,\[0,([123])\]\]', cond)
        assert match, f"unexpected old glove guard: {cond}"
        value = int(match.group(1))
        seen[value] = node
        actions = node[6]
        assert len(actions) == 2, actions
        assert actions[0][0] == -1 and actions[0][1] == 41
        assert actions[0][5] == [[11, "perk_shoutao"], [7, [0, 0]]]
        assert call_name(actions[1]) == "Check_space_inventory"
        args = actions[1][5][1][1:]
        assert args == [[7, [0, -1]], [7, [0, expected[value]]],
                        [7, [0, 0]]], actions[1]
    assert sorted(seen) == [1, 2, 3]

    # The item_activate caller converts a <= 0 function return (the default
    # when no 189:272 action runs) into inventory slot removal.
    callers = [e for e in events if e[4] == ITEM_CALLER]
    assert len(callers) == 1, "item_activate caller missing or repeated"
    caller = callers[0]
    remove_children = []
    for child in caller[7]:
        cond = json.dumps(child[5], separators=(",", ":"))
        if '[7,[20,189,186,false,null]],[8,3],[7,[0,0]]' in cond:
            remove_children.append(child)
    assert len(remove_children) == 1, "source count removal branch changed"
    actions = remove_children[0][6]
    assert actions[0][:2] == [388, 154] and actions[1][:2] == [389, 154]
    assert actions[0][5][1] == [7, [0, 0]] and actions[1][5][1] == [7, [0, 0]]

    header = (ROOT / "include/minidayz/source_glove_swap.hpp").read_text(
        encoding="utf-8")
    assert "kSourceGloveReturnCondition = 0" in header
    # Unity 3.0.2 remaps old glove items to perks 5/6/7.
    for item, perk in ((137, 5), (701, 6), (757, 7)):
        assert f"item == {item} ? {perk}u" in header
        assert f"value == {perk} ? {item}" in header

    print("work gloves 757 source: PASS (old glove swap returns condition 0; "
          "Unity 3.0.2 perks 137/701/757 = 5/6/7)")


if __name__ == "__main__":
    main()
