#!/usr/bin/env python3
"""Verify Weapon Case 755 and Pistol Holster 756 source facts."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

project = decode((ROOT / "data.deobfuscated.js").read_bytes())

# Collect all events by UID, including repeated branch UIDs.
locations = {}


def walk(event, ancestors=()):
    if not isinstance(event, list):
        return
    if len(event) > 4 and isinstance(event[4], int):
        locations.setdefault(event[4], []).append((event, ancestors))
    children = event[7] if len(event) > 7 and isinstance(event[7], list) else []
    for child in children:
        walk(child, ancestors + (event[4],))


for sheet in project[6]:
    for event in sheet[1]:
        walk(event)


def events_for(uid):
    return [item[0] for item in locations.get(uid, [])]


def event_json(event):
    return json.dumps(event, separators=(",", ":"))


def has_condition(event, object_id, condition_id):
    return any(
        isinstance(c, list) and len(c) >= 2 and
        c[0] == object_id and c[1] == condition_id
        for c in (event[5] if len(event) > 5 and isinstance(event[5], list) else [])
    )


def actions(event):
    return event[6] if len(event) > 6 and isinstance(event[6], list) else []


def descendants(event, uid):
    out = []
    for child in event[7] if len(event) > 7 and isinstance(event[7], list) else []:
        if not isinstance(child, list):
            continue
        if len(child) > 4 and child[4] == uid:
            out.append(child)
        out.extend(descendants(child, uid))
    return out


# Root item_activate 8381242860269222 and item_activate2 3890676334551161.
item_activate = events_for(8381242860269222)[0]
item_activate2 = events_for(3890676334551161)[0]

store_branch = descendants(item_activate, 853205780864862)
assert len(store_branch) == 1
store_event = store_branch[0]
store_text = event_json(store_event)
assert "[0,[0,0]],[8,0],[7,[0,755]]" in store_text
assert "811558802683107" in store_text
store_guard = descendants(store_event, 811558802683107)[0]
guard_text = event_json(store_guard)
for excluded in (0, 13, 14, 52):
    assert f"[[10,1],[8,1],[7,[0,{excluded}]]]" in guard_text
assert "[[0,[21,181,false,null,2]]]" in guard_text
assert "[[10,2],[7,[0,-1]]]" in store_text
assert "[[10,1],[7,[0,0]]]" in store_text
# Return packing multipliers and field order.
assert "[4,[21,1030,false,null,21],[6,[21,1030,false,null,20],[0,10]]]" in store_text
assert "[6,[21,1030,false,null,19],[0,1000]]" in store_text
assert "[6,[21,1030,false,null,18],[0,10000]]" in store_text
assert "[6,[21,1030,false,null,17],[0,100000]]" in store_text
assert "[6,[21,1030,false,null,3],[0,1000000]]" in store_text
assert "[6,[19,237,[[21,1030,false,null,6]]],[0,1000000000]]" in store_text
assert "[6,[21,1030,false,null,16],[0,1000000000000]]" in store_text
for obj in (768, 769, 774, 949):
    assert f"[{obj},72,null," in store_text
assert "[1030,53,null," in store_text
assert "Wpn_cooldown" in store_text and "[7,[0,2]]" in store_text
assert "Switch_to_melee" in store_text
store_fail = descendants(store_event, 645478208203052)[0]
fail_text = event_json(store_fail)
assert "lol" in fail_text
assert "186" in fail_text
assert "[0,0]" in fail_text

# Retrieve branch under item_activate2.
retrieve = descendants(item_activate2, 561322014160491)
assert len(retrieve) == 1
retrieve_event = retrieve[0]
retrieve_text = event_json(retrieve_event)
assert "[[0,[0,0]],[8,0],[7,[0,755]]]" in retrieve_text
# Unpack globals box_a..box_h from param(1) with exact divisors.
assert '"box_a"' in retrieve_text and '"box_h"' in retrieve_text
for divisor in ("1000000000000", "1000000000", "1000000",
                "100000", "10000", "1000", "10"):
    assert f"[0,{divisor}]" in retrieve_text
assert "Spawn_drop" in retrieve_text
assert "[0,[1,0.05]]" in retrieve_text
assert "box_weapon" in retrieve_text
assert "pick_rifle" in retrieve_text
assert '[[7,[2,"zero"]]]' in retrieve_text
# box_weapon restore field mapping.
box_weapon = events_for(111168925991337)[0]
box_text = event_json(box_weapon)
assert "[[0,[21,181,false,null,2]]]" not in box_text
assert "[[10,16],[8,0],[7,[23,\"box_a\"]]]" in box_text
assert "[[10,6],[7,[23,\"box_b\"]]]" in box_text
assert "[[10,3],[7,[23,\"box_c\"]]]" in box_text
for var, box in ((17, "box_d"), (18, "box_e"), (19, "box_f"),
                 (20, "box_g"), (21, "box_h")):
    assert f"[[10,{var}],[7,[23,\"{box}\"]]]" in box_text
assert "checkpile" in box_text

# item_activate caller behavior for positive, <=0 and "zero" returns.
caller = events_for(1985734093454272)[0]
zero_branch = descendants(caller, 707695045203909)
assert len(zero_branch) == 1
zero_text = event_json(zero_branch[0])
assert '[[7,[20,189,186,false,null]],[8,0],[7,[2,"zero"]]]' in zero_text
assert "[389,154" in zero_text and "[388,154" not in zero_text
positive_branch = descendants(caller, 1574945866912933)[0]
assert "[389,154" in event_json(positive_branch)
removal_branch = descendants(caller, 7317637119862537)[0]
removal_text = event_json(removal_branch)
assert "[388,154" in removal_text and "[389,154" in removal_text

# Weapon Case drop and spawn object paths.
drop = events_for(424917427845568)[0]
drop_text = event_json(drop)
assert "[[0,[0,0]],[8,0],[7,[0,755]]]" in drop_text
assert "[4,1160],[5,[2,\"items_on_ground\"]]" in drop_text
assert "[1160,88" in drop_text and "[[10,1]" in drop_text
assert "[0,15]" in drop_text
spawn_drop = events_for(883614687042429)
assert spawn_drop
assert "[4,1160],[5,[2,\"items_on_ground\"]]" in event_json(spawn_drop[0])

# Pistol Holster item_activate branch 792794779399908.
holster = [event for event in events_for(792794779399908)]
assert len(holster) == 1
holster_text = event_json(holster[0])
assert "xx_tuoqiangtao" in holster_text
assert "[0,[1,0.02]]" in holster_text
assert '[11,"perk_qiangtao"],[7,[0,1]]' in holster_text
assert "[189,272" not in holster_text

# Item 756 ground objects.
assert "[[0,[0,0]],[8,0],[7,[0,756]]]" in event_json(
    events_for(208901489850124)[0])
assert "[4,1180],[5,[2,\"items_on_ground\"]]" in event_json(
    events_for(208901489850124)[0])
assert "[0,15]" in event_json(events_for(208901489850124)[0])
assert "[[0,[0,0]],[8,0],[7,[0,756]]]" in event_json(
    events_for(872871119179373)[0])

# xx_tuoqiangtao function definition and actions.
xx_def = events_for(726190491621724)[0]
xx_text = event_json(xx_def)
assert '[[1,[2,"xx_tuoqiangtao"]]]' in event_json(xx_def[5])
assert "550440005212482" in xx_text
assert "[[10,44],[8,0],[7,[0,0]]]" in xx_text
assert "[[0,[1,0.1]]]" in xx_text
assert "Switch_to_melee" in xx_text
assert "822255165081668" in xx_text
assert '[[11,"perk_qiangtao"],[8,0],[7,[0,1]]]' in xx_text
assert '[11,"perk_qiangtao"],[7,[0,0]]' in xx_text
assert 'Check_space_inventory' in xx_text
assert '[7,[0,756]],[7,[0,0]]' in xx_text
for index in range(7):
    assert f'"perk_pistol{index}"' in xx_text
    assert f'[[11,"perk_pistol{index}"],[7,[0,0]]]' in xx_text
assert "Spawn_drop" in xx_text
assert "qiehuangsq" in xx_text
assert "[0,[1,0.01]]" in xx_text

# xiexiasq event 497146 stores quick pistol fields and destroys display/object.
store_quick = events_for(497146514004378)[0]
store_quick_text = event_json(store_quick)
assert "[[0,[21,181,false,null,43]]]" in store_quick_text
assert "[[10,43],[7,[0,-1]]]" in store_quick_text
assert "[[10,44],[7,[0,0]]]" in store_quick_text
for obj in (1231, 1232, 1233, 1030):
    assert f"[{obj},53,null," in store_quick_text
assert "[0,[1,0.02]]" in store_quick_text
assert "Items_update" in store_quick_text
for index, var in enumerate((16, 6, 3, 18, 19, 20, 21)):
    assert f'[[11,"perk_pistol{index}"],[7,[21,1030,false,null,{var}]]]' in store_quick_text

# qiehuangsq draw event 256903 and weapon name map.
qiehuangsq_def = events_for(489542117351180)[0]
assert '[[1,[2,"qiehuangsq"]]]' in event_json(qiehuangsq_def[5])
restore_candidates = [
    event for event in events_for(256903847699856)
    if '"perk_pistol1"' in event_json(event)]
assert len(restore_candidates) == 1
restore = restore_candidates[0]
restore_text = event_json(restore)
assert "pick_pistol" in restore_text
assert "[1030,62,null," in restore_text
assert "[181,88,null," in restore_text and '[[10,43],' in restore_text
assert "[[10,0],[7,[0,1]]]" in restore_text
assert "player_weapons" in restore_text
for index, var in enumerate((6, 3, 18, 19, 20, 21), start=1):
    assert f'[[10,{var}],[7,[23,"perk_pistol{index}"]]]' in restore_text
assert "Items_update" in restore_text
assert "animation_redraw" in restore_text
assert "set_wpn_dispersion_p" in restore_text
restore_drop = events_for(700739445251418)
# Same UID occurs under qiehuangjz, qiehuangsq, etc. Find the pistol variant.
pistol_drop = [event for event in restore_drop
               if '"perk_pistol1"' in event_json(event)]
assert len(pistol_drop) == 1
pistol_drop_text = event_json(pistol_drop[0])
assert '[[11,"perk_qiangtao"],[8,0],[7,[0,0]]]' in pistol_drop_text
assert '[[10,16],[8,0],[7,[23,"perk_pistol0"]]]' in pistol_drop_text
for index, var in enumerate((6, 3, 18, 19, 20, 21), start=1):
    assert f'[[10,{var}],[7,[23,"perk_pistol{index}"]]]' in pistol_drop_text
assert "Items_update" in pistol_drop_text and "checkpile" in pistol_drop_text

# Exact qiehuangsq weapon-name rows for player var44.
name_rows = {
    "fnx pistol": 1, "colt pistol": 2, "magnum": 3, "glock": 4,
    "amphibia": 5, "sawed_izh": 6, "sawed_mosin": 7,
    "rare colt pistol": 8, "mac10": 9, "sawed_repeater": 10,
    "pm_pistol": 11, "pb_pistol": 12, "deagle_pistol": 13,
    "m79": 14, "sawed_blaze": 15, "Thompson": 16, "uzi": 17,
    "3g_pistol": 18,
}
children = []
for event in locations.get(507934624484370, []):
    for child in event[0][7] if len(event[0]) > 7 else []:
        if isinstance(child, list):
            children.append(child)
found_rows = {}
for event in locations.get(507934624484370, []) + locations.get(700739445251418, []):
    for child in event[0][7] if len(event[0]) > 7 else []:
        if not isinstance(child, list) or len(child) < 7:
            continue
        text = event_json(child)
        match = re.search(r'\[10,10\],\[8,0\],\[7,\[2,"([^"]+)"\]\]', text)
        value = re.search(r'\[10,44\],\[7,\[0,(\d+)\]\]', text)
        if match and value:
            found_rows[match.group(1)] = int(value.group(1))
assert all(found_rows.get(name) == value for name, value in name_rows.items()), found_rows

# Header contract checks.
header = (ROOT / "include" / "minidayz" / "source_weapon_case_items.hpp").read_text()
for token in (
    "kSourceWeaponCaseItemId = 755",
    "kSourcePistolHolsterItemId = 756",
    "kSourceWeaponCaseGroundObject = 1160",
    "kSourcePistolHolsterGroundObject = 1180",
    "kSourceWeaponCaseStoreBranchUid = 853205780864862ULL",
    "kSourceWeaponCaseRetrieveBranchUid = 561322014160491ULL",
    "kSourceWeaponCaseDropSlotUid = 424917427845568ULL",
    "kSourcePistolHolsterActivateBranchUid = 792794779399908ULL",
    "kSourcePistolHolsterUnequipFunctionUid = 726190491621724ULL",
    "kSourcePistolHolsterStoreFunctionUid = 714338869457695ULL",
    "kSourcePistolHolsterRestoreFunctionUid = 489542117351180ULL",
    "kSourcePistolHolsterStoreEventUid = 497146514004378ULL",
    "kSourcePistolHolsterRestoreEventUid = 256903847699856ULL",
    "kSourcePistolHolsterRestoreDropEventUid = 700739445251418ULL",
    "kSourceWeaponCaseFailLogCode = 186",
    "kSourceWeaponCaseExcludedPrimaryTypes",
    "source_weapon_case_pack",
    "source_weapon_case_unpack",
    "source_weapon_case_store",
    "source_weapon_case_retrieve",
    "source_xx_tuoqiangtao",
    "source_holster_activate",
    "source_holster_store_quick_pistol",
    "source_holster_draw_stored_pistol",
    "source_pistol_class_for_name",
):
    assert token in header, token
for name, value in name_rows.items():
    assert f'{{"{name}", {value}}}' in header, (name, value)

print("weapon case 755 / pistol holster 756 source: PASS")
