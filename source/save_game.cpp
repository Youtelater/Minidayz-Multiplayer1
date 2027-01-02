#include "minidayz/save_game.hpp"
#include "minidayz/source_combat_extra.hpp"
#include "minidayz/world.hpp"
#include "minidayz/crafting.hpp"
#include <array>
#include <algorithm>
#include <vector>
#include <cstddef>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <sys/stat.h>

namespace minidayz::persistence {

// Legacy struct layouts and migrations are deliberately identical to the
// in-game save writer in the previous 3DS executable.
constexpr const char* kSavePath = "sdmc:/3ds/Minidayz/world.sav";
constexpr const char* kSaveTempPath = "sdmc:/3ds/Minidayz/world.tmp";

struct LegacyInventorySlotV3 {
    std::uint16_t item_id{};
    std::uint16_t count{};
};

struct LegacyInventorySnapshotV3 {
    std::array<LegacyInventorySlotV3, minidayz::items::kLegacyInventorySlotCount> slots{};
    std::uint16_t capacity{static_cast<std::uint16_t>(minidayz::items::kInventorySlotCount)};
    std::uint16_t equipped_backpack{};
};

struct LegacyEquipmentSnapshotV3 {
    std::array<std::uint16_t, minidayz::items::kEquipmentSlotCount> item_ids{};
};

static_assert(sizeof(LegacyInventorySlotV3) == 4, "v3 inventory slot ABI changed");
static_assert(sizeof(LegacyInventorySnapshotV3) == 132, "v3 inventory snapshot ABI changed");
static_assert(sizeof(LegacyEquipmentSnapshotV3) == 14, "v3 equipment snapshot ABI changed");

// The old v5 layout is read as a complete struct, preserving C++ alignment
// padding between EquipmentSnapshot and GroundLootSnapshot.
// All v5-v20 native saves wrote exactly 64 ground-item cells.
// Keep their disk ABI untouched while v21 expands the room for original
// building loot. The old fixed-size array is part of the on-disk format.
struct LegacyGroundLootSnapshotV20 {
    std::array<minidayz::items::LegacyGroundLootEntry,64> entries{};
    std::uint16_t count{};
};
inline minidayz::items::GroundLootSnapshot migrate_ground_v20(
    const LegacyGroundLootSnapshotV20& old) noexcept {
    minidayz::items::GroundLootSnapshot out{};
    out.count=old.count;
    for(std::size_t i=0;i<old.entries.size();++i)
        out.entries[i]=old.entries[i];
    return out;
}

struct SavedGameV5 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
};

// Version 7 persisted timed medical item actions, before perk progression.
struct SavedGameV7 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
};

// V8 stored only Camel and Hamster, before the remaining source perk levels.
// Keep the exact native C++ v8 field order and layout for backward loading.
struct LegacyPerkSnapshotV8 {
    std::uint32_t experience_points{};
    std::uint32_t perk_cost{100};
    std::uint16_t perks_learnt_count{};
    std::uint8_t camel_level{};
    std::uint8_t hamster_level{};
};
struct SavedGameV8 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    LegacyPerkSnapshotV8 perks{};
};
static_assert(sizeof(LegacyPerkSnapshotV8) == 12,
              "v8 perk layout changed");

// V9 persisted all 16 original perks, before the separate satchel slot.
struct SavedGameV9 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
};

// v10 and v11 share the previous save ABI before equipped fractions.
struct SavedGameV11 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
};

// v12 added worn fractional durability; v13 adds independent Supplies Stash.
struct SavedGameV12 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
};

// Version 14 persisted six-slot stashes, but not the original world clock.
struct SavedGameV14 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
};

// Version 15 stored source day/night phase but not the recurring
// original Rain timer. Preserve its exact native binary layout for migration.
struct SavedGameV15 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
};

// v16 saved the rain timer but not the independent Check_loot timer.
struct SavedGameV16 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
    minidayz::items::SourceRainTimerSnapshot source_rain{};
};

// Exact v17 on-disk layout, before persisting a pending craft.
struct SavedGameV17 {
    std::uint32_t magic{}, version{}, seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
    minidayz::items::SourceRainTimerSnapshot source_rain{};
    minidayz::items::SourceLootTimerSnapshot source_loot{};
};
// v19 persisted CurrentLevel, before the MP quick-pistol slot was added.
// Keep this exact original prefix and tail padding for older .sav migration.
struct SavedGameV19 {
    std::uint32_t magic{},version{},seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
    minidayz::items::SourceRainTimerSnapshot source_rain{};
    minidayz::items::SourceLootTimerSnapshot source_loot{};
    PendingCraftSnapshot pending_craft{};
    std::uint8_t world_level{};
};
// Exact preceding v20 on-disk representation (64 ground loot entries).
struct SavedGameV20 {
    std::uint32_t magic{},version{},seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
    minidayz::items::SourceRainTimerSnapshot source_rain{};
    minidayz::items::SourceLootTimerSnapshot source_loot{};
    PendingCraftSnapshot pending_craft{};
    std::uint8_t world_level{};
    minidayz::items::QuickPistolSnapshot quick_pistol{};
};
static_assert(offsetof(SavedGameV19,world_level)==
              offsetof(SavedGameV20,world_level),
              "v19 world level offset changed; do not corrupt existing saves");
// SavedGameV19 ends with alignment padding. The four-byte v20 quick
// pistol can fit inside that padding without enlarging the struct; its
// position is validated here, and the versioned loader never interprets
// old padding as an equipped handgun.
static_assert(offsetof(SavedGameV20,quick_pistol)>
              offsetof(SavedGameV19,world_level),
              "v20 quick slot must follow the old world level byte");
static_assert(offsetof(SavedGameV20,quick_pistol)+
              sizeof(minidayz::items::QuickPistolSnapshot)<=sizeof(SavedGameV20),
              "v20 quick slot must fit inside the new save layout");

// Exact v21 native save layout, before persisting the original Edrink
// PlayerBase var4 timer. Keep the prefix unchanged for old Continue files.
struct SavedGameV21 {
    std::uint32_t magic{},version{},seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    minidayz::items::LegacyGroundLootSnapshot ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
    minidayz::items::SourceRainTimerSnapshot source_rain{};
    minidayz::items::SourceLootTimerSnapshot source_loot{};
    PendingCraftSnapshot pending_craft{};
    std::uint8_t world_level{};
    minidayz::items::QuickPistolSnapshot quick_pistol{};
};
static_assert(offsetof(LegacySavedGame,source_energy_seconds)==sizeof(SavedGameV21),
    "v22 Edrink timer must follow the complete v21 native file");

// v18 persisted pending crafting but not the active source map level.
struct SavedGameV18 {
    std::uint32_t magic{},version{},seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
    minidayz::items::ItemUseRuntimeSnapshot pending_item_use{};
    minidayz::items::SourcePerkSnapshot perks{};
    minidayz::items::SatchelSnapshot satchel{};
    minidayz::items::EquipmentFractionSnapshot equipment_fraction{};
    minidayz::items::LegacyStashStorageSnapshot stashes{};
    minidayz::items::SourceDayNightSnapshot source_time{};
    minidayz::items::SourceRainTimerSnapshot source_rain{};
    minidayz::items::SourceLootTimerSnapshot source_loot{};
    PendingCraftSnapshot pending_craft{};
};

bool valid_pending_craft(const PendingCraftSnapshot& craft) noexcept {
    if (craft.recipe_index == 0xffffu)
        return craft.seconds_remaining == 0.0f;
    const auto* recipe = craft.recipe_index < minidayz::items::kSourceCraftRecipeCount
        ? &minidayz::items::kSourceCraftRecipes[craft.recipe_index] : nullptr;
    return recipe && recipe->delay_seconds > 0.0f &&
        std::isfinite(craft.seconds_remaining) &&
        craft.seconds_remaining > 0.0f &&
        craft.seconds_remaining <= recipe->delay_seconds;
}

// Version 6 introduced native persistent tents, before timed medical actions.
struct SavedGameV6 {
    std::uint32_t magic{};
    std::uint32_t version{};
    std::uint32_t seed{};
    minidayz::PlayerState player{};
    minidayz::items::LegacyInventorySnapshot inventory{};
    minidayz::items::EquipmentSnapshot equipment{};
    LegacyGroundLootSnapshotV20 ground_loot{};
    minidayz::items::LegacyTentStorageSnapshot tents{};
};

