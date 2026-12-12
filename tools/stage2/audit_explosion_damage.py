#!/usr/bin/env python3
"""Extract the original fragment damage evidence for grenades.

The Grenade launcher function (UID 374139560228209) declares a local variable
Frag_Damage = 45 and writes it to each of its 12 fragments. The thrown F1/VOG
explosion (UID 3262469455501187) creates 24 object 273 fragments with a random
0..360 angle and an owner, but never writes their damage. Hit event
780678725173507 applies max(0, 730.var0 - random 0..4).

Run without arguments to rewrite data/stage2/explosion_damage_source.json.
Run with --check to fail when the committed file is out of date.
"""
from pathlib import Path
import glob
import json
import sys

sys.setrecursionlimit(100000)
ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "data/stage2/explosion_damage_source.json"


def load_source():
    text = "".join(Path(p).read_text(encoding="utf-8", errors="replace")
                   for p in sorted(glob.glob(
                       str(ROOT / "data/stage1/source_snapshot/part_*.jsonpart"))))
    return json.loads(text)["project"]


def collect(project):
    events = {}

    def walk(node):
        if isinstance(node, list):
            if len(node) == 8 and isinstance(node[4], int) and node[4] > 10**12:
                events.setdefault(node[4], node)
            for child in node:
                walk(child)

    walk(project)

    declarations = []

    def find_vars(node):
        if isinstance(node, list):
            if len(node) >= 4 and node[0] == 1 and node[1] == "Frag_Damage":
                declarations.append(node[3])
            for child in node:
                find_vars(child)

    find_vars(project)

    launcher = events[374139560228209]
    frag_writes = sum(
        1 for a in launcher[6]
        if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 88
        and isinstance(a[5], list) and [10, 0] in a[5]
        and [7, [23, "Frag_Damage"]] in a[5])
    thrown = events[3262469455501187]
    creates = sum(
        1 for a in thrown[6]
        if isinstance(a, list) and len(a) > 5 and a[0] == 267 and a[1] == 73
        and isinstance(a[5], list) and [4, 273] in a[5])
    angles = sum(
        1 for a in thrown[6]
        if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 109
        and isinstance(a[5], list) and [0, [19, 95, [[0, 360]]]] in a[5])
    owners = sum(
        1 for a in thrown[6]
        if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 88
        and isinstance(a[5], list) and [10, 1] in a[5])
    damage_writes = sum(
        1 for a in thrown[6]
        if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 88
        and isinstance(a[5], list) and [10, 0] in a[5])

    return {
        "source": "data/stage1/source_snapshot/part_*.jsonpart",
        "note": "Fragment damage: the Grenade launcher function declares "
                "Frag_Damage; the thrown-grenade event creates 24 fragments "
                "but never writes their damage.",
        "frag_damage_declarations": declarations,
        "grenade_launcher_uid": 374139560228209,
        "grenade_launcher_fragments_with_frag_damage": frag_writes,
        "thrown_grenade_uid": 3262469455501187,
        "thrown_grenade_fragments": creates,
        "thrown_grenade_angle_writes": angles,
        "thrown_grenade_owner_writes": owners,
        "thrown_grenade_damage_writes": damage_writes,
        "hit_event_uid": 780678725173507,
        "hit_damage": "max(0, 730.var0 - random 0..4)",
        "port_fragment_damage": 45.0,
        "port_fragment_damage_spread": 4,
    }


def main():
    evidence = collect(load_source())
    text = json.dumps(evidence, indent=2) + "\n"
    if "--check" in sys.argv[1:]:
        assert OUT.exists(), f"{OUT} is missing"
        assert OUT.read_text(encoding="utf-8") == text, \
            f"{OUT} is out of date; run {Path(__file__).name}"
        print("PASS committed explosion damage evidence is current")
        return
    OUT.write_text(text, encoding="utf-8")
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
