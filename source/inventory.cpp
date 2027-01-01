#include "minidayz/inventory.hpp"
#include "minidayz/item_repair.hpp"
#include "minidayz/satchel_source.hpp"

#include <algorithm>
#include "minidayz/generated/item_catalog.hpp"
#include "minidayz/generated/item_source_catalog.hpp"
#include "minidayz/unity_302_items.hpp"
#include "minidayz/generated/item_sprite_catalog.hpp"
#include "minidayz/generated/item_condition_catalog.hpp"
#include "minidayz/source_wear.hpp"
#include "minidayz/generated/backpack_capacity_catalog.hpp"

#include <limits>

namespace minidayz::items {
namespace {

bool valid_item(std::uint16_t item_id) noexcept {
    if (item_id == 0) return false;
    std::size_t first = 0;
    std::size_t last = kItemDefinitionCount;
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        const auto candidate = kItemDefinitions[middle].id;
        if (candidate < item_id) first = middle + 1;
        else last = middle;
    }
    return first < kItemDefinitionCount &&
           kItemDefinitions[first].id == item_id &&
           kItemDefinitions[first].name[0] != '\0';
}

} // namespace

bool source_item_exists(std::uint16_t item_id) noexcept {
    return valid_item(item_id) || unity_302_item(item_id) != nullptr;
}

const char* source_item_name(std::uint16_t item_id) noexcept {
    if (const auto* addition = unity_302_item(item_id))
        return addition->name;
    if (!valid_item(item_id)) return nullptr;
    std::size_t first = 0;
    std::size_t last = kItemDefinitionCount;
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        if (kItemDefinitions[middle].id < item_id) first = middle + 1;
        else last = middle;
    }
    return first < kItemDefinitionCount &&
           kItemDefinitions[first].id == item_id
        ? kItemDefinitions[first].name : nullptr;
}

std::uint8_t source_default_condition(std::uint16_t item_id) noexcept {
    // Map instance 1372 (UID 790) starts with variable1=0. Spawn_drop
    // may supply -1 for an unfilled good filter; native zero is the
    // equivalent non-drinkable charge. Explicit collected charge is 100.
    if(item_id==759 || item_id==760)return 0;
    std::size_t first = 0;
    std::size_t last = kSourceItemConditionCount;
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        if (kSourceItemConditions[middle].item_id < item_id) first = middle + 1;
        else last = middle;
    }
    if (first >= kSourceItemConditionCount ||
        kSourceItemConditions[first].item_id != item_id)
        return 100;
    return kSourceItemConditions[first].condition;
}

std::uint16_t source_max_stack(std::uint16_t item_id, bool perk_cybb) noexcept {
    return perk_cybb ? std::numeric_limits<std::uint16_t>::max()
                     : source_max_stack(item_id);
}

std::uint16_t source_construct_object(std::uint16_t item_id) noexcept {
    std::size_t first = 0;
    std::size_t last = kSourceItemDefinitionCount;
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        if (kSourceItemDefinitions[middle].id < item_id) first = middle + 1;
        else last = middle;
    }
    if (first == kSourceItemDefinitionCount ||
        kSourceItemDefinitions[first].id != item_id) {
        const auto* addition = unity_302_item(item_id);
        return addition ? addition->sprite_object : 65535;
    }
    return kSourceItemDefinitions[first].construct_object;
}

std::uint16_t source_sprite_object(std::uint16_t item_id) noexcept {
    std::size_t first = 0;
    std::size_t last = kItemSpriteDefinitionCount;
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        if (kItemSpriteDefinitions[middle].item_id < item_id) first = middle + 1;
        else last = middle;
    }
    if (first == kItemSpriteDefinitionCount ||
        kItemSpriteDefinitions[first].item_id != item_id) {
        const auto* addition = unity_302_item(item_id);
        return addition ? addition->sprite_object : 65535;
    }
    return kItemSpriteDefinitions[first].object;
}

bool is_backpack_item(std::uint16_t item_id) noexcept {
    // Exact backpack equipment IDs present in the original MDZItemTable.
    // Civilian Tent (456) and Supplies Stash (461) are not wearable packs.
    switch (item_id) {
        case 450: case 451: case 452: case 453: case 454: case 455:
        case 457: case 458: case 459: case 460: case 462:
        case 752: case 753: case 754:
            return true;
        default:
            if (const auto* addition = unity_302_item(item_id))
                return addition->backpack_extra_slots > 0;
            return false;
    }
}

std::size_t source_backpack_capacity(std::uint16_t item_id) noexcept {
    // Root l_eng_new.xml lists exact backpack storage sizes in a separate
    // description ID space. The generated catalog matches source item names
    // and preserves the original tutorial's +3/+5 improvised bag values.
    // Satchel-only exclusive slots are tracked but not counted as unrestricted
    // backpack slots until their original item-filter rules are implemented.
    std::size_t first = 0;
    std::size_t last = kSourceBackpackCapacityRowCount;
    while (first < last) {
        const auto mid = first + (last - first) / 2;
        if (kSourceBackpackCapacityRows[mid].item_id < item_id)
            first = mid + 1;
        else
            last = mid;
    }
    if (first == kSourceBackpackCapacityRowCount ||
        kSourceBackpackCapacityRows[first].item_id != item_id) {
        const auto* addition = unity_302_item(item_id);
        if (addition && addition->backpack_extra_slots > 0)
            return kInventorySlotCount + addition->backpack_extra_slots;
        return 0;
    }
    return kInventorySlotCount + kSourceBackpackCapacityRows[first].extra_slots;
}

