#!/usr/bin/env python3
"""Gate the committed fragment damage evidence and the port's value.

The source extraction lives in data/stage2/explosion_damage_source.json and in
tools/stage2/audit_explosion_damage.py. This gate is fast, so CI checks the
committed evidence, the port constant and the raw source values together.
"""
from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]
evidence = json.loads(
    (ROOT / "data/stage2/explosion_damage_source.json").read_text(encoding="utf-8"))

# The only fragment damage value the source has.
assert evidence["frag_damage_declarations"] == [45], \
    f"Frag_Damage must be declared as 45, got {evidence['frag_damage_declarations']}"
assert evidence["grenade_launcher_uid"] == 374139560228209
assert evidence["grenade_launcher_fragments_with_frag_damage"] == 12, \
    "the grenade launcher writes Frag_Damage on 12 fragments"

# The thrown F1/VOG event: 24 fragments, no damage write.
assert evidence["thrown_grenade_uid"] == 3262469455501187
assert evidence["thrown_grenade_fragments"] == 24, \
    f"thrown grenade creates 24 fragments, got {evidence['thrown_grenade_fragments']}"
assert evidence["thrown_grenade_angle_writes"] == 24
assert evidence["thrown_grenade_owner_writes"] == 24
assert evidence["thrown_grenade_damage_writes"] == 0, \
    "the thrown-grenade event never sets fragment damage"

# The hit event subtracts a random 0..4.
assert evidence["hit_event_uid"] == 780678725173507
assert evidence["hit_damage"] == "max(0, 730.var0 - random 0..4)"

# The port uses the source value and the source roll.
main = (ROOT / "source/main.cpp").read_text(encoding="utf-8")
assert "kSourceShrapnelDamage=45.0f" in main, "port must use the source 45"
assert "kSourceShrapnelDamage=10.0f" not in main, "the invented 10 is gone"
assert "kSourceShrapnelDamageSpread=4" in main, "the source 0..4 roll is wired"

print("PASS original fragment damage value and thrown-grenade shrapnel")
