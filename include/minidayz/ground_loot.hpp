#pragma once

#include "minidayz/inventory.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Native bounded snapshot capacity, not an original gameplay loot cap.
// Initial source house creation may place more than 64 independent drops.
inline constexpr std::size_t kMaximumGroundLootItems = 512;

class EquipmentSystem;

struct GroundLootEntry {
    GroundItem item{};
    float x{};
    float y{};
};

// Optional live-world access check. Plain inventory callers have no walls.
struct GroundLootAccess {
    const void* context{};
    bool (*can_reach)(const void*, const GroundLootEntry&) noexcept {};

    bool allows(const GroundLootEntry& entry) const noexcept {
        return !can_reach || can_reach(context, entry);
    }
};

struct GroundLootSnapshot {
    std::array<GroundLootEntry, kMaximumGroundLootItems> entries{};
    std::uint16_t count{};
};

class GroundLootSystem {
public:
    bool can_add(const GroundItem& item, float x, float y) const noexcept;
    bool add(const GroundItem& item, float x, float y) noexcept;
    // A caller must first evaluate the exact original Construct event guards.
    // This method handles only the verified weighted Spawn_drop choice.
    bool spawn_verified_source_choice(std::size_t source_record,
                                      std::uint32_t random_draw,
                                      float x, float y) noexcept;
    // The active world must prove both the original location marker and
    // the complete source LOOT Respawn event guards before spawning.
    bool spawn_source_choice_guarded(
        std::size_t source_record, std::uint32_t random_draw,
        float x, float y, const struct SourceLootGuardContext& guards) noexcept;
    bool drop_from_inventory(InventorySystem& inventory, std::size_t slot,
                             std::uint16_t amount, float x, float y) noexcept;
    bool pickup_at(InventorySystem& inventory, std::size_t index,
                   float x, float y, float radius) noexcept;
    bool pickup_nearest(InventorySystem& inventory, float x, float y,
                        float radius) noexcept;

    bool equip_or_pickup_at(InventorySystem& inventory, EquipmentSystem& equipment,
                            std::size_t index, float x, float y, float radius,
                            GroundLootAccess access = {}) noexcept;
    bool equip_or_pickup_nearest(InventorySystem& inventory, EquipmentSystem& equipment,
                                 float x, float y, float radius,
                                 GroundLootAccess access = {}) noexcept;

    const GroundLootEntry* nearest(float x, float y, float radius,
                                   GroundLootAccess access = {}) const noexcept;
    const GroundLootEntry* entry(std::size_t index) const noexcept;
    std::size_t count() const noexcept { return count_; }

    GroundLootSnapshot snapshot() const noexcept;
    bool restore(const GroundLootSnapshot& saved) noexcept;
    void clear() noexcept { entries_ = {}; count_ = 0; }

private:
    bool reachable(std::size_t index, float x, float y, float radius) const noexcept;
    void finish_pickup(std::size_t index, const GroundItem& replacement) noexcept;
    std::array<GroundLootEntry, kMaximumGroundLootItems> entries_{};
    std::size_t count_{};
};

} // namespace minidayz::items
