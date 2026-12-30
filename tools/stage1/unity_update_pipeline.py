#!/usr/bin/env python3
"""Compare an old Construct export with a decoded Unity project.

The tool does not port gameplay by itself. It builds one update manifest
that lists changed events, objects, variables, layouts, sheets and audio,
and maps changed event UIDs to the repository files that reference them.

Usage:
  python3 tools/stage1/unity_update_pipeline.py \
      --new ../unity_apk/project_decoded.json \
      --json build/unity_update_diff.json \
      --report docs/UNITY_UPDATE_REPORT.md
"""
import argparse
import hashlib
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TEXT_EXTENSIONS = {
    ".c", ".cpp", ".h", ".hpp", ".py", ".md", ".txt", ".json",
    ".yml", ".yaml", ".csv",
}
SCAN_DIRS = ("source", "include", "tools", "tests", ".github/workflows")


def normalize_numbers(value):
    if isinstance(value, float) and value.is_integer():
        return int(value)
    if isinstance(value, list):
        return [normalize_numbers(v) for v in value]
    if isinstance(value, dict):
        return {k: normalize_numbers(v) for k, v in value.items()}
    if isinstance(value, str) and re.fullmatch(r"\d{9,}", value):
        return int(value)
    return value


def load_project(path):
    path = Path(path)
    text = path.read_text(encoding="utf-8-sig")
    if path.suffix.lower() == ".js":
        text = re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-", text)
    data = json.loads(text)
    project = data["project"] if isinstance(data, dict) else data
    if not isinstance(project, list):
        raise ValueError(f"{path}: not a Construct/Unity project export")
    return normalize_numbers(project)


def walk_events(entries, sheet, parent_uid, depth, events, variables,
                non_events, duplicates):
    if not isinstance(entries, list):
        return
    for entry in entries:
        if not isinstance(entry, list) or not entry:
            non_events.append({"sheet": sheet, "kind": "entry"})
            continue
        kind = entry[0]
        if kind == 1 and len(entry) > 1:
            key = f"{sheet}/{entry[1]}"
            variables[key] = {
                "sheet": sheet,
                "name": str(entry[1]),
                "value": entry[3] if len(entry) > 3 else None,
                "raw": entry,
            }
            continue
        if kind != 0 or len(entry) < 7:
            non_events.append({"sheet": sheet, "kind": str(kind)})
            continue
        uid = entry[4] if len(entry) > 4 else 0
        try:
            uid = int(uid)
        except (TypeError, ValueError):
            pass
        record = {
            "uid": uid,
            "sheet": sheet,
            "parent_uid": parent_uid,
            "depth": depth,
            "raw": entry,
            "without_children": [v for i, v in enumerate(entry) if i != 7],
        }
        if uid in events:
            duplicates.append({"uid": uid, "sheet": sheet,
                               "first_sheet": events[uid]["sheet"]})
        else:
            events[uid] = record
        children = entry[7] if len(entry) > 7 and isinstance(entry[7], list) else []
        walk_events(children, sheet, uid, depth + 1, events, variables,
                    non_events, duplicates)


def index_project(project):
    objects = project[3] if len(project) > 3 and isinstance(project[3], list) else []
    layouts = project[5] if len(project) > 5 and isinstance(project[5], list) else []
    sheets = project[6] if len(project) > 6 and isinstance(project[6], list) else []
    audio = project[7] if len(project) > 7 and isinstance(project[7], list) else []
    events, variables, non_events, duplicates = {}, {}, [], []
    sheet_summaries = []
    for sheet_entry in sheets:
        if not isinstance(sheet_entry, list) or len(sheet_entry) < 2:
            continue
        name = str(sheet_entry[0])
        before_events = len(events)
        before_vars = len(variables)
        walk_events(sheet_entry[1], name, None, 0, events, variables,
                    non_events, duplicates)
        sheet_summaries.append({
            "name": name,
            "events": len(events) - before_events,
            "variables": len(variables) - before_vars,
        })
    return {
        "objects": objects,
        "layouts": layouts,
        "sheets": sheets,
        "audio": audio,
        "events": events,
        "variables": variables,
        "non_events": non_events,
        "duplicates": duplicates,
        "sheet_summaries": sheet_summaries,
    }


