#!/usr/bin/env python3
"""Pin the original Hacksaw (item 82) branch and its four saw actions.

Root item_activate 8381242860269222 branch 829450273651425 selects item 82.
It guards the equipped primary firearm type through player variable 1 and
then, for each of four firearms, calls Detach_* functions, switches to melee,
creates the shortened firearm on items_on_ground at player x, y+15, copies
condition and magazine count, destroys object 1030, and locks the player for
two seconds. This test re-reads those source events and compares them with
include/minidayz/source_hacksaw.hpp.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
HACKSAW_BRANCH = 829450273651425
GUARD = 563255674445065


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def children(event):
    return [c for c in (event[7] if len(event) > 7 else [])
            if isinstance(c, list) and len(c) >= 7 and c[0] == 0]


def child(event, uid):
    found = [c for c in children(event) if c[4] == uid]
    assert len(found) == 1, f"expected one child {uid}, got {len(found)}"
    return found[0]


def call_name(action):
    assert action[0] == 189 and action[1] == 69, action
    return action[5][0][1][1]


def is_call(action, name):
    return (isinstance(action, list) and action[:2] == [189, 69]
            and action[5] and action[5][0] == [1, [2, name]])


def find_func(events, name):
    found = []
    for event in events:
        for condition in event[5] if isinstance(event[5], list) else []:
            if (isinstance(condition, list) and condition[:2] == [189, 40]
                    and condition[9][0] == [1, [2, name]]):
                found.append(event)
    assert len(found) == 1, f"expected one function {name}, got {len(found)}"
    return found[0]


def condition_variable(condition):
    """Return (object, variable, opcode, literal) for a compare-variable."""
    if not isinstance(condition, list) or condition[1] != 71:
        return None
    params = condition[9]
    if len(params) < 3 or not params[0] or params[0][0] != 10:
        return None
    if not isinstance(params[2], list) or params[2][0] != 7:
        return None
    value = params[2][1]
    if not isinstance(value, list) or len(value) != 2 or value[0] != 0:
        return None
    return condition[0], params[0][1], params[1][1], value[1]


def set_variable(action, obj, variable):
    return (action[:2] == [obj, 88] and len(action) > 5
            and action[5][0] == [10, variable])


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]
    by_uid = {e[4]: e for e in events}

    roots = [e for e in events if e[4] == ITEM_ACTIVATE]
    assert len(roots) == 1, "item_activate root missing or repeated"
    branch = next((c for c in children(roots[0]) if c[4] == HACKSAW_BRANCH),
                  None)
    assert branch is not None, "item 82 branch missing"
    selector = [c for c in branch[5]
                if isinstance(c, list) and c[:2] == [189, 112]]
    assert len(selector) == 1 and selector[0][9][2] == [7, [0, 82]], (
        "branch must select item 82")

    # Map item IDs to their source Construct objects and animation images.
    catalog = (ROOT / "include/minidayz/generated/item_source_catalog.hpp").read_text(
        encoding="utf-8")
    item_object = {
        int(m.group(1)): int(m.group(2))
        for m in re.finditer(r"\{(\d+), \"[^\"]*\", (\d+)\}", catalog)
    }
    assert item_object[156] == 44
    assert item_object[154] == 47
    assert item_object[167] == 456
    assert item_object[231] == 1135
    assert item_object[172] == 118  # Mosin Obrez
    assert item_object[171] == 114  # Sawn-Off IZh-43
    assert item_object[180] == 126  # Mare's Leg
    assert item_object[235] == 1213  # Obrez Blaze
    object_item = {118: 172, 114: 171, 126: 180, 1213: 235}

    def object_image(obj):
        frame = data[3][obj][7][0][7][0][0]
        return frame.rsplit("/", 1)[-1].split("-sheet", 1)[0]

    assert object_image(44) == "mosin_nagant"
    assert object_image(47) == "bm16_shotgun"
    assert object_image(456) == "repeater_rifle"
    assert object_image(1135) == "blaze_rifle"

    # The equip events map object 1030 variable 10 model names to player var1.
    code_by_model = {}
    for event in events:
        models = []
        codes = []
        for condition in event[5] if isinstance(event[5], list) else []:
            if (isinstance(condition, list) and condition[:2] == [1030, 71]
                    and len(condition) > 9 and condition[9][:2] == [[10, 10], [8, 0]]
                    and isinstance(condition[9][2][1], list)
                    and condition[9][2][1][0] == 2):
                models.append(condition[9][2][1][1])
        for action in event[6] if isinstance(event[6], list) else []:
            if (isinstance(action, list) and set_variable(action, 181, 1)
                    and len(action[5]) == 2 and action[5][1][0] == 7
                    and isinstance(action[5][1][1], list)
                    and action[5][1][1][0] == 0):
                codes.append(action[5][1][1][1])
        if len(models) == 1 and len(codes) == 1:
            code_by_model[models[0]] = codes[0]
    expected_model_codes = {
        "mosin nagant": 2,
        "bm16": 4,
        "repeater": 17,
        "blaze": 43,
    }
    for model, code in expected_model_codes.items():
        assert code_by_model.get(model) == code, (model, code_by_model.get(model))

    branch_codes = {2: 299581977578839, 4: 110762639999729,
                    17: 967153888816035, 43: 839981195452057}
    code_by_item = {156: 2, 154: 4, 167: 17, 231: 43}
    detach_variable = {"Detach_belt": 19, "Detach_scope": 17, "Detach_grip": 20}
    expected_detach = {
        2: ["Detach_belt"],
        4: ["Detach_belt"],
        17: ["Detach_belt"],
        43: ["Detach_grip", "Detach_scope", "Detach_belt"],
    }
    expected_result_object = {2: 118, 4: 114, 17: 126, 43: 1213}

    # Guard branch: player var1 must be one of 2, 4, 17 or 43.
    guard = child(branch, GUARD)
    guard_pairs = []
    for condition in guard[5]:
        parsed = condition_variable(condition)
        assert parsed is not None
        obj, variable, opcode, value = parsed
        assert obj == 181 and variable == 1 and opcode == 1
        guard_pairs.append(value)
    assert set(guard_pairs) == set(branch_codes), guard_pairs
    assert any(isinstance(a, list) and a[:2] == [189, 272] for a in guard[6])

    source_rules = {}
    for item_id, code in code_by_item.items():
        action_branch = child(branch, branch_codes[code])
        assert len(action_branch[5]) == 1
        parsed = condition_variable(action_branch[5][0])
        assert parsed == (181, 1, 0, code), parsed
        actions = action_branch[6]
        names = [call_name(a) for a in actions]
        assert names == expected_detach[code] + ["Switch_to_melee"], names

        kids = children(action_branch)
        assert len(kids) == 2, kids
        create = kids[0]
        wait = kids[1]
        assert len(create[5]) == 2
        assert create[5][0][:2] == [1030, 92]
        assert create[5][0][9] == [[0, [21, 181, False, None, 2]]]
        assert create[5][1][:2] == [1, 71]
        assert create[5][1][9] == [[10, 0], [8, 0], [7, [2, "Firearm"]]]

        out_obj = expected_result_object[code]
        create_actions = create[6]
        assert create_actions[0][:2] == [-1, 94]
        assert create_actions[0][5][0] == [4, out_obj]
        assert create_actions[0][5][1] == [5, [2, "items_on_ground"]]
        assert create_actions[0][5][2] == [0, [20, 193, 65, False, None]]
        assert create_actions[0][5][3] == [
            0, [4, [20, 193, 66, False, None], [0, 15]]]
        assert set_variable(create_actions[1], out_obj, 6)
        assert create_actions[1][5][1] == [7, [21, 1030, False, None, 6]]
        assert set_variable(create_actions[2], out_obj, 5)
        assert create_actions[2][5][1] == [7, [0, -1]]
        assert set_variable(create_actions[3], out_obj, 3)
        assert create_actions[3][5][1] == [7, [21, 1030, False, None, 3]]
        assert set_variable(create_actions[4], 181, 2)
        assert create_actions[4][5][1] == [7, [0, -1]]
        assert set_variable(create_actions[5], 181, 1)
        assert create_actions[5][5][1] == [7, [0, 0]]
        assert create_actions[6][:2] == [1030, 53]
        assert set_variable(create_actions[7], 181, 21)
        assert create_actions[7][5][1] == [7, [0, 1]]
        assert call_name(create_actions[8]).lower() == "items_update"
        assert create_actions[9][:2] == [189, 272]
        assert len(create_actions) == 10

        assert wait[5] == []
        wait_actions = wait[6]
        assert len(wait_actions) == 4
        assert is_call(wait_actions[0], "Wpn_cooldown")
        assert wait_actions[0][5][1] == [13, [7, [0, 2]]]
        assert wait_actions[1][:2] == [-1, 54]
        assert wait_actions[1][5] == [[0, [0, 2]]]
        assert set_variable(wait_actions[2], 181, 21)
        assert wait_actions[2][5][1] == [7, [0, 0]]
        assert is_call(wait_actions[3], "checkpile")

        source_rules[item_id] = (
            object_item[out_obj],
            tuple(detach_variable[name] for name in expected_detach[code]),
        )

    # Verify the Detach_* functions' exact variable and item mappings.
    expected_scope = {1: 76, 2: 77, 3: 78, 4: 79,
                      5: 98, 6: 128, 7: 129, 8: 721}
    expected_grip = {1: 107, 2: 108, 3: 111, 4: 112, 5: 124,
                     6: 124, 7: 146, 8: 146, 9: 147, 10: 148}
    expected_belt = {1: 83, 2: 89, 3: 89}
    for name, variable, mapping in (
            ("Detach_belt", 19, expected_belt),
            ("Detach_scope", 17, expected_scope),
            ("Detach_grip", 20, expected_grip)):
        function = find_func(events, name)
        seen = {}
        tail = None

        def scan(event):
            nonlocal tail
            for condition in event[5]:
                parsed = condition_variable(condition)
                if (len(event[5]) == 1 and parsed and parsed[0] == 1030
                        and parsed[1] == variable):
                    obj, var, opcode, value = parsed
                    assert opcode == 0
                    calls = [a for a in event[6]
                             if isinstance(a, list) and is_call(a, "Check_space_inventory")]
                    assert len(calls) == 1, (name, value, calls)
                    args = calls[0][5][1]
                    assert args[0] == 13 and len(args) == 3, (name, value, args)
                    assert args[1] == [7, [0, -1]]
                    item = args[2][1][1]
                    seen[value] = item
            if not event[5] and any(set_variable(a, 1030, variable)
                                    and a[5][1] == [7, [0, 0]]
                                    for a in event[6] if isinstance(a, list)):
                tail = event
            for k in children(event):
                scan(k)

        scan(function)
        assert seen == mapping, (name, seen)
        assert tail is not None, f"{name} does not clear variable {variable}"

    # Hacksaw header must match the decoded source rule table.
    header = (ROOT / "include/minidayz/source_hacksaw.hpp").read_text(
        encoding="utf-8")
    assert re.search(r"kHacksawItemId\s*=\s*82\s*;", header)
    assert re.search(r"kHacksawSeconds\s*=\s*2\.0f\s*;", header)
    assert re.search(r"kHacksawDropDy\s*=\s*15\.0f\s*;", header)
    belt = [int(v) for v in re.search(
        r"kSourceHacksawBelt\[\]\s*=\s*\{([^}]*)\}", header).group(1).split(",")]
    blaze = [int(v) for v in re.search(
        r"kSourceHacksawBlaze\[\]\s*=\s*\{([^}]*)\}", header).group(1).split(",")]
    assert belt == [19], belt
    assert blaze == [20, 17, 19], blaze
    header_rules = {}
    for match in re.finditer(
            r"\{\s*(\d+),\s*(\d+),\s*kSourceHacksaw(Belt|Blaze),\s*(\d+)\s*\}",
            header):
        weapon = int(match.group(1))
        result = int(match.group(2))
        variables = tuple(belt if match.group(3) == "Belt" else blaze)
        assert int(match.group(4)) == len(variables)
        header_rules[weapon] = (result, variables)
    assert header_rules == source_rules, (
        f"header rules drifted:\nheader={header_rules}\nsource={source_rules}")

    print(f"hacksaw source: PASS (item 82, {len(source_rules)} firearms, "
          "2 s lock, detach variables 17/19/20)")


if __name__ == "__main__":
    main()
