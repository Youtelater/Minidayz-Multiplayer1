#!/usr/bin/env python3
"""Pin the original radiation-terminal return-path visuals.

The frame-6 guard 770067287012560 owns the two transitions:
912026894127838 reads terminal frame 0 and 368947078411327 reads terminal
frame 1. Both run the engine cues, two Waits, the minimap opacity, the 5-fuel
cost and the x moves. The return branch alone restores six Sprite animations,
resets four zed scales, logs fs_byt_1 and destroys the radiation buff icon
1341. Button 736 is created by 146542476182690 at (object512.x - 100,
object512.y) and set to frame 6.
"""
from pathlib import Path
import json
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


def actions(event):
    return [a for a in event[6] if isinstance(a, list) and len(a) > 1]


def frame_condition(event, object_id, value):
    return any(c[:2] == [object_id, 64] and c[9] == [[8, 0], [0, [0, value]]]
               for c in event[5])


# The frame-6 guard selects both transitions.
guard = one(770067287012560)
assert [c[4] for c in guard[7] if isinstance(c, list) and c[0] == 0] == [
    912026894127838, 368947078411327, 325096497311515, 710373637744358]

enter = one(912026894127838)
leave = one(368947078411327)

# Enter reads frame 0, return reads frame 1. Each writes the opposite frame.
assert frame_condition(enter, 1113, 0)
assert frame_condition(leave, 1113, 1)


def kinds(event):
    return [a[1] for a in actions(event)]


assert kinds(enter) == [88, 114, 54, 163, 87, 41, 69, 47, 72, 54, 47, 114, 88]
assert kinds(leave) == [88, 114, 54, 163, 87, 41,
                        160, 160, 160, 160, 160, 160,
                        99, 99, 99, 99,
                        69, 53, 47, 72, 54, 47, 114, 88]


def action(event, index):
    return actions(event)[index]


# Shared leading actions: busy, engine-start cue, 2 s wait, minimap opacity,
# fuel cost, map_fs.
for event in (enter, leave):
    assert action(event, 0)[:2] == [1113, 88] and action(event, 0)[5] == [[10, 2], [7, [0, 1]]]
    start_cue = action(event, 1)
    assert start_cue[:2] == [187, 114]
    assert start_cue[5][0] == [2, ["car_engine_start_uaz", False]]
    assert start_cue[5][3] == [4, 181]
    assert action(event, 2)[:2] == [-1, 54] and action(event, 2)[5] == [[0, [0, 2]]]
    assert action(event, 3)[:2] == [519, 163] and action(event, 3)[5] == [[0, [0, 100]]]
    assert action(event, 4)[:2] == [1113, 87] and action(event, 4)[5] == [[10, 1], [7, [0, 5]]]
    assert action(event, 5)[:2] == [-1, 41] and action(event, 5)[5][0] == [11, "map_fs"]
    end_cue = [a for a in actions(event) if a[:2] == [187, 114]][1]
    assert end_cue[5][0] == [2, ["car_engine_stop_uaz", False]]
    assert end_cue[5][3] == [4, 1113]
    assert actions(event)[-1][:2] == [1113, 88] and actions(event)[-1][5] == [[10, 2], [7, [0, 0]]]

assert action(enter, 5)[5] == [[11, "map_fs"], [7, [0, 1]]]
assert action(leave, 5)[5] == [[11, "map_fs"], [7, [0, 0]]]

# Enter: log fs_byt_2, terminal +610, frame 1, wait 1, player x = terminal x + 50.
assert action(enter, 6)[:2] == [189, 69] and action(enter, 6)[5][0] == [1, [2, "fs_byt_2"]]
move = action(enter, 7)
assert move[:2] == [1113, 47]
assert move[5][0] == [0, [4, [20, 1113, 65, False, None], [0, 610]]]
assert move[5][1] == [0, [20, 1113, 66, False, None]]
assert action(enter, 8)[:2] == [1113, 72] and action(enter, 8)[5] == [[0, [0, 1]]]
assert action(enter, 9)[:2] == [-1, 54] and action(enter, 9)[5] == [[0, [0, 1]]]
player = action(enter, 10)
assert player[:2] == [193, 47]
assert player[5][0] == [0, [4, [20, 1113, 65, False, None], [0, 50]]]

# Return: six Sprite SetAnimation("Default", from beginning 1).
expected_objects = [336, 340, 199, 308, 608, 609]
for index, object_id in zip(range(6, 12), expected_objects):
    act = action(leave, index)
    assert act[:2] == [object_id, 160], (index, act[:2])
    assert act[5] == [[1, [2, "Default"]], [3, 1]]

# Return: four Sprite SetScale(1).
for index, object_id in zip(range(12, 16), [1062, 716, 934, 849]):
    act = action(leave, index)
    assert act[:2] == [object_id, 99], (index, act[:2])
    assert act[5] == [[0, [1, 1]]] or act[5] == [[0, [0, 1]]]

# Return: log fs_byt_1, destroy the radiation buff icon, terminal -610,
# frame 0, wait 1, player x = terminal x + 50.
assert action(leave, 16)[:2] == [189, 69]
assert action(leave, 16)[5][0] == [1, [2, "fs_byt_1"]]
assert action(leave, 17)[:2] == [1341, 53]
move = action(leave, 18)
assert move[:2] == [1113, 47]
assert move[5][0] == [0, [5, [20, 1113, 65, False, None], [0, 610]]]
assert action(leave, 19)[:2] == [1113, 72] and action(leave, 19)[5] == [[0, [0, 0]]]
assert action(leave, 20)[:2] == [-1, 54] and action(leave, 20)[5] == [[0, [0, 1]]]
player = action(leave, 21)
assert player[:2] == [193, 47]
assert player[5][0] == [0, [5, [20, 1113, 65, False, None], [0, 50]]]

