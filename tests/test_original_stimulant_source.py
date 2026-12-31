#!/usr/bin/env python3
"""Pin the original Stimulants 710 activation, perk_ssxs consumers and timer.

Root item_activate branch 606595127523305 turns item 710 into its child
325165108442283: consume one, play "adrenaline_use" at -10 dB, start Timer
"ssxs" for 120 seconds, set perk_ssxs = 1, add 10 player health, lock var21
for the 1 second Wait, show icon t1189 frame 1, call Wpn_cooldown(1), then
clear var21 and call Update_Stats.

While perk_ssxs == 1 the old source adds 20 to PlayerBase193 var3 speed,
20 to HS_power on bullet damage and 20 to def_percent on a player hit.
Unity 3.0.2 event 478728625906973 changed the speed add from 20 to 0.
Timer expiry 2931530628810677 hides and destroys the icon and clears the perk.
"""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

project = decode((ROOT / "data.deobfuscated.js").read_bytes())


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


nodes = [event for _, sheet in project[6] for event in walk(sheet)]
by_uid = {}
for event in nodes:
    by_uid.setdefault(event[4], []).append(event)


def one(uid):
    found = by_uid.get(uid, [])
    assert len(found) == 1, (uid, len(found))
    return found[0]


def actions(event, object_id, action_id=None):
    return [a for a in event[6]
            if isinstance(a, list) and len(a) > 1 and a[0] == object_id and
            (action_id is None or a[1] == action_id)]


def has_action(event, object_id, action_id, params):
    return any(len(a) > 5 and a[5] == params
               for a in actions(event, object_id, action_id))


def has_global(event, operator, variable, value):
    return any(a[:2] == [-1, operator] and a[5] ==
               [[11, variable], [7, [0, value]]] for a in event[6])


# --- Activation -----------------------------------------------------------
activation = one(606595127523305)
assert any(c[:2] == [189, 112] and c[9][1] == [8, 0] and
           c[9][2] == [7, [0, 710]] for c in activation[5]), "item 710 guard"
children = [c for c in activation[7]
            if isinstance(c, list) and c[0] == 0]
assert [c[4] for c in children] == [325165108442283]
use = children[0]

# Consume exactly one item.
assert any(a[:2] == [189, 272] for a in use[6])
# Same cue and volume as the source adrenaline branch.
sound = actions(use, 187, 111)
assert sound, "adrenaline_use cue missing"
assert [1, [2, "adrenaline_use"]] in sound[0][5]
assert [0, [0, -10]] in sound[0][5]
# Timer ssxs for 120 seconds.
assert has_action(use, 181, 106,
                  [[0, [0, 120]], [3, 0], [1, [2, "ssxs"]]]), "timer 120"
# Global perk and the three player writes.
assert has_global(use, 41, "perk_ssxs", 1)
assert has_action(use, 181, 83, [[10, 15], [7, [0, 10]]]), "health +10"
assert has_action(use, 181, 88, [[10, 21], [7, [0, 1]]]), "lock set"
assert has_action(use, 181, 88, [[10, 21], [7, [0, 0]]]), "lock clear"
# Icon t1189: frame 1, animation ssxs frame 1, visible.
assert has_action(use, 1189, 75, [[3, 1]])
assert has_action(use, 1189, 160, [[1, [2, "ssxs"]], [3, 1]])
assert has_action(use, 1189, 264, [[3, 1]])
# Function calls and the one-second Wait.
assert any(a[:2] == [189, 69] and
           [1, [2, "Wpn_cooldown"]] in a[5] for a in use[6])
assert any(a[:2] == [189, 69] and
           [1, [2, "Update_Stats"]] in a[5] for a in use[6])
assert has_action(use, -1, 54, [[0, [0, 1]]]), "one second wait"

# --- perk_ssxs consumers --------------------------------------------------
speed = one(478728625906973)
assert any(c[:2] == [-1, 46] and c[9][:2] == [[11, "perk_ssxs"], [8, 0]] and
           c[9][2] == [7, [0, 1]] for c in speed[5])
assert has_action(speed, 193, 83, [[10, 3], [7, [0, 20]]]), "speed +20"
# The same Player stats block zeroes var3 first, so 20 is a tick value.
reset = one(897626102888819)
assert has_action(reset, 193, 88, [[10, 3], [7, [0, 0]]]), "speed reset"

headshot = by_uid.get(9820426092173208, [])
assert headshot, "Bullets_dmg_deal record missing"
for event in headshot:
    assert any(c[:2] == [-1, 46] and c[9][:2] == [[11, "perk_ssxs"], [8, 0]]
               for c in event[5]), event[4]
    assert has_global(event, 122, "HS_power", 20), event[4]

reduction = one(2533145733928659)
assert any(c[:2] == [-1, 46] and c[9][:2] == [[11, "perk_ssxs"], [8, 0]]
           for c in reduction[5])
assert has_global(reduction, 122, "def_percent", 20)

# --- Icon placement -------------------------------------------------------
gui = one(409537720994992)
assert any(c[:2] == [-1, 46] and c[9][:2] == [[11, "perk_ssxs"], [8, 0]]
           for c in gui[5])
position = None
for action in actions(gui, 1189, 47):
    position = action[5]
assert position is not None, "icon position missing"
text = repr(position)
assert "user_device_X_mid" in text and "-292" in text.replace(" ", "")
assert "'GUI'" in text and "-70" not in text
assert has_global(gui, 122, "ui_wz1", 40)

# --- Timer expiry ---------------------------------------------------------
expiry = one(2931530628810677)
assert any(c[:2] == [181, 107] and c[9] == [[1, [2, "ssxs"]]]
           for c in expiry[5]), "ssxs timer trigger"
assert has_action(expiry, 1189, 75, [[3, 0]]), "icon frame 0"
assert actions(expiry, 1189, 250), "icon destroy"
assert has_global(expiry, 41, "perk_ssxs", 0)

# --- Localization and the native model ------------------------------------
localization = (ROOT / "l_eng_items.xml").read_text()
assert "<id>710</id>" in localization and "<name>Stimulants</name>" in \
       localization
header = (ROOT / "include/minidayz/source_stimulant.hpp").read_text()
for text in ("kSourceItemId = 710", "kSourceDurationSeconds = 120.0f",
             "kSourceUseLockSeconds = 1.0f", "kSourceHealthGain = 10.0f",
             "kSourceSpeedBonus = 0.0f",
             "kSourceHeadshotPowerBonus = 20.0f",
             "kSourceDamageReductionPercent = 20.0f",
             "kSourceIconObject = 1189", "kSourceIconFrame = 1",
             "kSourceIconExpiryFrame = 0", "kSourceIconOffsetX = -292.0f",
             "kSourceIconOffsetY = 70.0f", "kSourceIconWidth = 40.0f",
             "bool update(float seconds)", "bool restore(float seconds)"):
    assert text in header, text
print("PASS original Stimulants 710 activation, perk_ssxs and timer")
