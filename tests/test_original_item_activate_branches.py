#!/usr/bin/env python3
"""Check the complete original item_activate branch inventory.

This does not claim native parity. It fails when a source branch disappears,
changes its action set, or the committed inventory becomes stale.
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools/stage2/audit_item_activate_branches.py"
REPORT = ROOT / "data/stage2/item_activate_branches.json"

subprocess.run([sys.executable, str(TOOL), "--check"], check=True)
report = json.loads(REPORT.read_text(encoding="utf-8"))

assert report["branch_count"] == 245, report["branch_count"]
assert report["groups"] == {
    "8381242860269222": {"secondary": False, "branches": 200},
    "3890676334551161": {"secondary": True, "branches": 45},
}, report["groups"]

rows = {(row["item_id"], row["secondary"]): row for row in report["branches"]}
assert len(rows) < report["branch_count"], "duplicate selectors must stay visible"

# Known branches already decoded by native work.
assert rows[(20, False)]["branch_uid"] == 4034558874246005
assert rows[(20, False)]["child_events"] == 2
assert "181:106" in rows[(20, False)]["action_kinds"]
assert rows[(45, False)]["branch_uid"] == 674154730188204
assert rows[(118, False)]["branch_uid"] == 778263560963772
assert "181:251" in rows[(118, False)]["action_kinds"]
assert rows[(747, False)]["branch_uid"] == 392360777349598

# Every branch has at least one action in its subtree.
assert all(row["action_kinds"] for row in report["branches"])

timed = [row for row in report["branches"] if "181:106" in row["action_kinds"]]
created = [row for row in report["branches"] if "181:73" in row["action_kinds"]]
called = [row for row in report["branches"] if "189:69" in row["action_kinds"]]
assert len(timed) == 12, len(timed)
assert len(created) == 50, len(created)
assert len(called) == 243, len(called)

print("PASS: 245 original item_activate branches inventoried "
      f"({len(timed)} with Timers, {len(created)} with object creation)")
