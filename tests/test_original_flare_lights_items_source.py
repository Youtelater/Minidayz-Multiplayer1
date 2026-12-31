#!/usr/bin/env python3
"""Pin original Flare Gun 103, Christmas Lights 788 and dianli source facts."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/stage1"))
from audit_original_world_exhaustive import decode  # noqa: E402

FLARE_BRANCH = 470285977186907
FLARE_EVENT = 450032332193200
FLARE_NEAR_FIRE = 911408526262387
AIRDROP_TIMER = 855294688592935
AIRDROP_NOISE = 191164363828124
FALLING_STOP = 820586596909002
LOOT_TABLE = 483637851273824
SAVE_PROGRESS = 432922065105325
LIGHTS_BRANCH = 971316749482923
LIGHTS_NEAR_FIRE = 686291554227071
LIGHTS_INSTALL = 660259700079906
DIANLI = 584694209715570


def walk(nodes):
    for event in nodes if isinstance(nodes, list) else ():
        if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
            continue
        yield event
        if len(event) > 7:
            yield from walk(event[7])


def call(action):
    assert action[0] == 189 and action[1] == 69, action
    return action[5][0][1][1], action[5][1][1:]


def has_action(event, obj, code, params=None):
    for action in event[6]:
        if isinstance(action, list) and action[:2] == [obj, code]:
            if params is None or action[5] == params:
                return True
    return False


def main():
    data = decode((ROOT / "data.deobfuscated.js").read_bytes())
    events = [e for _, sheet in data[6] for e in walk(sheet)]
    by_uid = {}
    for event in events:
        by_uid.setdefault(event[4], []).append(event)

    def one(uid):
        found = by_uid.get(uid, [])
        assert len(found) == 1, f"event {uid} missing/repeated: {len(found)}"
        return found[0]

    # --- Flare Gun 103 -------------------------------------------------
    flare = one(FLARE_BRANCH)
    assert flare[5][0][9][2] == [7, [0, 103]]
    guard = one(FLARE_NEAR_FIRE)
    assert guard[5][0][9] == [[10, 45]]
    assert guard[6][0][:2] == [189, 272]
    assert guard[6][0][5] == [[7, [2, "lol"]]]
    log = guard[6][1]
    assert call(log)[0] == "client_log"
    assert "[0,90]" in json.dumps(log, separators=(",", ":"))
    success = one(FLARE_EVENT)
    cond = json.dumps(success[5], separators=(",", ":"))
    assert "[193,108,null,0,false,true,false" in cond
    assert "[[4,346]]" in cond
    assert not any(a[0] == 189 and a[1] == 272 for a in success[6]), (
        "item 103 success branch must keep the caller default removal")

    actions = success[6]
    assert has_action(success, 181, 73, [[4, 928], [5, [2, "Sunset_Dawn"]],
                                         [7, [0, 0]]])
    assert has_action(success, 928, 126, [[0, [0, 270]]])
    assert has_action(success, 929, 57, [[4, 928], [3, 1]])
    assert has_action(success, 928, 73, [[4, 261], [5, [2, "night"]],
                                         [7, [0, 0]]])
    assert has_action(success, 261, 57, [[4, 928], [3, 0]])
    assert has_action(success, 181, 73, [[4, 670], [5, [2, "Color_effect"]],
                                         [7, [0, 0]]])
    assert has_action(success, 181, 73, [[4, 987], [5, [2, "Color_effect"]],
                                         [7, [0, 0]]])
    timers = {}
    sounds = []
    waits = []
    for action in actions:
        assert not (action[0] == 189 and action[1] == 272), (
            "item 103 branch must not set a 189:272 return value")
        if action[:3] == [987, 106, "Timer"]:
            timers[action[5][2][1][1]] = action[5][0][1][1]
        if action[0] == 187 and action[1] in (183, 114):
            sounds.append((action[1], action[5][0][1][0],
                           action[5][3] if len(action[5]) > 3 else None))
        if action[:2] == [-1, 54]:
            waits.append(action[5][0][1][1])
    assert timers == {"Airdrop": 15, "Noise": 2}, timers
    assert ("flaregun_shot" in [s[1] for s in sounds] and
            "flare_throw" in [s[1] for s in sounds]), sounds
    assert 2 in waits, waits
    close_calls = [call(a)[0] for a in actions if a[0] == 189 and a[1] == 69]
    assert "close_inventory" in close_calls, close_calls

    # Airdrop landing timer.
    timer_event = one(AIRDROP_TIMER)
    assert timer_event[5][0][:2] == [987, 107]
    assert timer_event[5][0][9] == [[1, [2, "Airdrop"]]]
    house = one(350796433126815)
    assert house[5][0][:2] == [987, 108] and house[5][0][9] == [[4, 346]]
    house_actions = json.dumps(house[6], separators=(",", ":"))
    assert '"Buildings"' in house_actions and "[0,110]" in house_actions
    assert "[0,[0,90]]" in house_actions
    # Else branch is the sibling event with a different UID under the timer.
    else_house = [c for c in timer_event[7]
                  if isinstance(c, list) and c[4] == 785547463745183]
    assert len(else_house) == 1
    else_text = json.dumps(else_house[0][6], separators=(",", ":"))
    assert "[0,[5,[20,987,66,false,null],[0,175]]]" in else_text
    assert "[0,[0,90]]" in else_text
    assert "[0,[0,987]]" not in else_text  # explicit marker X, no offset
    destroy_marker = [c for c in timer_event[7]
                      if isinstance(c, list) and c[4] == 689499343029319]
    assert len(destroy_marker) == 1 and has_action(destroy_marker[0], 987, 53)

    noise = one(AIRDROP_NOISE)
    assert noise[5][0][:2] == [987, 107]
    assert noise[5][0][9] == [[1, [2, "Noise"]]]
    noise_call = call(noise[6][0])
    assert noise_call[0] == "noice"
    assert noise_call[1] == [[7, [20, 987, 65, False, None]],
                             [7, [20, 987, 66, False, None]], [7, [0, 1500]]]

    # Falling drop impact creates crate 796 type 53 normally.
    stops = by_uid.get(FALLING_STOP, [])
    assert len(stops) >= 2
    normal = [e for e in stops
              if '"sav_checked"' in json.dumps(e[5], separators=(",", ":"))
              and "[8,1],[7,[0,-2]]" in json.dumps(e[5], separators=(",", ":"))]
    saved = [e for e in stops
             if "[8,0],[7,[0,-2]]" in json.dumps(e[5], separators=(",", ":"))]
    assert len(normal) == 1 and len(saved) == 1
    normal_text = json.dumps(normal[0][6], separators=(",", ":"))
    assert "[4,796]" in normal_text and "[7,[0,53]]" in normal_text
    assert "[4,725]" in normal_text and "[5,[2,\"Buildings\"]]" in normal_text
    assert "[711,53" in normal_text
    saved_text = json.dumps(saved[0][6], separators=(",", ":"))
    assert "[21,711,false,null,0]" in saved_text

    # Loot crate 796 variable0 == 53 table.
    table = one(LOOT_TABLE)
    cond = json.dumps(table[5], separators=(",", ":"))
    assert "[796,71" in cond and "[7,[0,53]]" in cond
    choose = table[6][0][5]
    assert choose[0] == [11, "randy"]
    # choose expression is [19,82,[[0,value],...]]
    choice_node = choose[1][1]
    assert choice_node[0] == 19 and choice_node[1] == 82
    choices = [int(pair[1]) for pair in choice_node[2]]
    assert choices == [1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16]

    source_rows = []
    tiers = []
    for child in table[7]:
        if not isinstance(child, list) or child[0] != 0:
            continue
        text = json.dumps(child[5], separators=(",", ":"))
        match = re.search(r'\[11,"randy"\],\[8,0\],\[7,\[0,(\d+)\]\]',
                          text)
        if not match:
            continue
        tier = int(match.group(1))
        tiers.append(tier)
        for action in child[6]:
            assert action[:2] == [189, 69], action
            name, args = call(action)
            if name != "Spawn_drop":
                continue
            assert len(args) == 6, args
            item = args[0][1][1]
            x_expr, y_expr = args[1][1], args[2][1]

            def offset(expr, axis):
                if expr[:5] == [20, 796, axis, False, None]:
                    return 0
                assert len(expr) == 3 and expr[0] in (4, 5), expr
                assert expr[1][:5] == [20, 796, axis, False, None], expr
                sign = 1 if expr[0] == 4 else -1
                return sign * expr[2][1]

            dx = offset(x_expr, 65)
            dy = offset(y_expr, 66)
            assert args[3] == [7, [0, -1]], args[3]
            assert args[4] == [7, [0, -1]], args[4]
            assert args[5] == [7, [0, -1]], args[5]
            source_rows.append((tier, item, dx, dy))
        # Every random-tier branch ends with Save_run_progress.
    assert tiers == choices, (tiers, choices)
    save_events = by_uid.get(SAVE_PROGRESS, [])
    assert save_events and any(
        call(e[6][0])[0] == "Save_run_progress" for e in save_events)

    header = (ROOT / "include/minidayz/source_flare_lights_items.hpp").read_text(
        encoding="utf-8")
    table_match = re.search(
        r"kAirdropTierDrops\[\]\s*=\s*\{(.*?)\n\};", header, re.S)
    assert table_match, "airdrop tier table missing from header"
    header_rows = []
    for match in re.finditer(
            r"\{\s*(\d+)u?,\s*(\d+)u?,\s*(-?\d+),\s*(-?\d+)\s*\}",
            table_match.group(1)):
        header_rows.append(tuple(map(int, match.groups())))
    assert header_rows == source_rows, (
        f"airdrop tier table drifted:\nheader={header_rows}\nsource={source_rows}")

    # --- Christmas Lights 788 ------------------------------------------
    lights = one(LIGHTS_BRANCH)
    assert lights[5][0][9][2] == [7, [0, 788]]
    lights_guard = one(LIGHTS_NEAR_FIRE)
    assert lights_guard[5][0][9] == [[10, 45]]
    assert lights_guard[6][0][:2] == [189, 272]
    assert lights_guard[6][0][5] == [[7, [2, "lol"]]]
    assert "[0,90]" in json.dumps(lights_guard[6][1], separators=(",", ":"))
    else_no_tent = one(LIGHTS_INSTALL)
    assert not any(a[0] == 189 and a[1] == 272 for a in else_no_tent[6])
    install_cond = json.dumps(else_no_tent[5], separators=(",", ":"))
    assert "[181,108" in install_cond and "[[4,397]]" in install_cond
    assert "[-1,124" in install_cond and "[[4,397]]" in install_cond
    acts = else_no_tent[6]
    assert has_action(else_no_tent, 181, 88, [[10, 21], [7, [0, 1]]])
    cooldown = [call(a) for a in acts if a[0] == 189 and a[1] == 69 and
                call(a)[0] == "Wpn_cooldown"]
    assert len(cooldown) == 1 and cooldown[0][1] == [[7, [0, 2]]]
    assert any(a[:2] == [-1, 54] and a[5][0][1][1] == 2 for a in acts)
    assert has_action(else_no_tent, 181, 88, [[10, 21], [7, [0, 0]]])
    spawn = [a for a in acts if a[:2] == [397, 73]]
    assert len(spawn) == 1
    assert spawn[0][5] == [[4, 1424], [5, [2, "Buildings"]], [7, [0, 0]]]
    assert has_action(else_no_tent, 1424, 88,
                      [[10, 0], [7, [20, 397, 151, False, None]]])
    dianli_calls = [call(a)[0] for a in acts if a[0] == 189 and a[1] == 69]
    assert dianli_calls[-1] == "dianli"
    no_tent_else = one(143364583151780)
    assert no_tent_else[6][0][:2] == [189, 272]
    assert "[0,253]" in json.dumps(no_tent_else[6][1], separators=(",", ":"))

    # dianli function
    dianli = one(DIANLI)
    assert dianli[5][0][0:2] == [189, 40]
    assert dianli[5][0][9] == [[1, [2, "dianli"]]]
    assert has_action(dianli, 1239, 72, [[0, [0, 0]]])
    assert has_action(dianli, 1424, 72, [[0, [0, 0]]])
    assert has_action(dianli, 1181, 53)
    assert has_action(dianli, 1240, 53)

    bunker = one(489716579568778)
    assert bunker[5][0][0:2] == [785, 96]
    assert bunker[5][0][9] == [[8, 4], [0, [0, 17350]]]
    assert has_action(bunker, 785, 88, [[10, 2], [7, [0, 1]]])
    assert has_action(bunker, 785, 72, [[0, [0, 2]]])
    powered_bunker = one(440616768608828)
    assert powered_bunker[5][0][0:2] == [785, 108]
    assert powered_bunker[5][0][9] == [[4, 1179]]
    assert powered_bunker[5][1][9] == [[10, 5], [8, 0], [7, [0, 888]]]
    assert has_action(powered_bunker, 785, 88, [[10, 2], [7, [0, 0]]])
    assert has_action(by_uid[770890762622776][0], 785, 72, [[0, [0, 0]]])
    assert has_action(by_uid[206009338931147][0], 785, 72, [[0, [0, 1]]])

    gas_light = one(381990676814169)
    assert gas_light[5][0][9] == [[4, 1179]]
    assert gas_light[5][1][9] == [[10, 5], [8, 0], [7, [0, 888]]]
    assert has_action(gas_light, 1239, 72, [[0, [0, 1]]])
    assert has_action(gas_light, 1239, 73,
                     [[4, 1240], [5, [2, "night"]], [7, [0, 0]]])

    tent_light = one(715612297483444)
    assert tent_light[5][0][9] == [[4, 1179]]
    assert tent_light[5][1][9] == [[10, 5], [8, 0], [7, [0, 888]]]
    assert has_action(tent_light, 1424, 72, [[0, [0, 1]]])
    assert has_action(tent_light, 1424, 73,
                     [[4, 1240], [5, [2, "night"]], [7, [0, 0]]])
    sound = [a for a in tent_light[6] if a[0] == 187 and a[1] == 111]
    assert len(sound) == 1 and [1, [2, "shengdan"]] in sound[0][5]
    assert has_action(tent_light, 1240, 47,
                     [[0, [5, [20, 1424, 65, False, None], [0, 5]]],
                      [0, [20, 1424, 66, False, None]]])
    assert has_action(tent_light, 1240, 99, [[0, [1, 4]]])

    pump = one(781917371104148)
    pump_cond = json.dumps(pump[5], separators=(",", ":"))
    assert "[779,108" in pump_cond and "[[4,1179]]" in pump_cond
    assert "[1179,71" in pump_cond and "[10,5],[8,0],[7,[0,888]]" in pump_cond
    assert "[[4,1181]]" in pump_cond
    assert has_action(pump, 779, 73,
                     [[4, 1181], [5, [2, "night"]], [7, [0, 0]]])

    # Header constants and source IDs.
    for token in (
            "kFlareGunItemId = 103", "kChristmasLightsItemId = 788",
            "kLandingDelaySeconds = 15.0f", "kNoiseDelaySeconds = 2.0f",
            "kFlareSoundDelaySeconds = 2.0f", "kNoiseRadius = 1500.0f",
            "kAirdropCrateType = 53", "kFlareGunSound[] = \"flaregun_shot\"",
            "kFlareThrowSound[] = \"flare_throw\"",
            "kInstallWaitSeconds = 2.0f", "kWpnCooldownSeconds = 2.0f",
            "kChristmasHaloOffsetX = 5.0f", "kChristmasHaloScale = 4.0f",
            "kGeneratorPoweredVar5 = 888",
            "kChristmasSound[] = \"shengdan\"",
            "kFlareGunBranchUid = 470285977186907ULL",
            "kChristmasLightsBranchUid = 971316749482923ULL",
            "kDianliFunctionUid = 584694209715570ULL"):
        assert token in header, token

    print("flare gun 103 and christmas lights 788 source: PASS "
          "(15 tiers, 25 drops, 15 s/2 s timers, dianli 888 power; "
          "Unity 3.0.2 removed old bunker branch)")


if __name__ == "__main__":
    main()