std::uint16_t source_max_stack(std::uint16_t item_id) noexcept {
    // The item-ID groups and baseline limits are taken from the original
    // Check_stack_size Construct function in data.deobfuscated.js.
    switch (item_id) {
        case 11: case 14: case 15: case 16: case 101: case 854: case 855:
            return 50;
        case 18: case 5: case 6: case 7: case 26: case 32: case 33:
        case 29: case 45: case 46: case 710: case 718: case 143: case 777:
            return 3;
        case 20: case 27: case 38: case 73: case 74: case 114: case 118:
            return 5;
        case 138: case 13:
            return 40;
        case 12: case 69: case 100:
            return 60;
        case 24: case 120: case 105: case 106: case 51: case 52: case 728:
        case 794:
            return 10;
        case 17: case 758:
            return 30;
        case 58: case 104:
            return 80;
        default:
            return 1;
    }
}

bool InventorySystem::is_exclusive_satchel_slot(
    std::size_t slot_index) const noexcept {
    const auto& satchel = source_satchel_capacity(equipped_satchel_);
    if (satchel.exclusive == 0 || slot_index >= capacity_) return false;
    const auto backpack_capacity = equipped_backpack_ == 0
        ? kInventorySlotCount : source_backpack_capacity(equipped_backpack_);
    return slot_index >= backpack_capacity + satchel.unrestricted;
}

bool InventorySystem::clothing_slot_enabled(std::size_t index) const noexcept {
    if (index<3) return index<clothing_pockets_.jacket;
    if (index<6) return index-3<clothing_pockets_.pants;
    if (index<9) return index-6<clothing_pockets_.vest;
    if(source_storage_bound_ && index>=10 && index<kInventorySlotCount) return false;
    return true;
}

bool InventorySystem::slot_enabled(std::size_t index) const noexcept {
    return index<capacity_ && clothing_slot_enabled(index);
}

std::size_t InventorySystem::available_slots() const noexcept {
    std::size_t count=0;
    for(std::size_t i=0;i<capacity_;++i)if(slot_enabled(i))++count;
    return count;
}

bool InventorySystem::change_clothing_pockets(ClothingPockets pockets) noexcept {
    if (!clothing_storage_bound_) return true;
    auto next=*this;
    next.clothing_pockets_=pockets;
    for (std::size_t index=0;index<9;++index) {
        const auto item=slots_[index];
        if (item.empty() || !clothing_slot_enabled(index) ||
            next.clothing_slot_enabled(index)) continue;
        next.slots_[index]={};
        if (!next.add(item.item_id,item.count,0,item.condition,item.fractional_loss,item.weapon))
            return false;
    }
    *this=next;
    return true;
}

bool InventorySystem::slot_accepts(
    std::size_t slot_index, std::uint16_t item_id) const noexcept {
    if (!slot_enabled(slot_index)) return false;
    if (item_id == 0) return true;
    return !is_exclusive_satchel_slot(slot_index) ||
        source_satchel_exclusive_accepts(equipped_satchel_, item_id);
}

bool InventorySystem::set_capacity(std::size_t capacity) noexcept {
    // Capacity is a consequence of the equipped source backpack, not a
    // caller-selected upgrade. Keep this compatibility setter constrained
    // to the two states that can be produced by the original game.
    const std::size_t source_capacity = (equipped_backpack_ == 0
        ? kInventorySlotCount
        : source_backpack_capacity(equipped_backpack_)) +
        source_satchel_capacity(equipped_satchel_).unrestricted +
        source_satchel_capacity(equipped_satchel_).exclusive;
    if (capacity != source_capacity || capacity != capacity_)
        return false;
    return true;
}

bool InventorySystem::equip_bag_from_ground(GroundItem& item) noexcept {
    if (item.count != 1 || !is_backpack_item(item.item_id) ||
        item.fractional_loss >= 100) return false;
    const auto condition = item.condition == kUseSourceItemCondition
        ? source_default_condition(item.item_id) : item.condition;
    if ((!condition && item.fractional_loss) || condition > 100) return false;
    const InventorySlot incoming{item.item_id, item.count, condition, item.fractional_loss};
    const bool satchel = is_source_satchel(item.item_id);
    const auto outgoing = satchel ? equipped_satchel_ : equipped_backpack_;
    const GroundItem previous = outgoing ? GroundItem{outgoing, 1,
        satchel ? equipped_satchel_condition_ : equipped_backpack_condition_,
        satchel ? equipped_satchel_fractional_loss_ : equipped_backpack_fractional_loss_}
        : GroundItem{};
    const auto no_slot = slots_.size();
    if (!(satchel ? change_satchel(incoming, no_slot, true)
                  : change_backpack(incoming, no_slot, true))) return false;
    item = previous;
    return true;
}

