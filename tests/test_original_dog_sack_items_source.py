#!/usr/bin/env python3
"""Pin original Spiked Collar 716, Saddlebag 717 and Burlap Sack items 40/778/779."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

HEADER = ROOT / "include/minidayz/source_dog_sack_items.hpp"


def compact(value):
    return json.dumps(value, separators=(",", ":"))


def all_events(data):
    rows = []

    def walk(node, path=()):
        if not isinstance(node, list) or len(node) < 7 or node[0] != 0:
            return
        rows.append((node[4], path, node))
        if len(node) > 7 and isinstance(node[7], list):
            for child in node[7]:
                walk(child, path + (node[4],))

    for _, entries in data[6]:
        for entry in entries:
            walk(entry)
    return rows


def count_uid(branch, uid):
    count = 0

    def walk(node):
        nonlocal count
        if not isinstance(node, list):
            return
        if len(node) >= 7 and node[0] == 0 and node[4] == uid:
            count += 1
        for child in node:
            if isinstance(child, list):
                walk(child)

    walk(branch)
    return count


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    header = HEADER.read_text()
    rows = all_events(data)
    by_uid = {}
    for uid, path, node in rows:
        by_uid.setdefault(uid, []).append((path, node))

    item_root = data[6][0][1][484][7][9][7][2]

    def item_branch(item_id, uid):
        found = [c for c in item_root[7]
                 if isinstance(c, list) and len(c) >= 7 and
                 c[4] == uid and f'[7,[0,{item_id}]]' in compact(c[5])]
        assert len(found) == 1, f"item {item_id} branch {uid} missing"
        return found[0]

    # Collar 716 and Saddlebag 717 guards and successful installs.
    for item_id, uid, flag, visual, already_uid, missing_uid, ok_uid in (
            (716, 508872989381940, "dog_zb1", 1074,
             388278763578068, 882734094105202, 475247235608094),
            (717, 907332182397162, "dog_zb2", 1075,
             597503439389650, 882734094105202, 325280958614403)):
        branch = item_branch(item_id, uid)
        children = {c[4]: c for c in branch[7]
                    if isinstance(c, list) and len(c) >= 7}
        assert already_uid in children and missing_uid in children and ok_uid in children
        txt = compact(children[already_uid])
        assert f'[[11,"{flag}"],[8,0],[7,[0,1]]]' in txt
        assert '[[7,[2,"lol"]]]' in txt
        assert '[20,544,119,false,null,[[0,165]]]' in txt
        missing_txt = compact(children[missing_uid])
        assert '[[11,"perk_dog"],[8,0],[7,[0,0]]]' in missing_txt
        assert '[20,544,119,false,null,[[0,158]]]' in missing_txt
        st = compact(children[ok_uid])
        assert f'[[11,"{flag}"],[8,0],[7,[0,0]]]' in st
        assert '[893,73,null,' in st
        assert f'[[4,{visual}],[5,[2,"Zeds"]],[7,[0,0]]]' in st
        if visual == 1074:
            assert '[1074,160,null,' in st and '[1074,57,"Pin"' in st
        else:
            assert '[1075,160,null,' in st and '[1075,57,"Pin"' in st
        assert '[20,893,291,true,null]' in st
        assert '[4,895],[3,1]' in st
        assert "[189,272" not in compact(branch[6])

    # Empty sack 40 chicken branch and pig item_activate2 branch.
    chicken = item_branch(40, 137464373450207)
    pig_owner = [n for uid, _, n in rows if uid == 3890676334551161]
    assert pig_owner and "item_activate2" in compact(pig_owner[0][5])
    pig = [c for c in pig_owner[0][7]
           if isinstance(c, list) and len(c) >= 7 and
           c[4] == 679128882362671]
    assert len(pig) == 1
    pig = pig[0]
    assert "[7,[0,40]]" in compact(pig[5])

    for branch, species_token, capture_id, nearest_uid, capture_uid in (
            (chicken, '[8,1],[7,[2,"pig_"]]', 778,
             193240087330354, 318501039939677),
            (pig, '[8,0],[7,[2,"pig_"]]', 779,
             236153215317886, 858688639039207)):
        txt = compact(branch)
        assert species_token in txt
        assert '[[10,7]' in txt
        assert '[1221,78,null,0,false,false,true,' in txt
        assert '[20,181,65,false,null]' in txt and '[20,181,66,false,null]' in txt
        assert '[8,3],[7,[0,100]]' in txt
        nearest = [c for c in branch[7]
                   if isinstance(c, list) and len(c) >= 7 and c[4] == nearest_uid]
        assert len(nearest) == 1
        nt = compact(nearest[0])
        assert '[216,92,null,' in nt and '[21,1221,false,null,3]' in nt
        assert '[216,87,null,' in nt
        capture = [c for c in branch[7]
                   if isinstance(c, list) and len(c) >= 7 and c[4] == capture_uid]
        assert len(capture) == 1
        ct = compact(capture[0])
        assert '[608,71,null' in ct and '[20,1222,151,false,null]' in ct
        for destroyed in (1221, 1222, 608, 609):
            assert f'[{destroyed},53,null,' in ct
        assert '[181,88,null,' in ct and '[[10,21],[7,[0,1]]]' in ct
        assert '[2,"Wpn_cooldown"]' in ct
        assert '[[0,[0,1]]]' in ct
        assert '[[10,21],[7,[0,0]]]' in ct
        assert f'[7,[0,{capture_id}]]' in ct
        assert '"Check_space_inventory"' in ct
        assert count_uid(branch, capture_uid) == 1
        fail = [c for c in branch[7]
                if isinstance(c, list) and len(c) >= 7 and c[4] == 576452258862957]
        assert len(fail) == 1
        assert '[7,[2,"lol"]]' in compact(fail[0])
        assert '[20,544,119,false,null,[[0,249]]]' in compact(fail[0])
        assert '[189,272' not in compact(capture[0][6])

    # Release 778 chicken and 779 pig.
    for item_id, uid, capture_id, prefix in (
            (778, 517505656754438, 40, None),
            (779, 226802731055607, 40, "pig_")):
        branch = item_branch(item_id, uid)
        a = compact(branch[6])
        assert '[[4,1221],[5,[2,"zed_resp"]],[7,[0,0]]]' in a
        assert '[1222,57,"Pin"' in a and '[4,1221],[3,1]' in a
        assert '[[10,1],[7,[20,1222,151,false,null]]]' in a
        assert '[[10,5],[7,[20,1221,151,false,null]]]' in a
        assert '[[10,4],[7,[0,0]]]' in a
        assert '[1221,130,"Bullet"' in a and '[1221,139,"LineOfSight"' in a
        assert '[1222,137,null,' in a and '[5,[2,"Zeds"]]' in a
        assert '[[4,608],[5,[2,"Rain"]],[7,[0,0]]]' in a
        assert '[608,57,"Pin"' in a and '[4,1222],[3,1]' in a
        assert '[609,57,"Pin"' in a and '[4,608],[3,1]' in a
        assert '[[10,0],[7,[20,1222,151,false,null]]]' in a
        assert f'[7,[0,{capture_id}]]' in a and '"Check_space_inventory"' in a
        assert "[189,272" not in a
        if prefix:
            assert '[[10,2],[7,[0,20]]]' in a
            assert '[[10,7],[7,[0,20]]]' in a
            assert '[[10,7],[7,[2,"pig_"]]]' in a
            assert '[1221,173,"Bullet"' in a and '[[0,[0,30]]]' in a
        else:
            assert '[[10,2],[7,[0,5]]]' in a
            assert '[1221,173,"Bullet"' in a and '[[0,[0,40]]]' in a

    # Dog collection and menu state.
    dog_events = {}
    for uid in (117971375851853, 683555076047762, 300178509805777,
                958795824925771, 928486056231519, 536631359865988,
                391511529948164):
        assert uid in by_uid
        dog_events[uid] = compact(by_uid[uid][0][1])
    assert "dog_item" in dog_events[117971375851853]
    assert "dog_item1" in dog_events[117971375851853]
    assert "dog_item10" in dog_events[117971375851853]
    assert "[1033,88,null," in dog_events[117971375851853]
    assert "[[10,3],[7,[0,901]]]" in dog_events[117971375851853]
    assert "[1033,163,null," in dog_events[117971375851853]
    assert "[[10,3],[8,0],[7,[0,901]]]" in dog_events[683555076047762]
    assert '[[11,"dog_item"],[7,[0,1]]]' in dog_events[683555076047762]
    assert "dog_zb2" in dog_events[300178509805777]
    assert "[8,3],[7,[0,200]]" in dog_events[300178509805777]
    assert "[1033,163,null," in dog_events[300178509805777]
    assert "dog_item10" in dog_events[958795824925771]
    assert "[181,73,null," in dog_events[958795824925771]
    assert '[[10,1],[7,[23,"dog_item1"]]]' in dog_events[958795824925771]
    assert '[[10,2],[7,[23,"dog_item10"]]]' in dog_events[958795824925771]
    assert "[[10,3],[7,[0,901]]]" in dog_events[958795824925771]
    assert "dog_item" in dog_events[928486056231519]
    assert '[[11,"dog_item1"],[7,[0,0]]]' in dog_events[928486056231519]
    assert '[[11,"dog_item10"],[7,[0,0]]]' in dog_events[928486056231519]
    recall = dog_events[536631359865988]
    assert '[[10,0],[8,0],[7,[2,"s_dog"]]]' in recall
    assert "[1033,163,null," in recall and "[[0,[0,100]]]" in recall
    for obj in (895, 1074, 1075):
        assert f"[{obj},53,null," in recall
    assert "[7,[0,709]]" in recall
    assert "[0,716]" in recall and "[0,717]" in recall
    for flag in ("perk_dog", "dog_zb1", "dog_zb2", "dog_zb3"):
        assert f'[[11,"{flag}"],[7,[0,0]]]' in recall
    assert "dog_item" not in recall
    saddle_unequip = dog_events[391511529948164]
    assert "[1075,53,null," in saddle_unequip
    assert "[7,[0,717]]" in saddle_unequip
    assert '[[11,"dog_zb2"],[7,[0,0]]]' in saddle_unequip
    assert "[[10,3],[8,0],[7,[0,901]]]" in saddle_unequip
    assert "[[10,3],[7,[0,0]]]" in saddle_unequip
    collar_unequip = [n for uid, _, n in rows if uid == 548761573356789]
    assert any('"s_dog_zb1"' in compact(n) and "[1074,53,null," in compact(n)
               and "[7,[0,716]]" in compact(n) for n in collar_unequip)
    assert any('"s_dog_zb3"' in compact(n) and
               '[[11,"dog_zb3"]' in compact(n) and '[12,[23,"dog_zb3"]' in compact(n)
               for n in collar_unequip)

    # Header contract constants.
    for text in (
        "kSourceSpikedCollarItemId = 716",
        "kSourceSaddlebagItemId = 717",
        "kSourceKennelItemId = 709",
        "kSourceEmptyBurlapSackItemId = 40",
        "kSourceChickenSackItemId = 778",
        "kSourcePigSackItemId = 779",
        "kSourceDogObject = 895",
        "kSourceDogCollarVisualObject = 1074",
        "kSourceDogSaddlebagVisualObject = 1075",
        "kSourceAnimalActorObject = 1221",
        "kSourceAnimalSpriteObject = 1222",
        "kSourceAnimalSackVisualObject = 608",
        "kSourceAnimalTiedVisualObject = 609",
        "kSourceDogAlreadyInstalledLogCode = 165",
        "kSourceDogMissingDogLogCode = 158",
        "kSourceEmptySackNoTargetLogCode = 249",
        "kSourceDogItemHiddenState = 901",
        "kSourceDogSaddlebagRange = 200",
        "kSourceSackCaptureRange = 100",
        "kSourceChickenSpriteVar2 = 5",
        "kSourcePigSpriteVar2 = 20",
        "kSourceChickenAttackRadius = 40",
        "kSourcePigAttackRadius = 30",
    ):
        assert text in header, f"missing header contract: {text}"
    print("dog/sack source: PASS (collar 716, saddlebag 717, sacks 40/778/779, dog haul state)")


if __name__ == "__main__":
    main()