minidayz::items::InventorySnapshot migrate_inventory_v3(
    const LegacyInventorySnapshotV3& legacy) noexcept {
    minidayz::items::InventorySnapshot result{};
    result.capacity = legacy.capacity;
    result.equipped_backpack = legacy.equipped_backpack;
    result.equipped_backpack_condition = legacy.equipped_backpack == 0
        ? 100 : minidayz::items::source_default_condition(legacy.equipped_backpack);
    for (std::size_t i = 0; i < legacy.slots.size(); ++i) {
        const auto item_id = legacy.slots[i].item_id;
        const std::uint8_t condition = item_id == 0
            ? static_cast<std::uint8_t>(100)
            : minidayz::items::source_default_condition(item_id);
        result.slots[i] = {item_id, legacy.slots[i].count, condition};
    }
    return result;
}

minidayz::items::EquipmentSnapshot migrate_equipment_v3(
    const LegacyEquipmentSnapshotV3& legacy) noexcept {
    minidayz::items::EquipmentSnapshot result{};
    result.item_ids = legacy.item_ids;
    for (std::size_t i = 0; i < legacy.item_ids.size(); ++i) {
        result.conditions[i] = legacy.item_ids[i] == 0
            ? 100 : minidayz::items::source_default_condition(legacy.item_ids[i]);
    }
    return result;
}

bool consume_legacy_padding(std::FILE* file, std::size_t bytes) noexcept {
    unsigned char padding[3]{};
    return bytes <= sizeof(padding) &&
        (bytes == 0 || std::fread(padding, 1, bytes, file) == bytes);
}

// Same survivor record and generation version, followed by bridge-local XY.
inline constexpr std::uint32_t kBridgeSaveMagic=0x4d444252u;
inline constexpr std::uint32_t kUndergroundSaveMagic=0x4d445547u;
constexpr int kWorldVisualSlotPrefix=0x56;
constexpr int kBagConditionPrefix=0x42;
constexpr int kReloadAmmoPrefix=0x52;
constexpr int kWeaponStatePrefix=0x57;
constexpr int kSurvivalStatePrefix=0x53;
constexpr int kWoundTimerPrefix=0x44;
static_assert(sizeof(items::SourceAccessory)==4);
constexpr int kIsolationPrefix=0x49;
constexpr int kRadiationMedicationPrefix=0x4c;
// Root fanghuafu_check var20: independent reinforced vest liner.
constexpr int kLinerPrefix=0x4e;
// Root 797144812481933 terminal fuel plus map_fs state.
constexpr int kTerminalPrefix=0x54;
// Root item 45 branch 674154730188204 Timer mf, 20 seconds.
constexpr int kAdrenalinePrefix=0x41;
// Root item 710 branch 606595127523305 Timer ssxs, 120 seconds.
constexpr int kStimulantPrefix=0x43;
// Step 4B runtime sidecar snapshot.
constexpr int kStep4bPrefix=0x34;
// Original campfire objects 262. Optional trailer after step4b.
constexpr int kCampfirePrefix=0x35;
// Step 4B karma, Q_status and vehicle repair state. Optional trailer.
constexpr int kProgressPrefix=0x36;
// Original Fuel Pack object 1390 var6 fuel. Optional trailer.
constexpr int kFuelPackPrefix=0x37;
// Source World Rule flags: Immortal (perk_wxnj) and Blood Bath (perk_xgzz).
constexpr int kWorldRulesPrefix=0x38;
// Unity 3.0.2 map options. Optional trailer after world rules.
constexpr int kMapOptionsPrefix=0x39;
// Unity 3.0.2 weapon attachment state var22/var23 (PMAG D-50, Harris
// bipod, bayonet condition). Optional sparse trailer after map options.
constexpr int kWeaponVarPrefix=0x3a;
// Unity 3.0.2 ALICE Backpack 463 extends the inventory past the legacy
// 32-slot snapshot. Optional trailer after weapon variables carries the
// item fields for slots 32..55; the legacy body stays byte-compatible.
constexpr int kInventoryOverflowPrefix=0x3b;
// Unity 3.0.2 lockpick house-door locks (object 349). Optional trailer after
// inventory overflow stores sorted native runtime UIDs.
constexpr int kHouseDoorLocksPrefix=0x3c;
// Unity 3.0.2 Compass HUD active state (mdz_compass). Optional trailer after
// house-door locks stores one byte (0 inactive, 1 active).
constexpr int kCompassPrefix=0x3d;
constexpr std::size_t kMaxHouseDoorLocks=512u;
bool map_options_are_default(const SourceMapOptions& o) noexcept {
    return o.map_big==0 && o.map_loc_mult==2 &&
        o.map_static==kSourceMapStaticNone && !o.seed_pubg && !o.map_fs;
}
std::uint8_t map_options_flags(const SourceMapOptions& o) noexcept {
    return static_cast<std::uint8_t>((o.seed_pubg?1u:0u)|(o.map_fs?2u:0u));
}
bool read_terminal_state(std::FILE* f,items::SourceRadiationTerminal::Snapshot& s) noexcept {
    int fuel=0,active=0,map_fs=0,phase=0;
    if(std::fread(&fuel,sizeof(int),1,f)!=1 ||
       std::fread(&active,sizeof(int),1,f)!=1 ||
       std::fread(&map_fs,sizeof(int),1,f)!=1 ||
       std::fread(&phase,sizeof(int),1,f)!=1 ||
       std::fread(&s.x,sizeof(float),1,f)!=1)return false;
    if(active<0 || active>1 || map_fs<0 || map_fs>1 ||
       phase<0 || phase>2)return false;
    s.fuel=fuel;
    s.active=active!=0;
    s.map_fs=map_fs!=0;
    s.phase=static_cast<items::SourceRadiationTerminal::Phase>(phase);
    return items::SourceRadiationTerminal::valid(s);
}
bool write_terminal_state(std::FILE* f,const items::SourceRadiationTerminal::Snapshot& s) noexcept {
    const int fuel=s.fuel,active=s.active?1:0,map_fs=s.map_fs?1:0,
        phase=static_cast<int>(s.phase);
    return std::fwrite(&fuel,sizeof(int),1,f)==1 &&
           std::fwrite(&active,sizeof(int),1,f)==1 &&
           std::fwrite(&map_fs,sizeof(int),1,f)==1 &&
           std::fwrite(&phase,sizeof(int),1,f)==1 &&
           std::fwrite(&s.x,sizeof(float),1,f)==1;
}
bool read_survival_state(std::FILE* f,items::SourceSurvivalSnapshot& s) noexcept {
    if(std::fread(&s.resistance,sizeof(float),1,f)!=1 ||
       std::fread(&s.immune_seconds,sizeof(float),1,f)!=1 ||
       std::fread(&s.smoked_seconds,sizeof(float),1,f)!=1 ||
       std::fread(s.regeneration_waits.data(),sizeof(float),s.regeneration_waits.size(),f)!=s.regeneration_waits.size())return false;
    const int sick=std::fgetc(f),active=std::fgetc(f);
    if(sick==EOF || active==EOF)return false;
    s.cold_sickness=static_cast<std::uint8_t>(sick);
    s.regeneration_active=static_cast<std::uint8_t>(active);
    return items::SourceSurvivalState::valid(s);
}
bool write_survival_state(std::FILE* f,const items::SourceSurvivalSnapshot& s) noexcept {
    return std::fwrite(&s.resistance,sizeof(float),1,f)==1 &&
       std::fwrite(&s.immune_seconds,sizeof(float),1,f)==1 &&
       std::fwrite(&s.smoked_seconds,sizeof(float),1,f)==1 &&
       std::fwrite(s.regeneration_waits.data(),sizeof(float),s.regeneration_waits.size(),f)==s.regeneration_waits.size() &&
       std::fputc(s.cold_sickness,f)!=EOF && std::fputc(s.regeneration_active,f)!=EOF;
}
template<class Save,class F>
bool visit_weapon_states(Save& s,F f) noexcept {
    for(auto& item:s.inventory.slots)if(!f(item.weapon))return false;
    for(auto& entry:s.ground_loot.entries)if(!f(entry.item.weapon))return false;
    for(auto& tent:s.tents.tents)for(auto& item:tent.items)if(!f(item.weapon))return false;
    for(auto& stash:s.stashes.stashes)for(auto& item:stash.items)if(!f(item.weapon))return false;
    for(auto& w:s.equipped_weapon_state)if(!f(w))return false;
    return true;
}
bool write_weapon_state(std::FILE* f,const items::WeaponItemState& w) noexcept {
    return std::fwrite(&w.loaded.ammo,sizeof(w.loaded.ammo),1,f)==1 &&
        std::fwrite(&w.loaded.count,sizeof(w.loaded.count),1,f)==1 &&
        std::fputc(w.scope,f)!=EOF && std::fputc(w.silencer,f)!=EOF &&
        std::fputc(w.belt,f)!=EOF && std::fputc(w.grip,f)!=EOF &&
        std::fputc(w.launcher_loaded,f)!=EOF;
}
bool read_weapon_state(std::FILE* f,items::WeaponItemState& w) noexcept {
    if(std::fread(&w.loaded.ammo,sizeof(w.loaded.ammo),1,f)!=1 ||
       std::fread(&w.loaded.count,sizeof(w.loaded.count),1,f)!=1)return false;
    for(auto* v:{&w.scope,&w.silencer,&w.belt,&w.grip,&w.launcher_loaded}){
        int x=std::fgetc(f);if(x==EOF)return false;*v=static_cast<std::uint8_t>(x);
    }
    return true;
}
template<class Save>
bool write_inventory_overflow_trailer(std::FILE* f,const Save& save) noexcept {
    const auto legacy=static_cast<std::size_t>(
        minidayz::items::kLegacyInventorySlotCount);
    const auto maximum=static_cast<std::size_t>(
        minidayz::items::kMaximumInventorySlotCount);
    const auto capacity=std::min<std::size_t>(save.inventory.capacity,maximum);
    if(capacity<=legacy)return true;
    const auto count=capacity-legacy;
    if(count>255u || std::fputc(kInventoryOverflowPrefix,f)==EOF ||
       std::fputc(static_cast<int>(count),f)==EOF)return false;
    for(std::size_t i=0;i<count;++i){
        const auto& slot=save.inventory.slots[legacy+i];
        if(std::fwrite(&slot.item_id,sizeof(slot.item_id),1,f)!=1 ||
           std::fwrite(&slot.count,sizeof(slot.count),1,f)!=1 ||
           std::fputc(slot.condition,f)==EOF ||
           std::fputc(slot.fractional_loss,f)==EOF)return false;
    }
    return true;
}
template<class Save>
bool house_door_locks_valid(const Save& save) noexcept {
    if(save.source_locked_house_doors.size()>kMaxHouseDoorLocks)return false;
    std::uint64_t previous=0;
    for(const auto uid:save.source_locked_house_doors){
        if(uid==0 || (previous!=0 && uid<=previous))return false;
        previous=uid;
    }
    return true;
}
template<class Save>
bool write_house_door_lock_trailer(std::FILE* f,const Save& save) noexcept {
    const auto& locks=save.source_locked_house_doors;
    if(locks.empty())return true;
    const std::uint32_t count=static_cast<std::uint32_t>(locks.size());
    if(std::fputc(kHouseDoorLocksPrefix,f)==EOF ||
       std::fwrite(&count,sizeof(count),1,f)!=1)return false;
    for(const auto uid:locks)
        if(std::fwrite(&uid,sizeof(uid),1,f)!=1)return false;
    return true;
}
template<class Save>
bool write_compass_trailer(std::FILE* f,const Save& save) noexcept {
    if(save.source_compass_active==0u)return true;
    if(save.source_compass_active>1u)return false;
    return std::fputc(kCompassPrefix,f)!=EOF &&
           std::fputc(static_cast<int>(save.source_compass_active),f)!=EOF;
}
template<class Save>
bool write_weapon_var_trailer(std::FILE* f,const Save& save) noexcept {
    std::uint32_t count=0;
    visit_weapon_states(save,[&](const auto& w){
        if(w.var22 || w.var23)++count;
        return true;
    });
    if(!count)return true;
    if(std::fputc(kWeaponVarPrefix,f)==EOF ||
       std::fwrite(&count,sizeof(count),1,f)!=1)return false;
    std::uint32_t ordinal=0;
    return visit_weapon_states(save,[&](const auto& w){
        const std::uint32_t current=ordinal++;
        if(!w.var22 && !w.var23)return true;
        return std::fwrite(&current,sizeof(current),1,f)==1 &&
            std::fputc(w.var22,f)!=EOF && std::fputc(w.var23,f)!=EOF;
    });
}

