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


# Live and sleep needs ticks are independently checked against root source.
root=json.loads(re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)","-",
    (R/"data.deobfuscated.js").read_text(encoding="utf-8-sig")))["project"]
original={e[4]:e for e in nodes(dict(root[6])["Game_events"])}
for uid in (750455457463727,985925996128270):
    assert [a[5] for a in original[uid][6] if a[:2]==[181,87]]==[
        [[10,14],[7,[23,"Thirsty_current"]]],
        [[10,13],[7,[23,"Starving_current"]]]]
for uid,var,rate,perk in (
    (5639327150613063,14,"Thirsty_current","perk_camel"),
    (169712173195588,14,"Thirsty_current","perk_camel"),
    (5759709044609146,13,"Starving_current","perk_hamster"),
    (814421120120570,13,"Starving_current","perk_hamster")):
    e=original[uid]
    assert e[5][0][9]==[[11,perk],[8,4],[7,[0,0]]]
    assert e[6][0][:2]==[181,83]
    assert e[6][0][5]==[[10,var],[7,[6,[23,rate],[0,0.1]]]]
for uid,var in ((3061916479508953,13),(189697530221985,14),
                (524221221766094,13),(435968915431029,14)):
    e=original[uid]
    assert e[5][0][9]==[[10,var],[8,2],[7,[0,0]]]
    assert e[6][0][5]==[[10,var],[7,[0,0]]]
    assert e[6][1][:2]==[181,87] and e[6][1][5]==[[10,15],[7,[0,1]]]
assert original[376072841791098][5][0][9]==[[11,"perk_sweethome"],[8,4],[7,[0,1]]]
assert [a[5] for a in original[376072841791098][6]]==[
    [[10,14],[7,[1,0.15]]],[[10,13],[7,[1,0.15]]]]
assert game.count("player_.apply_source_needs_tick(preview_rules_,")==2
assert "player_.update_survival(5.0f,preview_rules_)" not in game
print("PASS original live/sleep needs drain, perk refunds and negative-only damage")


# Independent live bleeding and infection cadences from Player stats.
bleed=original[682069609915818]
assert bleed[5][0][9]==[[10,22],[8,0],[7,[0,1]]]
assert bleed[5][1][:2]==[-1,77] and bleed[5][1][9]==[[0,[0,1]]]
assert any(a[:2]==[181,87] and a[5]==[
    [10,15],[7,[18,[17,[23,"perk_metabolism"],[0,1]],[1,0.25],[1,0.5]]]]
    for a in bleed[6])
infect=original[4922311396419063]
assert infect[5][0][9]==[[10,35],[8,0],[7,[0,1]]]
assert infect[6][0][:2]==[181,87] and infect[6][0][5]==[[10,15],[7,[0,1]]]
assert infect in original[2665582317889917][7]
assert infect not in list(nodes(original[985925996128270][7]))
assert "source_survival_.five_second_tick(player_,preview_rules_," in game
assert "player.apply_source_infection_tick();" in (R/"include/minidayz/source_survival_state.hpp").read_text()
assert "while(source_bleeding_tick_elapsed_>=1.0f)" in game
assert "player_.apply_source_bleeding_tick(" in game
print("PASS original one-second bleeding and five-second live infection damage")


# The original resistance and temporary regeneration rows are independently
# checked directly against the root event nodes, including activation mode.
survival_header=(R/"include/minidayz/source_survival_state.hpp").read_text()
rows=re.findall(r"\{(\d+),(true|false),(-?\d+),(\d+)ULL\}",survival_header)
assert len(rows)==15
for item,secondary,delta,uid in rows:
    e=original[int(uid)]
    n=int(delta)
    assert any(a[:2]==[181,83 if n>0 else 87] and
               a[5]==[[10,50],[7,[0,abs(n)]]] for a in e[6])
