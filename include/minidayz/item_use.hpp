#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/player.hpp"
#include "minidayz/item_use_runtime.hpp"

#include <cstdint>

namespace minidayz::items {

struct ItemUseEffect {
    float hunger{};
    float thirst{};
    float health{};
    float temperature{};
};

// These flags represent the evaluated original Construct perk conditions.
// The perk progression system supplies them; item-use code does not guess levels.
struct ItemUsePerks {
    bool hamster_active{};
    bool camel_active{};
};

bool source_item_use_effect(std::uint16_t item_id, bool secondary,
                            ItemUseEffect& effect) noexcept;
bool source_item_use_effect(std::uint16_t item_id, bool secondary,
                            const ItemUsePerks& perks,
                            ItemUseEffect& effect) noexcept;

// Apply an already verified source stat effect without consuming a second item.
bool apply_source_item_use_effect(std::uint16_t item_id,bool secondary,
                                  PlayerSystem& player,const PlayerRules& rules,
                                  const ItemUsePerks& perks) noexcept;

bool is_ammo_box(std::uint16_t item_id) noexcept;
std::uint16_t ammo_box_rounds(const InventorySlot& box) noexcept;
bool can_pack_ammo_type(std::uint16_t ammo_id, std::uint16_t box_id) noexcept;
bool pack_ammo_into_box(InventorySystem& inventory, std::size_t ammo_slot,
                        std::size_t box_slot) noexcept;

// Executes the original Use (A) or Use2 (X) stat deltas for one inventory
// item. Items without a translated source activation effect are not consumed.
bool use_item_from_inventory(InventorySystem& inventory,
                             std::size_t inventory_slot,
                             PlayerSystem& player,
                             const PlayerRules& rules,
                             bool secondary = false,
                             const ItemUsePerks& perks = {},
                             ItemUseRuntime* delayed = nullptr) noexcept;

} // namespace minidayz::items
