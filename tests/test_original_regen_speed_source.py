#!/usr/bin/env python3
"""Root-original Step 4 guard: Regen level ONE must NOT boost AltMove.

The source Player stats event sets PlayerBase193.var5 to 10 only when
perk_regen > 1. Treat this as the actual Construct condition, not a
guess based on the unrelated health-regeneration effect.
"""
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools/stage1"))
from audit_original_world_exhaustive import decode

project=decode((ROOT/"data.deobfuscated.js").read_bytes())
game=dict(project[6])["Game_events"]

def walk(nodes,ancestors=(),path=()):
    for index,event in enumerate(nodes if isinstance(nodes,list) else []):
        if not isinstance(event,list) or len(event)<7 or event[0]!=0:
            continue
        here=path+(index,)
        yield here,event,ancestors
        if len(event)>7:
            yield from walk(event[7],ancestors+(event,),here)

def source_writer(event):
    return [a for a in event[6]
            if isinstance(a,list) and len(a)>5 and a[:2]==[193,88]
            and a[5] and a[5][0]==[10,5]]

records=list(walk(game))
hits=[(path,e,anc) for path,e,anc in records
      if e[4]==189013257553857]
assert len(hits)==1, "Original Regen speed event changed"
path,e,anc=hits[0]
assert any(c[:2]==[-1,46] and len(c)>9 and
           c[9]==[[11,"perk_regen"],[8,4],[7,[0,1]]]
           for c in e[5] if isinstance(c,list)), (
    "Regen speed must compare perk_regen > 1, not >=1")
writers=source_writer(e)
assert len(writers)==1 and writers[0][5][1]==[7,[0,10]], (
    "Original Regen speed var5=10 action changed")
assert any("Player stats" in str(a[1]) for a in anc if isinstance(a[1],list)), (
    "Regen event no longer under Player stats")
# Ensure the source also resets PlayerBase193.var5 when no Regen
# level-2 condition matches, avoiding a persistent +10 after loading.
resets=[]
for uid in (836845620458514,596810576849508):
    matches=[x for x in records if x[1][4]==uid]
    assert len(matches)==1, f"Source Regen reset UID {uid} changed"
    node=matches[0][1]
    assert len(source_writer(node))==1 and source_writer(node)[0][5][1]==[7,[0,0]]
    resets.append(uid)
native=(ROOT/"source/main.cpp").read_text(encoding="utf-8")
helper=(ROOT/"include/minidayz/source_player_altmove.hpp").read_text(encoding="utf-8")
assert "speed_effects.regen_bonus=minidayz::stage1::source_player_regen_speed_bonus(" in native
assert "source_regen_perk_level > 1 ? 10.0f : 0.0f" in helper
print(f"PASS source Game_events:{'.'.join(map(str,path))} "
      "Regen level2-only speed=+10, else=0; native condition matches")

# Root States and GotoSleep have different recovery action scope.
def event(uid):
    found=[e for _,e,_ in records if e[4]==uid]
    assert len(found)==1,uid
    return found[0]
def compare(e,var,opcode,value):
    return any(c[:2]==[181,71] and c[9]==[[10,var],[8,opcode],[7,[0,value]]] for c in e[5])
gain=event(4582345524187135)
assert all(compare(gain,v,5,50) for v in (13,14,16))
live=event(137772881941509)
sleep=event(252081482521525)
for e in (live,sleep):
    assert all(compare(e,v,5,80) for v in (13,14,16))
    assert compare(e,50,5,50) and compare(e,22,0,0)
    assert any(c[:2]==[-1,51] and c[9]==[[7,[19,82,[[0,1],[0,2]]]],[8,0],[7,[0,1]]] for c in e[5])
child=event(309358068626526)
assert live[6]==[] and child in live[7]
assert compare(child,35,0,1)
assert any(c[:2]==[-1,46] and c[9]==[[11,"perk_shengbing"],[8,0],[7,[0,1]]] for c in child[5])
for e in (child,sleep):
    assert any(a[:2]==[181,88] and a[5]==[[10,35],[7,[0,0]]] for a in e[6])
    assert any(a[:2]==[-1,41] and a[5]==[[11,"perk_shengbing"],[7,[0,0]]] for a in e[6])
print("PASS source inclusive resistance/recovery thresholds and distinct live/sleep cure guards")

# Contamination entry and exit intentionally have different predicates.
enter=event(1542390308775335)
leave=event(1027235222418626)
assert any(c[:2]==[181,108] and not c[5] and c[9]==[[4,1126]] for c in enter[5])
assert any(c[:2]==[181,108] and c[5] and c[9]==[[4,1126]] for c in leave[5])
assert any(c[:2]==[-1,51] and c[9][1:]==[[8,3],[7,[0,800]]] for c in enter[5])
assert any(a[:2]==[-1,41] and a[5]==[[11,"perk_wuran"],[7,[0,0]]] for a in leave[6])
for obj,size in ((181,30),(1126,2000)):
    frame=project[3][obj][7][0][7][0]
    assert frame[4:6]==[size,size] and frame[7:9]==[0.5,0.5] and frame[10]==[]
