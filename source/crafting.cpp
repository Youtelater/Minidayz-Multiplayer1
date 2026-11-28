#include "minidayz/crafting.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

const SourceCraftRecipe* source_craft_recipe(std::size_t index) noexcept {
    return index < kSourceCraftRecipeCount ? &kSourceCraftRecipes[index] : nullptr;
}

namespace {

// Apply the recipe to a copy of the inventory. The caller commits it only
// after any ground output has been accepted.
bool prepare_craft(InventorySystem& inventory,
                   const SourceCraftRecipe& recipe) noexcept {
    if (recipe.selected_stack_only) {
        // Original item_activate2 checks the SELECTED Rags stack, rather
        // than summing separate stacks. This crafting panel chooses the
        // first eligible selected-stack equivalent; the source-validated
        // secondary item action remains available from inventory Use2.
        const auto ingredient = recipe.ingredients[0];
        if (ingredient.count == 0 || recipe.ingredients[1].count != 0 ||
            !recipe.result_in_inventory ||
            recipe.preserve_second_ingredient) return false;
        for (std::size_t i = 0; i < inventory.capacity(); ++i) {
            const auto* slot = inventory.slot(i);
            if (!slot || slot->item_id != ingredient.item_id ||
                slot->count < ingredient.count) continue;
            auto candidate = inventory;
            if (candidate.remove(i, ingredient.count) &&
                candidate.add(recipe.result_id, recipe.result_count)) {
                inventory = candidate;
                return true;
            }
        }
        return false;
    }

    for (const auto& ingredient : recipe.ingredients) {
        if (ingredient.count != 0 &&
            inventory.count(ingredient.item_id) < ingredient.count)
            return false;
    }

    for (std::size_t part = 0; part < recipe.ingredients.size(); ++part) {
        if (part == 1 && recipe.preserve_second_ingredient) continue;
        const auto& ingredient = recipe.ingredients[part];
        std::uint16_t remaining = ingredient.count;
        for (std::size_t i = 0; i < inventory.capacity() && remaining != 0; ++i) {
            const auto* slot = inventory.slot(i);
            if (!slot || slot->empty() || slot->item_id != ingredient.item_id)
                continue;
            const std::uint16_t consumed = std::min(remaining, slot->count);
            if (!inventory.remove(i, consumed)) return false;
            remaining = static_cast<std::uint16_t>(remaining - consumed);
        }
        if (remaining != 0) return false;
    }
    return !recipe.result_in_inventory ||
        inventory.add(recipe.result_id, recipe.result_count);
}

GroundLootEntry craft_ground_output(const SourceCraftRecipe& recipe,
                                    float x, float y) noexcept {
    // The fishing rod uses its own placement and starts at full condition.
    if (recipe.source_ground_object == 837)
        return {{recipe.result_id, recipe.result_count, 100}, x, y + 10.0f};
    return {{recipe.result_id, recipe.result_count, kUseSourceItemCondition}, x, y};
}

} // namespace

bool craft_from_inventory(InventorySystem& inventory,
                          GroundLootSystem& ground,
                          float player_x, float player_y,
                          std::size_t recipe_index) noexcept {
    const auto* recipe = source_craft_recipe(recipe_index);
    if (!recipe || !source_item_exists(recipe->result_id)) return false;
    auto candidate = inventory;
    if (!prepare_craft(candidate, *recipe)) return false;
    if (!recipe->result_in_inventory) {
        const auto output = craft_ground_output(*recipe, player_x, player_y);
        if (!ground.add(output.item, output.x, output.y)) return false;
    }
    inventory = candidate;
    return true;
}

bool can_craft_from_inventory(const InventorySystem& inventory,
                              const GroundLootSystem& ground,
                              float player_x, float player_y,
                              std::size_t recipe_index) noexcept {
    const auto* recipe = source_craft_recipe(recipe_index);
    if (!recipe || !source_item_exists(recipe->result_id)) return false;
    if (!recipe->result_in_inventory) {
        const auto output = craft_ground_output(*recipe, player_x, player_y);
        if (!ground.can_add(output.item, output.x, output.y)) return false;
    }
    auto candidate = inventory;
    return prepare_craft(candidate, *recipe);
}

} // namespace minidayz::items