bool InventorySystem::equip_backpack_from_slot(std::size_t index) noexcept {
    if (index >= capacity_) return false;
    if (is_source_satchel(slots_[index].item_id))
        return equip_satchel_from_slot(index);
    return change_backpack(slots_[index], index, false);
}

bool InventorySystem::change_backpack(
    const InventorySlot& item, std::size_t index, bool from_ground) noexcept {
    const std::size_t source_capacity = source_backpack_capacity(item.item_id) +
        source_satchel_capacity(equipped_satchel_).unrestricted +
        source_satchel_capacity(equipped_satchel_).exclusive;
    if (!is_backpack_item(item.item_id) || item.count != 1 || item.condition > 100 ||
        source_capacity < kInventorySlotCount ||
        source_capacity > kMaximumInventorySlotCount)
        return false;

    const std::uint16_t incoming = item.item_id;
    const std::uint8_t incoming_condition = item.condition;
    const std::uint8_t incoming_fraction = item.fractional_loss;
    const std::uint16_t outgoing = from_ground ? 0 : equipped_backpack_;
    const std::uint8_t outgoing_condition = equipped_backpack_condition_;

    if (equipped_satchel_ != 0) {
        // Satchel slots are a separate container. A change in main backpack
        // capacity changes their physical indices, not their logical contents.
        const auto satchel = source_satchel_capacity(equipped_satchel_);
        const std::size_t satchel_slots =
            satchel.unrestricted + satchel.exclusive;
        const std::size_t old_main = equipped_backpack_ == 0
            ? kInventorySlotCount : source_backpack_capacity(equipped_backpack_);
        const std::size_t new_main = source_backpack_capacity(incoming);
        if (old_main + satchel_slots != capacity_ ||
            new_main + satchel_slots != source_capacity) return false;

        std::array<InventorySlot, kMaximumInventorySlotCount> proposed{};
        for (std::size_t i = 0; i < old_main; ++i) {
            if (i == index) continue; // Incoming backpack is consumed.
            if (i >= new_main) {
                if (!slots_[i].empty()) return false; // Main pack overflow.
            } else {
                proposed[i] = slots_[i];
            }
        }

        for (std::size_t i = 0; i < satchel_slots; ++i) {
            const std::size_t old_index = old_main + i;
            if (old_index == index) continue;
            const auto& item = slots_[old_index];
            if (i >= satchel.unrestricted && !item.empty() &&
                !source_satchel_exclusive_accepts(
                    equipped_satchel_, item.item_id)) return false;
            proposed[new_main + i] = item;
        }

        if (outgoing != 0) {
            auto eligible = [&](std::size_t i) noexcept {
                return i < source_capacity && clothing_slot_enabled(i) &&
                    (i < new_main + satchel.unrestricted ||
                     source_satchel_exclusive_accepts(equipped_satchel_, outgoing));
            };
            // First use the incoming bag's vacated logical cell, if retained.
            std::size_t return_slot = source_capacity;
            if (index < old_main && index < new_main)
                return_slot = index;
            else if (index >= old_main)
                return_slot = new_main + (index - old_main);
            if (return_slot >= source_capacity ||
                !eligible(return_slot) || !proposed[return_slot].empty()) {
                return_slot = source_capacity;
                for (std::size_t i = 0; i < source_capacity; ++i)
                    if (eligible(i) && proposed[i].empty()) {
                        return_slot = i;
                        break;
                    }
            }
            if (return_slot == source_capacity) return false;
            proposed[return_slot] =
                {outgoing, 1, outgoing_condition, equipped_backpack_fractional_loss_};
        }

        slots_ = proposed;
        capacity_ = source_capacity;
        equipped_backpack_ = incoming;
        equipped_backpack_condition_ = incoming_condition;
        equipped_backpack_fractional_loss_ = incoming_fraction;
        return true;
    }

    std::size_t return_slot = index;
    if (outgoing != 0 && (index >= source_capacity || !clothing_slot_enabled(index))) {
        return_slot = source_capacity;
        for (std::size_t i = 0; i < source_capacity; ++i) {
            if (i != index && clothing_slot_enabled(i) && slots_[i].empty()) {
                return_slot = i;
                break;
            }
        }
        if (return_slot == source_capacity) return false;
    }

    for (std::size_t i = 0; i < capacity_; ++i) {
        if (i == index || (outgoing != 0 && i == return_slot)) continue;
        if (i >= source_capacity && !slots_[i].empty()) return false;
    }

    // Changing the main backpack moves the satchel's three restricted
    // cells relative to the new main pack capacity. Never silently place
    // a forbidden item into a newly restricted slot.
    const auto satchel = source_satchel_capacity(equipped_satchel_);
    const auto restricted_start =
        source_backpack_capacity(incoming) + satchel.unrestricted;
    auto proposed = slots_;
    if (!from_ground) proposed[index] = {};
    if (outgoing != 0) proposed[return_slot] =
        {outgoing, 1, outgoing_condition, equipped_backpack_fractional_loss_};
    for (std::size_t i = restricted_start; i < source_capacity; ++i)
        if (!proposed[i].empty() &&
            !source_satchel_exclusive_accepts(equipped_satchel_,
                                              proposed[i].item_id))
            return false;
    slots_ = proposed;
    capacity_ = source_capacity;
    equipped_backpack_ = incoming;
    equipped_backpack_condition_ = incoming_condition;
    equipped_backpack_fractional_loss_ = incoming_fraction;
    return true;
}

