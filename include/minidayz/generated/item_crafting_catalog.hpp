#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
struct SourceCraftIngredient { std::uint16_t item_id; std::uint16_t count; };
struct SourceCraftRecipe {
    std::uint16_t result_id;
    std::uint16_t result_count;
    const char* result_name;
    const char* original_guide;
    std::array<SourceCraftIngredient, 2> ingredients;
    bool result_in_inventory;
    bool preserve_second_ingredient;
    bool selected_stack_only;
    float delay_seconds;
    std::uint16_t source_ground_object;
};
inline constexpr std::size_t kSourceCraftRecipeCount = 16;
inline constexpr SourceCraftRecipe kSourceCraftRecipes[] = {
    {163, 1, "Improvised Bow", "Ashwood stick + rope = bow", {{{37, 1}, {41, 1}}}, false, false, false, 5.00f, 0},
    {454, 1, "Improvised Sling Bag", "Rope + Burlap sack = improvised bag (3 slots)", {{{41, 1}, {40, 1}}}, false, false, false, 5.00f, 0},
    {455, 1, "Improvised Backpack", "Improvised bag + 3 wooden sticks = improvised backpack (5 slots)", {{{454, 1}, {38, 3}}}, false, false, false, 5.00f, 0},
    {23, 1, "Campfire Kit", "Wood piles + rags/wooden sticks/papers = fireplace kit", {{{50, 1}, {26, 1}}}, true, false, false, 3.00f, 0},
    {23, 1, "Campfire Kit", "Wood piles + rags/wooden sticks/papers = fireplace kit", {{{50, 1}, {38, 1}}}, true, false, false, 3.00f, 0},
    {23, 1, "Campfire Kit", "Wood piles + rags/wooden sticks/papers = fireplace kit", {{{50, 1}, {49, 1}}}, true, false, false, 3.00f, 0},
    {51, 1, "Crafted Arrow / Hunting Knife", "Wooden sticks + any knife = arrows", {{{38, 1}, {42, 1}}}, true, true, false, 5.00f, 0},
    {51, 1, "Crafted Arrow / Army Knife", "Wooden sticks + any knife = arrows", {{{38, 1}, {43, 1}}}, true, true, false, 5.00f, 0},
    {51, 1, "Crafted Arrow / Butcher Knife", "Wooden sticks + any knife = arrows", {{{38, 1}, {44, 1}}}, true, true, false, 5.00f, 0},
    {41, 1, "Rope / Rags x3", "item_activate2: selected Rags stack >= 3 -> Rope", {{{26, 3}, {0, 0}}}, true, false, true, 0.00f, 0},
    {147, 1, "Laser AK Grip", "Crafting Reipe: Laser Sight + AK Grip", {{{124, 1}, {111, 1}}}, true, false, false, 0.00f, 0},
    {148, 1, "Laser Rail Grip", "Crafting Reipe: Laser Sight + Rail Grip", {{{124, 1}, {112, 1}}}, true, false, false, 0.00f, 0},
    {102, 1, "Molotov Cocktail", "Crafting Recipe: Whiskey + Flare", {{{25, 1}, {20, 1}}}, true, false, false, 0.00f, 0},
    {117, 1, "Canvas", "Crafting Recipe: 2 Burlap Sacks", {{{40, 2}, {0, 0}}}, false, false, false, 5.00f, 0},
    {127, 1, "Makeshift Suppressor", "Crafting Recipe: Water Bottle + Duct Tape", {{{54, 1}, {39, 1}}}, true, false, false, 5.00f, 0},
    {87, 1, "Simple Fishing Rod", "Original Craft_fishing_rod: Ashwood Stick + Rope", {{{37, 1}, {41, 1}}}, false, false, false, 4.00f, 837},
};
} // namespace minidayz::items
