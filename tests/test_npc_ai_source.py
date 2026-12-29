#!/usr/bin/env python3
"""Verify decoded Step 6 walker AI contract against original Construct data."""
from pathlib import Path
import json
import re

ROOT = Path(__file__).resolve().parents[1]
RAW = (ROOT / "data.deobfuscated.js").read_text(encoding="utf-8-sig")
PROJECT = json.loads(
    re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-", RAW)
)["project"]
EVENTS = PROJECT[6][0][1]


def walk(nodes):
    if not isinstance(nodes, list):
        return
    for event in nodes:
        if (isinstance(event, list) and len(event) >= 7 and
                event and event[0] == 0):
            yield event
            if len(event) > 7 and isinstance(event[7], list):
                yield from walk(event[7])


ALL = list(walk(EVENTS))
BY_UID = {}
for event in ALL:
    BY_UID.setdefault(event[4], []).append(event)


def one(uid):
    hits = BY_UID.get(uid, [])
    assert hits, f"event {uid} missing"
    return hits[0]


def in_subtree(root, uid):
    for event in walk([root]):
        if event[4] == uid:
            return event
    raise AssertionError(f"event {uid} not under {root[4]}")


def text(node):
    return json.dumps(node)


# Global defaults: Zed_fast_dmg starts at 6; Novice only sets Zed_dmg and
# Zed_army_dmg, so Novice values are 6/8/6. Regular/Veteran/Legend set all 3.
assert '"Zed_fast_dmg", 0, 6' in RAW
novice = text(one(5179335140440188))
assert '"Zed_dmg"' in novice and '[0, 6]' in novice
assert '"Zed_army_dmg"' in novice and '[0, 8]' in novice
regular = text(one(931046879689234))
assert '"Zed_dmg"' in regular and '[0, 9]' in regular
assert '"Zed_fast_dmg"' in regular and '[0, 7]' in regular
assert '"Zed_army_dmg"' in regular and '[0, 13]' in regular
veteran = text(one(4240905673640528))
assert '"Zed_dmg"' in veteran and '[0, 10]' in veteran
assert '"Zed_fast_dmg"' in veteran and '[0, 8]' in veteran
assert '"Zed_army_dmg"' in veteran and '[0, 15]' in veteran
legend = text(one(471027401658400))
assert '"Zed_dmg"' in legend and '[0, 10]' in legend
assert '"Zed_fast_dmg"' in legend and '[0, 8]' in legend
assert '"Zed_army_dmg"' in legend and '[0, 15]' in legend

# Spawn_NPC 943134110152762: attack and b_warn speed random(90,100),
# b_warn disabled, z_walker "Walk" timer random(4,9) repeating.
spawn = one(943134110152762)
st = text(spawn)
assert '[256, 173, "attack"' in st
assert '[19, 95, [[0, 90], [0, 100]]]' in st
assert '[256, 173, "b_warn"' in st
assert '[256, 174, "b_warn"' in st and '[[3, 0]]' in st
assert '[256, 106, "z_walker"' in st
assert '[19, 95, [[0, 4], [0, 9]]]' in st
assert '[1, [2, "Walk"]]' in st
# Child 184507596226545: choose(1,2,3,4)==1 gives Turret rotate speed
# random(0,100); otherwise Turret speed 600.
turn = text(one(184507596226545))
assert '[19, 82, [[0, 1], [0, 2], [0, 3], [0, 4]]]' in turn
assert '[256, 390, "Turret"' in turn and '[[3, 1]]' in turn
assert '[256, 391, "Turret"' in turn
assert '[19, 95, [[0, 0], [0, 100]]]' in turn

# Six native walker bodies share the same 16 Puncher animation names;
# dodge_* names exist only in the Puncher events, not on these bodies.
EXPECTED_ANIMS = [
    "idle_down", "idle_up", "idle_right", "idle_left",
    "run_down", "run_up", "run_right", "run_left",
    "attack_down", "attack_left", "attack_up", "attack_right",
    "walk_down", "walk_up", "walk_left", "walk_right",
]
for body in (600, 206, 582, 583, 586, 587):
    names = [anim[0] for anim in PROJECT[3][body][7]]
    assert names == EXPECTED_ANIMS, (body, names)

puncher = one(9161037996119897)
child_uids = {event[4] for event in walk(puncher[7])}
for uid in (1302675860614945, 1346162646397737, 325110574030934,
            780041063241894, 2664002165487092, 300662354922573,
            990719834675169, 253499921273051):
    assert uid in child_uids, uid

attack_group = in_subtree(puncher, 1346162646397737)
assert attack_group[2] is True  # OR: var0==1 or var3==1
at = text(attack_group)
assert '[256, 261, "attack"' in at and '[[8, 4], [0, [0, 51]]]' in at
for name in ("run_down", "run_left", "run_up", "run_right",
             "walk_down", "walk_left", "walk_up", "walk_right"):
    assert f'[2, "{name}"]' in at, name
