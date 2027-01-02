#pragma once

#include "minidayz/source_weapon_attachment.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

inline constexpr std::size_t kInventorySlotCount = 15;
// Unity 3.0.2 ALICE Backpack 463 grants +33 slots (15 + 33 = 48); a
// satchel adds up to 4 more. Keep the legacy 32-slot wire snapshot fixed.
inline constexpr std::size_t kLegacyInventorySlotCount = 32;
inline constexpr std::size_t kMaximumInventorySlotCount = 56;

inline constexpr std::uint8_t kUseSourceItemCondition = 255;
std::uint8_t source_default_condition(std::uint16_t item_id) noexcept;
bool source_item_exists(std::uint16_t item_id) noexcept;
// Exact English item name in root l_eng_items.xml, or nullptr if unknown.
const char* source_item_name(std::uint16_t item_id) noexcept;

// Old on-disk items remain exactly six bytes. Runtime records carry the
// original firearm's independent magazine and attachment instance values.
struct LegacyInventorySlot {
    std::uint16_t item_id{},count{};
    std::uint8_t condition{100},fractional_loss{};
    bool empty() const noexcept{return !item_id || !count;}
};
struct LegacyGroundItem {
    std::uint16_t item_id{},count{};
    std::uint8_t condition{kUseSourceItemCondition},fractional_loss{};
    bool empty() const noexcept{return !item_id || !count;}
};
// Root reinforced CBRN suit events 232516318587852 / 756145068997474 /
// 137428321251603 copy object1115 (item 415, CBRN Suit) variable6 into the
// new suit's independent chemical liner variable20. That value is not the
// armor condition and stays beside the six-byte legacy record, like the
// firearm sidecar. -1 means the source value is unavailable.
struct ChemicalLiner {
    std::int16_t hundredths{-1};
    constexpr bool known() const noexcept { return hundredths >= 0; }
};
struct InventorySlot {
    std::uint16_t item_id{},count{};
    std::uint8_t condition{100},fractional_loss{};
    WeaponItemState weapon{};
    ChemicalLiner liner{};
    constexpr InventorySlot() noexcept=default;
    constexpr InventorySlot(std::uint16_t id,std::uint16_t n,
        std::uint8_t c=100,std::uint8_t fraction=0,WeaponItemState w={}) noexcept
        :item_id(id),count(n),condition(c),fractional_loss(fraction),weapon(w){}
    constexpr InventorySlot(const LegacyInventorySlot& s) noexcept
        :InventorySlot(s.item_id,s.count,s.condition,s.fractional_loss){}
    constexpr operator LegacyInventorySlot() const noexcept {
        return {item_id,count,condition,fractional_loss};
    }
    bool empty() const noexcept{return !item_id || !count;}
};
struct GroundItem {
    std::uint16_t item_id{},count{};
    std::uint8_t condition{kUseSourceItemCondition},fractional_loss{};
    WeaponItemState weapon{};
    ChemicalLiner liner{};
    constexpr GroundItem() noexcept=default;
    constexpr GroundItem(std::uint16_t id,std::uint16_t n,
        std::uint8_t c=kUseSourceItemCondition,std::uint8_t fraction=0,WeaponItemState w={}) noexcept
        :item_id(id),count(n),condition(c),fractional_loss(fraction),weapon(w){}
    constexpr GroundItem(const LegacyGroundItem& s) noexcept
        :GroundItem(s.item_id,s.count,s.condition,s.fractional_loss){}
    constexpr operator LegacyGroundItem() const noexcept {
        return {item_id,count,condition,fractional_loss};
    }
    bool empty() const noexcept{return !item_id || !count;}
};
static_assert(sizeof(LegacyInventorySlot)==6 && sizeof(LegacyGroundItem)==6,
              "Original item save ABI must remain six bytes");
struct SatchelSnapshot {
    std::uint16_t item_id{};
    std::uint8_t condition{100};
    std::uint8_t fractional_loss{};
};

template<class Slot, std::size_t SlotCount = kMaximumInventorySlotCount>
struct BasicInventorySnapshot {
    std::array<Slot,SlotCount> slots{};
    std::uint16_t capacity{static_cast<std::uint16_t>(kInventorySlotCount)};
    std::uint16_t equipped_backpack{};
    std::uint8_t equipped_backpack_condition{100};
    std::uint8_t equipped_backpack_fractional_loss{};
    BasicInventorySnapshot() noexcept=default;
    template<class Other, std::size_t OtherCount>
    BasicInventorySnapshot(const BasicInventorySnapshot<Other,OtherCount>& b) noexcept { *this=b; }
    template<class Other, std::size_t OtherCount>
    BasicInventorySnapshot& operator=(const BasicInventorySnapshot<Other,OtherCount>& b) noexcept {
        for(std::size_t i=0;i<SlotCount;++i)
            slots[i]=i<OtherCount?static_cast<Slot>(b.slots[i]):Slot{};
        capacity=b.capacity;equipped_backpack=b.equipped_backpack;
        equipped_backpack_condition=b.equipped_backpack_condition;
        equipped_backpack_fractional_loss=b.equipped_backpack_fractional_loss;return *this;
    }
};
using InventorySnapshot=BasicInventorySnapshot<InventorySlot>;
using LegacyInventorySnapshot=BasicInventorySnapshot<LegacyInventorySlot,kLegacyInventorySlotCount>;

