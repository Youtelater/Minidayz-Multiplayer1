#pragma once

#include "minidayz/inventory.hpp"
#include "minidayz/player.hpp"
#include "minidayz/generated/item_equipment_catalog.hpp"
#include "minidayz/item_repair.hpp"
#include "minidayz/source_reload.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// The original inventory has distinct helmet, coat, vest, pants,
// held melee tool and ranged firearm cards. The underlayer reuses the legacy feet
// index; weapon is now the independent ranged-firearm slot in native saves.
// Backpacks and satchels remain InventorySystem-owned.
enum class EquipmentSlot : std::uint8_t {
    head, outerwear, vest, pants, hands, underlayer, feet=underlayer, weapon, count
};

inline constexpr std::size_t kEquipmentSlotCount =
    static_cast<std::size_t>(EquipmentSlot::count);

struct EquipmentSnapshot {
    std::array<std::uint16_t, kEquipmentSlotCount> item_ids{};
    std::array<std::uint8_t, kEquipmentSlotCount> conditions{
        100, 100, 100, 100, 100, 100, 100
    };
};

// Persisted separately from the legacy EquipmentSnapshot so v1-v11 saves
// remain byte-compatible and gain zero subpercent wear on migration.
struct EquipmentFractionSnapshot {
    std::array<std::uint8_t, kEquipmentSlotCount> fractional_loss{};
};

// Root fanghuafu_check var20. Reinforced CBRN suits 410/411/412 carry a
// chemical liner separately from the armor condition, filled from a CBRN
// Suit 415. -1 means the source value is unavailable.
struct EquipmentLinerSnapshot {
    std::int16_t vest_hundredths{-1};
};

// The MP player's 'quick' slot is a separate pistol (Construct var 43),
// not the rifle (var 2) or melee (var 5). Keep its snapshot separate from
// EquipmentSnapshot so older native saves preserve their exact binary ABI.
struct QuickPistolSnapshot {
    std::uint16_t item_id{};
    std::uint8_t condition{100};
    std::uint8_t fractional_loss{};
};
static_assert(sizeof(QuickPistolSnapshot)==4,
              "MP quick pistol save layout must remain four bytes");

bool source_item_protection(std::uint16_t item_id,
                            SourceItemProtection& protection) noexcept;

constexpr bool source_inner_headgear(std::uint16_t id) noexcept {
    return id >= 133 && id <= 136;
}

// Player.var7 types 1, 14 and 19 remove the restricted inner layers.
constexpr bool source_headgear_compatible(std::uint16_t helmet,std::uint16_t inner) noexcept {
    return !inner || inner==134 || (helmet!=252 && helmet!=253 && helmet!=262 && helmet!=267);
}

class GroundLootSystem;

class EquipmentSystem {
public:
    EquipmentSystem() noexcept = default;

    static bool item_fits_slot(std::uint16_t item_id,
                               EquipmentSlot slot) noexcept;
    static bool source_slot_for_item(std::uint16_t item_id,
                                     EquipmentSlot& slot) noexcept;

