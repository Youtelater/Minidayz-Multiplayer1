#!/usr/bin/env python3
"""Generate the Unity 3.0.2 Batch 11-12 weapon catalog from committed JSON.

The JSON rows are decoded from the Unity 3.0.2 Construct project and its
verified item descriptions. This generator never invents values and fails
when counts, IDs or decoded invariants change.
"""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data/stage1/unity_302_weapon_catalog.json"
OUTPUT = ROOT / "include/minidayz/generated/unity_302_weapon_catalog.hpp"

WEAPON_IDS = [247, 248, 249, 850, 851, 852, 853, 856, 857, 858, 859, 860,
              861, 862, 863, 864, 865, 877, 878, 879, 1410]
NEW_ATTACHMENT_IDS = {149, 816, 1397} | set(range(797, 820))


def c_bool(value: bool) -> str:
    return "true" if value else "false"


def main() -> None:
    if not SOURCE.is_file():
        raise SystemExit(f"Missing Unity 3.0.2 weapon catalog: {SOURCE.relative_to(ROOT)}")
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    weapon_ids = data["weapon_ids"]
    if weapon_ids != WEAPON_IDS:
        raise SystemExit("Unexpected Unity 3.0.2 Batch 11 weapon IDs")
    firearms = data["firearms"]
    if len(firearms) != 21 or [row["item"] for row in firearms] != weapon_ids:
        raise SystemExit("Unexpected Unity 3.0.2 firearm rows")
    ammo = data["ammo"]
    if [(row["item"], row["max_stack"]) for row in ammo] != [(854, 50), (855, 50)]:
        raise SystemExit("Unexpected Unity 3.0.2 ammo rows")
    ballistics = data["ballistics"]
    if len(ballistics) != 87:
        raise SystemExit(f"Unexpected Unity 3.0.2 ballistics count: {len(ballistics)}")
    if not any(row["item"] == 187 and row["damage"] == 75 for row in ballistics):
        raise SystemExit("Unity 3.0.2 item 187 damage 75 row is missing")
    for item in weapon_ids:
        if not any(row["item"] == item and row["ammo"] == 0 for row in ballistics):
            raise SystemExit(f"Missing Unity 3.0.2 ballistics row for {item}")
    scopes = data["scope_bonus"]
    if len(scopes) != 411:
        raise SystemExit(f"Unexpected Unity 3.0.2 scope bonus count: {len(scopes)}")
    if (185, 17, 5, 25) in {(r["item"], r["variable"], r["value"], r["bonus_percent"]) for r in scopes}:
        raise SystemExit("Removed Unity 3.0.2 scope row 185/17=5 still present")
    if (240, 17, 5, 25) in {(r["item"], r["variable"], r["value"], r["bonus_percent"]) for r in scopes}:
        raise SystemExit("Removed Unity 3.0.2 scope row 240/17=5 still present")
    if not any(r["item"] == 176 and r["variable"] == 18 and r["value"] == 1 and
               r["bonus_percent"] == 10 for r in scopes):
        raise SystemExit("Unity 3.0.2 scope row 176/18=1 is missing")

    aim_rows = data["aim_rows"]
    if [r["code"] for r in aim_rows] != list(range(60, 81)):
        raise SystemExit("Unexpected Unity 3.0.2 aim row codes")
    aim_bindings = data["aim_bindings"]
    if [(r["item"], r["code"], bool(r.get("quick", False)))
            for r in aim_bindings] != [
            (247, 77, False), (248, 78, False), (249, 79, False),
            (850, 60, False), (851, 61, False), (852, 62, False),
            (853, 63, False), (856, 64, False), (857, 65, False),
            (858, 66, False), (859, 67, False), (860, 68, False),
            (861, 69, False), (862, 70, False), (863, 71, False),
            (864, 72, False), (865, 73, False), (877, 74, False),
            (878, 75, False), (879, 76, False), (1410, 80, True)]:
        raise SystemExit("Unexpected Unity 3.0.2 aim bindings")
    by_code = {r["code"]: r for r in aim_rows}
    by_item = {r["item"]: r for r in firearms}
    for row in aim_bindings:
        stat = by_item[row["item"]]
        aim = by_code[row["code"]]
        # Decoded Unity aim rows are authoritative for gameplay. Barrett M82
        # (856) and AX-50 (857) descriptions list Aim Speed 1, while the
        # decoded primary aim row 64/65 sets dispersion_cooldown_step 1.5.
        recovery_ok = abs(stat["aim_speed_x10"] / 10.0 - aim["recovery"]) <= 0.001
        if row["item"] in (856, 857):
            recovery_ok = stat["aim_speed_x10"] == 10 and aim["recovery"] == 1.5
        max_ok = abs(stat["spread_max"] - aim["maximum"]) <= 0.001
        if row["item"] == 864:
            # Description Spread 25-4, decoded aim row 72 maximum 20.
            max_ok = stat["spread_max"] == 25 and aim["maximum"] == 20
        if (not max_ok or
                abs(stat["spread_min"] - aim["resting"]) > 0.001 or
                not recovery_ok or
                abs(stat["recoil_x10"] / 10.0 - aim["per_shot"]) > 0.001 or
                abs(stat["run_penalty_x10"] / 10.0 - aim["moving"]) > 0.001):
            raise SystemExit(f"Aim row {row['code']} does not match stats of {row['item']}")

    reload_rules = data["reload_rules"]
    if len(reload_rules) != 20 or any(r["weapon"] == 861 for r in reload_rules):
        raise SystemExit("Unexpected Unity 3.0.2 reload rows")
    if {r["weapon"] for r in reload_rules} != set(weapon_ids) - {861}:
        raise SystemExit("Unity 3.0.2 reload rows must cover all new firearms except 861")
    for row in reload_rules:
        if row["weapon"] in (852, 853) and row["ammo"] != 854:
            raise SystemExit("QBZ reload ammo mismatch")
        if row["weapon"] in (858, 859, 860) and row["ammo"] != 855:
            raise SystemExit(".338 reload ammo mismatch")
        if row["weapon"] in (247, 248, 249) and row["ammo"] != 138:
            raise SystemExit(".308 reload ammo mismatch")
        if row["weapon"] == 1410 and row["ammo"] != 100:
            raise SystemExit("edge quick reload ammo mismatch")
    dynamic = data["dynamic_capacities"]
    if dynamic != [{"weapon": 851, "ammo": 17, "belt_variable": 19,
                    "belt_value": 4, "capacity": 20}]:
        raise SystemExit("Unexpected Unity 3.0.2 dynamic capacity rows")

    attachments = data["attachment_rules"]
    if len(attachments) != 866:
        raise SystemExit(f"Unexpected Unity 3.0.2 attachment count: {len(attachments)}")
    allowed_items = ({76, 77, 78, 79, 80, 81, 83, 89, 90, 98, 107,
                      108, 111, 112, 124, 127, 128, 129, 146, 147, 148,
                      149, 704, 721, 722, 723, 820, 866, 867, 1395, 1397,
                      1406, 1407} | set(range(797, 820)))
    keys = set()
    for row in attachments:
        key = (row["item"], row["weapon"], row["variable"], row["value"], row["quick"])
        if key in keys:
            raise SystemExit(f"Duplicate Unity 3.0.2 attachment row: {key}")
        keys.add(key)
        if row["item"] not in allowed_items:
            raise SystemExit(f"Out-of-scope attachment item leaked into table: {row['item']}")
        if row["weapon"] not in set(range(151, 247)) | set(weapon_ids):
            raise SystemExit(f"Out-of-scope attachment weapon leaked into table: {row['weapon']}")
    for removed in data["attachment_removals"]:
        key = (removed["item"], removed["weapon"], removed["variable"],
               removed["value"], removed["quick"])
        if key in keys:
            raise SystemExit(f"Removed Unity 3.0.2 attachment row still present: {key}")
    if (704, 851, 19, 4, False) not in keys:
        raise SystemExit("Missing Unity 3.0.2 item 704 AA-12 row")
    for cat_weapon in (159, 194, 863, 865):
        if (866, cat_weapon, 18, 4, False) not in keys:
            raise SystemExit("Missing Unity 3.0.2 PSB-1 suppressor row")
    for cat_weapon in (858, 859, 860):
        if (867, cat_weapon, 18, 12, False) not in keys:
            raise SystemExit("Missing Unity 3.0.2 AI .338 suppressor row")

    expected_groups = {
        (149, 18, 7): [168, 186, 246],
        (797, 20, 11): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (798, 20, 12): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (799, 20, 13): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (800, 20, 14): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (801, 20, 15): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (802, 20, 16): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (803, 20, 17): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (804, 20, 18): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (805, 20, 19): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (806, 20, 20): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (807, 20, 21): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (808, 20, 22): [158, 162, 173, 192, 193, 247, 248, 249, 852, 853, 862, 863, 864, 865, 877],
        (812, 20, 23): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (813, 20, 24): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (814, 20, 25): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (815, 20, 26): [159, 160, 161, 174, 194, 197, 237, 238, 878, 879],
        (816, 18, 8): [248],
        (817, 22, 1): [248],
        (820, 23, 1): [249],
        (1397, 18, 11): [175, 195, 247, 248, 249, 850, 864],
        (1406, 18, 9): [159, 160, 161, 188, 194, 237, 238, 878, 879],
        (1407, 18, 10): [158, 162, 177, 191, 193, 198, 199, 241, 862, 877],
        (1395, 17, 14): [159, 160, 168, 184, 185, 188, 194, 237, 242, 856, 857, 878, 879],
    }
    for (item, var, val), weapons in expected_groups.items():
        actual = [r["weapon"] for r in attachments
                  if r["item"] == item and r["variable"] == var and
                  r["value"] == val and not r["quick"]]
        if actual != weapons:
            raise SystemExit(f"Unexpected Unity 3.0.2 attachment group {item}/{var}={val}: {actual}")
    scope47 = [157, 158, 159, 160, 161, 162, 164, 166, 168, 169, 173,
               174, 175, 178, 183, 184, 185, 186, 188, 191, 192, 193,
               194, 196, 197, 198, 233, 237, 238, 240, 241, 247, 248,
               249, 850, 852, 853, 858, 859, 860, 862, 863, 864, 865,
               877, 878, 879]
    for item, val in ((809, 9), (810, 10), (811, 11)):
        actual = [r["weapon"] for r in attachments
                  if r["item"] == item and r["variable"] == 17 and
                  r["value"] == val and not r["quick"]]
        if actual != scope47:
            raise SystemExit(f"Unexpected Unity 3.0.2 scope group {item}/{val}")
    scope22 = [156, 157, 164, 166, 168, 175, 186, 195, 231, 233, 240,
               242, 247, 248, 249, 850, 856, 857, 858, 859, 860, 864]
    for item, val in ((818, 12), (819, 13)):
        actual = [r["weapon"] for r in attachments
                  if r["item"] == item and r["variable"] == 17 and
                  r["value"] == val and not r["quick"]]
        if actual != scope22:
            raise SystemExit(f"Unexpected Unity 3.0.2 scope group {item}/{val}")

    long_range = data["long_range_weapons"]
    if long_range != [249, 850, 856, 857, 858, 859, 860]:
        raise SystemExit("Unexpected Unity 3.0.2 long range weapon IDs")

    sounds = data["sounds"]
    if [r["item"] for r in sounds] != weapon_ids:
        raise SystemExit("Unexpected Unity 3.0.2 sound rows")
    for row in sounds:
        for name in row["unsuppressed"] + row["suppressed"]:
            if name != name.lower() or not name.strip():
                raise SystemExit(f"Sound names must be lowercase source WAV names: {name}")

    lines = [
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        '#include "minidayz/generated/source_combat_catalog.hpp"',
        '#include "minidayz/generated/source_ballistics_catalog.hpp"',
        '#include "minidayz/source_reload_types.hpp"',
        '#include "minidayz/source_weapon_attachment_types.hpp"',
        "",
        "namespace minidayz::items {",
        "// Generated by tools/stage2/build_unity_302_weapon_catalog.py from",
        "// data/stage1/unity_302_weapon_catalog.json. Do not edit.",
        "// Unity 3.0.2 Batch 11-12: weapons 850-879 plus 247-249/1410.",
        f"inline constexpr std::size_t kUnity302FirearmStatsCount = {len(firearms)};",
        "inline constexpr SourceFirearmStats kUnity302FirearmStats[] = {",
    ]
    for row in firearms:
        lines.append(
            "    {%d,%d,%d,%g,%g,%g,%g,%g,%d,%d}," % (
                row["item"], row["damage_min"], row["damage_max"],
                row["spread_max"], row["spread_min"], row["aim_speed_x10"],
                row["recoil_x10"], row["run_penalty_x10"],
                row["wear_hundredths"], row["shot_delay_ms"]))
    lines += [
        "};",
        f"inline constexpr std::size_t kUnity302BallisticsCount = {len(ballistics)};",
        "inline constexpr SourceBallisticsRow kUnity302Ballistics[] = {",
    ]
    for row in ballistics:
        lines.append("    {%d,%d,%d,%d,%d,%d,%d,%s,%s}," % (
            row["item"], row["ammo"], row["bullet"], row["damage"], row["speed"],
            row["pellets"], row["hs_class"],
            c_bool(row["headshot_at_rest"]), c_bool(row["var9_rest_neg1"])))
    lines += [
        "};",
        f"inline constexpr std::size_t kUnity302ScopeBonusCount = {len(scopes)};",
        "inline constexpr SourceScopeBonusRow kUnity302ScopeBonuses[] = {",
    ]
    for row in scopes:
        lines.append("    {%d,%d,%d,%d}," % (
            row["item"], row["variable"], row["value"], row["bonus_percent"]))
    lines += [
        "};",
        "struct Unity302AimRow {",
        "    std::uint8_t code;",
        "    float maximum, resting, recovery, per_shot, moving;",
        "};",
        "inline constexpr Unity302AimRow kUnity302AimRows[] = {",
    ]
    for row in aim_rows:
        lines.append(
            "    {%d,%.2ff,%.2ff,%.2ff,%.2ff,%.2ff}," % (
                row["code"], row["maximum"], row["resting"], row["recovery"],
                row["per_shot"], row["moving"]))
    lines += [
        "};",
        "struct Unity302AimBinding { std::uint16_t item; std::uint8_t code; bool quick; };",
        "inline constexpr Unity302AimBinding kUnity302AimBindings[] = {",
    ]
    for row in aim_bindings:
        lines.append("    {%d,%d,%s}," % (
            row["item"], row["code"], c_bool(row.get("quick", False))))
    lines += [
        "};",
        "inline constexpr std::uint16_t kUnity302LongRangeWeapons[] = {"
        + ",".join(str(v) for v in long_range) + "};",
        f"inline constexpr std::size_t kUnity302ReloadRuleCount = {len(reload_rules)};",
        "inline constexpr SourceReloadRule kUnity302ReloadRules[] = {",
    ]
    for row in reload_rules:
        lines.append("    {%d,%d,%d,%d,%.2ff,%.2ff,%d}," % (
            row["weapon"], row["ammo"], row["capacity"], row["family"],
            row["seconds"], row["fast_seconds"], row["fast_var19"]))
    lines += [
        "};",
        "struct Unity302DynamicCapacity {",
        "    std::uint16_t weapon, ammo;",
        "    std::uint8_t belt_variable, belt_value;",
        "    std::uint16_t capacity;",
        "};",
        "inline constexpr Unity302DynamicCapacity kUnity302DynamicCapacities[] = {",
    ]
    for row in dynamic:
        lines.append("    {%d,%d,%d,%d,%d}," % (
            row["weapon"], row["ammo"], row["belt_variable"],
            row["belt_value"], row["capacity"]))
    lines += [
        "};",
        f"inline constexpr std::size_t kUnity302AttachmentRuleCount = {len(attachments)};",
        "inline constexpr SourceAttachmentRule kUnity302AttachmentRules[] = {",
    ]
    for row in attachments:
        lines.append("    {%d,%d,%d,%d,%s}," % (
            row["item"], row["weapon"], row["variable"], row["value"],
            c_bool(row["quick"])))
    lines += [
        "};",
        "struct Unity302SoundRow {",
        "    std::uint16_t item;",
        "    const char* unsuppressed[4];",
        "    std::uint8_t unsuppressed_count;",
        "    const char* suppressed[4];",
        "    std::uint8_t suppressed_count;",
        "    std::uint8_t silencer_mode;",
        "};",
        "inline constexpr Unity302SoundRow kUnity302SoundRows[] = {",
    ]
    for row in sounds:
        unsup = row["unsuppressed"]
        supp = row["suppressed"]
        if len(unsup) > 4 or len(supp) > 4:
            raise SystemExit(f"Too many sound names for item {row['item']}")
        unsup_c = [f'"{n}"' for n in unsup] + ["nullptr"] * (4 - len(unsup))
        supp_c = [f'"{n}"' for n in supp] + ["nullptr"] * (4 - len(supp))
        lines.append("    {%d, {%s}, %d, {%s}, %d, %d}," % (
            row["item"], ", ".join(unsup_c), len(unsup),
            ", ".join(supp_c), len(supp), row["silencer_mode"]))
    lines += [
        "};",
        "",
        "constexpr const SourceFirearmStats* unity_302_firearm_stats(",
        "        std::uint16_t item) noexcept {",
        "    for (const auto& row : kUnity302FirearmStats)",
        "        if (row.item == item) return &row;",
        "    return nullptr;",
        "}",
        "constexpr const SourceBallisticsRow* unity_302_ballistics(",
        "        std::uint16_t item, std::uint16_t ammo = 0) noexcept {",
        "    for (const auto& row : kUnity302Ballistics)",
        "        if (row.item == item && row.ammo == ammo) return &row;",
        "    if (ammo != 0)",
        "        for (const auto& row : kUnity302Ballistics)",
        "            if (row.item == item && row.ammo == 0) return &row;",
        "    return nullptr;",
        "}",
        "constexpr std::uint8_t unity_302_scope_headshot_bonus(",
        "        std::uint16_t item, std::uint8_t scope_var,",
        "        std::uint8_t silencer_var) noexcept {",
        "    for (const auto& row : kUnity302ScopeBonuses) {",
        "        if (row.item != item) continue;",
        "        if (row.variable == 17 && row.value == scope_var)",
        "            return row.bonus_percent;",
        "        if (row.variable == 18 && row.value == silencer_var)",
        "            return row.bonus_percent;",
        "        if (row.variable == 0 && row.value == 0)",
        "            return row.bonus_percent;",
        "    }",
        "    return 0;",
        "}",
        "constexpr const Unity302AimRow* unity_302_aim_row(",
        "        std::uint8_t code) noexcept {",
        "    for (const auto& row : kUnity302AimRows)",
        "        if (row.code == code) return &row;",
        "    return nullptr;",
        "}",
        "constexpr const Unity302AimBinding* unity_302_aim_binding(",
        "        std::uint16_t item) noexcept {",
        "    for (const auto& row : kUnity302AimBindings)",
        "        if (row.item == item) return &row;",
        "    return nullptr;",
        "}",
        "constexpr bool unity_302_long_range_weapon(std::uint16_t item,",
        "        bool quick) noexcept {",
        "    if (quick) return false;",
        "    for (const auto* p = kUnity302LongRangeWeapons;",
        "         p != kUnity302LongRangeWeapons +",
        "              sizeof(kUnity302LongRangeWeapons) / sizeof(kUnity302LongRangeWeapons[0]);",
        "         ++p)",
        "        if (*p == item) return true;",
        "    return false;",
        "}",
        "constexpr const SourceReloadRule* unity_302_reload_rule(",
        "        std::uint16_t weapon, std::uint16_t ammo) noexcept {",
        "    for (const auto& row : kUnity302ReloadRules)",
        "        if (row.weapon == weapon && row.ammo == ammo) return &row;",
        "    return nullptr;",
        "}",
        "constexpr std::uint16_t unity_302_reload_capacity(",
        "        const SourceReloadRule& rule, std::uint8_t belt_var19) noexcept {",
        "    for (const auto& row : kUnity302DynamicCapacities)",
        "        if (row.weapon == rule.weapon && row.ammo == rule.ammo &&",
        "            row.belt_variable == 19 && belt_var19 == row.belt_value)",
        "            return row.capacity;",
        "    return rule.capacity;",
        "}",
        "constexpr std::uint16_t unity_302_reload_max_capacity(",
        "        const SourceReloadRule& rule) noexcept {",
        "    std::uint16_t result = rule.capacity;",
        "    for (const auto& row : kUnity302DynamicCapacities)",
        "        if (row.weapon == rule.weapon && row.ammo == rule.ammo &&",
        "            row.capacity > result)",
        "            result = row.capacity;",
        "    return result;",
        "}",
        "constexpr const SourceAttachmentRule* unity_302_attachment_rule(",
        "        std::uint16_t attachment, std::uint16_t weapon, bool quick) noexcept {",
        "    for (const auto& row : kUnity302AttachmentRules)",
        "        if (row.item == attachment && row.weapon == weapon && row.quick == quick)",
        "            return &row;",
        "    return nullptr;",
        "}",
        "constexpr std::uint16_t unity_302_attached_item(std::uint16_t weapon,",
        "        bool quick, std::uint8_t variable, std::uint8_t value) noexcept {",
        "    if (!value) return 0;",
        "    for (const auto& row : kUnity302AttachmentRules)",
        "        if (row.weapon == weapon && row.quick == quick &&",
        "            row.variable == variable && row.value == value)",
        "            return row.item;",
        "    return 0;",
        "}",
        "constexpr const char* unity_302_firearm_sound_name(std::uint16_t item,",
        "        std::uint8_t silencer, std::uint32_t draw) noexcept {",
        "    for (const auto& row : kUnity302SoundRows) {",
        "        if (row.item != item) continue;",
        "        bool suppressed = false;",
        "        bool unsuppressed = true;",
        "        switch (row.silencer_mode) {",
        "        case 1: suppressed = silencer != 0 && silencer != 9 && silencer != 10;",
        "                unsuppressed = !suppressed; break;",
        "        case 2: suppressed = silencer == 2 || silencer == 5;",
        "                unsuppressed = silencer == 0 || silencer == 9 || silencer == 10;",
        "                break;",
        "        case 3: suppressed = silencer == 5;",
        "                unsuppressed = silencer == 0 || silencer == 9 || silencer == 10;",
        "                break;",
        "        case 4: suppressed = silencer == 12; unsuppressed = !suppressed; break;",
        "        case 5: suppressed = silencer == 4 || silencer == 5;",
        "                unsuppressed = silencer == 0 || silencer == 9 || silencer == 10;",
        "                break;",
        "        case 6: suppressed = silencer == 5 || silencer == 11;",
        "                unsuppressed = silencer == 0 || silencer == 9 || silencer == 10;",
        "                break;",
        "        case 7: suppressed = silencer == 1 || silencer == 5;",
        "                unsuppressed = silencer == 0 || silencer == 9 || silencer == 10;",
        "                break;",
        "        case 8: suppressed = silencer == 5 || (silencer >= 7 && silencer != 9 && silencer != 10);",
        "                unsuppressed = silencer == 0 || silencer == 9 || silencer == 10;",
        "                break;",
        "        case 9: suppressed = silencer == 1; unsuppressed = silencer == 0;",
        "                break;",
        "        default: break;",
        "        }",
        "        if (suppressed)",
        "            return row.suppressed_count ? row.suppressed[draw % row.suppressed_count] : nullptr;",
        "        if (unsuppressed)",
        "            return row.unsuppressed_count ? row.unsuppressed[draw % row.unsuppressed_count] : nullptr;",
        "        return nullptr;",
        "    }",
        "    return nullptr;",
        "}",
        "} // namespace minidayz::items",
        "",
    ]
    output = "\n".join(lines)
    import sys
    if len(sys.argv) > 1 and sys.argv[1] == "--check":
        if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != output:
            raise SystemExit("unity_302_weapon_catalog.hpp is out of date")
        return
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(output, encoding="utf-8")
    print(f"Generated {len(firearms)} Unity 3.0.2 firearm rows, "
          f"{len(ballistics)} ballistics rows, {len(scopes)} scope rows, "
          f"{len(reload_rules)} reload rows and {len(attachments)} attachment rows")


if __name__ == "__main__":
    main()
