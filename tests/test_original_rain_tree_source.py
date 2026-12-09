#!/usr/bin/env python3
"""Pin the original Update_Stats rain tree and fire warmth source."""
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


nodes = [event for _, sheet in p[6] for event in walk(sheet)]
by_uid = {event[4]: event for event in nodes}


def children(uid):
    event = by_uid[uid]
    return [child[4] for child in event[7]
            if isinstance(child, list) and child and child[0] == 0] if len(event) > 7 else []


def condition(uid, index=0):
    return by_uid[uid][5][index][9]


def action_args(uid, object_id, action_id):
    return [action[5] for action in by_uid[uid][6]
            if action[:2] == [object_id, action_id]]


# The rain event is a child of the original Update_Stats function.
update = by_uid[6090484104052963]
assert update[5][0][:2] == [189, 40]
assert update[5][0][9] == [[1, [2, "Update_Stats"]]]
update_children = children(6090484104052963)
assert 1386894733047937 in update_children
assert update_children.index(1386894733047937) + 1 == update_children.index(8838836092073945)
assert update_children.index(8838836092073945) + 1 == update_children.index(5813304876873385)

rain = by_uid[8838836092073945]
assert condition(8838836092073945, 0) == [[11, "Rain"], [8, 0], [7, [0, 1]]]
assert rain[5][1][:2] == [193, 108]
assert rain[5][1][9] == [[4, 346]]

# Root children: snowborn == 0, then its Else (snowborn > 0).
assert children(8838836092073945) == [584591224502968, 705346726163283]
assert condition(584591224502968) == [
    [11, "perk_snowborn"], [8, 4], [7, [0, 0]]]
assert children(584591224502968) == [638019394166561, 551577037849239]
assert condition(638019394166561) == [
    [10, 17], [8, 4], [7, [0, 0]]]
assert children(638019394166561) == [564895320663736]
assert children(564895320663736) == [234310739316688, 110661674372728]

# The outerwear object's var16 is item 353 (Raincoat), var6 is condition.
raincoat = [
    [1030, 71, None, 0, False, False, False,
     395627581550699, False, [[10, 16], [8, 0], [7, [0, 353]]]],
    [1030, 71, None, 0, False, False, False,
     973442182183350, False, [[10, 6], [8, 4], [7, [0, 0]]]],
]
assert by_uid[234310739316688][5] == raincoat
assert by_uid[234310739316688][6] == []
assert by_uid[110661674372728][5][0][:2] == [-1, 70]
assert action_args(110661674372728, -1, 215)[0] == [
    [11, "Player_temperature"], [7, [7, [23, "Rain_cold"], [0, 2]]]]
# Else of var17 == 0 still writes half. It is not the snowborn Else.
assert by_uid[551577037849239][5][0][:2] == [-1, 70]
assert action_args(551577037849239, -1, 215)[0] == [
    [11, "Player_temperature"], [7, [7, [23, "Rain_cold"], [0, 2]]]]

# Else of snowborn == 0 uses the full rain write.
assert by_uid[705346726163283][5][0][:2] == [-1, 70]
assert children(705346726163283) == [216727585424070, 629017975270922]
assert condition(216727585424070) == [[10, 17], [8, 4], [7, [0, 0]]]
assert children(216727585424070) == [705280190849737]
assert children(705280190849737) == [586957702978422, 927448526676784]
assert by_uid[586957702978422][5] == [
    [1030, 71, None, 0, False, False, False,
     903478486584254, False, [[10, 16], [8, 0], [7, [0, 353]]]],
    [1030, 71, None, 0, False, False, False,
     348765649516758, False, [[10, 6], [8, 4], [7, [0, 0]]]],
]
assert by_uid[927448526676784][5][0][:2] == [-1, 70]
assert action_args(927448526676784, -1, 215)[0] == [
    [11, "Player_temperature"], [7, [23, "Rain_cold"]]]
assert by_uid[629017975270922][5][0][:2] == [-1, 70]
assert action_args(629017975270922, -1, 215)[0] == [
    [11, "Player_temperature"], [7, [23, "Rain_cold"]]]

# Fire warmth: PlayerBase overlaps active object 284, then writes 15.
fire = by_uid[5813304876873385]
assert fire[5][0][:2] == [181, 108]
assert fire[5][0][9] == [[4, 284]]
assert fire[5][1][:2] == [284, 91]
assert fire[5][1][9] == [[10, 0]]
assert action_args(5813304876873385, -1, 122)[0] == [
    [11, "Player_temperature"], [7, [0, 15]]]

header = (ROOT / "include/minidayz/weather_source.hpp").read_text()
main = (ROOT / "source/main.cpp").read_text()
for token in ("source_raincoat_condition",
              "source_rain_cold_branch",
              "source_fire_temperature",
              "source_player_near_fire"):
    assert token in header or token in main, token
assert "source_rain_cold_coat_object(\n            minidayz::items::source_construct_object" not in main
print("PASS original Update_Stats rain tree, raincoat immunity and fire warmth")