constexpr std::size_t kSavedGameBodyBytes=offsetof(LegacySavedGame,loaded_ammo);
static_assert(kSavedGameBodyBytes==offsetof(LegacySavedGame,source_energy_seconds)+sizeof(float),
              "Keep pre-reload save body unchanged");

bool load_saved_game_from_path(SavedGame& save, const char* path, BridgePosition* bridge,
                               WorldVisualSlot* visual_slot) noexcept {
    if (!path || path[0] == '\0') return false;
    std::FILE* file = std::fopen(path, "rb");
    if (!file) return false;
    // The current 512-entry save and its validation copies do not belong
    // on the small ARM11 main stack (especially during boot).
    auto candidate_buffer=std::unique_ptr<SavedGame>(new(std::nothrow) SavedGame{});
    if(!candidate_buffer){std::fclose(file);return false;}
    auto& candidate=*candidate_buffer;
    const bool header_ok =
        std::fread(&candidate.magic, sizeof(candidate.magic), 1, file) == 1 &&
        std::fread(&candidate.version, sizeof(candidate.version), 1, file) == 1 &&
        std::fread(&candidate.seed, sizeof(candidate.seed), 1, file) == 1;
    bool body_ok = false;
    if (header_ok && candidate.version == 1u) {
        // Migrate the previous player-only save format without discarding it.
        body_ok = std::fread(&candidate.player, sizeof(candidate.player), 1, file) == 1;
        candidate.inventory = {};
        candidate.equipment = {};
    } else if (header_ok && (candidate.version == 2u || candidate.version == 3u)) {
        LegacyInventorySnapshotV3 legacy_inventory{};
        body_ok =
            std::fread(&candidate.player, sizeof(candidate.player), 1, file) == 1 &&
            std::fread(&legacy_inventory, sizeof(legacy_inventory), 1, file) == 1;
        if (body_ok) candidate.inventory = migrate_inventory_v3(legacy_inventory);
        if (body_ok && candidate.version == 3u) {
            LegacyEquipmentSnapshotV3 legacy_equipment{};
            body_ok = std::fread(&legacy_equipment, sizeof(legacy_equipment), 1, file) == 1;
            if (body_ok) candidate.equipment = migrate_equipment_v3(legacy_equipment);
        } else {
            candidate.equipment = {};
        }
        if (body_ok) {
            const std::size_t legacy_bytes = 3 * sizeof(std::uint32_t) +
                sizeof(minidayz::PlayerState) + sizeof(LegacyInventorySnapshotV3) +
                (candidate.version == 3u ? sizeof(LegacyEquipmentSnapshotV3) : 0);
            const std::size_t padding = (4 - (legacy_bytes % 4)) % 4;
            body_ok = consume_legacy_padding(file, padding);
        }
    } else if (header_ok && candidate.version == 4u) {
        // Version 4 persisted player, inventory and equipment; ground loot was
        // not part of that format, so it starts empty when migrated.
        minidayz::items::LegacyInventorySnapshot old_inventory{};
        body_ok =
            std::fread(&candidate.player, sizeof(candidate.player), 1, file) == 1 &&
            std::fread(&old_inventory, sizeof(old_inventory), 1, file) == 1 &&
            std::fread(&candidate.equipment, sizeof(candidate.equipment), 1, file) == 1;
        candidate.inventory=old_inventory;
        candidate.ground_loot = {};
        if (body_ok) {
            // Version 4 wrote the complete SavedGame struct, including up to
            // three bytes of tail padding required by its 4-byte alignment.
            const std::size_t legacy_bytes = 3 * sizeof(std::uint32_t) +
                sizeof(minidayz::PlayerState) +
                sizeof(minidayz::items::LegacyInventorySnapshot) +
                sizeof(minidayz::items::EquipmentSnapshot);
            const std::size_t padding = (4 - (legacy_bytes % 4)) % 4;
            body_ok = consume_legacy_padding(file, padding);
        }
    } else if (header_ok && candidate.version == 5u) {
        SavedGameV5 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = {};
        }
    } else if (header_ok && candidate.version == 6u) {
        SavedGameV6 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = {};
        }
    } else if (header_ok && candidate.version == 7u) {
        SavedGameV7 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = {};
        }
    } else if (header_ok && candidate.version == 8u) {
        SavedGameV8 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks.experience_points = old.perks.experience_points;
            candidate.perks.perk_cost = old.perks.perk_cost;
            candidate.perks.perks_learnt_count = old.perks.perks_learnt_count;
            candidate.perks.camel_level = old.perks.camel_level;
            candidate.perks.hamster_level = old.perks.hamster_level;
        }
    } else if (header_ok && candidate.version == 9u) {
        SavedGameV9 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = old.perks;
        }
    } else if (header_ok &&
               (candidate.version == 10u || candidate.version == 11u)) {
        SavedGameV11 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = old.perks;
            candidate.satchel = old.satchel;
        }
    } else if (header_ok && candidate.version == 12u) {
        SavedGameV12 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = old.perks;
            candidate.satchel = old.satchel;
            candidate.equipment_fraction = old.equipment_fraction;
        }
    } else if (header_ok &&
               (candidate.version == 13u || candidate.version == 14u)) {
        // v13/v14 share their binary layout; v15 appends original Timer_ALL.
        SavedGameV14 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = old.perks;
            candidate.satchel = old.satchel;
            candidate.equipment_fraction = old.equipment_fraction;
            candidate.stashes = old.stashes;
        }
    } else if (header_ok && candidate.version == 15u) {
        SavedGameV15 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed=old.seed;
            candidate.player=old.player;
            candidate.inventory=old.inventory;
            candidate.equipment=old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents=old.tents;
            candidate.pending_item_use=old.pending_item_use;
            candidate.perks=old.perks;
            candidate.satchel=old.satchel;
            candidate.equipment_fraction=old.equipment_fraction;
            candidate.stashes=old.stashes;
            candidate.source_time=old.source_time;
        }
    } else if (header_ok && candidate.version == 16u) {
        SavedGameV16 old{};
        body_ok = std::fseek(file,0,SEEK_SET)==0 &&
                  std::fread(&old,sizeof(old),1,file)==1;
        if (body_ok) {
            candidate.seed=old.seed;
            candidate.player=old.player;
            candidate.inventory=old.inventory;
            candidate.equipment=old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents=old.tents;
            candidate.pending_item_use=old.pending_item_use;
            candidate.perks=old.perks;
            candidate.satchel=old.satchel;
            candidate.equipment_fraction=old.equipment_fraction;
            candidate.stashes=old.stashes;
            candidate.source_time=old.source_time;
            candidate.source_rain=old.source_rain;
        }
    } else if (header_ok && candidate.version == 17u) {
        SavedGameV17 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = old.perks;
            candidate.satchel = old.satchel;
            candidate.equipment_fraction = old.equipment_fraction;
            candidate.stashes = old.stashes;
            candidate.source_time = old.source_time;
            candidate.source_rain = old.source_rain;
            candidate.source_loot = old.source_loot;
        }
    } else if (header_ok && candidate.version == 18u) {
        SavedGameV18 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed = old.seed;
            candidate.player = old.player;
            candidate.inventory = old.inventory;
            candidate.equipment = old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents = old.tents;
            candidate.pending_item_use = old.pending_item_use;
            candidate.perks = old.perks;
            candidate.satchel = old.satchel;
            candidate.equipment_fraction = old.equipment_fraction;
            candidate.stashes = old.stashes;
            candidate.source_time = old.source_time;
            candidate.source_rain = old.source_rain;
            candidate.source_loot = old.source_loot;
            candidate.pending_craft = old.pending_craft;
            candidate.world_level = 0;
        }
    } else if (header_ok && candidate.version == 19u) {
        SavedGameV19 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if(body_ok){
            candidate.seed=old.seed;
            candidate.player=old.player;
            candidate.inventory=old.inventory;
            candidate.equipment=old.equipment;
            candidate.ground_loot = migrate_ground_v20(old.ground_loot);
            candidate.tents=old.tents;
            candidate.pending_item_use=old.pending_item_use;
            candidate.perks=old.perks;
            candidate.satchel=old.satchel;
            candidate.equipment_fraction=old.equipment_fraction;
            candidate.stashes=old.stashes;
            candidate.source_time=old.source_time;
            candidate.source_rain=old.source_rain;
            candidate.source_loot=old.source_loot;
            candidate.pending_craft=old.pending_craft;
            candidate.world_level=old.world_level;
            candidate.quick_pistol={};
        }
    } else if (header_ok && candidate.version == 20u) {
        SavedGameV20 old{};
        body_ok = std::fseek(file, 0, SEEK_SET) == 0 &&
                  std::fread(&old, sizeof(old), 1, file) == 1;
        if (body_ok) {
            candidate.seed=old.seed;
            candidate.player=old.player;
            candidate.inventory=old.inventory;
            candidate.equipment=old.equipment;
            candidate.ground_loot=migrate_ground_v20(old.ground_loot);
            candidate.tents=old.tents;
            candidate.pending_item_use=old.pending_item_use;
            candidate.perks=old.perks;
            candidate.satchel=old.satchel;
            candidate.equipment_fraction=old.equipment_fraction;
            candidate.stashes=old.stashes;
            candidate.source_time=old.source_time;
            candidate.source_rain=old.source_rain;
            candidate.source_loot=old.source_loot;
            candidate.pending_craft=old.pending_craft;
            candidate.world_level=old.world_level;
            candidate.quick_pistol=old.quick_pistol;
        }
    } else if (header_ok && candidate.version == 21u) {
        auto old_buffer=std::unique_ptr<SavedGameV21>(new(std::nothrow) SavedGameV21{});
        if(!old_buffer){std::fclose(file);return false;}
        auto& old=*old_buffer;
        body_ok=std::fseek(file,0,SEEK_SET)==0 &&
                std::fread(&old,sizeof(old),1,file)==1;
        if(body_ok) {
            // Assign every persisted field from the exact original
            // v21 layout. Never memcpy non-trivial C++ save types or
            // reinterpret padding as new gameplay state.
            candidate.seed=old.seed;
            candidate.player=old.player;
            candidate.inventory=old.inventory;
            candidate.equipment=old.equipment;
            candidate.ground_loot=old.ground_loot;
            candidate.tents=old.tents;
            candidate.pending_item_use=old.pending_item_use;
            candidate.perks=old.perks;
            candidate.satchel=old.satchel;
            candidate.equipment_fraction=old.equipment_fraction;
            candidate.stashes=old.stashes;
            candidate.source_time=old.source_time;
            candidate.source_rain=old.source_rain;
            candidate.source_loot=old.source_loot;
            candidate.pending_craft=old.pending_craft;
            candidate.world_level=old.world_level;
            candidate.quick_pistol=old.quick_pistol;
            candidate.source_energy_seconds=0.0f;
        }
    } else if (header_ok && (candidate.version == 22u || candidate.version == 23u || candidate.version == 24u || candidate.version == 25u || candidate.version == 26u || candidate.version == 27u || candidate.version == 28u || candidate.version == 29u || candidate.version == 30u || candidate.version == 31u || candidate.version == 32u || candidate.version == 33u || candidate.version == 34u || candidate.version == kSaveVersion)) {
        auto wire=std::unique_ptr<LegacySavedGame>(new(std::nothrow) LegacySavedGame{});
        body_ok=wire && std::fseek(file,0,SEEK_SET)==0 && std::fread(wire.get(),kSavedGameBodyBytes,1,file)==1;
        if(body_ok)candidate=*wire;
    }
    BridgePosition local{};
    if (candidate.magic==kBridgeSaveMagic || candidate.magic==kUndergroundSaveMagic) {
        const bool underground=candidate.magic==kUndergroundSaveMagic;
        body_ok=body_ok && candidate.version>=22 &&
            std::fread(&local.x,sizeof(local.x),1,file)==1 &&
            std::fread(&local.y,sizeof(local.y),1,file)==1;
        if (body_ok && underground)
            body_ok=std::fread(&local.area,sizeof(local.area),1,file)==1 &&
                local.area!=Passage::bridge && candidate.world_level>0 &&
                (local.area!=Passage::final_stand || candidate.world_level>=4);
        if (!underground) body_ok=body_ok && candidate.world_level<5;
        body_ok=body_ok && BridgeCrossing::valid_position(local);
        candidate.magic=kSaveMagic;
    }
    auto slot=WorldVisualSlot::legacy;
    int next=std::fgetc(file);
    if (body_ok && candidate.version>=22 && next==kWorldVisualSlotPrefix) {
        const int value=std::fgetc(file);
        if (value==static_cast<int>(WorldVisualSlot::first) ||
            value==static_cast<int>(WorldVisualSlot::second)) {
            slot=static_cast<WorldVisualSlot>(value);
            next=std::fgetc(file);
        }
    }
    // These bytes occupied padding in older snapshots. Only use the values
    // from the optional save extension, including on older world versions.
    candidate.inventory.equipped_backpack_fractional_loss = 0;
    candidate.satchel.fractional_loss = 0;
    if (body_ok && candidate.version >= 22 && next == kBagConditionPrefix) {
        const int backpack_fraction = std::fgetc(file);
        const int satchel_fraction = std::fgetc(file);
        body_ok = backpack_fraction != EOF && satchel_fraction != EOF;
        if (body_ok) {
            candidate.inventory.equipped_backpack_fractional_loss =
                static_cast<std::uint8_t>(backpack_fraction);
            candidate.satchel.fractional_loss = static_cast<std::uint8_t>(satchel_fraction);
            next = std::fgetc(file);
        }
    }
    candidate.loaded_ammo={};
    if(body_ok && candidate.version>=22 && next==kReloadAmmoPrefix){
        body_ok=std::fread(&candidate.loaded_ammo,sizeof(candidate.loaded_ammo),1,file)==1;
        if(body_ok)next=std::fgetc(file);
    }
    candidate.equipped_weapon_state[0].loaded=candidate.loaded_ammo.primary;
    candidate.equipped_weapon_state[1].loaded=candidate.loaded_ammo.quick;
    if(body_ok && candidate.version>=22 && next==kWeaponStatePrefix){
        body_ok=visit_weapon_states(candidate,[&](auto& w){return read_weapon_state(file,w);});
        if(body_ok)next=std::fgetc(file);
    }
    for(std::size_t i=0;i<2;++i){
        const auto& a=candidate.equipped_weapon_state[i].loaded;
        const auto& b=i?candidate.loaded_ammo.quick:candidate.loaded_ammo.primary;
        if(a.ammo!=b.ammo || a.count!=b.count)body_ok=false;
    }
    candidate.source_survival={}; // older saves did not expose these fields
    if(body_ok && candidate.version>=22 && next==kSurvivalStatePrefix){
        body_ok=read_survival_state(file,candidate.source_survival);
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && candidate.version>=22 && next==kWoundTimerPrefix){
        body_ok=std::fread(&candidate.source_survival.wound_seconds,sizeof(float),1,file)==1 &&
            items::SourceSurvivalState::valid(candidate.source_survival);
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && candidate.version>=22 && next==kRadiationMedicationPrefix){
        body_ok=std::fread(&candidate.source_survival.radiation_medication_seconds,sizeof(float),1,file)==1 &&
            items::SourceSurvivalState::valid(candidate.source_survival);
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && candidate.version>=22 && next==kIsolationPrefix){
        body_ok=std::fread(&candidate.source_survival.isolation_cycle_seconds,sizeof(float),1,file)==1 &&
            std::fread(candidate.source_survival.accessories.data(),sizeof(items::SourceAccessory),2,file)==2 &&
            items::SourceSurvivalState::valid(candidate.source_survival);
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && candidate.version>=22 && next==kLinerPrefix){
        body_ok=std::fread(&candidate.equipment_liner,sizeof(candidate.equipment_liner),1,file)==1 &&
            candidate.equipment_liner.vest_hundredths>=-1 &&
            candidate.equipment_liner.vest_hundredths<=10000;
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && candidate.version>=22 && next==kTerminalPrefix){
        body_ok=read_terminal_state(file,candidate.terminal);
        if(body_ok)next=std::fgetc(file);
    }
    candidate.source_adrenaline_seconds=0.0f;
    if(body_ok && candidate.version>=22 && next==kAdrenalinePrefix){
        body_ok=std::fread(&candidate.source_adrenaline_seconds,sizeof(float),1,file)==1 &&
            minidayz::stage1::SourceAdrenaline::valid(candidate.source_adrenaline_seconds);
        if(body_ok)next=std::fgetc(file);
    }
    candidate.source_stimulant_seconds=0.0f;
    if(body_ok && candidate.version>=22 && next==kStimulantPrefix){
        body_ok=std::fread(&candidate.source_stimulant_seconds,sizeof(float),1,file)==1 &&
            minidayz::stage1::SourceStimulant::valid(candidate.source_stimulant_seconds);
        if(body_ok)next=std::fgetc(file);
    }
    if(!items::reset_step4b_runtime(candidate.step4b)){
        std::fclose(file);
        return false;
    }
    if(body_ok && next==kStep4bPrefix){
        body_ok=std::fread(&candidate.step4b,sizeof(candidate.step4b),1,file)==1 &&
            items::valid_step4b_snapshot(candidate.step4b);
        if(body_ok)next=std::fgetc(file);
    }
    candidate.campfires=items::CampfireSystem::Snapshot{};
    if(body_ok && next==kCampfirePrefix){
        body_ok=std::fread(&candidate.campfires,sizeof(candidate.campfires),1,file)==1 &&
            items::CampfireSystem::valid_snapshot(candidate.campfires);
        if(body_ok)next=std::fgetc(file);
    }
    candidate.progress=items::Step4bProgressSnapshot{};
    if(body_ok && next==kProgressPrefix){
        body_ok=std::fread(&candidate.progress,sizeof(candidate.progress),1,file)==1 &&
            items::valid_step4b_progress(candidate.progress);
        if(body_ok)next=std::fgetc(file);
    }
    candidate.source_fuel_pack_fuel=items::SourceFlamethrower::kStartFuel;
    if(body_ok && next==kFuelPackPrefix){
        body_ok=std::fread(&candidate.source_fuel_pack_fuel,sizeof(float),1,file)==1 &&
            std::isfinite(candidate.source_fuel_pack_fuel) &&
            candidate.source_fuel_pack_fuel>=0.0f &&
            candidate.source_fuel_pack_fuel<=items::SourceFlamethrower::kMaxFuel;
        if(body_ok)next=std::fgetc(file);
    }
    candidate.source_world_rules=0;
    if(body_ok && next==kWorldRulesPrefix){
        body_ok=std::fread(&candidate.source_world_rules,sizeof(candidate.source_world_rules),1,file)==1 &&
            (candidate.source_world_rules&~3u)==0;
        if(body_ok)next=std::fgetc(file);
    }
    candidate.source_map_options={};
    if(body_ok && next==kMapOptionsPrefix){
        std::int16_t map_big=0,map_static=0;
        std::uint8_t map_loc_mult=2,flags=0;
        body_ok=std::fread(&map_big,sizeof(map_big),1,file)==1 &&
            std::fread(&map_static,sizeof(map_static),1,file)==1 &&
            std::fread(&map_loc_mult,sizeof(map_loc_mult),1,file)==1 &&
            std::fread(&flags,sizeof(flags),1,file)==1 &&
            map_big>=0 && map_big<=2 &&
            (map_static==minidayz::kSourceMapStaticNone ||
             map_static==minidayz::kSourceMapStaticChernarus64) &&
            map_loc_mult<=4u && (flags&~3u)==0u;
        if(body_ok){
            candidate.source_map_options.map_big=map_big;
            candidate.source_map_options.map_loc_mult=map_loc_mult;
            candidate.source_map_options.map_static=map_static;
            candidate.source_map_options.seed_pubg=(flags&1u)!=0u;
            candidate.source_map_options.map_fs=(flags&2u)!=0u;
            next=std::fgetc(file);
        }
    }
    if(body_ok && next==kWeaponVarPrefix){
        std::uint32_t count=0;
        body_ok=std::fread(&count,sizeof(count),1,file)==1 && count<=4096u;
        if(body_ok){
            std::uint32_t total=0;
            visit_weapon_states(candidate,[&](const auto&){
                ++total;return true;
            });
            std::uint32_t previous=0;
            bool first=true;
            for(std::uint32_t i=0;body_ok && i<count;++i){
                std::uint32_t ordinal=0;
                body_ok=std::fread(&ordinal,sizeof(ordinal),1,file)==1 &&
                    ordinal<total && (first || ordinal>previous);
                const int v22=body_ok?std::fgetc(file):EOF;
                const int v23=body_ok?std::fgetc(file):EOF;
                body_ok=body_ok && v22!=EOF && v23!=EOF;
                if(!body_ok)break;
                first=false;previous=ordinal;
                std::uint32_t index=0;
                visit_weapon_states(candidate,[&](auto& w){
                    if(index++==ordinal){
                        w.var22=static_cast<std::uint8_t>(v22);
                        w.var23=static_cast<std::uint8_t>(v23);
                    }
                    return true;
                });
            }
            if(body_ok)next=std::fgetc(file);
        }
    }
    if(body_ok && next==kInventoryOverflowPrefix){
        const auto legacy=static_cast<std::size_t>(
            minidayz::items::kLegacyInventorySlotCount);
        const auto maximum=static_cast<std::size_t>(
            minidayz::items::kMaximumInventorySlotCount);
        const int count=std::fgetc(file);
        body_ok=count>=0 &&
            static_cast<std::size_t>(count)<=maximum-legacy;
        for(std::size_t i=0;body_ok && i<static_cast<std::size_t>(count);++i){
            auto& slot=candidate.inventory.slots[legacy+i];
            body_ok=std::fread(&slot.item_id,sizeof(slot.item_id),1,file)==1 &&
                std::fread(&slot.count,sizeof(slot.count),1,file)==1;
            const int condition=body_ok?std::fgetc(file):EOF;
            const int fraction=body_ok?std::fgetc(file):EOF;
            body_ok=body_ok && condition!=EOF && fraction!=EOF;
            if(body_ok){
                slot.condition=static_cast<std::uint8_t>(condition);
                slot.fractional_loss=static_cast<std::uint8_t>(fraction);
            }
        }
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && next==kHouseDoorLocksPrefix){
        std::uint32_t count=0;
        body_ok=std::fread(&count,sizeof(count),1,file)==1 &&
            count<=kMaxHouseDoorLocks;
        if(body_ok){
            candidate.source_locked_house_doors.clear();
            candidate.source_locked_house_doors.reserve(count);
            std::uint64_t previous=0;
            for(std::uint32_t i=0;body_ok && i<count;++i){
                std::uint64_t uid=0;
                body_ok=std::fread(&uid,sizeof(uid),1,file)==1 &&
                    uid!=0 && (previous==0 || uid>previous);
                if(!body_ok)break;
                previous=uid;
                candidate.source_locked_house_doors.push_back(uid);
            }
        }
        if(body_ok)next=std::fgetc(file);
    }
    if(body_ok && next==kCompassPrefix){
        const int active=std::fgetc(file);
        body_ok=active==0 || active==1;
        if(body_ok){
            candidate.source_compass_active=static_cast<std::uint8_t>(active);
            next=std::fgetc(file);
        }
    }
    const bool no_extra_data = next==EOF && !std::ferror(file);
    std::fclose(file);
    const bool header_and_body_valid =
        header_ok && body_ok && no_extra_data && candidate.magic == kSaveMagic &&
        candidate.seed != 0 && candidate.world_level <= 5u &&
        std::isfinite(candidate.player.x) && std::isfinite(candidate.player.y) &&
        candidate.player.x >= 0.0f && candidate.player.y >= 0.0f &&
        candidate.player.x <= static_cast<float>(
            minidayz::source_unity_map_layout_width(
                candidate.source_map_options)) &&
        candidate.player.y <= static_cast<float>(
            minidayz::source_unity_map_layout_height(
                candidate.source_map_options)) &&
        candidate.source_compass_active <= 1u &&
        minidayz::stage1::SourceEnergyDrinkBoost::valid(
            candidate.source_energy_seconds) &&
        minidayz::stage1::SourceAdrenaline::valid(
            candidate.source_adrenaline_seconds);
    if (!header_and_body_valid) return false;
    if (candidate.version < 14u) {
        // Earlier native saves stored the GLOBAL preview weather exposure
        // in PlayerState.temperature, rather than Construct actor variable
        // 16 (body warmth). That number cannot be reinterpreted as body
        // warmth; start at neutral on migration, retaining all other stats.
        candidate.player.temperature = 0.0f;
    }
    if (candidate.version <= 10u) {
        // Previously this sixth item byte was undefined struct padding.
        // All old saves use whole-percent condition, never fractional wear.
        for (auto& slot : candidate.inventory.slots)
            slot.fractional_loss = 0;
        for (auto& entry : candidate.ground_loot.entries)
            entry.item.fractional_loss = 0;
        for (auto& tent : candidate.tents.tents)
            for (auto& item : tent.items)
                item.fractional_loss = 0;
    }

    // Migrate the former port's incorrect chemical-suit outerwear slot.
    // This is native save compatibility, not an original gameplay action.
    // If both obsolete outerwear and vest are occupied, keep the suit
    // equipped in its source vest slot and preserve the old vest as loot.
    {
        using namespace minidayz::items;
        constexpr auto outer=static_cast<std::size_t>(EquipmentSlot::outerwear);
        constexpr auto vest=static_cast<std::size_t>(EquipmentSlot::vest);
        auto& gear=candidate.equipment;
        auto& wear=candidate.equipment_fraction.fractional_loss;
        const auto id=gear.item_ids[outer];
        if(id==409 || (id>=413 && id<=415)){
            if(gear.item_ids[vest]){
                auto& loot=candidate.ground_loot;
                if(loot.count>=loot.entries.size())return false;
                loot.entries[loot.count++]=GroundLootEntry{
                    GroundItem{gear.item_ids[vest],1,gear.conditions[vest],wear[vest]},
                    candidate.player.x,candidate.player.y};
            }
            gear.item_ids[vest]=id;
            gear.conditions[vest]=gear.conditions[outer];
            wear[vest]=wear[outer];
            gear.item_ids[outer]=0;
            gear.conditions[outer]=100;
            wear[outer]=0;
        }
    }

    // Validate every persisted subsystem before offering Continue. Previously
    // malformed inventory/equipment/loot could pass the file check and then be
    // silently cleared by the scene constructor, producing a partial restore.
    minidayz::PlayerSystem player_validation(candidate.player);
    minidayz::items::InventorySystem inventory_validation;
    minidayz::items::EquipmentSystem equipment_validation;
    auto ground_loot_validation=std::unique_ptr<minidayz::items::GroundLootSystem>(
        new(std::nothrow) minidayz::items::GroundLootSystem{});
    if(!ground_loot_validation)return false;
    minidayz::items::TentStorageSystem tent_validation;
    minidayz::items::StashStorageSystem stash_validation;
    minidayz::items::SourceDayNightClock time_validation;
    minidayz::items::SourceRainTimer rain_validation;
    minidayz::items::SourceLootTimer loot_timer_validation;
    minidayz::items::ItemUseRuntime item_use_validation;
    minidayz::items::SourcePerkSystem perk_validation;
    if (!player_validation.restore(candidate.player) ||
        !inventory_validation.restore_with_satchel(candidate.inventory, candidate.satchel) ||
        !equipment_validation.restore_with_fraction(
            candidate.equipment, candidate.equipment_fraction) ||
        !equipment_validation.restore_quick_pistol(candidate.quick_pistol) ||
        !equipment_validation.restore_loaded_ammo(candidate.loaded_ammo) ||
        !equipment_validation.restore_weapon_state(candidate.equipped_weapon_state[0],false) ||
        !equipment_validation.restore_weapon_state(candidate.equipped_weapon_state[1],true) ||
        !ground_loot_validation->restore(candidate.ground_loot) ||
        !tent_validation.restore(candidate.tents) ||
        !stash_validation.restore(candidate.stashes) ||
        !time_validation.restore(candidate.source_time) ||
        !rain_validation.restore(candidate.source_rain) ||
        !loot_timer_validation.restore(candidate.source_loot) ||
        !valid_pending_craft(candidate.pending_craft) ||
        !item_use_validation.restore(candidate.pending_item_use) ||
        !perk_validation.restore(candidate.perks))
        return false;
    // Never replace a caller's valid save with a partially decoded file.
    if (bridge) *bridge=local;
    if (visual_slot) *visual_slot=slot;
    save = candidate;
    return true;
}