static_assert(sizeof(LegacyInventorySnapshot) == 198 && sizeof(SatchelSnapshot) == 4,
              "Equipped bag durability must preserve the native save layout");

// Baseline stack limits ported from the original Check_stack_size event.
// A later perk-aware layer can override these when perk_cybb is active.
std::uint16_t source_max_stack(std::uint16_t item_id) noexcept;
// Original Check_stack_size returns 31,415,926 when perk_cybb is active.
// Native slot counts are uint16_t, so UINT16_MAX is the equivalent safe cap.
std::uint16_t source_max_stack(std::uint16_t item_id, bool perk_cybb) noexcept;
bool is_backpack_item(std::uint16_t item_id) noexcept;
// Inventory slot count granted by each wearable backpack; zero for other items.
std::size_t source_backpack_capacity(std::uint16_t item_id) noexcept;
// Exact original Construct object IDs resolved from MDZItemTable and the
// original project object table. 65535 means the source has no mapping.
std::uint16_t source_construct_object(std::uint16_t item_id) noexcept;
// Object ID with original sprite frames, resolved from the source sprite catalog.
std::uint16_t source_sprite_object(std::uint16_t item_id) noexcept;

// Physical slots stay stable in the existing save. Equipment determines
// which of the three-slot clothing groups accepts new items.
struct ClothingPockets {
    std::uint8_t jacket{3};
    std::uint8_t pants{3};
    std::uint8_t vest{3};
};

class InventorySystem {
public:
    InventorySystem() noexcept = default;

    bool set_capacity(std::size_t capacity) noexcept;
    // Three source-restricted Army/Medical satchel cells. The final three
    // slots of a satchel-extended inventory accept only the original
    // Construct item whitelist for that bag. Normal inventory is unrestricted.
    bool slot_accepts(std::size_t slot_index,
                      std::uint16_t item_id) const noexcept;
    bool is_exclusive_satchel_slot(std::size_t slot_index) const noexcept;
    bool slot_enabled(std::size_t slot_index) const noexcept;
    std::size_t available_slots() const noexcept;
    void bind_clothing_pockets(ClothingPockets pockets) noexcept {
        clothing_pockets_=pockets;
        clothing_storage_bound_=true;
    }
    // Exact source GUI_layout has nine clothing cells and ONE hand slot.
    // Keep five old save indices reserved for lossless legacy recovery.
    void bind_source_storage(ClothingPockets pockets) noexcept {
        bind_clothing_pockets(pockets);
        source_storage_bound_=true;
    }
    // Changes from manual equipment swaps move contents out of closing
    // pockets. On failure the inventory and its pocket state stay intact.
    bool change_clothing_pockets(ClothingPockets pockets) noexcept;

    // Backpack equipment is a real equipment slot. Capacity is resolved
    // internally from the original Construct UI catalog; callers cannot guess it.
    bool equip_bag_from_ground(GroundItem& item) noexcept;
    bool equip_backpack_from_slot(std::size_t inventory_slot) noexcept;
    bool unequip_backpack_to_slot(std::size_t inventory_slot) noexcept;
    std::uint16_t equipped_backpack() const noexcept { return equipped_backpack_; }
    std::uint8_t equipped_backpack_condition() const noexcept {
        return equipped_backpack_condition_;
    }
    std::uint8_t equipped_backpack_fractional_loss() const noexcept {
        return equipped_backpack_fractional_loss_;
    }
    std::size_t capacity() const noexcept { return capacity_; }
    // Original Satchel/Army Satchel/Medical Satchel can be worn alongside
    // an ordinary backpack. Army/Medical exclusive cells enforce the verified
    // Construct item-ID whitelists for each satchel type.
    bool equip_satchel_from_slot(std::size_t inventory_slot) noexcept;
    bool unequip_satchel_to_slot(std::size_t inventory_slot) noexcept;
    std::uint16_t equipped_satchel() const noexcept { return equipped_satchel_; }
    std::uint8_t equipped_satchel_condition() const noexcept {
        return equipped_satchel_condition_;
    }
    SatchelSnapshot satchel_snapshot() const noexcept {
        return {equipped_satchel_, equipped_satchel_condition_,
                equipped_satchel_fractional_loss_};
    }
    bool restore_with_satchel(const InventorySnapshot& inventory,
                              const SatchelSnapshot& satchel) noexcept;