# Button 736: created on GUI_controls at (object512.x - 100, object512.y),
# then frame 6 of animation Default.
button_event = one(146542476182690)
assert any(c[:2] == [181, 108] for c in button_event[5])
create = actions(button_event)[0]
assert create[:2] == [-1, 94]
assert create[5][0] == [4, 736]
assert create[5][1] == [5, [2, "GUI_controls"]]
assert create[5][2] == [0, [5, [20, 512, 65, False, None], [0, 100]]]
assert create[5][3] == [0, [20, 512, 66, False, None]]
assert actions(button_event)[1][:2] == [736, 72]
assert actions(button_event)[1][5] == [[0, [0, 6]]]

# Object frame data: 736 frame 6 reuses frame 1's atlas rectangle, and 199/308
# have no Default animation, so the source action 160 does nothing there.
parsed = json.loads((ROOT / "data/stage1/construct_project_parsed.json").read_text())["project"]
object_types = parsed[3]
button = object_types[736]
assert button[7][0][0] == "Default"
frames = button[7][0][7]
assert len(frames) == 7
assert frames[6][0:6] == frames[1][0:6]
assert (frames[6][2], frames[6][3], frames[6][4], frames[6][5]) == (53, 1, 50, 50)
for object_id in (336, 340, 608, 609):
    names = [a[0] for a in object_types[object_id][7]]
    assert "Default" in names, (object_id, names)
for object_id in (199, 308):
    names = [a[0] for a in object_types[object_id][7]]
    assert names == ["in", "fushe"], (object_id, names)

# Extra frame-6 children: the minimap hide path and the radiation visuals.
minimap = one(325096497311515)
inner = [c for c in minimap[7] if isinstance(c, list) and c[0] == 0][0]
assert any(c[:2] == [519, 108] for c in inner[5])
assert any(a[:2] == [519, 163] and a[5] == [[0, [0, 0]]] for a in actions(inner))
assert any(a[:2] == [797, 53] for a in actions(inner))
assert any(a[:2] == [-1, 54] and a[5] == [[0, [0, 2]]] for a in actions(inner))
value_action = [a for a in actions(inner) if a[:2] == [435, 118]][0]
assert value_action[5][0][1][:2] == [20, 543]
assert value_action[5][0][1][5][0][:2] == [18, [12, [23, "map_fs"], [0, 0]]]

radiation = [event for event in by_uid[710373637744358]
             if any(isinstance(c, list) and c[0] == 0 for c in event[7])]
assert len(radiation) == 2
visual = [c for c in radiation[0][7] if isinstance(c, list) and c[0] == 0]
switch = [e for e in visual if e[4] == 438522417000396][0]
for object_id in (336, 340, 199, 308):
    assert any(a[:2] == [object_id, 160] and a[5] == [[1, [2, "fushe"]], [3, 1]]
               for a in actions(switch))
for object_id in (1062, 716, 934, 849):
    assert any(a[:2] == [object_id, 99] and a[5] == [[0, [1, 1.2]]]
               for a in actions(switch))
assert any(a[:2] == [1341, 53] for a in actions(switch))
buff = [e for e in visual if e[4] == 120970525948562][0]
assert any(c[:2] == [1062, 71] and c[9] == [[10, 3], [8, 1], [7, [0, 22]]]
           for c in buff[5])
assert any(a[:2] == [608, 160] and a[5] == [[1, [2, "fs_buff"]], [3, 1]]
           for a in actions(buff))
assert any(a[:2] == [609, 160] and a[5] == [[1, [2, "fs_buff"]], [3, 1]]
           for a in actions(buff))
assert any(a[:2] == [1062, 73] and a[5][0] == [4, 1341] and a[5][1] == [5, [2, "Zeds"]]
           for a in actions(buff))
assert any(a[:2] == [1341, 57] and a[5] == [[4, 1062], [3, 0]] for a in actions(buff))
frame_one_record = [e for e in radiation if any(
    c[:2] == [1113, 64] and c[9] == [[8, 0], [0, [0, 1]]] for c in e[5])][0]
frame_one_child = [c for c in frame_one_record[7] if isinstance(c, list) and c[0] == 0][0]
assert any(c[:2] == [519, 108] for c in frame_one_child[5])
assert any(a[:2] == [519, 163] and a[5] == [[0, [0, 0]]]
           for a in actions(frame_one_child))

header = (ROOT / "include/minidayz/source_terminal_visuals.hpp").read_text()
for text in ("kTerminalEnterSteps", "kTerminalLeaveSteps", "kTerminalAnimationRestores",
             "kTerminalScaleRestores", "TerminalButtonArtwork",
             "terminal_player_x", "player_offset_from_terminal",
             "animation_exists", "kTerminalReturnDestroyedObject",
             "TerminalFrameSixExtras", "radiation_actor_scale"):
    assert text in header, text
test_source = (ROOT / "tests/source_terminal_visuals_tests.cpp").read_text()
assert "PASS original radiation terminal visuals" in test_source
print("PASS original radiation terminal return-path visuals")
