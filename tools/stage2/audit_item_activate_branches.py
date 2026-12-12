#!/usr/bin/env python3
"""Enumerate every original item_activate branch without claiming parity.

The original Game_events item_activate and item_activate2 groups select an
item ID and then run a different subtree per item. This report records each
branch, its enabled flag and its exact action signature list, so no branch can
silently disappear and no untranslated branch is mistaken for a ported one.

The report is an inventory of source behavior, NOT proof that the native
build executes it. Use --check to fail when the committed report no longer
matches the original export.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / "data.deobfuscated.js"
OUTPUT = ROOT / "data/stage2/item_activate_branches.json"

GROUPS = {
    8381242860269222: False,  # item_activate / Use
    3890676334551161: True,   # item_activate2 / Use2
}


def children(event):
    return event[7] if isinstance(event, list) and len(event) > 7 and isinstance(event[7], list) else []


def find_uid(entries, uid):
    for event in entries if isinstance(entries, list) else []:
        # A leaf event has 7 fields, so do not require a children field.
        if isinstance(event, list) and len(event) >= 7 and event[0] == 0:
            if event[4] == uid:
                return event
            found = find_uid(children(event), uid)
            if found is not None:
                return found
    return None


def item_parameter(event):
    """The item ID of the branch's exact [189,112] equality selector."""
    for condition in event[5] if isinstance(event[5], list) else []:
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


def action_signatures(event):
    return [f"{a[0]}:{a[1]}" for a in (event[6] if isinstance(event[6], list) else [])
            if isinstance(a, list) and len(a) > 1]


def descendant_signatures(event):
    found = []
    for child in children(event):
        if isinstance(child, list) and len(child) >= 7 and child[0] == 0:
            found.extend(action_signatures(child))
            found.extend(descendant_signatures(child))
    return found


def condition_kinds(event):
    found = []
    for condition in event[5] if isinstance(event[5], list) else []:
        if isinstance(condition, list) and len(condition) > 1:
            found.append(f"{condition[0]}:{condition[1]}")
    for child in children(event):
        if isinstance(child, list) and len(child) >= 7 and child[0] == 0:
            found.extend(condition_kinds(child))
    return sorted(set(found))


def build():
    if not PROJECT.is_file():
        raise SystemExit(f"Missing original Construct project: {PROJECT}")
    text = PROJECT.read_text(encoding="utf-8-sig")
    text = re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-", text)
    project = json.loads(text)
    sheets = project.get("project", [None] * 7)[6]
    game = next((s for s in sheets if isinstance(s, list) and s and s[0] == "Game_events"), None)
    if not game:
        raise SystemExit("Original Game_events sheet missing")

    branches = []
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
            # The export repeats some selectors (for example item 53 has two
            # branches and both reuse UID 3850113947702584). Keep every one.
            seen.add(item_id)
            branches.append({
                "item_id": item_id,
                "secondary": secondary,
                "branch_uid": event[4],
                "source_flags": [event[2], event[3]],
                "direct_actions": action_signatures(event),
                "descendant_actions": descendant_signatures(event),
                "action_kinds": sorted(set(action_signatures(event) + descendant_signatures(event))),
                "condition_kinds": condition_kinds(event),
                "child_events": sum(1 for c in children(event)
                                    if isinstance(c, list) and len(c) >= 7 and c[0] == 0),
            })

    branches.sort(key=lambda row: (row["item_id"], row["secondary"]))
    shapes = {}
    for row in branches:
        key = "|".join(row["action_kinds"])
        shapes.setdefault(key, []).append(row["item_id"])
    shape_rows = [
        {"actions": key, "count": len(items), "item_ids": items}
        for key, items in sorted(shapes.items(), key=lambda kv: (-len(kv[1]), kv[0]))
    ]
    return {
        "source": "data.deobfuscated.js",
        "groups": {str(uid): {"secondary": sec, "branches": sum(1 for b in branches if b["secondary"] == sec)}
                   for uid, sec in GROUPS.items()},
        "branch_count": len(branches),
        "flag2_set": sum(1 for b in branches if b["source_flags"][0]),
        "branches": branches,
        "shapes": shape_rows,
        "note": ("Inventory of source branches only, not native parity. "
                 "source_flags copies the Construct event flags; their runtime "
                 "meaning is not decoded here, so do not read them as enabled/disabled."),
    }


def main():
    report = build()
    text = json.dumps(report, indent=2) + "\n"
    if "--check" in sys.argv:
        if not OUTPUT.is_file() or OUTPUT.read_text(encoding="utf-8") != text:
            raise SystemExit("item_activate branch report is stale; run "
                             "python3 tools/stage2/audit_item_activate_branches.py")
        print(f"PASS: {report['branch_count']} original item_activate branches unchanged")
        return
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(text, encoding="utf-8")
    print(f"Wrote {report['branch_count']} original item_activate branches")
    print(f"Flag-2 branches: {report['flag2_set']}")
    print(f"Distinct direct-action shapes: {len(report['shapes'])}")
    for shape in report["shapes"][:12]:
        print(f"  {shape['count']:3d}  {shape['actions'][:72]}")


if __name__ == "__main__":
    main()