    std::uint16_t equipped(EquipmentSlot slot) const noexcept;
    ClothingPockets clothing_pockets() const noexcept;
    PlayerArmorProtection protection() const noexcept;
    // Apply the original flat armor subtraction to incoming player damage.
    void apply_damage(PlayerSystem& player, float amount) const noexcept;
    // Exact original clothing warmth sum, excluding Day_cold.
    float temperature_offset() const noexcept;
    // Original daytime cooling term before weather, perk, and night modifiers.
    float day_cooling(float day_cold) const noexcept;
    const EquipmentSnapshot& snapshot() const noexcept { return state_; }
    bool restore(const EquipmentSnapshot& saved) noexcept;
    bool restore_with_fraction(const EquipmentSnapshot& saved,
                               const EquipmentFractionSnapshot& fractions) noexcept;
    bool restore_with_liner(const EquipmentSnapshot& saved,
                            const EquipmentFractionSnapshot& fractions,
                            const EquipmentLinerSnapshot& liner) noexcept;
    EquipmentFractionSnapshot fraction_snapshot() const noexcept {
        return fractions_;
    }
    // Independent chemical liner of the equipped reinforced vest.
    int source_vest_liner_hundredths() const noexcept { return vest_liner_; }
    bool set_source_vest_liner_hundredths(int hundredths) noexcept;
    EquipmentLinerSnapshot liner_snapshot() const noexcept {
        return {vest_liner_};
    }
    QuickPistolSnapshot quick_pistol_snapshot() const noexcept {
        return quick_pistol_;
    }
    std::uint16_t quick_pistol() const noexcept {
        return quick_pistol_.item_id;
    }
    bool restore_quick_pistol(const QuickPistolSnapshot& saved) noexcept;
    LoadedAmmoSnapshot loaded_ammo_snapshot() const noexcept{return loaded_ammo_;}
    LoadedAmmo loaded_ammo(bool quick) const noexcept {
        return quick?loaded_ammo_.quick:loaded_ammo_.primary;
    }
    bool restore_loaded_ammo(const LoadedAmmoSnapshot& saved) noexcept;
    // Consume one round from the magazine after a verified source shot.
    bool consume_loaded_ammo(bool quick) noexcept;
    WeaponItemState weapon_state(bool quick) const noexcept {
        auto s=attachments_[quick?1:0];s.loaded=loaded_ammo(quick);return s;
    }
    bool restore_weapon_state(const WeaponItemState& state,bool quick) noexcept;
    bool attach_from_inventory(InventorySystem& inventory,std::size_t slot,bool quick) noexcept;
    bool detach_to_inventory(InventorySystem& inventory,std::uint8_t variable,bool quick) noexcept;
    const SourceReloadRule* reload_from_inventory(InventorySystem& inventory,
        std::size_t slot,bool quick) noexcept;
    // mp_kit.js defines the allowed pistol item IDs; these transfers
    // preserve exact source durability and are transactional.
    bool equip_quick_pistol_from_inventory(InventorySystem& inventory,
                                           std::size_t inventory_slot) noexcept;
    bool unequip_quick_pistol_to_inventory(InventorySystem& inventory,
                                           std::size_t inventory_slot) noexcept;
    bool damage_quick_pistol_hundredths(std::uint16_t loss) noexcept;

    // Equipping is atomic: the incoming item is consumed and any replaced
    // item is returned to inventory. Equipment items must be single-count.
    bool equip_from_inventory(InventorySystem& inventory,
                              std::size_t inventory_slot,
                              EquipmentSlot equipment_slot) noexcept;
    // Pick up equipment directly, exchanging any previously worn piece
    // with the ground entry and preserving both items' exact condition.
    bool equip_from_ground(InventorySystem& inventory, GroundItem& item,
                           EquipmentSlot slot) noexcept;
    // Source inner-mask filter charge is independent of ordinary armor wear.
    // The current port represents it in the head card, including zero charge.
    bool stow_underlayer(InventorySystem& inventory) noexcept;
    int source_mask_filter_charge() const noexcept;
    bool set_source_mask_filter_charge(int hundredths) noexcept;
    bool damage_condition(EquipmentSlot slot, std::uint8_t loss) noexcept;
    bool damage_condition_hundredths(
        EquipmentSlot slot, std::uint16_t loss_hundredths) noexcept;
    bool apply_verified_wear_action(EquipmentSlot slot,
        std::uint64_t group_uid, std::uint64_t event_uid,
        std::uint64_t action_uid, bool source_guards_satisfied,
        bool perk_wxnj_active) noexcept;
    // Apply an absolute condition value decoded from a source repair action.
    bool restore_condition(EquipmentSlot slot, std::uint8_t condition) noexcept;
    // Consume one original repair material and apply the source-defined gain.
    // helmet_lite is a distinct original menu action sharing the head slot.
    bool repair_from_inventory(InventorySystem& inventory,
                               std::size_t inventory_slot,
                               SourceRepairTarget target) noexcept;
    bool unequip_to_inventory(InventorySystem& inventory,
                              EquipmentSlot equipment_slot,
                              std::size_t inventory_slot) noexcept;
    // Remove the equipped firearm without returning it to inventory.
    // Original Hacksaw branch 238359033822958 destroys object 1030.
    bool discard_weapon(bool quick) noexcept;
    // Remove any equipped slot without returning it to inventory. Used by
    // source actions that store/sling the item in globals (rope sling).
    bool discard_equipped(EquipmentSlot slot) noexcept;
    bool can_tear_equipped(EquipmentSlot slot) const noexcept;
    bool tear_equipped(InventorySystem& inventory, GroundLootSystem& ground,
                       EquipmentSlot slot,float x,float y) noexcept;
    void clear() noexcept { state_ = {}; fractions_ = {}; vest_liner_ = -1; quick_pistol_ = {}; loaded_ammo_={}; attachments_={}; }

private:
    EquipmentSnapshot state_{};
    EquipmentFractionSnapshot fractions_{};
    std::int16_t vest_liner_{-1};
    QuickPistolSnapshot quick_pistol_{};
    LoadedAmmoSnapshot loaded_ammo_{};
    std::array<WeaponItemState,2> attachments_{};
};

} // namespace minidayz::items