bool write_saved_game_to_paths(std::uint32_t seed,
                      const minidayz::PlayerState& player,
                      const minidayz::items::InventorySystem& inventory,
                      const minidayz::items::EquipmentSystem& equipment,
                      const minidayz::items::GroundLootSystem& ground_loot,
                      const minidayz::items::TentStorageSystem& tents,
                      const char* target_path,
                      const char* temporary_path,
                      const minidayz::items::ItemUseRuntime* item_use,
                      const minidayz::items::SourcePerkSystem* perks,
                      const minidayz::items::StashStorageSystem* stashes,
                       const minidayz::items::SourceDayNightClock* source_time,
                      const minidayz::items::SourceRainTimer* source_rain,
                      const minidayz::items::SourceLootTimer* source_loot,
                      const PendingCraftSnapshot* pending_craft,
                      std::uint8_t world_level,
                      const stage1::SourceEnergyDrinkBoost* source_energy, bool legacy_world_generation,
                      bool legacy_split_roads,
                      bool legacy_crash_coordinates,
                      bool legacy_site_generation,
                      bool legacy_start_order,
                      bool legacy_category3_events,
                      bool legacy_category5_events,
                      bool legacy_category46_events,
                      bool legacy_category7_events,
                      bool legacy_exact_crash_selection,
                      bool legacy_active_location_events,const BridgePosition* bridge,
                      bool legacy_service_quotas, WorldVisualSlot visual_slot,
                      bool legacy_service_locations,                      const items::SourceSurvivalState* survival,
                      const items::SourceRadiationTerminal::Snapshot* terminal,
                      const stage1::SourceAdrenaline* source_adrenaline,
                      const stage1::SourceStimulant* source_stimulant,
                      const items::Step4bRuntimeSnapshot* step4b,
                      const items::CampfireSystem::Snapshot* campfires,
                      const items::Step4bProgressSnapshot* progress,
                      const float* fuel_pack_fuel,
                      std::uint8_t world_rules,
                      const SourceMapOptions* source_map_options,
                      const std::vector<std::uint64_t>* source_locked_house_doors,
                      bool source_compass_active) noexcept {
    if (!target_path || !temporary_path || !target_path[0] || !temporary_path[0] ||
        std::strcmp(target_path, temporary_path) == 0 || seed == 0 ||
        world_level > 5u || (visual_slot!=WorldVisualSlot::legacy &&
        visual_slot!=WorldVisualSlot::first && visual_slot!=WorldVisualSlot::second))
        return false;
    auto save_buffer=std::unique_ptr<SavedGame>(new(std::nothrow) SavedGame{});
    if(!save_buffer)return false;
    auto& save=*save_buffer;
    save.version = legacy_world_generation ? 22u : (legacy_split_roads ? 23u : (legacy_crash_coordinates ? 24u : (legacy_site_generation ? 25u : (legacy_start_order ? 26u : (legacy_category3_events ? 27u : (legacy_category5_events ? 28u : (legacy_category46_events ? 29u : (legacy_category7_events ? 30u : (legacy_exact_crash_selection ? 31u : (legacy_active_location_events ? 32u : (legacy_service_quotas ? 33u : (legacy_service_locations ? 34u : kSaveVersion))))))))))));
    save.seed = seed;
    save.world_level = world_level;
    save.source_energy_seconds=source_energy?source_energy->remaining():0.0f;
    save.source_adrenaline_seconds=source_adrenaline?source_adrenaline->remaining():0.0f;
    save.source_stimulant_seconds=source_stimulant?source_stimulant->remaining():0.0f;
    if(step4b)save.step4b=*step4b;
    else if(!items::reset_step4b_runtime(save.step4b))return false;
    save.campfires=campfires?*campfires:items::CampfireSystem::Snapshot{};
    save.progress=progress?*progress:items::Step4bProgressSnapshot{};
    save.source_fuel_pack_fuel=fuel_pack_fuel?*fuel_pack_fuel:
        items::SourceFlamethrower::kStartFuel;
    save.source_world_rules=world_rules;
    save.source_map_options=source_map_options?*source_map_options:
        SourceMapOptions{};
    if(source_locked_house_doors)save.source_locked_house_doors=*source_locked_house_doors;
    if(!house_door_locks_valid(save))return false;
    save.source_compass_active=source_compass_active?1u:0u;
    if(save.source_compass_active>1u)return false;
    save.source_survival=survival?survival->snapshot():items::SourceSurvivalSnapshot{};
    save.player = player;
    save.inventory = inventory.snapshot();
    save.satchel = inventory.satchel_snapshot();
    save.equipment = equipment.snapshot();
    save.equipment_fraction = equipment.fraction_snapshot();
    save.equipment_liner = equipment.liner_snapshot();
    save.terminal = terminal ? *terminal : items::SourceRadiationTerminal::Snapshot{};
    if(terminal && !items::SourceRadiationTerminal::valid(save.terminal))return false;
    save.quick_pistol = equipment.quick_pistol_snapshot();
    save.loaded_ammo=equipment.loaded_ammo_snapshot();
    save.equipped_weapon_state={equipment.weapon_state(false),equipment.weapon_state(true)};
    save.ground_loot = ground_loot.snapshot();
    save.tents = tents.snapshot();
    save.stashes = stashes ? stashes->snapshot() : minidayz::items::StashStorageSnapshot{};
    save.source_time = source_time ? source_time->snapshot() :
        minidayz::items::SourceDayNightSnapshot{};
    save.source_rain = source_rain ? source_rain->snapshot() :
        minidayz::items::SourceRainTimerSnapshot{};
    save.source_loot = source_loot ? source_loot->snapshot() :
        minidayz::items::SourceLootTimerSnapshot{};
    save.pending_item_use = item_use ? item_use->snapshot() : minidayz::items::ItemUseRuntimeSnapshot{};
    save.pending_craft = pending_craft ? *pending_craft : PendingCraftSnapshot{};
    save.perks = perks ? perks->snapshot() : minidayz::items::SourcePerkSnapshot{};
    // Reject an invalid or corrupt in-memory snapshot before touching the
    // temporary file. The existing valid save must remain intact.
    if (!items::SourceSurvivalState::valid(save.source_survival) ||
        !minidayz::stage1::SourceEnergyDrinkBoost::valid(
            save.source_energy_seconds) ||
        !minidayz::stage1::SourceAdrenaline::valid(
            save.source_adrenaline_seconds) ||
        !minidayz::stage1::SourceStimulant::valid(
            save.source_stimulant_seconds) ||
        !items::valid_step4b_snapshot(save.step4b) ||
        !items::CampfireSystem::valid_snapshot(save.campfires) ||
        !items::valid_step4b_progress(save.progress) ||
        !std::isfinite(save.source_fuel_pack_fuel) ||
        save.source_fuel_pack_fuel<0.0f ||
        save.source_fuel_pack_fuel>items::SourceFlamethrower::kMaxFuel ||
        (save.source_world_rules&~3u)!=0u ||
        save.source_map_options.map_big<0 || save.source_map_options.map_big>2 ||
        save.source_map_options.map_loc_mult<0 ||
        save.source_map_options.map_loc_mult>4 ||
        (save.source_map_options.map_static!=kSourceMapStaticNone &&
         save.source_map_options.map_static!=kSourceMapStaticChernarus64) ||
        !std::isfinite(save.player.x) || !std::isfinite(save.player.y) ||
        save.player.x < 0.0f || save.player.y < 0.0f ||
        save.player.x > static_cast<float>(
            source_unity_map_layout_width(save.source_map_options)) ||
        save.player.y > static_cast<float>(
            source_unity_map_layout_height(save.source_map_options)))
        return false;
    minidayz::PlayerSystem player_validation(save.player);
    minidayz::items::InventorySystem inventory_validation;
    minidayz::items::EquipmentSystem equipment_validation;
    auto ground_validation=std::unique_ptr<minidayz::items::GroundLootSystem>(
        new(std::nothrow) minidayz::items::GroundLootSystem{});
    if(!ground_validation)return false;
    minidayz::items::TentStorageSystem tent_validation;
    minidayz::items::StashStorageSystem stash_validation;
    minidayz::items::SourceDayNightClock time_validation;
    minidayz::items::SourceRainTimer rain_validation;
    minidayz::items::SourceLootTimer loot_timer_validation;
    minidayz::items::ItemUseRuntime item_use_validation;
    minidayz::items::SourcePerkSystem perk_validation;
    if (!player_validation.restore(save.player) ||
        !inventory_validation.restore_with_satchel(save.inventory, save.satchel) ||
        !equipment_validation.restore_with_fraction(
            save.equipment, save.equipment_fraction) ||
        !equipment_validation.restore_quick_pistol(save.quick_pistol) ||
        !equipment_validation.restore_loaded_ammo(save.loaded_ammo) ||
        !equipment_validation.restore_weapon_state(save.equipped_weapon_state[0],false) ||
        !equipment_validation.restore_weapon_state(save.equipped_weapon_state[1],true) ||
        !ground_validation->restore(save.ground_loot) ||
        !tent_validation.restore(save.tents) ||
        !stash_validation.restore(save.stashes) ||
        !time_validation.restore(save.source_time) ||
        !rain_validation.restore(save.source_rain) ||
        !loot_timer_validation.restore(save.source_loot) ||
        !valid_pending_craft(save.pending_craft) ||
        !item_use_validation.restore(save.pending_item_use) ||
        !perk_validation.restore(save.perks))
        return false;
    if (bridge) {
        if (!BridgeCrossing::valid_position(*bridge)) return false;
        if (bridge->area==Passage::bridge) {
            if (world_level>=5) return false;
            save.magic=kBridgeSaveMagic;
        } else {
            if (world_level==0 || (bridge->area==Passage::final_stand && world_level<4))
                return false;
            save.magic=kUndergroundSaveMagic;
        }
    }
    std::FILE* file = std::fopen(temporary_path, "wb");
    if (!file) return false;
    const auto backpack_fraction = save.inventory.equipped_backpack_fractional_loss;
    const auto satchel_fraction = save.satchel.fractional_loss;
    const std::uint8_t map_flags = map_options_flags(save.source_map_options);
    const std::uint8_t map_loc_mult =
        static_cast<std::uint8_t>(save.source_map_options.map_loc_mult);
    save.inventory.equipped_backpack_fractional_loss = 0;
    save.satchel.fractional_loss = 0;
    auto wire=std::unique_ptr<LegacySavedGame>(new(std::nothrow) LegacySavedGame(save));
    bool has_weapon=false;
    visit_weapon_states(save,[&](const auto& w){has_weapon=has_weapon||!w.empty();return true;});
    const bool written = wire && std::fwrite(wire.get(), kSavedGameBodyBytes, 1, file) == 1 &&
                         (!bridge || (std::fwrite(&bridge->x,sizeof(bridge->x),1,file)==1 &&
                            std::fwrite(&bridge->y,sizeof(bridge->y),1,file)==1 &&
                            (bridge->area==Passage::bridge ||
                             std::fwrite(&bridge->area,sizeof(bridge->area),1,file)==1))) &&
                         (visual_slot==WorldVisualSlot::legacy ||
                            (std::fputc(kWorldVisualSlotPrefix,file)!=EOF &&
                             std::fputc(static_cast<int>(visual_slot),file)!=EOF)) &&
                         ((backpack_fraction == 0 && satchel_fraction == 0) ||
                            (std::fputc(kBagConditionPrefix,file)!=EOF &&
                             std::fputc(backpack_fraction,file)!=EOF &&
                             std::fputc(satchel_fraction,file)!=EOF)) &&
                         ((!save.loaded_ammo.primary.count && !save.loaded_ammo.quick.count) ||
                            (std::fputc(kReloadAmmoPrefix,file)!=EOF &&
                             std::fwrite(&save.loaded_ammo,sizeof(save.loaded_ammo),1,file)==1)) &&
                         (!has_weapon || (std::fputc(kWeaponStatePrefix,file)!=EOF &&
                             visit_weapon_states(save,[&](const auto& w){return write_weapon_state(file,w); }))) &&
                         (!survival || (std::fputc(kSurvivalStatePrefix,file)!=EOF &&
                            write_survival_state(file,save.source_survival) &&
                             std::fputc(kWoundTimerPrefix,file)!=EOF &&
                             std::fwrite(&save.source_survival.wound_seconds,sizeof(float),1,file)==1 &&
                             std::fputc(kRadiationMedicationPrefix,file)!=EOF &&
                             std::fwrite(&save.source_survival.radiation_medication_seconds,sizeof(float),1,file)==1 &&
                             ((save.source_survival.isolation_cycle_seconds==0 && !save.source_survival.accessories[0].item &&
                               !save.source_survival.accessories[1].item) ||
                              (std::fputc(kIsolationPrefix,file)!=EOF &&
                               std::fwrite(&save.source_survival.isolation_cycle_seconds,sizeof(float),1,file)==1 &&
                               std::fwrite(save.source_survival.accessories.data(),sizeof(items::SourceAccessory),2,file)==2)))) &&
                         (save.equipment_liner.vest_hundredths<0 ||
                            (std::fputc(kLinerPrefix,file)!=EOF &&
                             std::fwrite(&save.equipment_liner,sizeof(save.equipment_liner),1,file)==1)) &&
                         (!terminal || (std::fputc(kTerminalPrefix,file)!=EOF &&
                             write_terminal_state(file,save.terminal))) &&
                         (save.source_adrenaline_seconds==0.0f ||
                            (std::fputc(kAdrenalinePrefix,file)!=EOF &&
                             std::fwrite(&save.source_adrenaline_seconds,sizeof(float),1,file)==1)) &&
                         (save.source_stimulant_seconds==0.0f ||
                            (std::fputc(kStimulantPrefix,file)!=EOF &&
                             std::fwrite(&save.source_stimulant_seconds,sizeof(float),1,file)==1)) &&
                         (!save.step4b.initialized ||
                            (std::fputc(kStep4bPrefix,file)!=EOF &&
                             std::fwrite(&save.step4b,sizeof(save.step4b),1,file)==1)) &&
                         (save.campfires.count==0 ||
                            (std::fputc(kCampfirePrefix,file)!=EOF &&
                             std::fwrite(&save.campfires,sizeof(save.campfires),1,file)==1)) &&
                         (!items::progress_has_state(save.progress) ||
                            (std::fputc(kProgressPrefix,file)!=EOF &&
                             std::fwrite(&save.progress,sizeof(save.progress),1,file)==1)) &&
                         (save.source_fuel_pack_fuel==items::SourceFlamethrower::kStartFuel ||
                            (std::fputc(kFuelPackPrefix,file)!=EOF &&
                             std::fwrite(&save.source_fuel_pack_fuel,sizeof(float),1,file)==1)) &&
                         (save.source_world_rules==0u ||
                            (std::fputc(kWorldRulesPrefix,file)!=EOF &&
                             std::fwrite(&save.source_world_rules,sizeof(std::uint8_t),1,file)==1)) &&
                         (map_options_are_default(save.source_map_options) ||
                            (std::fputc(kMapOptionsPrefix,file)!=EOF &&
                             std::fwrite(&save.source_map_options.map_big,sizeof(std::int16_t),1,file)==1 &&
                             std::fwrite(&save.source_map_options.map_static,sizeof(std::int16_t),1,file)==1 &&
                             std::fwrite(&map_loc_mult,sizeof(std::uint8_t),1,file)==1 &&
                             std::fwrite(&map_flags,sizeof(std::uint8_t),1,file)==1)) &&
                         write_weapon_var_trailer(file,save) &&
                         write_inventory_overflow_trailer(file,save) &&
                         write_house_door_lock_trailer(file,save) &&
                         write_compass_trailer(file,save) &&
                         std::fflush(file) == 0;
    const bool closed = std::fclose(file) == 0;
    if (!written || !closed) {
        (void)std::remove(temporary_path);
        return false;
    }
    // POSIX rename replaces an existing destination atomically when both
    // paths are on the same filesystem. Do not remove the last good save first:
    // a power loss or failed rename must leave Continue usable.
    if (std::rename(temporary_path, target_path) != 0) {
        (void)std::remove(temporary_path);
        return false;
    }
    return true;
}


