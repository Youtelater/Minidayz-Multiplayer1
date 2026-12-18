#include "minidayz/ground_loot.hpp"
#include "minidayz/loot_source.hpp"
#include "minidayz/generated/original_initial_building_loot.hpp"

#include <cmath>

namespace minidayz::items {
namespace {

bool valid_ground_item(const GroundItem& item) noexcept {
    return item.item_id != 0 && item.count != 0 &&
        source_item_exists(item.item_id) &&
        (item.condition == kUseSourceItemCondition || item.condition <= 100) &&
        item.fractional_loss < 100 &&
        (item.fractional_loss == 0 ||
         (item.condition != 0 && item.condition != kUseSourceItemCondition)) &&
        item.count <= source_max_stack(item.item_id) &&
        valid_stored_weapon_state(item.weapon,item.item_id,item.count);
}

} // namespace

bool GroundLootSystem::can_add(const GroundItem& item, float x, float y) const noexcept {
    return count_ < entries_.size() && valid_ground_item(item) &&
        std::isfinite(x) && std::isfinite(y);
}

bool GroundLootSystem::add(const GroundItem& item, float x, float y) noexcept {
    if (!can_add(item, x, y)) return false;
    entries_[count_++] = {item, x, y};
    return true;
}

bool GroundLootSystem::spawn_verified_source_choice(
    std::size_t source_record, std::uint32_t random_draw,
    float x, float y) noexcept {
    std::uint16_t selected = 0;
    if (!source_loot_choose_from_draw(source_record, random_draw, selected) ||
        selected == kSourceUnspawnableItem)
        return false;
    // No source event is dispatched here: the caller must verify the
    // category, marker, and conditional ancestry before invoking this.
    return add({selected, 1, kUseSourceItemCondition}, x, y);
}

bool GroundLootSystem::spawn_source_choice_guarded(
    std::size_t source_record, std::uint32_t random_draw,
    float x, float y, const SourceLootGuardContext& guards) noexcept {
    if (!source_loot_dispatch_guarded(source_record, guards)) return false;
    return spawn_verified_source_choice(source_record, random_draw, x, y);
}

bool GroundLootSystem::drop_from_inventory(
    InventorySystem& inventory, std::size_t slot, std::uint16_t amount,
    float x, float y) noexcept {
    if (count_ >= entries_.size() || !std::isfinite(x) || !std::isfinite(y))
        return false;
    GroundItem dropped{};
    if (!inventory.drop(slot, amount, dropped)) return false;
    entries_[count_++] = {dropped, x, y};
    return true;
}

const GroundLootEntry* GroundLootSystem::nearest(
    float x, float y, float radius, GroundLootAccess access) const noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(radius) || radius < 0.0f) return nullptr;
    const float radius_squared = radius * radius;
    float best_squared = radius_squared;
    const GroundLootEntry* best = nullptr;
    for (std::size_t i = 0; i < count_; ++i) {
        const float dx = entries_[i].x - x;
        const float dy = entries_[i].y - y;
        const float distance_squared = dx * dx + dy * dy;
        if (distance_squared <= best_squared && access.allows(entries_[i])) {
            best_squared = distance_squared;
            best = &entries_[i];
        }
    }
    return best;
}

bool GroundLootSystem::pickup_nearest(
    InventorySystem& inventory, float x, float y, float radius) noexcept {
    const auto* entry = nearest(x, y, radius);
    return entry && pickup_at(inventory, static_cast<std::size_t>(entry - entries_.data()),
                              x, y, radius);
}

bool GroundLootSystem::reachable(std::size_t index, float x, float y,
                                 float radius) const noexcept {
    return index < count_ && std::isfinite(x) && std::isfinite(y) &&
        std::isfinite(radius) && radius >= 0.0f &&
        std::hypot(entries_[index].x - x, entries_[index].y - y) <= radius;
}

void GroundLootSystem::finish_pickup(std::size_t index,
                                     const GroundItem& replacement) noexcept {
    if (!replacement.empty()) {
        entries_[index].item = replacement;
        return;
    }
    for (std::size_t i = index + 1; i < count_; ++i)
        entries_[i-1] = entries_[i];
    entries_[--count_] = {};
}

bool GroundLootSystem::pickup_at(InventorySystem& inventory, std::size_t index,
                                float x, float y, float radius) noexcept {
    if (!reachable(index, x, y, radius)) return false;
    auto item = entries_[index].item;
    if (!inventory.pickup(item)) return false;
    finish_pickup(index, item);
    return true;
}

const GroundLootEntry* GroundLootSystem::entry(std::size_t index) const noexcept {
    return index < count_ ? &entries_[index] : nullptr;
}

std::size_t GroundLootSystem::remove_matching(
    std::uint16_t item_id, std::uint16_t count, float x, float y) noexcept {
    std::size_t kept = 0;
    std::size_t removed = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        const auto& e = entries_[i];
        if (e.item.item_id == item_id && e.item.count == count &&
            std::fabs(e.x - x) < 0.01f && std::fabs(e.y - y) < 0.01f) {
            ++removed;
            continue;
        }
        if (kept != i) entries_[kept] = e;
        ++kept;
    }
    for (std::size_t i = kept; i < count_; ++i) entries_[i] = {};
    count_ = kept;
    return removed;
}

GroundLootSnapshot GroundLootSystem::snapshot() const noexcept {
    GroundLootSnapshot result{};
    result.count = static_cast<std::uint16_t>(count_);
    for (std::size_t i = 0; i < count_; ++i) result.entries[i] = entries_[i];
    return result;
}

bool GroundLootSystem::restore(const GroundLootSnapshot& saved) noexcept {
    if (saved.count > saved.entries.size()) return false;
    for (std::size_t i = 0; i < saved.count; ++i) {
        const auto& entry = saved.entries[i];
        if (!valid_ground_item(entry.item) || !std::isfinite(entry.x) ||
            !std::isfinite(entry.y)) return false;
    }
    for (std::size_t i = saved.count; i < saved.entries.size(); ++i)
        if (!saved.entries[i].item.empty() || !saved.entries[i].item.weapon.empty()) return false;
    entries_ = saved.entries;
    count_ = saved.count;
    return true;
}

} // namespace minidayz::items