def animation_summary(obj):
    animations = obj[7] if len(obj) > 7 and isinstance(obj[7], list) else []
    rows = []
    for animation in animations:
        if not isinstance(animation, list) or not animation:
            continue
        frames = animation[7] if len(animation) > 7 and isinstance(animation[7], list) else []
        rows.append({
            "name": str(animation[0]),
            "frames": len(frames),
        })
    return rows


def diff_objects(old_project, new_project):
    old_objects = old_project[3] if len(old_project) > 3 and isinstance(old_project[3], list) else []
    new_objects = new_project[3] if len(new_project) > 3 and isinstance(new_project[3], list) else []
    added, changed, removed = [], [], []
    common = min(len(old_objects), len(new_objects))
    for index in range(common):
        old_obj, new_obj = old_objects[index], new_objects[index]
        if old_obj == new_obj:
            continue
        old_anims = animation_summary(old_obj)
        new_anims = animation_summary(new_obj)
        old_names = {a["name"]: a["frames"] for a in old_anims}
        new_names = {a["name"]: a["frames"] for a in new_anims}
        changed.append({
            "index": index,
            "name": str(new_obj[0]) if isinstance(new_obj, list) and new_obj else "",
            "old_name": str(old_obj[0]) if isinstance(old_obj, list) and old_obj else "",
            "added_animations": sorted(set(new_names) - set(old_names)),
            "removed_animations": sorted(set(old_names) - set(new_names)),
            "changed_animations": sorted(
                name for name in set(old_names) & set(new_names)
                if old_names[name] != new_names[name]),
            "old_animation_count": len(old_anims),
            "new_animation_count": len(new_anims),
        })
    for index in range(common, len(new_objects)):
        obj = new_objects[index]
        added.append({
            "index": index,
            "name": str(obj[0]) if isinstance(obj, list) and obj else "",
            "animations": animation_summary(obj),
        })
    for index in range(common, len(old_objects)):
        obj = old_objects[index]
        removed.append({
            "index": index,
            "name": str(obj[0]) if isinstance(obj, list) and obj else "",
        })
    return {"added": added, "changed": changed, "removed": removed}


def diff_layouts(old_project, new_project):
    old_layouts = old_project[5] if len(old_project) > 5 and isinstance(old_project[5], list) else []
    new_layouts = new_project[5] if len(new_project) > 5 and isinstance(new_project[5], list) else []
    result = {"added": [], "changed": [], "removed": []}
    for index in range(max(len(old_layouts), len(new_layouts))):
        old = old_layouts[index] if index < len(old_layouts) else None
        new = new_layouts[index] if index < len(new_layouts) else None
        if old == new:
            continue
        old_name = str(old[0]) if isinstance(old, list) and old else ""
        new_name = str(new[0]) if isinstance(new, list) and new else ""
        if old is None:
            result["added"].append({"index": index, "name": new_name})
        elif new is None:
            result["removed"].append({"index": index, "name": old_name})
        else:
            result["changed"].append({
                "index": index,
                "name": new_name or old_name,
                "old_width": old[1] if len(old) > 1 else None,
                "new_width": new[1] if len(new) > 1 else None,
                "old_height": old[2] if len(old) > 2 else None,
                "new_height": new[2] if len(new) > 2 else None,
                "old_layers": len(old[6]) if len(old) > 6 and isinstance(old[6], list) else 0,
                "new_layers": len(new[6]) if len(new) > 6 and isinstance(new[6], list) else 0,
                "old_event_sheet": old[4] if len(old) > 4 else None,
                "new_event_sheet": new[4] if len(new) > 4 else None,
            })
    return result


def diff_audio(old_project, new_project):
    old_audio = old_project[7] if len(old_project) > 7 and isinstance(old_project[7], list) else []
    new_audio = new_project[7] if len(new_project) > 7 and isinstance(new_project[7], list) else []

    def as_map(rows):
        result = {}
        for row in rows:
            if isinstance(row, list) and len(row) > 1:
                result[str(row[0])] = row[1]
        return result

    old_map, new_map = as_map(old_audio), as_map(new_audio)
    return {
        "added": sorted(set(new_map) - set(old_map)),
        "removed": sorted(set(old_map) - set(new_map)),
        "changed": sorted(k for k in set(old_map) & set(new_map)
                          if old_map[k] != new_map[k]),
    }


