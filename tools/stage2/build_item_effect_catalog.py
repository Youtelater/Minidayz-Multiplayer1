#!/usr/bin/env python3
"""Extract direct item-use stat effects from original Construct activation events.

Only unconditional literal changes to the original player stat variables are
translated. Perk-dependent expressions and unrelated player variables remain
in the raw behavior trace until their semantics are ported.
"""
from __future__ import annotations
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / "data/stage1/construct_project_parsed.json"
OUTPUT = ROOT / "include/minidayz/generated/item_use_effect_catalog.hpp"
GROUPS = {
    8381242860269222: False,  # item_activate / Use
    3890676334551161: True,   # item_activate2 / Use2
}
STAT_FIELDS = {13: "hunger", 14: "thirst", 15: "health", 16: "temperature"}

def children(event):
    return event[7] if isinstance(event, list) and len(event) > 7 and isinstance(event[7], list) else []

def find_uid(entries, uid):
    for event in entries if isinstance(entries, list) else []:
        if isinstance(event, list) and len(event) > 7 and event[0] == 0:
            if event[4] == uid:
                return event
            found = find_uid(children(event), uid)
            if found is not None:
                return found
    return None

def item_parameter(event):
    conditions = event[5] if len(event) > 5 and isinstance(event[5], list) else []
    for condition in conditions:
        if not isinstance(condition, list) or len(condition) < 10:
            continue
        if condition[0] != 189 or condition[1] != 112:
            continue
        params = condition[9]
        if len(params) < 3 or params[0] != [0, [0, 0]] or params[1] != [8, 0]:
            continue
        value = params[2]
        if isinstance(value, list) and len(value) == 2 and value[0] == 7:
            expr = value[1]
            if isinstance(expr, list) and len(expr) == 2 and expr[0] == 0:
                if isinstance(expr[1], (int, float)):
                    return int(expr[1])
    return None

def direct_effects(event):
    effects = {name: 0.0 for name in STAT_FIELDS.values()}
    actions = event[6] if len(event) > 6 and isinstance(event[6], list) else []
    for action in actions:
        if not isinstance(action, list) or len(action) < 6:
            continue
        if action[0] != 181 or action[1] != 83:
            continue
        params = action[5]
        variable = next((p[1] for p in params if isinstance(p, list) and len(p) > 1 and p[0] == 10), None)
        value = next((p[1] for p in params if isinstance(p, list) and len(p) > 1 and p[0] == 7), None)
        if variable not in STAT_FIELDS or not isinstance(value, list) or len(value) != 2 or value[0] != 0:
            continue
        if isinstance(value[1], (int, float)):
            effects[STAT_FIELDS[variable]] += float(value[1])
    return effects

def conditional_perk_effects(event):
    """Extract original literal true-branch bonuses; perk activation is resolved by the caller."""
    bonuses = {"hamster_hunger": 0.0, "camel_thirst": 0.0}
    actions = event[6] if len(event) > 6 and isinstance(event[6], list) else []
    for action in actions:
        if not isinstance(action, list) or len(action) < 6 or action[0:2] != [181, 83]:
            continue
        params = action[5]
        variable = next((p[1] for p in params if isinstance(p, list) and len(p) > 1 and p[0] == 10), None)
        value = next((p[1] for p in params if isinstance(p, list) and len(p) > 1 and p[0] == 7), None)
        if not isinstance(value, list) or len(value) != 4 or value[0] != 18:
            continue
        condition, when_true, when_false = value[1:]
        if (not isinstance(condition, list) or len(condition) != 3 or condition[0] != 12 or
            condition[1] not in ([23, "perk_hamster"], [23, "perk_camel"])):
            raise SystemExit(f"Unsupported conditional item-use expression: {value}")
        if condition[2] != [0, 2]:
            raise SystemExit(f"Unexpected source perk threshold expression: {value}")
        if (not isinstance(when_true, list) or len(when_true) != 2 or when_true[0] != 0 or
            not isinstance(when_true[1], (int, float)) or when_false != [0, 0]):
            raise SystemExit(f"Unsupported conditional item-use bonus branches: {value}")
        perk = condition[1][1]
        expected_variable = 13 if perk == "perk_hamster" else 14
        if variable != expected_variable:
            raise SystemExit(f"Perk bonus targets unexpected player stat {variable}: {value}")
        key = "hamster_hunger" if perk == "perk_hamster" else "camel_thirst"
        bonuses[key] += float(when_true[1])
    return bonuses

