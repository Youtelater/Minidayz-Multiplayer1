#!/usr/bin/env python3
"""Compile exact original item-condition action UIDs with wear deltas.

Never infer the triggering gameplay event from an item name. This catalog
contains action identity/amount only. Dispatchers must verify all source
event guards before applying any write. Literal zero writes, fractional
perk-conditioned wear and floor(random(min,max)) expressions are encoded
explicitly; conflicting cloned keys keep their source branch parent UID.
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
INPUT = ROOT / "data/stage2/original_item_wear_actions.json"
OUTPUT = ROOT / "include/minidayz/generated/source_wear_catalog.hpp"
GROUPS = {
    "firearm": 6904772320561696,
    "alternate": 337954396197555,
    "melee": 3528035038609865,
    "damage": 811368909310732,
    "player_damage": 9520121190252054,
    "obstacle": 5836740205504893,
}

def literal_number(value):
    if (isinstance(value, list) and len(value) == 2 and
            value[0] in (0, 1) and
            isinstance(value[1], (int, float)) and
            not isinstance(value[1], bool)):
        return float(value[1])
    return None

def hundredths(value):
    if not isinstance(value, (float, int)) or isinstance(value, bool):
        return None
    scaled = value * 100
    if value < 0 or abs(scaled - round(scaled)) > 0.00001 or scaled > 10000:
        return None
    return int(round(scaled))

def is_zero(value):
    return (isinstance(value, list) and len(value) == 2 and
            value[0] == 0 and value[1] == 0)

def parse_payload(method, value):
    """Return (kind, min_hundredths, max_hundredths) or None."""
    if method == 88:
        if is_zero(value):
            return (1, 0, 0)  # set_to_zero
        return None
    if method != 87:
        return None
    number = literal_number(value)
    if number is not None:
        units = hundredths(number)
        if units is not None and units > 0:
            return (0, units, units)  # fixed
        return None
    # floor(random(min, max)) expression:
    # [19,80,[[19,95,[[0,min],[0,max]]]]]
    if (isinstance(value, list) and len(value) == 3 and
            value[:2] == [19, 80] and isinstance(value[2], list) and
            len(value[2]) == 1):
        rnd = value[2][0]
        if (isinstance(rnd, list) and len(rnd) == 3 and
                rnd[:2] == [19, 95] and isinstance(rnd[2], list) and
                len(rnd[2]) == 2):
            low = literal_number(rnd[2][0])
            high = literal_number(rnd[2][1])
            if low is not None and high is not None and 0 < low < high:
                low_units = hundredths(low)
                high_units = hundredths(high)
                if low_units is not None and high_units is not None:
                    return (2, low_units, high_units)  # random_floor
    return None

def parse_write(action):
    if len(action) < 6 or action[0] != 1030 or action[1] not in (87, 88):
        return None
    args = action[5]
    if not isinstance(args, list) or len(args) != 2 or args[0] != [10, 6]:
        return None
    expr = args[1]
    if not isinstance(expr, list) or len(expr) != 2 or expr[0] != 7:
        return None
    value = expr[1]
    if not isinstance(value, list):
        return None
    method = action[1]
    cancel = False
    payload_expr = value
    # Source uses ?-expressions keyed to perk_wxnj (0/1).
    if (len(value) == 4 and value[0] == 18 and
            isinstance(value[1], list) and len(value[1]) == 3 and
            value[1][0] == 12 and value[1][1] == [23, "perk_wxnj"] and
            isinstance(value[1][2], list) and len(value[1][2]) == 2 and
            value[1][2][0] == 0):
        perk_value = value[1][2][1]
        when_true, when_false = value[2], value[3]
        if perk_value == 1 and is_zero(when_true) and not is_zero(when_false):
            cancel = True
            payload_expr = when_false
        elif perk_value == 0 and is_zero(when_false) and not is_zero(when_true):
            cancel = True
            payload_expr = when_true
        elif perk_value in (0, 1):
            return None
    payload = parse_payload(method, payload_expr)
    if payload is None:
        return None
    kind, low, high = payload
    return (kind, low, high, cancel)

def main():
    if not INPUT.is_file():
        raise SystemExit("Missing original wear source trace")
    data = json.loads(INPUT.read_text(encoding="utf-8"))
    records = []
    unresolved = 0
    for entry in data:
        group = GROUPS.get(entry["name"])
        if not group:
            raise SystemExit("Unknown wear group")
        ancestors = entry.get("ancestors") or []
        branch_uid = int(ancestors[-1]["uid"]) if ancestors else 0
        for action in entry["writes"]:
            parsed = parse_write(action)
            if parsed is None:
                unresolved += 1
                continue
            kind, low, high, cancel = parsed
            records.append((group, int(entry["uid"]), int(action[3]),
                            kind, low, high, cancel, branch_uid))
    # Construct exports reuse some event/action UIDs in cloned ACE branches.
    # Keep one unbranched row when every clone writes the same effect. When
    # clones differ (player var1 weapon category 23/52/53), keep one row per
    # source immediate parent UID so dispatch can pass that branch identity.
    grouped = {}
    for row in records:
        grouped.setdefault(row[:3], set()).add(row[3:7])
    kept = set()
    for row in records:
        key, effect = row[:3], row[3:7]
        if len(grouped[key]) == 1:
            kept.add(row[:7] + (0,))
        else:
            kept.add(row[:7] + (row[7],))
    rows = sorted(kept)
    if len(rows) < 110 or unresolved != 0:
        raise SystemExit(
            f"Unexpected original wear extraction {len(rows)} supported, "
            f"{unresolved} unresolved")
    kind_names = ("fixed", "set_to_zero", "random_floor")
    lines = [
        "#pragma once",
        "#include <cstdint>",
        "#include <cstddef>",
        "namespace minidayz::items {",
        "enum class SourceWearKind : std::uint8_t { fixed=0, set_to_zero=1, random_floor=2 };",
        "struct SourceWearAction {",
        "    std::uint64_t group_uid;",
        "    std::uint64_t event_uid;",
        "    std::uint64_t action_uid;",
        "    std::uint16_t loss_hundredths;",
        "    bool cancel_when_wxnj_active;",
        "    SourceWearKind kind;",
        "    std::uint16_t max_hundredths;",
        "    std::uint64_t branch_uid;",
        "};",
        f"inline constexpr std::size_t kSourceWearActionCount = {len(rows)};",
        f"inline constexpr std::size_t kSourceWearUntranslatedCount = {unresolved};",
        "inline constexpr SourceWearAction kSourceWearActions[] = {",
    ]
    for group, event, action, kind, low, high, cancel, branch in rows:
        lines.append(
            f"    {{{group}ULL,{event}ULL,{action}ULL,{low},"
            f"{'true' if cancel else 'false'},"
            f"SourceWearKind::{kind_names[kind]},{high},{branch}ULL}},")
    lines += ["};", "} // namespace minidayz::items", ""]
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Exact original wear actions: {len(rows)}")
    print(f"Complex/untranslated source expressions: {unresolved}")

if __name__ == "__main__":
    main()
