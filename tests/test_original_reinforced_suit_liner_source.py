#!/usr/bin/env python3
"""Pin the root reinforced CBRN suit liner rule (items 410/411/412).

Root events 232516318587852, 756145068997474 and 137428321251603 create a
ground item from a reinforced suit object and copy object1115 (item 415,
CBRN Suit) variable6 into the new item's independent chemical liner
variable20. The armor condition is copied separately from the suit object.
These are two different source values; do not substitute one for the other.

The native port may not replace var20 with the armor condition or a guessed
default. This test pins the exact source structure so a later implementation
cannot drift.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

# uid -> (spawned ground item object, source suit object)
LINER_EVENTS = {
    232516318587852: (1153, 119),
    756145068997474: (1154, 1069),
    137428321251603: (1182, 1114),
}
CBRN_SUIT_OBJECT = 1115
PLAYER_BASE = 181


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]

    for uid, (ground_item, suit) in LINER_EVENTS.items():
        found = [e for e in events if e[4] == uid]
        assert len(found) == 1, f"event {uid}: expected exactly one, got {len(found)}"
        event = found[0]

        spawns = [a for a in event[6]
                  if a[1] == 73 and a[0] == PLAYER_BASE
                  and a[5][0] == [4, ground_item]
                  and a[5][1] == [5, [2, "items_on_ground"]]]
        assert len(spawns) == 1, (
            f"event {uid}: expected one PlayerBase spawn of {ground_item} "
            f"on items_on_ground, got {len(spawns)}")

        liner = [a for a in event[6]
                 if a[0] == ground_item and a[1] == 88
                 and a[5][0] == [10, 20]]
        assert len(liner) == 1, f"event {uid}: expected one var20 write"
        assert liner[0][5][1] == [7, [21, CBRN_SUIT_OBJECT, False, None, 6]], (
            f"event {uid}: var20 must come from object {CBRN_SUIT_OBJECT} var6, "
            f"got {liner[0][5][1]}")

        armor = [a for a in event[6]
                 if a[0] == ground_item and a[1] == 88
                 and a[5][0] == [10, 6]]
        assert len(armor) == 1, f"event {uid}: expected one var6 write"
        assert armor[0][5][1] == [7, [21, suit, False, None, 6]], (
            f"event {uid}: armor var6 must come from suit object {suit}")

        fresh = [a for a in event[6]
                 if a[0] == ground_item and a[1] == 88
                 and a[5][0] == [10, 5]]
        assert len(fresh) == 1 and fresh[0][5][1] == [7, [0, -1]], (
            f"event {uid}: the new item must clear var5 to -1")

        # The source suit must still be uninitialized before the copy, and the
        # CBRN suit must be the active source item.
        conditions = {tuple(c[:2]): c[9] for c in event[5]}
        assert (suit, 71) in conditions, f"event {uid}: missing suit guard"
        assert (CBRN_SUIT_OBJECT, 71) in conditions, (
            f"event {uid}: missing CBRN suit 415 guard")

    print("reinforced suit liner source: PASS "
          f"({len(LINER_EVENTS)} original events)")


if __name__ == "__main__":
    main()
