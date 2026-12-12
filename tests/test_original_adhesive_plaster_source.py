#!/usr/bin/env python3
"""Pin the root Adhesive Plaster (item 118) activation.

Root item_activate child 714293324370001 is the only branch that clears
player variable22 (bleeding). It requires var22 == 1, consumes one item,
plays "Plast" at -5 dB, calls Wpn_cooldown(0.1), waits 0.1 seconds, then
writes var22 = 0 and stops the named "Bleed" timer. The sibling
446623433311876 handles var22 == 0 and must not clear bleeding.

The native port may not use a different wait, gain or sound, and may not
make the plaster usable without bleeding. This test pins the source so a
later change cannot drift.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
PLASTER = 118
PARENT = 778263560963772
BLEEDING_BRANCH = 714293324370001
NO_BLEEDING_BRANCH = 446623433311876


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def child(event, uid):
    found = [c for c in event[7] if isinstance(c, list) and c[0] == 0 and c[4] == uid]
    assert len(found) == 1, f"expected exactly one child {uid}, got {len(found)}"
    return found[0]


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]
    roots = [e for e in events if e[4] == ITEM_ACTIVATE]
    assert len(roots) == 1, f"item_activate {ITEM_ACTIVATE} missing or repeated"
    parents = [e for e in walk([roots[0]]) if e[4] == PARENT]
    assert len(parents) == 1, f"Adhesive Plaster selector {PARENT} missing"
    parent = parents[0]

    selector = [c for c in parent[5]
                if isinstance(c, list) and c[0] == 189 and c[1] == 112]
    assert len(selector) == 1, "Adhesive Plaster selector condition missing"
    assert selector[0][9][2] == [7, [0, PLASTER]], (
        f"selector must target item {PLASTER}, got {selector[0][9][2]}")

    bleeding = child(parent, BLEEDING_BRANCH)
    assert bleeding[5] == [[181, 71, None, 0, False, False, False,
                            520760630675145, False,
                            [[10, 22], [8, 0], [7, [0, 1]]]]], (
        "the plaster branch must require player variable22 == 1")

    actions = bleeding[6]
    consume = [a for a in actions if a[:2] == [189, 272]]
    assert len(consume) == 1, "the plaster must be consumed once"

    sound = [a for a in actions if a[:2] == [187, 81]]
    assert len(sound) == 1, "the plaster must play exactly one recording"
    sound_params = sound[0][5]
    assert [1, [2, "Plast"]] in sound_params, (
        f"plaster sound must be Plast, got {sound_params}")
    assert [0, [0, -5]] in sound_params, (
        f"plaster sound gain must be -5 dB, got {sound_params}")

    cooldown = [a for a in actions if a[:2] == [189, 69] and a[5][0] == [1, [2, "Wpn_cooldown"]]]
    assert len(cooldown) == 1, "the plaster must call Wpn_cooldown once"
    assert cooldown[0][5][1] == [13, [7, [0, 0.1]]], (
        f"plaster Wpn_cooldown must be 0.1 seconds, got {cooldown[0][5][1]}")

    wait = [a for a in actions if a[:2] == [-1, 54]]
    assert len(wait) == 1, "the plaster must wait once"
    assert wait[0][5] == [[0, [1, 0.1]]], (
        f"plaster wait must be 0.1 seconds, got {wait[0][5]}")

    clear = [a for a in actions if a[:2] == [181, 88] and a[5][0] == [10, 22]]
    assert len(clear) == 1 and clear[0][5][1] == [7, [0, 0]], (
        "the plaster must clear player variable22")

    timer = [a for a in actions if a[:2] == [181, 251] and a[5] == [[1, [2, "Bleed"]]]]
    assert len(timer) == 1, "the plaster must stop the named Bleed timer"

    idle = child(parent, NO_BLEEDING_BRANCH)
    assert idle[5] == [[181, 71, None, 0, False, False, False,
                        788632910843702, False,
                        [[10, 22], [8, 0], [7, [0, 0]]]]], (
        "the sibling branch must handle player variable22 == 0")
    assert not [a for a in idle[6] if a[:2] == [181, 88] and a[5][0] == [10, 22]], (
        "the no-bleeding branch must not clear bleeding")

    print("adhesive plaster source: PASS "
          "(bleeding guard, consume, Plast -5 dB, 0.1 s wait, var22 clear)")


if __name__ == "__main__":
    main()
