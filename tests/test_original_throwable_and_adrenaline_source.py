#!/usr/bin/env python3
"""Pin the original thrown-item and Adrenaline source branches.

The native port has no projectile, explosion or fire runtime, so these items
must stay inactive. This test records the exact source records so nobody
invents an effect for them.

Items 20 (Flare), 102 (Molotov Cocktail) and 747 (C-4) have primary
item_activate branches that arm original player variable27 and start a named
ten-second timer. Items 21 (F1 Grenade), 119 (M18 Smoke Grenade) and 729
(VOG-25 Khatabka) have the same structure with flag 2 set on the branch
event. The native build has no throwable runtime, so no item is activated.

Six original events fire on variable27 plus the matching timer and create
object 267 on "Buildings_base_top" at the player position, then reset
variable27 to 0. That is the throw/explosion path the native build lacks.

Item 45 Adrenaline is also inactive in native. Its source chain consumes one
item, plays "adrenaline_use", starts Timer "mf" for 20 seconds, sets perk_mf,
subtracts 10 resistance, locks player variable21 for one second, then calls
Update_Stats. Timer "mf" expiry event 447763850172505 sets health to 10 and
clears perk_mf; perk_mf consumers add 20 to player object variable3 (speed)
and 100 to player variable15 (health).
"""
from pathlib import Path
import json
import re

ROOT = Path(__file__).resolve().parents[1]
project = json.loads(re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-",
    (ROOT / "data.deobfuscated.js").read_text(encoding="utf-8-sig")))["project"]

PRIMARY = 8381242860269222      # item_activate / Use
SECONDARY = 3890676334551161    # item_activate2 / Use2


def children(event):
    return event[7] if len(event) > 7 and isinstance(event[7], list) else []


def walk(events):
    for event in events if isinstance(events, list) else []:
        if isinstance(event, list) and len(event) >= 7 and event[0] == 0:
            yield event
            yield from walk(children(event))


def find(events, uid):
    for event in walk(events):
        if event[4] == uid:
            return event
    return None


game = next(sheet[1] for sheet in project[6] if sheet[0] == "Game_events")
group_primary = find(game, PRIMARY)
group_secondary = find(game, SECONDARY)
assert group_primary is not None and group_secondary is not None


def selector(event):
    """Item-ID selector value. Some branches also carry an animation guard."""
    for condition in event[5] if isinstance(event[5], list) else []:
        if not isinstance(condition, list) or condition[:2] != [189, 112]:
            continue
        params = condition[9]
        if len(params) != 3 or params[0] != [0, [0, 0]] or params[1] != [8, 0]:
            return None
        value = params[2]
        if value[0] != 7 or value[1][0] != 0:
            return None
        return value[1][1]
    return None


def branch_table(group):
    """First direct branch per item, keyed by source selector value."""
    table = {}
    for event in children(group):
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        item = selector(event)
        if item is not None:
            table.setdefault(item, event)
    return table


primary = branch_table(group_primary)
secondary = branch_table(group_secondary)


def var_set(event, variable):
    """Literal [181,88] set of one player variable, or None."""
    for action in event[6] if isinstance(event[6], list) else []:
        if action[:2] != [181, 88]:
            continue
        index = [p[1] for p in action[5] if p[0] == 10]
        value = [p[1] for p in action[5] if p[0] == 7]
        if index == [variable] and len(value) == 1:
            return value[0]
    return None


def timer_start(event):
    """(name, seconds) of the first [181,106,"Timer"] action, or None."""
    for action in event[6] if isinstance(event[6], list) else []:
        if action[:3] != [181, 106, "Timer"]:
            continue
        params = action[5]
        duration = [p[1] for p in params if p[0] == 0]
        name = [p[1] for p in params if p[0] == 1]
        assert len(duration) == 1 and len(name) == 1
        return name[0][1], duration[0][1]
    return None


def consumes(event):
    return any(isinstance(a, list) and a[:2] == [189, 272]
               for a in (event[6] if isinstance(event[6], list) else []))


def sound_names(event):
    names = []
    for action in event[6] if isinstance(event[6], list) else []:
        if action[:2] not in ([187, 81], [187, 111]):
            continue
        for param in action[5]:
            if param[0] == 1:
                names.append(param[1][1])
    return names


# Enabled primary branches: item -> (branch uid, variable27 value, timer).
ENABLED = {
    20: (4034558874246005, 1, "lei3"),
    102: (741469125435954, 3, "lei4"),
}
for item, (uid, value, timer) in ENABLED.items():
    branch = primary[item]
    assert branch[4] == uid and branch[2] is False
    arming = [c for c in children(branch) if timer_start(c)]
    assert len(arming) == 1, f"item {item} must arm exactly one fuse"
    event = arming[0]
    assert var_set(event, 27) == [0, value]
    assert timer_start(event) == (timer, 10)
    assert consumes(event)

# Item 20 writes the Rain global to 0; item 102 plays the match cue.
assert any(a[:2] == [181, 73] and [5, [2, "Rain"]] in a[5]
           for a in primary[20][7][1][6])
assert "Match_0" in sound_names(primary[102][7][1])

# Flag-2 branches. The flag meaning is not decoded here; the point is that
# no native throw path exists for these items either way.
DISABLED = {
    21: (2175922693531284, 2, "lei1"),
    119: (330071806134744, 4, "lei2"),
    729: (610331637953213, 5, "lei5"),
}
for item, (uid, value, timer) in DISABLED.items():
    branch = primary[item]
    assert branch[4] == uid and branch[2] is True, f"item {item} flag changed"
    arming = [c for c in children(branch) if timer_start(c)]
    assert len(arming) == 1
    assert var_set(arming[0], 27) == [0, value]
    assert timer_start(arming[0]) == (timer, 10)