idle_group = text(in_subtree(puncher, 325110574030934))
assert '[[10, 0], [8, 0], [7, [0, 0]]]' in idle_group
assert '[[10, 3], [8, 0], [7, [0, 0]]]' in idle_group
assert '[[10, 4], [8, 0], [7, [0, 0]]]' in idle_group
for name in ("idle_down", "idle_left", "idle_up", "idle_right",
             "walk_down", "walk_left", "walk_up", "walk_right"):
    assert f'[2, "{name}"]' in idle_group, name
attack_anim = text(in_subtree(puncher, 1302675860614945))
for name in ("attack_down", "attack_left", "attack_up", "attack_right"):
    assert f'[2, "{name}"]' in attack_anim, name
dodge_anim = text(in_subtree(puncher, 780041063241894))
for name in ("dodge_down", "dodge_left", "dodge_up", "dodge_right"):
    assert f'[2, "{name}"]' in dodge_anim, name

# z_walker "Walk" 2664002165487092: var4==0, var3==0, var0==0,
# choose(1,2)==1, layout "Map", var8 false; speed 20, angle random(0,360),
# var5=1, Wait 3, var5=0, b_warn speed random(80,90), b_warn disabled.
walk_ev = in_subtree(puncher, 2664002165487092)
wt = text(walk_ev)
assert '[256, 107, "z_walker"' in wt and '[1, [2, "Walk"]]' in wt
for flag in (4, 3, 0):
    assert f'[10, {flag}], [8, 0], [7, [0, 0]]' in wt, flag
assert '[[0, 1], [0, 2]]' in wt
assert '[2, "Map"]' in wt
assert any(c[:2] == [256, 91] and c[5] is True and c[9] == [[10, 8]]
           for c in walk_ev[5] if isinstance(c, list))
assert '[256, 173, "b_warn"' in wt and '[[0, [0, 20]]]' in wt
assert '[256, 109' in wt and '[[0, 360]]' in wt
assert '[-1, 54' in wt and '[[0, [0, 3]]]' in wt
assert '[19, 95, [[0, 80], [0, 90]]]' in wt
assert '[256, 88, null' in wt and '[[10, 5], [7, [0, 1]]]' in wt
assert '[256, 174, "b_warn"' in wt and '[[3, 0]]' in wt

# Every 1 second 5074256885950383: state group with 1 s interval.
state = one(5074256885950383)
assert state[5][0][:2] == [-1, 77] and state[5][0][9] == [[0, [0, 1]]]
state_text = text(state)
for uid in (3500546098532473, 7274543272265518, 1942584885856175,
            8003891885281507):
    assert str(uid) in state_text, uid
# Day_mode==1 OR (target overlaps 1050 OR distance<=175) chase actions.
night = one(3500546098532473)
assert night[2] is True
nt = text(night)
assert '[4, 1050]' in nt
assert '[1, [2, "Zed_controller"]]' not in nt
assert '[8, 3], [7, [0, 175]]' in nt
assert '[256, 174, "attack"' in nt and '[[3, 1]]' in nt
assert '[256, 325, "Turret"' in nt and '[[3, 1]]' in nt
assert '[256, 174, "b_warn"' in nt and '[[3, 0]]' in nt
assert '[256, 88' in nt and '[[10, 5], [7, [0, 0]]]' in nt
# Inverse state branch clears var0/var4 and disables attack/Turret.
inverse = text(one(6637074811698892)) if 6637074811698892 in BY_UID else state_text
assert '[256, 325, "Turret"' in inverse and '[10, 4], [7, [0, 0]]]' in inverse

# Attack trigger 667647323944931: ShortLook finds 1036, var4==0; attack
# disabled, Turret enabled, b_warn disabled, position set to target, var4=1.
attack_trigger = one(667647323944931)
att = text(attack_trigger)
assert '[1062, 178' in att
assert '[256, 266, "ShortLook"' in att
assert '[[10, 4], [8, 0], [7, [0, 0]]]' in att
assert '[256, 174, "attack"' in att and '[[3, 0]]' in att
assert '[256, 325, "Turret"' in att and '[[3, 1]]' in att
assert '[256, 174, "b_warn"' in att
assert '[256, 105' in att and '[20, 1036, 65' in att and '[20, 1036, 66' in att
assert '[256, 88' in att and '[[10, 4], [7, [0, 1]]]' in att
assert '[1062, 106, "Punch"' in att and '[1, [2, "punch"]]' in att
hit_child = text(in_subtree(attack_trigger, 202572072349556))
assert '[1062, 108' in hit_child and '[4, 181]' in hit_child
assert '[193, 266, "interactor"' in hit_child
assert '[19, 82, [[0, 1], [0, 2]]]' in hit_child
assert '[[10, 2], [8, 0], [7, [0, 1]]]' in hit_child
assert '"zed_normal"' in hit_child and '"Zed_dmg"' in hit_child
assert '"zed_army"' in hit_child and '"Zed_army_dmg"' in hit_child
assert '"zed_fast"' in hit_child and '"Zed_fast_dmg"' in hit_child