bool InventorySystem::unequip_backpack_to_slot(std::size_t index) noexcept {
    // The worn main backpack must return to one genuinely empty base cell.
    // Satchel cells are a separate equipped container: keep their contents
    // when the main backpack is removed instead of treating them as overflow.
    if (equipped_backpack_ == 0 || index >= kInventorySlotCount || !slot_enabled(index) ||
        !slots_[index].empty()) return false;
    const std::size_t old_main_capacity =
        source_backpack_capacity(equipped_backpack_);
    const auto satchel = source_satchel_capacity(equipped_satchel_);
    const std::size_t satchel_slots = satchel.unrestricted + satchel.exclusive;
    const std::size_t remaining_capacity = kInventorySlotCount + satchel_slots;
    if (old_main_capacity < kInventorySlotCount ||
        old_main_capacity + satchel_slots != capacity_ ||
        remaining_capacity > kMaximumInventorySlotCount) return false;

    // Only the actual main backpack storage must be empty; items in an
    // independently equipped satchel can remain in that satchel.
    for (std::size_t i = kInventorySlotCount; i < old_main_capacity; ++i)
        if (!slots_[i].empty()) return false;

    std::array<InventorySlot, kMaximumInventorySlotCount> proposed{};
    for (std::size_t i = 0; i < kInventorySlotCount; ++i)
        proposed[i] = slots_[i];
    for (std::size_t i = 0; i < satchel_slots; ++i) {
        const auto& item = slots_[old_main_capacity + i];
        const std::size_t new_slot = kInventorySlotCount + i;
        if (!item.empty() && i >= satchel.unrestricted &&
            !source_satchel_exclusive_accepts(equipped_satchel_, item.item_id))
            return false;
        proposed[new_slot] = item;
    }

    proposed[index] =
        {equipped_backpack_, 1, equipped_backpack_condition_, equipped_backpack_fractional_loss_};
    slots_ = proposed;
    capacity_ = remaining_capacity;
    equipped_backpack_ = 0;
    equipped_backpack_condition_ = 100;
    equipped_backpack_fractional_loss_ = 0;
    return true;
}

bool InventorySystem::equip_satchel_from_slot(std::size_t index) noexcept {
    if (index >= capacity_) return false;
    return change_satchel(slots_[index], index, false);
}

bool InventorySystem::change_satchel(
    const InventorySlot& incoming, std::size_t index, bool from_ground) noexcept {
    if (incoming.count != 1 || incoming.condition > 100 ||
        !is_source_satchel(incoming.item_id))
        return false;
    const auto source_capacity = (equipped_backpack_ == 0
        ? kInventorySlotCount : source_backpack_capacity(equipped_backpack_)) +
        source_satchel_capacity(incoming.item_id).unrestricted +
        source_satchel_capacity(incoming.item_id).exclusive;
    if (source_capacity < kInventorySlotCount ||
        source_capacity > kMaximumInventorySlotCount) return false;

    const auto incoming_id = incoming.item_id;
    const auto incoming_condition = incoming.condition;
    const auto incoming_fraction = incoming.fractional_loss;
    const std::uint16_t outgoing_id = from_ground ? 0 : equipped_satchel_;
    const auto outgoing_condition = equipped_satchel_condition_;
    std::size_t return_slot = index;
    if (outgoing_id != 0 && (index >= source_capacity || !clothing_slot_enabled(index))) {
        return_slot = source_capacity;
        for (std::size_t i = 0; i < source_capacity; ++i) {
            if (i != index && clothing_slot_enabled(i) && slots_[i].empty()) {
                return_slot = i; break;
            }
        }
        if (return_slot == source_capacity) return false;
    }
    for (std::size_t i = source_capacity; i < capacity_; ++i) {
        if (i != index && (outgoing_id == 0 || i != return_slot) &&
            !slots_[i].empty()) return false;
    }
    // Source-exclusive cells 2..4 belong to the Army/Medical satchel.
    // An incoming satchel changes those cells' eligibility: reject any
    // forbidden cargo atomically rather than discarding or relocating it.
    auto proposed = slots_;
    if (!from_ground) proposed[index] = {};
    if (outgoing_id) proposed[return_slot] =
        {outgoing_id, 1, outgoing_condition, equipped_satchel_fractional_loss_};
    const auto incoming_bag = source_satchel_capacity(incoming_id);
    const auto base = equipped_backpack_ == 0
        ? kInventorySlotCount : source_backpack_capacity(equipped_backpack_);
    const auto exclusive_start = base + incoming_bag.unrestricted;
    for (std::size_t i = exclusive_start; i < source_capacity; ++i)
        if (!proposed[i].empty() &&
            !source_satchel_exclusive_accepts(incoming_id, proposed[i].item_id))
            return false;
    slots_ = proposed;
    equipped_satchel_ = incoming_id;
    equipped_satchel_condition_ = incoming_condition;
    equipped_satchel_fractional_loss_ = incoming_fraction;
    capacity_ = source_capacity;
    return true;
}

