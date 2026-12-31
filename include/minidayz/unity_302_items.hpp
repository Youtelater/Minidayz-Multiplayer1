#pragma once
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 decoded item additions for old-base accessories.
// Names come from textassets/l_eng_items.xml and descriptions from
// textassets/l_eng_new.xml. Sprite objects come from the Unity item drop
// branches (189,112 selector -> action 94 create object). The old base has
// no item_catalog rows for these IDs because the generated catalogs rebuild
// from the original 405-row XML; runtime lookup falls back to this table.
struct Unity302ItemAddition {
    std::uint16_t item_id;
    const char* name;
    const char* description;
    std::uint16_t sprite_object;
    std::uint16_t sprite_frame;
};
inline constexpr std::size_t kUnity302ItemAdditionCount = 13;
inline constexpr Unity302ItemAddition kUnity302ItemAdditions[] = {
    {1398, "Wool Gloves", "Ignores the penalty for looting corpses\nHeat +3", 1898, 0},
    {1400, "Combat Boots", "Heat +2\nMovement speed +15%", 1900, 0},
    {1401, "Rain Boots", "Ignores swamp slowdown\nHeat +2\nMovement speed +5%", 1901, 0},
    {1402, "Canned Yellow Peaches", "Food +15\nWater +20\n", 1902, 0},
    {1403, "Canned Spaghetti", "Food +25\nWater +10\n", 1903, 0},
    {1404, "Unknown Can", "Food +0 to 40\nWater +0 to 20\nHealth -0 to 20\n", 1904, 0},
    {1405, "Canned Crab Meat", "Food +15\nWater +10\n", 1905, 0},
    {1411, "Surgical Gloves", "Ignores the penalty for looting corpses\n", 1092, 1},
    {1412, "Hiking Boots", "Heat +1\nMovement speed +5%\n", 1108, 1},
    {1413, "Work Boots", "Heat +2\nMelee block chance +5%\n", 1109, 1},
    {1414, "Winter Boots", "Heat +3\nMovement speed +10%", 1128, 1},
    {1415, "Service Gloves", "Ignores the penalty for looting corpses\nHeat +1\nMelee block chance +5%", 1129, 1},
    {1416, "Padded Gloves", "Ignores the penalty for looting corpses\nHeat +2\nMelee crit chance +5%\n", 1364, 1},
};
constexpr const Unity302ItemAddition* unity_302_item(std::uint16_t item_id) noexcept {
    for (const auto& row : kUnity302ItemAdditions)
        if (row.item_id == item_id) return &row;
    return nullptr;
}
} // namespace minidayz::items
