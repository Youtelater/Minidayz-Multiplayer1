#!/usr/bin/env python3
"""Host tests for tools/stage1/unity_update_pipeline.py."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "stage1" / "unity_update_pipeline.py"


def make_project(variant):
    objects = [
        ["old_object", 1, 0, 0, 0, 0, 0, [["Default", 1, False, 0, 0, 0, 0, [[
            "images/old.png", 1, 0, 0, 10, 10, 0, 0, 0
        ]]]], []],
    ]
    if variant == "new":
        objects.append(["new_object", 1, 0, 0, 0, 0, 0,
                        [["Default", 1, False, 0, 0, 0, 0, []]], []])
    layouts = [["Map", 100, 200, {}, "Game_events", [], []]]
    if variant == "new":
        layouts = [["Map", 128, 200, {}, "Game_events", [], []]]
    old_event = [0, None, False, None, 1111111111,
                 [[1, 2, None, 0, False, False, False, 9999999999, False, []]],
                 [[189, 69, None, 3333333333, False, [[1, [2, "cast"]]]]],
                 []]
    variable = [1, "old_var", 0, 5]
    entries = [old_event, variable]
    if variant == "new":
        changed_event = json.loads(json.dumps(old_event))
        changed_event[6][0][5][0][1][1] = "cast_new"
        added_event = [0, None, False, None, 2222222222, [], [], []]
        entries = [changed_event, added_event, [1, "new_var", 0, 1], variable]
    sheets = [["Game_events", entries]]
    if variant == "new":
        sheets.append(["Extra_sheet", [[1, "extra_var", 0, 0]]])
    project = [
        None, "1.0", [], objects, [], layouts,
        sheets,
        [["old.wav", 10]],
    ]
    if variant == "new":
        project[7] = [["old.wav", 12], ["new.wav", 20]]
    return {"project": project}


def run_fixture(temp, variant):
    old_path = temp / "old.js"
    new_path = temp / "new.json"
    old_path.write_text(json.dumps(make_project("old")), encoding="utf-8")
    new_path.write_text(json.dumps(make_project(variant)), encoding="utf-8")
    repo = temp / "repo"
    (repo / "source").mkdir(parents=True, exist_ok=True)
    (repo / "source" / "main.cpp").write_text(
        "// ported event 1111111111\n", encoding="utf-8")
    json_out = temp / "diff.json"
    report_out = temp / "report.md"
    result = subprocess.run(
        [sys.executable, str(SCRIPT), "--old", str(old_path), "--new", str(new_path),
         "--repo-root", str(repo), "--json", str(json_out),
         "--report", str(report_out), "--quiet"],
        capture_output=True, text=True, check=False)
    assert result.returncode == 0, result.stderr
    return json_out, report_out


def main():
    with tempfile.TemporaryDirectory() as directory:
        temp = Path(directory)
        json_out, report_out = run_fixture(temp, "new")
        manifest = json.loads(json_out.read_text(encoding="utf-8"))
        s = manifest["summary"]
        assert s["added_events"] == 1, s
        assert s["changed_events"] == 1, s
        assert s["removed_events"] == 0, s
        assert s["changed_events_self"] == 1, s
        assert s["changed_events_referenced"] == 1, s
        assert s["added_objects"] == 1, s
        assert s["changed_layouts"] == 1, s
        assert s["added_variables"] == 2, s
        assert s["added_sheets"] == 1, s
        assert s["changed_sheets"] == 1, s
        assert s["added_audio"] == 1 and s["changed_audio"] == 1, s
        assert "source/main.cpp" in manifest["owners"], manifest["owners"]
        assert manifest["owners"]["source/main.cpp"]["changed_events"] == [1111111111]
        assert manifest["events"]["changed"][0]["uid"] == 1111111111
        assert manifest["events"]["added"][0]["uid"] == 2222222222
        report = report_out.read_text(encoding="utf-8")
        assert "Unity update diff report" in report
        assert "source/main.cpp" in report
        assert "`Game_events`" in report

        # --check returns 1 when changes exist and 0 when the projects match.
        old_path = temp / "old.js"
        new_path = temp / "new.json"
        same = subprocess.run(
            [sys.executable, str(SCRIPT), "--old", str(old_path),
             "--new", str(old_path), "--repo-root", str(temp / "repo"),
             "--quiet", "--check"],
            capture_output=True, text=True, check=False)
        assert same.returncode == 0, same.stdout + same.stderr
        diff = subprocess.run(
            [sys.executable, str(SCRIPT), "--old", str(old_path),
             "--new", str(new_path), "--repo-root", str(temp / "repo"),
             "--quiet", "--check"],
            capture_output=True, text=True, check=False)
        assert diff.returncode == 1, diff.stdout + diff.stderr

    print("Unity update pipeline tests passed.")


if __name__ == "__main__":
    main()