bool InventorySystem::unequip_satchel_to_slot(std::size_t index) noexcept {
    const auto remaining = equipped_backpack_ == 0
        ? kInventorySlotCount : source_backpack_capacity(equipped_backpack_);
    if (!equipped_satchel_ || index >= remaining || !slot_enabled(index) ||
        !slots_[index].empty()) return false;
    for (std::size_t i = remaining; i < capacity_; ++i)
        if (!slots_[i].empty()) return false;
    slots_[index] =
        {equipped_satchel_, 1, equipped_satchel_condition_, equipped_satchel_fractional_loss_};
    capacity_ = remaining;
    equipped_satchel_ = 0;
    equipped_satchel_condition_ = 100;
    equipped_satchel_fractional_loss_ = 0;
    return true;
}

bool InventorySystem::add(std::uint16_t item_id, std::uint16_t amount,
                          std::uint16_t max_stack,
                          std::uint8_t condition, std::uint8_t fractional_loss,
                          WeaponItemState weapon, ChemicalLiner liner) noexcept {
    if (!source_item_exists(item_id) || amount == 0 || !valid_stored_weapon_state(weapon,item_id,amount)) return false;
    if (liner.known() && liner.hundredths > 10000) return false;
    if (condition == kUseSourceItemCondition)
        condition = source_default_condition(item_id);
    if (condition > 100 || fractional_loss >= 100 ||
        (fractional_loss != 0 && condition == 0)) return false;
    if (!weapon.empty()) max_stack=1;
    if (max_stack == 0) max_stack = source_max_stack(item_id);
    if (max_stack == 0) return false;

    std::uint32_t available = 0;
    for (std::size_t i = 0; i < capacity_; ++i) {
        const auto& entry = slots_[i];
        if (!slot_accepts(i, item_id)) continue;
        if (entry.empty()) {
            available += max_stack;
        } else if (entry.item_id == item_id && entry.condition == condition &&
                   entry.fractional_loss == fractional_loss && entry.weapon==weapon &&
                   entry.liner.hundredths==liner.hundredths &&
                   entry.count < max_stack) {
            available += static_cast<std::uint32_t>(max_stack - entry.count);
        }
    }
    if (available < amount) return false;

    std::uint32_t remaining = amount;
    for (std::size_t i = 0; i < capacity_; ++i) {
        auto& entry = slots_[i];
        if (!slot_accepts(i, item_id)) continue;
        if (entry.item_id != item_id || entry.condition != condition ||
            entry.fractional_loss != fractional_loss || entry.weapon!=weapon ||
            entry.liner.hundredths!=liner.hundredths ||
            entry.count >= max_stack) continue;
        const auto room = static_cast<std::uint32_t>(max_stack - entry.count);
        const auto added = remaining < room ? remaining : room;
        entry.count = static_cast<std::uint16_t>(entry.count + added);
        remaining -= added;
        if (remaining == 0) return true;
    }
    for (std::size_t i = 0; i < capacity_; ++i) {
        auto& entry = slots_[i];
        if (!slot_accepts(i, item_id) || !entry.empty()) continue;
        const auto added = remaining < max_stack ? remaining : max_stack;
        entry = {item_id, static_cast<std::uint16_t>(added), condition, fractional_loss, weapon};
        entry.liner = liner;
        remaining -= added;
        if (remaining == 0) return true;
    }
    return false;
}

bool InventorySystem::add_to_slot(std::size_t index, std::uint16_t item_id,
                                  std::uint16_t amount,
                                  std::uint16_t max_stack,
                                  std::uint8_t condition, std::uint8_t fractional_loss,
                                  WeaponItemState weapon, ChemicalLiner liner) noexcept {
    if (index >= capacity_ || !source_item_exists(item_id) || amount == 0 ||
        !slot_accepts(index, item_id) || !valid_stored_weapon_state(weapon,item_id,amount) ||
        (liner.known() && liner.hundredths > 10000))
        return false;
    if (condition == kUseSourceItemCondition)
        condition = source_default_condition(item_id);
    if (condition > 100 || fractional_loss >= 100 ||
        (fractional_loss != 0 && condition == 0)) return false;
    if (!weapon.empty()) max_stack=1;
    if (max_stack == 0) max_stack = source_max_stack(item_id);
    if (max_stack == 0 || amount > max_stack) return false;
    auto& entry = slots_[index];
    if (entry.empty()) {
        entry = {item_id, amount, condition, fractional_loss, weapon};
        entry.liner = liner;
        return true;
    }
    if (entry.item_id != item_id || entry.condition != condition ||
        entry.fractional_loss != fractional_loss || entry.weapon!=weapon ||
        entry.liner.hundredths!=liner.hundredths || entry.count > max_stack || amount > max_stack - entry.count)
        return false;
    entry.count = static_cast<std::uint16_t>(entry.count + amount);
    return true;
}

