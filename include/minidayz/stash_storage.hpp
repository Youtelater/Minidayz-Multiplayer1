#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/tent_storage.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Original repository-root item 461: Supplies Stash, six storage cells.
// Native maximum number of independently deployed stashes is a bounded
// memory safety limit, NOT an original Construct gameplay rule.
inline constexpr std::uint16_t kOriginalSuppliesStashItemId = 461;
inline constexpr std::size_t kSourceSuppliesStashSlots = 6;
inline constexpr std::size_t kNativeMaximumStashes = 8;

template<class Slot> struct BasicDeployedStash {
    float x{},y{};
    std::uint8_t condition{100};
    std::array<Slot,kSourceSuppliesStashSlots> items{};
    BasicDeployedStash() noexcept=default;
    template<class Other> BasicDeployedStash(const BasicDeployedStash<Other>& b) noexcept { *this=b; }
    template<class Other> BasicDeployedStash& operator=(const BasicDeployedStash<Other>& b) noexcept {
        x=b.x;y=b.y;condition=b.condition;
        for(std::size_t i=0;i<items.size();++i)items[i]=static_cast<Slot>(b.items[i]);
        return *this;
    }
};
using DeployedStash=BasicDeployedStash<InventorySlot>;
using LegacyDeployedStash=BasicDeployedStash<LegacyInventorySlot>;
template<class Entry> struct BasicStashStorageSnapshot {
    std::array<Entry,kNativeMaximumStashes> stashes{};
    std::uint16_t count{};
    BasicStashStorageSnapshot() noexcept=default;
    template<class Other> BasicStashStorageSnapshot(const BasicStashStorageSnapshot<Other>& b) noexcept { *this=b; }
    template<class Other> BasicStashStorageSnapshot& operator=(const BasicStashStorageSnapshot<Other>& b) noexcept {
        for(std::size_t i=0;i<stashes.size();++i)stashes[i]=b.stashes[i];
        count=b.count;return *this;
    }
};
using StashStorageSnapshot=BasicStashStorageSnapshot<DeployedStash>;
using LegacyStashStorageSnapshot=BasicStashStorageSnapshot<LegacyDeployedStash>;

class StashStorageSystem {
public:
    bool deploy_from_inventory_checked(
        InventorySystem& inventory, std::size_t inventory_slot,
        float x, float y, TentPlacementBlocked blocked, void* context,
        float clearance_radius = 8.0f) noexcept;
    bool store_from_inventory(InventorySystem& inventory,
                              std::size_t inventory_slot,
                              std::size_t stash_index) noexcept;
    bool take_to_inventory(InventorySystem& inventory,
                           std::size_t stash_index,
                           std::size_t stash_slot) noexcept;
    std::size_t nearest(float x, float y, float radius) const noexcept;
    const DeployedStash* stash(std::size_t index) const noexcept;
    std::size_t count() const noexcept { return count_; }
    StashStorageSnapshot snapshot() const noexcept;
    bool restore(const StashStorageSnapshot& saved) noexcept;
    void clear() noexcept { stashes_ = {}; count_ = 0; }

private:
    std::array<DeployedStash, kNativeMaximumStashes> stashes_{};
    std::size_t count_{};
};

} // namespace minidayz::items
