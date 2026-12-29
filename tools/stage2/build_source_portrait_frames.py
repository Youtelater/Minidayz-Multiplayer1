#!/usr/bin/env python3
"""Map worn gear to the original portrait layers.

Root original only: the parsed Construct project and mp_itemtable.js.

The original portrait is a paper doll in the top-left corner of the screen.
Three of its layers change with the worn gear:

  object 625  jacket layer
  object 626  vest layer
  object 627  backpack layer

Each layer is switched by an event that compares player instance 1030
variable 10 with the item name, then sets a frame on the layer object.
The names in those compares are the original item names, so they match the
MDZItemTable entries that give an item ID its Construct object.

Any layer entry with no matching item is reported, never guessed.
"""
from __future__ import annotations
import json
import re
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data/stage1/construct_project_parsed.json"
TABLE = ROOT / "mp_itemtable.js"
ITEMS = ROOT / "l_eng_items.xml"
OUTPUT = ROOT / "include/minidayz/generated/source_portrait_frames.hpp"

# Original portrait layer objects, in draw order.
# Object 623 holds the bare head AND the helmet art, so its rows replace the
# head frame instead of drawing a new layer.
LAYERS = {625: 0, 626: 1, 627: 2, 623: 3, 992: 4}
LAYER_NAMES = ("jacket", "vest", "backpack", "helmet", "mask")

# Rust_layer slot placeholders 4 ("Backpack") and 9 ("Outerwear") are
# category markers. Their var0 text is not an item name.
CATEGORY_MARKER_OBJECTS = {4, 9}
# GUI Sub_menu recipe buttons (object 292 var0) also preview portrait frames
# for internal recipe names such as Tent, friend_1 or wuping_h1. These names
# are not MDZItemTable wearable items, so exclude them from gear mapping.
SUB_MENU_RECIPE_OBJECTS = {292}


def normalised(name: str) -> str:
    return " ".join(name.replace("_", " ").lower().split())


def load_items():
    text = TABLE.read_text(encoding="utf-8-sig")
    text = re.sub(r"\\u([0-9a-fA-F]{4})",
                  lambda match: chr(int(match.group(1), 16)), text)
    start = text.find("MDZItemTable")
    left = text.find("{", start)
    right = text.find("}", left)
    if start < 0 or left < 0 or right < 0:
        raise SystemExit("Missing original MDZItemTable")
    return [(int(m.group(1)), json.loads(m.group(2))) for m in
            re.finditer(r'(\d+)\s*:\s*("(?:[^"\\]|\\.)*")', text[left + 1:right])]


def item_art_names(project):
    """Map item ID to the art names of its original Construct object.

    MDZItemTable gives every item a Construct object name. The sprite image
    names of that object are what the portrait layer events compare, so this
    is the only link between an item and a portrait frame.
    """
    objects = project["project"][3]
    by_name = {obj[0]: index for index, obj in enumerate(objects)
               if isinstance(obj, list) and isinstance(obj[0], str)}
    art = {}
    for index, obj in enumerate(objects):
        if not isinstance(obj, list):
            continue
        names = set()
        animations = obj[7] if len(obj) > 7 and isinstance(obj[7], list) else []
        for animation in animations:
            frames = animation[7] if isinstance(animation, list) and \
                len(animation) > 7 and isinstance(animation[7], list) else []
            for entry in frames:
                if isinstance(entry, list) and entry and isinstance(entry[0], str):
                    stem = Path(entry[0].replace("\\", "/")).stem
                    stem = re.sub(r"-sheet\d+$", "", stem)
                    names.add(normalised(stem))
        if names:
            art[index] = names
    mapping = {}
    for item_id, name in load_items():
        index = by_name.get(name)
        if index is None:
            continue
        for art_name in art.get(index, ()):
            mapping.setdefault(art_name, item_id)
    # Some portrait compares use the English item name instead of the art
    # name ("press vest" vs Press Vest), so both keys are accepted. Only
    # items present in MDZItemTable have a Construct object: localization
    # rows without one (for example 351 "Shirt" next to the real item 352
    # "Shirt", object t48) must not shadow the real wearable item.
    table_items = {item_id for item_id, _ in load_items()}
    if ITEMS.is_file():
        for row in ET.parse(ITEMS).getroot().findall("item"):
            item_id = int(row.findtext("id"))
            display = (row.findtext("name") or "").strip()
            if display and item_id in table_items:
                mapping.setdefault(normalised(display), item_id)
    return mapping


