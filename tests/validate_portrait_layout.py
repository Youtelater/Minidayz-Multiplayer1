#!/usr/bin/env python3
"""Check the portrait constants against the original Construct layout.

Source only: data/stage1/instances.csv and data/stage1/image_refs.csv.
The portrait is the top-left face block. It has one frame object and six
66x66 face layers that share the same point.
"""
import csv
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "include/minidayz/source_portrait_layout.hpp"
header = HEADER.read_text(encoding="utf-8")


def constant(name):
    match = re.search(rf"{name}\s*=\s*([0-9.]+)f?", header)
    assert match, f"Missing constant in header: {name}"
    return float(match.group(1))


LAYERS = {
    739: "gui_portrait_bg",
    623: "gui_portrait_helmet",
    1165: "gui_portrait_helmet",
    625: "gui_portrait_outerwear",
    626: "gui_portrait_vest",
    627: "gui_portrait_backpack",
    992: "gui_portrait_doomeyes",
}

instances = list(csv.DictReader((ROOT / "data/stage1/instances.csv").open(encoding="utf-8-sig")))
checked = 0
for layout in range(5):
    for object_id, family in LAYERS.items():
        rows = [row for row in instances
                if row["object"] == str(object_id) and row["layout"] == str(layout)]
        assert len(rows) == 1, f"object {object_id} missing in layout {layout}"
        row = rows[0]
        if object_id == 739:
            assert float(row["x"]) == constant("kSourcePortraitFrameX")
            assert float(row["y"]) == constant("kSourcePortraitFrameY")
            assert float(row["width"]) == constant("kSourcePortraitFrameWidth")
            assert float(row["height"]) == constant("kSourcePortraitFrameHeight")
        else:
            expected_x = (constant("kSourcePortraitBackpackX") if object_id == 627
                          else constant("kSourcePortraitX"))
            assert float(row["x"]) == expected_x, f"x moved: {object_id}"
            assert float(row["y"]) == constant("kSourcePortraitY"), f"y moved: {object_id}"
            assert float(row["width"]) == constant("kSourcePortraitWidth"), f"w moved: {object_id}"
            assert float(row["height"]) == constant("kSourcePortraitHeight"), f"h moved: {object_id}"
            assert abs(float(row["origin_x"]) - constant("kSourcePortraitOrigin")) < 1e-6, \
                f"origin moved: {object_id}"
        checked += 1

refs = list(csv.DictReader((ROOT / "data/stage1/image_refs.csv").open(encoding="utf-8-sig")))
for object_id, family in LAYERS.items():
    images = {row["path"].rsplit("/", 1)[-1] for row in refs if row["object"] == str(object_id)}
    assert images, f"object {object_id} has no source image"
    for image in images:
        # The helmet sheet0 also holds the shared placeholder frame that the
        # layer objects use when the slot is empty.
        assert image.startswith(family) or image.startswith("gui_portrait_helmet"), \
            f"object {object_id} uses unexpected art: {image}"
    if object_id == 739:
        continue  # the frame object has its own bounds, not a 33x33 face frame
    for row in refs:
        if row["object"] == str(object_id):
            assert float(row["width"]) == 33 and float(row["height"]) == 33, \
                f"object {object_id} frame is not 33x33"

# The holiday costume head frames come from the original skin_h branches (1..3).
project = json.loads(re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-",
                            (ROOT / "data/stage1/construct_project_parsed.json")
                            .read_text(encoding="utf-8-sig")))
events = dict(project["project"][6])["Game_events"]
skin_frames = {}

def walk(node):
    if not isinstance(node, list) or len(node) < 7:
        return
    if node[0] == 0:
        conditions = node[5] if isinstance(node[5], list) else []
        skin = None
        for condition in conditions:
            if (isinstance(condition, list) and len(condition) > 9 and
                    condition[0:2] == [-1, 46] and 'skin_h' in json.dumps(condition)):
                try:
                    skin = condition[9][2][1][1]
                except Exception:
                    pass
        actions = node[6] if isinstance(node[6], list) else []
        for action in actions:
            if (isinstance(action, list) and len(action) > 5 and
                    action[0:2] == [623, 72] and skin is not None):
                frame = action[5][0][1][1]
                if frame != 0:
                    skin_frames[skin] = frame
        sub = node[7] if len(node) > 7 else []
        if isinstance(sub, list):
            for child in sub:
                walk(child)
        return
    for child in node:
        if isinstance(child, list):
            walk(child)

walk(events)
frames = [int(x) for x in re.findall(
    r"kSourcePortraitSkinFrames\[\] = \{([0-9, ]+)\}", header)[0].split(",")]
assert frames[0] == 0, "frame 0 must stay the cleared state"
assert skin_frames == {1: frames[1], 2: frames[2], 3: frames[3]}, \
    f"skin frames changed in the original: {skin_frames}"

print(f"Verified portrait placement for {checked} source instances "
      f"({len(LAYERS)} objects x 5 layouts, 33x33 frames) and skin frames "
      f"{frames[1:]} for skin_h 1..3")