bool load_saved_game(SavedGame& save, BridgePosition* bridge, WorldVisualSlot* visual_slot) noexcept {
    return load_saved_game_from_path(save,kSavePath,bridge,visual_slot);
}

bool write_saved_game(std::uint32_t seed,
                      const PlayerState& player,
                      const items::InventorySystem& inventory,
                      const items::EquipmentSystem& equipment,
                      const items::GroundLootSystem& ground_loot,
                      const items::TentStorageSystem& tents,
                      const items::ItemUseRuntime* item_use,
                      const items::SourcePerkSystem* perks,
                      const items::StashStorageSystem* stashes,
                       const items::SourceDayNightClock* source_time,
                      const items::SourceRainTimer* source_rain,
                      const items::SourceLootTimer* source_loot,
                      const PendingCraftSnapshot* pending_craft,
                      std::uint8_t world_level,
                      const stage1::SourceEnergyDrinkBoost* source_energy, bool legacy_world_generation,
                      bool legacy_split_roads,
                      bool legacy_crash_coordinates,
                      bool legacy_site_generation,
                      bool legacy_start_order,
                      bool legacy_category3_events,
                      bool legacy_category5_events,
                      bool legacy_category46_events,
                      bool legacy_category7_events,
                      bool legacy_exact_crash_selection,
                      bool legacy_active_location_events,const BridgePosition* bridge,
                      bool legacy_service_quotas, WorldVisualSlot visual_slot,
                      bool legacy_service_locations,const items::SourceSurvivalState* survival,
                      const items::SourceRadiationTerminal::Snapshot* terminal,
                      const stage1::SourceAdrenaline* source_adrenaline,
                      const stage1::SourceStimulant* source_stimulant,
                      const items::Step4bRuntimeSnapshot* step4b,
                      const items::CampfireSystem::Snapshot* campfires,
                      const items::Step4bProgressSnapshot* progress,
                      const float* fuel_pack_fuel,
                      std::uint8_t world_rules,
                      const SourceMapOptions* source_map_options,
                      const std::vector<std::uint64_t>* source_locked_house_doors,
                      bool source_compass_active) noexcept {
    (void)::mkdir("sdmc:/3ds", 0777);
    (void)::mkdir("sdmc:/3ds/Minidayz", 0777);
    return write_saved_game_to_paths(seed, player, inventory, equipment,
                                    ground_loot, tents, kSavePath, kSaveTempPath,
                                    item_use, perks, stashes, source_time, source_rain, source_loot,
                                    pending_craft, world_level,source_energy, legacy_world_generation, legacy_split_roads, legacy_crash_coordinates, legacy_site_generation, legacy_start_order, legacy_category3_events, legacy_category5_events, legacy_category46_events, legacy_category7_events, legacy_exact_crash_selection, legacy_active_location_events,bridge,legacy_service_quotas,visual_slot,legacy_service_locations,survival,terminal,source_adrenaline,source_stimulant,step4b,campfires,progress,fuel_pack_fuel,world_rules,source_map_options,source_locked_house_doors,source_compass_active);
}

} // namespace minidayz::persistence
