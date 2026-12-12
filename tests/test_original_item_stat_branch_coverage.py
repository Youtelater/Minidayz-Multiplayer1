#!/usr/bin/env python3
"""Pin why the original Stimulants stat branch is not a native row.

Root item_activate 8381242860269222 branch 606595127523305 (item 710) adds
10 health with no condition, but the same event starts Timer ssxs for 120
seconds and sets global perk_ssxs. A stat-only catalog row would make the
item usable instantly with a missing timer and perk, so the generator must
list it as a reviewed exception and emit no row for it.
"""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode

p = decode((ROOT / "data.deobfuscated.js").read_bytes())


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def children(event):
    return [child for child in event[7]
            if isinstance(child, list) and len(child) >= 7 and child[0] == 0
            ] if len(event) > 7 and isinstance(event[7], list) else []


nodes = [event for _, sheet in p[6] for event in walk(sheet)]
by_uid = {event[4]: event for event in nodes}

# The original item_activate group and its item-710 branch.
group = by_uid[8381242860269222]
branch = by_uid[606595127523305]
assert branch in children(group), "item 710 branch moved out of item_activate"
selector = next(cond for cond in branch[5] if cond[:2] == [189, 112])
assert selector[9] == [[0, [0, 0]], [8, 0], [7, [0, 710]]]

effect = by_uid[325165108442283]
assert effect in children(branch)
assert not effect[5], "item 710 stat actions are no longer unconditional"

actions = effect[6]
health_additions = [a[5] for a in actions
                    if a[:2] == [181, 83] and [10, 15] in a[5]]
assert health_additions == [[[10, 15], [7, [0, 10]]]], health_additions

timers = [a[5] for a in actions if a[:2] == [181, 106]]
assert timers == [[[0, [0, 120]], [3, 0], [1, [2, "ssxs"]]]], timers

globals_set = [a[5] for a in actions if a[:2] == [-1, 41]]
assert [[11, "perk_ssxs"], [7, [0, 1]]] in globals_set, globals_set

# The generated catalog must stay free of a row that would drop both effects.
catalog = (ROOT / "include/minidayz/generated/item_use_effect_catalog.hpp").read_text(
    encoding="utf-8")
assert "{710, " not in catalog

print("Original item 710 stat branch pinned; no catalog row emitted")