def scan_references(repo_root, event_uids):
    if not event_uids:
        return {}
    wanted = {str(uid) for uid in event_uids}
    references = defaultdict(set)
    repo_root = Path(repo_root)
    for folder in SCAN_DIRS:
        base = repo_root / folder
        if not base.exists():
            continue
        paths = [base] if base.is_file() else sorted(base.rglob("*"))
        for path in paths:
            if not path.is_file() or path.suffix.lower() not in TEXT_EXTENSIONS:
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="ignore")
            except OSError:
                continue
            for token in set(re.findall(r"\b\d{9,}\b", text)):
                if token in wanted:
                    references[int(token)].add(path.relative_to(repo_root).as_posix())
    return {uid: sorted(paths) for uid, paths in references.items()}


def sha256_short(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()[:16]


def build_manifest(repo_root, old_path, new_path, max_list=25):
    old_project = load_project(old_path)
    new_project = load_project(new_path)
    old_index = index_project(old_project)
    new_index = index_project(new_project)

    changed_events, added_events, removed_events = [], [], []
    for uid in sorted(set(old_index["events"]) | set(new_index["events"]),
                      key=lambda value: (isinstance(value, str), value)):
        old_event = old_index["events"].get(uid)
        new_event = new_index["events"].get(uid)
        if old_event is None:
            added_events.append({
                "uid": uid,
                "sheet": new_event["sheet"],
                "parent_uid": new_event["parent_uid"],
                "depth": new_event["depth"],
            })
        elif new_event is None:
            removed_events.append({
                "uid": uid,
                "sheet": old_event["sheet"],
                "parent_uid": old_event["parent_uid"],
                "depth": old_event["depth"],
            })
        elif old_event["raw"] != new_event["raw"]:
            changed_events.append({
                "uid": uid,
                "sheet": new_event["sheet"],
                "old_sheet": old_event["sheet"],
                "parent_uid": new_event["parent_uid"],
                "old_parent_uid": old_event["parent_uid"],
                "depth": new_event["depth"],
                "scope": "self" if old_event["without_children"] !=
                         new_event["without_children"] else "children",
            })

    changed_vars, added_vars, removed_vars = [], [], []
    for key in sorted(set(old_index["variables"]) | set(new_index["variables"])):
        old_var = old_index["variables"].get(key)
        new_var = new_index["variables"].get(key)
        if old_var is None:
            added_vars.append({"key": key, "sheet": new_var["sheet"],
                               "name": new_var["name"]})
        elif new_var is None:
            removed_vars.append({"key": key, "sheet": old_var["sheet"],
                                 "name": old_var["name"]})
        elif old_var["raw"] != new_var["raw"]:
            changed_vars.append({
                "key": key,
                "sheet": new_var["sheet"],
                "name": new_var["name"],
                "old_value": old_var["value"],
                "new_value": new_var["value"],
            })

    old_sheet_map = {row["name"]: row for row in old_index["sheet_summaries"]}
    new_sheet_map = {row["name"]: row for row in new_index["sheet_summaries"]}
    sheet_added = [new_sheet_map[name] for name in sorted(set(new_sheet_map) - set(old_sheet_map))]
    sheet_removed = [old_sheet_map[name] for name in sorted(set(old_sheet_map) - set(new_sheet_map))]
    sheet_changed = []
    for name in sorted(set(old_sheet_map) & set(new_sheet_map)):
        old_row, new_row = old_sheet_map[name], new_sheet_map[name]
        if old_row != new_row:
            sheet_changed.append({"name": name,
                                  "old_events": old_row["events"],
                                  "new_events": new_row["events"],
                                  "old_variables": old_row["variables"],
                                  "new_variables": new_row["variables"]})

    objects = diff_objects(old_project, new_project)
    layouts = diff_layouts(old_project, new_project)
    audio = diff_audio(old_project, new_project)

    all_uids = {entry["uid"] for entry in changed_events}
    all_uids |= {entry["uid"] for entry in added_events}
    all_uids |= {entry["uid"] for entry in removed_events}
    references = scan_references(repo_root, all_uids)

    owner_groups = defaultdict(lambda: {
        "changed_events": [], "added_events": [], "removed_events": [],
    })
    for entry in changed_events:
        entry["referenced_in"] = references.get(entry["uid"], [])
        for ref in entry["referenced_in"]:
            owner_groups[ref]["changed_events"].append(entry["uid"])
    for entry in added_events:
        entry["referenced_in"] = references.get(entry["uid"], [])
        for ref in entry["referenced_in"]:
            owner_groups[ref]["added_events"].append(entry["uid"])
    for entry in removed_events:
        entry["referenced_in"] = references.get(entry["uid"], [])
        for ref in entry["referenced_in"]:
            owner_groups[ref]["removed_events"].append(entry["uid"])

    backlog_by_sheet = defaultdict(Counter)
    for entry in changed_events:
        if not entry["referenced_in"]:
            backlog_by_sheet[entry["sheet"]]["changed"] += 1
    for entry in added_events:
        if not entry["referenced_in"]:
            backlog_by_sheet[entry["sheet"]]["added"] += 1
    for entry in removed_events:
        if not entry["referenced_in"]:
            backlog_by_sheet[entry["sheet"]]["removed"] += 1

    owners = {}
    for path in sorted(owner_groups):
        rows = owner_groups[path]
        owners[path] = {
            key: sorted(values) for key, values in rows.items() if values
        }

    changed_referenced = sum(1 for entry in changed_events if entry["referenced_in"])
    added_referenced = sum(1 for entry in added_events if entry["referenced_in"])
    manifest = {
        "inputs": {
            "old": str(old_path),
            "old_sha256": sha256_short(old_path),
            "new": str(new_path),
            "new_sha256": sha256_short(new_path),
        },
        "summary": {
            "old_objects": len(old_project[3]) if len(old_project) > 3 else 0,
            "new_objects": len(new_project[3]) if len(new_project) > 3 else 0,
            "old_sheets": len(old_project[6]) if len(old_project) > 6 else 0,
            "new_sheets": len(new_project[6]) if len(new_project) > 6 else 0,
            "old_events": len(old_index["events"]),
            "new_events": len(new_index["events"]),
            "added_events": len(added_events),
            "removed_events": len(removed_events),
            "changed_events": len(changed_events),
            "changed_events_self": sum(1 for e in changed_events if e["scope"] == "self"),
            "changed_events_children_only": sum(1 for e in changed_events if e["scope"] == "children"),
            "changed_events_referenced": changed_referenced,
            "changed_events_unreferenced": len(changed_events) - changed_referenced,
            "added_events_referenced": added_referenced,
            "added_events_unreferenced": len(added_events) - added_referenced,
            "added_objects": len(objects["added"]),
            "changed_objects": len(objects["changed"]),
            "removed_objects": len(objects["removed"]),
            "added_variables": len(added_vars),
            "changed_variables": len(changed_vars),
            "removed_variables": len(removed_vars),
            "added_sheets": len(sheet_added),
            "removed_sheets": len(sheet_removed),
            "changed_sheets": len(sheet_changed),
            "changed_layouts": len(layouts["changed"]),
            "added_layouts": len(layouts["added"]),
            "removed_layouts": len(layouts["removed"]),
            "added_audio": len(audio["added"]),
            "removed_audio": len(audio["removed"]),
            "changed_audio": len(audio["changed"]),
            "duplicate_event_uids": len(old_index["duplicates"]) + len(new_index["duplicates"]),
        },
        "events": {
            "changed": changed_events,
            "added": added_events,
            "removed": removed_events,
            "duplicates": {
                "old": old_index["duplicates"],
                "new": new_index["duplicates"],
            },
        },
        "variables": {
            "added": added_vars,
            "changed": changed_vars,
            "removed": removed_vars,
        },
        "objects": objects,
        "sheets": {
            "added": sheet_added,
            "removed": sheet_removed,
            "changed": sheet_changed,
        },
        "layouts": layouts,
        "audio": audio,
        "owners": owners,
        "backlog_by_sheet": {
            sheet: dict(counts) for sheet, counts in
            sorted(backlog_by_sheet.items(),
                   key=lambda item: (-sum(item[1].values()), item[0]))
        },
    }
    manifest["_report_limit"] = max_list
    return manifest


def write_report(manifest, path, limit):
    summary = manifest["summary"]
    lines = [
        "# Unity update diff report",
        "",
        "This report compares the root Construct source with a decoded Unity",
        "project. It lists what changed and which repository files reference",
        "the changed event UIDs. It does not port gameplay by itself.",
        "",
        f"- Old source: `{manifest['inputs']['old']}` (`{manifest['inputs']['old_sha256']}`)",
        f"- Unity project: `{manifest['inputs']['new']}` (`{manifest['inputs']['new_sha256']}`)",
        "",
        "## Summary",
        "",
        "| Item | Old | New | Added | Removed | Changed | Referenced changed |",
        "| --- | ---: | ---: | ---: | ---: | ---: | ---: |",
        f"| Events | {summary['old_events']} | {summary['new_events']} | "
        f"{summary['added_events']} | {summary['removed_events']} | "
        f"{summary['changed_events']} | {summary['changed_events_referenced']} |",
        f"| Objects | {summary['old_objects']} | {summary['new_objects']} | "
        f"{summary['added_objects']} | {summary['removed_objects']} | "
        f"{summary['changed_objects']} | - |",
        f"| Event sheets | {summary['old_sheets']} | {summary['new_sheets']} | "
        f"{summary['added_sheets']} | {summary['removed_sheets']} | "
        f"{summary['changed_sheets']} | - |",
        "",
        f"- Event changes in their own conditions/actions: "
        f"{summary['changed_events_self']}",
        f"- Event changes only because children changed: "
        f"{summary['changed_events_children_only']}",
        f"- Changed events with no repository reference: "
        f"{summary['changed_events_unreferenced']}",
        f"- Added variables: {summary['added_variables']}, changed variables: "
        f"{summary['changed_variables']}, removed variables: {summary['removed_variables']}",
        f"- Changed layouts: {summary['changed_layouts']}, added layouts: "
        f"{summary['added_layouts']}, removed layouts: {summary['removed_layouts']}",
        f"- Added audio files: {summary['added_audio']}, changed: "
        f"{summary['changed_audio']}, removed: {summary['removed_audio']}",
        "",
        "## Ported files touched by this update",
        "",
    ]
    owners = manifest["owners"]
    ordered_owners = sorted(
        owners.items(),
        key=lambda item: (-(len(item[1].get("changed_events", [])) +
                            len(item[1].get("added_events", [])) +
                            len(item[1].get("removed_events", []))), item[0]))
    if not ordered_owners:
        lines.append("No changed event UID is referenced by repository code or tests.")
    else:
        lines += [
            "| File | Changed | Added | Removed | Sample changed UIDs |",
            "| --- | ---: | ---: | ---: | --- |",
        ]
        for file_path, row in ordered_owners[:limit]:
            changed = row.get("changed_events", [])
            added = row.get("added_events", [])
            removed = row.get("removed_events", [])
            sample = ", ".join(str(uid) for uid in changed[:3])
            lines.append(f"| `{file_path}` | {len(changed)} | {len(added)} | "
                         f"{len(removed)} | {sample} |")
        if len(ordered_owners) > limit:
            lines.append("")
            lines.append(f"Showing {limit} of {len(ordered_owners)} files.")
    lines += ["", "## Unreferenced backlog by sheet", ""]
    backlog = manifest["backlog_by_sheet"]
    if not backlog:
        lines.append("No unreferenced event changes.")
    else:
        lines += ["| Sheet | Added | Removed | Changed |",
                  "| --- | ---: | ---: | ---: |"]
        for sheet, counts in list(backlog.items())[:limit]:
            lines.append(f"| `{sheet}` | {counts.get('added', 0)} | "
                         f"{counts.get('removed', 0)} | {counts.get('changed', 0)} |")
        if len(backlog) > limit:
            lines.append("")
            lines.append(f"Showing {limit} of {len(backlog)} sheets.")
    lines += ["", "## Changed objects", ""]
    changed_objects = manifest["objects"]["changed"]
    if not changed_objects:
        lines.append("No changed objects.")
    else:
        lines += ["| Object | Name | Added animations | Changed animations |",
                  "| ---: | --- | --- | --- |"]
        for row in changed_objects[:limit]:
            lines.append(f"| {row['index']} | `{row['name']}` | "
                         f"{', '.join(row['added_animations']) or '-'} | "
                         f"{', '.join(row['changed_animations']) or '-'} |")
        if len(changed_objects) > limit:
            lines.append("")
            lines.append(f"Showing {limit} of {len(changed_objects)} objects.")
    lines += ["", "## New event sheets", ""]
    added_sheets = manifest["sheets"]["added"]
    if not added_sheets:
        lines.append("No new event sheets.")
    else:
        lines += ["| Sheet | Events | Variables |", "| --- | ---: | ---: |"]
        for row in added_sheets[:limit]:
            lines.append(f"| `{row['name']}` | {row['events']} | {row['variables']} |")
        if len(added_sheets) > limit:
            lines.append("")
            lines.append(f"Showing {limit} of {len(added_sheets)} sheets.")
    lines += [
        "",
        "## Use the full manifest",
        "",
        "```sh",
        "python3 tools/stage1/unity_update_pipeline.py \\",
        "  --new ../unity_apk/project_decoded.json \\",
        "  --json build/unity_update_diff.json \\",
        "  --report docs/UNITY_UPDATE_REPORT.md",
        "```",
        "",
        "Use `--check` to fail with exit code 1 when any change exists.",
        "The JSON manifest has every changed event, variable, object, layout,",
        "entry reference and owner group.",
        "",
    ]
    Path(path).write_text("\n".join(lines), encoding="utf-8")


def print_summary(manifest):
    s = manifest["summary"]
    print(f"Events: old {s['old_events']}, new {s['new_events']}, "
          f"added {s['added_events']}, removed {s['removed_events']}, "
          f"changed {s['changed_events']} "
          f"(referenced {s['changed_events_referenced']})")
    print(f"Objects: old {s['old_objects']}, new {s['new_objects']}, "
          f"added {s['added_objects']}, changed {s['changed_objects']}, "
          f"removed {s['removed_objects']}")
    print(f"Sheets: old {s['old_sheets']}, new {s['new_sheets']}, "
          f"added {s['added_sheets']}; variables added "
          f"{s['added_variables']}, changed {s['changed_variables']}")
    print(f"Layouts changed {s['changed_layouts']}; audio added "
          f"{s['added_audio']}, changed {s['changed_audio']}; "
          f"owner files {len(manifest['owners'])}")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--old", default=str(ROOT / "data.deobfuscated.js"))
    parser.add_argument("--new", default=None,
                        help="decoded Unity project JSON (project_decoded.json)")
    parser.add_argument("--json", default=None, help="write full manifest JSON")
    parser.add_argument("--report", default=None, help="write Markdown report")
    parser.add_argument("--repo-root", default=str(ROOT))
    parser.add_argument("--limit", type=int, default=25,
                        help="maximum rows in Markdown tables")
    parser.add_argument("--check", action="store_true",
                        help="exit 1 when the Unity project has any change")
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args(argv)

    old_path = Path(args.old)
    if not old_path.is_file():
        parser.error(f"old source does not exist: {old_path}")
    new_path = Path(args.new) if args.new else None
    if new_path is None:
        for candidate in (
            ROOT.parent / "unity_apk" / "project_decoded.json",
            ROOT / "unity_apk" / "project_decoded.json",
            ROOT / "project_decoded.json",
        ):
            if candidate.is_file():
                new_path = candidate
                break
    if new_path is None or not new_path.is_file():
        parser.error("missing decoded Unity project; pass --new path/to/project_decoded.json")

    manifest = build_manifest(args.repo_root, old_path, new_path, args.limit)
    if args.json:
        json_path = Path(args.json)
        json_path.parent.mkdir(parents=True, exist_ok=True)
        json_path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n",
                             encoding="utf-8")
    if args.report:
        report_path = Path(args.report)
        report_path.parent.mkdir(parents=True, exist_ok=True)
        write_report(manifest, report_path, args.limit)
    if not args.quiet:
        print_summary(manifest)
        if args.json:
            print(f"Wrote {args.json}")
        if args.report:
            print(f"Wrote {args.report}")
    if args.check:
        s = manifest["summary"]
        changed = (s["added_events"] or s["removed_events"] or
                   s["changed_events"] or s["added_objects"] or
                   s["changed_objects"] or s["removed_objects"] or
                   s["added_variables"] or s["changed_variables"] or
                   s["removed_variables"] or s["changed_layouts"] or
                   s["added_layouts"] or s["removed_layouts"] or
                   s["added_sheets"] or s["removed_sheets"] or
                   s["added_audio"] or s["removed_audio"] or s["changed_audio"])
        if changed:
            print("UPDATE DETECTED: Unity project differs from the old source")
            return 1
        print("NO CHANGES: Unity project matches the old source")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
