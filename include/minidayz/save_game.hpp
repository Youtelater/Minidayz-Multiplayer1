#pragma once

#include "minidayz/player.hpp"
#include "minidayz/bridge_crossing.hpp"
#include "minidayz/inventory.hpp"
#include "minidayz/equipment.hpp"
#include "minidayz/ground_loot.hpp"
#include "minidayz/tent_storage.hpp"
#include "minidayz/stash_storage.hpp"
#include "minidayz/source_day_night.hpp"
#include "minidayz/source_rain_timer.hpp"
#include "minidayz/source_loot_timer.hpp"
#include "minidayz/item_use_runtime.hpp"
#include "minidayz/source_energy_drink_boost.hpp"
#include "minidayz/source_adrenaline.hpp"
#include "minidayz/source_stimulant.hpp"
#include "minidayz/source_survival_state.hpp"
#include "minidayz/source_chemical_protection.hpp"
#include "minidayz/step4b_runtime.hpp"
#include "minidayz/step4b_progress.hpp"
#include "minidayz/source_campfire.hpp"
#include "minidayz/perks.hpp"
#include "minidayz/source_unity_map_rules.hpp"
#include <cstdint>
#include <vector>

namespace minidayz::persistence {

inline constexpr std::uint32_t kSaveMagic = 0x4d445a33u;
inline constexpr std::uint32_t kSaveVersion = 35u; // v35 keeps separate building entries in service locations.
// Save the new world journal in the inactive slot before committing the
// survivor record that points to it. Older saves use the unnumbered journal.
enum class WorldVisualSlot : std::uint8_t { legacy, first, second };
// Preserve the original Construct wait when a craft is interrupted by autosave.
struct PendingCraftSnapshot {
    std::uint16_t recipe_index{0xffffu};
    float seconds_remaining{};
};

template<class I,class G,class T,class S>
struct BasicSavedGame {
    std::uint32_t magic{kSaveMagic};
    std::uint32_t version{kSaveVersion};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    I inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    G ground_loot{};
    T tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    // v10 adds the separate satchel. v11 interprets previously unused item
    // padding bytes as exact fractional source durability. The on-disk item
    // ABI remains six bytes, and older versions migrate with zero fraction.
    minidayz::items::SatchelSnapshot satchel{};
    // v12 adds independently saved subpercent condition for equipped slots,
    // leaving every older EquipmentSnapshot binary layout unchanged.
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    // v13 adds independent six-slot Supplies Stash positions and cargo.
    // v14 keeps the same layout but switches PlayerState.temperature from the
    // old preview weather exposure to the original persisted BODY warmth.
    S stashes{};
    // v15 appends the original 1.5-second Timer_ALL and its phase state.
    minidayz::items::SourceDayNightSnapshot source_time{};
    // v16 persists the original 360-second Rain timer and active phase.
    minidayz::items::SourceRainTimerSnapshot source_rain{};
    // v17 adds the original repeated Check_loot event timer (1480s).
    minidayz::items::SourceLootTimerSnapshot source_loot{};
    PendingCraftSnapshot pending_craft{};
    // v19 persists the original CurrentLevel for multi-map terrain.
    std::uint8_t world_level{};
    // v20 adds the MP handgun quick slot without altering the legacy
    // EquipmentSnapshot or earlier binary save layouts.
    minidayz::items::QuickPistolSnapshot quick_pistol{};
    // v22 preserves the original 60s Edrink / PlayerBase var4 boost.
    float source_energy_seconds{};
    // Optional trailer; do not alter the legacy serialized body.
    alignas(4) minidayz::items::LoadedAmmoSnapshot loaded_ammo{};
    std::array<items::WeaponItemState,2> equipped_weapon_state{};
    items::SourceSurvivalSnapshot source_survival{};
    // Root fanghuafu_check var20: the reinforced vest liner is its own
    // durability value. Appended last so every earlier field offset and the
    // fixed serialized body stay byte-compatible.
    minidayz::items::EquipmentLinerSnapshot equipment_liner{};
    // Root 797144812481933 / 912026894127838 / 368947078411327: terminal
    // fuel, map_fs mode, frame and displaced x. Optional trailer only.
    minidayz::items::SourceRadiationTerminal::Snapshot terminal{};
    // Root item 45 branch 674154730188204 starts the 20s Timer mf.
    // Appended last so the fixed legacy body stays byte-compatible.
    float source_adrenaline_seconds{};
    // Root item 710 branch 606595127523305 starts the 120s Timer ssxs.
    // Appended last so the fixed legacy body stays byte-compatible.
    float source_stimulant_seconds{};
    // Step 4B dynamic source object sidecars. Optional trailer.
    minidayz::items::Step4bRuntimeSnapshot step4b{};
    // Original objects 262 campfires. Optional trailer after step4b.
    minidayz::items::CampfireSystem::Snapshot campfires{};
    // Step 4B karma, Q_status and repaired vehicle state. Optional next trailer.
    minidayz::items::Step4bProgressSnapshot progress{};
    // Original Fuel Pack object 1390 var6 fuel, default 100, range 0..200.
    // Optional trailer; older saves start at the source default 100.
    float source_fuel_pack_fuel{100.0f};
    // World rules bits: 1 = perk_wxnj Immortal, 2 = perk_xgzz Blood Bath.
    // Optional trailer; older saves default to 0.
    std::uint8_t source_world_rules{};
    // Unity 3.0.2 map options (16/32/64, extract chernarus64, locations).
    // Optional trailer; older saves default to the classic 16x16 map.
    minidayz::SourceMapOptions source_map_options{};
    // Unity 3.0.2 lockpick house-door locks (object 349). Optional trailer
    // stores sorted native runtime UIDs; older saves have no locked doors.
    std::vector<std::uint64_t> source_locked_house_doors{};
    // Unity 3.0.2 Compass HUD active state (mdz_compass). Optional trailer
    // prefix 0x3d stores one byte; older saves start with no compass active.
    std::uint8_t source_compass_active{};
    BasicSavedGame()=default;
    template<class II,class GG,class TT,class SS>
    BasicSavedGame(const BasicSavedGame<II,GG,TT,SS>& b) noexcept { *this=b; }
    template<class II,class GG,class TT,class SS>
    BasicSavedGame& operator=(const BasicSavedGame<II,GG,TT,SS>& b) noexcept {
        magic=b.magic;
        version=b.version;
        seed=b.seed;
        player=b.player;
        inventory=b.inventory;
        equipment=b.equipment;
        ground_loot=b.ground_loot;
        tents=b.tents;
        pending_item_use=b.pending_item_use;
        perks=b.perks;
        satchel=b.satchel;
        equipment_fraction=b.equipment_fraction;
        equipment_liner=b.equipment_liner;
        terminal=b.terminal;
        stashes=b.stashes;
        source_time=b.source_time;
        source_rain=b.source_rain;
        source_loot=b.source_loot;
        pending_craft=b.pending_craft;
        world_level=b.world_level;
        quick_pistol=b.quick_pistol;
        source_energy_seconds=b.source_energy_seconds;
        source_adrenaline_seconds=b.source_adrenaline_seconds;
        source_stimulant_seconds=b.source_stimulant_seconds;
        step4b=b.step4b;
        campfires=b.campfires;
        progress=b.progress;
        source_fuel_pack_fuel=b.source_fuel_pack_fuel;
        source_world_rules=b.source_world_rules;
        source_map_options=b.source_map_options;
        source_locked_house_doors=b.source_locked_house_doors;
        source_compass_active=b.source_compass_active;
        loaded_ammo=b.loaded_ammo;
        equipped_weapon_state=b.equipped_weapon_state;
        source_survival=b.source_survival;
        return *this;
    }
};
using SavedGame=BasicSavedGame<items::InventorySnapshot,items::GroundLootSnapshot,items::TentStorageSnapshot,items::StashStorageSnapshot>;
using LegacySavedGame=BasicSavedGame<items::LegacyInventorySnapshot,items::LegacyGroundLootSnapshot,items::LegacyTentStorageSnapshot,items::LegacyStashStorageSnapshot>;


bool load_saved_game(SavedGame& save, BridgePosition* bridge=nullptr,
                     WorldVisualSlot* visual_slot=nullptr) noexcept;
bool load_saved_game_from_path(SavedGame& save, const char* path, BridgePosition* bridge=nullptr,
                               WorldVisualSlot* visual_slot=nullptr) noexcept;

bool write_saved_game(std::uint32_t seed,
                      const PlayerState& player,
                      const items::InventorySystem& inventory,
                      const items::EquipmentSystem& equipment,
                      const items::GroundLootSystem& ground_loot,
                      const items::TentStorageSystem& tents,
                      const items::ItemUseRuntime* item_use = nullptr,
                      const items::SourcePerkSystem* perks = nullptr,
                      const items::StashStorageSystem* stashes = nullptr,
                      const items::SourceDayNightClock* source_time = nullptr,
                      const items::SourceRainTimer* source_rain = nullptr,
                      const items::SourceLootTimer* source_loot = nullptr,
                      const PendingCraftSnapshot* pending_craft = nullptr,
                      std::uint8_t world_level = 0,
                      const stage1::SourceEnergyDrinkBoost* source_energy = nullptr,
                      bool legacy_world_generation = false,
                      bool legacy_split_roads = false,
                      bool legacy_crash_coordinates = false,
                      bool legacy_site_generation = false,
                      bool legacy_start_order = false,
                      bool legacy_category3_events = false,
                      bool legacy_category5_events = false,
                      bool legacy_category46_events = false,
                      bool legacy_category7_events = false,
                      bool legacy_exact_crash_selection = false,
                      bool legacy_active_location_events = false, const BridgePosition* bridge=nullptr,
                      bool legacy_service_quotas = false,
                      WorldVisualSlot visual_slot = WorldVisualSlot::legacy,
                      bool legacy_service_locations = false,
                      const items::SourceSurvivalState* survival = nullptr,
                      const items::SourceRadiationTerminal::Snapshot* terminal = nullptr,
                      const stage1::SourceAdrenaline* source_adrenaline = nullptr,
                      const stage1::SourceStimulant* source_stimulant = nullptr,
                      const items::Step4bRuntimeSnapshot* step4b = nullptr,
                      const items::CampfireSystem::Snapshot* campfires = nullptr,
                      const items::Step4bProgressSnapshot* progress = nullptr,
                      const float* fuel_pack_fuel = nullptr,
                      std::uint8_t world_rules = 0,
                      const SourceMapOptions* source_map_options = nullptr,
                      const std::vector<std::uint64_t>* source_locked_house_doors = nullptr,
                      bool source_compass_active = false) noexcept;

bool write_saved_game_to_paths(std::uint32_t seed,
                               const PlayerState& player,
                               const items::InventorySystem& inventory,
                               const items::EquipmentSystem& equipment,
                               const items::GroundLootSystem& ground_loot,
                               const items::TentStorageSystem& tents,
                               const char* target_path,
                               const char* temporary_path,
                               const items::ItemUseRuntime* item_use = nullptr,
                               const items::SourcePerkSystem* perks = nullptr,
                      const items::StashStorageSystem* stashes = nullptr,
                      const items::SourceDayNightClock* source_time = nullptr,
                      const items::SourceRainTimer* source_rain = nullptr,
                      const items::SourceLootTimer* source_loot = nullptr,
                      const PendingCraftSnapshot* pending_craft = nullptr,
                      std::uint8_t world_level = 0,
                      const stage1::SourceEnergyDrinkBoost* source_energy = nullptr,
                      bool legacy_world_generation = false,
                      bool legacy_split_roads = false,
                      bool legacy_crash_coordinates = false,
                      bool legacy_site_generation = false,
                      bool legacy_start_order = false,
                      bool legacy_category3_events = false,
                      bool legacy_category5_events = false,
                      bool legacy_category46_events = false,
                      bool legacy_category7_events = false,
                      bool legacy_exact_crash_selection = false,
                      bool legacy_active_location_events = false, const BridgePosition* bridge=nullptr,
                      bool legacy_service_quotas = false,
                      WorldVisualSlot visual_slot = WorldVisualSlot::legacy,
                                                     bool legacy_service_locations = false,
                               const items::SourceSurvivalState* survival = nullptr,
                               const items::SourceRadiationTerminal::Snapshot* terminal = nullptr,
                                                     const stage1::SourceAdrenaline* source_adrenaline = nullptr,
                               const stage1::SourceStimulant* source_stimulant = nullptr,
                               const items::Step4bRuntimeSnapshot* step4b = nullptr,
                               const items::CampfireSystem::Snapshot* campfires = nullptr,
                               const items::Step4bProgressSnapshot* progress = nullptr,
                               const float* fuel_pack_fuel = nullptr,
                               std::uint8_t world_rules = 0,
                               const SourceMapOptions* source_map_options = nullptr,
                               const std::vector<std::uint64_t>* source_locked_house_doors = nullptr,
                               bool source_compass_active = false) noexcept;
} // namespace minidayz::persistence