bool InventorySystem::damage_condition(
    std::size_t slot_index, std::uint8_t loss) noexcept {
    return damage_condition_hundredths(slot_index,
        static_cast<std::uint16_t>(loss) * 100u);
}

bool InventorySystem::damage_condition_hundredths(
    std::size_t slot_index, std::uint16_t loss_hundredths) noexcept {
    if (slot_index >= capacity_ || slots_[slot_index].empty() ||
        loss_hundredths == 0) return false;
    auto& item = slots_[slot_index];
    if (item.condition > 100 || item.fractional_loss >= 100 ||
        item.condition * 100u < item.fractional_loss) return false;
    const auto exact = static_cast<std::uint16_t>(
        item.condition * 100u - item.fractional_loss);
    if (loss_hundredths >= exact) {
        item = {};
    } else {
        const auto remaining = static_cast<std::uint16_t>(exact - loss_hundredths);
        item.condition = static_cast<std::uint8_t>((remaining + 99u) / 100u);
        item.fractional_loss = static_cast<std::uint8_t>(
            item.condition * 100u - remaining);
    }
    return true;
}

bool InventorySystem::apply_verified_wear_action(
    std::size_t slot_index, std::uint64_t group_uid,
    std::uint64_t event_uid, std::uint64_t action_uid,
    bool source_guards_satisfied, bool perk_wxnj_active) noexcept {
    if (!source_guards_satisfied) return false;
    const auto* action = source_wear_action(group_uid,event_uid,action_uid);
    if (!action || action->kind != SourceWearKind::fixed ||
        (action->cancel_when_wxnj_active && perk_wxnj_active))
        return false;
    return damage_condition_hundredths(slot_index,action->loss_hundredths);
}

bool InventorySystem::restore_condition(
    std::size_t slot_index, std::uint8_t condition) noexcept {
    if (slot_index >= capacity_ || slots_[slot_index].empty() ||
        condition > 100 ||
        static_cast<unsigned>(condition) * 100u <=
            static_cast<unsigned>(slots_[slot_index].condition) * 100u -
                slots_[slot_index].fractional_loss)
        return false;
    slots_[slot_index].condition = condition;
    slots_[slot_index].fractional_loss = 0;
    return true;
}

bool InventorySystem::remove(std::size_t index,
                             std::uint16_t amount) noexcept {
    if (index >= capacity_ || amount == 0 ||
        slots_[index].empty() || amount > slots_[index].count) return false;
    auto& entry = slots_[index];
    entry.count = static_cast<std::uint16_t>(entry.count - amount);
    if (entry.count == 0) entry = {};
    return true;
}

bool InventorySystem::repair_equipped_backpack_from_inventory_slot(
    std::size_t material_slot) noexcept {
    const auto* material = slot(material_slot);
    const auto exact = equipped_backpack_condition_ * 100u -
        equipped_backpack_fractional_loss_;
    if (!material || material->empty() || equipped_backpack_ == 0 ||
        exact == 0 || exact >= 10000u)
        return false;

    std::uint8_t gain = 0;
    if (!source_item_repair_gain(material->item_id,
                                 SourceRepairTarget::backpack, gain))
        return false;
    const auto repaired = std::min(10000u, exact + gain * 100u);
    if (!remove(material_slot, 1)) return false;
    equipped_backpack_condition_ = static_cast<std::uint8_t>((repaired + 99u) / 100u);
    equipped_backpack_fractional_loss_ = static_cast<std::uint8_t>(
        equipped_backpack_condition_ * 100u - repaired);
    return true;
}

bool InventorySystem::pickup(GroundItem& ground, std::uint16_t max_stack) noexcept {
    if (ground.empty() || (ground.item_id == 0) != (ground.count == 0) ||
        !source_item_exists(ground.item_id))
        return false;
    if (max_stack == 0) max_stack = source_max_stack(ground.item_id);
    if (max_stack == 0) return false;
    const std::uint8_t condition = ground.condition == kUseSourceItemCondition
        ? source_default_condition(ground.item_id) : ground.condition;
    if (condition > 100 || !add(ground.item_id, ground.count, max_stack, condition,
                                   ground.fractional_loss,ground.weapon,ground.liner))
        return false;
    ground = {};
    return true;
}

bool InventorySystem::drop(std::size_t index, std::uint16_t amount,
                           GroundItem& ground, std::uint16_t max_stack) noexcept {
    if (index >= capacity_ || slots_[index].empty()) return false;
    if ((ground.item_id == 0) != (ground.count == 0)) return false;

    const auto& source = slots_[index];
    const std::uint16_t moving = amount == 0 ? source.count : amount;
    const std::uint16_t stack_limit = max_stack == 0
        ? source_max_stack(source.item_id) : max_stack;
    if (stack_limit == 0 || moving == 0 || moving > source.count ||
        moving > stack_limit)
        return false;

    if (!ground.empty()) {
        const std::uint8_t ground_condition =
            ground.condition == kUseSourceItemCondition
                ? source_default_condition(ground.item_id) : ground.condition;
        if (!source_item_exists(ground.item_id) || ground.item_id != source.item_id ||
            ground_condition != source.condition ||
            ground.fractional_loss != source.fractional_loss || ground.weapon!=source.weapon ||
            ground.liner.hundredths!=source.liner.hundredths ||
            ground_condition > 100 ||
            ground.count > stack_limit ||
            moving > stack_limit - ground.count)
            return false;
        if (ground.condition == kUseSourceItemCondition)
            ground.condition = ground_condition;
    }

    if (ground.empty()) {
        ground = {source.item_id, moving, source.condition, source.fractional_loss, source.weapon};
        ground.liner = source.liner;
    } else {
        ground.count = static_cast<std::uint16_t>(ground.count + moving);
    }
    auto& mutable_source = slots_[index];
    mutable_source.count = static_cast<std::uint16_t>(mutable_source.count - moving);
    if (mutable_source.count == 0) mutable_source = {};
    return true;
}