# noice 9136457099326052, object 256 controller branch 3523765794160616:
# var9==0 && var0==0 -> warn_zed mode 0; var9==1 -> overlap 507 crosshair,
# Param3==1, distance in [50,400], var8 false -> Zed_dodge; else var0==0
# -> warn_zed mode 0.
noice = one(9136457099326052)
nt2 = text(noice)
assert '"noice"' in nt2 and '"warn_zed"' in nt2 and '"Zed_dodge"' in nt2
walker_branch = one(3523765794160616)
wb = text(walker_branch)
assert '[4, 256]' in wb
assert '[[10, 9], [8, 0], [7, [0, 0]]]' in wb
assert '[[10, 0], [8, 0], [7, [0, 0]]]' in wb
assert '[256, 108' in wb and '[[4, 507]]' in wb
assert '[[0, [0, 3]], [8, 0], [7, [0, 1]]]' in wb
assert '[0, [0, 50]], [0, [0, 400]]' in wb
assert '[10, 8]' in wb
assert '[[3, 0], [1, [2, "Zed_dodge"]]]' not in wb
assert 'Zed_dodge' in wb

# warn_zed 87027259076358: mode 0 teleports to x/y +- random(-50,50),
# b_warn speed random(80,90), Wait 2 s, then b_warn disabled.
warn = one(87027259076358)
warn_text = text(warn)
assert '[[0, -50], [0, 50]]' in warn_text
assert '[19, 95, [[0, 80], [0, 90]]]' in warn_text
assert '[[0, [0, 2]]]' in warn_text
assert '[[0, [0, 1]]]' in warn_text

# Zed_dodge 300662354922573 event 450741097959761: var8=1, position=x,y,
# angle += choose(80,-80), attack off, b_warn on 300/-600, Turret off,
# timer dodge_end 0.5 non-repeat.
dodge = text(one(450741097959761))
assert '[[10, 8], [3, 1]]' in dodge
assert '[[0, [19, 82, [[0, 80], [0, -80]]]]]' in dodge or \
    '[19, 82, [[0, 80], [0, -80]]]' in dodge
assert '[256, 174, "attack"' in dodge and '[[3, 0]]' in dodge
assert '[256, 174, "b_warn"' in dodge and '[[3, 1]]' in dodge
assert '[256, 173, "b_warn"' in dodge and '[[0, [0, 300]]]' in dodge
assert '[256, 280, "b_warn"' in dodge and '[[0, [0, -600]]]' in dodge
assert '[256, 325, "Turret"' in dodge and '[[3, 0]]' in dodge
assert '[0, [1, 0.5]]' in dodge and '[3, 0]' in dodge
assert '[1, [2, "dodge_end"]]' in dodge
end_ev = one(990719834675169)
et = text(end_ev)
assert '[256, 173, "b_warn"' in et and '[[0, [0, 0]]]' in et
assert '[256, 280, "b_warn"' in et and '[[0, [0, 0]]]' in et
assert '[256, 174, "b_warn"' in et and '[[3, 0]]' in et
assert '[256, 174, "attack"' in et and '[[3, 1]]' in et
assert '[256, 161' in et and '[[10, 8], [3, 0]]' in et
assert '[256, 325, "Turret"' in et and '[[3, 1]]' in et
assert '[1036, 78' in text(one(253499921273051))

# Death event 5981886151615424.
death = one(5981886151615424)
dead_text = text(death)
assert '[256, 325, "Turret"' in dead_text or '"Turret"' in dead_text

# Native source and main wiring contract.
header = (ROOT / "include/minidayz/npc_system.hpp").read_text()
source = (ROOT / "source/npc_system.cpp").read_text()
main = (ROOT / "source/main.cpp").read_text()
for needle in ("update_original_ai", "noise(", "set_dodge_enabled",
               "NpcAiContext", "on_player_hit"):
    assert needle in header, needle
for needle in ("335.0f", "70.0f", "600.0f", "51.0f", "175.0f",
               "50.0f", "400.0f", "300.0f", "-600.0f", "0.5f",
               "std::min(value, 0.25f)", "kWanderSpeed",
               "const bool overlaps = overlaps_target(actor, player_x, player_y);",
               "!actor.attacking && overlaps &&"):
    assert needle in source, needle
for needle in ("minidayz::NpcAiContext", "update_original_ai",
               "source_apply_player_hit(false,damage)",
               "zed_damage=6.0f", "zed_army_damage=8.0f",
               "zed_fast_damage=6.0f", "zed_damage=10.0f",
               "player_in_light=false", "day_night_.day_mode()"):
    assert needle in main, needle
assert re.search(r"(?<!passage_)npcs_\.update\(", main) is None
# Passage encounters also use update_original_ai through the shared helper.
assert "passage_npcs_.update(" not in main
assert "passage_npcs_.update_original_ai(" in main
assert "make_npc_ai_context(true)" in main
assert "make_npc_ai_context(false)" in main
assert "passage_hit_cooldown_" not in main
assert "scene->bridge_crossing_.leave();" in main
print("test_npc_ai_source: PASS")
