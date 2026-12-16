#!/usr/bin/env python3
"""Pin the original fishing rod 86/87 item branches and fish object 835.

The rods require PlayerBase boolean variable 45 false, item condition at
least 10 (spinning 86) or 25 (simple 87), and a picked overlapping fish
object 835 with boolean variable 0 (pond) or 1 (ocean). Success returns a
condition value (or string "zero"), sets var21, destroys fish 835, calls
Wpn_cooldown(4), waits 0.4 s, clears var21, then rolls choose(1..5) and the
exact source fish choice. Pond locations create fish835 with two nested
choose(1,2) draws; the Interaction group spawns ocean fish every 20 s.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

ITEM_ACTIVATE = 8381242860269222
ITEM_CALLER = 1985734093454272
ITEM_UID = {86: 673515105243562, 87: 893465764341177}
POND_GROUP = 5104880853224267
OCEAN_GROUP = 242175450357689
FISH = 835


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def compact(value):
    return json.dumps(value, separators=(",", ":"))


def children(node):
    return [c for c in node[7] if isinstance(c, list) and c[0] == 0]


def has_condition(node, prefix):
    return any(isinstance(c, list) and c[:2] == prefix
               for c in (node[5] if isinstance(node[5], list) else []))


def cond_with(node, prefix):
    found = [c for c in node[5]
             if isinstance(c, list) and c[:2] == prefix]
    assert len(found) == 1, (node[4], prefix, node[5])
    return found[0]


def call_action(node, name):
    found = [a for a in node[6]
             if isinstance(a, list) and len(a) > 5 and
             a[:2] == [189, 69] and
             len(a[5]) > 0 and a[5][0] == [1, [2, name]]]
    assert len(found) == 1, (node[4], name, node[6])
    return found[0]


def call_args(action):
    return action[5][1][1:]


def spawn_action(node):
    found = [a for a in node[6]
             if isinstance(a, list) and len(a) > 5 and
             a[:2] == [-1, 94] and a[5] and a[5][0] == [4, FISH]]
    assert len(found) == 1, (node[4], node[6])
    return found[0]


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]
    by_uid = {e[4]: e for e in events}
    root = by_uid[ITEM_ACTIVATE]

    # Item branches: exact UIDs, guard order, return expression, timing and
    # loot choices.
    expected = {
        86: dict(threshold=10,
                 pond_array=[[0, 93], [0, 93], [0, 93], [0, 93], [0, 94]],
                 ocean_array=[[0, 91], [0, 91], [0, 91], [0, 91], [0, 92]],
                 pond_uid=298932265296237,
                 ocean_uid=635177551655623),
        87: dict(threshold=25,
                 pond_array=[[0, 93], [0, 93], [0, 93], [0, 93], [0, 94]],
                 ocean_array=[[0, 91], [0, 91], [0, 91], [0, 91], [0, 92]],
                 pond_uid=970151574475325,
                 ocean_uid=308897667046876),
    }
    for item_id, spec in expected.items():
        matches = [b for b in children(root)
                   if f'[0,[0,0]],[8,0],[7,[0,{item_id}]]' in compact(b[5])]
        assert len(matches) == 1, f"item {item_id} branch missing"
        branch = matches[0]
        assert branch[4] == ITEM_UID[item_id]
        top = children(branch)
        assert len(top) == 2, (item_id, [n[4] for n in top])

        busy = top[0]
        assert has_condition(busy, [181, 91])
        assert cond_with(busy, [181, 91])[9] == [[10, 45]]
        rets = [a for a in busy[6] if a[:2] == [189, 272]]
        assert len(rets) == 1 and rets[0][5] == [[7, [2, "lol"]]]
        log_busy = call_action(busy, "client_log")
        assert "[20,544,119,false,null,[[0,90]]]" in compact(log_busy)
        assert "[0,255],[0,0],[0,0]" in compact(log_busy)

        else_top = top[1]
        assert has_condition(else_top, [-1, 70])
        guards = children(else_top)
        assert len(guards) == 2, [n[4] for n in guards]
        worn, at_least = guards

        assert cond_with(worn, [189, 112])[9] == [
            [0, [0, 1]], [8, 2], [7, [0, spec["threshold"]]]]
        assert any(a[:2] == [189, 272] and
                   a[5] == [[7, [2, "lol"]]] for a in worn[6])
        log_worn = call_action(worn, "client_log")
        assert "[20,911,119,false,null,[[0,624]]]" in compact(log_worn)

        assert cond_with(at_least, [189, 112])[9] == [
            [0, [0, 1]], [8, 5], [7, [0, spec["threshold"]]]]
        overlap_nodes = children(at_least)
        assert len(overlap_nodes) == 2, [n[4] for n in overlap_nodes]
        overlap, no_fish = overlap_nodes

        assert cond_with(overlap, [181, 108])[9] == [[4, FISH]]
        assert cond_with(overlap, [-1, 124])[9] == [[4, FISH]]

        fish_nodes = children(overlap)
        assert len(fish_nodes) == 2, [n[4] for n in fish_nodes]
        pond, ocean = fish_nodes
        assert pond[4] == spec["pond_uid"] and ocean[4] == spec["ocean_uid"]

        for fish_node, flag, array in (
                (pond, 0, spec["pond_array"]),
                (ocean, 1, spec["ocean_array"])):
            assert cond_with(fish_node, [FISH, 91])[9] == [[10, flag]]
            actions = fish_node[6]
            assert len(actions) == 6, (item_id, flag, len(actions))
            assert actions[0][:2] == [189, 272]
            threshold = spec["threshold"]
            expected_return = [
                18,
                [12, [5, [20, 189, 93, False, None, [[0, 1]]],
                          [0, threshold]], [0, 0]],
                [2, "zero"],
                [5, [20, 189, 93, False, None, [[0, 1]]],
                    [0, threshold]],
            ]
            assert actions[0][5] == [[7, expected_return]], actions[0]
            assert actions[1][:2] == [181, 88]
            assert actions[1][5] == [[10, 21], [7, [0, 1]]]
            assert actions[2][:2] == [FISH, 53]
            cooldown = actions[3]
            assert cooldown[:2] == [189, 69]
            assert cooldown[5][0] == [1, [2, "Wpn_cooldown"]]
            assert call_args(cooldown) == [[7, [0, 4]]]
            assert actions[4][:2] == [-1, 54]
            assert actions[4][5] == [[0, [0, 4]]]
            assert actions[5][:2] == [181, 88]
            assert actions[5][5] == [[10, 21], [7, [0, 0]]]

            loot = children(fish_node)
            assert len(loot) == 2, [n[4] for n in loot]
            no_catch, check = loot
            assert cond_with(no_catch, [-1, 51])[9] == [
                [7, [19, 82, [[0, 1], [0, 2], [0, 3], [0, 4], [0, 5]]]],
                [8, 0], [7, [0, 1]]]
            log_none = call_action(no_catch, "client_log")
            assert "[20,544,119,false,null,[[0,141]]]" in compact(log_none)
            assert "[0,255],[0,0],[0,0]" in compact(log_none)

            assert has_condition(check, [-1, 70])
            args = call_args(call_action(check, "Check_space_inventory"))
            assert args == [
                [7, [0, -1]],
                [7, [19, 82, array]]], (item_id, flag, args)
            log_catch = call_action(check, "client_log")
            assert "[20,544,119,false,null,[[0,140]]]" in compact(log_catch)
            assert "[0,0],[0,255],[0,0]" in compact(log_catch)

        assert has_condition(no_fish, [-1, 70])
        assert any(a[:2] == [189, 272] and
                   a[5] == [[7, [2, "lol"]]] for a in no_fish[6])
        log_no_fish = call_action(no_fish, "client_log")
        assert ("[20,544,119,false,null,[[0,133]]]"
                in compact(log_no_fish))
        assert "[0,255],[0,0],[0,0]" in compact(log_no_fish)

    # Pond map location creation: object 514 var0 == 3, two nested
    # choose(1,2) draws select one of four fish offsets, sets var2 from
    # location var151 and sets fish boolean var0 true.
    pond_group = by_uid[POND_GROUP]
    assert cond_with(pond_group, [514, 71])[9] == [
        [10, 0], [8, 0], [7, [0, 3]]]
    choose_1of2 = [[7, [19, 82, [[0, 1], [0, 2]]]],
                   [8, 0], [7, [0, 1]]]
    outer = children(pond_group)
    outer_true = next(n for n in outer if has_condition(n, [-1, 51]))
    outer_else = next(n for n in outer if has_condition(n, [-1, 70]))
    assert cond_with(outer_true, [-1, 51])[9] == choose_1of2
    assert len(children(outer_true)) == 2

    offsets = {
        635535696842305: (169, 499),
        812524742002521: (785, 499),
        988399894229567: (489, 155),
        246658798152029: (489, 783),
    }
    for parent, (first_uid, second_uid), inner_true in (
            (outer_true, (635535696842305, 812524742002521), True),
            (outer_else, (988399894229567, 246658798152029), False)):
        kids = children(parent)
        assert len(kids) == 2
        first = next(n for n in kids if n[4] == first_uid)
        second = next(n for n in kids if n[4] == second_uid)
        assert has_condition(first, [-1, 51]) and \
            cond_with(first, [-1, 51])[9] == choose_1of2
        assert has_condition(second, [-1, 70])
        for node, which in ((first, 0), (second, 1)):
            dx, dy = offsets[node[4]]
            spawn = spawn_action(node)
            assert spawn[5][0] == [4, FISH]
            assert spawn[5][1] == [5, [2, "zed_resp"]]
            assert spawn[5][2] == [
                0, [4, [5, [20, 514, 65, False, None], [0, 500]],
                    [0, dx]]]
            assert spawn[5][3] == [
                0, [4, [5, [20, 514, 66, False, None], [0, 500]],
                    [0, dy]]]
            assert any(a[:2] == [FISH, 88] and
                       a[5] == [[10, 2],
                                [7, [20, 514, 151, False, None]]]
                       for a in node[6])
            assert any(a[:2] == [FISH, 161] and
                       a[5] == [[10, 0], [3, 1]] for a in node[6])
    # Outer true has inner true at 169/499 and Else at 785/499. Outer Else
    # has inner true at 489/155 and Else at 489/783.
    assert offsets[635535696842305] == (169, 499)
    assert offsets[812524742002521] == (785, 499)
    assert offsets[988399894229567] == (489, 155)
    assert offsets[246658798152029] == (489, 783)

    # Interaction group: Every 20 s, layout == "Map", inRaid == 0; destroys
    # existing ocean fish then spawns at the source west/east edge.
    ocean_group = by_uid[OCEAN_GROUP]
    assert cond_with(ocean_group, [-1, 77])[9] == [[0, [0, 20]]]
    map_cond = cond_with(ocean_group, [-1, 51])
    assert map_cond[9] == [
        [7, [19, 52]], [8, 0], [7, [2, "Map"]]]
    raid_cond = cond_with(ocean_group, [-1, 46])
    assert raid_cond[9] == [[11, "inRaid"], [8, 0], [7, [0, 0]]]
    ocean_children = children(ocean_group)
    assert {n[4] for n in ocean_children} == {
        315623776197625, 928925726462217, 706928866160167}
    destroy = by_uid[315623776197625]
    assert cond_with(destroy, [FISH, 91])[9] == [[10, 1]]
    assert any(a[:2] == [FISH, 53] for a in destroy[6])

    west = by_uid[928925726462217]
    assert cond_with(west, [181, 96])[9] == [[8, 2], [0, [0, 1000]]]
    west_spawn = spawn_action(west)
    assert west_spawn[5][0] == [4, FISH]
    assert west_spawn[5][1] == [5, [2, "zed_resp"]]
    assert west_spawn[5][2] == [0, [0, 500]]
    assert west_spawn[5][3] == [
        0, [4, [20, 181, 66, False, None],
            [19, 82, [[0, -100], [0, 0], [0, 100]]]]]
    assert any(a[:2] == [FISH, 161] and
               a[5] == [[10, 1], [3, 1]] for a in west[6])

    east = by_uid[706928866160167]
    assert cond_with(east, [181, 96])[9] == [[8, 4], [0, [0, 16500]]]
    east_spawn = spawn_action(east)
    assert east_spawn[5][2] == [0, [0, 17283]]
    assert east_spawn[5][3] == west_spawn[5][3]
    assert any(a[:2] == [FISH, 161] and
               a[5] == [[10, 1], [3, 1]] for a in east[6])

    # item_activate caller behavior for numeric, <=0 default and "zero".
    caller = by_uid[ITEM_CALLER]
    caller_children = children(caller)
    numeric = next(n for n in caller_children
                   if has_condition(n, [-1, 51]) and
                   '[8,4],[7,[0,0]]' in compact(n[5]))
    removed = next(n for n in caller_children
                   if has_condition(n, [-1, 51]) and
                   '[8,3],[7,[0,0]]' in compact(n[5]))
    zero = next(n for n in caller_children
                if has_condition(n, [-1, 51]) and
                '[8,0],[7,[2,"zero"]]' in compact(n[5]))
    assert len(numeric[6]) == 1 and numeric[6][0][:2] == [389, 154]
    assert [a[:2] for a in removed[6]] == [[388, 154], [389, 154]]
    assert all(a[5][1] == [7, [0, 0]] for a in removed[6])
    assert len(zero[6]) == 1 and zero[6][0][:2] == [389, 154]
    assert zero[6][0][5][1] == [7, [0, 0]]

    header = (ROOT / "include/minidayz/source_fishing_items.hpp").read_text(
        encoding="utf-8")
    for needle in (
            "kSourceFishingRodSpinning = 86",
            "kSourceFishingRodSimple = 87",
            "kSourceFishingFishObject = 835",
            "kSourceFishingSpinningCost = 10",
            "kSourceFishingSimpleCost = 25",
            "kSourceFishingWaitSeconds = 0.4f",
            "kSourceFishingCooldownSeconds = 4.0f",
            "kSourceFishingWestEdgeX = 1000.0f",
            "kSourceFishingEastEdgeX = 16500.0f",
            "kSourceFishingEastSpawnX = 17283.0f",
            "kSourceFishingPondCatch[]",
            "kSourceFishingOceanCatch[]"):
        assert needle in header, needle

    print("fishing rods 86/87 source: PASS (thresholds 10/25, 4 s cooldown, "
          "0.4 s wait, RNG loot tables and fish835 placement)")


if __name__ == "__main__":
    main()
