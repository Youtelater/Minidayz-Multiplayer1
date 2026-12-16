#!/usr/bin/env python3
"""Re-read original ammo box branch and verify the new source-backed header."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

BRANCH = 354317408660719
EMPTY = 761
EXPECTED = [
    (762, 11, 50), (763, 12, 60), (764, 13, 40),
    (765, 14, 50), (766, 15, 50), (767, 16, 50),
    (768, 17, 30), (769, 58, 80), (770, 69, 60),
    (771, 100, 60), (772, 101, 50), (773, 138, 40),
    (774, 758, 30), (775, 105, 10), (776, 106, 10),
]


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    root = data[6][0][1][484][7][9][7][2]

    branches = [b for b in root[7]
                if isinstance(b, list) and len(b) >= 7 and
                b[0] == 0 and b[4] == BRANCH]
    assert len(branches) == 1, "ammo box branch missing or repeated"
    branch = branches[0]
    selectors = [c for c in branch[5] if isinstance(c, list) and c[:2] == [189, 112]]
    selected = []
    for cond in selectors:
        match = re.search(r'\[7,\[0,(\d+)\]\]',
                          json.dumps(cond[9], separators=(",", ":")))
        assert match, f"unexpected ammo box selector: {cond}"
        selected.append(int(match.group(1)))
    assert selected == [row[0] for row in EXPECTED], selected

    # 761 is the empty box and has no item_activate selector anywhere in root.
    all_selectors = []
    for item in root[7]:
        if isinstance(item, list) and len(item) >= 7 and item[0] == 0:
            for cond in item[5]:
                if isinstance(cond, list) and cond[:2] == [189, 112]:
                    match = re.search(r'\[0,\[0,0\]\],\[8,0\],\[7,\[0,(\d+)\]\]',
                                      json.dumps(cond, separators=(",", ":")))
                    if match:
                        all_selectors.append(int(match.group(1)))
    assert EMPTY not in all_selectors, "empty box gained a source branch"
    assert all(row[0] in all_selectors for row in EXPECTED)

    mapping = {}
    for child in branch[7]:
        if not isinstance(child, list) or child[0] != 0:
            continue
        cond = json.dumps(child[5], separators=(",", ":"))
        match = re.search(r'\[7,\[0,(\d+)\]\]', cond)
        if not match:
            continue
        box = int(match.group(1))
        actions = child[6]
        assert len(actions) == 2, actions
        assert actions[0][:2] == [-1, 41] and actions[1][:2] == [-1, 41]
        ammo_match = re.search(r'\[11,"ammo_id"\],\[7,\[0,(\d+)\]\]',
                               json.dumps(actions[0][5], separators=(",", ":")))
        max_match = re.search(r'\[11,"ammo_max"\],\[7,\[0,(\d+)\]\]',
                              json.dumps(actions[1][5], separators=(",", ":")))
        assert ammo_match and max_match, actions
        mapping[box] = (int(ammo_match.group(1)), int(max_match.group(1)))
    assert mapping == {row[0]: (row[1], row[2]) for row in EXPECTED}, mapping

    nodes = {c[4]: c for c in branch[7]
             if isinstance(c, list) and len(c) >= 7 and c[0] == 0}
    all_unpack = nodes[984700459599389]
    assert '[0,[0,1]],[8,3],[7,[23,"ammo_max"]]' in \
        json.dumps(all_unpack[5], separators=(",", ":"))
    unpack_actions = all_unpack[6]
    assert len(unpack_actions) == 2
    calls = []
    for action in unpack_actions:
        assert action[:2] == [189, 69]
        assert action[5][0] == [1, [2, "Check_space_inventory"]]
        calls.append(action[5][1][1:])
    assert calls[0] == [[7, [0, -1]], [7, [0, 761]], [7, [0, 0]]], calls[0]
    assert calls[1] == [[7, [0, -1]], [7, [23, "ammo_id"]],
                        [7, [20, 189, 93, False, None, [[0, 1]]]]], calls[1]

    stack = nodes[509106295964166]
    assert '[0,[0,1]],[8,4],[7,[23,"ammo_max"]]' in \
        json.dumps(stack[5], separators=(",", ":"))
    assert stack[6][0][:2] == [189, 272]
    assert stack[6][0][5] == [[7, [5, [20, 189, 93, False, None,
                                          [[0, 1]]], [23, "ammo_max"]]]]
    assert stack[6][1][:2] == [189, 69]
    assert stack[6][1][5][1][1:] == [[7, [0, -1]], [7, [23, "ammo_id"]],
                                      [7, [23, "ammo_max"]]]
    eject = nodes[412626153056989]
    assert eject[5] == []
    assert eject[6][0][:2] == [187, 81]
    assert eject[6][0][5][1] == [1, [2, "eject"]]

    caller = None
    stack_nodes = [(data, "d")]
    found = []
    target = 1985734093454272
    while stack_nodes:
        node, path = stack_nodes.pop()
        if not isinstance(node, list):
            continue
        if len(node) >= 7 and len(node) > 4 and node[4] == target:
            found.append(node)
            continue
        for ch in node:
            if isinstance(ch, list):
                stack_nodes.append((ch, path))
    assert len(found) == 1, "item_activate caller missing or repeated"
    caller = found[0]
    positive = [c for c in caller[7]
                if isinstance(c, list) and len(c) >= 7 and
                '[20,189,186,false,null]],[8,4],[7,[0,0]]' in
                json.dumps(c[5], separators=(",", ":"))]
    assert len(positive) == 1
    assert positive[0][6][0][:2] == [389, 154]
    assert positive[0][6][0][5][1] == [7, [20, 189, 186, False, None]]

    header = (ROOT / "include/minidayz/source_ammo_box_items.hpp").read_text(
        encoding="utf-8")
    for box, ammo, maximum in EXPECTED:
        assert f"{{{box}, {ammo}, {maximum}}}" in header
    native_cpp = (ROOT / "source/item_use.cpp").read_text(encoding="utf-8")
    native_table = re.search(r"constexpr std::uint16_t kBoxAmmoTypes\[\]\{(.*?)\};",
                             native_cpp, re.S)
    assert native_table, "native ammo box table missing"
    values = [int(x) for x in re.findall(r"\d+", native_table.group(1))]
    assert values == [row[1] for row in EXPECTED], values
    assert "constexpr std::uint16_t kEmptyAmmoBox = 761" in native_cpp
    print("ammo box items source: PASS (761 empty; 762..776 branch 354317408660719)")


if __name__ == "__main__":
    main()