bool InventorySystem::move(std::size_t from, std::size_t to,
                           std::uint16_t amount,
                           std::uint16_t max_stack) noexcept {
    if (from >= capacity_ || to >= capacity_ || from == to ||
        slots_[from].empty()) return false;
    if (!slot_accepts(to, slots_[from].item_id)) return false;
    auto& source = slots_[from];
    auto& destination = slots_[to];
    const std::uint16_t moving = amount == 0 ? source.count : amount;
    if (moving == 0 || moving > source.count) return false;

    if (destination.empty()) {
        if (max_stack == 0) max_stack = source_max_stack(source.item_id);
        if (max_stack == 0 || moving > max_stack) return false;
        destination = {source.item_id, moving, source.condition, source.fractional_loss, source.weapon};
        destination.liner = source.liner;
    } else if (destination.item_id == source.item_id &&
               destination.condition == source.condition &&
               destination.fractional_loss == source.fractional_loss && destination.weapon==source.weapon &&
               destination.liner.hundredths==source.liner.hundredths) {
        if (max_stack == 0) max_stack = source_max_stack(source.item_id);
        if (max_stack == 0 || destination.count > max_stack ||
            moving > max_stack - destination.count)
            return false;
        destination.count = static_cast<std::uint16_t>(destination.count + moving);
    } else {
        if (moving != source.count ||
            !slot_accepts(from, destination.item_id)) return false;
        const InventorySlot temporary = destination;
        destination = source;
        source = temporary;
        return true;
    }

    source.count = static_cast<std::uint16_t>(source.count - moving);
    if (source.count == 0) source = {};
    return true;
}

bool InventorySystem::split_half(std::size_t from, std::size_t to) noexcept {
    if (from >= capacity_ || to >= capacity_ || from == to ||
        slots_[from].empty() || slots_[from].count < 2 ||
        !slots_[to].empty())
        return false;
    return move(from, to, static_cast<std::uint16_t>(slots_[from].count / 2));
}

const InventorySlot* InventorySystem::slot(std::size_t index) const noexcept {
    return index < capacity_ ? &slots_[index] : nullptr;
}

std::uint32_t InventorySystem::count(std::uint16_t item_id) const noexcept {
    std::uint32_t total = 0;
    for (std::size_t i = 0; i < capacity_; ++i) {
        const auto& entry = slots_[i];
        if (!entry.empty() && entry.item_id == item_id) total += entry.count;
    }
    return total;
}

std::size_t InventorySystem::occupied_slots() const noexcept {
    std::size_t total = 0;
    for (std::size_t i = 0; i < capacity_; ++i)
        if (!slots_[i].empty()) ++total;
    return total;
}

InventorySnapshot InventorySystem::snapshot() const noexcept {
    InventorySnapshot result{};
    result.slots = slots_;
    result.capacity = static_cast<std::uint16_t>(capacity_);
    result.equipped_backpack = equipped_backpack_;
    result.equipped_backpack_condition = equipped_backpack_condition_;
    result.equipped_backpack_fractional_loss = equipped_backpack_fractional_loss_;
    return result;
}

bool InventorySystem::restore(const InventorySnapshot& saved) noexcept {
    // Native crafting/equipment/item-use rollback snapshots intentionally
    // predate the extra satchel field. Preserve the live satchel on rollback;
    // disk loading always uses restore_with_satchel with the saved identity.
    return restore_with_satchel(saved, satchel_snapshot());
}