# VOG-25 also plays the original grenade-pin cue in the same disabled branch.
assert "gren pin" in sound_names(primary[729][7][1])

# C-4 primary use is a placement, not a throw: consume, two-second lock,
# then create object 1337 on items_on_ground. No variable27 and no sound.
c4 = primary[747]
assert c4[4] == 392360777349598 and c4[2] is False
placement = c4[7][1]
# The successful branch does not run the inventory removal action; object
# 1337 is the placed charge. Only the guarded refusal child consumes.
assert not consumes(placement)
assert consumes(c4[7][0])
locks = [a[5] for a in placement[6]
         if a[:2] == [181, 88] and [10, 21] in a[5]]
assert locks == [[[10, 21], [7, [0, 1]]], [[10, 21], [7, [0, 0]]]]
assert any(a[:2] == [181, 73] and [4, 1337] in a[5]
           and [5, [2, "items_on_ground"]] in a[5]
           for a in placement[6])
assert not sound_names(placement)

# Secondary C-4 branch is the thrown variant, still enabled.
thrown = secondary[747]
assert thrown[4] == 450927945875991 and thrown[2] is False
assert var_set(thrown[7][1], 27) == [0, 6]
assert timer_start(thrown[7][1]) == ("lei6", 10)

# The original firing events: variable27 == value, matching timer, and one
# object creation on Buildings_base_top followed by a variable27 reset.
FIRING = {
    1: (341282809290632, "lei3", 265),
    2: (291974957671046, "lei1", 267),
    3: (919150338303050, "lei4", 899),
    4: (812302740656353, "lei2", 1023),
    5: (974902384029356, "lei5", 267),
    6: (534620327933916, "lei6", 267),
}

def compares_variable(event, variable, value):
    for condition in event[5] if isinstance(event[5], list) else []:
        if condition[:2] != [181, 71]:
            continue
        params = condition[9]
        if [10, variable] in params and [7, [0, value]] in params:
            return True
    return False


def has_timer_condition(event, name):
    return any(c[:3] == [181, 107, "Timer"] and [1, [2, name]] in c[9]
               for c in (event[5] if isinstance(event[5], list) else []))


for value, (uid, timer, object_id) in FIRING.items():
    event = find(game, uid)
    assert event is not None, f"missing firing event {uid}"
    assert compares_variable(event, 27, value)
    assert has_timer_condition(event, timer)
    actions = event[6]
    create = [a for a in actions if a[:2] == [181, 73]]
    assert len(create) == 1, f"event {uid} creates exactly one object"
    assert [4, object_id] in create[0][5]
    assert [5, [2, "Buildings_base_top"]] in create[0][5]
    # The flare resets variable27 inside its delayed child, the others inline.
    assert any(var_set(e, 27) == [0, 0] for e in walk([event]))
assert "flare_throw" in sound_names(find(game, 341282809290632))

# Adrenaline 45 activation.
adrenaline = primary[45]
assert adrenaline[4] == 674154730188204 and adrenaline[2] is False
chain = adrenaline[7][0]
assert chain[4] == 152074196643812 and not chain[5]
assert consumes(chain)
assert "adrenaline_use" in sound_names(chain)
assert timer_start(chain) == ("mf", 20) or any(
    a[:3] == [181, 106, "Timer"] and [1, [2, "mf"]] in a[5]
    and [0, [0, 20]] in a[5] for a in chain[6])
assert any(a[:2] == [-1, 41] and [11, "perk_mf"] in a[5] and [7, [0, 1]] in a[5]
           for a in chain[6])
assert any(a[:2] == [181, 87] and [10, 50] in a[5] and [7, [0, 10]] in a[5]
           for a in chain[6])
assert any(a[:2] == [189, 69] and [1, [2, "Wpn_cooldown"]] in a[5]
           and [13, [7, [0, 1]]] in a[5] for a in chain[6])
# The one-second Wait sits between the two variable21 writes.
sequence = [(a[:2], a[5]) for a in chain[6]]
lock = [i for i, (kind, params) in enumerate(sequence)
        if kind == [181, 88] and params == [[10, 21], [7, [0, 1]]]]
unlock = [i for i, (kind, params) in enumerate(sequence)
          if kind == [181, 88] and params == [[10, 21], [7, [0, 0]]]]
wait = [i for i, (kind, params) in enumerate(sequence)
        if kind == [-1, 54] and params == [[0, [0, 1]]]]
assert len(lock) == 1 and len(unlock) == 1 and len(wait) == 1
assert lock[0] < wait[0] < unlock[0]

# Timer "mf" expiry: health 10, perk_mf cleared, Update_Stats.
expiry = find(game, 447763850172505)
assert expiry is not None
assert '"mf"' in json.dumps(expiry[5])
assert var_set(expiry, 15) == [0, 10]
assert any(a[:2] == [-1, 41] and [11, "perk_mf"] in a[5] and [7, [0, 0]] in a[5]
           for a in expiry[6])
assert any(a[:2] == [189, 69] and [1, [2, "Update_Stats"]] in a[5]
           for a in expiry[6])

# perk_mf consumers: +20 player object variable3, +100 player variable15.
speed = find(game, 140825177422390)
assert speed is not None and any(
    a[:2] == [193, 83] and [10, 3] in a[5] and [7, [0, 20]] in a[5]
    for a in speed[6])
health = find(game, 532637285043609)
assert health is not None and any(
    a[:2] == [181, 83] and [10, 15] in a[5] and [7, [0, 100]] in a[5]
    for a in health[6])

print("PASS: original throwable variable27 branches and Adrenaline 45 are pinned")
