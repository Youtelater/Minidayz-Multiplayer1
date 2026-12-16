#!/usr/bin/env python3
"""Source contract for original Fertilizer 123, farm plot 1061 and berry bush 296."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

d = decode((ROOT / "data.deobfuscated.js").read_bytes())
root = d[6][0][1][484][7][9][7][2]
gardening = d[6][0][1][484][7][15]


def walk(n):
    if not isinstance(n, list):
        return
    if len(n) >= 7 and isinstance(n[4], int) and isinstance(n[6], list):
        yield n
        if len(n) > 7 and isinstance(n[7], list):
            for ch in n[7]:
                yield from walk(ch)
    else:
        for ch in n:
            yield from walk(ch)


events = list(walk(root))
by_uid = {e[4]: e for e in events}
gardening_events = list(walk(gardening))
gby = {e[4]: e for e in gardening_events}
all_events = {e[4]: e for e in walk(d)}


def branch(item_id):
    for e in events:
        for c in e[5]:
            if isinstance(c, list) and c[:2] == [189, 112] and len(c) > 9:
                if '[7,[0,%d]]' % item_id in json.dumps(c[9], separators=(",", ":")):
                    return e
    raise AssertionError("missing item branch %d" % item_id)


def actions_of(e):
    return json.dumps(e[6], separators=(",", ":"))


FERTILIZER_BRANCH = 222402211273293
FARM_APPLY = 505204611212869
FARM_MATURE = 869607898689169
BERRY_APPLY = 554950254366986
BERRY_REJECT = 238950317321482
GROW_TICK = 8223935543295111
WITHER_CHECK = 4477707789996692
WITHER_EVENT = 4174445368431701
MATURE_EVENT = 5548513134936563
FIELD_TICK = 320213788928716
RETURN_EXPR = (
    "[7,[18,[12,[5,[20,189,93,false,null,[[0,1]]],[0,25]],"
    "[0,0]],[0,0],[5,[20,189,93,false,null,[[0,1]]],[0,25]]]]"
)

branch123 = branch(123)
assert branch123[4] == FERTILIZER_BRANCH
assert FARM_APPLY in by_uid and FARM_MATURE in by_uid
assert BERRY_APPLY in by_uid and BERRY_REJECT in by_uid

# Farm fertilizer: rejects boolean var1=true OR var3=true (OR event), accepts
# both false, applies source return condition and +500 without setting frame
# unless the child threshold >=1440 matures the plot.
farm_apply = by_uid[FARM_APPLY]
assert farm_apply[2] is False
assert len(farm_apply[5]) == 2
for c in farm_apply[5]:
    assert c[:2] == [1061, 91] and c[5] is True
assert {json.dumps(c[9], separators=(",", ":")) for c in farm_apply[5]} == {
    "[[10,1]]", "[[10,3]]"}
assert RETURN_EXPR in actions_of(farm_apply)
assert "[1061,83,null,993634238634341,false,[[10,0],[7,[0,500]]]]" in actions_of(farm_apply)
assert "[189,69,null,505636192660938,false,[[1,[2,\"Wpn_cooldown\"]],[13,[7,[0,2]]]]]" in actions_of(farm_apply)
assert "[-1,54,null,325153729608872,false,[[0,[0,2]]]]" in actions_of(farm_apply)
assert "[181,88,null,776078957677833,false,[[10,21],[7,[0,1]]]]" in actions_of(farm_apply)
assert "[181,88,null,141941002832137,false,[[10,21],[7,[0,0]]]]" in actions_of(farm_apply)
assert "[189,69,null,264931885990103,false,[[1,[2,\"Update_Stats\"]],[13]]]" in actions_of(farm_apply)

mature = by_uid[FARM_MATURE]
assert mature[5][0][:2] == [1061, 71]
assert mature[5][0][9] == [[10, 0], [8, 5], [7, [0, 1440]]]
assert "[1061,72,null,477330098403265,false,[[0,[0,6]]]]" in actions_of(mature)
assert "[1061,251,\"grow\",791274573407912,false,[[1,[2,\"grow\"]]]]" in actions_of(mature)
assert "[[10,1],[3,1]]" in actions_of(mature)

# Berry fertilizer: frame 1 is rejected; frame 0 gets same return expression,
# frame 1 set, cooldown2, wait2 and Update_Stats. There is no var0 check.
berry_reject = by_uid[BERRY_REJECT]
assert berry_reject[5][0][:2] == [296, 64]
assert berry_reject[5][0][9] == [[8, 0], [0, [0, 1]]]
berry_apply = by_uid[BERRY_APPLY]
assert berry_apply[5][0][:2] == [296, 64]
assert berry_apply[5][0][9] == [[8, 0], [0, [0, 0]]]
assert RETURN_EXPR in actions_of(berry_apply)
assert "[296,72,null,326960144174983,false,[[0,[0,1]]]]" in actions_of(berry_apply)
assert "[189,69,null,720581032057627,false,[[1,[2,\"Wpn_cooldown\"]],[13,[7,[0,2]]]]]" in actions_of(berry_apply)
assert "[-1,54,null,736579367753843,false,[[0,[0,2]]]]" in actions_of(berry_apply)
assert "[189,69,null,468704951722619,false,[[1,[2,\"Update_Stats\"]],[13]]]" in actions_of(berry_apply)

# Timer "grow" tick, wither check and mature event.
assert GROW_TICK in gby and WITHER_CHECK in gby
tick = gby[GROW_TICK]
assert tick[5][0][:2] == [1061, 107]
assert tick[5][0][2] == "grow"
assert tick[5][0][9] == [[1, [2, "grow"]]]
assert tick[5][1][:2] == [1061, 91] and tick[5][1][5] is True
assert "[1061,83,null,6899624875958957,false,[[10,0],[7,[0,20]]]]" in actions_of(tick)
assert "[1061,72,null,6490996470183128,false,[[0,[19,204,[[7,[21,1061,false,null,0],[0,240]]]]]]]" in actions_of(tick)
wither_check = gby[WITHER_CHECK]
assert wither_check[5][0][:2] == [1061, 71]
assert wither_check[5][0][9] == [[10, 0], [8, 0], [7, [0, 540]]]
assert WITHER_EVENT in gby and MATURE_EVENT in gby
wither = gby[WITHER_EVENT]
assert wither[5][0][:2] == [-1, 51]
assert wither[5][0][9] == [[7, [19, 82, [[0, 1], [0, 2], [0, 3], [0, 4]]]], [8, 0], [7, [0, 1]]]
assert "[1061,72,null,2721813187728033,false,[[0,[0,7]]]]" in actions_of(wither)
assert "[1061,251,\"grow\",7245405307696424,false,[[1,[2,\"grow\"]]]]" in actions_of(wither)
assert "[1061,161,null,8533992630737332,false,[[10,3],[3,1]]]" in actions_of(wither)
assert "[1061,167,\"Fade\",3155112114055342,false]" in actions_of(wither)
mature2 = gby[MATURE_EVENT]
assert mature2[5][0][:2] == [1061, 71]
assert mature2[5][0][9] == [[10, 0], [8, 5], [7, [0, 1440]]]
assert "[1061,72,null,5078955120272888,false,[[0,[0,6]]]]" in actions_of(mature2)
assert "[1061,251,\"grow\",603616882992582,false,[[1,[2,\"grow\"]]]]" in actions_of(mature2)
assert "[1061,161,null,7654712182541679,false,[[10,1],[3,1]]]" in actions_of(mature2)

# Player stats field tick: Every 2 seconds, field1176 overlaps crop1061 -> +1.
field = all_events[FIELD_TICK]
assert field[5][0][:2] == [-1, 77]
assert field[5][0][9] == [[0, [0, 2]]]
assert field[5][1][:2] == [1176, 108]
assert field[5][1][9] == [[4, 1061]]
assert "[1061,83,null,432509661227224,false,[[10,0],[7,[0,1]]]]" in actions_of(field)

# Berry harvest: frame1 required, frame set0, cooldown3/wait3, color yields.
for uid, animation, item in (
        (222597753434083, "red", 27),
        (4885201621258793, "yellow", 73),
        (471853373554587, "blue", 74),
        (119106250188652, "black", 114)):
    e = all_events[uid]
    assert any(c[:2] == [296, 143] and c[9] == [[1, [2, animation]]] for c in e[5])
    assert any(a[:2] == [296, 72] and a[5] == [[0, [0, 0]]] for a in e[6])
    assert any(a[:2] == [189, 69] and a[5][0] == [1, [2, "Wpn_cooldown"]]
               and a[5][1] == [13, [7, [0, 3]]] for a in e[6])
    assert any(a[:2] == [189, 69] and a[5][0] == [1, [2, "Check_space_inventory"]]
               and a[5][1] == [13, [7, [0, -1]], [7, [0, item]], [7, [0, 1]]]
               for a in e[6])

# Farm harvest: mature var1, interacts, crop type var4 maps to yield items.
harvest = all_events[8180107949089501]
assert any(c[:2] == [181, 108] and c[9] == [[4, 1061]] for c in harvest[5])
assert any(c[:2] == [1061, 91] and c[5] is False and c[9] == [[10, 1]]
           for c in harvest[5])
for uid, crop_type, expected in (
        (8748299765707688, 1, [(5, 2)]),
        (35120363571171, 2, [(32, 2)]),
        (4836628802095932, 3, [(31, 1), (31, 1)])):
    e = all_events[uid]
    assert any(c[:2] == [1061, 71] and c[9] == [[10, 4], [8, 0], [7, [0, crop_type]]]
               for c in e[5])
    calls = [a for a in e[6] if a[:2] == [189, 69]
             and a[5][0] == [1, [2, "Check_space_inventory"]]]
    got = []
    for a in calls:
        args = a[5][1]
        item = args[2][1][1]
        count = args[3][1][1] if len(args) > 3 else 1
        got.append((item, count))
    assert got == expected, (uid, got)
    assert any(a[:2] == [1061, 161] and a[5] == [[10, 3], [3, 1]] for a in e[6])
    assert any(a[:2] == [1061, 161] and a[5] == [[10, 1], [3, 0]] for a in e[6])
    assert any(a[:2] == [1061, 251] for a in e[6])
    assert any(a[:2] == [1061, 167] for a in e[6])

# Object behavior metadata: 1061 Timer "grow" (26) + Fade (31); 296 four
# two-frame berry animations and NoSave.
project = json.loads(re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-",
    (ROOT / "data/stage1" / "construct_project_parsed.json").read_text(
        encoding="utf-8-sig")))["project"]
obj1061 = project[3][1061]
assert obj1061[7] is None
assert obj1061[8] == [["grow", 26, 4691916063453963],
                      ["Fade", 31, 4407730925800981]]
obj296 = project[3][296]
assert [(a[0], len(a[7])) for a in obj296[7]] == [
    ("red", 2), ("yellow", 2), ("blue", 2), ("black", 2)]
assert obj296[8] == [["NoSave", 29, 423062851149983]]
# Source categories 1/3/4/5 select animations red/blue/yellow/black and then
# frame choose(0,1) when spawn variable 3 == 0.
for parent_uid, category, animation, child_uid in (
        (1552113303134576, 1, "red", 524169683856062),
        (8229034889000114, 3, "blue", 8505178315734373),
        (7218119429510971, 4, "yellow", 1444661926066303),
        (471157003773759, 5, "black", 826979891303012)):
    parent = all_events[parent_uid]
    assert any(c[:2] == [508, 71] and c[9] == [[10, 2], [8, 0], [7, [0, category]]]
               for c in parent[5]), parent_uid
    assert any(a[:2] == [296, 160] and a[5] == [[1, [2, animation]], [3, 1]]
               for a in parent[6]), (parent_uid, animation)
    child = all_events[child_uid]
    assert any(c[:2] == [508, 71] and c[9] == [[10, 3], [8, 0], [7, [0, 0]]]
               for c in child[5]), child_uid
    assert any(a[:2] == [296, 72] and
               a[5] == [[0, [19, 82, [[0, 0], [0, 1]]]]] for a in child[6]), child_uid

header = (ROOT / "include" / "minidayz" / "source_farming_items.hpp").read_text(
    encoding="utf-8")
for token in (
        "kSourceFertilizerItemId = 123",
        "kSourceFarmPlotObject = 1061",
        "kSourceBerryBushObject = 296",
        "kSourceFertilizerConditionStep = 25",
        "kSourceFertilizerFarmGrowth = 500",
        "kSourceFarmGrowthTick = 20",
        "kSourceFarmFieldGrowthTick = 1",
        "kSourceFarmWitherProgress = 540",
        "kSourceFarmMatureProgress = 1440",
        "kSourceFarmFrameMature = 6",
        "kSourceFarmFrameDead = 7",
        "{SourceBerryColor::red, \"red\", 27, 1, 1}",
        "{SourceBerryColor::yellow, \"yellow\", 73, 1, 4}",
        "{SourceBerryColor::blue, \"blue\", 74, 1, 3}",
        "{SourceBerryColor::black, \"black\", 114, 1, 5}"):
    assert token in header, token

print("farming items source: PASS (fertilizer uses 4x25, farm 1061 grow/frames, berry 296 frame1)")
