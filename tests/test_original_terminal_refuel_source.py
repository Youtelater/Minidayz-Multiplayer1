#!/usr/bin/env python3
"""Pin the original radiation-terminal refuel and frame-6 source records.

Root 797144812481933 runs while PlayerBase181 overlaps terminal 1113. Its
children test the picked fuel source against 25 and the tank (var1) against
25 and 50, transfer 25, play action_refuel_0 and log strings 148 (red) or
218 (green). Root 770067287012560 requires tank var1 > 0 and busy var2 == 0
before the two map_fs transitions that the existing radiation test pins.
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


# Player overlaps terminal 1113.
# The export repeats this inherited record; select the live copy whose
# children are the four refuel branches below.
refuel = [event for event in by_uid[797144812481933]
          if [c[4] for c in event[7] if isinstance(c, list) and c[0] == 0] ==
          [394018570394975, 165763134045579, 584941161199006, 737398725858576]]
assert refuel, "live refuel record missing"
refuel = refuel[0]
assert refuel[5] == [[181, 108, None, 0, False, False, False,
                      132196711094482, False, [[4, 1113]]]]
children = [c for c in refuel[7] if isinstance(c, list) and c[0] == 0]
assert [c[4] for c in children] == [
    394018570394975, 165763134045579, 584941161199006, 737398725858576]


def cond(event, object_id, variable, operator, value):
    return any(c[:2] == [object_id, 71] and c[9] ==
               [[10, variable], [8, operator], [7, [0, value]]]
               for c in event[5])


def item_cond(event, operator, value):
    return any(c[:2] == [189, 112] and c[9][1] == [8, operator] and
               c[9][2] == [7, [0, value]] for c in event[5])


def log_string(event):
    for action in event[6]:
        if action[:2] != [189, 69]:
            continue
        for param in action[5]:
            if param[0] != 13 or param[1][0] != 7:
                continue
            expression = param[1][1]
            assert expression[0] == 20
            return expression[5][0][1]
    return None


def sound(event):
    for action in event[6]:
        if action[:2] == [187, 114]:
            return action[5][0][1][0]
    return None


# 394018570394975: fuel source < 25 -> log 148 red, nothing transferred.
low = children[0]
assert item_cond(low, 2, 25)
assert log_string(low) == 148
# 165763134045579: tank >= 50 -> log 218 green.
full = children[1]
assert cond(full, 1113, 1, 5, 50)
assert log_string(full) == 218
# 584941161199006: source >= 25, tank >= 25 and < 50 -> set tank 50.
fill = children[2]
assert item_cond(fill, 5, 25)
assert cond(fill, 1113, 1, 5, 25)
assert cond(fill, 1113, 1, 2, 50)
assert any(a[:2] == [1113, 88] and a[5] == [[10, 1], [7, [0, 50]]]
           for a in fill[6])
# The transfer subtracts 25 from the picked source, floored at zero.
assert any(a[:2] == [189, 272] and a[5] == [[7, [18,
           [12, [5, [20, 189, 93, False, None, [[0, 1]]], [0, 25]],
            [0, 0]], [2, "zero"],
           [5, [20, 189, 93, False, None, [[0, 1]]], [0, 25]]]]]
           for a in fill[6])
assert sound(fill) == "action_refuel_0"
# 737398725858576: low tank adds 25.
add = children[3]
assert item_cond(add, 5, 25)
assert cond(add, 1113, 1, 2, 25)
assert any(a[:2] == [1113, 83] and a[5] == [[10, 1], [7, [0, 25]]]
           for a in add[6])
assert sound(add) == "action_refuel_0"

# Frame 6 is reachable only with positive fuel and no busy flag.
frame6 = one(770067287012560)
assert any(c[:2] == [1113, 71] and c[9] ==
           [[10, 1], [8, 4], [7, [0, 0]]] for c in frame6[5])
assert any(c[:2] == [1113, 71] and c[9] ==
           [[10, 2], [8, 0], [7, [0, 0]]] for c in frame6[5])
assert [c[4] for c in frame6[7]
        if isinstance(c, list) and c[0] == 0][:2] == [
            912026894127838, 368947078411327]

# The native model keeps the original transfer and capacity.
header = (ROOT / "include/minidayz/source_chemical_protection.hpp").read_text()
for text in ("fuel_capacity=50", "refuel_transfer=25",
             "minimum_refuel_source=refuel_transfer", "refuel(int source_fuel)",
             "source_terminal_button_ready", "struct Snapshot"):
    assert text in header, text
save_header = (ROOT / "include/minidayz/save_game.hpp").read_text()
assert "SourceRadiationTerminal::Snapshot terminal{}" in save_header
save_source = (ROOT / "source/save_game.cpp").read_text()
assert "kTerminalPrefix=0x54" in save_source
assert "read_terminal_state" in save_source and "write_terminal_state" in save_source
main = (ROOT / "source/main.cpp").read_text()
for text in ("request_source_radiation_terminal", "refuel_source_terminal",
             "advance_source_radiation_terminal", "source_terminal_map_fs_",
             "kOriginalRadiationTerminalSpawnAction"):
    assert text in main, text
audio = (ROOT / "source/stage2_audio.cpp").read_text()
assert "romfs:/wav/action_refuel_0.wav" in audio
print("PASS original terminal refuel, frame-6 guards and native wiring")
