#!/usr/bin/env python3
"""Require original Construct AltMove speed expression and native modifier order."""
from pathlib import Path
import json,re
R=Path(__file__).resolve().parents[1]
s=(R/"data/stage1/construct_project_parsed.json").read_text(encoding="utf-8-sig")
s=re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)","-",s)
p=json.loads(s)["project"]
def nodes(seq):
    for e in seq if isinstance(seq,list) else ():
        if not isinstance(e,list) or not e:continue
        if e[0]==0 and len(e)>=7:
            yield e
            if len(e)>7:yield from nodes(e[7])
events=dict(p[6])["Game_events"]
hit=[(e,a) for e in nodes(events) for a in e[6]
     if isinstance(a,list) and len(a)>5 and a[3]==156884066447061]
assert len(hit)==1
e,a=hit[0]
assert e[4]==6013847730477848
assert a[:2]==[193,253] and a[2]=="AltMove"
v=lambda i:[21,193,False,None,i]
expected=[4,[4,[4,[4,[5,[5,[0,100],v(6)],v(7)],v(4)],v(3)],v(5)],v(8)]
assert a[5]==[[0,expected]],(a[5],expected)
header=(R/"include/minidayz/source_player_altmove.hpp").read_text()
assert "100.0f-m.damage_slowdown-m.terrain_slowdown+" in header
assert "m.energy_boost+m.runner_bonus+m.regen_bonus+" in header
game=(R/"source/main.cpp").read_text()
assert "speed_effects.runner_bonus" in game
assert "speed_effects.regen_bonus" in game
assert "source_player_altmove_max_speed(speed_effects)" in game
print("PASS: exact original AltMove SetMaxSpeed formula and verified runner/regen bonuses")


# Every original level-4, level>4 and Else movement branch has the same
# slowdown assignment, under negated sand/house and frame!=6 predicates.
all_events={e[4]:e for e in nodes(events)}
for uid in (107245267580010,879119688475516,7986168693619669):
    branch=all_events[uid]
    assert branch[2] is True
    assert [c[9][-1] for c in branch[5]]==[[0,[0,13]],[0,[0,14]]]
    assert all(c[:2]==[1066,205] for c in branch[5])
    assert any(a[:2]==[193,88] and a[5]==[[10,7],[7,[0,45]]] for a in branch[6])
for uid in (499147659597020,268975212184951,1209005968126552):
    branch=all_events[uid]
    assert [(c[0],c[1],c[5],c[9]) for c in branch[5]]==[
        (181,108,True,[[4,418]]),(193,108,True,[[4,346]])]
assert "speed_effects.terrain_slowdown=source_terrain_movement_penalty" in game
assert "terrain_collision_.sand_overlaps(x,y,15.0f)" in game
assert "source_player_base_overlaps_wall(*zone,{x,y})" in game
print("PASS original ground tile 13/14 slowdown and source sand/house exclusions")
