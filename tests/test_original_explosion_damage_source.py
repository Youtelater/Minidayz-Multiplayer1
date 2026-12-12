#!/usr/bin/env python3
"""Pin the original fragment damage value and the thrown-grenade shrapnel.

The Grenade launcher function (event UID 374139560228209) declares a local
variable Frag_Damage with the initial value 45. Its 12 fragments each get
`var0 = Frag_Damage`, and event 780678725173507 then applies
`max(0, 730.var0 - random 0..4)` to the NPC it hits.

The thrown F1/VOG path is event 3262469455501187. It creates 24 object 273
fragments with a random 0..360 angle and sets var1 (owner) on each one, but it
never writes the damage variable. 45 is therefore the only fragment damage
value in the source, and this test fails if it moves.
"""
from pathlib import Path
import json
import glob
import sys

ROOT = Path(__file__).resolve().parents[1]
PARTS = sorted(glob.glob(str(ROOT / "data/stage1/source_snapshot/part_*.jsonpart")))
assert PARTS, "source snapshot parts are missing"
text = "".join(Path(p).read_text(encoding="utf-8", errors="replace") for p in PARTS)
project = json.loads(text)["project"]

events = {}


def walk(node):
    if isinstance(node, list):
        if len(node) == 8 and isinstance(node[4], int) and node[4] > 10**12:
            events.setdefault(node[4], node)
        for child in node:
            walk(child)


walk(project)

# 1. The declared fragment damage value.
declarations = []


def find_vars(node):
    if isinstance(node, list):
        if (len(node) >= 4 and node[0] == 1 and node[1] == "Frag_Damage"):
            declarations.append(node)
        for child in node:
            find_vars(child)


find_vars(project)
assert declarations, "Frag_Damage local variable is missing"
assert any(node[3] == 45 for node in declarations), \
    f"Frag_Damage must start at 45, got {[node[3] for node in declarations]}"

# 2. The grenade launcher sets each fragment to that variable.
launcher = events[374139560228209]
writes = [a for a in launcher[6]
          if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 88
          and isinstance(a[5], list) and [10, 0] in a[5]
          and [7, [23, "Frag_Damage"]] in a[5]]
assert writes, "grenade launcher fragments must read Frag_Damage"

# 3. The thrown grenade creates 24 fragments and sets no damage on them.
thrown = events[3262469455501187]
creates = [a for a in thrown[6]
           if isinstance(a, list) and len(a) > 5 and a[0] == 267 and a[1] == 73
           and isinstance(a[5], list) and [4, 273] in a[5]]
assert len(creates) == 24, f"thrown grenade creates 24 fragments, got {len(creates)}"
angle_writes = [a for a in thrown[6]
                if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 109
                and isinstance(a[5], list) and [0, [19, 95, [[0, 360]]]] in a[5]]
assert len(angle_writes) == 24, "each fragment gets a random 0..360 angle"
owner_writes = [a for a in thrown[6]
                if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 88
                and isinstance(a[5], list) and [10, 1] in a[5]]
assert len(owner_writes) == 24, "each fragment stores its owner"
damage_writes = [a for a in thrown[6]
                 if isinstance(a, list) and len(a) > 5 and a[0] == 273 and a[1] == 88
                 and isinstance(a[5], list) and [10, 0] in a[5]]
assert not damage_writes, "the thrown-grenade event never sets fragment damage"

# 4. The hit event subtracts a random 0..4 from the carried value.
hit = events[780678725173507]
call = [a for a in hit[6]
        if isinstance(a, list) and len(a) > 5 and a[0] == 189 and a[1] == 69
        and isinstance(a[5], list) and "NPC_get_damage" in json.dumps(a[5])]
assert call, "NPC damage call is missing"
args = json.dumps(call[0][5])
assert "730" in args and "[0, 4]" in args, "damage must be 730.var0 - random 0..4"

# 5. The port uses the source value.
main = (ROOT / "source/main.cpp").read_text(encoding="utf-8")
assert "kSourceShrapnelDamage=45.0f" in main, "port must use the source 45"
assert "kSourceShrapnelDamage=10.0f" not in main, "invented 10 damage is gone"

print("PASS original fragment damage value and thrown-grenade shrapnel")