    // max_stack == 0 selects the original game's baseline rule for item_id.
    bool add(std::uint16_t item_id, std::uint16_t amount,
             std::uint16_t max_stack = 0,
             std::uint8_t condition = kUseSourceItemCondition,
             std::uint8_t fractional_loss = 0, WeaponItemState weapon = {},
             ChemicalLiner liner = {}) noexcept;
    // Place or merge into one exact slot without silently choosing another.
    bool add_to_slot(std::size_t slot, std::uint16_t item_id,
                     std::uint16_t amount, std::uint16_t max_stack = 0,
                     std::uint8_t condition = kUseSourceItemCondition,
                     std::uint8_t fractional_loss = 0, WeaponItemState weapon = {},
                     ChemicalLiner liner = {}) noexcept;
    bool remove(std::size_t slot, std::uint16_t amount) noexcept;
    // Apply source condition loss; an item is destroyed when condition reaches zero.
    bool damage_condition(std::size_t slot, std::uint8_t loss) noexcept;
    // Fractional original wear (one hundredth of one percent per unit).
    bool damage_condition_hundredths(
        std::size_t slot, std::uint16_t loss_hundredths) noexcept;
    // Source-UID specific action: caller must evaluate Construct ancestry.
    bool apply_verified_wear_action(std::size_t slot,
        std::uint64_t group_uid, std::uint64_t event_uid,
        std::uint64_t action_uid, bool source_guards_satisfied,
        bool perk_wxnj_active) noexcept;
    // Apply an absolute condition value decoded from a source repair action.
    // This deliberately does not invent repair amounts or repair eligibility.
    bool restore_condition(std::size_t slot, std::uint8_t condition) noexcept;
    // Repair the equipped backpack using an original source repair material.
    bool repair_equipped_backpack_from_inventory_slot(
        std::size_t material_slot) noexcept;

    // Ground transfers are atomic: failed pickups/drops leave both sides intact.
    bool pickup(GroundItem& ground, std::uint16_t max_stack = 0) noexcept;
    bool drop(std::size_t inventory_slot, std::uint16_t amount,
              GroundItem& ground, std::uint16_t max_stack = 0) noexcept;

    // amount == 0 moves the complete source stack. Same-item merges obey the
    // original stack cap; different item types swap only as complete stacks.
    bool move(std::size_t from, std::size_t to,
              std::uint16_t amount = 0,
              std::uint16_t max_stack = 0) noexcept;
    // Touchscreen split: move half a stack to one empty slot atomically.
    bool split_half(std::size_t from, std::size_t to) noexcept;

    const InventorySlot* slot(std::size_t index) const noexcept;
    std::uint32_t count(std::uint16_t item_id) const noexcept;
    std::size_t occupied_slots() const noexcept;
    InventorySnapshot snapshot() const noexcept;
    bool restore(const InventorySnapshot& snapshot) noexcept;
    void clear() noexcept {
        slots_ = {};
        capacity_ = kInventorySlotCount;
        equipped_backpack_ = 0;
        equipped_backpack_condition_ = 100;
        equipped_backpack_fractional_loss_ = 0;
        equipped_satchel_ = 0;
        equipped_satchel_condition_ = 100;
        equipped_satchel_fractional_loss_ = 0;
        clothing_pockets_ = {};
        clothing_storage_bound_ = false;
        source_storage_bound_ = false;
    }

private:
    bool change_backpack(const InventorySlot& item, std::size_t index,
                         bool from_ground) noexcept;
    bool change_satchel(const InventorySlot& item, std::size_t index,
                        bool from_ground) noexcept;
    bool clothing_slot_enabled(std::size_t index) const noexcept;
    ClothingPockets clothing_pockets_{};
    bool clothing_storage_bound_{};
    bool source_storage_bound_{};
    std::array<InventorySlot, kMaximumInventorySlotCount> slots_{};
    std::size_t capacity_{kInventorySlotCount};
    std::uint16_t equipped_backpack_{};
    std::uint8_t equipped_backpack_condition_{100};
    std::uint8_t equipped_backpack_fractional_loss_{};
    std::uint16_t equipped_satchel_{};
    std::uint8_t equipped_satchel_condition_{100};
    std::uint8_t equipped_satchel_fractional_loss_{};
};

} // namespace minidayz::items
