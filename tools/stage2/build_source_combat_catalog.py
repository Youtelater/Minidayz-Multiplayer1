#!/usr/bin/env python3
"""Build the original Step 5 combat stat catalog.

The values come only from the verified original item description strings
(l_eng_new.xml / item_description_catalog.hpp) plus the original aim tables
(source_combat_aim.hpp). The script fails when an expected weapon family or
field disappears, so the native runtime never invents a replacement value.
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DESCRIPTIONS = ROOT / "include/minidayz/generated/item_description_catalog.hpp"
AIM = ROOT / "include/minidayz/source_combat_aim.hpp"
QUICK = ROOT / "include/minidayz/generated/mp_quick_pistol_catalog.hpp"
OUTPUT = ROOT / "include/minidayz/generated/source_combat_catalog.hpp"


def parse_descriptions():
    text = DESCRIPTIONS.read_text(encoding="utf-8")
    match = re.search(
        r"kVerifiedItemDescriptions\[\]\s*=\s*\{(.*?)\n\};", text, re.S)
    if not match:
        raise SystemExit("Verified item description table is missing")
    rows = re.findall(r"\{(\d+),\s*(\d+),\s*(\"(?:[^\"\\]|\\.)*\")\},", match.group(1))
    if len(rows) < 400:
        raise SystemExit(f"Verified description table shrank: {len(rows)}")
    return {int(item): json.loads(desc) for item, _, desc in rows}


def parse_quick_ids():
    text = QUICK.read_text(encoding="utf-8")
    match = re.search(r"kMpQuickPistolItemIds\[\]\s*=\s*\{([^}]*)\}", text)
    if not match:
        raise SystemExit("Quick pistol catalog is missing")
    return {int(v) for v in re.findall(r"\d+", match.group(1))}


def parse_aim_table(name):
    text = AIM.read_text(encoding="utf-8")
    match = re.search(name + r"\[\]\s*=\s*\{(.*?)\n\};", text, re.S)
    if not match:
        raise SystemExit(f"Missing source aim table {name}")
    rows = []
    for code, values in re.findall(r"\{(\d+),\{([^}]+)\}\}", match.group(1)):
        vals = [float(v) for v in values.split(",")]
        if len(vals) != 5:
            raise SystemExit(f"Unexpected aim row {name} code={code}")
        rows.append((int(code), vals))
    return rows


def hundredths(value):
    return int(round(float(value) * 100.0))


def parse_firable_items(desc):
    text = desc.split("Melee Stats:", 1)[0]
    if "Spread:" not in text or "Aim Speed:" not in text:
        return None
    damage = re.search(r"Damage:\s*(\d+)-(\d+)", text)
    spread = re.search(r"Spread:\s*(\d+)-(\d+)", text)
    aim = re.search(r"Aim Speed:\s*([\d.]+)\s+Recoil:\s*([-\d.]+)", text)
    run = re.search(r"Run Penalty:\s*(\d+)", text)
    wear = re.search(r"Wear per Shot:\s*([\d.]+)%", text)
    if "Melee Stats:" in desc and not wear:
        # Combined melee/shotgun items have no ranged wear row in the
        # original description; expose only their verified melee block.
        return None
    if not (damage and spread and aim and run and wear):
        raise SystemExit("Incomplete firearm stat block: " + text[:120])
    delay_ms = 0
    rpm = re.search(r"Fire-Rate:\s*(\d+)\s*RPM", text)
    if rpm:
        rpm_value = int(rpm.group(1))
        delay_ms = (60000 + rpm_value // 2) // rpm_value
    else:
        delay = re.search(r"Delay per Shot:\s*([\d.]+)", text)
        if delay:
            delay_ms = int(round(float(delay.group(1)) * 1000.0))
    recoil_text = aim.group(2)
    recoil = float(recoil_text) if recoil_text != "-" else 0.0
    return {
        "damage_min": int(damage.group(1)),
        "damage_max": int(damage.group(2)),
        "spread_max": int(spread.group(1)),
        "spread_min": int(spread.group(2)),
        "aim_speed_x10": int(round(float(aim.group(1)) * 10.0)),
        "recoil_x10": max(0, int(round(recoil * 10.0))),
        "run_penalty_x10": int(run.group(1)) * 10,
        "wear_hundredths": hundredths(wear.group(1)),
        "shot_delay_ms": delay_ms,
    }


def parse_melee_item(desc):
    text = desc.split("Melee Stats:", 1)[1] if "Melee Stats:" in desc else desc
    if "Attack Speed:" not in text or "Crit Chance:" not in text:
        return None
    damage = re.search(r"Damage:\s*(\d+)-(\d+)", text)
    crit = re.search(r"Crit Chance:\s*(\d+)%", text)
    block = re.search(r"Block Chance:\s*(\d+)%", text)
    speed = re.search(r"Attack Speed:\s*([\d.]+)s", text)
    wear = re.search(r"Wear per Attk:\s*([\d.]+)%", text)
    if not (damage and crit and block and speed):
        return None
    return {
        "damage_min": int(damage.group(1)),
        "damage_max": int(damage.group(2)),
        "crit_percent": int(crit.group(1)),
        "block_percent": int(block.group(1)),
        "attack_speed_ms": int(round(float(speed.group(1)) * 1000.0)),
        # 0 means the description has no Wear per Attk line; no wear is
        # applied until that item's source wear action is decoded.
        "wear_hundredths": hundredths(wear.group(1)) if wear else 0,
    }


def main():
    descriptions = parse_descriptions()
    quick_ids = parse_quick_ids()
    primary_aim = parse_aim_table("kPrimaryAim")
    quick_aim = parse_aim_table("kQuickAim")
    firearms = {}
    melee = {}
    for item, desc in sorted(descriptions.items()):
        stat = parse_firable_items(desc)
        if stat is not None:
            firearms[item] = stat
        stat = parse_melee_item(desc)
        if stat is not None:
            melee[item] = stat
    if len(firearms) < 75 or len(melee) < 17:
        raise SystemExit(
            f"Combat catalog shrank: firearms={len(firearms)} melee={len(melee)}")
    for required in (151, 154, 156, 158, 162, 163, 164, 204, 244, 744):
        if required not in firearms and required not in melee:
            raise SystemExit(f"Missing required source combat item {required}")
    quick_table = quick_aim
    bindings = []
    for item, stat in sorted(firearms.items()):
        quick = item in quick_ids
        table = quick_table if quick else primary_aim
        target = [
            float(stat["spread_max"]),
            float(stat["spread_min"]),
            stat["aim_speed_x10"] / 10.0,
            stat["recoil_x10"] / 10.0,
            stat["run_penalty_x10"] / 10.0,
        ]
        code = 0
        for row_code, values in table:
            if all(abs(a - b) < 0.001 for a, b in zip(values, target)):
                code = row_code
                break
        bindings.append((item, code, quick))

    lines = [
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        "namespace minidayz::items {",
        "// Generated by tools/stage2/build_source_combat_catalog.py.",
        "// Values are parsed from the original verified l_eng_new.xml item",
        "// descriptions. aim_code is the matching source_combat_aim.hpp guard;",
        "// 0 means no original aim row matched and parameters come from the",
        "// same description fields directly.",
        "struct SourceFirearmStats {",
        "    std::uint16_t item, damage_min, damage_max;",
        "    std::uint8_t spread_max, spread_min;",
        "    std::uint8_t aim_speed_x10, recoil_x10, run_penalty_x10;",
        "    std::uint8_t wear_hundredths;",
        "    std::uint16_t shot_delay_ms;",
        "};",
        "struct SourceMeleeStats {",
        "    std::uint16_t item, damage_min, damage_max;",
        "    std::uint8_t crit_percent, block_percent;",
        "    std::uint16_t attack_speed_ms;",
        "    std::uint8_t wear_hundredths;",
        "};",
        "struct SourceCombatAimBinding {",
        "    std::uint16_t item;",
        "    std::uint8_t code;",
        "    bool quick;",
        "};",
        f"inline constexpr std::size_t kSourceFirearmStatsCount = {len(firearms)};",
        "inline constexpr SourceFirearmStats kSourceFirearmStats[] = {",
    ]
    for item, s in sorted(firearms.items()):
        lines.append(
            "    {%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}," % (
                item, s["damage_min"], s["damage_max"], s["spread_max"],
                s["spread_min"], s["aim_speed_x10"], s["recoil_x10"],
                s["run_penalty_x10"], s["wear_hundredths"],
                s["shot_delay_ms"]))
    lines += [
        "};",
        f"inline constexpr std::size_t kSourceMeleeStatsCount = {len(melee)};",
        "inline constexpr SourceMeleeStats kSourceMeleeStats[] = {",
    ]
    for item, s in sorted(melee.items()):
        lines.append(
            "    {%d,%d,%d,%d,%d,%d,%d}," % (
                item, s["damage_min"], s["damage_max"], s["crit_percent"],
                s["block_percent"], s["attack_speed_ms"], s["wear_hundredths"]))
    lines += [
        "};",
        f"inline constexpr std::size_t kSourceCombatAimBindingCount = {len(bindings)};",
        "inline constexpr SourceCombatAimBinding kSourceCombatAimBindings[] = {",
    ]
    for item, code, quick in bindings:
        lines.append("    {%d,%d,%s}," % (item, code, "true" if quick else "false"))
    lines += [
        "};",
        "constexpr const SourceFirearmStats* source_firearm_stats(",
        "    std::uint16_t item) noexcept {",
        "    for (const auto& row : kSourceFirearmStats)",
        "        if (row.item == item) return &row;",
        "    return nullptr;",
        "}",
        "constexpr const SourceMeleeStats* source_melee_stats(",
        "    std::uint16_t item) noexcept {",
        "    for (const auto& row : kSourceMeleeStats)",
        "        if (row.item == item) return &row;",
        "    return nullptr;",
        "}",
        "constexpr const SourceCombatAimBinding* source_combat_aim_binding(",
        "    std::uint16_t item) noexcept {",
        "    for (const auto& row : kSourceCombatAimBindings)",
        "        if (row.item == item) return &row;",
        "    return nullptr;",
        "}",
        "} // namespace minidayz::items",
        "",
    ]
    output = "\n".join(lines)
    if len(__import__("sys").argv) > 1 and __import__("sys").argv[1] == "--check":
        if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != output:
            raise SystemExit("source_combat_catalog.hpp is out of date")
        return
    OUTPUT.write_text(output, encoding="utf-8")


if __name__ == "__main__":
    main()