bool InventorySystem::restore_with_satchel(
    const InventorySnapshot& saved,
    const SatchelSnapshot& requested_satchel) noexcept {
    SatchelSnapshot satchel = requested_satchel;
    InventorySnapshot corrected = saved;
    if (satchel.fractional_loss >= 100 ||
        (satchel.fractional_loss != 0 && (satchel.item_id == 0 || satchel.condition == 0)))
        return false;
    if (satchel.item_id == 0 && satchel.condition != 100) return false;
    if (satchel.item_id != 0 && (!is_source_satchel(satchel.item_id) ||
                                 satchel.condition > 100)) return false;
    // Legacy v1-v9 saves used a satchel as the main pack. Migrate it
    // into the genuine source secondary slot without dropping cargo.
    if (saved.equipped_backpack_fractional_loss >= 100 ||
        (saved.equipped_backpack_fractional_loss != 0 &&
         (saved.equipped_backpack == 0 || saved.equipped_backpack_condition == 0)))
        return false;
    if (satchel.item_id == 0 &&
        is_source_satchel(corrected.equipped_backpack)) {
        satchel = {corrected.equipped_backpack,
                   corrected.equipped_backpack_condition,
                   corrected.equipped_backpack_fractional_loss};
        corrected.equipped_backpack = 0;
        corrected.equipped_backpack_condition = 100;
        corrected.equipped_backpack_fractional_loss = 0;
    }
    const InventorySnapshot& normalized_input = corrected;
    if (normalized_input.capacity < kInventorySlotCount ||
        normalized_input.capacity > kMaximumInventorySlotCount ||
        normalized_input.equipped_backpack_condition > 100)
        return false;
    if (normalized_input.equipped_backpack != 0 &&
        !is_backpack_item(normalized_input.equipped_backpack))
        return false;
    if (normalized_input.equipped_backpack == 0 &&
        normalized_input.equipped_backpack_condition != 100)
        return false;

    for (std::size_t i = 0; i < kMaximumInventorySlotCount; ++i) {
        const auto& entry = normalized_input.slots[i];
        if (entry.condition > 100 || entry.fractional_loss >= 100 || !valid_stored_weapon_state(entry.weapon,entry.item_id,entry.count) ||
            (entry.fractional_loss > 0 && (entry.condition == 0 || entry.empty())))
            return false;
        if (i >= normalized_input.capacity) {
            if (!entry.empty()) return false;
            continue;
        }
        if ((entry.item_id == 0) != (entry.count == 0)) return false;
        if (!entry.empty() &&
            (!source_item_exists(entry.item_id) ||
             entry.count > source_max_stack(entry.item_id)))
            return false;
    }

    // Old native saves used a provisional +11 slots for every backpack.
    // Source-specific capacities can be smaller. Relocate displaced stacks
    // into the surviving slots (merge only matching ID AND condition)
    // instead of deleting items or rejecting otherwise recoverable saves.
    // Everything happens in a local snapshot: a failed migration is atomic.
    const std::size_t main_capacity = normalized_input.equipped_backpack == 0
        ? kInventorySlotCount
        : source_backpack_capacity(normalized_input.equipped_backpack);
    const auto source_satchel = source_satchel_capacity(satchel.item_id);
    const std::size_t restricted_start = main_capacity + source_satchel.unrestricted;
    const std::size_t restored_capacity = restricted_start + source_satchel.exclusive;
    if (restored_capacity < kInventorySlotCount ||
        restored_capacity > kMaximumInventorySlotCount)
        return false;
    InventorySnapshot normalized = normalized_input;
    if (restored_capacity < normalized_input.capacity) {
        for (std::size_t i = restored_capacity; i < normalized_input.capacity; ++i) {
            auto& displaced = normalized.slots[i];
            if (displaced.empty()) continue;
            const std::uint16_t limit = source_max_stack(displaced.item_id);
            const std::size_t eligible_end =
                source_satchel_exclusive_accepts(satchel.item_id, displaced.item_id)
                    ? restored_capacity : restricted_start;
            for (std::size_t j = 0; j < eligible_end && !displaced.empty(); ++j) {
                auto& target = normalized.slots[j];
                if (target.empty() || target.item_id != displaced.item_id ||
                    target.condition != displaced.condition ||
                    target.fractional_loss != displaced.fractional_loss || target.weapon!=displaced.weapon ||
                    target.count >= limit)
                    continue;
                const std::uint16_t amount = std::min<std::uint16_t>(
                    static_cast<std::uint16_t>(limit - target.count),
                    displaced.count);
                target.count = static_cast<std::uint16_t>(target.count + amount);
                displaced.count = static_cast<std::uint16_t>(displaced.count - amount);
                if (displaced.count == 0) displaced = {};
            }
            if (displaced.empty()) continue;
            // Keep general storage available for stacks the satchel rejects.
            const auto first_restricted = normalized.slots.begin() + restricted_start;
            const auto end_eligible = normalized.slots.begin() + eligible_end;
            const auto empty = [](const InventorySlot& entry) { return entry.empty(); };
            auto target = std::find_if(first_restricted, end_eligible, empty);
            if (target == end_eligible) {
                target = std::find_if(normalized.slots.begin(), first_restricted, empty);
                if (target == first_restricted) return false;
            }
            *target = displaced;
            displaced = {};
        }
    }

    for (std::size_t i = restricted_start; i < restored_capacity; ++i)
        if (!normalized.slots[i].empty() &&
            !source_satchel_exclusive_accepts(satchel.item_id,
                                              normalized.slots[i].item_id))
            return false;

    slots_ = normalized.slots;
    capacity_ = restored_capacity;
    equipped_backpack_ = normalized_input.equipped_backpack;
    equipped_backpack_condition_ = normalized_input.equipped_backpack_condition;
    equipped_backpack_fractional_loss_ = normalized_input.equipped_backpack_fractional_loss;
    equipped_satchel_ = satchel.item_id;
    equipped_satchel_condition_ = satchel.condition;
    equipped_satchel_fractional_loss_ = satchel.fractional_loss;
    return true;
}

} // namespace minidayz::items