def item_template_names(project):
    """Map original item template var10 names to their var16 item ID.

    Map items_on_ground stores one template instance per item object. Some
    portrait compares use the internal template name (for example
    "moto helmet colored"), which is not always the sprite stem or XML name.
    """
    mapping = {}
    layouts = project["project"][5] if isinstance(project, dict) else []
    for layout in layouts:
        if not isinstance(layout, list) or len(layout) < 7:
            continue
        layers = layout[6] if isinstance(layout[6], list) else []
        for layer in layers:
            if not isinstance(layer, list) or len(layer) < 15:
                continue
            instances = layer[14] if isinstance(layer[14], list) else []
            for instance in instances:
                if (not isinstance(instance, list) or len(instance) < 4 or
                        not isinstance(instance[3], list)):
                    continue
                values = instance[3]
                if len(values) <= 16:
                    continue
                name = values[10]
                item = values[16]
                if not isinstance(name, list) or not name:
                    continue
                if not isinstance(item, list) or not item:
                    continue
                if not isinstance(name[0], str) or not isinstance(item[0], int):
                    continue
                if item[0] <= 0:
                    continue
                mapping.setdefault(normalised(name[0]), item[0])
    return mapping


def portrait_table(events):
    """Return [(layer, frame, item name)] from the original frame events."""
    rows = []
    name_pattern = re.compile(
        r'\[10, \d+\], \[8, 0\], \[7, \[2, "((?:[^"\\]|\\.)*)"\]\]')

    def walk(node, inherited=()):
        if not isinstance(node, list) or len(node) < 7:
            return
        if node[0] == 0:
            conditions = node[5] if isinstance(node[5], list) else []
            texts = tuple(inherited) + tuple(
                json.dumps(c) for c in conditions
                if not (isinstance(c, list) and c and
                        (c[0] in CATEGORY_MARKER_OBJECTS or
                         c[0] in SUB_MENU_RECIPE_OBJECTS)))
            names = [m.group(1) for m in
                     (name_pattern.search(t) for t in texts) if m]
            actions = node[6] if isinstance(node[6], list) else []
            for action in actions:
                if (isinstance(action, list) and len(action) > 5 and
                        action[1] == 72 and action[0] in LAYERS and names):
                    frame = action[5][0][1][1]
                    rows.append((LAYERS[action[0]], frame, names[-1]))
            sub = node[7] if len(node) > 7 else []
            if isinstance(sub, list):
                for child in sub:
                    walk(child, texts)
            return
        for child in node:
            if isinstance(child, list):
                walk(child, inherited)

    walk(events)
    return rows


def main():
    raw = SOURCE.read_text(encoding="utf-8-sig")
    raw = re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)", "-", raw)
    project = json.loads(raw)
    events = dict(project["project"][6])["Game_events"]
    table = portrait_table(events)
    if not table:
        raise SystemExit("No portrait frame events found")

    by_name = item_art_names(project)
    for name, item_id in item_template_names(project).items():
        by_name.setdefault(name, item_id)

    rows = []
    unmatched = []
    for layer, frame, name in table:
        item_id = by_name.get(normalised(name))
        if item_id is None:
            unmatched.append((LAYER_NAMES[layer], frame, name))
            continue
        rows.append((item_id, layer, frame))
    rows = sorted(set(rows))
    if not rows:
        raise SystemExit("No portrait layer frame matched an item")

    for layer in sorted(set(row[1] for row in rows)):
        count = sum(1 for row in rows if row[1] == layer)
        print(f"Original portrait {LAYER_NAMES[layer]} frames: {count}")
        if not count:
            raise SystemExit(f"Missing original portrait {LAYER_NAMES[layer]}")

    lines = [
        "#pragma once", "#include <cstddef>", "#include <cstdint>",
        "namespace minidayz::hud {",
        "// layer: 0 jacket (object 625), 1 vest (626), 2 backpack (627).",
        "struct SourcePortraitFrame { std::uint16_t item; std::uint8_t layer; "
        "std::uint32_t frame; };",
        f"inline constexpr std::size_t kSourcePortraitFrameCount={len(rows)};",
        "inline constexpr SourcePortraitFrame kSourcePortraitFrames[]={",
    ]
    lines.extend(f"{{{item},{layer},{frame}}}," for item, layer, frame in rows)
    lines += ["};", "} // namespace minidayz::hud", ""]
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {len(rows)} portrait frames to {OUTPUT.relative_to(ROOT)}")
    for layer, frame, name in unmatched:
        print(f"  no item for {layer} frame {frame}: {name}")


if __name__ == "__main__":
    main()
