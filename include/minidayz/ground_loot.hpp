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

template<class Item> struct BasicGroundLootEntry {
    Item item{};
    float x{},y{};
    BasicGroundLootEntry() noexcept=default;
    BasicGroundLootEntry(Item value,float px,float py) noexcept:item(value),x(px),y(py){}
    template<class Other> BasicGroundLootEntry(const BasicGroundLootEntry<Other>& b) noexcept
        :item(static_cast<Item>(b.item)),x(b.x),y(b.y){}
    template<class Other> BasicGroundLootEntry& operator=(const BasicGroundLootEntry<Other>& b) noexcept {
        item=static_cast<Item>(b.item);x=b.x;y=b.y;return *this;
    }
};
using GroundLootEntry=BasicGroundLootEntry<GroundItem>;
using LegacyGroundLootEntry=BasicGroundLootEntry<LegacyGroundItem>;
static_assert(sizeof(LegacyGroundLootEntry)==16);

// Optional live-world access check. Plain inventory callers have no walls.
struct GroundLootAccess {
    const void* context{};
    bool (*can_reach)(const void*, const GroundLootEntry&) noexcept {};

    bool allows(const GroundLootEntry& entry) const noexcept {
        return !can_reach || can_reach(context, entry);
    }
};

template<class Entry> struct BasicGroundLootSnapshot {
    std::array<Entry,kMaximumGroundLootItems> entries{};
    std::uint16_t count{};
    BasicGroundLootSnapshot() noexcept=default;
    template<class Other> BasicGroundLootSnapshot(const BasicGroundLootSnapshot<Other>& b) noexcept { *this=b; }
    template<class Other> BasicGroundLootSnapshot& operator=(const BasicGroundLootSnapshot<Other>& b) noexcept {
        for(std::size_t i=0;i<entries.size();++i)entries[i]=b.entries[i];
        count=b.count;return *this;
    }
};
using GroundLootSnapshot=BasicGroundLootSnapshot<GroundLootEntry>;
using LegacyGroundLootSnapshot=BasicGroundLootSnapshot<LegacyGroundLootEntry>;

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
    // Remove entries matching an item identity and exact ground position.
    std::size_t remove_matching(std::uint16_t item_id, std::uint16_t count,
                                float x, float y) noexcept;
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
