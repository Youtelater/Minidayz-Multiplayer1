#!/usr/bin/env python3
"""Extract English MiniDAYZ achievements and character unlock text.

Authoritative single-player text is l_eng_ui.xml in the repository ROOT
(now the Unity 3.0.2 English source); these are display records, not
guesses about completion/progression state.
"""
from pathlib import Path
import json
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
OUTPUT=ROOT/"include/minidayz/generated/menu_source_catalog.hpp"

def load():
    root=ET.parse(ROOT/"l_eng_ui.xml").getroot()
    strings={}
    for node in root.findall("text"):
        id_node=node.find("id")
        name_node=node.find("name")
        if id_node is not None and name_node is not None:
            key=int(id_node.text)
            if key in strings:
                # The supplied root XML reuses IDs 451+ between old
                # tutorial prompts and newer UI actions. These IDs are
                # unrelated to the original 71..79/101..183 menu text.
                if 71<=key<=183:
                    raise SystemExit(f"Conflicting original menu localization ID: {key}")
                continue
            strings[key]="".join(name_node.itertext()).strip()
    return strings

def build():
    strings=load()
    achievements=[]
    # Unity 3.0.2 adds achievement 34 "You Shall Die" (UI IDs 134/184).
    for n in range(34):
        identifier=101+n
        description_id=151+n
        if identifier not in strings or description_id not in strings:
            raise SystemExit(f"Missing original achievement localization {identifier}/{description_id}")
        achievements.append((identifier,strings[identifier],strings[description_id]))
    unlocks=[]
    for identifier in list(range(71,80))+[140,141,142]:
        if identifier not in strings:
            raise SystemExit(f"Missing original locked-character localization {identifier}")
        complete=strings[identifier]
        head=complete.splitlines()[0]
        unlocks.append((identifier,head,complete))
    lines=[
        "#pragma once","#include <cstddef>","#include <cstdint>",
        "namespace minidayz::menu {",
        "struct SourceMenuRecord { std::uint16_t localization_id; const char* name; const char* description; };",
        "// From root l_eng_ui.xml (Unity 3.0.2 English), IDs 101..134 / 151..184.",
        f"inline constexpr std::size_t kSourceAchievementCount={len(achievements)};",
        "inline constexpr SourceMenuRecord kSourceAchievements[] = {"
    ]
    for i,n,d in achievements:
        lines.append(f"  {{{i},{json.dumps(n,ensure_ascii=False)},{json.dumps(d,ensure_ascii=False)}}},")
    # Unity 3.0.2 adds OSV-96 (UI requirement ID 1463).
    weapon_ids=[392,393,394,416,418,420,1463]
    weapons=[]
    for identifier in weapon_ids:
        if identifier not in strings:
            raise SystemExit(f"Missing original weapon unlock localization {identifier}")
        complete=strings[identifier]
        weapons.append((identifier,complete.splitlines()[0],complete))
    lines += [
        "};",
        "// From root l_eng_ui.xml (Unity 3.0.2 English), survivor unlock IDs 71..79, 140..142.",
        f"inline constexpr std::size_t kSourceUnlockCount={len(unlocks)};",
        "inline constexpr SourceMenuRecord kSourceUnlocks[] = {"
    ]
    for i,n,d in unlocks:
        lines.append(f"  {{{i},{json.dumps(n,ensure_ascii=False)},{json.dumps(d,ensure_ascii=False)}}},")
    lines += [
        "};",
        "// From root l_eng_ui.xml (Unity 3.0.2 English), weapon unlock requirement IDs.",
        f"inline constexpr std::size_t kSourceWeaponUnlockCount={len(weapons)};",
        "inline constexpr SourceMenuRecord kSourceWeaponUnlocks[] = {",
    ]
    for i,n,d in weapons:
        lines.append(f"  {{{i},{json.dumps(n,ensure_ascii=False)},{json.dumps(d,ensure_ascii=False)}}},")
    version_label="MDZ+ v3.0.2"
    new_game_hint="Pick a difficulty and your perks."
    credits=(
        "MDZ+ Expansion Edition by @Civert0 @NeonHamster\u4ed3\u9f20 | Unofficial Expanded "
        "MiniDayZ+ Multiplayer Mod (Formerly MDZ+ Reimagined) Not Affiliated with "
        "Bohemia Interactive\u00ae\n"
        "Copyright \u00a9 2017 Bohemia Interactive. All rights Reserved\n"
        "DAYZ\u00ae and Bohemia Interactive\u00ae are registered trademarks of Bohemia "
        "Interactive. DAYZ is created by Dean Hall.")
    lines += [
        "};",
        "// From Unity 3.0.2 Menu layout object 415 (t756 text).",
        f"inline constexpr const char* kSourceUnityVersionLabel={json.dumps(version_label,ensure_ascii=False)};",
        "// From Unity 3.0.2 Menu_Events new-menu string.",
        f"inline constexpr const char* kSourceNewGamePerksHint={json.dumps(new_game_hint,ensure_ascii=False)};",
        "// From Unity 3.0.2 Menu_Events Credits tab body text (object t1505).",
        f"inline constexpr const char* kSourceUnityCredits={json.dumps(credits,ensure_ascii=False)};",
        "} // namespace minidayz::menu",""]
    OUTPUT.parent.mkdir(parents=True,exist_ok=True)
    OUTPUT.write_text("\n".join(lines),encoding="utf-8")
    print(f"PASS: source menu records {len(achievements)} achievements, {len(unlocks)} character unlocks and {len(weapons)} weapon unlocks")

if __name__=="__main__":
    build()
