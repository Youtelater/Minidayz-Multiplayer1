#!/usr/bin/env python3
"""Pin Blowtorch 144 / Car Tool Kit 59 repair, dead reinforcement and
Protective Case karma against data.deobfuscated.js events."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
ITEM_ACTIVATE2 = 3890676334551161
QUESTBOX = 824255588114194
KARMA = 604356122626061


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def child(event, uid):
    found = [c for c in event[7]
             if isinstance(c, list) and len(c) > 4 and c[0] == 0 and
             c[4] == uid]
    assert len(found) == 1, f"expected child {uid}, got {len(found)}"
    return found[0]


def text(event):
    return json.dumps(event, separators=(",", ":"))


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]
    by_uid = {e[4]: e for e in events}
    assert QUESTBOX in by_uid and KARMA in by_uid

    # Primary activate: items 144 and 59 select branch 4214737741752576.
    activate = by_uid[ITEM_ACTIVATE]
    branch = child(activate, 4214737741752576)
    selector_text = text(branch[5])
    assert "[0,144]" in selector_text and "[0,59]" in selector_text
    in_vehicle = child(branch, 7371097456748994)
    assert "[10,45]" in text(in_vehicle[5])
    assert "client_log" in text(in_vehicle[6]) and "[0,90]" in text(in_vehicle[6])
    assert "[2,\"lol\"]" in text(in_vehicle[6])
    else_branch = child(branch, 4692087847196579)
    overlap = child(else_branch, 320856473553238)
    assert "[4,1067]" in text(overlap[5])
    no_vehicle = child(else_branch, 684550433740697)
    assert "client_log" in text(no_vehicle[6]) and "[0,89]" in text(no_vehicle[6])
    full = child(overlap, 6443750599655842)
    assert "[0,91]" in text(full[6]) and "[2,\"lol\"]" in text(full[6])
    repair = child(overlap, 381399096581527)
    repair_text = text(repair[6])
    assert "action_repair_0" in repair_text and "[0,-5]" in repair_text
    assert "[189,272" in repair_text and "[0,-1]" in repair_text
    assert "[1067,83" in repair_text
    assert "[21,1067,false,null,2]" in repair_text and "[0,4]" in repair_text
    assert "[1067,88" in repair_text and "[10,1]" in repair_text
    assert "[1067,161" in repair_text and "[10,5]" in repair_text
    lock = child(repair, 212875497759598)
    lock_text = text(lock[6])
    assert "Wpn_cooldown" in lock_text and "[0,5]" in lock_text
    assert "[[0,[0,5]]]" in lock_text
    assert "[[10,21],[7,[0,1]]]" in lock_text
    assert "[[10,21],[7,[0,0]]]" in lock_text

    # Secondary Blowtorch activate branch 258380075383876 is item 144 only.
    activate2 = by_uid[ITEM_ACTIVATE2]
    second = child(activate2, 258380075383876)
    assert "[0,144]" in text(second[5]) and "[0,59]" not in text(second[5])
    in_vehicle2 = child(second, 679436595117910)
    assert "[10,45]" in text(in_vehicle2[5])
    assert "[0,90]" in text(in_vehicle2[6])
    assert "[2,\"lol\"]" in text(in_vehicle2[6])
    else2 = child(second, 116144756148743)
    reinforce_overlap = child(else2, 502014520597110)
    assert "[4,1067]" in text(reinforce_overlap[5])
    assert "[20,181,65" in text(reinforce_overlap[5])
    already = child(reinforce_overlap, 799875548796092)
    assert "[0,203]" in text(already[6]) and "[2,\"lol\"]" in text(already[6])
    busy = child(reinforce_overlap, 933324450276461)
    assert "[0,206]" in text(busy[6]) and "[2,\"lol\"]" in text(busy[6])
    reinforce = child(reinforce_overlap, 283972755877413)
    cond = text(reinforce[5])
    assert "[10,7],[8,0],[7,[0,0]]" in cond
    assert "[10,0],[8,0],[7,[0,1]]" in cond
    reinf_text = text(reinforce[6])
    assert "action_repair_0" in reinf_text and "[0,-5]" in reinf_text
    assert "[1199,53" in reinf_text
    assert "[1067,88" in reinf_text and "[[10,7],[7,[0,1]]]" in reinf_text
    assert "Wpn_cooldown" in reinf_text
    # Reinforcement does not consume the Blowtorch: no -1 return action.
    assert "[189,272" not in reinf_text
    # Original single-player source never sets ground sheet 1199 var0 to 1.
    for event in events:
        for action in event[6] if isinstance(event[6], list) else []:
            if (isinstance(action, list) and len(action) > 5 and
                    action[0] == 1199 and action[1] == 88):
                assert action[5] != [[10, 0], [7, [0, 1]]], event[4]

    # Protective Case karma before the random loot branches.
    quest = by_uid[QUESTBOX]
    task_zero = child(quest, 846964004012561)
    assert "[11,\"Q_task_id\"],[8,0],[7,[0,0]]" in text(task_zero[5])
    zero_text = text(task_zero[6])
    assert "Karma" in zero_text and "[23,\"perk_neiceng1\"]" in zero_text
    assert "[0,136]" in zero_text and "[0,-10]" in zero_text
    task_three = child(quest, 752229582177300)
    assert "[11,\"Q_task_id\"],[8,0],[7,[0,3]]" in text(task_three[5])
    three_text = text(task_three[6])
    assert "[11,\"Q_status\"],[7,[0,2]]" in three_text
    assert "Karma" in three_text and "[0,136]" in three_text
    assert "[0,-20]" in three_text
    karma = by_uid[KARMA]
    assert "[11,\"karma_points\"]" in text(karma[6])
    assert "[20,189,93,false,null,[[0,0]]]" in text(karma[6])

    header = (ROOT / "include/minidayz/source_vehicle_repair.hpp").read_text(
        encoding="utf-8")
    for snippet in (
            "kBlowtorchItemId = 144", "kCarToolKitItemId = 59",
            "kVehicleFamilyUid = 1067ULL",
            "kVehicleObjects[] = {809, 815, 920, 1343, 1365}",
            "kRepairLockSeconds = 5.0f",
            "kVehicleDefaultHealth815 = 550"):
        assert snippet in header, snippet
    case_header = (ROOT / "include/minidayz/source_protective_case.hpp") \
        .read_text(encoding="utf-8")
    for snippet in (
            "kProtectiveCaseClownMaskId = 136",
            "kProtectiveCaseDefaultTaskId = 0",
            "kProtectiveCaseClownTaskId = 3",
            "kProtectiveCaseClownTaskStatus = 2"):
        assert snippet in case_header, snippet
    print("vehicle repair and protective case karma source: PASS")


if __name__ == "__main__":
    main()
