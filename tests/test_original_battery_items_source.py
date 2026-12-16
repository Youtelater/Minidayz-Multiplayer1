"""Pin the original 9V Battery 22 and powered-device source behavior.

Reads data.deobfuscated.js directly and checks the battery branch, headgear
equip mapping, Eject Battery, Toggle NVG, Radio 75 battery calls, underbarrel
and pistol flashlight selectors, and generator recharge paths.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

d = decode((ROOT / "data.deobfuscated.js").read_bytes())
item_root = d[6][0][1][484][7][9][7][2]

event_map = {}
seen = set()


def walk(node):
    if isinstance(node, list):
        if id(node) in seen:
            return
        seen.add(id(node))
        if (len(node) >= 7 and node[0] == 0 and
                isinstance(node[5], list) and isinstance(node[6], list)):
            event_map[node[4]] = node
        for child in node:
            walk(child)


walk(d)


def own(uid):
    event = event_map[uid]
    return json.dumps([event[5], event[6]], separators=(",", ":"))


def item_branch(item_id):
    needle = f"[7,[0,{item_id}]]"
    for branch in item_root[7]:
        if (isinstance(branch, list) and len(branch) >= 7 and
                branch[0] == 0 and
                needle in json.dumps(branch[5], separators=(",", ":"))):
            return branch
    raise AssertionError(f"item branch {item_id} missing")


# Item 22 branch: only player var7 12/17/27/28/29; var3 > 0 fails; otherwise
# set var20 = 1 and var3 = param1, return -1, run items_update.
battery = item_branch(22)
assert battery[4] == 658944334041181
battery_json = json.dumps(battery, separators=(",", ":"))
for value in (12, 17, 27, 28, 29):
    assert f"[10,7],[8,0],[7,[0,{value}]]" in battery_json, value
assert "[1030,92,null,0,false,false,true" in battery_json
assert "[1030,71,null,0,false,false,false" in battery_json
assert "[10,3],[8,4],[7,[0,0]]" in battery_json
assert "[10,3],[8,3],[7,[0,0]]" in battery_json
assert "[10,20],[7,[0,1]]" in battery_json
assert "[10,3],[7,[20,189,93,false,null,[[0,1]]]]" in battery_json
assert "[[7,[0,-1]]]" in battery_json
assert "items_update" in battery_json
assert "544,119" in battery_json
assert "[0,38]" in battery_json and "[0,39]" in battery_json

# Equip events map player var7 to the exact source objects/types.
equip = {
    639951083289351: (12, 92, "headtorch"),
    9166409710292369: (17, 105, "nv goggles"),
    627890011671391: (27, 1171, "tuji2 helmet"),
    502775514589110: (28, 1172, "tuji3 helmet"),
    806009787195590: (29, 1428, "gorka m2 ys helmet"),
}
for uid, (var7, obj, _name) in equip.items():
    text = own(uid)
    assert f"[181,88,null," in text
    assert f"[[10,7],[7,[0,{var7}]]]" in text, (uid, var7)
    assert f"[{obj},88,null," in text and "[[10,0],[7,[0,1]]]" in text, (uid, obj)
    assert f"[{obj},137,null," in text and '"player_helmets"' in text

# Eject Battery event: var20 == 1, returns item 22 with condition var3, then
# clears var3 and var20.
eject = own(2291753330891572)
assert "[1030,71,null,0,false,false,false" in eject
assert "[10,20],[8,0],[7,[0,1]]" in eject
assert "Check_space_inventory" in eject
assert "[7,[0,22]]" in eject and "[21,1030,false,null,3]" in eject
assert "[10,3],[7,[0,0]]" in eject
assert "[10,20],[7,[0,0]]" in eject

# Toggle NVG: var3 > 0 and var6 > 0; var7 0 -> 1 and 1 -> 0.
toggle_select = own(787031513403540)
assert "[1030,92,null,0,false,false,true" in toggle_select
assert "[21,181,false,null,8]" in toggle_select
assert "[10,3],[8,4],[7,[0,0]]" in toggle_select
assert "[10,6],[8,4],[7,[0,0]]" in own(513004159797882)
toggle_on = own(451945293055055)
assert "[10,7],[8,0],[7,[0,0]]" in toggle_on
assert "[[10,7],[7,[0,1]]]" in toggle_on
assert "[707," in toggle_on and '"nvg"' in toggle_on
toggle_off_parent = own(318998247319314)
assert "[10,7],[8,0],[7,[0,1]]" in toggle_off_parent
toggle_off = own(172197390706351)
assert "[[10,7],[7,[0,0]]]" in toggle_off
assert "[707," in toggle_off
assert "Toggle NVG" in own(6284485061111712)

# Radio 75: battery calls use Check_space_inventory(-1,22,-1) and "zero".
radio = item_branch(75)
assert radio[4] == 313155155494256
radio_json = json.dumps(radio, separators=(",", ":"))
assert radio_json.count('"Check_space_inventory"') == 2
assert "[7,[0,22]],[7,[0,-1]]" in radio_json
assert '"zero"' in radio_json and '"Radio_scan"' in radio_json
assert "[0,83]" in radio_json

# Underbarrel Flashlight 146 sets weapon var20 to 7 or 8; Pistol Flashlight
# 723 sets var20 to 1 on quick pistols.
underbarrel = json.dumps(item_branch(146), separators=(",", ":"))
assert "[10,20],[7,[0,7]]" in underbarrel
assert "[10,20],[7,[0,8]]" in underbarrel
pistol = json.dumps(item_branch(723), separators=(",", ":"))
assert "[10,20],[7,[0,1]]" in pistol

# Player stats shoudian guards.
primary_light = own(327322555400006)
assert "[10,3],[8,0],[7,[0,1]]" in primary_light
assert "[10,20],[8,5],[7,[0,7]]" in primary_light
assert "[10,20],[8,3],[7,[0,8]]" in primary_light
assert '"shoudian"' in primary_light and "[7,[0,1]]" in primary_light
quick_light = own(427029385591355)
assert "[10,3],[8,0],[7,[0,2]]" in quick_light
assert "[21,181,false,null,43]" in quick_light
assert "[10,20],[8,0],[7,[0,1]]" in quick_light
assert '"shoudian"' in quick_light

# Generator deploy initial state -1, toggle expression 404 -> 888 else 404.
deploy = own(845954463825688)
assert "[189,112,null,0,false,false,false" in deploy
assert "[7,[0,214]]" in deploy
assert "[4,1179]" in deploy and '"items_on_ground"' in deploy
assert "[10,5],[7,[0,-1]]" in deploy
toggle_state = own(501840403244857)
assert "[21,1179,false,null,5]" in toggle_state
assert "[0,404]" in toggle_state and "[0,888]" in toggle_state
assert "[1179,88,null," in toggle_state and "[[10,5]" in toggle_state

# Generator battery recharge success branch.
recharge = own(688944617393756)
assert "[181,108,null,0,false,false,false" in recharge
assert "[4,1179]" in recharge
assert "[8,3],[7,[0,20]]" in recharge
assert "[10,5],[8,0],[7,[0,888]]" in recharge
assert "[0,[0,1]],[8,2],[7,[0,100]]" in recharge
assert "[189,69,null," in recharge and '"Check_space_inventory"' in recharge
assert "[7,[0,-1]],[7,[0,22]],[7,[0,100]]" in recharge
assert '"Wpn_cooldown"' in recharge
assert "[0,5]" in recharge and "[0,213]" in recharge

full = own(676883430852419)
assert "[10,5],[8,0],[7,[0,888]]" in full
assert "[0,[0,1]],[8,5],[7,[0,100]]" in full
assert "[[7,[2,\"lol\"]]]" in full
assert "[0,233]" in full

inactive = own(750718106001808)
assert "[10,5],[8,1],[7,[0,888]]" in inactive
assert "[[7,[2,\"lol\"]]]" in inactive
assert "[0,232]" in inactive

# Generator "cd" submenu sets primary weapon var 11 = 100 after 5s lock.
weapon = own(135918728267131)
assert "[181,108,null,0,false,false,false" in weapon
assert "[4,1179]" in weapon
assert "[10,5],[8,0],[7,[0,888]]" in weapon
assert "[1030,92,null,0,false,false,true" in weapon
assert "[21,181,false,null,2]" in weapon
assert '"Wpn_cooldown"' in weapon and "[0,5]" in weapon
assert "[[10,11],[7,[0,100]]]" in weapon
assert "[0,213]" in weapon
assert "Check_space_inventory" not in weapon
assert "[10,20]" not in weapon

print("battery items source: PASS (item 22 headgear target, eject, radio, "
      "weapon lights, generator recharge)")