# Source item_activate branches whose actual stat actions live in a
# condition-free immediate child of the item-ID selector. Do not flatten
# arbitrary conditional recipes, weapon activations or sibling branches.
NESTED_EFFECT_UIDS = {
    61: 6894560624278819, 62: 184273689853649, 63: 435941792839578,
    72: 28572429057468, 95: 752991817793409,
    96: 271171644921169, 718: 104959339701032,
    720: 565909940566240, 724: 238711856603528,
    725: 479904166108363, 726: 917490604215278,
    # Source intentionally consumes item97 with no stat change.
    97: 337447754208487,
}

def main():
    if not PROJECT.is_file():
        raise SystemExit(f"Missing original Construct project: {PROJECT}")
    project_text = PROJECT.read_text(encoding="utf-8-sig")
    project_text = re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-", project_text)
    project = json.loads(project_text)
    sheets = project.get("project", [None] * 7)[6]
    game = next((s for s in sheets if isinstance(s, list) and s and s[0] == "Game_events"), None)
    if not game:
        raise SystemExit("Original Game_events sheet missing")

    rows = []
    for uid, secondary in GROUPS.items():
        group = find_uid(game[1], uid)
        if group is None:
            raise SystemExit(f"Missing original item activation event UID {uid}")
        seen = set()
        for event in children(group):
            if not isinstance(event, list) or len(event) < 7 or event[0] != 0:
                continue
            item_id = item_parameter(event)
            if item_id is None:
                continue
            effect_event = event
            nested = not secondary and item_id in NESTED_EFFECT_UIDS
            if nested:
                matches = [child for child in children(event)
                           if isinstance(child, list) and len(child) >= 7
                           and child[0] == 0 and child[4] == NESTED_EFFECT_UIDS[item_id]]
                if len(matches) != 1 or matches[0][5] or event[6]:
                    raise SystemExit(f"Original nested item-use ancestry changed: {item_id}")
                effect_event = matches[0]
                if not any(a[:2] == [189, 272] for a in effect_event[6]):
                    # Prepared meals replace the selected cell with item132.
                    replacement = [[1, [2, "Check_space_inventory"]],
                        [13, [7, [0, -1]], [7, [0, 132]],
                         [7, [20, 189, 93, False, None, [[0, 1]]]]]]
                    if item_id not in (724, 725, 726) or not any(
                        a[:2] == [189, 69] and a[5] == replacement
                        for a in effect_event[6]):
                        raise SystemExit(f"Original consume or replacement action missing: {item_id}")
            effect = direct_effects(effect_event)
            bonuses = conditional_perk_effects(effect_event)
            if not any(effect.values()) and not any(bonuses.values()) and not (nested and item_id == 97):
                continue
            key = (item_id, secondary)
            if key in seen:
                raise SystemExit(f"Duplicate direct item-use effect: {key}")
            seen.add(key)
            rows.append((item_id, secondary, effect, bonuses))

    rows.sort(key=lambda row: (row[0], row[1]))
    if len(rows) != 52:
        raise SystemExit(f"Expected 52 source item-use effect rows, found {len(rows)}")

    lines = [
        "#pragma once", "#include <cstddef>", "#include <cstdint>",
        "namespace minidayz::items {",
        "struct ItemUseEffectDefinition { std::uint16_t item_id; bool secondary; float hunger, thirst, health, temperature, hamster_hunger_bonus, camel_thirst_bonus; };",
        f"inline constexpr std::size_t kItemUseEffectDefinitionCount = {len(rows)};",
        "inline constexpr ItemUseEffectDefinition kItemUseEffectDefinitions[] = {",
    ]
    for item_id, secondary, effect, bonuses in rows:
        values = [effect["hunger"], effect["thirst"], effect["health"], effect["temperature"], bonuses["hamster_hunger"], bonuses["camel_thirst"]]
        def cpp_float(value: float) -> str:
            text = f"{value:.9g}"
            if "." not in text and "e" not in text:
                text += ".0"
            return text + "f"
        formatted = ", ".join(cpp_float(v) for v in values)
        lines.append(f"    {{{item_id}, {str(secondary).lower()}, {formatted}}},")
    lines += ["};", "} // namespace minidayz::items", ""]
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Generated {len(rows)} source item-use effects, including conditional perk bonuses")

if __name__ == "__main__":
    main()