outer=event(708791611740826)
outer_reset=event(683836144144955)
assert outer_reset in outer[7]
assert any(c[:2]==[181,108] and not c[5] and c[9]==[[4,1126]] for c in outer[5])
assert any(c[:2]==[-1,51] and c[9][1:]==[[8,4],[7,[0,800]]] for c in outer[5])
assert any(a[:2]==[-1,41] and a[5]==[[11,"perk_wuran"],[7,[0,0]]] for a in outer_reset[6])
positions={e[4]:p for p,e,_ in records}
assert positions[1908476774148344]<positions[1111579851506865]<positions[1027235222418626]<positions[708791611740826]<positions[1542390308775335]
reset="if(!contamination_contact && !source_pox_in)source_survival_.clear_contamination();"
assert reset in native
assert native.index("source_survival_.consume_contamination_mask_wear(contamination_mask)")<native.index(reset)<native.index("source_survival_.contamination_tick(player_,")
print("PASS source contamination exit and outer-band reset, ordered after States/filter wear")

# Source live ordinary needs are skipped during Smoked; sleep is unconditional.
smoked=event(742352879249613)
needs=event(750455457463727)
assert smoked[5][0][:2]==[181,91] and smoked[5][0][9]==[[10,52]]
assert smoked[5][0][5] is False and smoked[6]==[]
assert needs[5][0][:2]==[-1,70]
assert event(2665582317889917)[7][:2]==[smoked,needs]
assert {a[5][0][1] for a in needs[6] if a[:2]==[181,87]}=={13,14}
sleep_needs=event(985925996128270)
assert {a[5][0][1] for a in sleep_needs[6] if a[:2]==[181,87]}=={13,14}
assert "if(source_survival_.ordinary_needs_drain())" in native
print("PASS original Smoked ordinary needs guard and unconditional sleep needs")

# Root item_activate mask underlayers use IDs 133/135, not only regular
# ground IDs 250/271. MDZPlayerDropTable/MDZItemVariants links their art.
for uid,item,obj in ((8215025199251442,133,61),(6611161850005466,135,1088)):
    parent=event(uid)
    assert parent[5][0][9][-1]==[7,[0,item]]
    child=next(e for e in parent[7] if any(
        a[:2]==[-1,41] and a[5]==[[11,"perk_neiceng1"],[7,[0,item]]]
        for a in e[6]))
    assert any(a[:2]==[181,73] and a[5][0]==[4,obj] for a in child[6])
    assert [c[9] for c in child[5]]==[[[10,7],[8,1],[7,[0,k]]] for k in (19,14,1)]
    assert any(a[:2]==[obj,137] and a[5]==[[5,[2,"player_helmets"]]] for a in child[6])
mask_header=(ROOT/"include/minidayz/source_radiation_zone.hpp").read_text(encoding="utf-8")
assert "(item==133 || item==135)" in mask_header
print("PASS original activated mask IDs 133/135 and corresponding world mask objects")

# Root item143 recharge uses a two-second Wait and chooses its branch before it.
charcoal=event(918679625520215)
assert charcoal[5][0][9][-1]==[7,[0,143]]
full=event(484317761333424)
half=event(464658495689433)
assert [c[9] for c in full[5]]==[[[11,"perk_neiceng2"],[8,5],[7,[0,50]]],[[11,"perk_neiceng2"],[8,2],[7,[0,100]]]]
assert half[5][0][9]==[[11,"perk_neiceng2"],[8,2],[7,[0,50]]]
for node in (full,half):
    assert any(a[:2]==[-1,54] and a[5]==[[0,[0,2]]] for a in node[6])
    assert node[6][0][:2]==[189,272] and node[6][0][5]==[[7,[5,[20,189,93,False,None,[[0,1]]],[0,1]]]]
assert full[6][-1][:2]==[-1,41] and full[6][-1][5]==[[11,"perk_neiceng2"],[7,[0,100]]]
assert half[6][-1][:2]==[-1,122] and half[6][-1][5]==[[11,"perk_neiceng2"],[7,[0,50]]]
assert "begin_charcoal(equipment_.source_mask_filter_charge())" in native
assert "set_source_mask_filter_charge(" in native
print("PASS original charcoal spend, threshold, Wait and recharge branches")

cigarette=event(739632086173443)
assert cigarette[5][0][9][-1]==[7,[0,120]]
assert cigarette[6][0][5][0]==[1,[2,"Check_fire_cigarets"]]
fire_check=event(291301015010422)
assert [node[4] for node in fire_check[7]]==[
    833334440923038,251916902456122,746848947974089,469815765152973]
assert event(833334440923038)[5][1][9]==[[4,284]]
for uid,item in ((748709804813257,24),(487723610744143,125)):
    assert event(uid)[5][0][9]==[[7,[0,item]]]
actions=event(357053444522883)[6]
assert any(a[:2]==[-1,54] and a[5]==[[0,[0,2]]] for a in actions)
assert any(a[:3]==[181,106,"Timer"] and a[5]==[[0,[0,60]],[3,0],[1,[2,"Smoked"]]] for a in actions)
assert event(485012554906311)[6][-1][5]==[[10,52],[3,0]]
print("PASS original cigarette ignition order, delay and status expiry")

missing_fire=event(469815765152973)[6][0]
assert missing_fire[5][0]==[1,[2,"client_log"]]
assert missing_fire[5][1][1][-1][-1]==[[0,650]]
assert '<id>650</id>\n\t<name>I need fire to light it.</name>' in (ROOT/'l_eng_new.xml').read_text()
assert 'kMissingIgnitionMessage[]="I need fire to light it."' in native
assert any(a[:2]==[1021,75] and a[5]==[[3,1]] for a in actions)
assert event(485012554906311)[6][0][5]==[[3,0]]
assert 'art(1021,frame,454,5,40,40' in native and 'art(1021,frame,601,6,40,40' in native
