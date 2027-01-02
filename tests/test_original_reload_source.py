#!/usr/bin/env python3
"""Exact Mag_reload caller/animation audit against supplied Construct source."""
from pathlib import Path
import sys,re
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools/stage1"))
from audit_original_world_exhaustive import decode
p=decode((ROOT/"data.deobfuscated.js").read_bytes())
def walk(nodes,parents=()):
    for e in nodes if isinstance(nodes,list) else []:
        if not isinstance(e,list) or len(e)<7:continue
        if e[0]==0:
            yield e,parents
            if len(e)>7 and isinstance(e[7],list):yield from walk(e[7],parents+(e,))
        elif len(e)>7 and isinstance(e[7],list):yield from walk(e[7],parents)
records=list(walk(dict(p[6])["Game_events"]))
ids={}
for lay in p[5]:
    for l in lay[6]:
        for i in l[14] if len(l)>14 and isinstance(l[14],list) else []:
            if len(i)>3 and isinstance(i[3],list) and len(i[3])>16 and isinstance(i[3][16],list) and i[3][16] and isinstance(i[3][16][0],int):
                ids.setdefault(i[1],set()).add(i[3][16][0])
def literal(expr):
    if isinstance(expr,list) and len(expr)==2 and expr[0] in (0,1):return float(expr[1])
    return None
rows={}
for e,parents in records:
    for a in e[6]:
        if a[:2]!=[189,69] or "Mag_reload" not in str(a):continue
        c=next((c for c in e[5] if c[1]==71 and c[9][:2]==[[10,3],[8,1]]),None)
        if not c or len(ids.get(c[0],[]))!=1:continue
        ammo=next((c[9][2][1][1] for parent in reversed(parents) for c in parent[5]
                   if c[:2]==[189,112] and c[9][0]==[0,[0,0]] and c[9][2][1][0]==0),None)
        if not ammo:continue
        weapon=next(iter(ids[c[0]]))
        cap=c[9][2][1][1]
        args=a[5][1][1:]
        expr=args[0][1]
        family=args[1][1][1]
        fast=0.0;fast_var=0
        base=literal(expr)
        if expr and expr[0]==18:
            cond=expr[1]
            assert cond[0]==12 and cond[1][0]==21 and cond[1][4]==19 and cond[2][0]==0,(e[4],expr)
            fast_var=int(cond[2][1])
            fast=literal(expr[2]);base=literal(expr[3])
        assert base is not None,e[4]
        row=(weapon,ammo,cap,family,base,fast,fast_var)
        assert (weapon,ammo) not in rows or rows[weapon,ammo]==row
        rows[weapon,ammo]=row
assert len(rows)==67,len(rows)
header=(ROOT/"include/minidayz/source_reload.hpp").read_text()
found={(int(w),int(a),int(c),int(f),float(s),float(fs),int(v)) for w,a,c,f,s,fs,v in
       re.findall(r"\{(\d+),(\d+),(\d+),(\d+),([\d.]+)f,([\d.]+)f,(\d+)\}",header)}
# Batch 16 added two Unity 3.0.2 40mm Pox Grenade 794 rows.
unity_pox_rows={(230,794,6,10,2.5,0.0,0),(234,794,1,8,3.0,0.0,0)}
assert found==(set(rows.values())|unity_pox_rows) and len(found)==69
root=next(e for e,parents in records if e[4]==5384543709695899)
assert "Mag_reload" in str(root[5])
for filename in re.findall(r'"([a-z0-9_]+)"',header.split("kSourceReloadWavs",1)[1].split("};",1)[0]):
    assert filename.lower() in str(root[7]).lower(),filename
    assert (ROOT/"romfs/wav"/(filename+".wav")).is_file(),filename
assert len(p[3][641][7][0][7])==19
assert p[3][640][7][0][7][0][0].endswith("reloading_icon-sheet0.png")
assert p[3][641][7][0][7][0][0].endswith("reloading_spinner-sheet0.png")
print("PASS: original Mag_reload callers, attachment reload speed, audio assets and 19-frame spinner")