for item,duration,uid in re.findall(r"\{(\d+),(\d+),(\d+)ULL\}",survival_header):
    e=original[int(uid)]
    assert any(a[:2]==[181,88] and a[5]==[[10,33],[7,[0,1]]] for a in e[6])
    assert any(a[:2]==[181,88] and a[5]==[[10,33],[7,[0,0]]] for a in e[6])
    assert sum(a[5][0][1][1] for a in e[6]
               if a[:2]==[-1,54] and a[5][0][1][0]==0)==int(duration)+(2 if int(item) in (29,62,73,724) else 4 if int(item)==725 else 3)
assert any(a[:2]==[181,106] and a[5]==[[0,[0,60]],[3,0],[1,[2,"immune"]]]
           for a in original[2685722908167941][6])
assert original[551795347022184][6][0][5]==[[10,51],[3,0]]
assert original[5178766751615405][5][0][9]==[[7,[19,95,[[0,50]]]],[8,4],[7,[0,28]]]
print("PASS original resistance item rows, regeneration waits and immunity timer")


# Normal Map start body stats and Update_Stats ceiling.
layout=next(l for l in root[5] if l[0]=="Map")
actor=next(i for layer in layout[6] for i in layer[14]
           if i[1]==181 and i[2]==923)
assert actor[3][13:17]==[[75],[75],[100],[75]]
assert original[8883486856071604][6][-1][5]==[[10,16],[7,[0,100]]]
assert "state.temperature = 75.0f;" in game
assert "preview_rules_.max_temperature = 100.0f;" in game
print("PASS original Map starting needs and warmth cap")

# Construct comparison opcode 5 includes the threshold, for both live
# and sleep regeneration. The HUD uses the same native conditions.
assert re.search(r"case 4:return (\w+)>(\w+);case 5:return \1>=\2;",
                 (R/"c2runtime.js").read_text(encoding="utf-8-sig"))
for uid in (7874329434067746,242298570390211):
    comparisons={tuple(c[9][0]):c[9][1:] for c in original[uid][5]
                 if c[:2]==[181,71]}
    for stat in (13,14,16,50):
        assert comparisons[(10,stat)]==[[8,5],[7,[0,50]]]
assert "source_survival_.regeneration_conditions(p)" in game
print("PASS original live and sleep regeneration includes 50")


# Ordinary contamination is based on Sprite1126 overlap and distance,
# not on the unrelated map_fs radiation counter.
contact=original[1542390308775335]
assert contact[5][0][9]==[[4,1126]]
assert contact[5][1][9][1:]==[[8,3],[7,[0,800]]]
assert contact[6][0][5]==[[11,"perk_wuran"],[7,[0,1]]]
infection=original[1610582154600209]
assert infection[5][0][9]==[[10,51]] and infection[5][0][5]
assert infection[5][-1][9]==[[11,"perk_wuran"],[8,5],[7,[0,6]]]
assert infection[6][0][5]==[[10,35],[7,[0,1]]]
assert original[1908476774148344][6][0][5]==[[10,50],[7,[0,2]]]
assert original[8187326131163544][6][0][5]==[[11,"perk_fangdu"],[7,[0,1]]]
assert "source_survival_.contamination_tick(player_,preview_rules_," in game
assert "contamination_mask || pox_gas_protected" in game
print("PASS original contamination contact, infection and resistance events")

assert any(a[:3]==[15,244,"Flash"] and
           a[5]==[[0,[1,0.5]],[0,[1,0.5]],[0,[0,1]]] for a in bleed[6])
assert "source_bleeding_tick_elapsed_>=0.5f" in game
print("PASS original bleeding HUD flash timing")

# The original bleeding decal is created at Sprite181 image point 2,
# shifted by 15 pixels, then uses the source frame and angle draws.
assert any(a[:2]==[181,73] and a[5]==[[4,251],[5,[2,"items_on_ground"]],[7,[0,2]]]
           for a in bleed[6])
assert any(a[:2]==[251,55] and a[5]==[[0,[4,[20,251,66,False,None],[0,15]]]]
           for a in bleed[6])
assert any(a[:2]==[251,72] and a[5]==[[0,[19,82,[[0,1],[0,2],[0,0]]]]]
           for a in bleed[6])
assert any(a[:2]==[251,109] and a[5]==[[0,[19,95,[[0,360]]]]]
           for a in bleed[6])
assert root[3][181][7][0][7][0][9][1]==["head",0.5,0.5666666626930237]
decal=next(i for layer in layout[6] for i in layer[14] if i[1]==251)
assert decal[4][0]==[1,0,50,1,1]
assert [entry[0] for entry in root[3][251][8]]==["Fade","NoSave"]
assert "renderer.draw_source_sprite(251,0,blood.frame" in game
print("PASS original blood decal placement, random frames, angle, and fade")

wire=original[9428524688494565]
assert wire[5][0][:2]==[193,178] and wire[5][0][9]==[[4,572]]
assert wire[6][0][5]==[[0,[1,1]],[3,0],[1,[2,"Barbwire"]]]
assert wire[6][1][5]==[[10,6],[7,[0,45]]]
assert original[728599270258201][6][0][5]==[[10,6],[7,[0,0]]]
assert all(frame[10]==[] for frame in root[3][572][7][0][7])
assert "speed_effects.damage_slowdown=wire_slowdown_.penalty()" in game
print("PASS original deployed wire collision and named slowdown timer")

# Original accepted zombie wound and tank slowdown timer actions.
for uid in (791147402355693,507447921773060):
    e=original[uid]
    assert any(a[:3]==[181,251,"Timer"] and a[5]==[[1,[2,"Bleed"]]] for a in e[6])
    assert any(a[:3]==[181,106,"Timer"] and a[5]==[[0,[18,[12,[23,"perk_metabolism"],[0,2]],[0,30],[0,60]]],[3,0],[1,[2,"Bleed"]]] for a in e[6])
    assert any(a[:2]==[181,88] and a[5]==[[10,22],[7,[0,1]]] for a in e[6])
assert original[577333753615269][6][0][5]==[[10,22],[7,[0,0]]]
tank=next(e for e in nodes(dict(root[6])["Game_events"]) if e[4]==919883555479350 and e[5][0][9][-1]==[7,[2,"zed_tank"]])
assert any(a[:3]==[181,106,"Timer"] and a[5]==[[0,[1,2]],[3,0],[1,[2,"Barbwire"]]] for a in tank[6])
assert any(a[:2]==[193,88] and a[5]==[[10,6],[7,[0,50]]] for a in tank[6])
assert "source_survival_.update_wound(dt,player_)" in game
print("PASS original Bleed duration/restart/expiry and shared tank/wire timer")

# Root item708 completion and mask wear, not inferred from the tracker.
lp=original[113118391751308]
assert any(a[:3]==[181,106,"Timer"] and a[5]==[[0,[0,120]],[3,0],[1,[2,"LP"]]] for a in lp[6])
assert any(a[:2]==[-1,41] and a[5]==[[11,"perk_lanpian"],[7,[0,1]]] for a in lp[6])
assert original[818620925002184][5][0][9]==[[1,[2,"LP"]]]
assert original[818620925002184][6][0][5]==[[11,"perk_lanpian"],[7,[0,0]]]
icon=next(i for layer in layout[6] for i in layer[14] if i[1]==1185)
assert icon[0][:5]==[361,31,0,26,30]
wear=original[1111579851506865]
assert wear[5][0][9]==[[11,"perk_wuran"],[8,4],[7,[0,0]]]
assert wear[5][1][9]==[[11,"perk_geli"],[8,1],[7,[0,1]]]
assert wear[5][2][9]==[[0,[0,0.6]]]
assert wear[6][0][5]==[[11,"perk_neiceng2"],[7,[0,-0.1]]]
assert "consume_contamination_mask_wear(contamination_mask)" in game
assert "set_source_mask_filter_charge(" in game
assert "std::max(0,equipment_.source_mask_filter_charge()-10)" in game
assert "art(1185,0,361,31,26,30" in game
print("PASS original LP timer/icon and mask filter wear")
