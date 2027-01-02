#include "minidayz/source_chemical_protection.hpp"
#include "minidayz/engine.hpp"
#ifdef MINIDAYZ_ITEM_TEST
#include "item_test_console.hpp"
#endif
#include "minidayz/source_special_terrain.hpp"
#include "minidayz/boot_menu.hpp"
#include "minidayz/menu_preferences.hpp"
#include "minidayz/generated/menu_source_catalog.hpp"
#include "minidayz/player.hpp"
#include "minidayz/bridge_crossing.hpp"
#include "minidayz/world.hpp"
#include "minidayz/world_visual_save.hpp"
#include "minidayz/source_door_auto.hpp"
#include "minidayz/source_door_solid.hpp"
#include "minidayz/source_building_polygon_collision.hpp"
#include "minidayz/source_loot_reach.hpp"
#include "minidayz/source_roof_interaction.hpp"
#include "minidayz/source_furniture_interaction.hpp"
#include "minidayz/source_lockpick.hpp"
#include "minidayz/source_flag_pole.hpp"
#include "minidayz/source_gate_codelock.hpp"
#include "minidayz/source_compass.hpp"
#include "minidayz/source_interior_container.hpp"
#include "minidayz/source_box_simple_drops.hpp"
#include "minidayz/source_world_event_effects.hpp"
#include "minidayz/source_world_layer_depth.hpp"
#include "minidayz/source_mapgen_geometry.hpp"
#include "minidayz/source_minimap_frames.hpp"
#include "minidayz/source_portrait_layout.hpp"
#include "minidayz/source_map_overlay.hpp"
#include "minidayz/generated/ground_floor_source.hpp"
#include "minidayz/source_world_sprite_visibility.hpp"
#include "minidayz/generated/source_roof_foundation_animations.hpp"
#include "minidayz/source_world_proximity.hpp"
#include "minidayz/terrain_collision.hpp"
#include "minidayz/terrain_obstacle_index.hpp"
#include "minidayz/source_tree_visibility_collision.hpp"
#include "minidayz/terrain_visible_index.hpp"
#include "minidayz/terrain_source_collision.hpp"
#include "minidayz/generated/source_building_frame_geometry.hpp"
#include "minidayz/terrain_source_visibility.hpp"
#include "minidayz/terrain_roads.hpp"
#include "minidayz/generated/sprite_catalog.hpp"
#include "minidayz/generated/player_skin_source.hpp"
#include "minidayz/generated/player_hands_source.hpp"
#include "minidayz/generated/source_dead_skin_art.hpp"
#include "minidayz/generated/player_spawn_source.hpp"
#include "minidayz/player_equipment_visual.hpp"
#include "minidayz/source_equipment_animation.hpp"
#include "minidayz/source_player_layers.hpp"
#include "minidayz/source_player_altmove.hpp"
#include "minidayz/source_radiation_zone.hpp"
#include "minidayz/source_bleeding_decals.hpp"
#include "minidayz/source_energy_drink_boost.hpp"
#include "minidayz/source_adrenaline.hpp"
#include "minidayz/source_stimulant.hpp"
#include "minidayz/source_terminal_visuals.hpp"
#include "minidayz/source_throwable.hpp"
#include "minidayz/source_pox.hpp"
#include "minidayz/source_combat.hpp"
#include "minidayz/source_combat_extra.hpp"
#include "minidayz/source_combat_sounds.hpp"
#include "minidayz/source_c4.hpp"
#include "minidayz/source_player_base_geometry.hpp"
#include "minidayz/npc_system.hpp"
#include "minidayz/source_npc_death.hpp"
#include "minidayz/stage1_data_access.hpp"
#include "minidayz/inventory.hpp"
#include "minidayz/inventory_touch_layout.hpp"
#include "minidayz/source_perk_menu_art.hpp"
#include "minidayz/source_inventory_gui_icons.hpp"
#include "minidayz/equipment.hpp"
#include "minidayz/generated/mp_quick_pistol_catalog.hpp"
#include "minidayz/satchel_source.hpp"
#include "minidayz/item_use.hpp"
#include "minidayz/unity_302_consumables.hpp"
#include "minidayz/unity_302_equipment.hpp"
#include "minidayz/source_campfire.hpp"
#include "minidayz/source_protective_case.hpp"
#include "minidayz/source_christmas_presents.hpp"
#include "minidayz/source_glove_swap.hpp"
#include "minidayz/source_boot_swap.hpp"
#include "minidayz/source_ground_place_items.hpp"
#include "minidayz/source_face_shield.hpp"
#include "minidayz/source_map_reveal_items.hpp"
#include "minidayz/step4b_runtime.hpp"
#include "minidayz/step4b_progress.hpp"
#include "minidayz/source_vehicle_repair.hpp"
#include "minidayz/source_hacksaw.hpp"
#include "minidayz/ground_loot.hpp"
#include "minidayz/original_car_trunk.hpp"
#include "minidayz/crafting.hpp"
#include "minidayz/tent_storage.hpp"
#include "minidayz/stash_storage.hpp"
#include "minidayz/save_game.hpp"
#include "minidayz/idle_autosave.hpp"
#include "minidayz/perks.hpp"
#include "minidayz/stage2_audio.hpp"
#include "minidayz/item_description.hpp"
#include "minidayz/weather_source.hpp"
#include "minidayz/source_day_night.hpp"
#include "minidayz/source_rain_timer.hpp"
#include "minidayz/source_loot_timer.hpp"
#include "minidayz/original_timed_loot.hpp"
#include "minidayz/original_initial_building_loot.hpp"
#include "minidayz/generated/inventory_ui_art.hpp"
#include "minidayz/generated/item_catalog.hpp"

#include <algorithm>
#include <limits>
#include <cmath>
#include <random>
#include <vector>
#include <cstdio>
#include <cstring>
#include <tuple>
#include <memory>
#include <new>
#include <utility>
#include <sys/stat.h>

namespace {
void boot_checkpoint(const char* stage, bool reset=false) noexcept;
// Original Start events initialize rains_level=2 for the normal source map.
// Rain event 609331584746158 chooses blizzard.wav specifically for value 2.
constexpr std::uint8_t kSourceDefaultRainsLevel=2;
using minidayz::persistence::SavedGame;
using minidayz::persistence::WorldVisualSlot;
using minidayz::persistence::load_saved_game;
using minidayz::persistence::write_saved_game;

const char* world_visual_save_path(WorldVisualSlot slot) noexcept {
    switch (slot) {
    case WorldVisualSlot::first: return "sdmc:/3ds/Minidayz/world_visual_1.sav";
    case WorldVisualSlot::second: return "sdmc:/3ds/Minidayz/world_visual_2.sav";
    case WorldVisualSlot::legacy: return "sdmc:/3ds/Minidayz/world_visual.sav";
    }
    return nullptr;
}

// Construct 2 creates a fresh random world on a new game; it does not use
// SEED_RUN as a numeric world seed. Use the 3DS clock and hardware tick as
// fresh entropy for this native session. This is a per-run seed, not a claim
// that the original browser Math.random() sequence is reproducible.
std::uint32_t make_new_world_seed() noexcept {
    const std::uint64_t wall = static_cast<std::uint64_t>(osGetTime());
    const std::uint64_t ticks = static_cast<std::uint64_t>(svcGetSystemTick());
    std::uint64_t value = wall ^ (ticks + 0x9e3779b97f4a7c15ULL);
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    value ^= value >> 31;
    const std::uint32_t seed = static_cast<std::uint32_t>(value ^ (value >> 32));
    return seed != 0 ? seed : 0x6d696e69u;
}

class WorldPreviewScene final : public minidayz::Scene {
public:
    explicit WorldPreviewScene(const SavedGame* restored = nullptr,
                               WorldVisualSlot visual_slot=WorldVisualSlot::legacy) noexcept
        : world_seed_(restored ? restored->seed : make_new_world_seed()),
          legacy_world_generation_(restored && restored->version < 23u),
          legacy_split_roads_(restored && restored->version < 24u),
          legacy_crash_coordinates_(restored && restored->version < 25u),
          legacy_site_generation_(restored && restored->version < 26u),
          legacy_start_order_(restored && restored->version < 27u),
          legacy_category3_events_(restored && restored->version < 28u),
          legacy_category5_events_(restored && restored->version < 29u),
          legacy_category46_events_(restored && restored->version < 30u),
          legacy_category7_events_(restored && restored->version < 31u),
          legacy_exact_crash_selection_(restored && restored->version < 32u),
          legacy_active_location_events_(restored && restored->version < 33u),
          legacy_service_quotas_(restored && restored->version < 34u),
          legacy_service_locations_(restored && restored->version < 35u),
          world_level_(restored ? restored->world_level : 0),
          world_visual_slot_(visual_slot),
          has_saved_game_(restored != nullptr),
          player_(restored ? restored->player : make_initial_state()) {
        menu_selection_=minidayz::menu::default_selection(has_saved_game_);
        minidayz::menu::MenuPreferences stored{};
        if(minidayz::menu::load_menu_preferences(stored)){
            selected_skin_=stored.skin_index;
            difficulty_index_=stored.difficulty;
            selected_difficulty_=static_cast<minidayz::SurvivalDifficulty>(stored.difficulty);
            stage2_audio_.set_muted(stored.muted!=0);
        }
        player_.set_source_skin(
            minidayz::stage1::kOriginalPlayerSkins[selected_skin_].object);
        if (restored && !inventory_.restore_with_satchel(restored->inventory, restored->satchel))
            inventory_.clear();
        if (restored && (!equipment_.restore_with_liner(
                restored->equipment, restored->equipment_fraction,
                restored->equipment_liner) ||
                !equipment_.restore_quick_pistol(restored->quick_pistol) ||
                !equipment_.restore_loaded_ammo(restored->loaded_ammo) ||
                !equipment_.restore_weapon_state(restored->equipped_weapon_state[0],false) ||
                !equipment_.restore_weapon_state(restored->equipped_weapon_state[1],true)))
            equipment_.clear();
        inventory_.bind_source_storage(equipment_.clothing_pockets());
        if (restored && !ground_loot_.restore(restored->ground_loot))
            ground_loot_.clear();
        source_map_reveal_={};
        if (restored && restored->step4b.initialized &&
            minidayz::items::valid_step4b_snapshot(restored->step4b)){
            step4b_=restored->step4b;
            source_map_reveal_=step4b_.map_reveal;
        }
        if (restored && !source_campfires_.restore(restored->campfires))
            source_campfires_.clear();
        step4b_progress_=minidayz::items::Step4bProgressSnapshot{};
        if (restored && minidayz::items::valid_step4b_progress(restored->progress))
            step4b_progress_=restored->progress;
        if (restored && !tents_.restore(restored->tents))
            tents_.clear();
        if (restored && !stashes_.restore(restored->stashes))
            stashes_.clear();
        if (restored && !day_night_.restore(restored->source_time))
            day_night_.reset();
        if (restored && !rain_timer_.restore(restored->source_rain))
            rain_timer_.reset();
        if (restored && !loot_timer_.restore(restored->source_loot))
            loot_timer_.reset();
        if (restored && restored->pending_craft.recipe_index != 0xffffu) {
            pending_craft_recipe_ = restored->pending_craft.recipe_index;
            pending_craft_seconds_ = restored->pending_craft.seconds_remaining;
            crafting_feedback_ = CraftFeedback::pending;
        }
        if (restored && !item_use_runtime_.restore(restored->pending_item_use))
            item_use_runtime_.clear();
        if (restored && !source_energy_drink_.restore(restored->source_energy_seconds))
            source_energy_drink_.clear();
        if (restored && !source_adrenaline_.restore(restored->source_adrenaline_seconds))
            source_adrenaline_.clear();
        if (restored && !source_stimulant_.restore(restored->source_stimulant_seconds))
            source_stimulant_.clear();
        if(restored) {
            source_fuel_pack_fuel_ = restored->source_fuel_pack_fuel;
            source_world_rule_wxnj_ = (restored->source_world_rules & 1u) != 0u;
            source_world_rule_xgzz_ = (restored->source_world_rules & 2u) != 0u;
            active_map_options_ = restored->source_map_options;
            source_compass_active_ = restored->source_compass_active != 0u;
        }
        if (restored && !source_survival_.restore(restored->source_survival)) source_survival_.clear();
        if (restored && !perks_.restore(restored->perks)) perks_.clear();
        // Preview-only movement tuning. Source-equivalent values still need
        // to be supplied by the gameplay rules port.
        // Temporary preview movement tuning only. Original source movement
        // values are not guessed; they will replace these when the movement
        // event/ACE trace is complete.
        preview_rules_ = minidayz::source_survival_rules(selected_difficulty_);
        // Game_events/Animations Set AltMove MaxSpeed source action
        // 156884066447061 uses base value 100 before clothing modifiers.
        // Old 72/108 numbers were invented preview speed values.
        preview_rules_.walk_speed = 100.0f;
        preview_rules_.run_speed = 100.0f;
        preview_rules_.collision_half_width =
            minidayz::stage1::kSourcePlayerBaseHalfWidth;
        preview_rules_.collision_half_height =
            minidayz::stage1::kSourcePlayerBaseHalfHeight;
        preview_rules_.collision_offset_x =
            minidayz::stage1::kSourcePlayerBaseCollisionOffsetX;
        preview_rules_.collision_offset_y =
            minidayz::stage1::kSourcePlayerBaseCollisionOffsetY;
        preview_rules_.min_temperature = 0.0f;
        preview_rules_.max_temperature = 100.0f;
        // The boot menu must appear immediately, before world generation.
        // Continue reconstructs the saved world only after the player selects it.
        world_ready_ = false;
        npc_ready_ = false;
        // Continuing a save preserves its exact persisted temperature;
        // a fresh run initializes the original daytime exposure once.
        // A save persists body warmth; weather exposure is recalculated
        // separately from the current world/clothing state on Continue.
        source_temperature_initialized_ = false;
        last_source_warmth_ = equipment_.temperature_offset();
        last_source_snowborn_level_ = perks_.level(minidayz::items::SourcePerk::snowborn);
    }

    // Continue MUST load the persisted record at selection time.
    // Without this, attempting a new world first mutates the in-memory
    // player/seed and a later Continue incorrectly resumes the new run.
    bool restore_continue_from_disk() noexcept {
        std::unique_ptr<SavedGame> restored(new(std::nothrow) SavedGame{});
        minidayz::BridgePosition crossing{};
        if(!restored || !load_saved_game(*restored,&crossing,&world_visual_slot_)) {
            saved_house_door_locks_.clear();
            source_compass_active_=false;
            source_compass_remove_open_=false;
            has_saved_game_=false;
            menu_selection_=minidayz::menu::default_selection(false);
            return false;
        }
        world_seed_=restored->seed;
        world_level_=restored->world_level;
        legacy_world_generation_=restored->version < 23u;
        legacy_split_roads_=restored->version < 24u;
        legacy_crash_coordinates_=restored->version < 25u;
        legacy_site_generation_=restored->version < 26u;
        legacy_start_order_=restored->version < 27u;
        legacy_category3_events_=restored->version < 28u;
        legacy_category5_events_=restored->version < 29u;
        legacy_category46_events_=restored->version < 30u;
        legacy_category7_events_=restored->version < 31u;
        legacy_exact_crash_selection_=restored->version < 32u;
        legacy_active_location_events_=restored->version < 33u;
        legacy_service_quotas_=restored->version < 34u;
        legacy_service_locations_=restored->version < 35u;
        player_=minidayz::PlayerSystem(restored->player);
        player_.set_source_skin(
            minidayz::stage1::kOriginalPlayerSkins[selected_skin_].object);
        if(!inventory_.restore_with_satchel(
                restored->inventory,restored->satchel))return false;
        if(!equipment_.restore_with_liner(
                restored->equipment,restored->equipment_fraction,
                restored->equipment_liner) ||
           !equipment_.restore_quick_pistol(restored->quick_pistol) ||
           !equipment_.restore_loaded_ammo(restored->loaded_ammo) ||
                !equipment_.restore_weapon_state(restored->equipped_weapon_state[0],false) ||
                !equipment_.restore_weapon_state(restored->equipped_weapon_state[1],true))return false;
        reload_timeline_.clear();
        source_combat_reset();
        source_fuel_pack_fuel_=restored->source_fuel_pack_fuel;
        source_world_rule_wxnj_=(restored->source_world_rules&1u)!=0u;
        source_world_rule_xgzz_=(restored->source_world_rules&2u)!=0u;
        active_map_options_=restored->source_map_options;
        source_compass_active_=restored->source_compass_active!=0u;
        inventory_.bind_source_storage(equipment_.clothing_pockets());
        if(!ground_loot_.restore(restored->ground_loot))return false;
        if(!tents_.restore(restored->tents))return false;
        if(!stashes_.restore(restored->stashes))return false;
        if(!day_night_.restore(restored->source_time))return false;
        twilight_fade_.reset();
        if(!rain_timer_.restore(restored->source_rain))return false;
        if(!loot_timer_.restore(restored->source_loot))return false;
        if(!item_use_runtime_.restore(restored->pending_item_use))return false;
        if(!source_energy_drink_.restore(restored->source_energy_seconds) ||
           !source_adrenaline_.restore(restored->source_adrenaline_seconds) ||
           !source_stimulant_.restore(restored->source_stimulant_seconds) ||
           !source_survival_.restore(restored->source_survival))return false;
        if(!perks_.restore(restored->perks))return false;
        if(!minidayz::items::reset_step4b_runtime(step4b_))return false;
        source_map_reveal_={};
        if(restored->step4b.initialized &&
           minidayz::items::valid_step4b_snapshot(restored->step4b)){
            step4b_=restored->step4b;
            source_map_reveal_=step4b_.map_reveal;
        }
        if(!source_campfires_.restore(restored->campfires))return false;
        if(!minidayz::items::valid_step4b_progress(restored->progress))return false;
        step4b_progress_=restored->progress;
        saved_terminal_=restored->terminal;
        saved_terminal_pending_=true;
        pending_craft_recipe_=restored->pending_craft.recipe_index;
        pending_craft_seconds_=restored->pending_craft.seconds_remaining;
        crafting_feedback_=pending_craft_recipe_<minidayz::items::kSourceCraftRecipeCount
            ?CraftFeedback::pending:CraftFeedback::none;
        continue_world_visual_state_=true;
        new_game_generation_=false;
        source_temperature_initialized_=false;
        last_source_warmth_=equipment_.temperature_offset();
        last_source_snowborn_level_=
            perks_.level(minidayz::items::SourcePerk::snowborn);
        minimap_open_=false;
        nearby_open_=false;
        inventory_page_=0;
        selected_inventory_slot_=-1;
        combine_popup_.clear();
        source_compass_remove_open_=false;
        paused_=false;
        saved_house_door_locks_=restored->source_locked_house_doors;
        bridge_crossing_.resume(player_,crossing);
        start_passage_encounters();
        return true;
    }

    void persist_menu_settings() noexcept {
        minidayz::menu::MenuPreferences prefs{};
        prefs.skin_index=static_cast<std::uint8_t>(selected_skin_);
        prefs.difficulty=static_cast<std::uint8_t>(difficulty_index_);
        prefs.muted=stage2_audio_.muted()?1u:0u;
        (void)minidayz::menu::save_menu_preferences(prefs);
    }

    void emit_reload_cue(unsigned family,unsigned step) noexcept {
        const bool alternate=(family==3 || family==9) && step<6 &&
                             (world_.source_random()() & 1u);
        stage2_audio_.play_original_reload_sound(
            minidayz::items::source_reload_cue(family,step,alternate),
            minidayz::items::source_reload_cue_gain(family,step));
    }
    // Step 5 combat: native ZR fires the active firearm toward player facing
    // and ZL strikes with the hands-slot melee item. Spread, aim recovery,
    // fire delay and wear come from verified item descriptions; bullet damage,
    // speed, pellet count, range, headshot distance class, scope bonus and
    // melee swing base come from the decoded original Construct data.
    static constexpr float kSourceBulletHitRadius = 12.0f;
    static constexpr std::size_t kSourceBulletCapacity = 32;
    static constexpr std::size_t kSourceFlameCapacity = 160;
    static constexpr std::size_t kSourceGlCapacity = 8;
    struct SourceCombatBullet {
        float x{}, y{}, vx{}, vy{}, remaining{}, travelled{};
        float base_damage{};
        std::uint8_t hs_class{}, scope_bonus{};
        bool can_headshot{}, active{};
    };
    struct SourceFlameBullet {
        float x{}, y{}, vx{}, vy{}, remaining{};
        bool active{};
    };
    struct SourceGlProjectile {
        float x{}, y{}, vx{}, vy{}, remaining{}, base_angle{};
        bool active{};
        bool pox_round{};
    };
    std::array<SourceCombatBullet,kSourceBulletCapacity> source_bullets_{};
    std::size_t source_bullet_cursor_{};
    std::array<SourceFlameBullet,kSourceFlameCapacity> source_flames_{};
    std::size_t source_flame_cursor_{};
    std::array<SourceGlProjectile,kSourceGlCapacity> source_gl_projectiles_{};
    std::size_t source_gl_cursor_{};
    minidayz::items::SourceCombatDispersion source_dispersion_{};
    minidayz::items::SourceFireModeState source_fire_modes_{};
    minidayz::items::SourceBipodState source_bipod_{};
    minidayz::items::SourceFatigueState source_fatigue_{};
    minidayz::items::SourceBloodBathEvent source_blood_bath_{};
    minidayz::items::SourceScreenEffectState source_screen_effects_{};
    unsigned source_day_survived_{};
    float source_byt_hp_{1.0f};
    bool source_perk_cn_{}; // vehicle 1067 driving is not ported yet
    struct SourceShotParticle {
        std::uint16_t object{};
        float x{},y{},age{},lifetime{};
    };
    static constexpr std::size_t kSourceShotParticleCapacity=96;
    std::array<SourceShotParticle,kSourceShotParticleCapacity> source_shot_particles_{};
    std::size_t source_shot_particle_cursor_{};
    bool source_world_rule_xgzz_{};
    bool source_world_rule_wxnj_{};
    float source_fuel_pack_fuel_{minidayz::items::SourceFlamethrower::kStartFuel};
    float source_melee_swing_seconds_{};
    float source_flame_spawn_accum_{};
    float source_flame_damage_accum_{};
    std::uint8_t source_burst_remaining_{};
    float source_burst_timer_{};
    std::uint16_t source_burst_item_{};
    bool source_burst_quick_{};
    float source_romero_spread_{minidayz::items::SourceRomeroAlt::kSpreadMax};
    bool source_romero_spread_initialized_{};
    bool source_alt_armed_{};
    float source_combat_cooldown_ms_{};
    float source_combat_feedback_seconds_{};
    char source_combat_feedback_[40]{};

    void source_combat_reset() noexcept {
        source_bullets_.fill(SourceCombatBullet{});
        source_bullet_cursor_=0;
        source_flames_.fill(SourceFlameBullet{});
        source_flame_cursor_=0;
        source_gl_projectiles_.fill(SourceGlProjectile{});
        source_gl_cursor_=0;
        source_pox_clouds_.clear();
        source_dispersion_.clear();
        source_fire_modes_.clear();
        source_bipod_.reset();
        source_fatigue_.reset();
        source_blood_bath_.reset();
        source_screen_effects_.reset();
        source_day_survived_=0;
        source_byt_hp_=1.0f;
        source_perk_cn_=false;
        source_shot_particles_.fill(SourceShotParticle{});
        source_shot_particle_cursor_=0;
        source_fuel_pack_fuel_=minidayz::items::SourceFlamethrower::kStartFuel;
        source_melee_swing_seconds_=0.0f;
        source_flame_spawn_accum_=0.0f;
        source_flame_damage_accum_=0.0f;
        source_burst_remaining_=0;
        source_burst_timer_=0.0f;
        source_burst_item_=0;
        source_burst_quick_=false;
        source_alt_armed_=false;
        source_romero_spread_=minidayz::items::SourceRomeroAlt::kSpreadMax;
        source_romero_spread_initialized_=false;
        source_combat_cooldown_ms_=0.0f;
        source_combat_feedback_seconds_=0.0f;
        source_combat_feedback_[0]='\0';
    }
    void source_combat_set_feedback(const char* text, float seconds) noexcept {
        std::snprintf(source_combat_feedback_,sizeof(source_combat_feedback_),"%s",text);
        source_combat_feedback_seconds_=seconds;
    }
    // Source grayscale is a Construct layer effect that mixes each drawn
    // pixel toward its luminance. A fixed-function grey rectangle is not
    // equivalent: Hit_effect 100 for 0.2 s combined with Grayscale 50 became
    // a fully opaque rectangle that blanked both screens. Keep the decoded
    // SourceScreenEffectState (state, timing, save/stat hooks) but do not
    // paint a flat rectangle over the world or the inventory.
    bool source_consume_inventory_item(std::uint16_t item,std::uint8_t amount) noexcept {
        for(std::size_t slot=0;slot<inventory_.capacity();++slot){
            const auto* stack=inventory_.slot(slot);
            if(!stack || stack->item_id!=item || stack->count<amount)continue;
            return inventory_.remove(slot,amount);
        }
        return false;
    }
    void source_spawn_flame_bullet(float angle) noexcept {
        using namespace minidayz::items;
        SourceFlameBullet& bullet=
            source_flames_[source_flame_cursor_%kSourceFlameCapacity];
        ++source_flame_cursor_;
        const float dx=std::cos(angle),dy=std::sin(angle);
        const auto& p=player_.state();
        bullet.x=p.x+dx*8.0f;
        bullet.y=p.y+dy*8.0f-2.0f;
        bullet.vx=dx*SourceFlamethrower::kSpeed;
        bullet.vy=dy*SourceFlamethrower::kSpeed;
        bullet.remaining=SourceFlamethrower::kMaxRangePx;
        bullet.active=true;
    }
    bool source_gl_obstacles_clear() noexcept {
        float fx=0.0f,fy=0.0f;
        source_facing_unit(fx,fy);
        const auto& p=player_.state();
        // Function Check_gl_obstacles (UID 679893611554081): sensor 953
        // overlapping 1051/1048/786/1057 returns 0, otherwise 1.
        return !blocked(this,p.x+fx*25.0f,p.y+fy*25.0f);
    }
    void source_spawn_gl(float angle,float range_px,
                         bool pox_round=false) noexcept {
        using namespace minidayz::items;
        // Scan for an inactive projectile so a fifth MGL round does not
        // overwrite a round that is still in flight near max range.
        std::size_t target=kSourceGlCapacity;
        for(std::size_t i=0;i<kSourceGlCapacity;++i)
            if(!source_gl_projectiles_[i].active){target=i;break;}
        if(target==kSourceGlCapacity)
            target=source_gl_cursor_%kSourceGlCapacity;
        SourceGlProjectile& gl=source_gl_projectiles_[target];
        ++source_gl_cursor_;
        const float dx=std::cos(angle),dy=std::sin(angle);
        const auto& p=player_.state();
        gl.x=p.x+dx*8.0f;
        gl.y=p.y+dy*8.0f-2.0f;
        gl.vx=dx*SourceGrenadeLauncher::kSpeed;
        gl.vy=dy*SourceGrenadeLauncher::kSpeed;
        gl.remaining=range_px;
        gl.base_angle=angle;
        gl.pox_round=pox_round;
        gl.active=true;
    }
    void source_spawn_pox_cloud(float x,float y,float noise_radius) noexcept {
        if(!source_pox_clouds_.spawn(x,y))return;
        npcs_.noise(x,y,noise_radius,true);
    }
    void source_finish_gl(SourceGlProjectile& gl,float x,float y) noexcept {
        if(gl.pox_round){
            source_spawn_pox_cloud(x,y,
                minidayz::items::SourcePoxCloud::kGrenadeNoiseRadius);
            source_combat_set_feedback("POX",0.5f);
        }else{
            spawn_source_gl_fragments(x,y,gl.base_angle);
            stage2_audio_.play_original_combat_sound("gl_explode",0.9f);
            source_combat_set_feedback("BOOM",0.5f);
        }
        gl.active=false;
    }
    bool source_try_gl_launcher(std::uint16_t item,bool quick,
                                const minidayz::items::SourceFirearmStats* stats) noexcept {
        using namespace minidayz::items;
        if(!source_gl_launcher(item) || !stats)return false;
        const auto loaded=equipment_.loaded_ammo(quick);
        if(loaded.count==0){
            stage2_audio_.play_original_combat_sound("empty_click",0.7f);
            source_combat_set_feedback("RELOAD",0.8f);
            source_combat_cooldown_ms_=120.0f;
            return true;
        }
        if(!source_gl_obstacles_clear()){
            source_combat_set_feedback("BLOCKED",0.6f);
            source_combat_cooldown_ms_=120.0f;
            return true;
        }
        float fx=0.0f,fy=0.0f;
        source_facing_unit(fx,fy);
        source_spawn_gl(std::atan2(fy,fx),
            SourceGrenadeLauncher::kMaxRangePx,
            source_gl_pox_round(loaded.ammo));
        (void)equipment_.consume_loaded_ammo(quick);
        if(!source_world_rule_wxnj_ && stats->wear_hundredths){
            if(quick) (void)equipment_.damage_quick_pistol_hundredths(
                stats->wear_hundredths);
            else (void)equipment_.damage_condition_hundredths(
                EquipmentSlot::weapon,stats->wear_hundredths);
        }
        source_combat_cooldown_ms_=static_cast<float>(stats->shot_delay_ms);
        stage2_audio_.play_original_combat_sound("gl_shot",0.9f);
        source_combat_set_feedback("GL",0.5f);
        return true;
    }
    void source_try_romero_alt() noexcept {
        using namespace minidayz::items;
        if(source_combat_firearm_busy())return;
        if(!source_alt_armed_){
            // Alternate attacks 282677008425580 / Check_ammo_inventory(17):
            // item_activate consumes one 12 Cal Ammo (event 630066337543509)
            // and sets G21=1; 875054325568454 then fires five object 227
            // pellets and clears G21.
            if(source_consume_inventory_item(17,1)){
                source_alt_armed_=true;
                source_combat_set_feedback("ALT READY",0.7f);
            }else source_combat_set_feedback("NEED 12 CAL",0.8f);
            return;
        }
        source_alt_armed_=false;
        float fx=0.0f,fy=0.0f;
        source_facing_unit(fx,fy);
        const float facing_angle=std::atan2(fy,fx);
        const SourceBallisticsRow pellet{244,0,
            SourceRomeroAlt::kPelletObject,SourceRomeroAlt::kPelletDamage,
            SourceRomeroAlt::kPelletSpeed,1,SourceRomeroAlt::kPelletHsClass,
            false,false};
        const float range_px=source_bullet_range_px_302(244,true,0);
        source_spawn_shot_particles(17,fx,fy);
        // Event 875054325568454: pellets use dispersion_angle,
        // bullet var8=1 only when dispersion_angle==dispersion_default,
        // then dispersion_angle += dispersion_pershot, wear -= 0.25
        // (unless perk_wxnj==1), noice(player,600), light 263 and
        // random izh_1/izh_2.
        const float spread=source_romero_spread_;
        const bool rested=spread<=SourceRomeroAlt::kSpreadMin+0.001f;
        auto& random=world_.source_random();
        for(int i=0;i<SourceRomeroAlt::kPellets;++i){
            const float unit=source_shot_unit(random());
            const float angle=facing_angle+
                (unit*2.0f-1.0f)*spread*0.01745329f;
            source_spawn_bullet(angle,pellet,range_px,0,rested);
        }
        source_romero_spread_=std::min(SourceRomeroAlt::kSpreadMax,
            spread+SourceRomeroAlt::kRecoilPerShot);
        if(!source_world_rule_wxnj_){
            const auto wear=static_cast<std::uint8_t>(
                SourceRomeroAlt::kWearHundredths);
            const bool quick=active_quick_pistol_ &&
                source_romero_alt_weapon(equipment_.quick_pistol());
            if(quick) (void)equipment_.damage_quick_pistol_hundredths(wear);
            else (void)equipment_.damage_condition_hundredths(
                EquipmentSlot::weapon,wear);
        }
        const auto& p=player_.state();
        npcs_.noise(p.x,p.y,600.0f,true);
        const char* wav=(random()&1u)?"izh_1":"izh_2";
        stage2_audio_.play_original_combat_sound(wav,0.9f);
        source_combat_set_feedback("SHOTGUN",0.5f);
    }
    void source_combat_alt_action(std::uint16_t item,bool quick) noexcept {
        using namespace minidayz::items;
        (void)quick;
        if(item==SourceFlamethrower::kWeaponItem){
            if(inventory_.equipped_backpack()!=SourceFlamethrower::kFuelPackItem){
                source_combat_set_feedback("NO FUEL PACK",0.8f);
                return;
            }
            if(source_fuel_pack_fuel_>=SourceFlamethrower::kMaxFuel){
                source_combat_set_feedback("FUEL FULL",0.7f);
                return;
            }
            // Gasoline Can item 53 stores its remaining fuel in condition
            // hundredths (100 = 4 x 25-unit uses). Pour only min(can,25,room).
            std::size_t can_slot=inventory_.capacity();
            float can_fuel=0.0f;
            for(std::size_t slot=0;slot<inventory_.capacity();++slot){
                const auto* can=inventory_.slot(slot);
                if(!can || can->item_id!=SourceFlamethrower::kGasolineItem ||
                   can->condition>100 || can->fractional_loss>=100)continue;
                const int hundredths=static_cast<int>(can->condition)*100-
                    static_cast<int>(can->fractional_loss);
                if(hundredths<=0)continue;
                can_slot=slot;
                can_fuel=static_cast<float>(hundredths)*0.01f;
                break;
            }
            if(can_slot>=inventory_.capacity()){
                source_combat_set_feedback("NEED GASOLINE",0.8f);
                return;
            }
            const auto pour=source_fuel_refuel_once(source_fuel_pack_fuel_,can_fuel);
            if(pour.poured<=0.0f){
                source_combat_set_feedback("NEED GASOLINE",0.8f);
                return;
            }
            (void)inventory_.damage_condition_hundredths(can_slot,
                static_cast<std::uint16_t>(pour.poured*100.0f+0.5f));
            source_fuel_pack_fuel_=pour.fuel;
            char text[32];
            std::snprintf(text,sizeof(text),"FUEL %d%%",
                static_cast<int>(source_fuel_pack_fuel_+0.5f));
            source_combat_set_feedback(text,1.2f);
            return;
        }
        if(source_romero_alt_weapon(item)){
            source_try_romero_alt();
            return;
        }
        if(source_gl_alt_weapon(item)){
            // Groza 184: G21 arms with VOG-25 inventory (item 106), then
            // alternate attack 162037744694251 launches object 947.
            if(source_alt_armed_){
                if(!source_gl_obstacles_clear()){
                    source_combat_set_feedback("BLOCKED",0.6f);
                    return;
                }
                source_alt_armed_=false;
                float fx=0.0f,fy=0.0f;
                source_facing_unit(fx,fy);
                source_spawn_gl(std::atan2(fy,fx),
                    SourceGrenadeLauncher::kMaxRangePx);
                stage2_audio_.play_original_combat_sound("gl_shot",0.9f);
                source_combat_set_feedback("GL",0.5f);
            }else if(source_consume_inventory_item(106,1)){
                // Item 106 branch 272857519327106 consumes one VOG-25 and
                // sets G21=1 before 162037744694251 launches object 947.
                source_alt_armed_=true;
                source_combat_set_feedback("GL READY",0.7f);
            }else source_combat_set_feedback("NEED VOG-25",0.8f);
            return;
        }
        // Unity 3.0.2 removes the old moshi fire-mode row from
        // Call_sub_menu (384527002489662 / 708499472355497).
        if(const char* label=source_fire_mode_submenu_label(
               item,source_fire_modes_.is_auto(item))){
            if(source_fire_modes_.toggle(item))
                source_combat_set_feedback(label,1.2f);
        }
    }
    void source_apply_player_hit(bool bullet,float amount) noexcept {
        using namespace minidayz::items;
        if(!player_.state().alive || !(amount>0.0f))return;
        const auto armor=equipment_.protection();
        const std::uint16_t helmet=equipment_.equipped(EquipmentSlot::head);
        const std::uint16_t outer=equipment_.equipped(EquipmentSlot::outerwear);
        const std::uint16_t vest=equipment_.equipped(EquipmentSlot::vest);
        const std::uint16_t pants=equipment_.equipped(EquipmentSlot::pants);
        const std::uint16_t hands=equipment_.equipped(EquipmentSlot::hands);
        const bool quick18=active_quick_pistol_ &&
            source_romero_alt_weapon(equipment_.quick_pistol());
        const auto* melee_base=source_melee_base(hands);
        SourcePlayerHitInput in{};
        in.bullet=bullet;
        in.helmet_category=source_helmet_category(helmet);
        in.outerwear_category=source_outerwear_category(outer);
        in.vest_category=source_vest_category(vest);
        in.pants_category=source_pants_category(pants);
        in.active_melee_category=quick18?0:
            (melee_base?melee_base->category:0);
        in.quick_category_18=quick18;
        in.perk_pilao_2=source_fatigue_.fatigued();
        in.perk_ssxs_1=source_stimulant_.active();
        // Unity 3.0.2 event 317509797733106: glove perk_shoutao in
        // {2,5,6} adds block +5 (item 1415, 137, 701). Event
        // 978003234628706: Work Boots item 1413 / perk_xie==3 adds +5.
        const auto glove_perk=minidayz::items::source_glove_perk_value(
            source_survival_.accessory(0).item);
        in.perk_shoutao_2=glove_perk==2u || glove_perk==5u ||
            glove_perk==6u;
        in.perk_xie_3=minidayz::items::source_boot_perk_value(
            source_survival_.accessory(1).item)==3u;
        in.has_item_1024=inventory_.count(1024)>0;
        in.bayonet_attached=minidayz::items::source_bayonet_attached(
            equipment_.weapon_state(false).silencer);
        in.perk_meleedef=perks_.level(SourcePerk::meleedef);
        if(!bullet){
            const int def_percent=source_player_def_percent(in);
            auto& random=world_.source_random();
            const float roll=source_shot_unit(random())*100.0f;
            if(!source_player_hit_lands(def_percent,roll)){
                source_combat_set_feedback("BLOCK",0.5f);
                return;
            }
        }
        player_.apply_damage(source_player_hit_damage(amount,armor));
        // Hit branches 908305907388678 / 682686209618980 / 786774070765635 /
        // 455693047057376 write Grayscale 50 and call Hit_effect.
        source_screen_effects_.on_player_hit();
    }
    void source_facing_unit(float& dx, float& dy) const noexcept {
        using minidayz::PlayerFacing;
        dx=player_.state().facing==PlayerFacing::left?-1.0f:
           player_.state().facing==PlayerFacing::right?1.0f:0.0f;
        dy=player_.state().facing==PlayerFacing::up?-1.0f:
           player_.state().facing==PlayerFacing::down?1.0f:0.0f;
    }
    minidayz::items::SourceAimModifiers source_aim_modifiers(
            std::uint16_t item,bool quick) const noexcept {
        const auto state=equipment_.weapon_state(quick);
        minidayz::items::SourceAimModifiers mods{};
        mods.var17=state.scope;
        mods.var18=state.silencer;
        mods.var20=state.grip;
        // perk_gunjiaojia is the decoded standing bipod state, not a SourcePerk.
        mods.perk_gunjiaojia=source_bipod_.active();
        // Item 820 attaches a Harris bipod to weapon 249 through var23==1.
        mods.harris_bipod=!quick && state.var23==1;
        (void)item;
        return mods;
    }
    bool source_combat_firearm_busy() const noexcept {
        return reload_timeline_.busy() || item_use_runtime_.busy() ||
               !player_.state().alive;
    }
    std::uint16_t source_active_firearm(bool& quick) const noexcept {
        quick=active_quick_pistol_ && equipment_.quick_pistol()!=0;
        return quick?equipment_.quick_pistol():
            equipment_.equipped(minidayz::items::EquipmentSlot::weapon);
    }
    void source_spawn_bullet(float angle,
                             const minidayz::items::SourceBallisticsRow& ballistics,
                             float range_px,std::uint8_t scope_bonus,
                             bool can_headshot) noexcept {
        SourceCombatBullet& bullet=
            source_bullets_[source_bullet_cursor_%kSourceBulletCapacity];
        ++source_bullet_cursor_;
        const float speed=static_cast<float>(ballistics.speed);
        const float dx=std::cos(angle),dy=std::sin(angle);
        const auto& p=player_.state();
        bullet.x=p.x+dx*8.0f;
        bullet.y=p.y+dy*8.0f-2.0f;
        bullet.vx=dx*speed;
        bullet.vy=dy*speed;
        bullet.remaining=range_px;
        bullet.travelled=0.0f;
        bullet.base_damage=static_cast<float>(ballistics.damage);
        bullet.hs_class=ballistics.hs_class;
        bullet.scope_bonus=scope_bonus;
        bullet.can_headshot=can_headshot;
        bullet.active=true;
    }
    void source_spawn_shot_particles(std::uint16_t ammo,float fx,float fy) noexcept {
        using namespace minidayz::items;
        auto& random=world_.source_random();
        const auto& p=player_.state();
        const float shell_jx=static_cast<float>(random()%5u)-2.0f;
        const float shell_jy=static_cast<float>(random()%5u)-2.0f;
        const float dust_jx=static_cast<float>(random()%5u)-2.0f;
        const float dust_jy=static_cast<float>(random()%5u)-2.0f;
        auto& shell=source_shot_particles_[
            source_shot_particle_cursor_%kSourceShotParticleCapacity];
        ++source_shot_particle_cursor_;
        shell.object=source_shell_object(ammo);
        shell.x=p.x+shell_jx;
        shell.y=p.y+shell_jy;
        shell.age=0.0f;
        shell.lifetime=source_shot_particle_lifetime(shell.object);
        auto& dust=source_shot_particles_[
            source_shot_particle_cursor_%kSourceShotParticleCapacity];
        ++source_shot_particle_cursor_;
        dust.object=526;
        dust.x=p.x+fx*8.0f+dust_jx;
        dust.y=p.y+fy*8.0f-2.0f+dust_jy;
        dust.age=0.0f;
        // Source 526 is a particle plugin object with no exported lifetime or
        // Fade duration; keep the short native puff.
        dust.lifetime=0.12f;
        // Firing events 8640466895600329 / 9289823164139154 /
        // 141155770583269 create muzzle flash 527 at the weapon muzzle.
        auto& flash=source_shot_particles_[
            source_shot_particle_cursor_%kSourceShotParticleCapacity];
        ++source_shot_particle_cursor_;
        flash.object=527;
        flash.x=p.x+fx*8.0f;
        flash.y=p.y+fy*8.0f-2.0f;
        flash.age=0.0f;
        flash.lifetime=source_shot_particle_lifetime(527);
    }
    void source_spawn_ground_impact(float x,float y) noexcept {
        using namespace minidayz::items;
        // Range_destroy children 4409896220240209 / 422269110892851 /
        // 3748289937195899 create ground hit 591 and dust 526 at the bullet.
        auto& impact=source_shot_particles_[
            source_shot_particle_cursor_%kSourceShotParticleCapacity];
        ++source_shot_particle_cursor_;
        impact.object=591;
        impact.x=x;
        impact.y=y;
        impact.age=0.0f;
        impact.lifetime=source_shot_particle_lifetime(591);
        auto& dust=source_shot_particles_[
            source_shot_particle_cursor_%kSourceShotParticleCapacity];
        ++source_shot_particle_cursor_;
        dust.object=526;
        dust.x=x;
        dust.y=y;
        dust.age=0.0f;
        dust.lifetime=0.12f;
    }
    bool source_try_firearm(bool burst_shot=false) noexcept {
        if(source_combat_firearm_busy() ||
           (!burst_shot && source_combat_cooldown_ms_>0.0f))
            return false;
        using namespace minidayz::items;
        bool quick=false;
        const std::uint16_t item=source_active_firearm(quick);
        if(source_gl_launcher(item))
            return source_try_gl_launcher(item,quick,source_firearm_stats(item));
        const auto* stats=source_firearm_stats_302(item);
        const bool romero=source_romero_alt_weapon(item);
        if(!stats && !romero)return false;
        const auto loaded=equipment_.loaded_ammo(quick);
        if(loaded.count==0){
            if(!burst_shot)
                stage2_audio_.play_original_combat_sound("empty_click",0.7f);
            source_combat_set_feedback("RELOAD",0.8f);
            source_combat_cooldown_ms_=120.0f;
            return false;
        }
        const auto* ballistics=source_ballistics_302(item,loaded.ammo);
        if(!ballistics){
            source_combat_set_feedback("NO SOURCE",0.8f);
            return false;
        }
        const auto mods=source_aim_modifiers(item,quick);
        bool rested=true;
        float spread=0.0f;
        if(stats){
            rested=source_dispersion_.at_resting(item,quick,mods);
            spread=source_dispersion_.shot_spread(item,quick,mods);
        }else if(source_romero_alt_weapon(item)){
            // Primary Romero 244 shares the quick dispersion state with its
            // alternate pellets (spread 25-12, aim speed 3, recoil 10).
            spread=source_romero_spread_;
            rested=spread<=SourceRomeroAlt::kSpreadMin+0.001f;
        }
        const auto state=equipment_.weapon_state(quick);
        const float range_px=source_bullet_range_px_302(item,quick,state.scope);
        const std::uint8_t scope_bonus=source_scope_headshot_bonus_302(
            item,state.scope,state.silencer);
        const bool can_headshot=rested && ballistics->headshot_at_rest &&
                                !ballistics->var9_rest_neg1;
        float fx=0.0f,fy=0.0f;
        source_facing_unit(fx,fy);
        const float facing_angle=std::atan2(fy,fx);
        auto& random=world_.source_random();
        for(std::uint8_t i=0;i<ballistics->pellets;++i){
            const float spread_unit=source_shot_unit(random());
            const float angle=facing_angle+
                (spread_unit*2.0f-1.0f)*spread*0.01745329f;
            source_spawn_bullet(angle,*ballistics,range_px,scope_bonus,
                                can_headshot);
        }
        (void)equipment_.consume_loaded_ammo(quick);
        if(!stats && source_romero_alt_weapon(item))
            source_romero_spread_=std::min(SourceRomeroAlt::kSpreadMax,
                source_romero_spread_+SourceRomeroAlt::kRecoilPerShot);
        source_spawn_shot_particles(loaded.ammo,fx,fy);
        // Root firing events cancel Wear per shot when perk_wxnj==1.
        if(!source_world_rule_wxnj_){
            const std::uint8_t wear=stats?stats->wear_hundredths:
                static_cast<std::uint8_t>(25);
            if(quick) (void)equipment_.damage_quick_pistol_hundredths(wear);
            else (void)equipment_.damage_condition_hundredths(
                EquipmentSlot::weapon,wear);
        }
        source_combat_cooldown_ms_=burst_shot?0.0f:
            static_cast<float>(stats?stats->shot_delay_ms:0u);
        if(const char* wav=minidayz::items::source_firearm_sound_name(item,quick,
               static_cast<std::uint32_t>(random()),state.silencer)){
            stage2_audio_.play_original_combat_sound(wav,0.9f);
        }
        const auto& p=player_.state();
        npcs_.noise(p.x,p.y,600.0f,true);
        return true;
    }
    void source_try_melee() noexcept {
        using namespace minidayz::items;
        if(source_combat_firearm_busy() || source_combat_cooldown_ms_>0.0f)
            return;
        const std::uint16_t hands=equipment_.equipped(EquipmentSlot::hands);
        const std::uint16_t quick_item=equipment_.quick_pistol();
        std::uint16_t melee_item=hands;
        bool bayonet_swing=false;
        if(melee_item==0 && !active_quick_pistol_ &&
           equipment_.equipped(EquipmentSlot::weapon)){
            const auto bayonet=source_bayonet_melee_item(
                equipment_.weapon_state(false).silencer);
            if(bayonet){melee_item=bayonet;bayonet_swing=true;}
        }
        if(melee_item==0 && active_quick_pistol_ && quick_item &&
           source_romero_alt_weapon(quick_item) && source_melee_stats_302(quick_item))
            melee_item=quick_item;
        const auto* stats=source_melee_stats_302(melee_item);
        if(melee_item!=0 && !stats){
            source_combat_set_feedback("NO MELEE WEAPON",0.8f);
            return;
        }
        auto& random=world_.source_random();
        if(const char* wav=(random()&1u)?"punch_swipes_1":"punch_swipes_0")
            stage2_audio_.play_original_combat_sound(wav,0.85f);
        float fx=0.0f,fy=0.0f;
        source_facing_unit(fx,fy);
        const float facing_angle=std::atan2(fy,fx);
        const bool quick3g=melee_item==244 || melee_item==785;
        const float cooldown=quick3g?SourceMeleeSwing::kQuick3gCooldownMs
            :stats?static_cast<float>(stats->attack_speed_ms):500.0f;
        source_combat_cooldown_ms_=cooldown;
        if(bayonet_swing){
            auto weapon_state=equipment_.weapon_state(false);
            const auto swing=source_swing_bayonet(
                weapon_state,source_world_rule_wxnj_);
            (void)equipment_.restore_weapon_state(weapon_state,false);
            if(swing==SourceBayonetSwing::broke)
                source_combat_set_feedback("The bayonet broke and fell off",1.5f);
        }
        // Melee events 2144307765286239 / 2098275646157213 spawn original
        // object 204 at the crosshair on every swing.
        source_melee_swing_seconds_=SourceMeleeSwing::kVisualSeconds;
        // Torch item 216 (event 791741637642872) spawns flame bullet 1389
        // at the crosshair while its swing keeps base damage 10.
        if(melee_item==216) source_spawn_flame_bullet(facing_angle);
        int best=-1;
        float best_distance=1.0e9f;
        for(std::size_t i=0;i<npcs_.count();++i){
            const auto* actor=npcs_.actor(i);
            if(!actor || !actor->alive)continue;
            const float dx=actor->x-player_.state().x;
            const float dy=actor->y-player_.state().y;
            if(!source_melee_arc_contains(dx,dy,facing_angle))continue;
            const float distance=std::hypot(dx,dy);
            if(distance<best_distance){
                best_distance=distance;
                best=static_cast<int>(i);
            }
        }
        if(best<0){
            source_combat_set_feedback("NO TARGET",0.6f);
            return;
        }
        const float damage_unit=source_shot_unit(random());
        const float crit_unit=source_shot_unit(random());
        const auto glove_perk=minidayz::items::source_glove_perk_value(
            source_survival_.accessory(0).item);
        const int crit_bonus=static_cast<int>(
            minidayz::items::source_melee_crit_bonus(glove_perk,
                perks_.level(SourcePerk::meleeatk)));
        const auto hit=source_melee_hit_with_override(melee_item,stats,
            damage_unit,crit_unit,perks_.level(SourcePerk::meleeatk),
            crit_bonus);
        npcs_.damage(static_cast<std::size_t>(best),hit.damage,source_byt_hp_);
        if(!source_world_rule_wxnj_ && melee_item==hands && stats &&
           stats->wear_hundredths)
            (void)equipment_.damage_condition_hundredths(
                EquipmentSlot::hands,stats->wear_hundredths);
        source_combat_set_feedback(hit.critical?"CRITICAL HIT":"HIT",0.5f);
    }
    void source_combat_update(const minidayz::InputState& input,float dt) noexcept {
        if(paused_) return;
        const float step=std::max(0.0f,dt);
        source_combat_cooldown_ms_=std::max(0.0f,source_combat_cooldown_ms_-step*1000.0f);
        source_combat_feedback_seconds_=std::max(0.0f,
            source_combat_feedback_seconds_-step);
        source_melee_swing_seconds_=std::max(0.0f,
            source_melee_swing_seconds_-step);
        for(auto& particle:source_shot_particles_){
            if(particle.lifetime<=0.0f)continue;
            particle.age+=step;
            if(particle.age>=particle.lifetime)particle.lifetime=0.0f;
        }
        bool quick=false;
        const std::uint16_t firearm=source_active_firearm(quick);
        const auto intent=read_player_movement(input);
        const bool moving=std::hypot(intent.move_x,intent.move_y)>0.001f;
        const auto* aim_binding=minidayz::items::source_combat_aim_binding(firearm);
        const std::uint8_t aim_code=(!quick && aim_binding)?aim_binding->code:0u;
        source_bipod_.update(step,!quick && firearm!=0,moving,source_perk_cn_,aim_code);
        source_fatigue_.tick(source_world_rule_xgzz_,
            day_night_.snapshot().timer_all);
        source_screen_effects_.tick(step);
        if(!player_.state().alive) source_screen_effects_.on_player_dead();
        // map_fs radiation visuals 481937425817726 -> 710373637744358 set
        // fs_buff on objects 1062/716/849/934 while the player is inside the
        // radiation passage; leave 368947078411327 restores "Default".
        if(npcs_.fs_buff_applied()!=source_terminal_map_fs_ ||
           source_terminal_map_fs_)
            npcs_.set_all_fs_buff(source_terminal_map_fs_);
        const auto mods=source_aim_modifiers(firearm,quick);
        (void)source_dispersion_.update(firearm,quick,step,moving,mods);
        // Romero 77 alternate mode uses the same dispersion rules from its
        // verified description: spread 25-12, aim speed 3, recoil 10,
        // run penalty 2. The original clears player var27 on release, so
        // only an armed throwable (not a flying/resting one) blocks combat.
        if(minidayz::items::source_romero_alt_weapon(firearm)){
            using Romero=minidayz::items::SourceRomeroAlt;
            if(!source_romero_spread_initialized_){
                source_romero_spread_=Romero::kSpreadMax;
                source_romero_spread_initialized_=true;
            }
            const float target=moving
                ?std::min(Romero::kSpreadMax,
                          Romero::kSpreadMin+Romero::kRunPenalty)
                :Romero::kSpreadMin;
            const float delta=step*Romero::kAimSpeed;
            if(source_romero_spread_<target)
                source_romero_spread_=std::min(target,
                    source_romero_spread_+delta);
            else if(source_romero_spread_>target)
                source_romero_spread_=std::max(target,
                    source_romero_spread_-delta);
        }else source_romero_spread_initialized_=false;
        if(player_.state().alive && !minimap_open_ &&
           !crafting_open_ && !nearby_open_ && !storage_open_ &&
           !perks_open_ && !details_open_ && !source_throwable_.armed()){
            using namespace minidayz::items;
            // Fuel Pack item 462 must be the equipped backpack (object 1390
            // var0==1); template fuel var6=100 up to 200.
            const bool has_pack=inventory_.equipped_backpack()==
                SourceFlamethrower::kFuelPackItem;
            source_fuel_pack_fuel_=std::max(0.0f,std::min(
                SourceFlamethrower::kMaxFuel,source_fuel_pack_fuel_));
            if((input.pressed & KEY_L) && selected_inventory_slot_<0)
                source_combat_alt_action(firearm,quick);
            // Burst branches repeat Ammoleft with Wait loopindex*0.05.
            if(source_burst_remaining_>0){
                bool bquick=false;
                const std::uint16_t bitem=source_active_firearm(bquick);
                if(bitem!=source_burst_item_ || bquick!=source_burst_quick_ ||
                   equipment_.loaded_ammo(bquick).count==0){
                    source_burst_remaining_=0;
                }else{
                    source_burst_timer_-=step;
                    while(source_burst_remaining_>0 && source_burst_timer_<=0.0f){
                        if(source_try_firearm(true)){
                            --source_burst_remaining_;
                            source_burst_timer_+=SourceFireModeState::kBurstSpacingSeconds;
                        }else{
                            source_burst_remaining_=0;
                            break;
                        }
                    }
                }
            }
            const bool trigger=(input.pressed|input.held)&KEY_ZR;
            if(input.pressed & KEY_ZR){
                if(firearm==SourceFlamethrower::kWeaponItem){
                    // Held trigger drains fuel continuously below.
                }else if(source_gl_launcher(firearm) ||
                         source_romero_alt_weapon(firearm)){
                    (void)source_try_firearm();
                }else if(source_firearm_stats_302(firearm)){
                    if(!source_combat_firearm_busy() &&
                       source_combat_cooldown_ms_<=0.0f){
                        const auto loaded=equipment_.loaded_ammo(quick);
                        const auto burst=source_fire_modes_.burst_size(firearm,
                            static_cast<std::uint8_t>(std::min<std::uint32_t>(
                                loaded.count,255u)));
                        if(burst>1){
                            if(source_try_firearm(true)){
                                source_burst_remaining_=static_cast<std::uint8_t>(burst-1);
                                source_burst_timer_=SourceFireModeState::kBurstSpacingSeconds;
                                source_burst_item_=firearm;
                                source_burst_quick_=quick;
                            }
                        }else (void)source_try_firearm();
                    }
                }else source_try_melee();
            }
            // 230 Milkor MGL runs Every 0.3s while the trigger is held;
            // 243 flamethrower runs Every 0.01s while fuel pack has fuel.
            if(firearm==230 && trigger) (void)source_try_firearm();
            if(firearm==SourceFlamethrower::kWeaponItem && trigger){
                if(inventory_.equipped_backpack()!=SourceFlamethrower::kFuelPackItem){
                    source_combat_set_feedback("NO FUEL PACK",0.5f);
                    source_flame_spawn_accum_=0.0f;
                }else if(source_fuel_pack_fuel_<=0.0f){
                    source_combat_set_feedback("NO FUEL",0.5f);
                    source_flame_spawn_accum_=0.0f;
                }else if(!source_combat_firearm_busy()){
                    float fx=0.0f,fy=0.0f;
                    source_facing_unit(fx,fy);
                    const float angle=std::atan2(fy,fx);
                    source_flame_spawn_accum_=std::min(0.05f,
                        source_flame_spawn_accum_+step);
                    while(source_flame_spawn_accum_>=SourceFlamethrower::kSpawnInterval &&
                          source_fuel_pack_fuel_>0.0f){
                        source_flame_spawn_accum_-=SourceFlamethrower::kSpawnInterval;
                        source_spawn_flame_bullet(angle);
                        source_fuel_pack_fuel_=source_fuel_after_tick(
                            source_fuel_pack_fuel_);
                        char text[32];
                        std::snprintf(text,sizeof(text),"FUEL %d%%",
                            static_cast<int>(source_fuel_pack_fuel_+0.5f));
                        source_combat_set_feedback(text,0.15f);
                    }
                }
            }else source_flame_spawn_accum_=0.0f;
            if(input.pressed & KEY_ZL) source_try_melee();
            if(input.pressed & KEY_B) (void)try_reload_active();
        }
        auto segment_hit=[&](float ax,float ay,float bx,float by,
                             float cx,float cy,float& out_t) noexcept {
            const float abx=bx-ax,aby=by-ay;
            const float length_sq=abx*abx+aby*aby;
            float t=length_sq>0.0001f?
                ((cx-ax)*abx+(cy-ay)*aby)/length_sq:0.0f;
            t=std::max(0.0f,std::min(1.0f,t));
            const float px=ax+abx*t,py=ay+aby*t;
            const float dx=cx-px,dy=cy-py;
            out_t=t;
            return dx*dx+dy*dy<=
                kSourceBulletHitRadius*kSourceBulletHitRadius;
        };
        // Sweep the whole movement segment every 4 px. The old endpoint-only
        // check missed thin walls and let fast bullets hit NPCs through walls.
        auto wall_sweep=[&](float ax,float ay,float bx,float by) noexcept {
            const float dx=bx-ax,dy=by-ay;
            const float distance=std::hypot(dx,dy);
            if(!(distance>0.0f))return blocked(this,bx,by)?0.0f:2.0f;
            const int steps=std::max(1,static_cast<int>(
                std::ceil(distance/4.0f)));
            for(int i=1;i<=steps;++i){
                const float t=static_cast<float>(i)/static_cast<float>(steps);
                if(blocked(this,ax+dx*t,ay+dy*t))return t;
            }
            return 2.0f;
        };
        for(auto& bullet:source_bullets_){
            if(!bullet.active)continue;
            if(step<=0.0f || bullet.remaining<=0.0f){
                bullet.active=false;
                continue;
            }
            const float speed=std::hypot(bullet.vx,bullet.vy);
            const float travel=std::min(speed*step,bullet.remaining);
            if(!(speed>0.001f) || !(travel>0.0f)){
                bullet.active=false;
                continue;
            }
            const float sx=bullet.x+bullet.vx/speed*travel;
            const float sy=bullet.y+bullet.vy/speed*travel;
            int hit_index=-1;
            float hit_t=2.0f;
            for(std::size_t i=0;i<npcs_.count();++i){
                const auto* actor=npcs_.actor(i);
                if(!actor || !actor->alive)continue;
                float t=0.0f;
                if(segment_hit(bullet.x,bullet.y,sx,sy,
                               actor->x,actor->y-2.0f,t) && t<hit_t){
                    hit_t=t;
                    hit_index=static_cast<int>(i);
                }
            }
            const float wall_t=wall_sweep(bullet.x,bullet.y,sx,sy);
            if(hit_index>=0 && hit_t<=wall_t){
                auto& random=world_.source_random();
                const float damage_unit=minidayz::items::source_shot_unit(random());
                const float hit_distance=bullet.travelled+travel*hit_t;
                const std::uint8_t range_class=
                    minidayz::items::source_bullet_hs_class_for_distance(hit_distance);
                const std::uint8_t hs_class=std::min(bullet.hs_class,range_class);
                bool headshot=false;
                if(bullet.can_headshot){
                    // Source Bullets_dmg_deal adds +20 HS_power while the
                    // stimulant (perk_ssxs) is active at hit time.
                    const std::uint8_t headshot_chance=
                        minidayz::items::source_headshot_chance_percent(
                            static_cast<float>(bullet.scope_bonus),
                            perks_.level(minidayz::items::SourcePerk::header),
                            source_stimulant_.active(),hs_class);
                    headshot=minidayz::items::source_shot_unit(random())*100.0f <
                        static_cast<float>(headshot_chance);
                }
                const float damage=minidayz::items::source_bullet_hit_damage(
                    bullet.base_damage,damage_unit,headshot,
                    perks_.level(minidayz::items::SourcePerk::header));
                npcs_.damage(static_cast<std::size_t>(hit_index),damage,source_byt_hp_);
                bullet.active=false;
                continue;
            }
            if(wall_t<=1.0f){
                const float hit_x=bullet.x+(sx-bullet.x)*wall_t;
                const float hit_y=bullet.y+(sy-bullet.y)*wall_t;
                // Root Bullets parameters 5202978245239527 /
                // 8407650361789881: a non-fire object-1031 bullet that
                // overlaps a linked standing 345 trunk hits that tree
                // (chop/fall sounds, HP decrement, zero-HP drops). Native
                // source_bullets_ are the player firearm bullets; flames
                // and grenade launcher rounds use their own arrays.
                std::size_t trunk=world_.placement_count();
                if(blocked_at(this,hit_x,hit_y,&trunk)){
                    minidayz::world_source::SourceTreeProjectileCollision
                        collision{};
                    collision.object=1031;
                    collision.type="";
                    collision.flag7=true;
                    collision.collided_with_selected_trunk=true;
                    const auto contact=minidayz::world_source::
                        dispatch_source_tree_projectile_collision(
                            world_,trunk,collision,ground_loot_,
                            world_.source_random());
                    if(contact.outcome!=
                       minidayz::world_source::TreeHitOutcome::Rejected){
                        play_tree_contact_cues(contact);
                        if(contact.outcome==
                           minidayz::world_source::TreeHitOutcome::Fallen){
                            source_furniture_feedback_="TREE FELLED";
                            source_furniture_feedback_seconds_=3.0f;
                        }
                        bullet.active=false;
                        continue;
                    }
                }
                source_spawn_ground_impact(hit_x,hit_y);
                bullet.active=false;
                continue;
            }
            bullet.remaining-=travel;
            bullet.travelled+=travel;
            if(bullet.remaining<=0.0f){
                source_spawn_ground_impact(sx,sy);
                bullet.active=false;
                continue;
            }
            bullet.x=sx;
            bullet.y=sy;
        }
        // Flame bullet 1389 movement and Molotov_damage tick (15 damage
        // every 0.1s to NPCs overlapping 900/901/1389).
        for(auto& flame:source_flames_){
            if(!flame.active)continue;
            if(step<=0.0f || flame.remaining<=0.0f){
                flame.active=false;
                continue;
            }
            const float speed=std::hypot(flame.vx,flame.vy);
            const float travel=std::min(speed*step,flame.remaining);
            if(!(speed>0.001f) || !(travel>0.0f)){
                flame.active=false;
                continue;
            }
            const float nx=flame.x+flame.vx/speed*travel;
            const float ny=flame.y+flame.vy/speed*travel;
            if(wall_sweep(flame.x,flame.y,nx,ny)<=1.0f ||
               flame.remaining<=travel){
                flame.active=false;
                continue;
            }
            flame.remaining-=travel;
            flame.x=nx;
            flame.y=ny;
        }
        source_flame_damage_accum_+=step;
        while(source_flame_damage_accum_>=
              minidayz::items::SourceFlamethrower::kFireInterval){
            source_flame_damage_accum_-=
                minidayz::items::SourceFlamethrower::kFireInterval;
            for(std::size_t i=0;i<npcs_.count();++i){
                const auto* actor=npcs_.actor(i);
                if(!actor || !actor->alive)continue;
                bool burning=false;
                for(const auto& flame:source_flames_){
                    if(!flame.active)continue;
                    const float dx=flame.x-actor->x;
                    const float dy=flame.y-(actor->y-2.0f);
                    if(dx*dx+dy*dy<=
                       kSourceBulletHitRadius*kSourceBulletHitRadius){
                        burning=true;
                        break;
                    }
                }
                if(burning) npcs_.damage(i,
                    minidayz::items::SourceFlamethrower::kFireDamage,
                    source_byt_hp_);
            }
        }
        // Grenade launcher 947 travel and explosion event 374139560228209.
        for(auto& gl:source_gl_projectiles_){
            if(!gl.active)continue;
            if(step<=0.0f || gl.remaining<=0.0f){
                source_finish_gl(gl,gl.x,gl.y);
                continue;
            }
            const float speed=std::hypot(gl.vx,gl.vy);
            const float travel=std::min(speed*step,gl.remaining);
            if(!(speed>0.001f) || !(travel>0.0f)){
                gl.active=false;
                continue;
            }
            const float nx=gl.x+gl.vx/speed*travel;
            const float ny=gl.y+gl.vy/speed*travel;
            float explode_t=wall_sweep(gl.x,gl.y,nx,ny);
            for(std::size_t i=0;i<npcs_.count();++i){
                const auto* actor=npcs_.actor(i);
                if(!actor || !actor->alive)continue;
                float t=0.0f;
                if(segment_hit(gl.x,gl.y,nx,ny,
                               actor->x,actor->y-2.0f,t) && t<explode_t)
                    explode_t=t;
            }
            if(gl.remaining<=travel && explode_t>1.0f)explode_t=1.0f;
            if(explode_t<=1.0f){
                const float ix=gl.x+(nx-gl.x)*explode_t;
                const float iy=gl.y+(ny-gl.y)*explode_t;
                source_finish_gl(gl,ix,iy);
                continue;
            }
            gl.remaining-=travel;
            gl.x=nx;
            gl.y=ny;
        }
    }
    // Physical reload button (KEY_B; B is also the run button): find the first inventory slot that
    // holds matching ammunition for the active firearm and start the original
    // Mag_reload timeline through the same touch-inventory reload path.
    bool try_reload_active() noexcept {
        if(source_combat_firearm_busy() || source_combat_cooldown_ms_>0.0f)
            return false;
        bool quick=false;
        if(!source_active_firearm(quick)) return false;
        for(std::size_t slot=0;slot<inventory_.capacity();++slot){
            if(!inventory_.slot(slot)) continue;
            if(try_reload_from_inventory(slot,quick)) return true;
        }
        return false;
    }
    bool try_reload_from_inventory(std::size_t slot,bool quick) noexcept {
        if(reload_timeline_.busy() || item_use_runtime_.busy() ||
           !player_.state().alive)return false;
        const auto* rule=equipment_.reload_from_inventory(inventory_,slot,quick);
        if(!rule)return false;
        active_quick_pistol_=quick;
        if(!quick)active_held_slot_=minidayz::items::EquipmentSlot::weapon;
        const float seconds=minidayz::items::source_reload_seconds(
            *rule,equipment_.weapon_state(quick).belt);
        return reload_timeline_.begin(*rule,quick,seconds,
            [this](unsigned family,unsigned step){emit_reload_cue(family,step);});
    }
    bool collect_source_filter_water(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->item_id!=759 || item->count!=1 ||
           !player_.state().alive || reload_timeline_.busy() ||
           item_use_runtime_.busy() || bridge_crossing_.active())return false;
        // Source glwater compares sprite181, whose authored collision
        // bounds are 30x30, with Tilemap208's original polygons.
        const auto& player=player_.state();
        if(!terrain_collision_.water_overlaps(player.x,player.y,15.0f) &&
           !world_.source_pond_overlaps(player.x,player.y,15.0f))return false;
        auto next_inventory=inventory_;
        auto next_runtime=item_use_runtime_;
        if(!next_inventory.remove(slot,1) || !next_runtime.begin_filter_collection())
            return false;
        inventory_=next_inventory;
        item_use_runtime_=next_runtime;
        stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::canteenFill);
        return true;
    }

    bool try_attach_from_inventory(std::size_t slot,bool quick) noexcept {
        if(reload_timeline_.busy() || item_use_runtime_.busy() || !player_.state().alive)return false;
        if(!equipment_.attach_from_inventory(inventory_,slot,quick))return false;
        stage2_audio_.play_original_reload_sound(minidayz::items::SourceReloadCue::reload_pistol,0.56234133f);
        return true;
    }

    static constexpr char kIncompatibleLinerMessage[]="I can't wear it over the liner.";
    static constexpr char kMissingIgnitionMessage[]="I need fire to light it.";
    static constexpr char kIsolationGearMessage[]="I can\'t do that.";
    static constexpr char kIsolationCooldownMessage[]="Can\'t be used at the moment.";

    bool use_cigarettes(std::size_t slot) noexcept {
        using namespace minidayz::items;
        using Sound = minidayz::OriginalWorldSound;
        if (!player_.state().alive || item_use_runtime_.busy()) return false;
        const auto& player = player_.state();
        bool near_fire = false;
        for (std::size_t i=0; i<world_.placement_count(); ++i) {
            const auto* fire = world_.placement(i);
            if (fire && fire->object==284 && world_.source_placement_active(*fire) &&
                minidayz::world_source::source_player_overlaps_world_rect(
                    *fire,{player.x,player.y},0.5f,0.5f)) {
                near_fire = true;
                break;
            }
        }
        if (!near_fire) near_fire = source_campfires_.near_lit(player.x, player.y);
        auto next = inventory_;
        if (!next.remove(slot,1)) return false;
        if (!near_fire) {
            const std::uint16_t ignition = next.count(24) ? 24 : 125;
            std::size_t i=0;
            for (; i<next.capacity(); ++i) {
                const auto* item=next.slot(i);
                if (item && item->item_id==ignition && next.remove(i,1)) break;
            }
            if (i==next.capacity()) {
                source_furniture_feedback_=kMissingIgnitionMessage;
                source_furniture_feedback_seconds_=3.0f;
                return false;
            }
            stage2_audio_.play_original_world_sound(ignition==24 ? Sound::matchStrike : Sound::lighter);
        }
        if (!item_use_runtime_.begin_smoking()) return false;
        inventory_=next;
        return true;
    }

    // Original campfire object 262. Root item 23 subevent 309928188204689
    // deploys it after Wait 3 with var0=0 and var1=3; items 24 and 125
    // subevents 3911002517680915 and 275024665338449 light an overlapped
    // unlit 262, consume one item and start Timer "Burn" 180. Objects 261
    // and 670 (night glow and dynamic light) are Step 7 and are recorded in
    // the tracker.
    bool use_source_campfire(std::size_t slot, std::uint16_t item_id) noexcept {
        using namespace minidayz::items;
        if(!player_.state().alive || item_use_runtime_.busy()) return false;
        const auto& survivor=player_.state();
        if(item_id==ItemUseRuntime::kCampfireKitItemId){
            // Subevent 466961906289935: near a burning fire only logs.
            if(source_campfires_.near_lit(survivor.x,survivor.y)) return false;
            auto next_use=item_use_runtime_;
            auto next_inventory=inventory_;
            if(!next_use.begin_campfire_deploy() ||
               !next_inventory.remove(slot,1)) return false;
            item_use_runtime_=next_use;
            inventory_=next_inventory;
            return true;
        }
        if(item_id!=24 && item_id!=125) return false;
        const int index=source_campfires_.find_unlit_overlapping(survivor.x,survivor.y);
        if(index<0) return false;
        auto next_use=item_use_runtime_;
        auto next_inventory=inventory_;
        if(!next_inventory.remove(slot,1) ||
           !next_use.begin_campfire_light(item_id)) return false;
        // Source event 3911002517680915 / 275024665338449: consume one,
        // play match_burn at 0 dB, lock var21 and Wait(3), then set 262
        // var0=1 and start Timer Burn 180.
        inventory_=next_inventory;
        item_use_runtime_=next_use;
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::matchBurn);
        return true;
    }

    // Root Sub_menu UID921847687871326 exposes geli for GUI t12 frames
    // 10,11,12,13,16 independently of protection or timer state.
    static constexpr bool isolation_menu_available(std::uint16_t id) noexcept {
        const auto icon=minidayz::items::ui::original_gui_icon(id);
        return icon.object==12 && ((icon.frame>=10 && icon.frame<=13) || icon.frame==16);
    }
    // Compile-time regression against the exact original t12 submenu domain.
    // Keep these checks in the live translation unit (the class is private).
    bool isolation_gear_ready() const noexcept {
        static_assert(isolation_menu_available(409) && isolation_menu_available(410) &&
                      isolation_menu_available(411) && isolation_menu_available(412) &&
                      isolation_menu_available(415));
        static_assert(!isolation_menu_available(408) && !isolation_menu_available(413) &&
                      !isolation_menu_available(414) && !isolation_menu_available(0));
        using minidayz::items::EquipmentSlot;
        constexpr auto index=static_cast<unsigned>(EquipmentSlot::vest);
        const auto id=equipment_.equipped(EquipmentSlot::vest);
        const int condition=equipment_.snapshot().conditions[index]*100-equipment_.fraction_snapshot().fractional_loss[index];
        // Root var20 is the independent reinforced liner, never the armor
        // condition. -1 stays unavailable until the source copy fills it.
        return minidayz::items::source_chemical_protection(id,condition,
            equipment_.source_vest_liner_hundredths(),
            source_survival_.nbc_accessories()).isolation;
    }
    minidayz::items::SourcePoxProtection source_pox_protection_gear() const noexcept {
        using minidayz::items::EquipmentSlot;
        constexpr auto index=static_cast<unsigned>(EquipmentSlot::vest);
        const auto id=equipment_.equipped(EquipmentSlot::vest);
        const int condition=equipment_.snapshot().conditions[index]*100-
            equipment_.fraction_snapshot().fractional_loss[index];
        return minidayz::items::source_pox_protection(id,condition,
            equipment_.source_vest_liner_hundredths());
    }
    bool change_accessory(unsigned index,int inventory_slot) noexcept {
        if(item_use_runtime_.busy() || reload_timeline_.busy() || !player_.state().alive)return false;
        auto bag=inventory_;
        minidayz::items::SourceAccessory next{};
        if(index==0){
            // Root item 757 branch 316013471203573 calls xx_tuoshoutao and
            // sets perk_shoutao = 3. xx_tuoshoutao returns the old glove
            // before selected-slot removal with source condition 0, ignores
            // a full-bag failure and plays pickup sound on success.
            minidayz::items::SourceGloveSwap swapped{};
            if(!minidayz::items::source_glove_swap(
                   bag,inventory_slot,source_survival_.accessory(0),
                   next,swapped))return false;
            inventory_=bag;
            source_survival_.set_accessory(0,next);
            source_survival_.check_isolation_gear(isolation_gear_ready());
            if(swapped.returned_old)stage2_audio_.play_item_pickup();
            return true;
        }
        if(index==1){
            // Unity 3.0.2 xx_tuoxie (UID 423998029655065) returns boots by
            // perk_xie before selected-slot removal with condition 0.
            minidayz::items::SourceBootSwap swapped{};
            if(!minidayz::items::source_boot_swap(
                   bag,inventory_slot,source_survival_.accessory(1),
                   next,swapped))return false;
            inventory_=bag;
            source_survival_.set_accessory(1,next);
            source_survival_.check_isolation_gear(isolation_gear_ready());
            if(swapped.returned_old)stage2_audio_.play_item_pickup();
            return true;
        }
        if(inventory_slot>=0){
            const auto* item=bag.slot(inventory_slot);
            if(!item || item->count!=1 || minidayz::items::source_accessory_slot(item->item_id)!=static_cast<int>(index))return false;
            next={item->item_id,item->condition,item->fractional_loss};
            if(!bag.remove(inventory_slot,1))return false;
        }
        const auto old=source_survival_.accessory(index);
        if(old.item && !bag.add(old.item,1,0,old.condition,old.fraction))return false;
        inventory_=bag;
        source_survival_.set_accessory(index,next);
        source_survival_.check_isolation_gear(isolation_gear_ready());
        return true;
    }

    // Original root item 82 branch 829450273651425: Hacksaw 82 is reusable.
    // It saws one of four primary firearms into a shortened ground item at
    // player x, y + 15, then locks the survivor with var21 for 2 seconds.
    bool use_source_hacksaw(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kHacksawItemId ||
           item->count<1 || !player_.state().alive)return false;
        if(item_use_runtime_.busy() || reload_timeline_.busy())return false;
        if(!source_hacksaw_rule(
               equipment_.equipped(EquipmentSlot::weapon)))return false;
        auto next_use=item_use_runtime_;
        if(!next_use.begin_hacksaw())return false;
        const auto& survivor=player_.state();
        if(!source_hacksaw_cut_weapon(inventory_,equipment_,ground_loot_,
               survivor.x,survivor.y))return false;
        item_use_runtime_=next_use;
        if(!active_quick_pistol_)active_held_slot_=EquipmentSlot::hands;
        return true;
    }

    bool use_source_ground_place_item(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        const bool unity_place=item && !item->empty() &&
            unity_302_is_ground_place_item(item->item_id);
        if(!item || item->empty() || item->count!=1 ||
           (!source_ground_place_item(item->item_id) && !unity_place) ||
           !player_.state().alive || item_use_runtime_.busy())return false;
        const auto& actor=player_.state();
        if(unity_place){
            const auto source_id=item->item_id;
            const auto ground_id=unity_302_ground_place_target(source_id);
            const GroundItem ground{ground_id,1,item->condition,0};
            if(!ground_loot_.can_add(ground,actor.x,actor.y))return false;
            auto next=inventory_;
            if(!next.remove(slot,1))return false;
            const GroundItem next_ground{ground_id,1,item->condition,0};
            if(!ground_loot_.add(next_ground,actor.x,actor.y))return false;
            inventory_=next;
            play_original_drop_audio(source_id);
            return true;
        }
        GroundItem ground{item->item_id,1,item->condition,0};
        if(!ground_loot_.can_add(ground,actor.x,actor.y))return false;
        auto next=inventory_;
        SourcePlacedGroundItem placed{};
        if(source_place_ground_item(next,slot,false,placed)!=
           SourceGroundPlaceOutcome::placed)return false;
        const GroundItem next_ground{placed.item_id,1,placed.condition,0};
        if(!ground_loot_.add(next_ground,actor.x,actor.y))return false;
        inventory_=next;
        play_original_drop_audio(placed.item_id);
        return true;
    }

    // Unity 3.0.2 item_activate 2284721427223126 / 7403500938562397:
    // Vulkan face shields upgrade equipped 291/292 to 293/294 (1426) or
    // 295/296 (1427), consume one shield, drop the upgraded helmet at the
    // survivor with the old condition, and remove the old helmet.
    bool use_source_face_shield(std::size_t slot,std::uint16_t item_id) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id || item->count<1 ||
           !player_.state().alive || item_use_runtime_.busy() ||
           reload_timeline_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto upgrade=source_face_shield_upgrade(item_id,
            step4b_headgear_var7(equipment_.equipped(EquipmentSlot::head)));
        if(!upgrade || !equipment_.equipped(EquipmentSlot::head))return false;
        const auto snapshot=equipment_.snapshot();
        const auto head_index=static_cast<std::size_t>(EquipmentSlot::head);
        const GroundItem next_ground{upgrade,1,snapshot.conditions[head_index],0};
        const auto& actor=player_.state();
        if(!ground_loot_.can_add(next_ground,actor.x,actor.y))return false;
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        auto next_equipment=equipment_;
        if(!next_equipment.discard_equipped(EquipmentSlot::head))return false;
        if(!ground_loot_.add(next_ground,actor.x,actor.y))return false;
        inventory_=next;
        equipment_=next_equipment;
        step4b_sync_headgear_state();
        source_combat_cooldown_ms_=std::max(source_combat_cooldown_ms_,
            kSourceFaceShieldCooldownSeconds*1000.0f);
        step4b_lock_seconds_=kSourceFaceShieldLockSeconds;
        return true;
    }

    bool use_source_map_notes(std::size_t slot) noexcept {
        using namespace minidayz::items;
        if(!player_.state().alive || item_use_runtime_.busy())return false;
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        apply_source_map_notes(source_map_reveal_,
            static_cast<int>(world_.generation_level()));
        step4b_.map_pin_x=player_.state().x;
        step4b_.map_pin_y=player_.state().y;
        step4b_.map_pin_set=true;
        inventory_=next;
        return true;
    }

    bool use_source_radio(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->item_id!=kSourceRadioItemId || item->count!=1 ||
           !player_.state().alive || item_use_runtime_.busy())return false;
        struct QueryContext {
            const minidayz::WorldSystem* world{};
            float x{},y{};
        };
        const QueryContext context{&world_,player_.state().x,player_.state().y};
        const RadioMarkerQuery query{&context,
            [](const void* raw,std::uint16_t object,float range) noexcept {
                const auto* ctx=static_cast<const QueryContext*>(raw);
                if(!ctx || !ctx->world)return false;
                for(std::size_t i=0;i<ctx->world->placement_count();++i){
                    const auto* placement=ctx->world->placement(i);
                    if(!placement || placement->object!=object ||
                       !ctx->world->source_placement_active(*placement))continue;
                    const float dx=placement->x-ctx->x;
                    const float dy=placement->y-ctx->y;
                    if(dx*dx+dy*dy<=range*range)return true;
                }
                return false;
            }};
        auto next=inventory_;
        const auto outcome=source_radio_use(
            item->condition,source_map_reveal_,query,&next);
        if(outcome.returned_value_numeric && outcome.returned_value>0){
            if(!next.remove(slot,1) ||
               !next.add_to_slot(slot,kSourceRadioItemId,1,0,
                   static_cast<std::uint8_t>(outcome.returned_value)))return false;
        }else if(outcome.returned_string_zero ||
                 (outcome.returned_value_numeric &&
                  outcome.returned_value==0)){
            if(!next.remove(slot,1))return false;
        }
        inventory_=next;
        return true;
    }

    // ---- Step 4B live source object helpers ----
    using Step4bFarm = minidayz::items::Step4bFarmSlot;
    using Step4bBerry = minidayz::items::Step4bBerrySlot;
    using Step4bFish = minidayz::items::Step4bFishSlot;
    using Step4bGenerator = minidayz::items::Step4bGeneratorSlot;
    using Step4bAirdrop = minidayz::items::Step4bAirdropSlot;
    using Step4bLight = minidayz::items::Step4bLightSlot;
    using Step4bCorpse = minidayz::items::Step4bCorpseSlot;
    using Step4bAnimal = minidayz::items::Step4bAnimalSlot;
    using Step4bGround = minidayz::items::Step4bGroundItemSlot;
    using Step4bDogGround = minidayz::items::Step4bDogGroundSlot;

    void step4b_feedback(const char* text) noexcept {
        source_furniture_feedback_ = text;
        source_furniture_feedback_seconds_ = 3.0f;
    }

    bool step4b_player_near_fire() const noexcept {
        const auto& p=player_.state();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* fire=world_.placement(i);
            if(fire && fire->object==284 && world_.source_placement_active(*fire) &&
               minidayz::world_source::source_player_overlaps_world_rect(
                   *fire,{p.x,p.y},0.5f,0.5f))return true;
        }
        return source_campfires_.near_lit(p.x,p.y);
    }

    bool step4b_player_in_house_zone346() const noexcept {
        const auto& p=player_.state();
        const minidayz::WorldPoint point{p.x,p.y};
        for(const auto index:source_house_wall_indices_){
            const auto* wall=world_.placement(index);
            if(wall && world_.source_placement_active(*wall) &&
               minidayz::world_source::source_player_overlaps_world_sprite(
                   *wall,point,wall->origin_x,wall->origin_y))
                return true;
        }
        return false;
    }

    Step4bFarm* step4b_nearest_farm(float x,float y,float radius) noexcept {
        Step4bFarm* best=nullptr;
        float best_d=radius*radius;
        for(auto& slot:step4b_.farms){
            if(!slot.active)continue;
            const float dx=slot.x-x,dy=slot.y-y;
            const float d=dx*dx+dy*dy;
            if(d<=best_d){best_d=d;best=&slot;}
        }
        return best;
    }

    Step4bBerry* step4b_nearest_berry(float x,float y,float radius) noexcept {
        Step4bBerry* best=nullptr;
        float best_d=radius*radius;
        for(auto& slot:step4b_.berries){
            if(!slot.active)continue;
            const float dx=slot.x-x,dy=slot.y-y;
            const float d=dx*dx+dy*dy;
            if(d<=best_d){best_d=d;best=&slot;}
        }
        return best;
    }

    Step4bFish* step4b_nearest_fish(float x,float y,float radius) noexcept {
        Step4bFish* best=nullptr;
        float best_d=radius*radius;
        for(auto& slot:step4b_.fish){
            if(!slot.active)continue;
            const float dx=slot.x-x,dy=slot.y-y;
            const float d=dx*dx+dy*dy;
            if(d<=best_d){best_d=d;best=&slot;}
        }
        return best;
    }

    Step4bGenerator* step4b_nearest_generator(float x,float y,float radius) noexcept {
        Step4bGenerator* best=nullptr;
        float best_d=radius*radius;
        for(auto& slot:step4b_.generators){
            if(!slot.active)continue;
            const float dx=slot.x-x,dy=slot.y-y;
            const float d=dx*dx+dy*dy;
            if(d<=best_d){best_d=d;best=&slot;}
        }
        return best;
    }

    bool step4b_tent_overlap(float x,float y,float& tx,float& ty,
                             std::uint64_t& uid) const noexcept {
        for(std::size_t i=0;i<tents_.tent_count();++i){
            const auto* tent=tents_.tent(i);
            if(!tent)continue;
            const float dx=tent->x-x,dy=tent->y-y;
            if(dx*dx+dy*dy<=80.0f*80.0f){
                tx=tent->x;ty=tent->y;uid=static_cast<std::uint64_t>(i+1);
                return true;
            }
        }
        return false;
    }

    void step4b_update_dianli() noexcept {
        using namespace minidayz::items;
        source_christmas_lights::DianliInput input{};
        for(auto& light:step4b_.lights){
            if(!light.active)continue;
            bool powered=false;
            for(const auto& gen:step4b_.generators){
                if(!gen.active || !source_generator_active(gen.state_var5))continue;
                const float dx=gen.x-light.x,dy=gen.y-light.y;
                if(dx*dx+dy*dy<=80.0f*80.0f){powered=true;break;}
            }
            source_christmas_lights::DianliTarget target{};
            target.uid=light.tent_uid;
            target.x=light.x;target.y=light.y;
            target.overlaps_powered_generator=powered;
            input.tent_lights1424.push_back(target);
        }
        const auto result=source_christmas_lights::source_dianli(input);
        for(const auto& frame:result.frames){
            if(frame.object!=source_christmas_lights::kInstalledLightsObject)continue;
            for(auto& light:step4b_.lights){
                if(!light.active || light.tent_uid!=frame.uid)continue;
                const bool was_on=light.frame==source_christmas_lights::kLightsOnFrame;
                light.frame=frame.frame;
                if(!was_on && frame.frame==source_christmas_lights::kLightsOnFrame)
                    stage2_audio_.play_original_world_sound(
                        minidayz::OriginalWorldSound::shengdan);
            }
        }
    }

    bool step4b_spawn_ground_item(const minidayz::items::GroundItem& item,
                                  float x,float y) noexcept {
        if(item.empty())return false;
        if(item.item_id==minidayz::items::kSourceWeaponCaseItemId)return false;
        return ground_loot_.add(item,x,y);
    }

    bool step4b_drop_case_from_slot(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->item_id!=kSourceWeaponCaseItemId)return false;
        auto* payload=find_step4b_case_payload(step4b_,slot,kSourceWeaponCaseItemId);
        const std::uint64_t packed=payload?payload->packed_condition:0;
        const auto& p=player_.state();
        auto* ground=minidayz::items::add_step4b_ground_item(
            step4b_,p.x,p.y+kSourceWeaponCaseDropYOffset,
            kSourceWeaponCaseGroundObject);
        if(!ground)return false;
        ground->packed_payload=packed;
        ground->item_id=kSourceWeaponCaseItemId;
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        inventory_=next;
        if(payload)payload->active=false;
        return true;
    }

    bool step4b_drop_special_item(std::size_t slot,std::uint16_t amount) noexcept {
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty())return false;
        if(item->item_id==minidayz::items::kSourceWeaponCaseItemId &&
           amount>=item->count)
            return step4b_drop_case_from_slot(slot);
        return false;
    }

    bool step4b_slot_has_case(std::size_t slot) const noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        return item && !item->empty() &&
            item->item_id==kSourceWeaponCaseItemId && item->condition==0;
    }

    std::uint64_t step4b_case_payload_for_slot(std::size_t slot) noexcept {
        using namespace minidayz::items;
        if(!step4b_slot_has_case(slot))return 0;
        for(auto& payload:step4b_.case_payloads){
            if(payload.active && payload.slot==slot &&
               payload.item_id==kSourceWeaponCaseItemId)
                return payload.packed_condition;
        }
        // Inventory move moved the case to a new slot. Adopt the single
        // active payload when it is unambiguous.
        Step4bCasePayloadSlot* only=nullptr;
        std::size_t count=0;
        for(auto& payload:step4b_.case_payloads){
            if(!payload.active ||
               payload.item_id!=kSourceWeaponCaseItemId)continue;
            only=&payload;++count;
        }
        if(count==1 && only){
            only->slot=slot;
            return only->packed_condition;
        }
        return 0;
    }

    void step4b_clear_stale_case_payloads() noexcept {
        using namespace minidayz::items;
        for(auto& payload:step4b_.case_payloads){
            if(!payload.active)continue;
            auto slot=static_cast<std::size_t>(payload.slot);
            if(step4b_slot_has_case(slot))continue;
            // Re-home a moved case to an unbound case slot before clearing.
            bool moved=false;
            for(std::size_t i=0;i<inventory_.capacity();++i){
                if(!step4b_slot_has_case(i))continue;
                bool used=false;
                for(const auto& other:step4b_.case_payloads)
                    if(other.active && other.slot==i){used=true;break;}
                if(!used){payload.slot=i;moved=true;break;}
            }
            if(!moved)payload.active=false;
        }
    }

    int step4b_headgear_var7(std::uint16_t item_id) const noexcept {
        using namespace minidayz::items;
        for(const auto& row:kSourceHeadgearMappings)
            if(row.source_item==item_id || row.legacy_item==item_id)
                return row.player_var7;
        int unity_var7=0;
        if(unity_302_headgear_var7_for_item(item_id,unity_var7))
            return unity_var7;
        return 0;
    }

    // PlayerBase var7 follows the equipped headgear mapping.
    int source_player_var7() const noexcept {
        return step4b_headgear_var7(
            equipment_.equipped(minidayz::items::EquipmentSlot::head));
    }

    void step4b_sync_headgear_state() noexcept {
        using namespace minidayz::items;
        const std::uint16_t head=equipment_.equipped(EquipmentSlot::head);
        const int var7=step4b_headgear_var7(head);
        if(head!=step4b_.headgear_item_id){
            step4b_.headgear_item_id=head;
            step4b_.headgear_battery=minidayz::items::SourceHeadgearBatteryState{};
            step4b_.headgear_battery.player_var7=var7;
        }
        step4b_.headgear_battery.player_var7=var7;
        const auto snapshot=equipment_.snapshot();
        const auto index=static_cast<std::size_t>(EquipmentSlot::head);
        step4b_.headgear_battery.condition_var6=snapshot.conditions[index];
        if(!source_headgear_accepts_9v_battery(var7))
            step4b_.headgear_battery.device_on_var7=false;
    }

    bool use_source_fertilizer(std::size_t slot) noexcept {
        using namespace minidayz::items;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        if(auto* farm=step4b_nearest_farm(p.x,p.y,110.0f)){
            if(!source_farm_fertilizer_eligible(farm->plot))return false;
            SourceFertilizerEffects fx{};
            if(!source_apply_fertilizer_farm(inventory_,slot,farm->plot,fx))
                return false;
            step4b_lock_seconds_=kSourceFertilizerWaitSeconds;
            step4b_feedback("FERTILIZED");
            return true;
        }
        if(auto* berry=step4b_nearest_berry(p.x,p.y,110.0f)){
            if(!source_berry_fertilizer_eligible(berry->bush))return false;
            SourceFertilizerEffects fx{};
            if(!source_apply_fertilizer_berry(inventory_,slot,berry->bush,fx))
                return false;
            step4b_lock_seconds_=kSourceFertilizerWaitSeconds;
            step4b_feedback("FERTILIZED");
            return true;
        }
        return false;
    }

    bool use_source_seed_pack(std::size_t slot,std::uint16_t item_id) noexcept {
        using namespace minidayz::items;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        const std::uint16_t crop_object=
            item_id==47?561:item_id==48?559:item_id==68?560:0;
        const std::uint8_t crop_type=
            crop_object==561?kSourceFarmCropTypeOne:
            crop_object==559?kSourceFarmCropTypeTwo:
            crop_object==560?kSourceFarmCropTypeThree:0;
        if(!crop_type)return false;
        // Source root requires the crop to overlap tilemap 1066 or an
        // original items_on_ground frame at the plant point.
        const bool ground_ok=
            world_.source_ground_frame_at(p.x,p.y+10.0f)>=0;
        const bool tile_ok=terrain_collision_.tilemap_overlaps(
            1066,p.x,p.y+10.0f,15.0f);
        if(!world_ready_ || (!ground_ok && !tile_ok))return false;
        if(!add_step4b_farm(step4b_,p.x,p.y+10.0f,crop_type)){
            step4b_feedback("NO ROOM FOR CROPS");
            return false;
        }
        auto next=inventory_;
        // Seed packs use source condition 189:272 = condition-20, so one
        // pack allows five plantings before removal.
        const auto* item=next.slot(slot);
        if(!item || item->item_id!=item_id)return false;
        const int next_cond=static_cast<int>(item->condition)-20;
        if(next_cond<=0){
            if(!next.remove(slot,1))return false;
        }else{
            if(!next.remove(slot,1) ||
               !next.add_to_slot(slot,item_id,1,0,
                    static_cast<std::uint8_t>(next_cond)))return false;
        }
        inventory_=next;
        step4b_feedback("PLANTED");
        return true;
    }

    bool use_source_rod(std::size_t slot,std::uint16_t item_id) noexcept {
        using namespace minidayz::items;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->count!=1)return false;
        const auto& p=player_.state();
        auto* fish=step4b_nearest_fish(p.x,p.y,65.0f);
        SourceFishingTarget target{};
        if(fish){
            target.player_overlaps_fish=true;
            target.fish_var0=fish->kind==1u;
            target.fish_var1=fish->kind==2u;
        }
        SourceFishingTimeline timeline;
        timeline.restore(step4b_.fishing_timeline);
        const auto start=timeline.begin(item_id,item->condition,false,target);
        if(start.log.kind!=SourceFishingLogKind::none){
            if(start.log.kind==SourceFishingLogKind::busy)
                step4b_feedback("CANNOT FISH NOW");
            else if(start.log.kind==SourceFishingLogKind::too_worn)
                step4b_feedback("ROD IS TOO WORN");
            else if(start.log.kind==SourceFishingLogKind::no_fish)
                step4b_feedback("NO FISH HERE");
            return false;
        }
        if(start.caller_removes_item){
            if(!inventory_.remove(slot,1))return false;
            if(fish)fish->active=false;
            step4b_.fishing_timeline=timeline.snapshot();
            return true;
        }
        if(start.pending_catch){
            auto next=inventory_;
            if(!next.remove(slot,1))return false;
            if(!next.add_to_slot(slot,item_id,1,0,start.next_condition))
                return false;
            inventory_=next;
            if(fish)fish->active=false;
            step4b_.fishing_timeline=timeline.snapshot();
            step4b_feedback("FISHING...");
            return true;
        }
        return false;
    }

    bool use_source_battery(std::size_t slot,bool secondary) noexcept {
        using namespace minidayz::items;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kSourceBatteryItemId)return false;
        const auto& p=player_.state();
        auto* gen=step4b_nearest_generator(p.x,p.y,kSourceGeneratorUseDistance);
        SourceGeneratorRechargeContext context{};
        if(gen){
            context.player_overlaps_generator=true;
            context.player_generator_distance=std::hypot(gen->x-p.x,gen->y-p.y);
            context.generator_state_var5=gen->state_var5;
        }
        if(secondary || !source_headgear_accepts_9v_battery(step4b_headgear_var7(
               equipment_.equipped(EquipmentSlot::head)))){
            if(gen && source_generator_recharge_context_valid(context)){
                if(secondary && equipment_.equipped(EquipmentSlot::weapon) &&
                   item->condition>=kSourceBatteryDefaultCondition){
                    const auto weapon_outcome=
                        source_generator_recharge_weapon(context,true);
                    if(weapon_outcome.accepted){
                        step4b_lock_seconds_=kSourceGeneratorRechargeSeconds;
                        step4b_.battery_recharge_active=true;
                        step4b_.battery_recharge_remaining=
                            kSourceGeneratorRechargeSeconds;
                        step4b_.battery_recharge_weapon=true;
                        step4b_feedback("RECHARGING WEAPON...");
                        return true;
                    }
                }
                if(item->condition>=kSourceBatteryDefaultCondition){
                    step4b_feedback("BATTERY IS FULL");
                    return true;
                }
                if(!inventory_.remove(slot,1))return false;
                step4b_lock_seconds_=kSourceGeneratorRechargeSeconds;
                step4b_.battery_recharge_active=true;
                step4b_.battery_recharge_remaining=kSourceGeneratorRechargeSeconds;
                step4b_.battery_recharge_weapon=false;
                step4b_feedback("RECHARGING...");
                return true;
            }
            step4b_feedback("NO ACTIVE GENERATOR");
            return false;
        }
        step4b_sync_headgear_state();
        SourceBatteryAttachOutcome outcome=source_attach_9v_battery(
            step4b_.headgear_battery,item->condition);
        if(outcome.accepted){
            if(!inventory_.remove(slot,1)){
                step4b_.headgear_battery.battery_present_var20=false;
                step4b_.headgear_battery.battery_charge_var3=0;
                return false;
            }
            step4b_feedback("BATTERY INSTALLED");
            return true;
        }
        if(outcome.already_charged)step4b_feedback("BATTERY ALREADY INSTALLED");
        else if(outcome.mismatch_log_39)step4b_feedback("HEADGEAR DOES NOT TAKE A 9V BATTERY");
        return false;
    }

    bool step4b_eject_headgear_battery() noexcept {
        using namespace minidayz::items;
        step4b_sync_headgear_state();
        if(!step4b_.headgear_battery.battery_present_var20)return false;
        const bool space=inventory_.add(kSourceBatteryItemId,1,0,
            step4b_.headgear_battery.battery_charge_var3);
        auto next=step4b_.headgear_battery;
        const auto outcome=source_eject_9v_battery(next,space);
        if(!outcome.attempted)return false;
        step4b_.headgear_battery=next;
        return true;
    }

    bool step4b_toggle_headgear_device() noexcept {
        using namespace minidayz::items;
        step4b_sync_headgear_state();
        auto next=step4b_.headgear_battery;
        const auto outcome=source_toggle_equipped_device(next);
        if(outcome==SourceDeviceToggleOutcome::refused)return false;
        step4b_.headgear_battery=next;
        step4b_feedback(outcome==SourceDeviceToggleOutcome::turned_on?
            "DEVICE ON":"DEVICE OFF");
        return true;
    }

    bool use_source_generator_item(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kSourceGeneratorItemId)return false;
        if(step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        if(!add_step4b_generator(step4b_,p.x,p.y)){
            step4b_feedback("NO ROOM FOR GENERATOR");
            return false;
        }
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        inventory_=next;
        play_original_drop_audio(kSourceGeneratorItemId);
        return true;
    }

    bool use_source_flashlight_item(std::size_t slot,std::uint16_t item_id,bool quick) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id)return false;
        if(quick && !equipment_.quick_pistol())return false;
        if(item_id==kSourceUnderbarrelFlashlightItemId){
            if(equipment_.equipped(EquipmentSlot::weapon)==0)return false;
            step4b_.weapon_device.selector_var20=kSourceUnderbarrelLightMin;
        }else if(item_id==kSourcePistolFlashlightItemId){
            if(!equipment_.quick_pistol())return false;
            step4b_.weapon_device.selector_var20=kSourcePistolLightSelector;
        }else return false;
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        inventory_=next;
        return true;
    }

    bool use_source_flare_gun(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=source_airdrop::kFlareGunItemId)return false;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        Step4bAirdrop* dest=nullptr;
        for(auto& drop:step4b_.airdrops)if(!drop.active){dest=&drop;break;}
        if(!dest){step4b_feedback("SKY IS BUSY");return false;}
        source_airdrop::SourceAirdropCall call;
        source_airdrop::RequestContext context{};
        context.player_near_fire=step4b_player_near_fire();
        context.in_raid=false;
        context.player_overlaps_house_zone346=step4b_player_in_house_zone346();
        const auto result=call.request(context);
        if(!result.accepted){
            if(result.reject==source_airdrop::RequestReject::near_fire)
                step4b_feedback("TOO CLOSE TO FIRE");
            else if(result.reject==source_airdrop::RequestReject::inside_house_zone346)
                step4b_feedback("CANNOT USE INSIDE");
            else if(result.reject==source_airdrop::RequestReject::busy)
                step4b_feedback("SKY IS BUSY");
            return false;
        }
        const auto& p=player_.state();
        call.set_marker_position(p.x,p.y);
        dest->active=true;
        dest->call=call.snapshot();
        dest->crate_spawned=false;
        dest->falling_active=false;
        if(result.consumes_flare_gun){
            if(!inventory_.remove(slot,1)){
                dest->active=false;
                return false;
            }
            dest->call=call.snapshot();
        }
        if(result.plays_flaregun_shot)
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::flaregunShot);
        step4b_feedback("FLARE FIRED");
        return true;
    }

    bool use_source_christmas_lights(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=
           source_christmas_lights::kChristmasLightsItemId)return false;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        float tx=p.x,ty=p.y;std::uint64_t uid=0;
        const bool overlap=step4b_tent_overlap(p.x,p.y,tx,ty,uid);
        source_christmas_lights::SourceChristmasLightsState state;
        state.restore(step4b_.lights_state);
        const auto result=state.request(step4b_player_near_fire(),overlap,uid,tx,ty);
        if(!result.accepted){
            if(result.reject==source_christmas_lights::InstallReject::near_fire)
                step4b_feedback("TOO CLOSE TO FIRE");
            else if(result.reject==source_christmas_lights::InstallReject::no_overlapping_tent397)
                step4b_feedback("NEED A TENT");
            else if(result.reject==source_christmas_lights::InstallReject::busy)
                step4b_feedback("NOT NOW");
            return false;
        }
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        inventory_=next;
        step4b_.lights_state=state.snapshot();
        step4b_lock_seconds_=result.wait_seconds;
        step4b_feedback("HANGING LIGHTS...");
        return true;
    }

    bool use_source_compass(std::size_t slot) noexcept {
        using namespace minidayz::source_compass;
        if(slot>=minidayz::items::kMaximumInventorySlotCount)return false;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kItemId || item->count==0)
            return false;
        if(source_compass_active_){
            step4b_feedback(kAlreadyUseMessage);
            return true;
        }
        const int next_value=source_compass_activation_value(item->condition);
        if(next_value>0){
            if(!inventory_.remove(slot,1))return false;
            if(!inventory_.add_to_slot(slot,kItemId,1,0,
                    static_cast<std::uint8_t>(next_value)))return false;
        }else if(!inventory_.remove(slot,1)){
            return false;
        }
        source_compass_active_=true;
        source_compass_remove_open_=false;
        source_compass_tick_remaining_=0.0f;
        source_compass_direction_=0;
        source_compass_degrees_=0;
        source_compass_text_[0]='\0';
        step4b_feedback(kUseMessage);
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::compassPickRifle);
        return true;
    }

    bool remove_source_compass() noexcept {
        using namespace minidayz::source_compass;
        if(!source_compass_active_)return false;
        const auto& p=player_.state();
        (void)ground_loot_.add(minidayz::items::GroundItem{kItemId,1,100},p.x,p.y);
        source_compass_active_=false;
        source_compass_remove_open_=false;
        source_compass_tick_remaining_=0.0f;
        source_compass_direction_=0;
        source_compass_degrees_=0;
        source_compass_text_[0]='\0';
        step4b_feedback(kTakenOffMessage);
        return true;
    }

    void update_source_compass(float dt) noexcept {
        using namespace minidayz::source_compass;
        if(!source_compass_active_){
            source_compass_tick_remaining_=0.0f;
            source_compass_text_[0]='\0';
            return;
        }
        source_compass_tick_remaining_-=dt;
        if(source_compass_tick_remaining_>0.0f)return;
        const auto& p=player_.state();
        constexpr double kPi=3.14159265358979323846;
        double angle=0.0;
        switch(p.facing){
        case minidayz::PlayerFacing::down:angle=kPi*0.5;break;
        case minidayz::PlayerFacing::up:angle=-kPi*0.5;break;
        case minidayz::PlayerFacing::left:angle=kPi;break;
        case minidayz::PlayerFacing::right:angle=0.0;break;
        }
        const double heading=source_compass_heading_degrees(angle);
        source_compass_direction_=source_compass_direction(heading);
        source_compass_degrees_=source_compass_rounded_degrees(heading);
        source_compass_text(heading,source_compass_text_,sizeof(source_compass_text_));
        source_compass_tick_remaining_=kTickSeconds;
    }

    bool use_source_rope_item(std::size_t slot) noexcept {
        using namespace minidayz::items;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        SourceRopeUseResult result{};
        auto next=inventory_;
        auto next_sling=step4b_.sling;
        if(!source_use_rope(next,slot,next_sling,result))return false;
        const auto& p=player_.state();
        if(result.unequipped_existing && result.drop.spawn_drop_called &&
           result.drop.item_id!=0 &&
           !ground_loot_.can_add(GroundItem{result.drop.item_id,1},p.x,p.y)){
            step4b_feedback("NO ROOM ON GROUND");
            return false;
        }
        inventory_=next;
        step4b_.sling=next_sling;
        if(result.drop.spawn_drop_called && result.drop.item_id!=0)
            (void)ground_loot_.add(GroundItem{result.drop.item_id,1},p.x,p.y);
        step4b_feedback(result.equipped?"ROPE READY":"ROPE UNEQUIPPED");
        return true;
    }

    bool step4b_store_melee_in_sling() noexcept {
        using namespace minidayz::items;
        if(!step4b_.sling.rope_equipped)return false;
        const std::uint16_t id=equipment_.equipped(EquipmentSlot::hands);
        if(!id){
            // Rope qiehuangjz path: restore a slung melee back to hands.
            if(step4b_.sling.slung_item_id==0)return false;
            auto next=inventory_;
            const auto slot=step4b_.sling.slung_item_id;
            const auto cond=step4b_.sling.slung_condition;
            if(!next.add(slot,1,0,cond))return false;
            std::size_t added=next.capacity();
            for(std::size_t i=0;i<next.capacity();++i){
                const auto* it=next.slot(i);
                if(it && !it->empty() && it->item_id==slot && it->condition==cond){
                    added=i;break;
                }
            }
            if(added==next.capacity() ||
               !equipment_.equip_from_inventory(next,added,EquipmentSlot::hands))
                return false;
            inventory_=next;
            step4b_.sling.slung_item_id=0;
            step4b_.sling.slung_condition=0;
            active_held_slot_=EquipmentSlot::hands;
            stage2_audio_.play_item_pickup();
            return true;
        }
        SourceHeldMelee held{};
        held.object_exists=true;
        held.item_id=id;
        const auto snapshot=equipment_.snapshot();
        held.condition=snapshot.conditions[static_cast<std::size_t>(EquipmentSlot::hands)];
        const char* held_name=source_item_name(id);
        held.source_weapon_name=held_name?held_name:"";
        SourceMeleeUnequipResult result{};
        auto next_sling=step4b_.sling;
        auto temp=inventory_;
        const auto& p=player_.state();
        result=source_unequip_melee(next_sling,held,false);
        if(result.refused_restricted_category || result.refused_in_vehicle){
            step4b_feedback("CANNOT SLING THAT");
            return false;
        }
        if(result.old_slung_dropped && result.drop.item_id!=0 &&
           ground_loot_.can_add(GroundItem{result.drop.item_id,1},p.x,p.y))
            (void)ground_loot_.add(GroundItem{result.drop.item_id,1},p.x,p.y);
        if(result.active_stored){
            (void)temp;
            if(!equipment_.discard_equipped(EquipmentSlot::hands))return false;
            step4b_.sling=next_sling;
            active_held_slot_=EquipmentSlot::hands;
            stage2_audio_.play_equipment_drop();
            step4b_feedback("MELEE SLUNG");
            return true;
        }
        return false;
    }

    bool use_source_knife(std::size_t slot,std::uint16_t item_id) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id)return false;
        if(step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        Step4bCorpse* best=nullptr;
        float best_d=75.0f*75.0f;
        for(auto& corpse:step4b_.corpses){
            if(!corpse.active)continue;
            const float dx=corpse.x-p.x,dy=corpse.y-p.y;
            const float d=dx*dx+dy*dy;
            if(d<=best_d){best_d=d;best=&corpse;}
        }
        if(!best){
            step4b_feedback("NO CORPSE TO SKIN");
            return true;
        }
        const auto* rule=best->rule_index<
            sizeof(kSourceKnifeCorpseRules)/sizeof(kSourceKnifeCorpseRules[0])
            ? &kSourceKnifeCorpseRules[best->rule_index]:nullptr;
        if(!rule)return false;
        SourceKnifeSkinInput input{};
        input.in_vehicle=false;
        input.has_corpse=true;
        input.corpse_object=best->corpse_object;
        input.corpse_animation=rule->required_animation?rule->required_animation:"";
        input.seed_run_is_zero=true;
        input.perk_hunter=static_cast<std::uint8_t>(perks_.level(SourcePerk::hunter));
        input.bonus_random_draw=world_.source_random()();
        struct DropContext { InventorySystem* inventory; } ctx{&inventory_};
        const auto result=source_skin_corpse(input,
            [](void* raw,const SourceKnifeDrop& drop) noexcept {
                auto* ctx=static_cast<DropContext*>(raw);
                if(!ctx || !ctx->inventory)return false;
                const std::uint8_t condition=drop.has_third_argument
                    ? static_cast<std::uint8_t>(drop.third_argument)
                    : static_cast<std::uint8_t>(kUseSourceItemCondition);
                return ctx->inventory->add(drop.item_id,1,0,condition);
            },&ctx);
        if(result.outcome!=SourceKnifeSkinOutcome::skinned)return true;
        best->active=false;
        if(result.leftover_object){
            if(auto* ground=add_step4b_ground_item(
                   step4b_,p.x,p.y,result.leftover_object)){
                (void)ground;
            }else{
                (void)ground_loot_.add(GroundItem{result.leftover_object,1},p.x,p.y);
            }
        }
        step4b_lock_seconds_=result.wait_seconds;
        step4b_feedback("SKINNED");
        return true;
    }

    bool use_source_dog_item(std::size_t slot,std::uint16_t item_id) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id)return false;
        if(step4b_lock_seconds_>0.0f)return false;
        if(item_id==kSourceSpikedCollarItemId || item_id==kSourceSaddlebagItemId){
            SourceDogEquipOutcome outcome=source_install_dog_item(
                inventory_,slot,step4b_.dog);
            if(outcome.result==SourceDogEquipResult::installed){
                step4b_feedback(item_id==kSourceSpikedCollarItemId?
                    "COLLAR INSTALLED":"SADDLEBAG INSTALLED");
                return true;
            }
            if(outcome.log_code==kSourceDogAlreadyInstalledLogCode)
                step4b_feedback("ALREADY INSTALLED");
            else if(outcome.log_code==kSourceDogMissingDogLogCode)
                step4b_feedback("NEED A DOG");
            return false;
        }
        if(item_id==kSourceKennelItemId){
            if(step4b_.dog.perk_dog){
                step4b_feedback("DOG ALREADY OUT");
                return false;
            }
            auto next=inventory_;
            if(!next.remove(slot,1))return false;
            inventory_=next;
            step4b_.dog.perk_dog=true;
            step4b_.dog.dog_item=false;
            step4b_.dog.dog_item1=0;
            step4b_.dog.dog_item10=0;
            const auto& p=player_.state();
            step4b_.dog_x=p.x+20.0f;
            step4b_.dog_y=p.y;
            step4b_feedback("DOG FOLLOWS YOU");
            return true;
        }
        return false;
    }

    bool use_source_sack(std::size_t slot,std::uint16_t item_id,bool secondary) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id)return false;
        if(step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        if(item_id==kSourceEmptyBurlapSackItemId){
            Step4bAnimal* best=nullptr;
            const std::uint8_t wanted=secondary?1u:0u;
            float best_d=100.0f*100.0f;
            for(auto& animal:step4b_.animals){
                if(!animal.active || animal.captured)continue;
                if(animal.species!=wanted)continue;
                const float dx=animal.x-p.x,dy=animal.y-p.y;
                const float d=dx*dx+dy*dy;
                if(d<=best_d){best_d=d;best=&animal;}
            }
            if(!best){step4b_feedback("NO ANIMAL NEARBY");return false;}
            SourceSackTarget target{};
            target.species=secondary?SourceSackSpecies::pig:SourceSackSpecies::chicken;
            target.x=best->x;target.y=best->y;
            target.visual_linked=best->visual_linked;
            target.spawn_marker_uid=best->spawn_marker_uid;
            const auto outcome=source_capture_animal_with_sack(inventory_,slot,
                secondary?SourceSackUseChannel::secondary:SourceSackUseChannel::primary,
                p.x,p.y,&target,1);
            if(outcome.outcome==SourceSackCaptureOutcome::captured){
                best->active=false;
                step4b_lock_seconds_=outcome.lock_seconds;
                step4b_feedback("ANIMAL CAPTURED");
                return true;
            }
            step4b_feedback("NO ANIMAL NEARBY");
            return false;
        }
        if(item_id==kSourceChickenSackItemId || item_id==kSourcePigSackItemId){
            const auto outcome=source_release_captured_sack(inventory_,slot);
            if(outcome.outcome!=SourceSackReleaseOutcome::released)return false;
            const std::uint8_t species=outcome.animal.species==SourceSackSpecies::pig?1u:0u;
            if(!add_step4b_animal(step4b_,p.x+20.0f,p.y,species,0)){
                step4b_feedback("NO ROOM FOR ANIMAL");
                return false;
            }
            step4b_feedback(species?"PIG RELEASED":"CHICKEN RELEASED");
            return true;
        }
        return false;
    }

    static std::uint16_t step4b_reload_ammo_for_weapon(
        std::uint16_t weapon) noexcept {
        using namespace minidayz::items;
        for(const auto& rule:kSourceReloadRules)
            if(rule.weapon==weapon)return rule.ammo;
        return 0;
    }

    minidayz::items::SourceFirearmState step4b_primary_firearm() noexcept {
        using namespace minidayz::items;
        SourceFirearmState state{};
        state.item_id=equipment_.equipped(EquipmentSlot::weapon);
        const auto snapshot=equipment_.snapshot();
        const auto index=static_cast<std::size_t>(EquipmentSlot::weapon);
        state.condition=snapshot.conditions[index];
        const auto w=equipment_.weapon_state(false);
        state.loaded_ammo=w.loaded.count;
        state.attachment_var17=w.scope;
        state.attachment_var18=w.silencer;
        state.attachment_var19=w.belt;
        state.attachment_var20=w.grip;
        state.attachment_var21=w.launcher_loaded;
        return state;
    }

    bool use_source_weapon_case(std::size_t slot,bool secondary) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kSourceWeaponCaseItemId)
            return false;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        if(!secondary){
            const auto firearm=step4b_primary_firearm();
            const int primary_type=firearm.item_id?1:0;
            const auto result=source_weapon_case_store(primary_type,1,
                firearm.item_id!=0,1,firearm);
            if(result.status!=SourceWeaponCaseStoreStatus::stored){
                step4b_feedback("NO PRIMARY FIREARM");
                return false;
            }
            auto next=inventory_;
            if(!next.remove(slot,1) ||
               !next.add_to_slot(slot,kSourceWeaponCaseItemId,1,0,0))
                return false;
            (void)next;
            if(!equipment_.discard_weapon(false))
                return false;
            auto* payload=find_step4b_case_payload(step4b_,slot,
                kSourceWeaponCaseItemId);
            if(!payload)return false;
            payload->packed_condition=result.packed_condition;
            inventory_=next;
            active_held_slot_=EquipmentSlot::hands;
            step4b_lock_seconds_=result.lock_seconds;
            step4b_feedback("WEAPON STORED");
            return true;
        }
        const std::uint64_t packed=step4b_case_payload_for_slot(slot);
        if(packed==0){
            step4b_feedback("CASE IS EMPTY");
            return false;
        }
        const auto result=source_weapon_case_retrieve(packed);
        auto next=inventory_;
        if(!next.remove(slot,1) ||
           !next.add_to_slot(slot,kSourceWeaponCaseItemId,1,0,0))
            return false;
        for(auto& payload:step4b_.case_payloads)
            if(payload.active && payload.slot==slot)payload.active=false;
        inventory_=next;
        const auto& p=player_.state();
        step4b_.pending_retrieve={};
        step4b_.pending_retrieve.active=true;
        step4b_.pending_retrieve.remaining=result.wait_seconds;
        step4b_.pending_retrieve.x=p.x;
        step4b_.pending_retrieve.y=p.y;
        step4b_.pending_retrieve.firearm=result.restored_firearm;
        step4b_.pending_retrieve.is_holster=false;
        step4b_feedback("WEAPON RETRIEVED");
        return true;
    }

    bool use_source_pistol_holster(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kSourcePistolHolsterItemId)
            return false;
        if(item_use_runtime_.busy() || step4b_lock_seconds_>0.0f)return false;
        auto next=inventory_;
        auto next_holster=step4b_.holster;
        const auto result=source_holster_activate(&next,next_holster);
        if(!next.remove(slot,1))return false;
        inventory_=next;
        step4b_.holster=next_holster;
        if(result.unequip.stored_pistol_dropped){
            const auto& p=player_.state();
            auto* ground=add_step4b_ground_item(step4b_,p.x,p.y,
                kSourcePistolHolsterGroundObject);
            if(ground){
                ground->is_firearm=true;
                ground->item_id=static_cast<std::uint16_t>(
                    result.unequip.dropped_pistol.item_id);
                ground->condition=static_cast<std::uint8_t>(
                    result.unequip.dropped_pistol.condition);
                ground->loaded_ammo=result.unequip.dropped_pistol.loaded_ammo;
                ground->scope=static_cast<std::uint8_t>(
                    result.unequip.dropped_pistol.attachment_var17);
                ground->silencer=static_cast<std::uint8_t>(
                    result.unequip.dropped_pistol.attachment_var18);
                ground->belt=static_cast<std::uint8_t>(
                    result.unequip.dropped_pistol.attachment_var19);
                ground->grip=static_cast<std::uint8_t>(
                    result.unequip.dropped_pistol.attachment_var20);
                ground->launcher_loaded=static_cast<std::uint8_t>(
                    result.unequip.dropped_pistol.attachment_var21);
            }
        }
        step4b_feedback("HOLSTER EQUIPPED");
        return true;
    }

    bool step4b_holster_toggle_quick() noexcept {
        using namespace minidayz::items;
        if(!step4b_.holster.equipped || step4b_lock_seconds_>0.0f)return false;
        if(equipment_.quick_pistol()){
            const auto id=equipment_.quick_pistol();
            const auto q=equipment_.quick_pistol_snapshot();
            const auto w=equipment_.weapon_state(true);
            SourceFirearmState held{};
            held.item_id=id;
            held.condition=q.condition;
            held.loaded_ammo=w.loaded.count;
            held.attachment_var17=w.scope;
            held.attachment_var18=w.silencer;
            held.attachment_var19=w.belt;
            held.attachment_var20=w.grip;
            held.attachment_var21=w.launcher_loaded;
            auto next_holster=step4b_.holster;
            const auto stored=source_holster_store_quick_pistol(
                next_holster,held);
            (void)stored;
            if(!equipment_.discard_weapon(true))return false;
            step4b_.holster=next_holster;
            active_quick_pistol_=false;
            active_held_slot_=EquipmentSlot::hands;
            step4b_feedback("PISTOL HOLSTERED");
            return true;
        }
        const auto& stored=step4b_.holster.stored;
        if(!stored.present())return false;
        const auto restored=source_holster_restore_dropped_pistol(stored);
        const auto weapon_id=static_cast<std::uint16_t>(restored.item_id);
        WeaponItemState weapon{};
        std::uint16_t ammo_type=0;
        for(const auto& rule:kSourceReloadRules){
            if(rule.weapon==weapon_id &&
               (restored.loaded_ammo==0 || restored.loaded_ammo<=rule.capacity)){
                ammo_type=rule.ammo;break;
            }
        }
        if(restored.loaded_ammo && ammo_type)
            weapon.loaded={ammo_type,static_cast<std::uint16_t>(restored.loaded_ammo)};
        weapon.scope=static_cast<std::uint8_t>(restored.attachment_var17);
        weapon.silencer=static_cast<std::uint8_t>(restored.attachment_var18);
        weapon.belt=static_cast<std::uint8_t>(restored.attachment_var19);
        weapon.grip=static_cast<std::uint8_t>(restored.attachment_var20);
        weapon.launcher_loaded=static_cast<std::uint8_t>(restored.attachment_var21);
        // The source restores the stored six fields on the quick pistol.
        auto next=inventory_;
        if(!next.add(weapon_id,1,0,
               static_cast<std::uint8_t>(restored.condition),0,weapon))
            return false;
        std::size_t added=next.capacity();
        for(std::size_t i=0;i<next.capacity();++i){
            const auto* it=next.slot(i);
            if(it && !it->empty() && it->item_id==restored.item_id &&
               it->condition==restored.condition){
                added=i;break;
            }
        }
        if(added==next.capacity() ||
           !equipment_.equip_quick_pistol_from_inventory(next,added))
            return false;
        auto drawn=source_holster_draw_stored_pistol(step4b_.holster,1,
            source_item_name(static_cast<std::uint16_t>(restored.item_id)));
        (void)drawn;
        inventory_=next;
        active_quick_pistol_=true;
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::pickPistol);
        step4b_feedback("PISTOL DRAWN");
        return true;
    }

    bool step4b_harvest_interact() noexcept {
        using namespace minidayz::items;
        if(step4b_lock_seconds_>0.0f)return false;
        const auto& p=player_.state();
        if(auto* farm=step4b_nearest_farm(p.x,p.y,110.0f);
           farm && source_farm_harvest_ready(farm->plot)){
            const auto result=source_farm_harvest(farm->plot);
            if(!result.harvested)return false;
            for(std::uint8_t i=0;i<result.yield_calls;++i)
                (void)inventory_.add(result.yield_item,result.yield_count);
            farm->fade_seconds=3.0f;
            step4b_lock_seconds_=result.wait_seconds;
            stage2_audio_.play_item_pickup();
            step4b_feedback("HARVESTED");
            return true;
        }
        if(auto* berry=step4b_nearest_berry(p.x,p.y,110.0f)){
            if(berry->bush.frame!=kSourceBerryFrameRipe)return false;
            const auto result=source_berry_harvest(berry->bush);
            if(!result.harvested)return false;
            (void)inventory_.add(result.yield_item,result.yield_count);
            berry->fade_seconds=0.0f;
            step4b_lock_seconds_=result.wait_seconds;
            stage2_audio_.play_item_pickup();
            step4b_feedback("HARVESTED");
            return true;
        }
        return false;
    }

    bool step4b_open_airdrop_crate() noexcept {
        using namespace minidayz::items;
        const auto& p=player_.state();
        for(auto& drop:step4b_.airdrops){
            if(!drop.active || !drop.crate_spawned)continue;
            const float dx=drop.crate_x-p.x,dy=drop.crate_y-p.y;
            if(dx*dx+dy*dy>80.0f*80.0f)continue;
            source_airdrop::SourceAirdropCall call;
            call.restore(drop.call);
            const auto open=call.open_crate(world_.source_random()());
            if(!open.opened)return false;
            drop.call=call.snapshot();
            for(std::size_t i=0;i<open.count;++i){
                const auto& row=open.first[i];
                const GroundItem item=source_airdrop_tier_item(
                    row,world_.source_random(),
                    perks_.level(SourcePerk::farmer));
                (void)ground_loot_.add(item,drop.crate_x+row.dx,
                    drop.crate_y+row.dy);
            }
            drop.active=false;
            stage2_audio_.play_item_pickup();
            step4b_feedback("AIRDROP OPENED");
            return true;
        }
        return false;
    }

    bool step4b_pickup_runtime_ground() noexcept {
        using namespace minidayz::items;
        const auto& p=player_.state();
        for(auto& ground:step4b_.ground_items){
            if(!ground.active)continue;
            const float dx=ground.x-p.x,dy=ground.y-p.y;
            if(dx*dx+dy*dy>70.0f*70.0f)continue;
            if(ground.object==kSourceWeaponCaseGroundObject){
                auto next=inventory_;
                std::size_t target=next.capacity();
                for(std::size_t i=0;i<next.capacity();++i){
                    const auto* it=next.slot(i);
                    if(it && (it->empty() ||
                       (it->item_id==kSourceWeaponCaseItemId && it->count<1))){
                        target=i;break;
                    }
                }
                if(target==next.capacity()){
                    step4b_feedback("BAG IS FULL");return true;
                }
                if(!next.add_to_slot(target,kSourceWeaponCaseItemId,1,0,0))
                    return true;
                auto* payload=find_step4b_case_payload(step4b_,target,
                    kSourceWeaponCaseItemId);
                if(!payload)return true;
                payload->packed_condition=ground.packed_payload;
                inventory_=next;
                ground.active=false;
                stage2_audio_.play_item_pickup();
                return true;
            }
            if(ground.is_firearm){
                WeaponItemState weapon{};
                weapon.loaded.ammo=step4b_reload_ammo_for_weapon(
                    ground.item_id);
                weapon.loaded.count=static_cast<std::uint16_t>(ground.loaded_ammo);
                weapon.scope=ground.scope;weapon.silencer=ground.silencer;
                weapon.belt=ground.belt;weapon.grip=ground.grip;
                weapon.launcher_loaded=ground.launcher_loaded;
                if(inventory_.add(ground.item_id,1,0,ground.condition,
                   ground.fractional_loss,weapon)){
                    ground.active=false;
                    stage2_audio_.play_item_pickup();
                    return true;
                }
                return true;
            }
            if(ground.object==kSourcePistolHolsterGroundObject){
                if(inventory_.add(kSourcePistolHolsterItemId,1,0,0))
                    ground.active=false;
                return true;
            }
            if(ground.item_id && ground.object==0){
                GroundItem item{ground.item_id,1,ground.condition,
                    ground.fractional_loss};
                if(inventory_.add(item.item_id,1,0,item.condition,
                   item.fractional_loss)){
                    ground.active=false;
                    stage2_audio_.play_item_pickup();
                    return true;
                }
                return true;
            }
        }
        return false;
    }

    void step4b_update(float dt) noexcept {
        using namespace minidayz::items;
        if(!(dt>0.0f))return;
        step4b_lock_seconds_=std::max(0.0f,step4b_lock_seconds_-dt);
        step4b_clear_stale_case_payloads();
        // Farm grow and 2-second field growth timers.
        for(auto& farm:step4b_.farms){
            if(!farm.active)continue;
            if(farm.plot.grow_timer_running){
                farm.grow_timer_remaining-=dt;
                while(farm.grow_timer_remaining<=0.0f &&
                      farm.plot.grow_timer_running && !farm.plot.mature){
                    farm.grow_timer_remaining+=20.0f;
                    const auto roll=static_cast<std::uint8_t>(
                        1u+source_fishing_choose_index(
                            world_.source_random()(),4u));
                    const auto result=source_farm_growth_tick(farm.plot,roll);
                    if(result.withered){farm.fade_seconds=3.0f;break;}
                    if(result.matured)break;
                    if(result.ran==false)break;
                }
            }
            if(farm.plot.grow_timer_running){
                farm.field_tick_remaining-=dt;
                while(farm.field_tick_remaining<=0.0f){
                    farm.field_tick_remaining+=2.0f;
                    bool field_overlap=false;
                    for(const auto& ground:step4b_.ground_items){
                        if(!ground.active || ground.object!=1176)continue;
                        const float dx=ground.x-farm.x,dy=ground.y-farm.y;
                        if(dx*dx+dy*dy<=80.0f*80.0f){field_overlap=true;break;}
                    }
                    (void)source_farm_field_tick(farm.plot,field_overlap);
                    if(farm.plot.growth>=kSourceFarmMatureProgress &&
                       farm.plot.grow_timer_running){
                        farm.plot.frame=kSourceFarmFrameMature;
                        farm.plot.mature=true;
                        source_farm_stop_grow_timer(farm.plot);
                    }
                }
            }
            if(farm.plot.dead && farm.fade_seconds>0.0f){
                farm.fade_seconds-=dt;
                if(farm.fade_seconds<=0.0f)farm.active=false;
            }
        }
        // Fishing wait and 20-second ocean fish group.
        {
            SourceFishingTimeline timeline;
            timeline.restore(step4b_.fishing_timeline);
            timeline.advance(dt);
            if(timeline.ready_to_resolve()){
                const auto result=timeline.resolve(inventory_,
                    world_.source_random()(),world_.source_random()());
                if(result.nothing_caught)step4b_feedback("NOTHING CAUGHT");
                else if(result.catch_attempted){
                    step4b_feedback("CAUGHT A FISH");
                    if(result.pickup_sound)stage2_audio_.play_item_pickup();
                }
            }
            step4b_.fishing_timeline=timeline.snapshot();
        }
        step4b_.ocean_fish_timer+=dt;
        while(step4b_.ocean_fish_timer>=kSourceFishingOceanPeriodSeconds){
            step4b_.ocean_fish_timer-=kSourceFishingOceanPeriodSeconds;
            for(auto& fish:step4b_.fish)
                if(fish.active && fish.kind==2u)fish.active=false;
            const auto& p=player_.state();
            const auto tick=source_fishing_ocean_tick(true,false,p.x,p.y,
                world_.source_random()());
            if(tick.spawned)
                (void)add_step4b_fish(step4b_,tick.x,tick.y,2u,0);
        }
        // Peapod/berry fade is immediate frame0; nothing to age.
        // Christmas lights install wait and cooldown, plus dianli frames.
        {
            source_christmas_lights::SourceChristmasLightsState state;
            state.restore(step4b_.lights_state);
            const auto completion=state.advance(dt);
            step4b_.lights_state=state.snapshot();
            if(completion.spawned){
                if(add_step4b_light(step4b_,completion.x,completion.y,
                       completion.tent_uid)){
                    step4b_update_dianli();
                    step4b_feedback("LIGHTS HUNG");
                }
            }
        }
        // Generator battery/weapon 5-second recharge completion.
        if(step4b_.battery_recharge_active){
            step4b_.battery_recharge_remaining-=dt;
            if(step4b_.battery_recharge_remaining<=0.0f){
                step4b_.battery_recharge_active=false;
                if(step4b_.battery_recharge_weapon){
                    step4b_.weapon_device.charge_var11=100;
                }else{
                    (void)inventory_.add(kSourceBatteryItemId,1,0,
                        kSourceBatteryDefaultCondition);
                }
                stage2_audio_.play_item_pickup();
            }
        }
        // Airdrop landing, falling drop, and impact crate.
        for(auto& drop:step4b_.airdrops){
            if(!drop.active)continue;
            source_airdrop::SourceAirdropCall call;
            call.restore(drop.call);
            if(call.phase()==source_airdrop::Phase::landing_wait){
                const auto update=call.advance(dt,nullptr,0u);
                drop.call=call.snapshot();
                if(update.plays_flare_throw_sound)
                    stage2_audio_.play_original_world_sound(
                        minidayz::OriginalWorldSound::flareThrow);
                if(update.spawns_falling_drop){
                    drop.fall_y=update.falling_y;
                    drop.fall_landing_y=call.marker_y();
                    drop.fall_remaining=1.0f;
                    drop.falling_active=true;
                }
            }else if(call.phase()==source_airdrop::Phase::falling &&
                     !drop.crate_spawned){
                if(drop.falling_active){
                    drop.fall_remaining-=dt;
                    const float t=1.0f-std::max(0.0f,drop.fall_remaining);
                    drop.fall_y=drop.call.falling_y+
                        (drop.fall_landing_y-drop.call.falling_y)*t;
                    // Keep current y in snapshot for rendering.
                    drop.call.falling_y=drop.fall_y;
                    if(drop.fall_remaining<=0.0f){
                        drop.falling_active=false;
                        call.restore(drop.call);
                        const auto crate=call.drop_crate_on_impact(
                            drop.call.falling_x,drop.fall_landing_y,false,0u);
                        drop.call=call.snapshot();
                        if(crate.spawned){
                            drop.crate_spawned=true;
                            drop.crate_x=crate.x;
                            drop.crate_y=crate.y;
                            drop.active=true;
                        }
                    }
                }else{
                    const auto crate=call.drop_crate_on_impact(
                        drop.call.falling_x,drop.fall_landing_y,false,0u);
                    drop.call=call.snapshot();
                    if(crate.spawned){
                        drop.crate_spawned=true;
                        drop.crate_x=crate.x;drop.crate_y=crate.y;
                    }
                }
            }
        }
        // Pending 0.05s ground firearm restore (weapon case / holster).
        if(step4b_.pending_retrieve.active){
            step4b_.pending_retrieve.remaining-=dt;
            if(step4b_.pending_retrieve.remaining<=0.0f){
                const auto& pending=step4b_.pending_retrieve;
                if(auto* ground=add_step4b_ground_item(step4b_,pending.x,
                       pending.y,step4b_.pending_retrieve.is_holster?
                       kSourcePistolHolsterGroundObject:0)){
                    ground->is_firearm=true;
                    ground->item_id=static_cast<std::uint16_t>(
                        pending.firearm.item_id);
                    ground->condition=static_cast<std::uint8_t>(
                        pending.firearm.condition);
                    ground->loaded_ammo=pending.firearm.loaded_ammo;
                    ground->scope=static_cast<std::uint8_t>(
                        pending.firearm.attachment_var17);
                    ground->silencer=static_cast<std::uint8_t>(
                        pending.firearm.attachment_var18);
                    ground->belt=static_cast<std::uint8_t>(
                        pending.firearm.attachment_var19);
                    ground->grip=static_cast<std::uint8_t>(
                        pending.firearm.attachment_var20);
                    ground->launcher_loaded=static_cast<std::uint8_t>(
                        pending.firearm.attachment_var21);
                }
                stage2_audio_.play_original_world_sound(
                    minidayz::OriginalWorldSound::pickRifle);
                step4b_.pending_retrieve.active=false;
            }
        }
        // Dog follow and simple source ground-item pickup/saddlebag carry.
        if(step4b_.dog.perk_dog){
            const auto& p=player_.state();
            const float dx=p.x-step4b_.dog_x,dy=p.y-step4b_.dog_y;
            const float dist=std::hypot(dx,dy);
            if(dist>kSourceDogFollowStopDistance){
                const float step=std::min(dist-kSourceDogFollowStopDistance,
                    kSourceDogFollowSpeed*dt);
                if(dist>0.001f){
                    step4b_.dog_x+=dx/dist*step;
                    step4b_.dog_y+=dy/dist*step;
                }
            }
            // Mirror nearby native ground drops into source dog ground slots.
            for(std::size_t gi=0;gi<ground_loot_.count();++gi){
                const auto* e=ground_loot_.entry(gi);
                if(!e || e->item.empty())continue;
                const float ex=e->x-step4b_.dog_x;
                const float ey=e->y-step4b_.dog_y;
                if(ex*ex+ey*ey>160.0f*160.0f)continue;
                bool exists=false;
                for(const auto& dg:step4b_.dog_ground)
                    if(dg.active && dg.item.item_id==e->item.item_id &&
                       dg.item.count==e->item.count &&
                       std::fabs(dg.item.x-e->x)<0.01f &&
                       std::fabs(dg.item.y-e->y)<0.01f){exists=true;break;}
                if(exists)continue;
                if(auto* dg=add_step4b_dog_ground(step4b_,e->x,e->y,0)){
                    dg->item.count=e->item.count;
                    dg->item.item_id=e->item.item_id;
                    dg->item.visible=true;
                }
            }
            for(auto& ground:step4b_.dog_ground){
                if(!ground.active)continue;
                const float gx=ground.item.x-step4b_.dog_x;
                const float gy=ground.item.y-step4b_.dog_y;
                const bool overlaps=gx*gx+gy*gy<=40.0f*40.0f;
                if(source_dog_pickup_first(step4b_.dog,ground.item,
                       overlaps,ground.item.visible,false)){
                    const auto carried=source_dog_carried_ground_item(
                        step4b_.dog,ground.item);
                    (void)carried;
                    // The source hides the picked ground object; remove the
                    // matching native drop so it cannot be taken twice.
                    (void)ground_loot_.remove_matching(
                        ground.item.item_id,ground.item.count,
                        ground.item.x,ground.item.y);
                }
                const float sx=p.x-step4b_.dog_x;
                const float sy=p.y-step4b_.dog_y;
                const bool nearest=sx*sx+sy*sy<=40.0f*40.0f;
                if(source_dog_saddlebag_collect(step4b_.dog,ground.item,
                       step4b_.dog_x,step4b_.dog_y,nearest,false,false))
                    ground.active=false;
            }
        }
        // Capture animals that remain live are stationary sidecar actors.
    }

    void step4b_add_world_entity(
        const minidayz::WorldPlacement& p) noexcept {
        using namespace minidayz::items;
        if(p.object==kSourceFishingPondLocationObject &&
           p.source_variable_0==kSourceFishingPondLocationCode){
            for(std::size_t i=0;i<kStep4bMaxFish;++i)
                if(step4b_.fish[i].x==p.x && step4b_.fish[i].y==p.y)return;
            const auto spawn=source_spawn_pond_fish(p.x,p.y,
                static_cast<std::uint16_t>(p.runtime_uid),
                world_.source_random()(),world_.source_random()());
            if(spawn.spawned)
                (void)add_step4b_fish(step4b_,spawn.x,spawn.y,1u,
                    spawn.source_location_id);
        }else if(p.object==kSourceBerryBushObject){
            SourceBerryColor color=SourceBerryColor::red;
            if(!source_berry_color_for_category(
                   static_cast<std::uint8_t>(p.source_variable_2),color))return;
            for(std::size_t i=0;i<kStep4bMaxBerries;++i)
                if(step4b_.berries[i].x==p.x && step4b_.berries[i].y==p.y)return;
            (void)add_step4b_berry(step4b_,p.x,p.y,color);
        }else{
            for(std::size_t r=0;r<sizeof(kSourceKnifeCorpseRules)/
                sizeof(kSourceKnifeCorpseRules[0]);++r){
                if(kSourceKnifeCorpseRules[r].corpse_object!=p.object)continue;
                for(std::size_t i=0;i<kStep4bMaxCorpses;++i)
                    if(step4b_.corpses[i].x==p.x &&
                       step4b_.corpses[i].y==p.y &&
                       step4b_.corpses[i].corpse_object==p.object)return;
                (void)add_step4b_corpse(step4b_,p.x,p.y,
                    p.object,static_cast<std::uint8_t>(r));
                break;
            }
        }
    }

    void step4b_scan_lazy_static_entities() noexcept {
        if(!world_.source_static_map_locations_lazy())return;
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || !p->source_reload_marker)continue;
            const auto marker=static_cast<std::size_t>(
                p->source_reload_marker-1);
            if(marker>=step4b_scanned_locations_.size() ||
               step4b_scanned_locations_[marker])continue;
            step4b_scanned_locations_[marker]=1;
            for(std::size_t j=0;j<world_.placement_count();++j){
                const auto* q=world_.placement(j);
                if(!q || q->source_reload_marker!=marker+1 ||
                   !world_.source_placement_active(*q))continue;
                step4b_add_world_entity(*q);
            }
        }
    }

    void step4b_mark_lazy_static_locations_scanned() noexcept {
        if(!world_.source_static_map_locations_lazy())return;
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || !p->source_reload_marker)continue;
            const auto marker=static_cast<std::size_t>(
                p->source_reload_marker-1);
            if(marker<step4b_scanned_locations_.size())
                step4b_scanned_locations_[marker]=1;
        }
    }

    void step4b_initialize_world_entities() noexcept {
        using namespace minidayz::items;
        if(step4b_.initialized){
            // Restored snapshots already hold the saved location entities.
            step4b_mark_lazy_static_locations_scanned();
            return;
        }
        step4b_.initialized=true;
        step4b_scanned_locations_.fill(0);
        if(step4b_.next_runtime_uid==0)step4b_.next_runtime_uid=1;
        const bool lazy_static=world_.source_static_map_locations_lazy();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || !world_.source_placement_active(*p))continue;
            if(lazy_static && p->source_reload_marker)continue;
            step4b_add_world_entity(*p);
        }
        step4b_scan_lazy_static_entities();
    }

    void step4b_reset_world_for_travel() noexcept {
        using namespace minidayz::items;
        source_campfires_.clear();
        // Karma and Q_status are player-wide globals; vehicles belong to the
        // old generated world and are regenerated in the new one.
        step4b_progress_.vehicles = {};
        for(auto& explosion:source_c4_explosions_)explosion={};
        for(auto& visuals:source_c4_visuals_)visuals={};
        auto fresh=std::unique_ptr<Step4bRuntimeSnapshot>(
            new(std::nothrow) Step4bRuntimeSnapshot{});
        if(!fresh)return;
        fresh->map_reveal=step4b_.map_reveal;
        fresh->sling=step4b_.sling;
        fresh->holster=step4b_.holster;
        fresh->dog=step4b_.dog;
        fresh->dog_x=step4b_.dog_x;
        fresh->dog_y=step4b_.dog_y;
        fresh->headgear_battery=step4b_.headgear_battery;
        fresh->headgear_item_id=step4b_.headgear_item_id;
        fresh->weapon_device=step4b_.weapon_device;
        fresh->next_runtime_uid=1;
        step4b_=*fresh;
    }

    bool use_original_inventory_item(std::size_t slot,bool secondary) noexcept {
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty())return false;
        const auto item_id=item->item_id;
        if(reload_timeline_.busy())return false;
        if(source_lockpick_.active || source_flag_wait_.runtime_uid)return false;
        // Root 232516318587852 / 756145068997474 / 137428321251603: a CBRN
        // Suit 415 supplies the reinforced suit's independent liner var20
        // from its own var6. The decoded event contains no removal of
        // object 1115, so the suit is not consumed here. Source guard:
        // the suit must still be fresh (var5 == -1, native liner unknown).
        if(!secondary && item_id==415 &&
           equipment_.source_vest_liner_hundredths()<0 &&
           equipment_.set_source_vest_liner_hundredths(
               item->condition*100-item->fractional_loss)){
            source_survival_.check_isolation_gear(isolation_gear_ready());
            return true;
        }
        if(!secondary && item_id==minidayz::world_source::kSourceLockpickItem)
            return use_source_lockpick(slot);
        if(!secondary && (item_id==minidayz::world_source::kSourceGateCodelockItem ||
                          item_id==minidayz::world_source::kSourceGateDigitalCodelockItem))
            return use_source_codelock_item(slot,item_id);
        if(!secondary && source_codelock_.active)return false;
        if(item_id==minidayz::world_source::kSourceFlagPoleKitItem)
            return use_source_flag_pole_kit(slot);
        // Root item 26 submenu "Hang a flag" and item 705 submenu "Dye the
        // flag". Native uses X/secondary on rags for the submenu action.
        if(item_id==minidayz::world_source::kSourceFlagRagItem && secondary){
            const auto flag=nearest_source_flag_pole(
                minidayz::world_source::kSourceFlagHangRange);
            const auto* pole=world_.placement(flag);
            if(pole && world_.source_placement_active(*pole) &&
               pole->source_variable_0==0)
                return use_source_flag_rags_hang(slot);
        }
        if(!secondary && item_id==minidayz::world_source::kSourceFlagDyeItem)
            return use_source_flag_dye(slot);
        if(item_id==70 && !secondary){
            if(!world_ready_ || source_bed_build_.active || bridge_crossing_.active() ||
               item_use_runtime_.busy() || !player_.state().alive)return false;
            const auto& actor=player_.state();
            if(world_.source_ground_frame_at(actor.x,actor.y)<0 &&
               !terrain_collision_.tilemap_overlaps(1066,actor.x,actor.y,15.0f))return false;
            source_bed_build_={true,false,2,player_.state().x+50,player_.state().y,0};
            source_bed_build_.wire_slot=slot;
            selected_inventory_slot_=-1;
            return true;
        }
        const int accessory=minidayz::items::source_accessory_slot(item_id);
        if(!secondary && accessory>=0)return change_accessory(accessory,slot);
        if(!secondary && minidayz::items::source_inner_headgear(item_id)){
            if(!player_.state().alive || item_use_runtime_.busy())return false;
            // Unity 3.0.2 item_activate 6611161850005466 / 8215025199251442
            // reject mask equip while player var7 equals 63.
            if(!minidayz::world_source::source_contamination_mask_equip_allowed(
                   source_player_var7()))return false;
            if(!minidayz::items::source_headgear_compatible(equipment_.equipped(
                   minidayz::items::EquipmentSlot::head),item_id)){
                source_furniture_feedback_=kIncompatibleLinerMessage;
                source_furniture_feedback_seconds_=3.0f;
                return false;
            }
            return equipment_.equip_from_inventory(inventory_,slot,minidayz::items::EquipmentSlot::underlayer);
        }
        if(!secondary && item_id==120)return use_cigarettes(slot);
        if(!secondary && item_id==minidayz::source_compass::kItemId)
            return use_source_compass(slot);
        if(!secondary && minidayz::items::source_ground_place_item(item_id))
            return use_source_ground_place_item(slot);
        if(!secondary && minidayz::items::source_face_shield_item(item_id))
            return use_source_face_shield(slot,item_id);
        if(!secondary && item_id==minidayz::items::kSourceMapNotesItemId)
            return use_source_map_notes(slot);
        if(!secondary && item_id==minidayz::items::kSourceRadioItemId)
            return use_source_radio(slot);
        if(step4b_lock_seconds_>0.0f)return false;
        if(!secondary && item_id==minidayz::items::kSourceFertilizerItemId)
            return use_source_fertilizer(slot);
        if(!secondary && (item_id==47 || item_id==48 || item_id==68))
            return use_source_seed_pack(slot,item_id);
        if(!secondary && (item_id==minidayz::items::kSourceFishingRodSpinning ||
                          item_id==minidayz::items::kSourceFishingRodSimple))
            return use_source_rod(slot,item_id);
        if(item_id==minidayz::items::kSourceBatteryItemId)
            return use_source_battery(slot,secondary);
        if(!secondary && item_id==minidayz::items::kSourceGeneratorItemId)
            return use_source_generator_item(slot);
        if(!secondary && item_id==minidayz::items::kSourceUnderbarrelFlashlightItemId)
            return use_source_flashlight_item(slot,item_id,false);
        if(!secondary && item_id==minidayz::items::kSourcePistolFlashlightItemId)
            return use_source_flashlight_item(slot,item_id,true);
        if(!secondary && item_id==minidayz::items::source_airdrop::kFlareGunItemId)
            return use_source_flare_gun(slot);
        if(!secondary && item_id==minidayz::items::source_christmas_lights::kChristmasLightsItemId)
            return use_source_christmas_lights(slot);
        if(!secondary && item_id==minidayz::items::kSourceRopeItemId)
            return use_source_rope_item(slot);
        if(!secondary && (item_id==42 || item_id==43 || item_id==44 ||
                          item_id==1406 || item_id==1407))
            return use_source_knife(slot,item_id);
        if(item_id==minidayz::items::kSourceSpikedCollarItemId ||
           item_id==minidayz::items::kSourceSaddlebagItemId ||
           item_id==minidayz::items::kSourceKennelItemId)
            return use_source_dog_item(slot,item_id);
        if(item_id==minidayz::items::kSourceEmptyBurlapSackItemId ||
           item_id==minidayz::items::kSourceChickenSackItemId ||
           item_id==minidayz::items::kSourcePigSackItemId)
            return use_source_sack(slot,item_id,secondary);
        if(item_id==minidayz::items::kSourceWeaponCaseItemId)
            return use_source_weapon_case(slot,secondary);
        if(!secondary && item_id==minidayz::items::kSourcePistolHolsterItemId)
            return use_source_pistol_holster(slot);
        // Original Blowtorch 144 and Car Tool Kit 59 vehicle repair.
        if(item_id==minidayz::items::source_vehicle_repair::kBlowtorchItemId ||
           item_id==minidayz::items::source_vehicle_repair::kCarToolKitItemId)
            return use_source_vehicle_repair(slot,item_id,secondary);
        // Root item 747 primary branch 392360777349598: C-4 is placed after
        // Wait 2, not thrown. Detonation is the A interaction on object 1337.
        if(!secondary && item_id==minidayz::items::SourceC4::kItemId)
            return use_source_c4(slot);
        // Original campfire items: Campfire Kit 23, matches 24 and lighter 125.
        if(!secondary && (item_id==23 || item_id==24 || item_id==125) &&
           use_source_campfire(slot,item_id))return true;
        // Root 797144812481933: one Fuel Pack 462 supplies 25 units to the
        // overlapped terminal 1113. No other item 462 activation exists.
        if(!secondary && item_id==462 && refuel_source_terminal(slot))return true;
        if(!secondary && item_id==143){
            if(!player_.state().alive)return false;
            auto next_use=item_use_runtime_;
            auto next_inventory=inventory_;
            if(!next_use.begin_charcoal(equipment_.source_mask_filter_charge()) ||
               !next_inventory.remove(slot,1))return false;
            item_use_runtime_=next_use;
            inventory_=next_inventory;
            return true;
        }
        if(!secondary && item_id==minidayz::items::kProtectiveCaseItemId){
            if(item_use_runtime_.busy() || !player_.state().alive)return false;
            // Keep room for the largest Questbox_crack roll before
            // consuming, so a full ground list never destroys the case.
            if(ground_loot_.count()+minidayz::items::kProtectiveCaseMaxDrops>
               minidayz::items::kMaximumGroundLootItems)return false;
            auto next_use=item_use_runtime_;
            auto next_inventory=inventory_;
            if(!next_use.begin_protective_case() ||
               !next_inventory.remove(slot,1))return false;
            item_use_runtime_=next_use;
            inventory_=next_inventory;
            return true;
        }
        if(!secondary && item_id==minidayz::items::kChristmasPresentsItemId){
            if(item_use_runtime_.busy() || !player_.state().alive)return false;
            // Keep room for the largest shengdan_box roll before starting.
            // The source item 749 branch has no 189:272 return action. The
            // item_activate caller removes the selected slot on return <= 0.
            if(ground_loot_.count()+minidayz::items::kChristmasPresentsMaxDrops>
               minidayz::items::kMaximumGroundLootItems)return false;
            auto next_use=item_use_runtime_;
            auto next_inventory=inventory_;
            if(!next_use.begin_christmas_presents() ||
               !next_inventory.remove(slot,1))return false;
            item_use_runtime_=next_use;
            inventory_=next_inventory;
            return true;
        }
        if(!secondary && item_id==minidayz::items::kHacksawItemId)
            return use_source_hacksaw(slot);
        if(secondary && minidayz::items::source_water_charge_per_unit(item_id))
            return refill_water_container(slot,*item);
        if(!secondary){
            // Original inventory ammunition activation targets the selected
            // weapon. The stylus can also drag ammo directly to either card.
            const bool quick=active_quick_pistol_;
            if(try_attach_from_inventory(slot,quick) || try_attach_from_inventory(slot,!quick))return true;
            const auto weapon=quick?equipment_.quick_pistol():
                equipment_.equipped(minidayz::items::EquipmentSlot::weapon);
            if(minidayz::items::source_reload_rule(weapon,item_id))
                return try_reload_from_inventory(slot,quick);
        }
        // Root item 45 branch 674154730188204 is not a stat row: it consumes
        // one syringe, starts Timer mf and locks the player for one second.
        if(!secondary && item_id==minidayz::items::ItemUseRuntime::kAdrenaline &&
           use_source_adrenaline(slot))
            return true;
        // Root item 710 branch 606595127523305 is a timed stimulant, not a
        // stat row: consume one, +10 health, Timer ssxs and a one-second lock.
        if(!secondary && item_id==minidayz::items::ItemUseRuntime::kStimulant &&
           use_source_stimulant(slot))
            return true;
        // Root Throwing group: item activation sets player variable27 and a
        // ten-second timer. The item is consumed on the drag release, not here.
        if(!secondary &&
           minidayz::stage1::SourceThrowable::throwable_item(item_id) &&
           arm_source_throwable(slot))
            return true;
        const bool used=minidayz::items::use_item_from_inventory(
            inventory_,slot,player_,preview_rules_,secondary,
            perks_.item_use_flags(),&item_use_runtime_);
        // Game_events item_activate(63) is the original Edrink boost;
        // a failed item activation must never create a free speed buff.
        if(used){
            using minidayz::items::SourceConsumeSound;
            if(minidayz::items::source_water_charge_per_unit(item_id))
                stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::waterSip);
            else if(!secondary && (item_id==18 || item_id==26))
                stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::bandage);
            // Original item118 child 714293324370001 plays Plast at -5 dB.
            else if(!secondary && item_id==118)
                stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::plaster);
            else if(const auto* row=minidayz::items::source_consume_rule(item_id,secondary)){
                using Sound=minidayz::OriginalWorldSound;
                switch(row->sound){
                    case SourceConsumeSound::drink:stage2_audio_.play_original_world_sound(Sound::drinkSoda0);break;
                    case SourceConsumeSound::crunchy:stage2_audio_.play_original_world_sound(Sound::eatingCrunchy0);break;
                    case SourceConsumeSound::soft:stage2_audio_.play_original_world_sound(Sound::eatingSoft0);break;
                    case SourceConsumeSound::whiskey:stage2_audio_.play_original_world_sound(Sound::whiskeyUse);break;
                    case SourceConsumeSound::vitamins:stage2_audio_.play_original_world_sound(Sound::vitaminsUse);break;
                    case SourceConsumeSound::nuko: // Audio plays after the use animation.
                    case SourceConsumeSound::silent:break;
                }
            }
        }
        return used;
    }

    // Sprite579 has Bullet speed 15 and Fade times 0.2 / 0 / 1.
    struct SmokeParticle { float dx{},dy{},rotation{}; };
    std::array<SmokeParticle,3> cigarette_smoke_{};
    float smoke_x_{},smoke_y_{},smoke_age_{1.2f};

    void start_cigarette_smoke() noexcept {
        const auto random_unit=[this]{
            return static_cast<float>(world_.source_random()() >> 8) / 16777216.0f;
        };
        constexpr float radians=0.01745329252f;
        smoke_x_=player_.state().x;
        smoke_y_=player_.state().y-10.0f;
        smoke_age_=0.0f;
        for(auto& particle:cigarette_smoke_){
            const float heading=(40.0f*random_unit()-20.0f)*radians;
            particle={15.0f*std::cos(heading),15.0f*std::sin(heading),
                      360.0f*radians*random_unit()};
        }
    }

    bool use_source_adrenaline(std::size_t slot) noexcept {
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() ||
           item->item_id!=minidayz::items::ItemUseRuntime::kAdrenaline ||
           item->count<1 || !player_.state().alive)return false;
        if(item_use_runtime_.busy())return false;
        const auto before=inventory_.snapshot();
        if(!inventory_.remove(slot,1))return false;
        if(!item_use_runtime_.begin_adrenaline()){
            (void)inventory_.restore(before);
            return false;
        }
        // The source starts the timer and subtracts 10 resistance before
        // its one-second Wait. Item 45 is in kSourceResistanceItems with
        // event 152074196643812, so complete_item applies that exact delta.
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::adrenalineUse);
        source_adrenaline_.start();
        source_survival_.complete_item(minidayz::items::ItemUseRuntime::kAdrenaline,false);
        return true;
    }

    // Original item_activate branch 4214737741752576 (Blowtorch 144 and Car
    // Tool Kit 59) and item_activate2 branch 3890676334551161 (Blowtorch).
    bool use_source_vehicle_repair(std::size_t slot,std::uint16_t item_id,
                                   bool secondary) noexcept {
        using namespace minidayz::items::source_vehicle_repair;
        using minidayz::OriginalWorldSound;
        if(!player_.state().alive || item_use_runtime_.busy() ||
           step4b_lock_seconds_>0.0f)return false;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id ||
           !is_repair_tool(item_id))return false;
        const auto& actor=player_.state();
        std::size_t nearest=world_.placement_count();
        float best=std::numeric_limits<float>::max();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || !world_.source_placement_active(*p) ||
               !is_vehicle_object(p->object))continue;
            if(!minidayz::world_source::source_player_overlaps_world_sprite(
                   *p,{actor.x,actor.y},p->origin_x,p->origin_y))continue;
            const float d=std::hypot(p->x-actor.x,p->y-actor.y);
            if(d<best){best=d;nearest=i;}
        }
        if(secondary){
            // item_activate2 only has a Blowtorch 144 branch.
            if(item_id!=kBlowtorchItemId)return true;
            if(nearest==world_.placement_count())return true;
            auto& placement=*world_.placement(nearest);
            const auto key=placement.runtime_uid ? placement.runtime_uid :
                ((std::uint64_t{1}<<62)|static_cast<std::uint64_t>(nearest+1));
            VehicleRepairState state=default_vehicle_state(placement.object);
            if(const auto* existing=find_vehicle_slot(
                   step4b_progress_.vehicles,key))state=existing->state;
            // Native never stores metal sheet ground object 1199 var0=1:
            // root source events create 1199 with default var0=0 only.
            const auto outcome=source_reinforce_vehicle(
                state,item_id,false,true,false);
            if(outcome.applied){
                if(auto* existing=find_vehicle_slot(
                       step4b_progress_.vehicles,key))existing->state=state;
                else if(!add_vehicle_slot(step4b_progress_.vehicles,key,state))
                    return true;
                stage2_audio_.play_original_world_sound(
                    OriginalWorldSound::actionRepair);
                step4b_lock_seconds_=outcome.lock_seconds;
            }
            return true;
        }
        if(nearest==world_.placement_count()){
            // Source returns "lol" and logs 89; the tool is not consumed.
            return true;
        }
        auto& placement=*world_.placement(nearest);
        const auto key=placement.runtime_uid ? placement.runtime_uid :
            ((std::uint64_t{1}<<62)|static_cast<std::uint64_t>(nearest+1));
        VehicleRepairState state=default_vehicle_state(placement.object);
        if(const auto* existing=find_vehicle_slot(
               step4b_progress_.vehicles,key))state=existing->state;
        const auto outcome=source_repair_vehicle(state,item_id,false);
        if(outcome.result!=RepairResult::repaired || !outcome.consume_tool)
            return true;
        auto next=inventory_;
        if(!next.remove(slot,1))return false;
        if(auto* existing=find_vehicle_slot(
               step4b_progress_.vehicles,key))existing->state=state;
        else if(!add_vehicle_slot(step4b_progress_.vehicles,key,state))
            return true;
        inventory_=next;
        // action_repair_0 at -5 dB, 189:272 return -1 consumes one tool, then
        // child 212875 sets player var21 and Wait(5).
        stage2_audio_.play_original_world_sound(
            OriginalWorldSound::actionRepair);
        step4b_lock_seconds_=kRepairLockSeconds;
        return true;
    }

    // Root item 747 primary branch 392360777349598 -> 730408513847531.
    // Consumes one C-4, locks player var21 and Wait(2), then creates object
    // 1337 on the ground at the survivor's position (completion below).
    bool use_source_c4(std::size_t slot) noexcept {
        using namespace minidayz::items;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=SourceC4::kItemId ||
           item->count<1 || !player_.state().alive)return false;
        if(item_use_runtime_.busy())return false;
        bool free_slot=false;
        for(const auto& ground:step4b_.ground_items)
            if(!ground.active){free_slot=true;break;}
        if(!free_slot)return false;
        auto next_use=item_use_runtime_;
        auto next_inventory=inventory_;
        if(!next_use.begin_c4_place() || !next_inventory.remove(slot,1))
            return false;
        item_use_runtime_=next_use;
        inventory_=next_inventory;
        return true;
    }

    // Event 403403437085613 sets avalible_interaction=14 while PlayerBase
    // 181 overlaps object 1337. Native A adapts the original interact button
    // (event 548433580906377 condition 512 var0 == 14).
    bool try_detonate_source_c4() noexcept {
        using namespace minidayz::items;
        const auto& p=player_.state();
        for(auto& ground:step4b_.ground_items){
            if(!ground.active || ground.object!=SourceC4::kGroundObject)continue;
            if(!SourceC4::overlaps_player(ground.x,ground.y,p.x,p.y))continue;
            const float x=ground.x,y=ground.y;
            bool family_a=false,family_c=false;
            for(std::size_t i=0;i<world_.placement_count();++i){
                const auto* placement=world_.placement(i);
                if(!placement || !world_.source_placement_active(*placement))continue;
                if(!SourceC4::overlaps_placement(x,y,*placement))continue;
                if(minidayz::stage1::source_family_contains(
                       SourceC4::kBuildingFamilyA,placement->object) ||
                   minidayz::stage1::source_family_contains(
                       SourceC4::kBuildingFamilyB,placement->object))
                    family_a=true;
                if(minidayz::stage1::source_family_contains(
                       SourceC4::kBuildingFamilyC,placement->object))
                    family_c=true;
            }
            const int extra=SourceC4::extra_bursts(family_a,family_c);
            ground.active=false;
            // 548433: c4_boom at -5 dB, then 1338 creation plays
            // f1_explode at +10 dB. c4_boom's 15-fragment burst runs once
            // per family overlap and three baseline calls 0/0.05/0.10 s.
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::c4Boom);
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::f1Explode);
            for(int i=0;i<1+extra;++i)
                spawn_source_pellets(x,y,SourceC4::kFragmentsPerBurst);
            start_source_c4_visuals(x,y);
            start_source_c4_waves(x,y,SourceC4::kBaselineBursts-1);
            return true;
        }
        return false;
    }

    void start_source_c4_waves(float x,float y,int waves) noexcept {
        for(auto& explosion:source_c4_explosions_){
            if(explosion.active)continue;
            explosion={x,y,minidayz::items::SourceC4::kBurstIntervalSeconds,
                       waves,true};
            return;
        }
        // Bounded native queue: reuse the first slot if all are busy.
        source_c4_explosions_[0]={x,y,
            minidayz::items::SourceC4::kBurstIntervalSeconds,waves,true};
    }

    // Event 858279 creates objects 263/268/271/269/821 together at 1338.
    // Native draws 263/268/269/821 until their source Fade timers finish.
    void start_source_c4_visuals(float x,float y) noexcept {
        for(auto& visuals:source_c4_visuals_){
            if(visuals.active)continue;
            visuals={x,y,0.0f,true};
            return;
        }
        source_c4_visuals_[0]={x,y,0.0f,true};
    }

    // Root Throwing group: arm player variable27, then throw on the bottom
    // screen drag release. C-4 747 is a placement and stays out until its
    // detonation trigger is decoded.
    bool arm_source_throwable(std::size_t slot) noexcept {
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id==747 ||
           !player_.state().alive)return false;
        if(item_use_runtime_.busy() || source_throwable_.active())return false;
        const std::uint16_t throw_item=item->item_id;
        if(!source_throwable_.arm(throw_item))return false;
        throw_slot_=slot;
        throw_item_=throw_item;
        if(const auto* spec=minidayz::stage1::SourceThrowable::spec_for_item(
               throw_item); spec && spec->arm_sound && *spec->arm_sound)
            stage2_audio_.play_original_combat_sound(spec->arm_sound,0.9f);
        source_furniture_feedback_="THROW: DRAG ON THE TOUCH SCREEN";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }
    void update_source_throw_touch(const minidayz::InputState& input) noexcept {
        if(!source_throwable_.armed()){
            throw_drag_active_=false;
            return;
        }
        if(input.touching && !throw_drag_active_){
            throw_drag_active_=true;
            throw_drag_start_x_=static_cast<float>(input.touch.px);
            throw_drag_start_y_=static_cast<float>(input.touch.py);
        }
        if(input.touching || !throw_drag_active_)return;
        throw_drag_active_=false;
        const float dx=static_cast<float>(input.touch.px)-throw_drag_start_x_;
        const float dy=static_cast<float>(input.touch.py)-throw_drag_start_y_;
        if(std::hypot(dx,dy)<8.0f)return;
        const auto* item=inventory_.slot(throw_slot_);
        if(!item || item->empty() || item->item_id!=throw_item_){
            source_throwable_.cancel();
            return;
        }
        // Source release: speed = distance * 1.5 and gravity = distance *
        // 0.75, with the drag vector as the release offset from the player.
        const auto* throw_spec=minidayz::stage1::SourceThrowable::spec_for_kind(
            source_throwable_.kind());
        if(!source_throwable_.throw_at(player_.state().x,player_.state().y,
               player_.state().x+dx,player_.state().y+dy))
            return;
        if(throw_spec && throw_spec->throw_sound && *throw_spec->throw_sound)
            stage2_audio_.play_original_combat_sound(
                throw_spec->throw_sound,0.9f);
        (void)inventory_.remove(throw_slot_,1);
        throw_item_=0;
        source_furniture_feedback_="THROWN";
        source_furniture_feedback_seconds_=2.0f;
    }
    // Source shrapnel: event 3262469455501187 creates 24 mosin_bullet
    // objects with a random 0..360 angle. The fragment damage value lives in
    // the Grenade launcher function (UID 374139560228209): its local variable
    // Frag_Damage is 45, and event 780678725173507 subtracts a random 0..4
    // from it, floored at 0. The thrown-grenade event itself never writes the
    // damage, so 45 minus 0..4 is the only fragment value the source has.
    // t273 has no Bullet behaviour, so pellet speed and lifetime are native
    // choices needed to give the pellets a path. They are not source values.
    static constexpr float kSourceShrapnelSpeed=300.0f;
    static constexpr float kSourceShrapnelSeconds=0.35f;
    static constexpr float kSourceShrapnelDamage=45.0f;
    static constexpr float kSourceShrapnelRadius=10.0f;
    static constexpr int kSourceShrapnelDamageSpread=4;
    void spawn_source_pellets(float x,float y,int count) noexcept {
        for(int n=0;n<count;++n){
            std::size_t target=source_shrapnel_.size();
            for(std::size_t k=0;k<source_shrapnel_.size();++k){
                const std::size_t i=(next_source_pellet_+k)%source_shrapnel_.size();
                if(!source_shrapnel_[i].active){target=i;break;}
            }
            if(target==source_shrapnel_.size())
                target=next_source_pellet_%source_shrapnel_.size();
            next_source_pellet_=(target+1)%source_shrapnel_.size();
            const float unit=static_cast<float>(
                world_.source_random()()>>8)/16777216.0f;
            const float angle=6.2831853f*unit;
            auto& pellet=source_shrapnel_[target];
            pellet={x,y,std::cos(angle)*kSourceShrapnelSpeed,
                    std::sin(angle)*kSourceShrapnelSpeed,
                    kSourceShrapnelSeconds,true};
        }
    }
    void spawn_source_shrapnel(float x,float y) noexcept {
        spawn_source_pellets(x,y,24);
    }
    // Grenade launcher event 374139560228209: 12 fragments 273 at
    // 947.Bullet angle + random(-90,90) degrees. Each fragment var0 is
    // Frag_Damage 45; event 780678725173507 applies 45 - random(0..4).
    void spawn_source_gl_fragments(float x,float y,float base_angle) noexcept {
        using namespace minidayz::items;
        for(int n=0;n<SourceGrenadeLauncher::kFragments;++n){
            std::size_t target=source_shrapnel_.size();
            for(std::size_t k=0;k<source_shrapnel_.size();++k){
                const std::size_t i=(next_source_pellet_+k)%source_shrapnel_.size();
                if(!source_shrapnel_[i].active){target=i;break;}
            }
            if(target==source_shrapnel_.size())
                target=next_source_pellet_%source_shrapnel_.size();
            next_source_pellet_=(target+1)%source_shrapnel_.size();
            const float unit=static_cast<float>(
                world_.source_random()()>>8)/16777216.0f;
            const float half=SourceGrenadeLauncher::kFragmentArcDegrees*0.01745329f;
            const float angle=base_angle+(unit*2.0f-1.0f)*half;
            auto& pellet=source_shrapnel_[target];
            pellet={x,y,std::cos(angle)*kSourceShrapnelSpeed,
                    std::sin(angle)*kSourceShrapnelSpeed,
                    kSourceShrapnelSeconds,true};
        }
    }
    void advance_source_throwable(float dt) noexcept {
        const float step=std::isfinite(dt)&&dt>0.0f?dt:0.0f;
        if(step<=0.0f)return;
        for(auto& fire:source_fires_)fire.update(step);
        for(auto& flare:source_flares_)flare.update(step);
        for(auto& smoke:source_smokes_)
            if(smoke.seconds>0.0f)
                smoke.seconds=std::max(0.0f,smoke.seconds-step);
        source_pox_clouds_.update(step);
        // Molotov flames: source event 366874236958038 calls NPC_get_damage
        // 15 while an NPC overlaps t900/t901/t1389, under its parent event
        // 954764562717655 Every 0.1 seconds trigger.
        for(auto& fire:source_fires_){
            while(fire.take_damage_tick()){
                for(std::size_t i=0;i<npcs_.count();++i){
                    const auto* npc=npcs_.actor(i);
                    if(npc && npc->alive &&
                       std::hypot(npc->x-fire.x(),npc->y-fire.y())<=
                           fire.radius())
                        npcs_.damage(i,minidayz::stage1::SourceThrowable::
                            kSourceFireDamage,source_byt_hp_);
                }
            }
        }
        for(auto& pellet:source_shrapnel_){
            if(!pellet.active)continue;
            pellet.x+=pellet.vx*step;
            pellet.y+=pellet.vy*step;
            pellet.life=std::max(0.0f,pellet.life-step);
            for(std::size_t i=0;i<npcs_.count();++i){
                const auto* npc=npcs_.actor(i);
                if(npc && npc->alive &&
                   std::hypot(npc->x-pellet.x,npc->y-pellet.y)<=kSourceShrapnelRadius){
                    // Event 780678725173507: max(0, Frag_Damage - random 0..4).
                    const int roll=static_cast<int>(
                        world_.source_random()() %
                        (kSourceShrapnelDamageSpread+1));
                    npcs_.damage(i,std::max(0.0f,
                        kSourceShrapnelDamage-static_cast<float>(roll)),
                        source_byt_hp_);
                    pellet.active=false;
                    break;
                }
            }
            if(pellet.life<=0.0f)pellet.active=false;
        }
        // Object 1338 event 858279: c4_boom bursts at 0, 0.05 and 0.10 s.
        for(auto& explosion:source_c4_explosions_){
            if(!explosion.active)continue;
            explosion.timer-=step;
            while(explosion.timer<=0.0f && explosion.remaining_waves>0){
                spawn_source_pellets(explosion.x,explosion.y,
                    minidayz::items::SourceC4::kFragmentsPerBurst);
                --explosion.remaining_waves;
                explosion.timer+=
                    minidayz::items::SourceC4::kBurstIntervalSeconds;
            }
            if(explosion.remaining_waves<=0)explosion.active=false;
        }
        for(auto& visuals:source_c4_visuals_){
            if(!visuals.active)continue;
            visuals.elapsed+=step;
            if(visuals.elapsed>=minidayz::items::SourceC4::
                   kVisualLifetimeSeconds)
                visuals.active=false;
        }
        if(!source_throwable_.active())return;
        // Sweep the throwable every <= 4 px so thin walls and fast throws
        // cannot tunnel. Resting fuse time still ticks in the same frame.
        if(source_throwable_.flying()){
            float remaining=step;
            int guard=0;
            while(remaining>0.0001f && guard++<8192 &&
                  source_throwable_.active()){
                float sub=remaining;
                if(source_throwable_.flying()){
                    const float speed=std::hypot(source_throwable_.vx(),
                                                 source_throwable_.vy());
                    if(speed>0.001f)
                        sub=std::min(remaining,
                            std::max(0.002f,4.0f/speed));
                    const float nx=source_throwable_.x()+
                        source_throwable_.vx()*sub;
                    const float ny=source_throwable_.y()+
                        source_throwable_.vy()*sub;
                    source_throwable_.update(sub,blocked(this,nx,ny));
                }else source_throwable_.update(sub,false);
                remaining-=sub;
            }
            if(remaining>0.0001f && source_throwable_.active())
                source_throwable_.update(remaining,false);
        }else source_throwable_.update(step,false);
        minidayz::stage1::SourceThrowable::Impact impact{};
        while(source_throwable_.take_impact(impact)){
            const auto* impact_spec=
                minidayz::stage1::SourceThrowable::spec_for_kind(impact.kind);
            if(impact_spec && impact_spec->effect_sound &&
               *impact_spec->effect_sound)
                stage2_audio_.play_original_combat_sound(
                    impact_spec->effect_sound,0.9f);
            switch(impact.type){
            case minidayz::stage1::SourceThrowable::Impact::Type::fire: {
                minidayz::stage1::SourceFireField* target=nullptr;
                for(auto& fire:source_fires_)if(!fire.active()){
                    target=&fire;break;}
                if(!target)target=&source_fires_[
                    source_fire_field_cursor_++%source_fires_.size()];
                target->start(impact.x,impact.y);
                break;
            }
            case minidayz::stage1::SourceThrowable::Impact::Type::flare_light: {
                minidayz::stage1::SourceFlareLight* target=nullptr;
                for(auto& flare:source_flares_)if(!flare.active()){
                    target=&flare;break;}
                if(!target)target=&source_flares_[
                    source_fire_field_cursor_++%source_flares_.size()];
                target->start(impact.x,impact.y);
                break;
            }
            case minidayz::stage1::SourceThrowable::Impact::Type::smoke: {
                // The source never sets a smoke fade time, so the area is
                // drawn for a native ten seconds and does no damage.
                SourceSmokeField* target=nullptr;
                for(auto& smoke:source_smokes_)if(smoke.seconds<=0.0f){
                    target=&smoke;break;}
                if(!target)target=&source_smokes_[
                    source_smoke_cursor_++%source_smokes_.size()];
                target->x=impact.x;target->y=impact.y;target->seconds=10.0f;
                break;
            }
            case minidayz::stage1::SourceThrowable::Impact::Type::pox_cloud:
                source_spawn_pox_cloud(impact.x,impact.y,
                    minidayz::items::SourcePoxCloud::kVialNoiseRadius);
                break;
            case minidayz::stage1::SourceThrowable::Impact::Type::explosion:
                spawn_source_shrapnel(impact.x,impact.y);
                break;
            default: break;
            }
        }
    }

    // Root item 710 branch 606595127523305 child 325165108442283: consume
    // one Stimulant, cue adrenaline_use, start the 120 s Timer ssxs, set
    // perk_ssxs, add 10 health, then Wait(1) with player var21 set.
    bool use_source_stimulant(std::size_t slot) noexcept {
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() ||
           item->item_id!=minidayz::items::ItemUseRuntime::kStimulant ||
           item->count<1 || !player_.state().alive)return false;
        if(item_use_runtime_.busy())return false;
        const auto before=inventory_.snapshot();
        if(!inventory_.remove(slot,1))return false;
        if(!item_use_runtime_.begin_stimulant()){
            (void)inventory_.restore(before);
            return false;
        }
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::adrenalineUse);
        source_stimulant_.start();
        player_.heal(minidayz::stage1::SourceStimulant::kSourceHealthGain,
                     preview_rules_.max_health);
        return true;
    }

    static bool complete_source_consumption(void* context,std::uint16_t id,
                                              bool secondary) noexcept {
        auto* scene=static_cast<WorldPreviewScene*>(context);
        if(!scene)return false;
        if(!scene->player_.state().alive)return true;
        // Source Update_Stats after the item's Wait: with perk_mf set, Player
        // stats event 532637285043609 adds 100 health. Resistance -10 was
        // already applied when the action began.
        if(id==minidayz::items::ItemUseRuntime::kAdrenaline){
            if(!scene->source_adrenaline_.active())return true;
            scene->player_.heal(
                minidayz::stage1::SourceAdrenaline::kSourceStatsHealthBonus,
                scene->preview_rules_.max_health);
            return true;
        }
        if(minidayz::items::ItemUseRuntime::campfire_light_action(id)){
            // Matches 24 / lighter 125 after Wait 3: set overlapped 262
            // var0=1 and start Timer Burn 180.
            const auto& survivor=scene->player_.state();
            const int index=scene->source_campfires_.find_unlit_overlapping(
                survivor.x,survivor.y);
            if(index>=0)(void)scene->source_campfires_.light(index);
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kCampfireKitItemId){
            // After Wait 3, create object 262 at the survivor's position.
            const auto& survivor=scene->player_.state();
            if(!scene->source_campfires_.deploy(survivor.x,survivor.y)){
                // No campfire can be placed: return the kit, never lose it.
                (void)scene->inventory_.add(id,1,0,100);
            }
            return true;
        }
        if(id==minidayz::items::SourceC4::kItemId){
            // Placement child 730408513847531 after Wait 2: create object
            // 1337 on items_on_ground at the survivor's position.
            const auto& survivor=scene->player_.state();
            if(!minidayz::items::add_step4b_ground_item(scene->step4b_,
                   survivor.x,survivor.y,
                   minidayz::items::SourceC4::kGroundObject)){
                // No ground slot: return the C-4, never lose it.
                (void)scene->inventory_.add(id,1,0,100);
            }
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kIVKitItemId){
            // Source order after the six-second Wait: heal var15 by 50, then
            // Check_space_inventory(-1, 19) puts the IV Blood Bag in the bag.
            scene->player_.heal(
                minidayz::items::ItemUseRuntime::kIVKitHealthGain,
                scene->preview_rules_.max_health);
            (void)scene->inventory_.add(
                minidayz::items::ItemUseRuntime::kIVKitResultItemId,1,0,100);
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kProtectiveCaseItemId){
            // Wait 1 then Questbox_crack: choose(1..20) and create the
            // matching ground drops at the survivor's position.
            const auto& survivor=scene->player_.state();
            const auto roll=minidayz::items::source_protective_case_roll(
                scene->world_.source_random()());
            const auto drops=minidayz::items::source_protective_case_drops(roll);
            for(std::size_t i=0;i<drops.count;++i){
                const auto& row=drops.first[i];
                const auto item=minidayz::items::source_protective_case_item(row);
                if(!scene->ground_loot_.add(item,
                       survivor.x+static_cast<float>(row.dx),
                       survivor.y+static_cast<float>(row.dy)))return false;
            }
            // Questbox_crack child 846964004012561 / 752229582177300:
            // Q_task_id is 0 because native has no quest system. Karma is
            // +0 for Clown Mask 136, otherwise -10. Both events run before
            // the roll branches, so apply them before the save transaction.
            (void)minidayz::items::apply_protective_case_karma(
                scene->step4b_progress_,
                minidayz::items::kProtectiveCaseDefaultTaskId,
                scene->equipment_.equipped(
                    minidayz::items::EquipmentSlot::underlayer));
            // Source Save_run_progress runs before Questbox_crack. Native
            // writes the run save after the loot transaction so the new
            // ground drops are not lost on exit.
            if(scene->write_scene_save()){
                scene->has_saved_game_=true;
                scene->autosave_.reset();
            }else scene->autosave_.request_retry();
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kChristmasPresentsItemId){
            // Wait 2 then shengdan_box: choose(1..20) and create the matching
            // ground drops. Roll 20 uses Spawn_drop(366) and also draws the
            // original 25/25/50/50/75/100 condition pool for item 366.
            const auto& survivor=scene->player_.state();
            const auto roll=minidayz::items::source_christmas_presents_roll(
                scene->world_.source_random()());
            const auto drops=minidayz::items::source_christmas_presents_drops(roll);
            for(std::size_t i=0;i<drops.count;++i){
                const auto& row=drops.first[i];
                const auto draw=row.variable1==
                        minidayz::items::kChristmasPresentsRandomCondition
                    ? scene->world_.source_random()() : 0u;
                const auto item=minidayz::items::source_christmas_presents_item(
                    row,draw);
                if(!scene->ground_loot_.add(item,
                       survivor.x+static_cast<float>(row.dx),
                       survivor.y+static_cast<float>(row.dy)))return false;
            }
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kStimulant){
            // The source Wait(1) only clears player var21 and calls
            // Update_Stats; the health and timer began at activation.
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kCigarettes){
            scene->source_survival_.complete_item(id,false);
            using Sound=minidayz::OriginalWorldSound;
            scene->stage2_audio_.play_original_world_sound(
                scene->world_.source_random()()<0x80000000u ? Sound::smoking1 : Sound::smoking2);
            scene->start_cigarette_smoke();
            return true;
        }
        if(minidayz::items::ItemUseRuntime::charcoal_action(id)){
            const int charge=scene->equipment_.source_mask_filter_charge();
            if(charge>=0)(void)scene->equipment_.set_source_mask_filter_charge(
                minidayz::items::ItemUseRuntime::charcoal_result(id,charge));
            return true;
        }
        if(id==minidayz::items::ItemUseRuntime::kWaterFilterCollect){
            // Complete the original Check_space_inventory(-1,760,100)
            // after the Wait. If storage changed, retain the pending
            // action rather than silently destroy the collected filter.
            return scene->inventory_.add(760,1,0,100);
        }
        if(const auto* food=minidayz::items::unity_302_consumable(id);
           food && !secondary){
            auto& random=scene->world_.source_random();
            const auto hunger_draw=food->random_hunger_max?random():0u;
            const auto thirst_draw=food->random_thirst_max?random():0u;
            const auto resistance_draw=food->random_resistance_max?random():0u;
            minidayz::items::ItemUseEffect effect{};
            if(!minidayz::items::source_item_use_effect_rolled(id,secondary,
                   scene->perks_.item_use_flags(),hunger_draw,thirst_draw,
                   resistance_draw,effect))return false;
            if(effect.resistance!=0.0f)
                scene->source_survival_.apply_resistance_delta(
                    static_cast<int>(effect.resistance));
            if(!minidayz::items::apply_source_item_use_effect_values(effect,
                   scene->player_,scene->preview_rules_))return false;
            scene->source_survival_.complete_item(id,secondary);
            return true;
        }
        if(!minidayz::items::apply_source_item_use_effect(id,secondary,
               scene->player_,scene->preview_rules_,scene->perks_.item_use_flags()))
            return false;
        if(scene->source_energy_drink_.on_successful_item_use(id,secondary,true))
            scene->source_fatigue_.reset();
        scene->source_survival_.complete_item(id,secondary);
        if(id==62 && !secondary){
            scene->stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::nuko);
            (void)scene->perks_.award_experience(200);
        }
        return true;
    }

    bool write_survivor_save(const minidayz::WorldSystem& world,
                             const minidayz::PlayerState& survivor,
                             const minidayz::items::GroundLootSystem& loot,
                             const minidayz::items::TentStorageSystem& tents,
                             const minidayz::items::StashStorageSystem* stashes, bool legacy_world_generation,
                              bool legacy_split_roads = false,
                              bool legacy_crash_coordinates = false,
                              bool legacy_site_generation = false,
                              bool legacy_start_order = false,
                              bool legacy_category3_events = false,
                              bool legacy_category5_events = false,
                              bool legacy_category46_events = false,
                              bool legacy_category7_events = false,
                              bool legacy_exact_crash_selection = false,
                              bool legacy_active_location_events = false, const minidayz::BridgePosition* bridge=nullptr,
                              bool legacy_service_quotas=false,
                              bool legacy_service_locations=false) noexcept {
        minidayz::persistence::PendingCraftSnapshot craft{};
        if (pending_craft_recipe_ < minidayz::items::kSourceCraftRecipeCount &&
            pending_craft_seconds_ > 0.0f) {
            craft.recipe_index = static_cast<std::uint16_t>(pending_craft_recipe_);
            craft.seconds_remaining = pending_craft_seconds_;
        }
        // A failed or interrupted commit leaves the journal referenced by the
        // previous survivor save intact, including when traveling to a new island.
        const auto next_slot=world_visual_slot_==WorldVisualSlot::first
            ? WorldVisualSlot::second : WorldVisualSlot::first;
        const auto level=world.generation_level();
        if (!minidayz::persistence::write_world_visual_state(world,level,
                world_visual_save_path(next_slot),"sdmc:/3ds/Minidayz/world_visual.tmp"))
            return false;
        minidayz::items::SourceRadiationTerminal::Snapshot terminal_snapshot{};
        // A travel save describes the NEW world before it replaces world_, so
        // it must not copy the old world's terminal. A new world starts empty.
        const bool has_terminal=&world==&world_ &&
            source_terminal_index_<world.placement_count();
        if(has_terminal)terminal_snapshot=source_terminal_snapshot();
        auto step4b_snapshot=std::unique_ptr<minidayz::items::Step4bRuntimeSnapshot>(
            new(std::nothrow) minidayz::items::Step4bRuntimeSnapshot(step4b_));
        if(!step4b_snapshot)return false;
        if(&world==&world_){
            step4b_snapshot->map_reveal=source_map_reveal_;
            step4b_snapshot->initialized=true;
            if(step4b_snapshot->next_runtime_uid==0)step4b_snapshot->next_runtime_uid=1;
        }
        minidayz::items::CampfireSystem::Snapshot campfires_snapshot{};
        if(&world==&world_)campfires_snapshot=source_campfires_.snapshot();
        minidayz::items::Step4bProgressSnapshot progress_snapshot{};
        if(&world==&world_){
            progress_snapshot=step4b_progress_;
        }else{
            progress_snapshot.karma_points=step4b_progress_.karma_points;
            progress_snapshot.q_status=step4b_progress_.q_status;
        }
        const std::vector<std::uint64_t>* door_locks = &world==&world_ &&
            !source_locked_house_doors_.empty() ? &source_locked_house_doors_ : nullptr;
        if(!write_saved_game(world.seed(), survivor, inventory_, equipment_, loot,
            tents, &item_use_runtime_, &perks_, stashes, &day_night_,
            &rain_timer_, &loot_timer_, &craft, level, &source_energy_drink_, legacy_world_generation, legacy_split_roads, legacy_crash_coordinates, legacy_site_generation, legacy_start_order, legacy_category3_events, legacy_category5_events, legacy_category46_events, legacy_category7_events, legacy_exact_crash_selection, legacy_active_location_events,bridge,legacy_service_quotas,next_slot,legacy_service_locations,&source_survival_,has_terminal?&terminal_snapshot:nullptr,&source_adrenaline_,&source_stimulant_,step4b_snapshot.get(),&campfires_snapshot,&progress_snapshot,&source_fuel_pack_fuel_,static_cast<std::uint8_t>((source_world_rule_wxnj_?1u:0u)|(source_world_rule_xgzz_?2u:0u)),&world.source_map_options(),door_locks,source_compass_active_))
            return false;
        world_visual_slot_=next_slot;
        return true;
    }

    bool write_scene_save() noexcept {
        const auto crossing=bridge_crossing_.position();
        const bool saved=write_survivor_save(world_, player_.state(),
                                 ground_loot_, tents_, &stashes_, legacy_world_generation_, legacy_split_roads_, legacy_crash_coordinates_, legacy_site_generation_, legacy_start_order_, legacy_category3_events_, legacy_category5_events_, legacy_category46_events_, legacy_category7_events_, legacy_exact_crash_selection_, legacy_active_location_events_,
                                 bridge_crossing_.active()?&crossing:nullptr,legacy_service_quotas_,legacy_service_locations_);
        if(saved)autosave_.reset();
        return saved;
    }

    void on_enter() noexcept override {
        // The source tilemap_water and tilemap_forest sprites carry Solid
        // behavior. Load the exact Map RLE occupancy once from the RomFS
        // so the player collides with visible tiles, not huge empty tilemap
        // bounding boxes. Failure leaves basic sprite collision enabled.
        boot_checkpoint("loading terrain collision");
        (void)terrain_collision_.load(
            "romfs:/gfx/original_map_details_layout.bin");
        boot_checkpoint("terrain collision loaded");
        // Audio is optional. RomFS is already mounted by Engine::initialize;
        // DSP failure must never prevent inventory or crafting gameplay.
        boot_checkpoint("initializing audio");
        (void)stage2_audio_.initialize();
        boot_checkpoint("audio initialization returned");
        // Original Menu_Events starts ambient on entering the main menu.
        // Playback uses the same day-loop channel as gameplay, at -10 dB.
        stage2_audio_.start_menu_ambience();
        boot_checkpoint("menu ambience returned");
        std::mt19937 menu_rng(world_seed_);
        (void)minidayz::world_source::build_special_terrain(
            minidayz::world_source::SourceSpecialTerrainEvent::MenuStart,
            menu_rng,menu_source_terrain_);
        boot_checkpoint("menu terrain ready");
    }

    void on_exit() noexcept override {
        if (world_ready_ && !menu_active_)
            (void)write_scene_save();
        stage2_audio_.shutdown();
    }

    void update(const minidayz::InputState& input, float dt) noexcept override {
        inventory_.bind_source_storage(equipment_.clothing_pockets());
        if (loading_world_) {
            auto* destination = travel_.destination();
            const bool traveling = destination != nullptr;
            if (!(traveling ? travel_.advance() : world_.advance_source_generation())) {
                fail_world_generation(traveling);
                return;
            }
            auto& generating = traveling ? *destination : world_;
            if (generating.generation_complete()) {
                // Original Game_events calls Trigger_spawn for actual
                // Sprite218 markers during create_map_element. Reproduce
                // that INITIAL event once for a newly generated Map, before
                // writing the first save. Continue restores existing ground
                // loot and must never re-roll already looted buildings.
                // Keep large ground-drop storage off the 3DS's narrow
                // update() stack; dense Map levels may carry 300+ source
                // marker placements even though not every marker drops.
                std::unique_ptr<minidayz::items::GroundLootSystem>
                    generated_initial_loot{};
                if(new_game_generation_ || traveling){
                    generated_initial_loot.reset(new(std::nothrow)
                        minidayz::items::GroundLootSystem{});
                    if(!generated_initial_loot){
                        fail_world_generation(traveling);
                        return;
                    }
                    if(!generating.source_active_location_events()){
                        const auto result=minidayz::items::source_spawn_initial_building_loot(
                            generating,*generated_initial_loot,generating.source_random(),perks_.level(minidayz::items::SourcePerk::farmer));
                        if(!result.complete()){
                            fail_world_generation(traveling);
                            return;
                        }
                    }
                }
                if (new_game_generation_ || traveling) {
                    auto survivor = traveling ? player_.state() : make_initial_state();
                    if (!place_new_player_on_generated_map(generating, survivor)) {
                        fail_world_generation(traveling);
                        return;
                    }
                    if(generating.source_active_location_events() &&
                       (!generating.start_source_location_reload({survivor.x,survivor.y}) ||
                        !generating.execute_source_location_creation(*generated_initial_loot,perks_.level(minidayz::items::SourcePerk::farmer)))){
                        fail_world_generation(traveling);
                        return;
                    }
                    if (traveling) {
                        step4b_reset_world_for_travel();
                        const minidayz::items::TentStorageSystem empty_tents{};
                        if (!write_survivor_save(generating,survivor,*generated_initial_loot,
                                empty_tents,nullptr,false)) {
                            fail_world_generation(true);
                            return;
                        }
                        has_saved_game_ = true;
                    }
                    player_ = minidayz::PlayerSystem(survivor);
                    player_.set_source_skin(
                        minidayz::stage1::kOriginalPlayerSkins[selected_skin_].object);
                }
                if (traveling) {
                    world_seed_ = generating.seed();
                    world_level_ = generating.generation_level();
                    legacy_world_generation_ = false;
                    legacy_split_roads_ = false;
                    legacy_crash_coordinates_ = false;
                    legacy_site_generation_ = false;
                    legacy_start_order_ = false;
                    legacy_category3_events_ = false;
                    legacy_category5_events_ = false;
                    legacy_category46_events_ = false;
                    legacy_category7_events_ = false;
                    legacy_exact_crash_selection_ = false;
                    legacy_active_location_events_ = false;
                    legacy_service_quotas_ = false;
                    legacy_service_locations_ = false;
                    world_ = std::move(generating);
                    travel_.cancel();
                    bridge_crossing_.leave();
                    ground_loot_=std::move(*generated_initial_loot);
                    tents_.clear();
                    stashes_.clear();
                    selected_inventory_slot_ = -1;
                    storage_open_ = false;
                    crafting_open_ = false;
                    perks_open_ = false;
                    details_open_ = false;
                    paused_ = false;
                    source_codelock_=SourceCodelockUi{};
                    source_gate_battery_minute_=~std::uint64_t{0};
                    stage2_audio_.stop_environment_ambience();
                    stage2_audio_.stop_rain_loop();
                    footstep_elapsed_ = 0.0f;
                    autosave_.reset();
                }
                if(new_game_generation_ && !traveling)
                    ground_loot_=std::move(*generated_initial_loot);
                loading_world_ = false;
                world_ready_ = true;
                if (continue_world_visual_state_) {
                    // Legacy saves may have no sidecar. A missing/stale file
                    // never bypasses original generation or alters the seed.
                    const bool visual_ok=minidayz::persistence::read_world_visual_state(
                        world_,world_level_,
                        world_visual_save_path(world_visual_slot_));
                    continue_world_visual_state_=false;
                    if(!visual_ok && (world_visual_slot_!=WorldVisualSlot::legacy ||
                                      world_.source_active_location_events())){
                        fail_world_generation(false);
                        return;
                    }
                }
                source_location_creation_retry_=false;
                if(!(new_game_generation_ || traveling) || !world_.source_active_location_events()){
                    (void)world_.start_source_location_reload({player_.state().x,player_.state().y});
                    if(world_.source_active_location_events()){
                        source_location_creation_retry_=!world_.execute_source_location_creation(ground_loot_,perks_.level(minidayz::items::SourcePerk::farmer));
                        source_location_creation_retry_count_=ground_loot_.count();
                    }
                }
                rebuild_source_terminal();
                apply_saved_source_terminal();
                collision_index_.rebuild(world_);
                visibility_index_.rebuild(world_);
                rebuild_source_automatic_doors();
                restore_source_house_door_locks();
                rebuild_source_house_roofs();
                rebuild_source_contamination_zones();
                wire_placements_.clear();
                wire_scanned_count_=0;
                wire_slowdown_={};
                source_bleeding_decals_.clear();
                rebuild_source_furniture();
                step4b_initialize_world_entities();
                rebuild_source_interior_containers();
                npc_ready_ = npcs_.initialize_streamed();
                if (npc_ready_)
                    (void)npcs_.update_source_markers(world_,
                        player_.state().x, player_.state().y);
                new_game_generation_ = false;
                menu_active_ = false;
                stage2_audio_.set_environment_ambience(
                    !day_night_.day_mode(),world_level_==4);
                if (rain_timer_.active()) stage2_audio_.start_rain_loop(world_level_==4);
                else stage2_audio_.stop_rain_loop();
                // Only overwrite the existing save after a new world succeeds.
                if (!traveling && write_scene_save()) has_saved_game_ = true;
            }
            return;
        }
        if (menu_active_) {
            // Restore original menu ambience after returning from gameplay.
            stage2_audio_.start_menu_ambience();
            // Ignore a stale launcher/overlay A/X press until all boot
            // controls have been released; a new press is then required.
            const bool menu_controls_held=
                (input.held & (KEY_A|KEY_B|KEY_X|KEY_Y|KEY_L|
                               KEY_R|KEY_TOUCH|KEY_DUP|KEY_DDOWN))!=0 ||
                input.touching;
            if(!boot_input_gate_.update(dt,menu_controls_held)){
                touch_down_=input.touching;
                return;
            }
            const bool tap=input.touching && !touch_down_;
            touch_down_=input.touching;
            const auto go_main=[&]()noexcept {
                menu_page_=minidayz::menu::BootPage::main;
                menu_selection_=minidayz::menu::default_selection(has_saved_game_);
            };
            if(menu_page_!=minidayz::menu::BootPage::main){
                if((input.pressed & KEY_B) ||
                    (tap && minidayz::menu::kSubpageBack.contains(
                        input.touch.px,input.touch.py))){
                    if(menu_page_==minidayz::menu::BootPage::world_map){
                        menu_page_=minidayz::menu::BootPage::world_rules;
                    }else if(menu_page_==minidayz::menu::BootPage::world_rules){
                        menu_page_=minidayz::menu::BootPage::difficulty;
                    }else if(menu_page_==minidayz::menu::BootPage::credits){
                        menu_page_=minidayz::menu::BootPage::options;
                        menu_detail_scroll_=0;
                    }else if(menu_detail_open_ &&
                       (menu_page_==minidayz::menu::BootPage::achievements ||
                        menu_page_==minidayz::menu::BootPage::unlocks)){
                        menu_detail_open_=false;
                        menu_detail_scroll_=0;
                    }else{
                        menu_detail_open_=false;
                        go_main();
                    }
                    return;
                }
                if(menu_page_==minidayz::menu::BootPage::character){
                    const auto choose_skin=[&](minidayz::menu::SkinAction action)noexcept {
                        selected_skin_=minidayz::menu::advance_skin(
                            selected_skin_,minidayz::stage1::kOriginalPlayerSkinCount,
                            action);
                        persist_menu_settings();
                    };
                    if(input.pressed & KEY_L)
                        choose_skin(minidayz::menu::SkinAction::previous);
                    if(input.pressed & KEY_R)
                        choose_skin(minidayz::menu::SkinAction::next);
                    if(tap)choose_skin(minidayz::menu::skin_touch_action(
                        input.touch.px,input.touch.py));
                    if(input.pressed & KEY_A)go_main();
                } else if(menu_page_==minidayz::menu::BootPage::difficulty){
                    if(input.pressed & KEY_DUP)
                        difficulty_index_=(difficulty_index_+2)%3;
                    if(input.pressed & KEY_DDOWN)
                        difficulty_index_=(difficulty_index_+1)%3;
                    int chosen=-1;
                    if(input.pressed & KEY_A)chosen=static_cast<int>(difficulty_index_);
                    if(tap)chosen=minidayz::menu::difficulty_at(
                        input.touch.px,input.touch.py);
                    if(chosen>=0 && chosen<3){
                        difficulty_index_=static_cast<std::size_t>(chosen);
                        selected_difficulty_=static_cast<minidayz::SurvivalDifficulty>(chosen);
                        preview_rules_=minidayz::source_survival_rules(selected_difficulty_);
                        // Original AltMove max-speed action is 100 before equipment effects.
                        preview_rules_.walk_speed=100.0f;
                        preview_rules_.run_speed=100.0f;
                        preview_rules_.collision_half_width=minidayz::stage1::kSourcePlayerBaseHalfWidth;
                        preview_rules_.collision_half_height=minidayz::stage1::kSourcePlayerBaseHalfHeight;
                        preview_rules_.collision_offset_x=minidayz::stage1::kSourcePlayerBaseCollisionOffsetX;
                        preview_rules_.collision_offset_y=minidayz::stage1::kSourcePlayerBaseCollisionOffsetY;
                        preview_rules_.min_temperature=0.0f;
                        preview_rules_.max_temperature=100.0f;
                        persist_menu_settings();
                        // Legend difficulty enables Blood Bath (739990884755613);
                        // Immortal always starts off (739990884755613 resets it).
                        source_world_rule_wxnj_=false;
                        source_world_rule_xgzz_=(chosen==2);
                        world_rules_selection_=0;
                        map_setup_selection_=0;
                        menu_page_=minidayz::menu::BootPage::world_rules;
                    }
                } else if(menu_page_==minidayz::menu::BootPage::world_rules){
                    if(input.pressed & (KEY_DUP|KEY_DDOWN)){
                        world_rules_selection_=(world_rules_selection_+1)%3;
                    }
                    if(input.pressed & KEY_A){
                        if(world_rules_selection_==0)
                            source_world_rule_wxnj_=!source_world_rule_wxnj_;
                        else if(world_rules_selection_==1)
                            source_world_rule_xgzz_=!source_world_rule_xgzz_;
                        else{
                            map_setup_selection_=0;
                            menu_page_=minidayz::menu::BootPage::world_map;
                        }
                    }
                    if(tap){
                        const int rule=minidayz::menu::world_rule_at(
                            input.touch.px,input.touch.py);
                        if(rule==0)source_world_rule_wxnj_=!source_world_rule_wxnj_;
                        else if(rule==1)source_world_rule_xgzz_=!source_world_rule_xgzz_;
                        else if(minidayz::menu::kWorldRulesStartButton.contains(
                            input.touch.px,input.touch.py)){
                            map_setup_selection_=0;
                            menu_page_=minidayz::menu::BootPage::world_map;
                        }
                    }
                } else if(menu_page_==minidayz::menu::BootPage::world_map){
                    if(input.pressed & (KEY_DUP|KEY_DDOWN))
                        map_setup_selection_=(map_setup_selection_+1)%3;
                    const auto cycle_map=[&]()noexcept{
                        if(map_menu_.options.map_static==
                           minidayz::kSourceMapStaticNone)
                            map_menu_=minidayz::source_unity_map_menu_cycle(map_menu_);
                    };
                    const auto toggle_extract=[&]()noexcept{
                        map_menu_=minidayz::source_unity_map_menu_apply(
                            !map_menu_.ng_extract,map_menu_);
                    };
                    if(input.pressed & KEY_A){
                        if(map_setup_selection_==0)cycle_map();
                        else if(map_setup_selection_==1)toggle_extract();
                        else start_new_game();
                    }
                    if(tap){
                        const int row=minidayz::menu::map_setup_at(
                            input.touch.px,input.touch.py);
                        if(row==0)cycle_map();
                        else if(row==1)toggle_extract();
                        else if(minidayz::menu::kMapSetupStartButton.contains(
                            input.touch.px,input.touch.py))start_new_game();
                    }
                } else if(menu_page_==minidayz::menu::BootPage::achievements ||
                          menu_page_==minidayz::menu::BootPage::unlocks){
                    // Original Menu_Events has separate Character and
                    // Weapon_unlocks groups; X switches their source pages.
                    if(menu_page_==minidayz::menu::BootPage::unlocks &&
                       (input.pressed & KEY_X)){
                        unlock_weapons_page_=!unlock_weapons_page_;
                        menu_list_index_=0;
                        menu_detail_open_=false;
                        menu_detail_scroll_=0;
                        return;
                    }
                    if(menu_detail_open_){
                        if((input.pressed & (KEY_DUP|KEY_L)) && menu_detail_scroll_>0)
                            --menu_detail_scroll_;
                        if((input.pressed & (KEY_DDOWN|KEY_R)) && menu_detail_scroll_<32)
                            ++menu_detail_scroll_;
                        if(tap && input.touch.py>=40 && input.touch.py<206)
                            menu_detail_scroll_=std::min<std::size_t>(32,
                                menu_detail_scroll_+1);
                        if(input.pressed & KEY_A){
                            menu_detail_open_=false;
                            menu_detail_scroll_=0;
                        }
                        return;
                    }
                    const auto count=menu_page_==minidayz::menu::BootPage::achievements
                        ?minidayz::menu::kSourceAchievementCount
                        :unlock_weapons_page_
                            ?minidayz::menu::kSourceWeaponUnlockCount
                            :minidayz::menu::kSourceUnlockCount;
                    if(input.pressed & KEY_DUP && menu_list_index_>0)
                        --menu_list_index_;
                    if(input.pressed & KEY_DDOWN && menu_list_index_+1<count)
                        ++menu_list_index_;
                    if(input.pressed & KEY_L)
                        menu_list_index_=menu_list_index_>=4?menu_list_index_-4:0;
                    if(input.pressed & KEY_R)
                        menu_list_index_=std::min(count-1,menu_list_index_+4);
                    if(tap && input.touch.py>=43 && input.touch.py<163){
                        const auto row=(input.touch.py-43)/30;
                        const auto offset=(menu_list_index_/4)*4;
                        if(offset+static_cast<std::size_t>(row)<count){
                            menu_list_index_=offset+static_cast<std::size_t>(row);
                            menu_detail_open_=true;
                            menu_detail_scroll_=0;
                        }
                    }
                    if(input.pressed & KEY_A){
                        menu_detail_open_=true;
                        menu_detail_scroll_=0;
                    }
                } else if(menu_page_==minidayz::menu::BootPage::options){
                    stage2_audio_.poll_ambience_playback();
                    // Independent short original pickup sound test: distinguishes
                    // a quiet ambient loop from muted emulator CSND output.
                    if(input.pressed & KEY_X)
                        stage2_audio_.play_item_pickup();
                    if((input.pressed & KEY_Y) ||
                        (tap && minidayz::menu::kCreditsButton.contains(
                            input.touch.px,input.touch.py))){
                        menu_page_=minidayz::menu::BootPage::credits;
                        menu_detail_scroll_=0;
                        return;
                    }
                    if((input.pressed & KEY_A) ||
                        (tap && minidayz::menu::kOptionsSoundButton.contains(
                            input.touch.px,input.touch.py))){
                        stage2_audio_.set_muted(!stage2_audio_.muted());
                        persist_menu_settings();
                        if(!stage2_audio_.muted() && menu_active_){
                            stage2_audio_.start_menu_ambience();
                        }else if(!stage2_audio_.muted() && world_ready_){
                            stage2_audio_.set_environment_ambience(
                                !day_night_.day_mode(),world_level_==4);
                            if(rain_timer_.active())
                                stage2_audio_.start_rain_loop(world_level_==4);
                        }
                    }
                } else if(menu_page_==minidayz::menu::BootPage::credits){
                    if((input.pressed & (KEY_DUP|KEY_L)) && menu_detail_scroll_>0)
                        --menu_detail_scroll_;
                    if((input.pressed & (KEY_DDOWN|KEY_R)) && menu_detail_scroll_<8)
                        ++menu_detail_scroll_;
                    if(tap && input.touch.py>=150 && input.touch.py<206 &&
                       menu_detail_scroll_<8)
                        ++menu_detail_scroll_;
                    if(input.pressed & KEY_A){
                        menu_page_=minidayz::menu::BootPage::options;
                        menu_detail_scroll_=0;
                    }
                }
                return;
            }
            if(input.pressed & KEY_DUP)
                menu_selection_=minidayz::menu::move_selection(
                    menu_selection_,-1,has_saved_game_);
            if(input.pressed & KEY_DDOWN)
                menu_selection_=minidayz::menu::move_selection(
                    menu_selection_,1,has_saved_game_);
            if(input.pressed & KEY_L)
                selected_skin_=minidayz::menu::advance_skin(
                    selected_skin_,minidayz::stage1::kOriginalPlayerSkinCount,
                    minidayz::menu::SkinAction::previous);
            if(input.pressed & KEY_R)
                selected_skin_=minidayz::menu::advance_skin(
                    selected_skin_,minidayz::stage1::kOriginalPlayerSkinCount,
                    minidayz::menu::SkinAction::next);
            if(input.pressed & (KEY_L|KEY_R))persist_menu_settings();
            if(input.pressed & KEY_X)
                menu_page_=minidayz::menu::BootPage::character;
            if(input.pressed & KEY_Y)
                menu_page_=minidayz::menu::BootPage::multiplayer;
            auto chosen=minidayz::menu::MenuEntry::none;
            if((input.pressed & KEY_A) &&
                menu_page_==minidayz::menu::BootPage::main)
                chosen=menu_selection_;
            if(tap){
                if(minidayz::menu::kCharacterButton.contains(
                    input.touch.px,input.touch.py))
                    menu_page_=minidayz::menu::BootPage::character;
                else if(minidayz::menu::kMultiplayerButton.contains(
                    input.touch.px,input.touch.py))
                    menu_page_=minidayz::menu::BootPage::multiplayer;
                else if(menu_page_==minidayz::menu::BootPage::main)
                    chosen=minidayz::menu::main_entry_at(
                        input.touch.px,input.touch.py);
            }
            switch(chosen){
            case minidayz::menu::MenuEntry::continue_game:
                // The disabled NO SAVE row must never report a failed world
                // generation when pressed directly on the touchscreen.
                if(!has_saved_game_)break;
                if(restore_continue_from_disk())
                    begin_world_generation();
                else
                    generation_failed_=true;
                break;
            case minidayz::menu::MenuEntry::new_game:
                // The original source does not start world generation
                // before the user chooses Novice/Regular/Veteran.
                menu_page_=minidayz::menu::BootPage::difficulty;
                break;
            case minidayz::menu::MenuEntry::achievements:
                menu_detail_open_=false;
                menu_list_index_=0;
                menu_page_=minidayz::menu::BootPage::achievements;
                break;
            case minidayz::menu::MenuEntry::unlocks:
                menu_detail_open_=false;
                unlock_weapons_page_=false;
                menu_list_index_=0;
                menu_page_=minidayz::menu::BootPage::unlocks;
                break;
            case minidayz::menu::MenuEntry::options:
                menu_page_=minidayz::menu::BootPage::options;
                break;
            case minidayz::menu::MenuEntry::none:
                break;
            }
            return;
        }
        // Once the original survival rules kill the player, stop gameplay
        // updates and present a 3DS touch/physical-button death screen.
        // Do not permit dead characters to use, craft or transfer items.
        if (!player_.state().alive) {
            // Root dead-survivor Sprite813 has six frames at 10 fps,
            // nonlooping, on Map/items_on_ground18. Advance the original
            // visual clock while the 3DS death screen is showing.
            source_dead_animation_elapsed_=std::min(6.0f,
                source_dead_animation_elapsed_+std::max(0.0f,dt));
            if (!death_saved_) {
                death_saved_ = write_scene_save();
                has_saved_game_ = has_saved_game_ || death_saved_;
            }
            const bool touch_pressed = input.touching && !touch_down_;
            touch_down_ = input.touching;
            bool restart = (input.pressed & KEY_X) != 0;
            bool to_menu = (input.pressed & KEY_Y) != 0;
            if (touch_pressed && input.touch.px >= 18 &&
                input.touch.px <= 302) {
                const int ty = input.touch.py;
                if (ty >= 87 && ty <= 140) restart = true;
                if (ty >= 153 && ty <= 207) to_menu = true;
            }
            if (restart) start_new_game();
            else if (to_menu) {
                if (death_saved_) {
                    menu_active_ = true;
                    boot_input_gate_.reset();
                }
                else {
                    death_saved_ = write_scene_save();
                    if (death_saved_) {
                        has_saved_game_ = true;
                        menu_active_ = true;
                        boot_input_gate_.reset();
                    }
                }
            }
            return;
        }
#ifdef MINIDAYZ_ITEM_TEST
        if (!paused_ && !bridge_crossing_.active() && item_test_console_.update(
                input, ground_loot_, player_.state().x, player_.state().y)) {
            touch_down_ = input.touching;
            return;
        }
#endif
        // START is a physical 3DS pause control. Keep survival, AI,
        // crafting timers and autosave time frozen while the menu is up.
        if (input.pressed & KEY_START) paused_ = !paused_;
        if (paused_) {
            const bool pressed = input.touching && !touch_down_;
            touch_down_ = input.touching;
            if (input.pressed & KEY_B) paused_ = false;
            if (pressed && input.touch.px >= 20 && input.touch.px <= 300) {
                const int y = input.touch.py;
                if (y >= 52 && y <= 102) {
                    paused_ = false;
                } else if (y >= 109 && y <= 157) {
                    pause_save_attempted_ = true;
                    pause_save_feedback_ = write_scene_save();
                    has_saved_game_ = has_saved_game_ || pause_save_feedback_;
                } else if (y >= 164 && y <= 216) {
                    pause_save_attempted_ = true;
                    pause_save_feedback_ = write_scene_save();
                    has_saved_game_ = has_saved_game_ || pause_save_feedback_;
                    if (pause_save_feedback_) {
                        paused_ = false;
                        menu_active_ = true;
                        menu_page_=minidayz::menu::BootPage::main;
                        menu_selection_=minidayz::menu::default_selection(has_saved_game_);
                        boot_input_gate_.reset();
                    }
                }
            }
            return;
        }
        pause_save_feedback_ = false;
        pause_save_attempted_ = false;
        if (source_codelock_.active) {
            const auto before_gate_time=day_night_.snapshot();
            (void)day_night_.update(std::max(0.0f,dt));
            const auto after_gate_time=day_night_.snapshot();
            if(after_gate_time.timer_all<before_gate_time.timer_all)
                ++source_day_survived_;
            update_source_gate_batteries();
            update_source_codelock(input);
            return;
        }
        if (bridge_crossing_.active()) {
            update_bridge_crossing(input,dt);
            return;
        }
        // Original map is a Pad page (Pad_current_tab 4), so the world
        // keeps running and the survivor can still move and run while the
        // map is open. Y opens and closes the map; B stays the run button.
        if ((input.pressed & KEY_Y) && !source_bed_build_.active &&
            !source_lockpick_.active && !nearby_open_) {
            minimap_open_=!minimap_open_;
            touch_down_=input.touching;
            return;
        }
        if ((input.pressed & KEY_A) && selected_inventory_slot_<0) {
            if (const auto* entrance=near_bunker_entrance()) {
                bridge_crossing_.enter(player_, entrance->source_variable_2==1
                    ? minidayz::Passage::final_stand : minidayz::Passage::bunker);
                start_passage_encounters();
                return;
            }
        }
        // A bridge platform opens a crossing before committing island travel.
        if ((input.pressed & KEY_A) && selected_inventory_slot_ < 0 &&
            near_bridge_platform()) {
            bridge_crossing_.enter(player_);
            start_passage_encounters();
            travel_failed_=false;
            return;
        }
        if (pending_craft_recipe_ < minidayz::items::kSourceCraftRecipeCount) {
            pending_craft_seconds_ -= std::max(0.0f, dt);
            if (pending_craft_seconds_ <= 0.0f) {
                const bool crafted = minidayz::items::craft_from_inventory(
                    inventory_, ground_loot_, player_.state().x,
                    player_.state().y, pending_craft_recipe_);
                pending_craft_recipe_ = minidayz::items::kSourceCraftRecipeCount;
                pending_craft_seconds_ = 0.0f;
                crafting_feedback_ = crafted
                    ? CraftFeedback::success : CraftFeedback::missing_or_full;
                crafting_feedback_elapsed_ = 0.0f;
                if (crafted) stage2_audio_.play_crafting();
            }
        }
        const bool inventory_selected = selected_inventory_slot_ >= 0;
        const bool inventory_a = inventory_selected && (input.pressed & KEY_A);
        const bool inventory_x = inventory_selected && (input.pressed & KEY_X);
        if (inventory_a || inventory_x) {
            const auto selected_index = static_cast<std::size_t>(selected_inventory_slot_);
            const auto* item = inventory_.slot(selected_index);
            const bool deploy_storage = item && !item->empty() &&
                (item->item_id == minidayz::items::kOriginalCivilianTentItemId ||
                 item->item_id == minidayz::items::kOriginalSuppliesStashItemId) &&
                inventory_x;
            if (deploy_storage) {
                (void)deploy_source_storage(selected_index);
            } else {
                (void)use_original_inventory_item(selected_index, inventory_x);
            }
            const auto* selected = inventory_.slot(
                static_cast<std::size_t>(selected_inventory_slot_));
            if (!selected || selected->empty()) selected_inventory_slot_ = -1;
        }
        // L drops the selected stack at the player's feet; R picks up the
        // nearest ground stack. Ground transfers are atomic and persisted.
        if ((input.pressed & KEY_L) && selected_inventory_slot_ >= 0) {
            const auto* drop_item = inventory_.slot(
                static_cast<std::size_t>(selected_inventory_slot_));
            const std::uint16_t item_id = drop_item ? drop_item->item_id : 0;
            const bool dropped_special=drop_item &&
                step4b_drop_special_item(
                    static_cast<std::size_t>(selected_inventory_slot_),
                    drop_item->count);
            if (dropped_special || ground_loot_.drop_from_inventory(
                    inventory_, static_cast<std::size_t>(selected_inventory_slot_),
                    0, player_.state().x, player_.state().y)) {
                play_original_drop_audio(item_id);
                selected_inventory_slot_ = -1;
            }
        }
        if (!nearby_open_ && (input.pressed & KEY_R) &&
            ground_loot_.equip_or_pickup_nearest(
                inventory_, equipment_, player_.state().x, player_.state().y, kNearbyLootRadius, ground_loot_pickup_access()))
            stage2_audio_.play_item_pickup();
        auto movement=read_player_movement(input);
        update_source_throw_touch(input);
        const bool throw_aim_touch=source_throwable_.armed() || throw_drag_active_;
        const bool nearby_consumed=!crafting_open_ && !storage_open_ &&
            !perks_open_ && !details_open_ && update_live_nearby(input);
        const bool raw_touch_pressed = !throw_aim_touch && !nearby_consumed &&
            input.touching && !touch_down_;
        bool compass_touch_consumed=false;
        if(raw_touch_pressed && source_compass_remove_open_){
            compass_touch_consumed=true;
            const bool hit=minidayz::items::ui::kCompassRemovePopup.contains(
                input.touch.px,input.touch.py);
            source_compass_remove_open_=false;
            if(hit)(void)remove_source_compass();
        }
        const bool touch_pressed=raw_touch_pressed && !compass_touch_consumed;
        const auto popup = selected_item_popup();
        int popup_action=-1;
        if(touch_pressed && !crafting_open_ && !storage_open_ && !perks_open_ && !details_open_ &&
           popup.id && popup.rect.contains(input.touch.px,input.touch.py)){
            const int row=(input.touch.py-popup.rect.y)/minidayz::items::ui::kItemPopupRowHeight;
            popup_action=row==0?6:popup.actions[static_cast<std::size_t>(row-1)];
        }
        // Original drag-combine action menu: dragging one inventory item
        // onto another opens the source submenu action (for example
        // "Craft molotov" or "Craft bow") instead of moving the item.
        bool combine_consumed=false;
        if(touch_pressed && combine_popup_.count && !crafting_open_ &&
           !storage_open_ && !perks_open_ && !details_open_){
            combine_consumed=true;
            const auto box=combine_popup_.rect;
            const int row=(input.touch.py-box.y)/
                minidayz::items::ui::kItemPopupRowHeight;
            if(box.contains(input.touch.px,input.touch.py) &&
               row>=1 && row<=combine_popup_.count){
                const int action=combine_popup_.actions[
                    static_cast<std::size_t>(row-1)];
                if(action>=100){
                    crafting_feedback_=begin_source_bed_craft(
                        static_cast<std::uint8_t>(action-100))
                        ? CraftFeedback::none : CraftFeedback::missing_or_full;
                    crafting_feedback_elapsed_=0.0f;
                }else{
                    attempt_source_craft(static_cast<std::size_t>(action));
                }
            }
            combine_popup_.clear();
        }
        const bool touch_released = !throw_aim_touch && !input.touching && touch_down_;

        // Original HUD buttons (t497 bag, t288 guide, t602 skin face for
        // perks, t512 interact near a tent/stash) replace the invented tab
        // strip. The same source buttons stay visible in every bag panel.
        bool nav_consumed=false;
        if(touch_pressed){
            using namespace minidayz::items::ui;
            const int px=input.touch.px, py=input.touch.py;
            const auto reset_panel_state=[&](){
                combine_popup_.clear();
                source_compass_remove_open_=false;
                selected_inventory_slot_=-1;
                drag_source_slot_=-1;
                drag_target_slot_=-1;
                drag_target_equipment_slot_=-1;
            };
            const bool in_bag=!crafting_open_ && !storage_open_ &&
                              !perks_open_ && !details_open_;
            if(kNavBag.contains(px,py)){
                crafting_open_=storage_open_=perks_open_=details_open_=false;
                reset_panel_state();
                nav_consumed=true;
            }else if(kNavGuide.contains(px,py)){
                const bool open=!crafting_open_;
                crafting_open_=storage_open_=perks_open_=details_open_=false;
                crafting_open_=open;
                details_scroll_=0;
                reset_panel_state();
                nav_consumed=true;
            }else if(kNavPerks.contains(px,py)){
                const bool open=!perks_open_;
                crafting_open_=storage_open_=perks_open_=details_open_=false;
                perks_open_=open;
                reset_panel_state();
                nav_consumed=true;
            }else if(kNavStorage.contains(px,py) &&
                     nearest_source_storage().found){
                const bool open=!storage_open_;
                crafting_open_=storage_open_=perks_open_=details_open_=false;
                storage_open_=open;
                reset_panel_state();
                nav_consumed=true;
            }else if(source_compass_active_ && !minimap_open_ &&
                     kNavCompass.contains(px,py) && !crafting_open_ &&
                     !storage_open_ && !perks_open_ && !details_open_){
                reset_panel_state();
                source_compass_remove_open_=true;
                nav_consumed=true;
            }else if(in_bag && kNavPrevious.contains(px,py) && inventory_page_>0){
                --inventory_page_;
                selected_inventory_slot_=-1;
                nav_consumed=true;
            }else if(in_bag && kNavNext.contains(px,py) &&
                     inventory_page_+1<inventory_bag_pages().count){
                ++inventory_page_;
                selected_inventory_slot_=-1;
                nav_consumed=true;
            }
        }
        if (crafting_open_ && touch_pressed && !nav_consumed) {
            // Original notebook guide: t613 close button top-right and
            // t611 page switch arrow at the bottom edge.
            if (input.touch.px >= 276 && input.touch.py <= 30) {
                crafting_open_ = false;
                selected_inventory_slot_ = -1;
            } else if (input.touch.py >= 198) {
                if (input.touch.px >= 266)
                    crafting_page_ = (crafting_page_ + 1) % 4;
                else if (input.touch.px <= 54)
                    crafting_page_ = (crafting_page_ + 3) % 4;
            }
        }

        if (perks_open_ && touch_pressed && !nav_consumed) {
            using namespace minidayz::items;
            using namespace minidayz::items::ui;
            const int px=input.touch.px, py=input.touch.py;
            if(kPerkBuy.contains(px,py)){
                if(selected_perk_<kOriginalPerkCount){
                    const auto perk=kOriginalPerkMenuOrder[selected_perk_];
                    if(perks_.can_buy(perk)) (void)perks_.buy(perk);
                }
            }else{
                const int frame=perk_at(px,py);
                if(frame>=0)
                    selected_perk_=static_cast<std::size_t>(frame);
                else if(!kPerkPanel.contains(px,py))
                    perks_open_=false;
            }
        }

        if (storage_open_ && touch_pressed && !nav_consumed) {
            const auto storage = nearest_source_storage();
            if (input.touch.py >= 84 && input.touch.py < 99) {
                const std::size_t bag_pages =
                    (inventory_.capacity() + kInventoryPageSize - 1) / kInventoryPageSize;
                const std::size_t storage_slots = storage.stash
                    ? minidayz::items::kSourceSuppliesStashSlots
                    : minidayz::items::kNativeTentStorageSlots;
                const std::size_t storage_pages =
                    (storage_slots + kInventoryPageSize - 1) / kInventoryPageSize;
                const int px=input.touch.px;
                if(px>=8 && px<23 && inventory_page_>0)
                    --inventory_page_;
                else if(px>=142 && px<157 && inventory_page_+1<bag_pages)
                    ++inventory_page_;
                else if(px>=166 && px<181 && storage_page_>0)
                    --storage_page_;
                else if(px>=300 && px<315 && storage_page_+1<storage_pages)
                    ++storage_page_;
            } else if (storage.found &&
                       input.touch.py >= 99 && input.touch.py < 219) {
                const auto hit=minidayz::items::ui::storage_at(
                    input.touch.px,input.touch.py);
                if(hit.valid){
                    const std::size_t cell=static_cast<std::size_t>(hit.local);
                    bool moved=false;
                    if(hit.carried){
                        if(storage.stash)
                            moved=stashes_.store_from_inventory(
                                inventory_, inventory_page_ * kInventoryPageSize + cell,
                                storage.index);
                        else
                            moved=tents_.store_from_inventory(
                                inventory_, inventory_page_ * kInventoryPageSize + cell,
                                storage.index);
                    }else{
                        if(storage.stash)
                            moved=stashes_.take_to_inventory(
                                inventory_,storage.index,
                                storage_page_ * kInventoryPageSize + cell);
                        else
                            moved=tents_.take_to_inventory(
                                inventory_,storage.index,
                                storage_page_ * kInventoryPageSize + cell);
                    }
                    if(moved)stage2_audio_.play_item_pickup();
                }
            }
        }
        // Original Info_popup t914: header tap opens it, tap on the
        // description scrolls, tap outside or on the title closes it.
        if (!nav_consumed && !crafting_open_ && !storage_open_ && !perks_open_ &&
            touch_pressed){
            const auto pop=minidayz::items::ui::kInfoPopup;
            if(details_open_){
                if(pop.contains(input.touch.px,input.touch.py) &&
                   input.touch.py>=pop.y+pop.h*3/5)
                    details_scroll_+=3;
                else
                    details_open_=false;
            }else if(popup_action==6 &&
                     (selected_inventory_slot_>=0 || selected_equipment_slot_>=0)){
                details_open_=true;
                details_scroll_=0;
                combine_popup_.clear();
            }
        }
        if (!crafting_open_ && !storage_open_ && !perks_open_ && !details_open_ &&
            !combine_consumed && !nav_consumed && touch_pressed && popup_action>=0) {
            const int action = popup_action;
            if(selected_inventory_slot_<0 &&
               (selected_equipment_slot_==7 || selected_equipment_slot_==8) &&
               action>=17 && action<=20 && !reload_timeline_.busy() &&
               !item_use_runtime_.busy()) {
                const unsigned variable=static_cast<unsigned>(action);
                if(equipment_.detach_to_inventory(inventory_,variable,selected_equipment_slot_==8))
                    stage2_audio_.play_equipment_drop();
            }
            if(selected_inventory_slot_<0 && selected_equipment_slot_==2){
                if(action==0 && isolation_menu_available(equipment_.equipped(minidayz::items::EquipmentSlot::vest))){
                    // Root geli handler checks protection first (log179), then timer (log200).
                    if(!isolation_gear_ready()){
                        source_furniture_feedback_=kIsolationGearMessage;
                        source_furniture_feedback_seconds_=3.0f;
                    }else if(!source_survival_.start_isolation(true)){
                        source_furniture_feedback_=kIsolationCooldownMessage;
                        source_furniture_feedback_seconds_=3.0f;
                    }
                }
                if(action==4 || action==5)(void)change_accessory(action-4,-1);
            }
            if(selected_inventory_slot_<0 && selected_equipment_slot_==0){
                if(action==4)(void)step4b_toggle_headgear_device();
                if(action==5 && step4b_eject_headgear_battery()){
                    selected_equipment_slot_=-1;
                }
            }
            if(action==5 && selected_inventory_slot_<0 &&
               selected_equipment_slot_==4 && step4b_.sling.rope_equipped){
                (void)step4b_store_melee_in_sling();
            }
            if(action==5 && selected_inventory_slot_<0 &&
               selected_equipment_slot_==8 && step4b_.holster.equipped){
                (void)step4b_holster_toggle_quick();
            }
            if(action==5 && selected_inventory_slot_<0 && selected_equipment_slot_==0 &&
               step4b_headgear_var7(equipment_.equipped(
                   minidayz::items::EquipmentSlot::head))==0 &&
               !item_use_runtime_.busy() && equipment_.stow_underlayer(inventory_)){
                selected_equipment_slot_=-1;
                stage2_audio_.play_equipment_drop();
            }
            if(action==1 && selected_inventory_slot_<0 &&
               (selected_equipment_slot_==0 || selected_equipment_slot_==1) &&
               !reload_timeline_.busy() && !item_use_runtime_.busy()){
                if(equipment_.tear_equipped(inventory_,ground_loot_,
                    displayed_gear_for_card(selected_equipment_slot_),player_.state().x,player_.state().y)){
                    selected_equipment_slot_=-1;
                    stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::tearFabric);
                }
            }
            if(action==7){
                std::uint16_t weapon=0;
                if(selected_inventory_slot_>=0){
                    const auto* item=inventory_.slot(
                        static_cast<std::size_t>(selected_inventory_slot_));
                    if(item && !item->empty())weapon=item->item_id;
                }else if(selected_equipment_slot_==7)
                    weapon=equipment_.equipped(minidayz::items::EquipmentSlot::weapon);
                else if(selected_equipment_slot_==8)
                    weapon=equipment_.quick_pistol();
                if(const char* label=minidayz::items::source_fire_mode_submenu_label(
                       weapon,source_fire_modes_.is_auto(weapon))){
                    if(source_fire_modes_.toggle(weapon))
                        source_combat_set_feedback(label,1.2f);
                }
            }
            if (action != 3 && selected_inventory_slot_ >= 0) {
                const auto selected = static_cast<std::size_t>(selected_inventory_slot_);
                const auto* item = inventory_.slot(selected);
                if (item && !item->empty()) {
                    if (action == 0 || action == 1) {
                        if (action == 1 &&
                            (item->item_id == minidayz::items::kOriginalCivilianTentItemId ||
                             item->item_id == minidayz::items::kOriginalSuppliesStashItemId))
                            (void)deploy_source_storage(selected);
                        else
                            (void)use_original_inventory_item(selected,
                                action == 1);
                    } else if (action == 5) {
                        (void)collect_source_filter_water(selected);
                    } else if (action == 2) {
                        const std::uint16_t item_id = item->item_id;
                        const bool dropped_special=step4b_drop_special_item(
                            selected,item->count);
                        if (dropped_special || ground_loot_.drop_from_inventory(
                                inventory_, selected, 0, player_.state().x,
                                player_.state().y))
                            play_original_drop_audio(item_id);
                    } else if (action == 4 && item->count>1) {
                        // Half-stack split on the 3DS lower touchscreen.
                        for (std::size_t i = 0; i < inventory_.capacity(); ++i) {
                            const auto* target = inventory_.slot(i);
                            if (target && target->empty() &&
                                inventory_.slot_accepts(i, item->item_id) &&
                                inventory_.split_half(selected, i)) {
                                selected_inventory_slot_ = static_cast<int>(i);
                                inventory_page_=standard_page_for_slot(i);
                                break;
                            }
                        }
                    }
                    item = inventory_.slot(selected);
                    if (!item || item->empty()) selected_inventory_slot_ = -1;
                }
            }
        }
        if (!nearby_open_ && !crafting_open_ && !storage_open_ && !perks_open_ &&
            !details_open_ && !combine_consumed && !nav_consumed && touch_pressed && popup_action<0) {
            tap_was_selected_ = false;
            drag_start_x_=input.touch.px;
            drag_start_y_=input.touch.py;
            drag_moved_=false;
            drag_source_slot_ = -1;
            drag_equipped_source_slot_ = -1;
            drag_target_slot_ = -1;
            drag_target_equipment_slot_ = -1;
            const int equipment_target = equipment_slot_at(input.touch.px, input.touch.py);
            if(equipment_target>=0){
                // Do not discard an equipped object immediately on touch
                // down. The source inventory can drag gear BACK into a
                // backpack; preserve the outgoing item/condition until
                // drop or tap release confirms the destination.
                const auto item_id=equipment_target==5
                    ? inventory_.equipped_backpack()
                    : equipment_target==6
                        ? inventory_.equipped_satchel()
                        : equipment_target==8
                            ? equipment_.quick_pistol()
                            : equipment_.equipped(
                                displayed_gear_for_card(equipment_target));
                if(item_id!=0 || (equipment_target==2 &&
                   (source_survival_.accessory(0).item || source_survival_.accessory(1).item))){
                    drag_equipped_source_slot_=equipment_target;
                    drag_target_equipment_slot_=equipment_target;
                    selected_equipment_slot_=equipment_target;
                    // Source supports simultaneously worn rifle and melee.
                    // Selecting either equipment card makes it the active
                    // original player hands/weapon appearance.
                    if(equipment_target==8)active_quick_pistol_=true;
                    else if(equipment_target==4 || equipment_target==7){
                        active_quick_pistol_=false;
                        active_held_slot_=displayed_gear_for_card(equipment_target);
                    }
                    details_scroll_=0;
                }else selected_equipment_slot_=-1;
                selected_inventory_slot_=-1;
            }
            const int slot = inventory_slot_at(input.touch.px,
                                               input.touch.py,
                                               inventory_page_);
            if (slot >= 0) {
                selected_equipment_slot_=-1;
                const auto* item = inventory_.slot(static_cast<std::size_t>(slot));
                tap_was_selected_ = item && !item->empty() &&
                    selected_inventory_slot_ == slot;
                selected_inventory_slot_ = item && !item->empty() ? slot : -1;
                details_scroll_=0;
                if (selected_inventory_slot_ >= 0) {
                    drag_source_slot_ = slot;
                    drag_target_slot_ = slot;
                }
            }
        }
        if (!crafting_open_ && !storage_open_ && !perks_open_ && !details_open_ &&
            input.touching && (drag_source_slot_>=0 || drag_equipped_source_slot_>=0)) {
            drag_touch_x_=input.touch.px;
            drag_touch_y_=input.touch.py;
            const int dx=input.touch.px-drag_start_x_;
            const int dy=input.touch.py-drag_start_y_;
            if(dx*dx+dy*dy>=36)drag_moved_=true;
            const int equipment_target = equipment_slot_at(input.touch.px, input.touch.py);
            if (equipment_target >= 0 &&
                equipment_target < static_cast<int>(minidayz::items::ui::kEquipment.size())) {
                drag_target_equipment_slot_ = equipment_target;
                drag_target_slot_ = -1;
            } else {
                drag_target_equipment_slot_ = -1;
                const int target = inventory_slot_at(input.touch.px, input.touch.py,
                                                    inventory_page_);
                // Clear stale drag targets whenever the stylus leaves a
                // valid cell. Otherwise releasing outside the backpack can
                // move an item into a slot the player is no longer touching.
                drag_target_slot_ = target;
            }
        }
        if (!crafting_open_ && !storage_open_ && !perks_open_ && !details_open_ && touch_released) {
            if(drag_equipped_source_slot_>=0){
                const int source=drag_equipped_source_slot_;
                const bool same_equipment=drag_target_equipment_slot_==source;
                // An equipped item can be dropped into a chosen free
                // backpack cell, or tapped to place it into the first
                // suitable free cell. Dropping on another equipment card
                // is not interpreted as a discard.
                std::size_t destination=inventory_.capacity();
                if(drag_moved_ && drag_target_slot_>=0)
                    destination=static_cast<std::size_t>(drag_target_slot_);
                // A stationary touch merely selects an equipment card.
                // Never silently unequip a helmet/backpack on a tap,
                // especially when its storage contains items.
                (void)same_equipment;
                bool moved=false;
                if(source==5 && destination<minidayz::items::kInventorySlotCount){
                    moved=inventory_.unequip_backpack_to_slot(destination);
                    if(moved)stage2_audio_.play_backpack_zip();
                }else if(source==6 && destination<minidayz::items::kInventorySlotCount){
                    moved=inventory_.unequip_satchel_to_slot(destination);
                }else if(source==8 && destination<inventory_.capacity()){
                    moved=equipment_.unequip_quick_pistol_to_inventory(
                        inventory_,destination);
                    if(moved)active_quick_pistol_=false;
                }else if((source>=0 && (source<5 || source==7)) && destination<inventory_.capacity() &&
                         !(source==0 && displayed_gear_for_card(source)==minidayz::items::EquipmentSlot::underlayer &&
                           item_use_runtime_.recharging_mask())){
                    moved=equipment_.unequip_to_inventory(
                        inventory_,displayed_gear_for_card(source),
                        destination);
                }
                if(moved){
                    selected_inventory_slot_=static_cast<int>(destination);
                    selected_equipment_slot_=-1;
                    if(source<5 || source==7 || source==8)
                        stage2_audio_.play_equipment_drop();
                }
            } else if (drag_source_slot_ >= 0 && drag_target_equipment_slot_ == 5) {
                const auto source_slot = static_cast<std::size_t>(drag_source_slot_);
                // Dragging an original repair material onto the backpack slot
                // invokes the source-defined repair event; otherwise it equips.
                if (inventory_.repair_equipped_backpack_from_inventory_slot(source_slot)) {
                    selected_inventory_slot_ = -1;
                } else if (inventory_.equip_backpack_from_slot(source_slot)) {
                    stage2_audio_.play_backpack_zip();
                    selected_inventory_slot_ = -1;
                }
            } else if (drag_source_slot_ >= 0 && drag_target_equipment_slot_ == 6) {
                if (inventory_.equip_satchel_from_slot(
                        static_cast<std::size_t>(drag_source_slot_)))
                    selected_inventory_slot_ = -1;
            } else if (drag_source_slot_ >= 0 &&
                       drag_target_equipment_slot_ == 8) {
                // MP Drop_pistol is independent of the source rifle/melee slots.
                // Accept only the exact handgun IDs from root mp_kit.js.
                if(try_attach_from_inventory(static_cast<std::size_t>(drag_source_slot_),true) ||
                   try_reload_from_inventory(static_cast<std::size_t>(drag_source_slot_),true)){
                    selected_inventory_slot_=-1;
                }else if(!reload_timeline_.busy() &&
                         equipment_.equip_quick_pistol_from_inventory(
                        inventory_,static_cast<std::size_t>(drag_source_slot_))){
                    selected_inventory_slot_=-1;
                    active_quick_pistol_=true;
                    stage2_audio_.play_equipment_drop();
                }
            } else if (drag_source_slot_ >= 0 && drag_target_equipment_slot_ >= 0) {
                const auto source_slot = static_cast<std::size_t>(drag_source_slot_);
                const auto target = gear_slot_for_card(drag_target_equipment_slot_);
                const auto* incoming=inventory_.slot(source_slot);
                const bool mask_locked =
                    (target==minidayz::items::EquipmentSlot::head &&
                     incoming && headgear_pickup_locked(incoming->item_id)) ||
                    (target==minidayz::items::EquipmentSlot::underlayer &&
                     incoming &&
                     minidayz::items::source_inner_headgear(incoming->item_id) &&
                     !minidayz::world_source::source_contamination_mask_equip_allowed(
                         source_player_var7()));
                bool changed = target==minidayz::items::EquipmentSlot::weapon &&
                    (try_attach_from_inventory(source_slot,false) || try_reload_from_inventory(source_slot,false));
                if(!changed && !mask_locked && !(reload_timeline_.busy() &&
                                target==minidayz::items::EquipmentSlot::weapon))
                    changed=equipment_.equip_from_inventory(
                        inventory_,source_slot,target);
                if (!changed && !mask_locked) {
                    minidayz::items::SourceRepairTarget repair_target{};
                    bool repairable = true;
                    switch (target) {
                    case minidayz::items::EquipmentSlot::head: {
                        const auto* material = inventory_.slot(source_slot);
                        std::uint8_t gain = 0;
                        repair_target =
                            material && minidayz::items::source_item_repair_gain(
                                material->item_id,
                                minidayz::items::SourceRepairTarget::helmet, gain)
                            ? minidayz::items::SourceRepairTarget::helmet
                            : minidayz::items::SourceRepairTarget::helmet_lite;
                        break;
                    }
                    case minidayz::items::EquipmentSlot::outerwear:
                        repair_target = minidayz::items::SourceRepairTarget::outerwear;
                        break;
                    case minidayz::items::EquipmentSlot::vest:
                        repair_target = minidayz::items::SourceRepairTarget::vest;
                        break;
                    case minidayz::items::EquipmentSlot::pants:
                        repair_target = minidayz::items::SourceRepairTarget::pants;
                        break;
                    case minidayz::items::EquipmentSlot::weapon:
                        // Gun Cleaning Kit 36 only; other materials fall through
                        // to the equip/attach attempts above and change nothing.
                        repair_target = minidayz::items::SourceRepairTarget::firearm;
                        break;
                    case minidayz::items::EquipmentSlot::hands:
                        // Whetstone 110 only, on the held melee item.
                        repair_target = minidayz::items::SourceRepairTarget::melee;
                        break;
                    default:
                        repairable = false;
                        break;
                    }
                    if (repairable)
                        changed = equipment_.repair_from_inventory(
                            inventory_, source_slot, repair_target);
                }
                if (changed){
                    selected_inventory_slot_ = -1;
                    if(drag_target_equipment_slot_==4 ||
                       drag_target_equipment_slot_==7){
                        active_held_slot_=target;
                        active_quick_pistol_=false;
                    }
                }
            } else if (drag_source_slot_ >= 0 && drag_target_slot_ >= 0 &&
                       drag_target_slot_ != drag_source_slot_) {
                const auto from = static_cast<std::size_t>(drag_source_slot_);
                const auto to = static_cast<std::size_t>(drag_target_slot_);
                const auto* source = inventory_.slot(from);
                const auto* target = inventory_.slot(to);
                if (open_combine_popup(drag_source_slot_, drag_target_slot_)) {
                    // Original drag-combine opens the source submenu action
                    // and keeps both items in place until it is chosen.
                    selected_inventory_slot_ = -1;
                    selected_equipment_slot_ = -1;
                } else {
                    const bool packing = source && target &&
                        minidayz::items::can_pack_ammo_type(source->item_id, target->item_id);
                    if (packing ? minidayz::items::pack_ammo_into_box(inventory_, from, to)
                                : inventory_.move(from, to))
                        selected_inventory_slot_ = drag_target_slot_;
                }
            } else if (drag_source_slot_ >= 0 && drag_moved_ &&
                       drag_target_slot_ < 0 &&
                       drag_target_equipment_slot_ < 0 &&
                       minidayz::items::ui::inventory_drop_zone(
                           input.touch.px, input.touch.py)) {
                // The original mobile inventory drops a dragged stack when it
                // leaves the item grid. Drop at the survivor, like the L key.
                const auto source = static_cast<std::size_t>(drag_source_slot_);
                const auto* item = inventory_.slot(source);
                const std::uint16_t item_id = item ? item->item_id : 0;
                const bool dropped_special=item &&
                    step4b_drop_special_item(source,item->count);
                if (dropped_special || ground_loot_.drop_from_inventory(
                        inventory_, source, 0, player_.state().x,
                        player_.state().y)) {
                    play_original_drop_audio(item_id);
                    selected_inventory_slot_ = -1;
                }
            }
            // A stationary tap only selects the item. Consumption requires
            // an explicit submenu row (or the existing physical shortcut).
            tap_was_selected_ = false;
            drag_moved_=false;
            drag_source_slot_ = -1;
            drag_equipped_source_slot_ = -1;
            drag_target_slot_ = -1;
            drag_target_equipment_slot_ = -1;
        }
        touch_down_ = input.touching;
        // A backpack can shrink the inventory back to its 15-slot base. Keep
        // the visible page and selection inside the new capacity immediately.
        const std::size_t valid_page_count = storage_open_
            ?std::max<std::size_t>(1,(inventory_.capacity()+kInventoryPageSize-1)/kInventoryPageSize)
            :inventory_bag_pages().count;
        if (inventory_page_ >= valid_page_count)
            inventory_page_ = valid_page_count - 1;
        if (selected_inventory_slot_ >= static_cast<int>(inventory_.capacity()))
            selected_inventory_slot_ = -1;
        if (drag_source_slot_ >= static_cast<int>(inventory_.capacity())) {
            drag_source_slot_ = -1;
            drag_target_slot_ = -1;
            drag_target_equipment_slot_ = -1;
        }
        if (crafting_feedback_ != CraftFeedback::none &&
            crafting_feedback_ != CraftFeedback::pending) {
            crafting_feedback_elapsed_ += std::max(0.0f, dt);
            if (crafting_feedback_elapsed_ >= 2.5f) {
                crafting_feedback_ = CraftFeedback::none;
                crafting_feedback_elapsed_ = 0.0f;
            }
        }
        // Original Construct Timer_ALL advances once per 1.5 seconds,
        // toggling the day/night source cold branch at its real boundary.
        const auto before_twilight=day_night_.snapshot();
        (void)day_night_.update(std::max(0.0f, dt));
        const auto after_twilight=day_night_.snapshot();
        // Timer ticker 2114731591979627/436554923290527 increments
        // Day_survived when Timer_ALL passes 1440 and resets it to 0.
        if(after_twilight.timer_all<before_twilight.timer_all)
            ++source_day_survived_;
        // Weekly Blood Bath event perk_xieyue: 744639604461086/485413767876191.
        source_blood_bath_.tick(source_world_rule_xgzz_,
            after_twilight.timer_all,source_day_survived_);
        update_source_gate_batteries();
        twilight_fade_.advance(before_twilight,after_twilight,std::max(0.0f,dt));
        stage2_audio_.set_environment_ambience(
                    !day_night_.day_mode(),world_level_==4);
        // Original Rain_speed=360s is armed in Start events 8520771380755414.
        // CurrentLevel=0 sets rains_level=2; single-player is never inRaid.
        // choose(1,2,3,4)>1 starts rain; a later timer tick stops it.
        std::uint8_t rain_choice=1;
        const float rain_dt=std::clamp(dt,0.0f,1.0f);
        if (rain_timer_.snapshot().elapsed_seconds + rain_dt >=
            minidayz::items::SourceRainTimer::kOriginalRainSeconds) {
            const auto firing=rain_timer_.snapshot().timer_firings;
            std::mt19937 rng(world_seed_ ^ (0x9e3779b9u + firing));
            rain_choice=static_cast<std::uint8_t>(1u+(rng()%4u));
        }
        // The root Start events source starts the Check_loot timer with
        // LOOT_RESPAWN_TIME=1480s, separately from 360s Rain.
        // An actual Global_respawn dispatch additionally requires original
        // Map layout, onBridge, marker and per-location event ancestry.
        // The native timer is persisted but never bypasses those guards.
        if (loot_timer_.advance(rain_dt) && world_ready_) {
            // Original Check_loot -> Global_respawn -> Trigger_spawn(UID)
            // only targets source category 15 Map markers away from player.
            // Do not invent markers when the original location loader has
            // not produced any valid in-world marker instances.
            const auto firing = loot_timer_.snapshot().firings;
            std::mt19937 rng(world_seed_ ^ (0x6c6f6f74u + firing));
            minidayz::items::OriginalTimedLootContext context{};
            context.player_x = player_.state().x;
            context.player_y = player_.state().y;
            context.on_map_layout = true;
            context.on_bridge = false; // Map preview cannot enter Bridge layout.
            context.check_loot_timer_fired = true;
            context.seed_pubg = 0; // Original normal single-player source branch.
            context.farmer_level=perks_.level(minidayz::items::SourcePerk::farmer);
            for (std::size_t i = 0; i < world_.placement_count(); ++i) {
                const auto* placement = world_.placement(i);
                if (!placement || placement->object != 218 ||
                    (world_.source_active_location_events() &&
                     (placement->source_initial_loot_consumed || !world_.source_placement_active(*placement))) ||
                    !world_.bounds().contains({placement->x, placement->y}))
                    continue;
                std::uint16_t category = 0;
                // Editor-authored source markers keep their original UID.
                // Runtime-created marker 218 has no editor UID; the
                // original location event sets its instance variable 0.
                // Use that actual source category instead of dropping every
                // generated marker (which disabled loot across most towns).
                if (!minidayz::items::source_world_loot_category(
                        placement->object, placement->source_uid,
                        placement->source_loot_category, category))
                    continue;
                minidayz::items::OriginalTimedLootMarker marker{};
                marker.x = placement->x;
                marker.y = placement->y;
                marker.category = category;
                // The authored Map marker is exact source object 218, not
                // source family 995; unknown generated markers are rejected.
                const auto eligibility=rng();
                const auto choice=rng();
                (void)minidayz::items::source_timed_loot_respawn(
                    ground_loot_, marker, context, eligibility, choice, &rng);
            }
        }
        const bool was_raining=rain_timer_.active();
        (void)rain_timer_.update(rain_dt,kSourceDefaultRainsLevel,false,rain_choice);
        if (was_raining != rain_timer_.active()) {
            source_temperature_initialized_=false;
            if (rain_timer_.active()) stage2_audio_.start_rain_loop(world_level_==4);
            else stage2_audio_.stop_rain_loop();
        }
        const float current_source_warmth = equipment_.temperature_offset();
        const float accessory_warmth=minidayz::items::source_accessory_temperature_bonus(
            equipment_.equipped(minidayz::items::EquipmentSlot::underlayer),
            source_survival_.accessory(0).item,source_survival_.accessory(1).item);
        const auto snowborn_level =
            perks_.level(minidayz::items::SourcePerk::snowborn);
        bool indoors=false;
        float shelter_warmth=0.0f;
        const minidayz::WorldPoint weather_position{player_.state().x,player_.state().y};
        for(const auto index:source_house_wall_indices_){
            const auto* zone=world_.placement(index);
            if(zone && world_.source_placement_active(*zone) &&
               minidayz::world_source::source_player_base_overlaps_wall(*zone,weather_position)){
                indoors=true;
                shelter_warmth=static_cast<float>(zone->source_variable_0);
                break;
            }
        }
        const float shelter_bonus=minidayz::items::source_shelter_temperature_bonus(
            shelter_warmth,perks_.level(minidayz::items::SourcePerk::sweethome));
        const auto cold_phase=minidayz::items::source_live_cold_phase(
            day_night_.day_mode(),rain_timer_.active(),indoors);
        // Root 8838836092073945: the rain write needs an equipped
        // outerwear reference. Its raincoat condition 234310739316688 /
        // 586957702978422 checks item 353 and var6 > 0. A valid raincoat
        // skips the write; every other equipment state writes Rain_cold
        // (snowborn > 0) or Rain_cold / 2 (snowborn == 0).
        const auto outerwear_item=
            equipment_.equipped(minidayz::items::EquipmentSlot::outerwear);
        constexpr auto outerwear_index=static_cast<unsigned>(
            minidayz::items::EquipmentSlot::outerwear);
        const int outerwear_condition=
            equipment_.snapshot().conditions[outerwear_index]*100-
            equipment_.fraction_snapshot().fractional_loss[outerwear_index];
        const bool raincoat=minidayz::items::source_raincoat_condition(
            outerwear_item,outerwear_condition);
        const auto rain_branch=minidayz::items::source_rain_cold_branch(
            raincoat,snowborn_level>0);
        // Root Update_Stats 5813304876873385: overlapping active object 284
        // writes Player_temperature = 15. The wall-346 write is later in
        // the source tree, so an indoor shelter keeps its own value.
        const bool fire_warmth=!indoors && source_player_near_fire(
            weather_position);
        if (!source_temperature_initialized_ ||
            current_source_warmth != last_source_warmth_ ||
            accessory_warmth != last_source_accessory_warmth_ ||
            snowborn_level != last_source_snowborn_level_ ||
            indoors != last_source_weather_indoors_ ||
            shelter_bonus != last_source_shelter_bonus_ ||
            raincoat != last_source_rain_coat_ ||
            fire_warmth != last_source_fire_warmth_ ||
            day_night_.day_mode() != last_source_day_mode_) {
            const bool no_source_rain_write=
                !fire_warmth &&
                cold_phase==minidayz::items::SourceColdPhase::rain &&
                rain_branch==minidayz::items::SourceRainColdBranch::none;
            float source_temperature = 0.0f;
            bool wrote_temperature=false;
            if (fire_warmth) {
                source_temperature=minidayz::items::source_fire_temperature();
                if (snowborn_level>=2) source_temperature+=2.0f;
                wrote_temperature=true;
            } else if (!no_source_rain_write &&
                minidayz::items::source_weather_temperature_with_snowborn(
                    selected_difficulty_,cold_phase,current_source_warmth,
                    rain_branch,snowborn_level, source_temperature)) {
                wrote_temperature=true;
            }
            if (wrote_temperature)
                source_weather_exposure_ = source_temperature + accessory_warmth + shelter_bonus;
            last_source_warmth_ = current_source_warmth;
            last_source_accessory_warmth_ = accessory_warmth;
            last_source_snowborn_level_ = snowborn_level;
            last_source_weather_indoors_=indoors;
            last_source_rain_coat_=raincoat;
            last_source_fire_warmth_=fire_warmth;
            last_source_shelter_bonus_=shelter_bonus;
            last_source_day_mode_ = day_night_.day_mode();
            source_temperature_initialized_ = true;
        }
        const float old_x=player_.state().x, old_y=player_.state().y;
        // Construct Doors_auto is an overlap event; it must be allowed to
        // open a source-frame-0 doorway before the next player collision
        // sweep. Otherwise movement blocks at the door and the player can
        // never cross its "in" imagepoint. Each source door may change
        // frame at most once per update: opened and closed frames can
        // have DIFFERENT imagepoints. Never trigger both sounds in one tick.
        std::fill(source_door_changed_this_tick_.begin(),
                  source_door_changed_this_tick_.end(),0u);
        // Original open/close events both execute System Wait(0.01)
        // before changing door 349 frame. Complete those waits once per
        // game tick; original WAV dispatch follows the committed change.
        advance_source_door_waits(dt);
        advance_source_lockpick(dt);
        advance_source_furniture_wait(dt);
        advance_source_radiation_terminal(dt);
        advance_source_sleep_wait(dt);
        advance_source_bed_dismantle(dt);
        advance_source_flag_wait(dt);
        source_flag_cloth_elapsed_+=std::max(0.0f,dt);
        if(source_flag_cloth_elapsed_>=3000.0f)source_flag_cloth_elapsed_-=3000.0f;
        advance_source_bed_build(input,dt);
        // Native A adapts original mobile marker506 interactions, without
        // inventing full Construct touchscreen pathfinding. A selected item
        // retains its own independent inventory-use action above.
        if ((input.pressed & KEY_A) && !inventory_a && selected_inventory_slot_ < 0 &&
            !source_bed_build_.active && !source_lockpick_.active &&
            !source_flag_wait_.runtime_uid &&
            !source_pump_pending_.runtime_uid &&
            !request_source_gate_interaction() &&
            !request_source_manual_door() &&
            !request_source_car_trunk() &&
            !request_source_radiation_terminal())
            request_source_furniture();
        if ((input.pressed & KEY_X) && !inventory_x && selected_inventory_slot_ < 0 &&
            !source_bed_build_.active && !source_lockpick_.active &&
            !source_flag_wait_.runtime_uid &&
            !request_source_flag_interaction() &&
            !request_source_bed_dismantle() &&
            !source_pump_pending_.runtime_uid)
            chop_facing_tree();
        update_source_automatic_doors();
        if(source_bed_build_.active || source_lockpick_.active ||
           source_flag_wait_.runtime_uid ||
           source_pump_pending_.runtime_uid ||
           source_terminal_wait_.active || source_refuel_wait_>0.0f ||
           item_use_runtime_.using_item_animation() ||
           step4b_lock_seconds_>0.0f ||
           step4b_.fishing_timeline.player_var21)movement={};
        // Source PlayerBase193 AltMove MaxSpeed UID156884066447061.
        // Apply only the verified runtime modifiers currently provided by
        // their original event subsystems. Remaining original damage,
        // terrain and equipment modifiers are not silently fabricated.
        minidayz::stage1::SourcePlayerAltMoveModifiers speed_effects{};
        // Unity 3.0.2 Player stats boot events run after the runner events
        // and SET PlayerBase var3 to 5/10/15, so equipped boot speed
        // replaces the runner value; otherwise runner stays. Work Boots
        // (perk_xie==3) has no speed event.
        const auto boot_perk=minidayz::items::source_boot_perk_value(
            source_survival_.accessory(1).item);
        speed_effects.runner_bonus=minidayz::stage1::source_player_var3_speed(
            static_cast<float>(perks_.source_runner_speed_bonus()),boot_perk);
        // Original Player stats condition UID189013257553857 is
        // perk_regen > 1, not perk_regen > 0. The bonus activates only
        // on the second purchased Regen level (PlayerBase.var5=10).
        speed_effects.regen_bonus=minidayz::stage1::source_player_regen_speed_bonus(
            perks_.level(minidayz::items::SourcePerk::regen));
        // Unity 3.0.2 removes the PlayerBase var4 +15 Edrink speed write
        // (event 435941792839578). The timer stays, and its bonus is 0;
        // new spr_edrink/spr_stam state is not in the old base.
        source_energy_drink_.update(dt);
        // Root item 45 branch 674154730188204: 20s Timer mf. The expiry
        // event 447763850172505 sets health to 10 and clears perk_mf.
        if(source_adrenaline_.update(dt) && player_.state().alive){
            const float health=player_.state().health;
            if(health>minidayz::stage1::SourceAdrenaline::kSourceExpiryHealth)
                player_.apply_damage(health-minidayz::stage1::SourceAdrenaline::kSourceExpiryHealth);
            else if(health<minidayz::stage1::SourceAdrenaline::kSourceExpiryHealth)
                player_.heal(minidayz::stage1::SourceAdrenaline::kSourceExpiryHealth-health,
                             preview_rules_.max_health);
        }
        // Root item 710 expiry 2931530628810677 clears perk_ssxs and removes
        // the source icon t1189. It does not change health.
        if(source_stimulant_.update(dt))source_stimulant_.clear();
        advance_source_throwable(dt);
        source_survival_.check_isolation_gear(isolation_gear_ready());
        source_survival_.update(dt);
        speed_effects.energy_boost=source_energy_drink_.bonus();
        // Unity 3.0.2 player stats events 140825177422390 (perk_mf) and
        // 478728625906973 (perk_ssxs) add 0 to PlayerBase var3 speed. The
        // old source added 20; both speed bonuses are now removed.
        speed_effects.adrenaline_boost=source_adrenaline_.speed_bonus();
        speed_effects.stimulant_boost=source_stimulant_.speed_bonus();
        // Player stats event 944079452724415: perk_pilao==2 subtracts 10.
        speed_effects.fatigue_penalty=
            minidayz::items::source_fatigue_speed_penalty(source_fatigue_.level());
        update_wire_contacts(old_x,old_y,dt);
        speed_effects.damage_slowdown=wire_slowdown_.penalty();
        speed_effects.terrain_slowdown=source_terrain_movement_penalty(old_x,old_y);
        const float source_speed=
            minidayz::stage1::source_player_altmove_max_speed(speed_effects);
        preview_rules_.walk_speed=source_speed;
        preview_rules_.run_speed=source_speed;
        player_.update_movement(movement, dt, preview_rules_,
                                &WorldPreviewScene::blocked, this);
        const bool locations_changed=world_.update_source_location_reload(
            {player_.state().x,player_.state().y},dt);
        if(world_.source_active_location_events() &&
           (locations_changed || (source_location_creation_retry_ &&
             ground_loot_.count()<source_location_creation_retry_count_))){
            source_location_creation_retry_=!world_.execute_source_location_creation(ground_loot_,perks_.level(minidayz::items::SourcePerk::farmer));
            source_location_creation_retry_count_=ground_loot_.count();
        }
        if(locations_changed && world_.source_static_map_locations_lazy())
            rebuild_source_world_after_location_change();
        // Re-evaluate after movement for source-frame-1 closing transitions
        // and newly reached door triggers. The frame guard prevents double
        // sounds when both checks observe the same state.
        update_source_automatic_doors();
        update_source_house_roofs(dt);
        update_source_furniture_bed_frame();
        update_source_interior_containers(dt);
        update_source_compass(std::max(0.0f,dt));
        source_furniture_feedback_seconds_=
            std::max(0.0f,source_furniture_feedback_seconds_-std::max(0.0f,dt));
        // Play the original material-specific WAV only after moving.
        const float dx=player_.state().x-old_x;
        const float dy=player_.state().y-old_y;
        const float walked=std::hypot(dx,dy);
        if (walked>0.001f && std::isfinite(walked)) {
            // Game_events original AltMove footstep branches use the
            // Construct Every 0.25 seconds condition, not a guessed
            // number of movement pixels between samples.
            constexpr float kSourceFootstepSeconds=0.25f;
            footstep_elapsed_+=std::max(0.0f,dt);
            if (footstep_elapsed_>=kSourceFootstepSeconds) {
                footstep_elapsed_=std::fmod(
                    footstep_elapsed_,kSourceFootstepSeconds);
                play_source_footsteps(player_.state().x,player_.state().y);
            }
        } else {
            footstep_elapsed_=0.0f;
        }
        // Exact original Player stats -> States five-second event
        // (UID 2665582317889917). This world preview has no original
        // tutorial UI, so Tutor_hint_* guards remain zero while playing.
        const bool contamination_contact=source_player_in_contamination();
        const bool contamination_mask=source_player_has_contamination_mask();
        const auto pox_protection=source_pox_protection_gear();
        const bool pox_gas_protected=pox_protection.fanghua ||
            pox_protection.fangfushe;
        const bool source_pox_in=source_pox_clouds_.contains(
            player_.state().x,player_.state().y);
        const bool in_source_bunker_zone=
            minidayz::items::SourceSurvivalState::source_bunker_radiation_zone_x(
                player_.state().x,world_.source_map_rules().map_cx);
        source_body_tick_elapsed_ += std::max(0.0f, dt);
        while (source_body_tick_elapsed_ >= 5.0f) {
            source_body_tick_elapsed_ -= 5.0f;
            if(source_survival_.ordinary_needs_drain())
                player_.apply_source_needs_tick(preview_rules_,
                    perks_.level(minidayz::items::SourcePerk::camel)>0,
                    perks_.level(minidayz::items::SourcePerk::hamster)>0);
            (void)player_.apply_source_body_temperature_tick(
                source_weather_exposure_);
            source_survival_.five_second_tick(player_,preview_rules_,
                selected_difficulty_,perks_,world_.source_random(),false,
                contamination_mask || pox_gas_protected,
                pox_protection.fangfushe);
            // Player stats event 532637285043609: while perk_mf is set, add
            // 100 to health. The source applies it on this stats cadence.
            if(source_adrenaline_.active())
                player_.heal(source_adrenaline_.stats_health_bonus(),
                             preview_rules_.max_health);
            // States 5s child 8897624313706231 calls Update_Stats, which
            // overwrites the hit Grayscale 50 with the low-health value.
            source_screen_effects_.update_stats();
        }
        // Original mask filter wear runs before the one-second exposure
        // event and after the five-second States event. Preserve the
        // existing frame's protection flag until the next update.
        if(source_survival_.consume_contamination_mask_wear(contamination_mask))
            (void)equipment_.set_source_mask_filter_charge(
                std::max(0,equipment_.source_mask_filter_charge()-10));
        // Player stats 1027235222418626 and 708791611740826/683836144144955
        // reset exposure after States and filter wear, before Every(1).
        // Both leaving the sprite and remaining inside it but beyond 800
        // clear perk_wuran; they are separate original event branches.
        if(!contamination_contact && !source_pox_in)source_survival_.clear_contamination();
        // Original independent Every(1) event 682069609915818 is
        // below the five-second States block. The tutorial guards are
        // inactive during the native single-player world.
        if(player_.state().bleeding!=1.0f)source_bleed_flash_started_=false;
        source_bleeding_decals_.update(dt);
        source_bleeding_tick_elapsed_+=std::max(0.0f,dt);
        while(source_bleeding_tick_elapsed_>=1.0f){
            source_bleeding_tick_elapsed_-=1.0f;
            source_bleed_flash_started_=player_.state().alive && player_.state().bleeding==1.0f;
            if(source_bleed_flash_started_){
                const auto frame_draw=world_.source_random()();
                const auto angle_draw=world_.source_random()();
                const auto& player=player_.state();
                source_bleeding_decals_.spawn(player.x,player.y,frame_draw,angle_draw,
                    source_bleeding_tick_elapsed_);
            }
            player_.apply_source_bleeding_tick(
                perks_.level(minidayz::items::SourcePerk::metabolism));
            if(contamination_contact || source_pox_in)
                source_survival_.contamination_tick(player_,preview_rules_,
                    contamination_mask || pox_gas_protected);
            // Every(1) 6954302895239200 adds one to perk_fushe when pox_in;
            // 9150695052054836 adds one when x >= map_cx; reset requires
            // x < map_cx and pox_in==0. Child 8629446436883297 sets var22
            // (bleeding) when fangfushe==0, fanghua==0 and var22==0.
            source_survival_.bunker_radiation_tick(player_,preview_rules_,
                source_pox_in,in_source_bunker_zone,pox_protection.fangfushe);
            if(source_pox_in && player_.state().alive &&
               !pox_protection.fanghua && !pox_protection.fangfushe &&
               player_.state().bleeding==0.0f){
                player_.set_bleeding(1.0f,preview_rules_.max_bleeding);
                source_screen_effects_.update_stats();
            }
            // Every(1) 181560650749432: cloud 1444 damages animals and
            // survivors inside 115 px by 4. Zombies/infected are immune.
            for(std::size_t ci=0;ci<source_pox_clouds_.size();++ci){
                const auto& cloud=source_pox_clouds_.at(ci);
                if(!cloud.active)continue;
                for(std::size_t i=0;i<npcs_.count();++i){
                    const auto* npc=npcs_.actor(i);
                    if(!npc || !npc->alive ||
                       !cloud.contains(npc->x,npc->y))continue;
                    if(!minidayz::items::SourcePoxCloud::damages_actor(
                           npc->animal,npc->survivor))continue;
                    npcs_.damage(i,
                        minidayz::items::SourcePoxCloud::kDamage,
                        source_byt_hp_);
                }
            }
        }
        source_survival_.update_wound(dt,player_);
        if(reload_timeline_.busy()){
            const auto weapon=reload_timeline_.quick()?equipment_.quick_pistol():
                equipment_.equipped(minidayz::items::EquipmentSlot::weapon);
            if(weapon!=reload_timeline_.weapon() || !player_.state().alive)
                reload_timeline_.clear();
            else reload_timeline_.update(dt,
                [this](unsigned family,unsigned step){emit_reload_cue(family,step);});
        }
        smoke_age_=std::min(1.2f,smoke_age_+std::max(0.0f,dt));
        source_campfires_.update(dt);
        step4b_update(dt);
        const auto pending_medical=item_use_runtime_.snapshot().pending_medical_item_id;
        item_use_runtime_.update(dt, player_,
            &WorldPreviewScene::award_source_experience, &perks_,
            &WorldPreviewScene::complete_source_consumption,this);
        stage2_audio_.set_campfire_loop(source_campfires_.any_lit());
        if(pending_medical==46 && !item_use_runtime_.busy() && player_.state().alive)
            source_survival_.complete_item(46,false);
        source_survival_.update_wound(0.0f,player_); // medical completion cancels Bleed
        if (npc_ready_) {
            // Zed_check proximity spawn gate and decoded marker/bandit/
            // airfield spawn types for object 216.
            (void)npcs_.update_source_markers(world_,
                player_.state().x, player_.state().y);
            minidayz::NpcDeathEvent npc_death{};
            while (npcs_.pop_death(npc_death)) {
                // Decoded kill credit: XP is 8 for every zombie that is not
                // source type 21 (type 21 is the chicken animal row here).
                if (!npc_death.animal && !npc_death.survivor)
                    (void)perks_.award_experience(
                        minidayz::stage1::source_npc_death_xp(
                            npc_death.spawn_type));
            }
            // Step 6: original Map walker intelligence (controller 256).
            npcs_.update_original_ai(dt, player_.state().x, player_.state().y,
                &WorldPreviewScene::blocked, this, make_npc_ai_context(true));
        }
        source_combat_update(input,dt);
        // The old 2-second synchronous world journal + survivor write
        // blocked this input/update thread during movement. Retain a due
        // checkpoint until the player is genuinely idle. Use raw intent
        // too, so walking against a tree does not count as idle.
        const auto intent=read_player_movement(input);
        const bool controls_active=
            std::hypot(intent.move_x,intent.move_y)>0.001f ||
            walked>0.001f || input.touching || input.held!=0 ||
            input.pressed!=0 || input.released!=0;
        if(autosave_.update(dt,controls_active)){
            if(write_scene_save())has_saved_game_=true;
            else autosave_.request_retry();
        }
    }

    void draw_original_minimap(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::map_overlay;
        renderer.reset_camera();
        const auto& grid=world_.grid();
        renderer.draw_solid_rect(0,0,400,240,C2D_Color32(24,25,22,255),0.01f);
        if (grid.width() && grid.height()) {
            // The map is shown on the top 400x240 screen. Fit the full
            // 33 x 16 source Array so every location is visible at once.
            // The old 10 x 7 window at 30 px cells looked giant and hid
            // most of the world.
            const int columns=static_cast<int>(grid.height());
            const int rows=static_cast<int>(grid.width());
            constexpr float kMapWidth=396.0f;
            constexpr float kMapAreaTop=18.0f;
            constexpr float kMapAreaHeight=194.0f;
            const float tile=std::min(kMapWidth/static_cast<float>(columns),
                                      kMapAreaHeight/static_cast<float>(rows));
            const float map_w=columns*tile;
            const float map_h=rows*tile;
            const float left=std::floor((400.0f-map_w)*0.5f);
            const float top=kMapAreaTop+
                std::floor((kMapAreaHeight-map_h)*0.5f);
            renderer.draw_solid_rect(left-2,top-2,map_w+4,map_h+4,
                                     C2D_Color32(12,12,10,255),0.10f);
            // The source map tiles are transparent with dark road and
            // location details, so they need a light surface on the 3DS.
            renderer.draw_solid_rect(left,top,map_w,map_h,
                                     C2D_Color32(174,160,130,255),0.12f);
            for(std::size_t i=0;i<world_.map_marker_count();++i) {
                const auto* marker=world_.map_marker(i);
                if(!marker || !original_minimap_marker_is_visible(*marker)) continue;
                if(marker->cell_x<0 || marker->cell_y<0 ||
                   marker->cell_x>=rows || marker->cell_y>=columns) continue;
                const auto frame=original_minimap_frame(grid,*marker);
                (void)renderer.draw_source_sprite_fitted(kOriginalMinimapSprite,
                    kOriginalMinimapAnimation,frame,
                    left+marker->cell_y*tile,
                    top+marker->cell_x*tile,tile,tile,0.35f);
            }
            // Original t631 position event: (world X-700, world Y-320)/51
            // at 20 source pixels per tile, so one projected tile is 1020 units.
            const auto& survivor=player_.state();
            const auto stride=minidayz::world_source::kMapgenStride;
            const float marker_x=left+
                ((survivor.x-minidayz::world_source::kMapgenStartX)/stride)*tile;
            const float marker_y=top+
                ((survivor.y-minidayz::world_source::kMapgenStartY)/stride)*tile;
            if(step4b_.map_pin_set && source_map_reveal_.pin_689_spawned){
                const float pin_x=left+
                    ((step4b_.map_pin_x-minidayz::world_source::kMapgenStartX)/stride)*tile;
                const float pin_y=top+
                    ((step4b_.map_pin_y-minidayz::world_source::kMapgenStartY)/stride)*tile;
                if(pin_x>=left && pin_x<left+map_w &&
                   pin_y>=top && pin_y<top+map_h)
                    (void)renderer.draw_source_sprite_fitted(689,0,
                        source_map_reveal_.pin_689_frame,
                        pin_x-tile*0.5f,pin_y-tile*0.5f,tile,tile,0.60f);
            }
            if (marker_x>=left && marker_x<left+map_w &&
                marker_y>=top && marker_y<top+map_h) {
                (void)renderer.draw_source_sprite_fitted(631,0,0,
                    marker_x-tile*0.5f,marker_y-tile*0.5f,tile,tile,0.68f);
                // The red cross needs a dark edge, because the source map
                // tiles are dark on light ground and light road details.
                const auto edge=C2D_Color32(16,14,12,255);
                const auto red=C2D_Color32(232,46,36,255);
                renderer.draw_solid_rect(marker_x-9.0f,marker_y-2.0f,18.0f,4.0f,edge,0.80f);
                renderer.draw_solid_rect(marker_x-2.0f,marker_y-9.0f,4.0f,18.0f,edge,0.80f);
                renderer.draw_solid_rect(marker_x-8.0f,marker_y-1.0f,16.0f,2.0f,red,0.84f);
                renderer.draw_solid_rect(marker_x-1.0f,marker_y-8.0f,2.0f,16.0f,red,0.84f);
            }
        }
        renderer.draw_text("Y  CLOSE",157,222,0.37f);
    }

    void render_bottom(minidayz::Renderer& renderer) noexcept override {
#ifdef MINIDAYZ_ITEM_TEST
        if (item_test_console_.is_open()) {
            item_test_console_.render(renderer);
            return;
        }
#endif
        if (loading_world_) {
            renderer.draw_solid_rect(0.0f, 0.0f, 320.0f, 240.0f,
                                     C2D_Color32(20, 25, 23, 255),0.01f);
            (void)renderer.draw_menu_art(2, 0.0f, 0.0f, 320.0f, 240.0f, 0.05f);
            renderer.draw_text("GENERATING WORLD", 45.0f, 52.0f, 0.52f);
            static constexpr const char* steps[] = {
                "GENERATING GRID AND ROADS", "BUILDING MAP MARKERS",
                "GENERATING LOCATION PROPOSALS", "CRASHES AND BUNKERS",
                "VEHICLES AND LOCATION LOADING", "FINALIZING WORLD"
            };
            const auto* destination = travel_.destination();
            const auto phase = destination ? destination->generation_phase()
                                           : world_.generation_phase();
            // Generation phases start at 1; phase 1 generates the road grid.
            const auto step = phase > 0 && phase <= 6 ? phase - 1 : 0;
            renderer.draw_text(steps[step], 26.0f, 112.0f, 0.32f);
            renderer.draw_solid_rect(24.0f, 169.0f, 272.0f, 16.0f,
                                     C2D_Color32(20, 28, 23, 255));
            renderer.draw_solid_rect(27.0f, 172.0f,
                266.0f * static_cast<float>(phase) / 6.0f, 10.0f,
                C2D_Color32(121, 156, 93, 255));
            renderer.draw_text("PLEASE KEEP THE GAME OPEN", 41.0f, 206.0f, 0.28f);
            return;
        }
        if (bridge_crossing_.active() && !paused_ && !menu_active_) {
            renderer.reset_camera();
            renderer.draw_solid_rect(0,0,320,240,C2D_Color32(22,32,35,255));
            const auto area=bridge_crossing_.area();
            if (area!=minidayz::Passage::bridge) {
                renderer.draw_text(area==minidayz::Passage::bunker ? "BUNKER" : "FINAL STAND",
                    88,46,0.45f);
                const auto* cache=near_passage_equipment_cache();
                renderer.draw_text(cache ? "A: OPEN EQUIPMENT CACHE" :
                    bridge_crossing_.at_exit() ? passage_exit_prompt() :
                    "FOLLOW THE PASSAGE",40,105,0.30f);
                if (passage_cache_feedback_)
                    renderer.draw_text(passage_cache_feedback_,24,136,0.26f);
                renderer.draw_text("X: STRIKE   B: RETURN",51,175,0.31f);
                return;
            }
            renderer.draw_text("BRIDGE CROSSING",74,46,0.45f);
            if (bridge_crossing_.at_exit()) {
                renderer.draw_text(travel_failed_ ? "A: RETRY TRAVEL" :
                    "A: TRAVEL TO NEXT ISLAND",48,105,0.34f);
            } else {
                renderer.draw_text("WALK TO THE FAR END",59,105,0.34f);
            }
            renderer.draw_text("X: STRIKE   B: RETURN",51,175,0.31f);
            return;
        }
        if (menu_active_) {
            renderer.reset_camera();
            renderer.draw_solid_rect(0.0f,0.0f,320.0f,240.0f,
                C2D_Color32(22,26,24,255),0.01f);
            (void)renderer.draw_menu_art(2,0.0f,0.0f,320.0f,240.0f,0.05f);
            renderer.draw_solid_rect(0.0f,0.0f,320.0f,240.0f,
                C2D_Color32(12,15,13,160),0.16f);
            // Reuse original menu subpage artwork wherever available.
            // Original PNG names resolve through the committed source atlas.
            if(menu_page_==minidayz::menu::BootPage::achievements ||
               menu_page_==minidayz::menu::BootPage::unlocks){
                (void)renderer.draw_original_image(
                    "menu_achieves_bg-sheet0.png",
                    0.0f,23.0f,320.0f,189.0f,0.19f);
            }else if(menu_page_==minidayz::menu::BootPage::options){
                (void)renderer.draw_original_image(
                    "options_menu-sheet0.png",
                    // Original Construct source sprite is 128x211.
                    // Preserve its aspect instead of stretching it 294x150.
                    96.0f,24.0f,128.0f,211.0f,0.19f);
            }
            const auto wood=[&](const minidayz::menu::TouchBounds& box,
                                bool selected,bool enabled) noexcept {
                renderer.draw_solid_rect(box.x(),box.y(),
                    box.width(),box.height(),enabled
                    ?C2D_Color32(74,54,37,255)
                    :C2D_Color32(44,43,40,255),0.48f);
                (void)renderer.draw_menu_art(1,box.x(),box.y(),
                    box.width(),box.height(),0.75f);
                if(selected){
                    const auto gold=C2D_Color32(216,181,98,255);
                    renderer.draw_solid_rect(box.x(),box.y(),
                        box.width(),2.0f,gold,0.84f);
                    renderer.draw_solid_rect(box.x(),box.y()+box.height()-2.0f,
                        box.width(),2.0f,gold,0.84f);
                }
                if(!enabled)
                    renderer.draw_solid_rect(box.x(),box.y(),
                        box.width(),box.height(),
                        C2D_Color32(13,17,17,160),0.85f);
            };
            const auto back=[&]()noexcept {
                wood(minidayz::menu::kSubpageBack,false,true);
                renderer.draw_text("B / TOUCH : BACK",91.0f,219.0f,0.36f);
            };
            using minidayz::menu::BootPage;
            const auto render_source_list=[&](
                const minidayz::menu::SourceMenuRecord* records,
                std::size_t total,const char* title) noexcept {
                renderer.draw_text(title,88.0f,10.0f,0.47f);
                if(menu_list_index_>=total)return;
                if(menu_detail_open_){
                    // Every original description can now be read in full
                    // instead of the previous two-line truncation.
                    const auto& record=records[menu_list_index_];
                    char heading[54]{};
                    std::snprintf(heading,sizeof(heading),"%.42s",record.name);
                    renderer.draw_text(heading,17.0f,34.0f,0.35f);
                    const char* cursor=record.description;
                    std::size_t wrapped_line=0;
                    int displayed=0;
                    while(*cursor && wrapped_line<menu_detail_scroll_+8){
                        while(*cursor==' '||*cursor=='\n'||*cursor=='\r')
                            ++cursor;
                        if(!*cursor)break;
                        char line[46]{};
                        std::size_t count=0,break_at=0;
                        while(cursor[count] && cursor[count]!='\n' &&
                              cursor[count]!='\r' && count<43){
                            if(cursor[count]==' ')break_at=count;
                            ++count;
                        }
                        if(count==43 && cursor[count] && break_at>0)
                            count=break_at;
                        if(count==0){++cursor;continue;}
                        std::memcpy(line,cursor,count);
                        line[count]=0;
                        if(wrapped_line>=menu_detail_scroll_ && displayed<8){
                            renderer.draw_text(line,14.0f,
                                61.0f+displayed*17.0f,0.28f);
                            ++displayed;
                        }
                        cursor+=count;
                        ++wrapped_line;
                    }
                    renderer.draw_text("UP/DOWN : SCROLL   A : LIST",
                        47.0f,199.0f,0.25f);
                    return;
                }
                const std::size_t offset=(menu_list_index_/4)*4;
                for(std::size_t row=0;row<4;++row){
                    const auto index=offset+row;
                    if(index>=total)break;
                    const minidayz::menu::TouchBounds rect{
                        15,static_cast<int>(43+row*30),
                        305,static_cast<int>(71+row*30)};
                    wood(rect,index==menu_list_index_,true);
                    char name[65]{};
                    std::snprintf(name,sizeof(name),"%.45s",records[index].name);
                    renderer.draw_text(name,25.0f,rect.y()+6.0f,0.31f);
                }
                renderer.draw_text("A / TOUCH : VIEW REQUIREMENTS",
                    39.0f,180.0f,0.25f);
                char page[32]{};
                std::snprintf(page,sizeof(page),"%u / %u  L/R PAGE",
                    static_cast<unsigned>(menu_list_index_+1),
                    static_cast<unsigned>(total));
                renderer.draw_text(page,99.0f,199.0f,0.24f);
            };
            switch(menu_page_){
            case BootPage::main:{
                renderer.draw_text(minidayz::menu::kSourceUnityVersionLabel,
                    8.0f,10.0f,0.24f);
                renderer.draw_text("MINI DAYZ",116.0f,8.0f,0.49f);
                static constexpr float label_x[5]={
                    125.0f,125.0f,99.0f,134.0f,137.0f};
                for(std::size_t i=0;i<5;++i){
                    const bool available=i!=0||has_saved_game_;
                    wood(minidayz::menu::kMenuRows[i],
                        menu_selection_==static_cast<minidayz::menu::MenuEntry>(i),
                        available);
                    renderer.draw_text(
                        i==0&&!has_saved_game_?"NO SAVE":
                            minidayz::menu::kMainLabels[i],
                        i==0&&!has_saved_game_?132.0f:label_x[i],
                        minidayz::menu::kMenuRows[i].y()+8.0f,0.39f);
                }
                wood(minidayz::menu::kCharacterButton,false,true);
                wood(minidayz::menu::kMultiplayerButton,false,true);
                renderer.draw_text("X  CHARACTER",31.0f,218.0f,0.31f);
                renderer.draw_text("Y  MULTIPLAYER",178.0f,218.0f,0.27f);
                break;
            }
            case BootPage::character:{
                renderer.draw_text("CHOOSE SURVIVOR",75.0f,13.0f,0.58f);
                renderer.draw_solid_rect(39.0f,46.0f,242.0f,91.0f,
                    C2D_Color32(35,37,31,225),0.31f);
                char info[96]{};
                std::snprintf(info,sizeof(info),"SURVIVOR %u / %u",
                    static_cast<unsigned>(selected_skin_+1),
                    static_cast<unsigned>(minidayz::stage1::kOriginalPlayerSkinCount));
                renderer.draw_text(info,101.0f,53.0f,0.36f);
                // Show the actual ORIGINAL survivor art on the character
                // menu, rather than a text-only preview or fake silhouette.
                // The same source skin selection is used in the world renderer.
                const auto preview_skin=
                    minidayz::stage1::kOriginalPlayerSkins[selected_skin_].object;
                if(!renderer.draw_source_animation(preview_skin,"idle_down",0,
                        160.0f,104.0f,1.20f,1.20f,0.59f) &&
                   preview_skin!=minidayz::kSourcePlayerObject)
                    (void)renderer.draw_source_animation(
                        minidayz::kSourcePlayerObject,"idle_down",0,
                        160.0f,104.0f,1.20f,1.20f,0.59f);
                wood(minidayz::menu::kSkinPrevious,false,true);
                wood(minidayz::menu::kSkinNext,false,true);
                renderer.draw_text("< PREVIOUS",32.0f,163.0f,0.33f);
                renderer.draw_text("NEXT >",211.0f,163.0f,0.33f);
                back();
                break;
            }
            case BootPage::difficulty:{
                renderer.draw_text("SELECT DIFFICULTY",72.0f,18.0f,0.45f);
                renderer.draw_text("PICK A DIFFICULTY AND YOUR PERKS.",
                    61.0f,43.0f,0.24f);
                for(std::size_t i=0;i<3;++i){
                    wood(minidayz::menu::kDifficultyRows[i],
                        difficulty_index_==i,true);
                    renderer.draw_text(minidayz::menu::kDifficultyLabels[i],
                        i==1?125.0f:133.0f,
                        minidayz::menu::kDifficultyRows[i].y()+9.0f,0.41f);
                }
                renderer.draw_text("A / TOUCH : NEXT (WORLD RULES)",
                    36.0f,194.0f,0.28f);
                back();
                break;
            }
            case BootPage::world_rules:{
                renderer.draw_text("WORLD RULES",93.0f,14.0f,0.47f);
                const bool rule_value[2]={source_world_rule_wxnj_,
                                           source_world_rule_xgzz_};
                static constexpr const char* rule_name[2]={
                    "IMMORTAL","BLOOD BATH"};
                for(int i=0;i<2;++i){
                    wood(minidayz::menu::kWorldRuleRows[i],
                        world_rules_selection_==static_cast<std::size_t>(i),true);
                    char line[40]{};
                    std::snprintf(line,sizeof(line),"%s : %s",rule_name[i],
                        rule_value[i]?"ON":"OFF");
                    renderer.draw_text(line,
                        i==0?102.0f:96.0f,
                        minidayz::menu::kWorldRuleRows[i].y()+9.0f,0.38f);
                }
                wood(minidayz::menu::kWorldRulesStartButton,
                    world_rules_selection_==2,true);
                renderer.draw_text("NEXT : MAP SETUP",104.0f,173.0f,0.38f);
                renderer.draw_text("UP/DOWN + A : SELECT / TOGGLE",
                    51.0f,205.0f,0.25f);
                back();
                break;
            }
            case BootPage::world_map:{
                renderer.draw_text("MAP SETUP",104.0f,14.0f,0.47f);
                const bool extract=map_menu_.options.map_static==
                    minidayz::kSourceMapStaticChernarus64;
                static constexpr const char* size_name[3]={
                    "16x16","32x32","64x64"};
                const int big=std::max(0,std::min(2,
                    static_cast<int>(map_menu_.options.map_big)));
                const auto rules=minidayz::source_unity_map_rules(
                    0,map_menu_.options,map_menu_.mp_loc_prev);
                wood(minidayz::menu::kMapSetupRows[0],
                    map_setup_selection_==0,true);
                char size_line[48]{};
                std::snprintf(size_line,sizeof(size_line),
                    "MAP SIZE : %s%s",size_name[big],
                    extract?" (LOCKED)":"");
                renderer.draw_text(size_line,84.0f,68.0f,0.35f);
                wood(minidayz::menu::kMapSetupRows[1],
                    map_setup_selection_==1,true);
                renderer.draw_text(extract?
                    "EXTRACT MODE : CHERNARUS 64":
                    "EXTRACT MODE : NORMAL",79.0f,108.0f,0.33f);
                char loc_line[48]{};
                std::snprintf(loc_line,sizeof(loc_line),
                    "LOCATION DENSITY : x%d",
                    static_cast<int>(rules.map_kx));
                renderer.draw_text(loc_line,90.0f,135.0f,0.28f);
                wood(minidayz::menu::kMapSetupStartButton,
                    map_setup_selection_==2,true);
                renderer.draw_text("START NEW GAME",104.0f,164.0f,0.38f);
                renderer.draw_text("UP/DOWN + A : SELECT / CYCLE",
                    51.0f,203.0f,0.25f);
                back();
                break;
            }
            case BootPage::achievements:
                render_source_list(minidayz::menu::kSourceAchievements,
                    minidayz::menu::kSourceAchievementCount,"ACHIEVEMENTS");
                back();
                break;
            case BootPage::unlocks:
                if(unlock_weapons_page_)
                    render_source_list(minidayz::menu::kSourceWeaponUnlocks,
                        minidayz::menu::kSourceWeaponUnlockCount,"WEAPON UNLOCKS");
                else
                    render_source_list(minidayz::menu::kSourceUnlocks,
                        minidayz::menu::kSourceUnlockCount,"SURVIVOR UNLOCKS");
                if(!menu_detail_open_)
                    renderer.draw_text("X : SWITCH UNLOCK CATEGORY",
                        49.0f,163.0f,0.24f);
                back();
                break;
            case BootPage::options:{
                renderer.draw_text("OPTIONS",111.0f,15.0f,0.50f);
                const auto& audio_row=minidayz::menu::kOptionsSoundButton;
                wood(audio_row,false,true);
                renderer.draw_text(stage2_audio_.muted()?"SOUND : OFF":"SOUND : ON",
                    103.0f,72.0f,0.41f);
                renderer.draw_text("A: SOUND  X: TEST  Y: CREDITS",
                    72.0f,108.0f,0.26f);
                // Original UI localization contains Stick position and
                // Language. On 3DS the Circle Pad is physical and the
                // existing single-player translations are English only.
                renderer.draw_text("STICK : 3DS CIRCLE PAD",91.0f,127.0f,0.26f);
                renderer.draw_text("LANGUAGE : ENGLISH",106.0f,144.0f,0.26f);
                wood(minidayz::menu::kCreditsButton,false,true);
                renderer.draw_text("CREDITS",139.0f,170.0f,0.34f);
                renderer.draw_text(stage2_audio_.ambience_status(),
                    40.0f,193.0f,0.22f);
                // Audio status now owns this line; no overlapping FPS label.
                back();
                break;
            }
            case BootPage::credits:{
                renderer.draw_text("CREDITS",125.0f,10.0f,0.47f);
                renderer.draw_solid_rect(14.0f,32.0f,292.0f,168.0f,
                    C2D_Color32(38,34,28,235),0.30f);
                const char* cursor=minidayz::menu::kSourceUnityCredits;
                std::size_t wrapped_line=0;
                int displayed=0;
                while(*cursor && wrapped_line<menu_detail_scroll_+8){
                    while(*cursor==' '||*cursor=='\n'||*cursor=='\r')
                        ++cursor;
                    if(!*cursor)break;
                    const char* end=cursor;
                    const char* last_space=nullptr;
                    int columns=0;
                    while(*end && *end!='\n' && *end!='\r'){
                        const unsigned char byte=
                            static_cast<unsigned char>(*end);
                        const std::size_t width=byte<0x80u?1u:
                            (byte>>5u)==0x6u?2u:
                            (byte>>4u)==0xEu?3u:4u;
                        if(columns>=46)break;
                        if(*end==' ')last_space=end;
                        end+=width;
                        ++columns;
                    }
                    const char* cut=end;
                    if(*end && *end!='\n' && *end!='\r' &&
                       last_space && last_space>cursor)
                        cut=last_space;
                    char line[256]{};
                    std::size_t length=static_cast<std::size_t>(cut-cursor);
                    if(length>=sizeof(line))length=sizeof(line)-1;
                    std::memcpy(line,cursor,length);
                    line[length]=0;
                    if(wrapped_line>=menu_detail_scroll_ && displayed<8){
                        renderer.draw_text(line,20.0f,
                            40.0f+displayed*19.0f,0.26f);
                        ++displayed;
                    }
                    cursor=cut;
                    if(*cursor==' ')++cursor;
                    ++wrapped_line;
                }
                renderer.draw_text("A/B : BACK   UP/DOWN : SCROLL",
                    47.0f,203.0f,0.22f);
                wood(minidayz::menu::kSubpageBack,false,true);
                renderer.draw_text("B / TOUCH : BACK",91.0f,219.0f,0.36f);
                break;
            }
            case BootPage::multiplayer:
                renderer.draw_text("MULTIPLAYER",95.0f,21.0f,0.48f);
                renderer.draw_text("MP NETWORK GAMEPLAY",55.0f,91.0f,0.31f);
                renderer.draw_text("NOT YET PORTED TO 3DS",52.0f,117.0f,0.31f);
                back();
                break;
            }
            if(generation_failed_){
                renderer.draw_solid_rect(6.0f,3.0f,308.0f,25.0f,
                    C2D_Color32(86,27,21,245),0.89f);
                renderer.draw_text("WORLD LOAD FAILED - CHOOSE NEW GAME",
                    18.0f,8.0f,0.25f);
            }
            return;
        }
        if (paused_) {
            renderer.draw_solid_rect(0.0f, 0.0f, 320.0f, 240.0f,
                                     C2D_Color32(20, 25, 23, 255),0.01f);
            (void)renderer.draw_menu_art(2, 0.0f, 0.0f, 320.0f, 240.0f, 0.05f);
            renderer.draw_text("PAUSED", 108.0f, 18.0f, 0.60f);
            constexpr float y[] = {52.0f, 109.0f, 164.0f};
            for (float top : y) {
                renderer.draw_solid_rect(20.0f, top, 280.0f, 48.0f,
                                         C2D_Color32(93, 73, 45, 255));
                (void)renderer.draw_menu_art(1, 20.0f, top, 280.0f, 48.0f);
            }
            renderer.draw_text("RESUME", 115.0f, 67.0f, 0.47f);
            renderer.draw_text("SAVE GAME", 91.0f, 124.0f, 0.47f);
            renderer.draw_text("MAIN MENU", 86.0f, 180.0f, 0.47f);
            if (pause_save_attempted_) {
                renderer.draw_text(pause_save_feedback_ ? "GAME SAVED" : "SAVE FAILED",
                                   110.0f, 220.0f, 0.28f);
            }
            return;
        }
        if (!player_.state().alive) {
            renderer.draw_solid_rect(0.0f, 0.0f, 320.0f, 240.0f,
                                     C2D_Color32(18, 22, 21, 255),0.01f);
            (void)renderer.draw_menu_art(2, 0.0f, 0.0f, 320.0f, 240.0f, 0.05f);
            renderer.draw_text("SURVIVAL ENDED", 66.0f, 26.0f, 0.51f);
            renderer.draw_solid_rect(18.0f, 87.0f, 284.0f, 53.0f,
                                     C2D_Color32(90, 67, 44, 255));
            (void)renderer.draw_menu_art(1, 18.0f, 87.0f, 284.0f, 53.0f);
            (void)renderer.draw_source_sprite_fitted(
                minidayz::stage1::kOriginalRestartButtonArt.object,
                minidayz::stage1::kOriginalRestartButtonArt.animation,
                minidayz::stage1::kOriginalRestartButtonArt.frame,
                26.0f, 93.0f, 39.0f, 39.0f);
            renderer.draw_text("NEW GAME", 93.0f, 105.0f, 0.49f);
            renderer.draw_solid_rect(18.0f, 153.0f, 284.0f, 54.0f,
                                     C2D_Color32(57, 69, 56, 255));
            (void)renderer.draw_menu_art(1, 18.0f, 153.0f, 284.0f, 54.0f);
            renderer.draw_text("MAIN MENU", 91.0f, 172.0f, 0.49f);
            renderer.draw_text("X: RESTART  Y: MENU", 63.0f, 219.0f, 0.29f);
            return;
        }
        if(source_codelock_.active){
            render_source_codelock(renderer);
            return;
        }
        // Native 3DS inventory: use the actual Construct GUI frames
        // from assets/gfx, scaled to the 320x240 touch display.
        // Never use placeholder rectangles when the source sprite exists.
        const auto ui_art = [&](const minidayz::stage1::OriginalUiArt& art,
                                float x, float y, float w, float h,
                                float depth = 0.78f) noexcept {
            return renderer.draw_source_sprite_fitted(art.object,
                art.animation, art.frame, x, y, w, h, depth);
        };
        const bool standard_inventory =
            !storage_open_ && !crafting_open_ && !perks_open_;
        const auto inventory_panel=minidayz::items::ui::kInventoryPanel;
        if (!ui_art(minidayz::stage1::kOriginalInventoryBackgroundArt,
                    0.0f, 0.0f, 320.0f, 240.0f, 0.05f)) {
            renderer.draw_solid_rect(0.0f, 0.0f, 320.0f, 240.0f,
                                     C2D_Color32(70, 60, 48, 255),0.01f);
        }
        (void)inventory_panel;
        // Only original source HUD buttons: t497 bag, t288 guide/notebook,
        // t602 skin face (perks) and t512 interact when a tent/stash is near.
        const auto draw_bottom_nav = [&]() noexcept {
            using namespace minidayz::items::ui;
            (void)ui_art({497,0,0},kNavBag.x,kNavBag.y,kNavBag.w,kNavBag.h,0.86f);
            (void)ui_art({288,0,0},kNavGuide.x,kNavGuide.y,kNavGuide.w,kNavGuide.h,0.86f);
            // t602 face follows the chosen survivor skin; animation 0
            // "Tutorial" is tutorial-only. t512 frame 0 is the car
            // interact icon; frame 1 is the source hand pickup icon
            // shown next to a deployed tent/stash.
            (void)ui_art({kPerkButtonObject,
                          perk_button_animation(selected_skin_),0},
                         kNavPerks.x,kNavPerks.y,kNavPerks.w,kNavPerks.h,0.86f);
            if(nearest_source_storage().found)
                (void)ui_art({512,0,1},kNavStorage.x,kNavStorage.y,
                             kNavStorage.w,kNavStorage.h,0.86f);
            if(source_compass_active_){
                renderer.draw_solid_rect(kNavCompass.x,kNavCompass.y,
                    kNavCompass.w,kNavCompass.h,
                    C2D_Color32(minidayz::source_compass::kDarkRed,
                        minidayz::source_compass::kDarkGreen,
                        minidayz::source_compass::kDarkBlue,235),0.87f);
                const char* direction=minidayz::source_compass::kDirectionNames[
                    source_compass_direction_&7];
                const float width=renderer.measure_text(direction,0.17f);
                renderer.draw_text(direction,
                    kNavCompass.x+(kNavCompass.w-width)*0.5f,
                    kNavCompass.y+5.0f,0.17f,
                    C2D_Color32(minidayz::source_compass::kLightRed,
                        minidayz::source_compass::kLightGreen,
                        minidayz::source_compass::kLightBlue,255));
            }
            if(standard_inventory){
                const std::size_t pages=inventory_bag_pages().count;
                if(pages>1){
                    if(inventory_page_>0)
                        (void)renderer.draw_source_sprite(611,0,0,
                            kNavPrevious.x+9.0f,kNavPrevious.y+9.0f,
                            0.36f,0.36f,0.86f,3.14159265f);
                    if(inventory_page_+1<pages)
                        (void)ui_art({611,0,0},kNavNext.x,kNavNext.y,
                                     kNavNext.w,kNavNext.h,0.86f);
                }
            }
        };
        // Original portrait block in the top-left corner. The source layout
        // puts frame object 739 (78x106) at (0,0) and the 66x66 face stack at
        // (40,38). The source has no 3DS size, so the scale keeps the share of
        // screen height seen in the original bag screenshot (about 16 percent).
        {
            using namespace minidayz::hud;
            constexpr float kPortraitScale = 0.3125f;
            const float face = kSourcePortraitWidth * kPortraitScale;
            // Frame 1 is the plain portrait background: the original sets it
            // in the unconditional event 661579596058218. Frames 2 and 3 are
            // the seed-run and casual-seed looks.
            (void)ui_art({kSourcePortraitFrameObject, 0, 1},
                kSourcePortraitFrameX * kPortraitScale,
                kSourcePortraitFrameY * kPortraitScale,
                kSourcePortraitFrameWidth * kPortraitScale,
                kSourcePortraitFrameHeight * kPortraitScale, 0.06f);
            // Worn gear, in the original draw order: jacket, vest, backpack.
            // The original sets each frame from the traded item name, so an
            // item the source never maps draws nothing.
            std::uint32_t jacket_frame = 0;
            if (source_portrait_frame(
                    equipment_.equipped(minidayz::items::EquipmentSlot::outerwear),
                    kSourcePortraitJacketLayer, jacket_frame)) {
                (void)ui_art({kSourcePortraitOuterwearObject, 0, jacket_frame},
                    kSourcePortraitX * kPortraitScale,
                    kSourcePortraitY * kPortraitScale, face, face, 0.0605f);
            }
            std::uint32_t vest_frame = 0;
            if (source_portrait_frame(
                    equipment_.equipped(minidayz::items::EquipmentSlot::vest),
                    kSourcePortraitVestLayer, vest_frame)) {
                (void)ui_art({kSourcePortraitVestObject, 0, vest_frame},
                    kSourcePortraitX * kPortraitScale,
                    kSourcePortraitY * kPortraitScale, face, face, 0.062f);
            }
            // A satchel is a separate native storage slot; the original
            // portrait still paints it on object 627 (backpack layer) when
            // it is the worn bag. Show it when no backpack is equipped.
            std::uint16_t portrait_backpack=inventory_.equipped_backpack();
            if(portrait_backpack==0)portrait_backpack=inventory_.equipped_satchel();
            std::uint32_t backpack_frame = 0;
            if (source_portrait_frame(portrait_backpack,
                    kSourcePortraitBackpackLayer, backpack_frame)) {
                // The source puts this layer at x=42, two units right of the
                // other layers.
                (void)ui_art({kSourcePortraitBackpackObject, 0, backpack_frame},
                    kSourcePortraitBackpackX * kPortraitScale,
                    kSourcePortraitY * kPortraitScale, face, face, 0.063f);
            }
            // Head last, so the face sits over the clothing. Object 623 frame 0
            // is the cleared/no-headgear state. Source skin_h frames 29..31
            // are holiday costume heads (Santa/pumpkin/witch), not a bare
            // head, so they must never be the no-helmet default. Show the
            // outer head slot, or inner headgear on the same layer when the
            // outer slot is empty (same rule as equipment card 0).
            std::uint16_t portrait_head=
                equipment_.equipped(minidayz::items::EquipmentSlot::head);
            if(portrait_head==0){
                const auto inner=equipment_.equipped(
                    minidayz::items::EquipmentSlot::underlayer);
                constexpr std::uint16_t inner_art[]{250,257,271,272};
                if(minidayz::items::source_inner_headgear(inner))
                    portrait_head=inner_art[inner-133];
            }
            std::uint32_t head_frame = 0;
            if (source_portrait_frame(portrait_head,
                    kSourcePortraitHelmetLayer, head_frame)) {
                (void)ui_art({kSourcePortraitHelmetObject, 0, head_frame},
                    kSourcePortraitX * kPortraitScale,
                    kSourcePortraitY * kPortraitScale, face, face, 0.064f);
            }
        }
        // Survival HUD and gameplay feedback are rendered on TOP, not
        // in the inventory. The bottom is reserved for item interaction.
        if (!storage_open_ && !crafting_open_ && !perks_open_) {
            const auto* selected_item=selected_inventory_slot_>=0
                ? inventory_.slot(static_cast<std::size_t>(selected_inventory_slot_))
                : nullptr;
            const auto equip_item = selected_item && selected_item->count == 1
                ? selected_item->item_id : 0;
            // Recheck_inventory_cards: unequipped garment cards move offscreen,
            // and t628 displays the full-sized garment cover at its own anchor.
            // Select the card frame from the currently usable native slots.
            constexpr std::uint16_t card_objects[]{496,502,503,504};
            constexpr int gear_indices[]{2,1,3,5};
            constexpr int first_slots[]{6,0,3,9};
            const auto bag=active_bag_page();
            for(std::size_t n=0;n<minidayz::items::ui::kClothingCards.size();++n){
                const auto card=minidayz::items::ui::kClothingCards[n];
                const int gear_index=gear_indices[n];
                const auto equipped=gear_index==5?inventory_.equipped_backpack()
                    :equipment_.equipped(displayed_gear_for_card(gear_index));
                unsigned slots=0;
                if(n==3)slots=static_cast<unsigned>(bag.count);
                else for(int j=0;j<3;++j)
                    if(inventory_.slot_enabled(first_slots[n]+j))++slots;
                if((n==3 && (bag.count!=0 || (bag.kind==0 && equipped))) ||
                   (n!=3 && equipped)){
                    std::uint32_t frame=slots;
                    if(n==3 && bag.kind==1){
                        const auto satchel=inventory_.equipped_satchel();
                        frame=(satchel==460 || satchel==754)?11u:10u;
                    }
                    (void)ui_art({card_objects[n],0,frame},
                                  card.x,card.y,card.w,card.h,0.32f);
                }else{
                    const auto cover=minidayz::items::ui::kEmptyCovers[n];
                    (void)ui_art({628,0,static_cast<std::uint32_t>(n)},
                                  cover.x,cover.y,cover.w,cover.h,0.30f);
                }
            }
            render_live_nearby(renderer);
            for (std::size_t i = 0; i < minidayz::items::ui::kEquipment.size(); ++i) {
                const auto& card=minidayz::items::ui::kEquipment[i];
                const float x=static_cast<float>(card.x);
                const float y=static_cast<float>(card.y);
                const float w=static_cast<float>(card.w);
                const float h=static_cast<float>(card.h);
                const bool selected=drag_equipped_source_slot_==static_cast<int>(i) ||
                    drag_target_equipment_slot_==static_cast<int>(i) ||
                    selected_equipment_slot_==static_cast<int>(i);
                using namespace minidayz::items;
                const auto gear_slot = displayed_gear_for_card(static_cast<int>(i));
                const bool matched_slot = equip_item != 0 &&
                    (i == 5 ? is_backpack_item(equip_item) && !is_source_satchel(equip_item)
                     : i == 6 ? is_source_satchel(equip_item)
                     : i == 8 ? is_mp_quick_pistol(equip_item)
                     : EquipmentSystem::item_fits_slot(equip_item, gear_slot));
                // The source backdrop/card contains the slot outlines.
                // Use the original selection sprite for the selected/valid target.
                if(i==6 && inventory_.equipped_satchel())
                    (void)ui_art({1141,0,1},x,y,w,h,0.26f);
                if(selected || matched_slot)
                    (void)ui_art({294,0,0},x,y,w,h,0.75f);


                const auto item_id=i==5 ? inventory_.equipped_backpack()
                    : i==6 ? inventory_.equipped_satchel()
                    : i==8 ? equipment_.quick_pistol()
                    : equipment_.equipped(displayed_gear_for_card(static_cast<int>(i)));
                if (!item_id) {
                    // The source garment cover was drawn at its own geometry
                    // above. The original helmet and melee objects have their
                    // own empty frame, not a generated equipment label.
                    if(i==0 || i==4)
                        (void)ui_art({static_cast<std::uint16_t>(i==0?5:19),0,0},
                                      x,y,w,h,0.65f);
                    continue;
                }
                // Source t628 card covers for occupied helmet/melee, firearm
                // and pistol (events 900496719027044 etc.). Their authored
                // parchment sits below the full-size GUI item, not world art.
                const int cover=i==0||i==4?7:i==7?8:i==8?9:-1;
                if(cover>=0){
                    const auto bg=minidayz::items::ui::special_gear_cover(i);
                    (void)ui_art({628,0,static_cast<std::uint32_t>(cover)},
                                  bg.x,bg.y,bg.w,bg.h,0.32f);
                }
                const auto* reload_rule=i==7 || i==8 ? equipped_reload_rule(i==8) : nullptr;
                const float readout_height=reload_rule && i==7 ? 22.0f : 0.0f;
                // Keep the fitted icon inside the card and clear of the
                // firearm's two status lines.
                const auto weapon_state=equipment_.weapon_state(i==8);
                if(i!=7 || !draw_original_firearm_card(renderer,item_id,weapon_state,
                    x+w*0.5f,y+(h-readout_height)*0.5f,w-4,h-readout_height-4))
                    draw_inventory_item(renderer,item_id,x+w*0.5f,y+(h-readout_height)*0.5f,
                        w-4,h-readout_height-4,0.86f,i==7?-1.5707963268f:0.0f);
                const auto condition=i==5 ? inventory_.equipped_backpack_condition()
                    : i==6 ? inventory_.equipped_satchel_condition()
                    : i==8 ? equipment_.quick_pistol_snapshot().condition
                    : equipment_.snapshot().conditions[gear_index_for_card(static_cast<int>(i))];
                char gear_condition[8]{};
                std::snprintf(gear_condition,sizeof(gear_condition),"%u%%",
                              static_cast<unsigned>(condition));
                if(i==1 || i==2 || i==3 || i==5){
                    // The original garment card shows only the condition
                    // badge. The item name belongs to the popup, not the card.
                    if(i!=5 || active_bag_page().kind==0)
                        renderer.draw_text(gear_condition,x+w-13.0f,y+1.0f,0.15f);
                }else if(reload_rule){
                    const auto bg=minidayz::items::ui::special_gear_cover(i);
                    char rounds[12]{};
                    std::snprintf(rounds,sizeof(rounds),"%u/%u",
                        static_cast<unsigned>(equipment_.loaded_ammo(i==8).count),
                        static_cast<unsigned>(minidayz::items::source_apply_weapon_capacity(
                            item_id,weapon_state,
                            source_reload_capacity(*reload_rule,weapon_state.belt))));
                    const float top=i==7 ? y+h-24.0f : y+h+1.0f;
                    // Original GUI_drag ammo readout (Sprite624 UID 730/951).
                    // Use the source bar art, not a native dark rectangle.
                    constexpr float bar_height=22.0f;
                    if(!ui_art({minidayz::items::ui::kAmmoReadoutObject,0,0},
                               bg.x+2,top,bg.w-4,bar_height,0.88f))
                        renderer.draw_solid_rect(bg.x+2,top,bg.w-4,bar_height,
                                                 C2D_Color32(31,28,23,240),0.88f);
                    renderer.draw_text(gear_condition,bg.x+4,top+1,0.21f);
                    renderer.draw_text(rounds,bg.x+4,
                        top+minidayz::items::ui::ammo_readout_text_inset(bar_height),
                        0.24f);
                }else renderer.draw_text(gear_condition,x+1,y+h-7,0.15f);
            }
        }
        if (perks_open_) {
            // Original Perks and stats menu (events 356944885473334,
            // 405622289170302, 693845029404054, 808068840237150):
            // t660 bg_rust 800x400 at device mid, sixteen t551 90px icons
            // at 95px pitch in the two authored source rows, t970 level
            // pips at the icon 'level' point, t654 selection ring, t605
            // buy card at mid+330,mid+110, and l_eng_ui 400..415 text.
            using namespace minidayz::items;
            using namespace minidayz::items::ui;
            (void)renderer.draw_original_image("bg_rust.png",
                static_cast<float>(kPerkPanel.x),static_cast<float>(kPerkPanel.y),
                static_cast<float>(kPerkPanel.w),static_cast<float>(kPerkPanel.h),0.30f);
            const auto white=C2D_Color32(245,240,225,255);
            char xp[32]{};
            std::snprintf(xp,sizeof(xp),"XP %lu",
                static_cast<unsigned long>(perks_.snapshot().experience_points));
            renderer.draw_text(xp,42.0f,60.0f,0.19f,white);
            if(selected_perk_>=kOriginalPerkCount)selected_perk_=0;
            for(std::size_t frame=0;frame<kPerkCells.size();++frame){
                const auto cell=kPerkCells[frame];
                (void)ui_art({kPerkIconObject,0,perk_icon_frame(frame)},
                    static_cast<float>(cell.x),static_cast<float>(cell.y),
                    static_cast<float>(cell.w),static_cast<float>(cell.h),0.62f);
            }
            for(std::size_t frame=0;frame<kPerkCells.size();++frame){
                const auto cell=kPerkCells[frame];
                const auto perk=kOriginalPerkMenuOrder[frame];
                const auto level=perks_.level(perk);
                if(level>0)
                    (void)ui_art({kPerkLevelObject,0,perk_level_frame(level)},
                        static_cast<float>(cell.x+1),static_cast<float>(cell.y+18),
                        10.0f,10.0f,0.66f);
            }
            {
                const auto cell=kPerkCells[selected_perk_];
                (void)ui_art({kPerkSelectObject,0,0},
                    static_cast<float>(cell.x-1),static_cast<float>(cell.y-1),
                    30.0f,30.0f,0.70f);
            }
            // Original selected perk description text (l_eng_ui 400..415).
            const char* desc=kOriginalPerkMenuDescriptions[selected_perk_];
            float line_y=136.0f;
            for(std::size_t line=0;line<8 && desc && *desc && line_y<=176.0f;++line){
                char buf[72]{};
                std::size_t n=0;
                while(*desc && *desc!='\n' && n<62)buf[n++]=*desc++;
                buf[n]='\0';
                if(n>0)renderer.draw_text(buf,42.0f,line_y,0.125f,white);
                if(*desc=='\n')++desc;
                line_y+=8.0f;
            }
            const auto selected=kOriginalPerkMenuOrder[selected_perk_];
            if(perks_.level(selected)<2){
                const bool can=perks_.can_buy(selected);
                (void)ui_art({kPerkBuyObject,0,can?1u:0u},
                    static_cast<float>(kPerkBuy.x),static_cast<float>(kPerkBuy.y),
                    static_cast<float>(kPerkBuy.w),static_cast<float>(kPerkBuy.h),0.66f);
            }
            draw_bottom_nav();
            return;
        }
        if (storage_open_) {
            // Tent/stash interaction keeps the original inventory background
            // and source slot-highlight frame t294. No invented green panel
            // or text banner is drawn.
            const auto storage = nearest_source_storage();
            const auto* tent = storage.found && !storage.stash
                ? tents_.tent(storage.index) : nullptr;
            const auto* stash = storage.found && storage.stash
                ? stashes_.stash(storage.index) : nullptr;
            if (storage.found) {
                // Original t611 page arrows for both 5x3 panes.
                const std::size_t bag_pages=
                    (inventory_.capacity()+kInventoryPageSize-1)/kInventoryPageSize;
                const std::size_t storage_slots=storage.stash
                    ? minidayz::items::kSourceSuppliesStashSlots
                    : minidayz::items::kNativeTentStorageSlots;
                const std::size_t storage_pages=
                    (storage_slots+kInventoryPageSize-1)/kInventoryPageSize;
                if(inventory_page_>0)
                    (void)renderer.draw_source_sprite(611,0,0,15.5f,91.5f,
                        0.30f,0.30f,0.60f,3.14159265f);
                if(inventory_page_+1<bag_pages)
                    (void)ui_art({611,0,0},142.0f,84.0f,15.0f,15.0f,0.60f);
                if(storage_page_>0)
                    (void)renderer.draw_source_sprite(611,0,0,173.5f,91.5f,
                        0.30f,0.30f,0.60f,3.14159265f);
                if(storage_page_+1<storage_pages)
                    (void)ui_art({611,0,0},300.0f,84.0f,15.0f,15.0f,0.60f);
                for (int row = 0; row < 3; ++row) {
                    for (int col = 0; col < 5; ++col) {
                        const std::size_t offset = static_cast<std::size_t>(row * 5 + col);
                        const auto* carried = inventory_.slot(
                            inventory_page_ * kInventoryPageSize + offset);
                        const auto tent_slot = storage_page_ * kInventoryPageSize + offset;
                        const auto* stored = storage.stash
                            ? (stash && tent_slot < stash->items.size()
                                ? &stash->items[tent_slot] : nullptr)
                            : (tent && tent_slot < tent->items.size()
                                ? &tent->items[tent_slot] : nullptr);
                        for (int side = 0; side < 2; ++side) {
                            const auto* item = side == 0 ? carried : stored;
                            const float x = static_cast<float>(
                                (side == 0 ? 8 : 166) + col * 30);
                            const float y = static_cast<float>(99 + row * 40);
                            (void)ui_art({294,0,0},x,y,28.0f,28.0f,0.30f);
                            if (!item || item->empty()) continue;
                            draw_inventory_item(renderer,item->item_id,
                                x + 14.0f, y + 15.0f, 24.0f, 24.0f);
                            char amount[12]{};
                            std::snprintf(amount, sizeof(amount), "%u",
                                          static_cast<unsigned>(item->count));
                            if(item->count>1)
                                renderer.draw_text(amount, x + 2.0f, y + 29.0f, 0.19f);
                        }
                    }
                }
            }
            draw_bottom_nav();
            return;
        }
        if (crafting_open_) {
            // Original "?" notebook guide. t610 is the notebook and t612
            // pad_controls-sheet1 frames 14/18/19/15 are the four original
            // crafting recipe drawing pages. Each original page event also
            // spawns its localized title and two explanation lines:
            //   frame 14 event 3077211482709914: ui ids 289/290/291
            //   frame 18 event 535326133548147: new ids 629/630/631
            //   frame 19 event 772001629995289: new ids 626/627/628
            //   frame 15 event 3657973841933305: ui ids 292/293/294
            // Without the text, the pages looked blank and broken.
            constexpr std::uint32_t guide_pages[4]={14,18,19,15};
            constexpr const char* guide_titles[4]={
                "IMPROVISED BACKPACKS","LOOT STASH",
                "MOLOTOV and ROPE","FIREPLACE"};
            constexpr const char* guide_text1[4]={
                "Rope + Burlap sack = improvised bag (3 slots)",
                "Burlap Sack x2 = Canvas",
                "Rags x3 = Rope",
                "Wood piles + rags/wooden sticks/papers = fireplace kit"};
            constexpr const char* guide_text2[4]={
                "Improvised bag + 3 wooden sticks = improvised backpack (5 slots)",
                "Woodpiles + Canvas = Loot Stash Supplies stashed inside will not disappear.",
                "Whiskey + Flare = Molotov Cocktail",
                "Place a fireplace kit on the ground and light it with matches."};
            // Source frame sizes: 186x241 for pages 14/18/19 and
            // 154x250 for page 15. Keep each page's own aspect ratio.
            constexpr float guide_widths[4]={186.0f,186.0f,186.0f,154.0f};
            constexpr float guide_heights[4]={241.0f,241.0f,241.0f,250.0f};
            const std::size_t page=crafting_page_%4;
            const float nb_x=61.0f,nb_y=2.0f,nb_w=198.0f,nb_h=218.0f;
            (void)ui_art({610,0,0},nb_x,nb_y,nb_w,nb_h,0.30f);
            const auto guide_ink=C2D_Color32(43,36,29,255);
            renderer.draw_text(guide_titles[page],89.0f,35.0f,0.25f,guide_ink);
            const float pg_h=108.0f;
            const float pg_w=pg_h*guide_widths[page]/guide_heights[page];
            (void)ui_art({612,0,guide_pages[page]},
                         nb_x+nb_w*0.5f-pg_w*0.5f,nb_y+46.0f,
                         pg_w,pg_h,0.40f);
            float text_y=157.0f;
            const auto draw_guide_text=[&](const char* text){
                while(*text && text_y<211.0f){
                    while(*text==' ')++text;
                    if(!*text)break;
                    std::size_t count=0,break_at=0;
                    while(text[count] && count<23){
                        if(text[count]==' ')break_at=count;
                        ++count;
                    }
                    if(count==23 && text[count] && break_at>0)count=break_at;
                    char line[32]{};
                    std::memcpy(line,text,count);
                    line[count]='\0';
                    renderer.draw_text(line,89.0f,text_y,0.22f,guide_ink);
                    text_y+=9.0f;
                    text+=count;
                }
            };
            draw_guide_text(guide_text1[page]);
            draw_guide_text(guide_text2[page]);
            (void)ui_art({613,0,0},282.0f,4.0f,20.0f,20.0f,0.50f);
            (void)ui_art({611,0,0},274.0f,202.0f,24.0f,24.0f,0.50f);
            (void)renderer.draw_source_sprite(611,0,0,39.0f,214.0f,
                0.48f,0.48f,0.50f,3.14159265f);
            draw_bottom_nav();
            return;
        }
        // Source pocket groups + one hand slot + actual equipped bag.
        // Keep native save indices stable; old impossible slots are shown
        // only if occupied, on a labelled recovery page.
        for(int local=0;local<16;++local) {
            const int index=visible_inventory_index(local,inventory_page_);
            if(index<0 || static_cast<std::size_t>(index)>=inventory_.capacity())
                continue;
            const auto cell=visible_inventory_cell(local);
            const float x=static_cast<float>(cell.x);
            const float y=static_cast<float>(cell.y);
            const auto* item=inventory_.slot(static_cast<std::size_t>(index));
            const bool enabled=inventory_.slot_enabled(static_cast<std::size_t>(index));
            const bool selected=index==selected_inventory_slot_;
            const bool restricted=inventory_.is_exclusive_satchel_slot(
                static_cast<std::size_t>(index));
            // The original gui_inventory background already has wooden
            // slot dividers. gui_slot-sheet0.png is an ITEM ICON ATLAS,
            // whose first frame is a can. Painting that frame in EVERY
            // empty slot caused the sixteen identical cans in Manic Emu.
            // Keep the original panel visible, draw only actual owned items.
            // Disabled pockets are hidden by the original garment card/cover,
            // not by stretching the one-pixel logic-only hider template.
            if(!enabled && (!item || item->empty())) continue;
            // The visual cell and touch target use the same rectangle. The
            // underlying clothing textures may contain a different grid.
            const bool highlight=selected || (enabled && drag_target_slot_==index);
            // The source inventory background already paints the slot grid.
            // Paint only the original selection outline; solid native boxes
            // covered that art and made the bag look unlike the original.
            if(highlight)
                (void)ui_art({294,0,0},x,y,cell.w,cell.h,0.55f);
            if(!item||item->empty())continue;
            // Item-ID to source Construct object comes from MDZItemTable.
            draw_inventory_item(renderer,item->item_id,
                x+cell.w*0.5f,y+cell.h*0.5f,cell.w,cell.h,0.86f);
            const bool ammo_box = minidayz::items::is_ammo_box(item->item_id);
            const unsigned amount_to_show = ammo_box
                ? minidayz::items::ammo_box_rounds(*item) : item->count;
            if (amount_to_show > (ammo_box ? 0u : 1u)) {
                char amount[10]{};
                std::snprintf(amount,sizeof(amount),"%u",amount_to_show);
                renderer.draw_text(amount,x+2.0f,y+cell.h-8.0f,0.15f);
            }
            const float condition=static_cast<float>(item->condition)-
                static_cast<float>(item->fractional_loss)/100.0f;
            const bool water=minidayz::items::source_water_charge_per_unit(item->item_id)!=0;
            if(!ammo_box && (water || (condition>0.0f && condition<100.0f))){
                char percent[8]{};
                std::snprintf(percent,sizeof(percent),"%u%%",
                    static_cast<unsigned>(condition));
                renderer.draw_text(percent,x+1,y+cell.h-8,0.15f);
            }
        }
        // Source item sprite follows the stylus during an actual drag,
        // while the underlying original parchment slots remain visible.
        // Draw only on the lower touchscreen; world player art on TOP
        // must never be redrawn as a UI drag ghost.
        if(drag_moved_ && (drag_source_slot_>=0 ||
                           drag_equipped_source_slot_>=0)){
            std::uint16_t moving_id=0;
            if(drag_source_slot_>=0){
                const auto* moving=inventory_.slot(
                    static_cast<std::size_t>(drag_source_slot_));
                if(moving && !moving->empty())moving_id=moving->item_id;
            }else{
                const int ui_slot=drag_equipped_source_slot_;
                moving_id=ui_slot==5?inventory_.equipped_backpack()
                    :ui_slot==6?inventory_.equipped_satchel()
                    :ui_slot==8?equipment_.quick_pistol()
                    :equipment_.equipped(displayed_gear_for_card(ui_slot));
            }
            if(moving_id!=0)
                draw_inventory_item(renderer,moving_id,
                    static_cast<float>(drag_touch_x_),
                    static_cast<float>(drag_touch_y_),
                    27.0f,27.0f,0.98f);
        }
        draw_bottom_nav();
        if(!drag_moved_){
            if(details_open_){
                // Original Info_popup t914/t913/t912 and t917 bg_paper.
                using namespace minidayz::items;
                using namespace minidayz::items::ui;
                const auto* selected=selected_inventory_slot_>=0
                    ? inventory_.slot(static_cast<std::size_t>(selected_inventory_slot_))
                    : nullptr;
                std::uint16_t item_id=selected && !selected->empty()
                    ? selected->item_id : 0;
                if(!item_id && selected_equipment_slot_>=0){
                    const int slot=selected_equipment_slot_;
                    item_id=slot==5 ? inventory_.equipped_backpack()
                        :slot==6 ? inventory_.equipped_satchel()
                        :slot==8 ? equipment_.quick_pistol()
                        :equipment_.equipped(displayed_gear_for_card(slot));
                }
                if(item_id){
                    const auto pop=kInfoPopup;
                    (void)renderer.draw_original_image("bg_paper.png",
                        static_cast<float>(pop.x),static_cast<float>(pop.y),
                        static_cast<float>(pop.w),static_cast<float>(pop.h),0.90f);
                    renderer.draw_solid_rect(pop.x,pop.y,pop.w,pop.h,
                                             C2D_Color32(152,140,101,100),0.91f);
                    const char* name=source_item_name(item_id);
                    if(name){
                        const float scale=0.23f;
                        const float tw=static_cast<float>(std::strlen(name))*24.0f*scale;
                        renderer.draw_text(name,
                            pop.x+pop.w*0.5f-tw*0.5f,
                            pop.y+pop.h*0.175f-4.0f,scale,
                            C2D_Color32(255,255,255,255));
                    }
                    draw_inventory_item(renderer,item_id,
                        pop.x+pop.w*0.5f,pop.y+pop.h*0.40f,
                        static_cast<float>(pop.w)*0.20f,
                        static_cast<float>(pop.w)*0.20f,0.93f);
                    const char* description=source_item_description(item_id);
                    if(description && *description){
                        // Clamp the scroll to the wrapped line count so
                        // the popup cannot scroll into empty lines.
                        std::size_t total_lines=0;
                        for(const char* count=description;
                            *count && total_lines<64;++total_lines){
                            std::size_t length=0;
                            const char* next=count;
                            const char* split=nullptr;
                            while(*next && *next!='\n' && length<36){
                                if(*next==' ')split=next;
                                ++next;++length;
                            }
                            if(*next && *next!='\n' && length==36 && split)
                                next=split;
                            count=next;
                            while(*count==' ' || *count=='\n')++count;
                        }
                        const std::size_t max_scroll=total_lines>7
                            ? total_lines-7 : 0;
                        if(details_scroll_>max_scroll)
                            details_scroll_=max_scroll;
                        const char* pos=description;
                        for(std::size_t line=0;line<64 && *pos;++line){
                            char buffer[44]{};
                            std::size_t length=0;
                            const char* next=pos;
                            const char* split=nullptr;
                            while(*next && *next!='\n' && length<36){
                                if(*next==' ')split=next;
                                ++next;++length;
                            }
                            if(*next && *next!='\n' && length==36 && split){
                                length=static_cast<std::size_t>(split-pos);
                                next=split;
                            }
                            std::memcpy(buffer,pos,length);buffer[length]='\0';
                            if(line>=details_scroll_ && line<details_scroll_+7)
                                renderer.draw_text(buffer,
                                    pop.x+8.0f,
                                    pop.y+pop.h*0.60f+
                                        static_cast<float>(line-details_scroll_)*9.0f,
                                    0.145f,C2D_Color32(255,255,255,255));
                            pos=next;
                            while(*pos==' ' || *pos=='\n')++pos;
                        }
                    }
                }
            }else if(combine_popup_.count)render_craft_combine_popup(renderer);
            else render_selected_item_popup(renderer);
        }
        if(source_compass_remove_open_)
            render_source_compass_remove_popup(renderer);
    }

    void render(minidayz::Renderer& renderer) noexcept override {
        if (loading_world_) {
            renderer.reset_camera();
            renderer.draw_solid_rect(0.0f, 0.0f, 400.0f, 240.0f,
                                     C2D_Color32(24, 34, 29, 255),0.01f);
            (void)renderer.draw_menu_art(2, 0.0f, 0.0f, 400.0f, 240.0f, 0.05f);
            if (!renderer.draw_menu_art(0, 42.0f, 50.0f, 316.0f, 80.0f))
                renderer.draw_text("MINI DAYZ", 76.0f, 72.0f, 1.05f);
            renderer.draw_text("GENERATING NEW SURVIVAL WORLD", 51.0f, 198.0f, 0.37f);
            return;
        }
        if (bridge_crossing_.active() && !menu_active_) {
            render_bridge_crossing(renderer);
            return;
        }
        if (menu_active_) {
            renderer.reset_camera();
            renderer.draw_solid_rect(0.0f, 0.0f, 400.0f, 240.0f,
                                     C2D_Color32(24, 34, 29, 255),0.01f);
            (void)renderer.draw_menu_art(2, 0.0f, 0.0f, 400.0f, 240.0f, 0.05f);
            // Original Menu_Events/Animateds paints Tilemap230 once,
            // not once per frame or into the survival world's RNG stream.
            (void)renderer.draw_source_special_terrain(
                menu_source_terrain_,0.0f,0.0f,400.0f,240.0f,0.06f);
            if (!renderer.draw_menu_art(0, 42.0f, 50.0f, 316.0f, 80.0f))
                renderer.draw_text("MINI DAYZ", 76.0f, 72.0f, 1.05f);
            renderer.draw_text("3DS EDITION", 143.0f, 156.0f, 0.43f);
            renderer.draw_text("MADE BY YOUTELATER", 137.0f, 172.0f, 0.29f);
            (void)renderer.draw_source_animation(
                minidayz::stage1::kOriginalPlayerSkins[selected_skin_].object,
                "idle_down",0,200.0f,193.0f,1.1f,1.1f,0.35f);
            renderer.draw_text("L/R: CHANGE PLAYER SKIN", 76.0f, 223.0f, 0.32f);
            return;
        }
        if (!player_.state().alive) {
            renderer.reset_camera();
            renderer.draw_solid_rect(0.0f, 0.0f, 400.0f, 240.0f,
                                     C2D_Color32(24, 20, 19, 255),0.01f);
            if (!renderer.draw_source_sprite_fitted(
                    minidayz::stage1::kOriginalDeathScreenArt.object,
                    minidayz::stage1::kOriginalDeathScreenArt.animation,
                    minidayz::stage1::kOriginalDeathScreenArt.frame,
                    0.0f, 0.0f, 400.0f, 240.0f, 0.05f))
                (void)renderer.draw_menu_art(
                    2, 0.0f, 0.0f, 400.0f, 240.0f, 0.05f);
            renderer.draw_text("YOU DIED", 132.0f, 86.0f, 0.85f);
            const char* reason = "SURVIVOR LOST";
            switch (player_.state().death_reason) {
            case minidayz::PlayerDeathReason::hunger:
                reason = "STARVATION"; break;
            case minidayz::PlayerDeathReason::thirst:
                reason = "DEHYDRATION"; break;
            case minidayz::PlayerDeathReason::cold:
                reason = "HYPOTHERMIA"; break;
            default: break;
            }
            renderer.draw_text(reason, 124.0f, 151.0f, 0.40f);
            renderer.draw_text("CHOOSE AN OPTION ON THE TOUCH SCREEN",
                               38.0f, 215.0f, 0.30f);
            return;
        }
        if (paused_) {
            renderer.reset_camera();
            renderer.draw_solid_rect(0.0f, 0.0f, 400.0f, 240.0f,
                                     C2D_Color32(24, 34, 29, 255),0.01f);
            (void)renderer.draw_menu_art(2, 0.0f, 0.0f, 400.0f, 240.0f, 0.05f);
            if (!renderer.draw_menu_art(0, 42.0f, 35.0f, 316.0f, 80.0f))
                renderer.draw_text("MINI DAYZ", 76.0f, 68.0f, 1.05f);
            renderer.draw_text("GAME PAUSED", 128.0f, 162.0f, 0.60f);
            renderer.draw_text("START OR B: RESUME", 114.0f, 208.0f, 0.32f);
            return;
        }
        if (minimap_open_) {
            // The world map replaces the world view on the top screen.
            // The bottom screen keeps the normal inventory and touch UI.
            reserve_original_interface(renderer);
            draw_original_minimap(renderer);
            return;
        }
        // Menu textures otherwise remain allocated after switching from
        // boot/loading screens. Recover their VRAM before the first
        // generated forest, village and house atlas loads. Pausing or
        // dying lazily reloads the exact original menu images when needed.
        renderer.release_menu_sheets();
        const auto& p = player_.state();
        constexpr float view_w = 400.0f;
        constexpr float view_h = 240.0f;
        // Original 60px source tile quads must land on integer 3DS pixels.
        // Subpixel camera translation made adjacent tile borders shimmer
        // as the survivor walked; world physics and saved XY stay exact.
        const float camera_x = std::floor(std::clamp(
            p.x - view_w * 0.5f, 0.0f,
            std::max(0.0f, world_.bounds().width - view_w)));
        const float camera_y = std::floor(std::clamp(
            p.y - view_h * 0.5f, 0.0f,
            std::max(0.0f, world_.bounds().height - view_h)));
        renderer.set_camera(camera_x, camera_y);
        // The source Map uses Construct Tilemaps, not sprites. The native
        // floor must be drawn from the original ground_lvl1 tile sheet,
        // before all world objects, or the entire terrain looks blank.
        // The original 16x33 Array is physically transposed: row 18
        // begins the second terrain half toward world X, not world Y.
        const float source_second_half_x=world_.grid().height()==33
            ? minidayz::world_source::mapgen_hotspot(0,18).x : 1.0e30f;
        if (!renderer.draw_original_ground_floor(
                camera_x, camera_y, view_w, view_h,
                world_.generation_level(),source_second_half_x)) {
            renderer.draw_solid_rect(camera_x, camera_y, view_w, view_h,
                                     C2D_Color32(80, 72, 62, 255));
            renderer.draw_text("ORIGINAL FLOOR TEXTURE FAILED TO LOAD",
                               camera_x + 12.0f, camera_y + 12.0f, 0.30f);
        }

        reserve_original_interface(renderer);
        // Reserve the actual selected actor pages before scenery can fill
        // the 32-page GPU cache. The second call submits the same original
        // source frames at their actual layer, not before the background.
        const auto draw_npcs=[&](){
        if (npc_ready_) {
            // Root Map layer29 ("Zeds") is visible; layer49
            // ("zed_resp") is explicitly HIDDEN. Source Spawn_NPC
            // creates each real body on Zeds but its eyes/controller
            // Sprite256 on zed_resp. Only the body artwork belongs in
            // the 3DS world draw; the controller still exists in NPC
            // logic and must NOT be painted in front of the zombie.
            const float npc_body_depth=
                minidayz::world_source::source_world_layer_depth(29,0,0);
            for (std::size_t i = 0; i < npcs_.count(); ++i) {
                const auto* npc = npcs_.actor(i);
                if (!npc || !npc->alive ||
                    npc->x < camera_x - 48.0f || npc->x > camera_x + view_w + 48.0f ||
                    npc->y < camera_y - 48.0f || npc->y > camera_y + view_h + 48.0f)
                    continue;
                // Original NPC skin or no rendered NPC: a colored native
                // rectangle is not an authored MiniDAYZ character frame.
                (void)renderer.draw_source_sprite(npc->source_object,
                    npc->animation_index, npc->animation_frame,
                    npc->x, npc->y, 1.0f, 1.0f,npc_body_depth);
            }
        }
        // Source thrown bodies and their effects. The bodies keep their
        // original source artwork; the fire and flare light use the source
        // object ids and the source 300 px flare light size.
        const float throw_depth=
            minidayz::world_source::source_world_layer_depth(29,0,0);
        if(source_throwable_.flying()||source_throwable_.resting()){
            const auto* spec=minidayz::stage1::SourceThrowable::spec_for_kind(
                source_throwable_.kind());
            if(spec && !renderer.draw_source_sprite(spec->visual_object,0,0,
                source_throwable_.x(),source_throwable_.y(),1.0f,1.0f,
                throw_depth+0.001f))
                (void)renderer.draw_source_sprite(spec->body_object,0,0,
                    source_throwable_.x(),source_throwable_.y(),1.0f,1.0f,
                    throw_depth+0.001f);
        }
        for(std::size_t ci=0;ci<source_pox_clouds_.size();++ci){
            const auto& cloud=source_pox_clouds_.at(ci);
            if(!cloud.active)continue;
            (void)renderer.draw_source_sprite(
                minidayz::items::SourcePoxCloud::kCloudObject,0,0,
                cloud.x,cloud.y,1.0f,1.0f,throw_depth-0.001f,0.0f,
                cloud.opacity());
        }
        for(const auto& fire:source_fires_){
            if(!fire.active())continue;
            (void)renderer.draw_source_sprite(900,0,0,fire.x(),
                fire.y(),1.0f,1.0f,throw_depth+0.001f);
        }
        for(const auto& flare:source_flares_){
            if(!flare.active())continue;
            renderer.draw_solid_rect(flare.x()-150.0f,
                flare.y()-150.0f,300.0f,300.0f,
                C2D_Color32(255,190,90,40),throw_depth-0.001f);
        }
        for(const auto& smoke:source_smokes_){
            if(smoke.seconds<=0.0f)continue;
            renderer.draw_solid_rect(smoke.x-125.0f,
                smoke.y-125.0f,250.0f,250.0f,
                C2D_Color32(200,200,200,60),throw_depth-0.001f);
        }
        for(const auto& pellet:source_shrapnel_){
            if(!pellet.active)continue;
            renderer.draw_solid_rect(pellet.x-1.5f,pellet.y-1.5f,3.0f,3.0f,
                C2D_Color32(255,220,120,255),throw_depth+0.002f);
        }
        for(const auto& bullet:source_bullets_){
            if(!bullet.active)continue;
            renderer.draw_solid_rect(bullet.x-2.0f,bullet.y-1.0f,4.0f,2.0f,
                C2D_Color32(255,236,170,255),throw_depth+0.003f);
        }
        for(const auto& flame:source_flames_){
            if(!flame.active)continue;
            renderer.draw_solid_rect(flame.x-3.0f,flame.y-3.0f,6.0f,6.0f,
                C2D_Color32(255,140,40,255),throw_depth+0.0025f);
        }
        for(const auto& gl:source_gl_projectiles_){
            if(!gl.active)continue;
            if(gl.pox_round){
                if(!renderer.draw_source_sprite(
                    minidayz::items::SourceGrenadeLauncher::kPoxObject,0,0,
                    gl.x,gl.y,1.0f,1.0f,throw_depth+0.003f))
                    (void)renderer.draw_source_sprite(
                        minidayz::items::SourceGrenadeLauncher::kPoxVisualObject,
                        0,0,gl.x,gl.y,1.0f,1.0f,throw_depth+0.003f);
            }else renderer.draw_solid_rect(gl.x-4.0f,gl.y-4.0f,8.0f,8.0f,
                C2D_Color32(190,190,120,255),throw_depth+0.003f);
        }

        };
        const auto draw_player=[&](bool reserve_only){
        // Match original Construct Map layer 32 (player) and source
        // clothing/weapon layer indices 33..39, not hardcoded 3DS Z.
        const float player_depth=minidayz::stage1::source_player_layer_depth(
            minidayz::stage1::kSourcePlayerLayer);
        const char* skin_direction="down";
        switch(p.facing){
        case minidayz::PlayerFacing::down: skin_direction="down"; break;
        case minidayz::PlayerFacing::up: skin_direction="up"; break;
        case minidayz::PlayerFacing::left: skin_direction="left"; break;
        case minidayz::PlayerFacing::right: skin_direction="right"; break;
        }
        char skin_animation[32]{};
        std::snprintf(skin_animation,sizeof(skin_animation),"%s_%s",
            p.animation==minidayz::PlayerAnimation::idle?"idle":"run",
            skin_direction);
        // The PlayerSystem selects and validates the original Construct
        // animation source at spawn/restore time. Render THAT same source
        // object; using an independent menu index here can draw a different
        // skin than the one whose animation frames PlayerSystem advances.
        const auto source_skin_object=player_.source_skin();
        // An armed survivor uses the ORIGINAL player's held-weapon stance
        // when available, not an ordinary empty-hands idle pose. This works
        // for all 20 skins and chooses only authentic Construct animations.
        const auto held_item=(active_quick_pistol_ && equipment_.quick_pistol()!=0)
            ? equipment_.quick_pistol()
            : equipment_.equipped(active_held_slot_)!=0
                ?equipment_.equipped(active_held_slot_)
                : equipment_.equipped(minidayz::items::EquipmentSlot::weapon)!=0
                    ?equipment_.equipped(minidayz::items::EquipmentSlot::weapon)
                    : equipment_.equipped(minidayz::items::EquipmentSlot::hands);
        const auto* held_visual=minidayz::stage1::original_equipment_visual(
            held_item);
        const auto* weapon_pose=minidayz::stage1::original_equipment_pose(
            held_visual,p.animation!=minidayz::PlayerAnimation::idle,true);
        const bool outlined=source_player_outline_ &&
            minidayz::stage1::source_family_contains(1064,source_skin_object);
        const bool using_item=item_use_runtime_.using_item_animation();
        const float use_elapsed=item_use_runtime_.consume_elapsed();
        bool sprite_drawn=false;
        if(p.alive && using_item){
            const auto frame=minidayz::stage1::source_equipment_animation_frame(
                source_skin_object,"using_item",use_elapsed);
            sprite_drawn=renderer.draw_source_animation(source_skin_object,
                "using_item",frame,p.x,p.y,1.0f,1.0f,player_depth,0.0f,outlined);
        }
        if(!p.alive) {
            // Original Construct death events spawn Sprite813 and select
            // "id_" + source survivor skin type. Use only animations
            // verified against the ROOT Game_events 193 skin assignment.
            // The source 21st skin has no authored "id_21" corpse art.
            const auto* original_dead_animation=
                minidayz::stage1::source_dead_skin_animation(
                    source_skin_object);
            if(original_dead_animation) {
                const auto corpse_frame=
                    minidayz::stage1::source_equipment_animation_frame(
                        813,original_dead_animation,
                        source_dead_animation_elapsed_);
                sprite_drawn=renderer.draw_source_animation(
                    813,original_dead_animation,corpse_frame,
                    p.x,p.y,1.0f,1.0f,
                    minidayz::world_source::source_world_layer_depth(18,0,1));
            }
        }
        if(p.alive && !using_item && weapon_pose &&
            std::strcmp(weapon_pose,"idle")!=0 &&
            std::strcmp(weapon_pose,"run")!=0) {
            char armed_animation[32]{};
            std::snprintf(armed_animation,sizeof(armed_animation),"%s_%s",
                          weapon_pose,skin_direction);
            // An original weapon stance is a DIFFERENT Construct Sprite
            // animation from run_*/idle_*. Resolve its own authored speed,
            // frame count and looping, not the survivor's run frame number.
            const auto weapon_stance_frame =
                minidayz::stage1::source_equipment_animation_frame(
                    source_skin_object,armed_animation,p.animation_elapsed);
            sprite_drawn=renderer.draw_source_animation(source_skin_object,
                armed_animation,weapon_stance_frame,
                p.x,p.y,1.0f,1.0f,player_depth,0.0f,outlined);
        }
        if(p.alive && !sprite_drawn)
            sprite_drawn=renderer.draw_source_animation(source_skin_object,
                skin_animation,player_.source_animation_frame(),
                p.x,p.y,1.0f,1.0f,player_depth,0.0f,outlined);
        // If an optional survivor texture is missing from RomFS, use the
        // game's ORIGINAL default survivor as a last-resort sprite. This
        // keeps the player visible without substituting invented artwork;
        // equipment overlays remain source-derived. Never replace the
        // selected skin when its original animation loaded successfully.
        if(p.alive && !sprite_drawn &&
           source_skin_object!=minidayz::kSourcePlayerObject)
            sprite_drawn=renderer.draw_source_animation(
                minidayz::kSourcePlayerObject,skin_animation,
                player_.source_animation_frame(),
                p.x,p.y,1.0f,1.0f,player_depth,0.0f,
                source_player_outline_ && minidayz::stage1::source_family_contains(
                    1064,minidayz::kSourcePlayerObject));
        if (p.alive) {
            // Original item pickups and wearable actor overlays are NOT
            // interchangeable. Only draw original animation poses proven to
            // exist for this source item. The selected skin supplies the
            // player hotspot; all original equipment layers use that hotspot.
            const bool moving=p.animation!=minidayz::PlayerAnimation::idle;
            const auto draw_equipped_layer=[&](std::uint16_t item_id,
                                               bool weapon,float depth) {
                if(item_id==0)return;
                const auto* visual=minidayz::stage1::original_equipment_visual(item_id);
                const auto* prefix=minidayz::stage1::original_equipment_pose(
                    visual,moving,weapon);
                if(!visual)return;
                if(using_item){
                    if(weapon)return; // original Animation_using hides held weapon
                    const auto use_frame=minidayz::stage1::source_equipment_animation_frame(
                        visual->object,"using_item",use_elapsed);
                    if(renderer.draw_source_animation(visual->object,"using_item",
                        use_frame,p.x,p.y,1.0f,1.0f,depth))return;
                }
                if(!prefix)return;
                char name[32]{};
                std::snprintf(name,sizeof(name),"%s_%s",prefix,skin_direction);
                // Overlay animation metadata belongs to the original
                // EQUIPMENT sprite, not to the selected survivor's skin.
                const auto original_frame =
                    minidayz::stage1::source_equipment_animation_frame(
                        visual->object,name,p.animation_elapsed);
                (void)renderer.draw_source_animation(visual->object,name,
                    original_frame,p.x,p.y,1.0f,1.0f,depth);
            };
            // Source-authored equipment back-to-front. The originals use
            // separate layers on top of the chosen character base skin.
            draw_equipped_layer(equipment_.equipped(
                minidayz::items::EquipmentSlot::pants),false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerPantsLayer));
            // The original Start events pair every PlayerBase193 skin
            // sprite (instance var0) with a SEPARATE matching hands Sprite
            // (instance var1). The old 3DS renderer entirely omitted that
            // animation layer, leaving the survivor's hands/weapon poses
            // wrong even when the body texture was the correct PNG.
            // The pairs and original 21 skin types come from root events,
            // never guessed from matching asset filenames or skin color.
            const auto source_hands =
                minidayz::stage1::source_player_hands_object(source_skin_object);
            if(source_hands!=0) {
                const auto hands_depth=minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerHandsLayer);
                const auto draw_original_hands=[&](const char* animation) noexcept {
                    const auto hand_frame =
                        minidayz::stage1::source_equipment_animation_frame(
                            source_hands,animation,using_item?use_elapsed:p.animation_elapsed);
                    return renderer.draw_source_animation(source_hands,animation,
                        hand_frame,p.x,p.y,1.0f,1.0f,hands_depth);
                };
                bool hand_drawn=using_item && draw_original_hands("using_item");
                if(!hand_drawn && !using_item && weapon_pose &&
                   std::strcmp(weapon_pose,"idle")!=0 &&
                   std::strcmp(weapon_pose,"run")!=0) {
                    char armed_hands[32]{};
                    std::snprintf(armed_hands,sizeof(armed_hands),"%s_%s",
                                  weapon_pose,skin_direction);
                    hand_drawn=draw_original_hands(armed_hands);
                }
                if(!hand_drawn)
                    (void)draw_original_hands(skin_animation);
            }
            draw_equipped_layer(equipment_.equipped(
                minidayz::items::EquipmentSlot::outerwear),false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerClothingLayer));
            draw_equipped_layer(equipment_.equipped(
                minidayz::items::EquipmentSlot::vest),false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerVestLayer));
            const auto inner=equipment_.equipped(minidayz::items::EquipmentSlot::underlayer);
            // item_activate pins the corresponding ordinary wearable artwork.
            constexpr std::uint16_t inner_art[]{250,257,271,272};
            if(minidayz::items::source_inner_headgear(inner))
                draw_equipped_layer(inner_art[inner-133],false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerHelmetLayer));
            draw_equipped_layer(equipment_.equipped(
                minidayz::items::EquipmentSlot::head),false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerHelmetLayer));
            draw_equipped_layer(inventory_.equipped_backpack(),false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerBackpackLayer));
            // Original satchels are separate wearable storage equipment,
            // not part of the main backpack slot. Show both when equipped.
            draw_equipped_layer(inventory_.equipped_satchel(),false,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerBackpackLayer));
            // Draw only the selected held firearm OR melee overlay, not
            // both weapons through the same hand at the same time.
            draw_equipped_layer(held_item,true,minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerWeaponLayer));
            if(!reserve_only && source_melee_swing_seconds_>0.0f){
                float sfx=0.0f,sfy=0.0f;
                source_facing_unit(sfx,sfy);
                const float swing_angle=std::atan2(sfy,sfx)+
                    1.57079632679f;
                (void)renderer.draw_source_sprite(
                    minidayz::items::SourceMeleeSwing::kObject,0,0,
                    p.x+sfx*minidayz::items::SourceMeleeSwing::kCenterDistance,
                    p.y+sfy*minidayz::items::SourceMeleeSwing::kCenterDistance,
                    1.0f,1.0f,
                    minidayz::stage1::source_player_layer_depth(
                        minidayz::stage1::kSourcePlayerWeaponLayer)+0.001f,
                    swing_angle);
            }
        }
        if(p.alive && !sprite_drawn && !reserve_only) {
            // Never conceal a missing source atlas behind an invented
            // colored player block. The source default skin is the genuine
            // last-resort artwork; report a load problem explicitly.
            renderer.draw_text("ORIGINAL PLAYER SPRITE MISSING",
                p.x-60.0f,p.y+16.0f,0.23f);
        }

        };
        renderer.set_source_texture_reservation(true);
        if(smoke_age_<1.2f)(void)renderer.pin_source_sprite_texture(579,0,0);
        draw_player(true);
        draw_npcs();
        renderer.set_source_texture_reservation(false);
        // Keep source rain/night atlas pages resident in GPU memory before
        // dense scenery needs additional atlas slots.
        const float night_opacity=minidayz::items::source_outdoor_night_opacity(
            day_night_.hour(),day_night_.minute(),
            perks_.level(minidayz::items::SourcePerk::eye)==2?2.0f:0.0f);
        // This scene currently generates outdoor Map only. Bunker/FinalStand
        // entry must pass its actual scene state when those transitions are ported.
        const bool night_layer_visible=minidayz::items::source_night_layer_visible(
            day_night_.hour(),false);
        // These calls do not submit pixels or alter the source event state;
        // actual alpha overlays still draw AFTER scenery at Map layers44/46.
        if (rain_timer_.active()) {
            (void)renderer.pin_source_sprite_texture(
                minidayz::stage1::kOriginalRainFadeArt.object,
                minidayz::stage1::kOriginalRainFadeArt.animation,
                minidayz::stage1::kOriginalRainFadeArt.frame);
        }
        if(twilight_fade_.opacity()>0.0f)
            (void)renderer.pin_source_sprite_texture(
                minidayz::items::SourceTwilightFade::kObject,0,twilight_fade_.frame());
        if (night_layer_visible) {
            (void)renderer.pin_source_sprite_texture(
                minidayz::stage1::kOriginalNightOverlayArt.object,
                minidayz::stage1::kOriginalNightOverlayArt.animation,
                minidayz::stage1::kOriginalNightOverlayArt.frame);
        }

        // Ground pages are needed even when the bottom screen is the map,
        // and for every visible item, not merely the five nearby UI rows.
        renderer.set_source_texture_reservation(true);
        for(std::size_t i=0;i<ground_loot_.count();++i){
            const auto* e=ground_loot_.entry(i);
            if(!e || e->x<camera_x-24 || e->x>camera_x+view_w+24 ||
               e->y<camera_y-24 || e->y>camera_y+view_h+24)continue;
            if(!renderer.draw_item_icon(e->item.item_id,e->x,e->y,18,18,0,0,true)){
                const auto art=minidayz::items::ui::original_gui_icon(e->item.item_id);
                if(art.object!=65535)(void)renderer.pin_source_sprite_texture(art.object,0,art.frame);
            }
        }
        renderer.set_source_texture_reservation(false);

        if (world_ready_) {
            // WorldGrid codes 12/13/14 are the original procedural road
            // network. They must be drawn before buildings and trees, or
            // even a correctly loaded ground sheet shows an empty wilderness.
            if (!renderer.draw_source_road_grid(world_,
                    camera_x,camera_y,view_w,view_h,world_.generation_level())) {
                renderer.draw_text("ORIGINAL ROAD TILES FAILED TO LOAD",
                                   camera_x+12.0f,camera_y+26.0f,0.30f);
            }
            // Tilemap objects are not sprite objects. Without their exact
            // original RLE cells, beaches/water/forests appear empty even
            // if all PNG files are successfully converted to 3DS textures.
            if (!renderer.draw_original_environment_tilemaps(
                    camera_x,camera_y,view_w,view_h)) {
                renderer.draw_text("ORIGINAL ENVIRONMENT TILES FAILED TO LOAD",
                                   camera_x+12.0f,camera_y+40.0f,0.30f);
            }
            if (!renderer.draw_source_ponds(world_,camera_x,camera_y,view_w,view_h)) {
                renderer.draw_text("PROCEDURAL WATER TILES FAILED",
                                   camera_x+12.0f,camera_y+68.0f,0.30f);
            }
            // Original Game_events scatter source Tilemap object 230 per
            // generated location cell. These are real 30px sprites from
            // assets/gfx/ground_enviroment_tilemap.png, not placeholder art.
            if (!renderer.draw_source_procedural_environment(world_,
                    camera_x,camera_y,view_w,view_h)) {
                renderer.draw_text("PROCEDURAL TERRAIN TILES FAILED",
                                   camera_x+12.0f,camera_y+54.0f,0.30f);
            }
            const auto& special_terrain=world_.source_special_terrain();
            if(!special_terrain.empty() && !renderer.draw_source_special_terrain(
                    special_terrain,camera_x,camera_y,view_w,view_h,
                    minidayz::world_source::source_world_layer_depth(
                        special_terrain.layer,0,0))){
                renderer.draw_text("ORIGINAL SPECIAL TERRAIN FAILED",
                                   camera_x+12.0f,camera_y+82.0f,0.30f);
            }
        }

        if(!world_ready_)visible_world_placements_.clear();
            // Render the actual source Map layout in world coordinates.
            // Cull placements outside the camera rectangle to keep 3DS draw
            // cost bounded instead of drawing the entire 36k x 20k layout.
            const auto* source_map = minidayz::stage1::find_layout("Map");
            const auto source_map_index = source_map
                ? static_cast<std::uint16_t>(
                      source_map - minidayz::stage1::kLayoutTable)
                : 0;
            if(world_ready_)visibility_index_.query(camera_x,camera_y,view_w,view_h,
                                    visible_world_placements_);
            visible_world_placements_.erase(std::remove_if(
                visible_world_placements_.begin(),visible_world_placements_.end(),
                [&](std::uint32_t i){const auto* p=world_.placement(i);
                    return !p || !world_.source_placement_active(*p);}),
                visible_world_placements_.end());
            std::size_t world_source_requested=0;
            std::size_t world_source_drawn=0;
            std::size_t world_source_bad_frames=0;
            // Construct paints by Map layer and then instance creation order.
            // The source roof events can move an instance between layers:
            // sort the currently visible instances AFTER updating their layer.
            minidayz::world_source::source_sort_visible_layer_order(
                visible_world_placements_,[&](std::uint32_t id) noexcept {
                    const auto* placed=world_.placement(id);
                    return placed?placed->layer:std::uint16_t{0xffff};
                });
            std::size_t layer_begin=0,layer_end=0;
            std::size_t visible_slot=0;
        const auto draw_world_through=[&](std::uint16_t last_layer){
            for(;visible_slot<visible_world_placements_.size();++visible_slot) {
                const auto i=visible_world_placements_[visible_slot];
                const auto* placement=world_.placement(i);
                if(!placement)continue;
                if(placement->layer>last_layer)break;
                if(visible_slot>=layer_end){
                    layer_begin=visible_slot;
                    layer_end=visible_slot+1;
                    while(layer_end<visible_world_placements_.size()){
                        const auto* next=world_.placement(
                            visible_world_placements_[layer_end]);
                        if(!next || next->layer!=placement->layer)break;
                        ++layer_end;
                    }
                }
                // Original create_map_element can place gameplay artwork
                // on high Map layers. Require its exact source event UID
                // and art/layer pair rather than hiding those source frames
                // or admitting unrelated conditional GUI overlays.
                // Original source Tilemaps, Arrays and invisible trigger
                // objects must not be drawn as bogus marker rectangles.
                const auto* source_object =
                    minidayz::stage1::find_object(placement->object);
                if (!source_object || source_object->type != 18) continue;
                // Root Sprite404 is ach_city_counter-sheet0.png: a tiny
                // magenta gameplay REGION MARKER, not building artwork.
                // Construct creates it as a 1000x1000 area on Buildings41;
                // drawing that counter as a sprite produced the enormous
                // solid purple blocks visible in Manic Emu screenshots.
                // Keep the placement and UID for source achievements/
                // proximity logic, but never submit its pixels to the GPU.
                if (minidayz::world_source::source_world_logic_marker_not_art(
                        placement->object) ||
                    minidayz::world_source::source_world_preview_needs_live_event(
                        placement->object)) continue;
                const auto* source_layer = source_map
                    ? minidayz::stage1::find_layer(
                          source_map_index, placement->layer)
                    : nullptr;
                // Root source object241 lives on Sunset_Dawn, not the
                // generic GUI/browser overlays. Resolve the Map layer NAME
                // so rebuilt original-source layer indices stay correct.
                if(!source_layer ||
                   (placement->layer>=44 &&
                    !minidayz::world_source::source_world_high_layer_gameplay_art(
                        placement->object,source_layer->name,
                        placement->source_uid)))continue;
                if (source_layer && !source_layer->visible) continue;
                // Root night layer visibility events hide its children during daylight.
                if(placement->layer==46 && !night_layer_visible)continue;
                // Sprite663 is a destination-out mask, not visible foreground art.
                // Its source pixels are consumed by draw_source_night_mask below.
                if(placement->layer==46 && placement->object==663)continue;
                if (source_layer &&
                    (std::strstr(source_layer->name, "respawn") ||
                     std::strstr(source_layer->name, "_resp") ||
                     std::strstr(source_layer->name, "points"))) continue;
                // Original UI player sprite belongs to runtime-controlled
                // survivor rendering below, not a permanent source Map image.
                if (placement->layer == 32 || placement->opacity <= 0.0f)
                    continue;
                // Gate 1527 decoded base_door/base_window sheets are not in
                // assets/gfx yet. Keep state/collision/UI active without
                // drawing a guessed placeholder image.
                if (placement->object ==
                    minidayz::world_source::kSourceGateObject) continue;
                // The original variant112 shadow has an intentional zero
                // height (SetHeight(s2.Y-s1.Y)). Do not stretch a zero-area
                // source object back to its full atlas frame in rendering.
                if (placement->object==347 && placement->height==0.0f)continue;
                // Use the original Construct instance position and frame
                // coordinates. Width and height may be scaled differently:
                // a single scale_x for both axes distorted buildings,
                // foliage, vehicles and authored world decorations.
                const float px = placement->x;
                const float py = placement->y;
                const float authored_sx = placement->scale_x != 0.0f
                    ? placement->scale_x : 1.0f;
                const auto key=std::tuple<std::uint16_t,std::uint16_t,std::uint32_t>{
                    placement->object,placement->source_animation,placement->source_frame};
                const auto* begin=minidayz::stage1::kSpriteFrames;
                const auto* end=begin+minidayz::stage1::kSpriteFrameCount;
                const auto* sprite=std::lower_bound(begin,end,key,
                    [](const minidayz::stage1::SpriteFrameDef& item,
                       const auto& wanted){
                        return std::tuple<std::uint16_t,std::uint16_t,std::uint32_t>{
                            item.object,item.animation,item.frame}<wanted;
                    });
                const bool source_frame_valid =
                    sprite!=end && sprite->object==placement->object &&
                    sprite->animation==placement->source_animation &&
                    sprite->frame==placement->source_frame;
                const float sx=source_frame_valid && sprite->width>0.0f &&
                        placement->width>0.0f
                    ? std::copysign(placement->width/sprite->width,authored_sx)
                    : authored_sx;
                const float sy=source_frame_valid && sprite->height>0.0f &&
                        placement->height>0.0f
                    ? placement->height/sprite->height : std::fabs(authored_sx);
                if(!source_frame_valid)++world_source_bad_frames;
                if (source_frame_valid) {
                    if (!minidayz::terrain::source_sprite_in_view(
                        px,py,sprite->width,sprite->height,
                        sprite->origin_x,sprite->origin_y,sx,sy,
                        placement->angle*0.01745329251994329577f,
                        camera_x,camera_y,view_w,view_h)) continue;
                } // Keep unknown frame dimensions visible for diagnostics.
                // Manic Emu confirms larger Z is in front. The original
                // Map 31 Buildings_bg stays behind the player, while 41
                // Buildings and 43 Trees stay above. Distinct depths also
                // preserve the original insertion order WITHIN each layer
                // instead of relying on undefined equal-depth GPU ordering.
                const bool tree_over_player=p.alive &&
                    minidayz::terrain::source_tree_occludes_player(
                        *placement,p.x,p.y);
                const float layer_depth=minidayz::terrain::source_tree_render_depth(
                    minidayz::world_source::source_world_layer_depth(
                        placement->layer,visible_slot-layer_begin,layer_end-layer_begin),
                    minidayz::stage1::source_player_layer_depth(
                        minidayz::stage1::kSourcePlayerLayer),
                    tree_over_player);
                ++world_source_requested;
                if (renderer.draw_source_sprite(placement->object,
                        placement->source_animation, placement->source_frame,
                        px, py, sx, sy, layer_depth,
                        placement->angle * 0.01745329251994329577f,
                        tree_over_player ? std::min(placement->opacity,0.36f)
                                         : placement->opacity,
                        i<source_foundation_tint_.size() && source_foundation_tint_[i]?
                            0.5f:1.0f)) {
                    ++world_source_drawn;
                }
                // Original object 1540 flag cloth is derived from pole 1539
                // var0/var4; wave loops 3 frames at 4 fps at x+1.5, y-41.
                if(placement->object==minidayz::world_source::kSourceFlagPoleObject &&
                   placement->source_variable_0!=0){
                    const auto wave=minidayz::world_source::source_flag_cloth_frame(
                        source_flag_cloth_elapsed_);
                    (void)renderer.draw_source_flag_cloth(
                        placement->source_variable_4,wave,
                        px+minidayz::world_source::kSourceFlagClothOffsetX,
                        py-minidayz::world_source::kSourceFlagClothOffsetY,
                        1.0f,1.0f,layer_depth,0.0f,
                        tree_over_player ? std::min(placement->opacity,0.36f)
                                         : placement->opacity);
                }
            }

        };

        // Original Map order: base17, drops18, NPC29, player32..39,
        // foreground Buildings41, Trees43, then Rain44 and night46.
        // Submit back-to-front as well as using depth: alpha blending
        // otherwise loses background pixels beneath translucent sprites.
        draw_world_through(1);
        for(std::size_t vi=0;vi<source_c4_visuals_.size();++vi){
            const auto& visuals=source_c4_visuals_[vi];
            if(!visuals.active)continue;
            const float opacity=minidayz::items::SourceC4::visual_opacity(
                visuals.elapsed,0.0f,
                minidayz::items::SourceC4::kHoleFadeSeconds);
            if(opacity<=0.0f)continue;
            (void)renderer.draw_source_sprite(
                minidayz::items::SourceC4::kHoleObject,0,0,
                visuals.x,visuals.y,1.0f,1.0f,
                minidayz::world_source::source_dynamic_layer_depth(
                    minidayz::items::SourceC4::kHoleLayer,vi,
                    source_c4_visuals_.size()),0.0f,opacity);
        }
        draw_world_through(17);
        for (std::size_t i = 0; i < tents_.tent_count(); ++i) {
            const auto* tent = tents_.tent(i);
            if (!tent || tent->x < camera_x - 49.0f ||
                tent->x > camera_x + view_w + 49.0f ||
                tent->y < camera_y - 65.0f ||
                tent->y > camera_y + view_h + 65.0f) continue;
            (void)renderer.draw_source_sprite(398,0,0,tent->x,tent->y,
                1.0f,1.0f,minidayz::world_source::source_dynamic_layer_depth(17,i,tents_.tent_count()));
        }
        draw_world_through(18);
        for(std::size_t i=0;i<source_bleeding_decals_.size();++i){
            const auto& blood=source_bleeding_decals_.at_in_creation_order(i);
            if(blood.remaining<=0.0f || blood.x<camera_x-24.0f ||
               blood.x>camera_x+view_w+24.0f || blood.y<camera_y-24.0f ||
               blood.y>camera_y+view_h+24.0f)continue;
            const float depth=minidayz::world_source::source_dynamic_layer_depth(
                18,i,source_bleeding_decals_.size()+stashes_.count()+ground_loot_.count());
            (void)renderer.draw_source_sprite(251,0,blood.frame,blood.x,blood.y,
                1.0f,1.0f,depth,blood.angle,blood.opacity());
        }
        for (std::size_t i = 0; i < stashes_.count(); ++i) {
            const auto* stash = stashes_.stash(i);
            if (!stash || stash->x < camera_x - 24.0f ||
                stash->x > camera_x + view_w + 24.0f ||
                stash->y < camera_y - 24.0f ||
                stash->y > camera_y + view_h + 24.0f) continue;
            (void)renderer.draw_source_sprite(995,0,1,stash->x,stash->y,1.0f,1.0f,
                minidayz::world_source::source_dynamic_layer_depth(18,source_bleeding_decals_.size()+i,
                    source_bleeding_decals_.size()+stashes_.count()+ground_loot_.count()));
        }

        for (std::size_t i = 0; i < ground_loot_.count(); ++i) {
            const auto* loot = ground_loot_.entry(i);
            if (!loot || loot->x < camera_x - 24.0f ||
                loot->x > camera_x + view_w + 24.0f ||
                loot->y < camera_y - 24.0f ||
                loot->y > camera_y + view_h + 24.0f) continue;
            const float depth=minidayz::world_source::source_dynamic_layer_depth(
                18,source_bleeding_decals_.size()+stashes_.count()+i,
                source_bleeding_decals_.size()+stashes_.count()+ground_loot_.count());
            renderer.draw_solid_rect(loot->x-4,loot->y-2,8,4,
                                     C2D_Color32(40,34,23,205),depth-0.0001f);
            if (!renderer.draw_item_icon(loot->item.item_id,loot->x,loot->y,
                                         18.0f,18.0f,depth,0.0f,true)) {
                const auto icon=minidayz::items::ui::original_gui_icon(loot->item.item_id);
                if (icon.object==65535 || !renderer.draw_source_sprite_fitted(
                        icon.object,0,icon.frame,loot->x-8,loot->y-8,16,16,depth))
                    renderer.draw_solid_rect(loot->x-3,loot->y-3,6,6,
                                             C2D_Color32(218,184,114,255),depth);
            }
        }

        // Original object 262 campfires: animation "on" (15 fps, 4 frames)
        // while burning and static frame 0 of "off" when unlit.
        for(int i=0;i<source_campfires_.count();++i){
            const auto* fire=source_campfires_.at(i);
            if(!fire || fire->x<camera_x-24.0f || fire->x>camera_x+view_w+24.0f ||
               fire->y<camera_y-32.0f || fire->y>camera_y+view_h+32.0f) continue;
            const auto base=source_bleeding_decals_.size()+stashes_.count()+ground_loot_.count();
            const float depth=minidayz::world_source::source_dynamic_layer_depth(
                18,base+static_cast<std::size_t>(i),
                base+static_cast<std::size_t>(source_campfires_.count()));
            if(!renderer.draw_source_animation(
                    minidayz::items::SourceCampfire::kObject,fire->lit?"on":"off",
                    source_campfires_.source_frame(*fire),fire->x,fire->y,
                    1.0f,1.0f,depth))
                renderer.draw_solid_rect(fire->x-5.0f,fire->y-5.0f,10.0f,10.0f,
                    C2D_Color32(226,120,40,255),depth);
        }

        // Step 4B runtime source objects (farm crops, berries, fish, generators,
        // airdrops, lights, corpses, animals, dog, ground cases/firearms).
        {
            using namespace minidayz::items;
            auto depth_slot=[&](std::size_t i,std::size_t count){
                return minidayz::world_source::source_dynamic_layer_depth(18,i,count+1);
            };
            for(std::size_t i=0;i<kStep4bMaxFarms;++i){
                const auto& farm=step4b_.farms[i];
                if(!farm.active)continue;
                if(farm.x<camera_x-32.0f || farm.x>camera_x+view_w+32.0f ||
                   farm.y<camera_y-32.0f || farm.y>camera_y+view_h+32.0f)continue;
                const std::uint16_t crop=farm.plot.crop_type==kSourceFarmCropTypeOne?561u:
                    farm.plot.crop_type==kSourceFarmCropTypeTwo?559u:560u;
                (void)renderer.draw_source_sprite(crop,0,
                    static_cast<std::uint32_t>(std::max(0,static_cast<int>(farm.plot.frame))),
                    farm.x,farm.y,1.0f,1.0f,depth_slot(i,kStep4bMaxFarms));
            }
            for(std::size_t i=0;i<kStep4bMaxBerries;++i){
                const auto& berry=step4b_.berries[i];
                if(!berry.active)continue;
                if(berry.x<camera_x-32.0f || berry.x>camera_x+view_w+32.0f ||
                   berry.y<camera_y-32.0f || berry.y>camera_y+view_h+32.0f)continue;
                (void)renderer.draw_source_sprite(kSourceBerryBushObject,
                    static_cast<std::uint16_t>(berry.bush.color),berry.bush.frame,
                    berry.x,berry.y,1.0f,1.0f,depth_slot(i,kStep4bMaxBerries));
            }
            for(std::size_t i=0;i<kStep4bMaxFish;++i){
                const auto& fish=step4b_.fish[i];
                if(!fish.active)continue;
                if(fish.x<camera_x-48.0f || fish.x>camera_x+view_w+48.0f ||
                   fish.y<camera_y-48.0f || fish.y>camera_y+view_h+48.0f)continue;
                (void)renderer.draw_source_sprite(kSourceFishingFishObject,0,0,
                    fish.x,fish.y,1.0f,1.0f,depth_slot(i,kStep4bMaxFish));
            }
            for(std::size_t i=0;i<kStep4bMaxGenerators;++i){
                const auto& gen=step4b_.generators[i];
                if(!gen.active)continue;
                if(gen.x<camera_x-32.0f || gen.x>camera_x+view_w+32.0f ||
                   gen.y<camera_y-32.0f || gen.y>camera_y+view_h+32.0f)continue;
                (void)renderer.draw_source_sprite(1179,
                    0,source_generator_active(gen.state_var5)?1u:0u,
                    gen.x,gen.y,1.0f,1.0f,depth_slot(i,kStep4bMaxGenerators));
            }
            for(std::size_t i=0;i<kStep4bMaxAirdrops;++i){
                const auto& drop=step4b_.airdrops[i];
                if(!drop.active)continue;
                if(drop.crate_spawned){
                    (void)renderer.draw_source_sprite(796,0,0,
                        drop.crate_x,drop.crate_y,1.0f,1.0f,
                        depth_slot(i,kStep4bMaxAirdrops));
                }else if(drop.call.phase==source_airdrop::Phase::falling &&
                         drop.falling_active){
                    (void)renderer.draw_source_sprite(711,0,0,
                        drop.call.falling_x,drop.fall_y,1.0f,1.0f,
                        depth_slot(i,kStep4bMaxAirdrops));
                }else if(drop.call.phase==source_airdrop::Phase::landing_wait){
                    (void)renderer.draw_source_sprite(987,0,0,
                        drop.call.marker_x,drop.call.marker_y,1.0f,1.0f,
                        depth_slot(i,kStep4bMaxAirdrops));
                }
            }
            for(std::size_t i=0;i<kStep4bMaxLights;++i){
                const auto& light=step4b_.lights[i];
                if(!light.active)continue;
                if(light.x<camera_x-48.0f || light.x>camera_x+view_w+48.0f ||
                   light.y<camera_y-48.0f || light.y>camera_y+view_h+48.0f)continue;
                (void)renderer.draw_source_sprite(1424,0,light.frame,
                    light.x,light.y,1.0f,1.0f,
                    depth_slot(i,kStep4bMaxLights));
            }
            for(std::size_t i=0;i<kStep4bMaxCorpses;++i){
                const auto& corpse=step4b_.corpses[i];
                if(!corpse.active)continue;
                (void)renderer.draw_source_sprite(corpse.corpse_object,0,0,
                    corpse.x,corpse.y,1.0f,1.0f,
                    depth_slot(i,kStep4bMaxCorpses));
            }
            for(std::size_t i=0;i<kStep4bMaxAnimals;++i){
                const auto& animal=step4b_.animals[i];
                if(!animal.active)continue;
                (void)renderer.draw_source_sprite(1222,0,animal.species?5u:0u,
                    animal.x,animal.y,1.0f,1.0f,
                    depth_slot(i,kStep4bMaxAnimals));
            }
            if(step4b_.dog.perk_dog){
                (void)renderer.draw_source_sprite(895,0,0,
                    step4b_.dog_x,step4b_.dog_y,1.0f,1.0f,0.40f);
                if(step4b_.dog.dog_zb1)
                    (void)renderer.draw_source_sprite(1074,0,0,
                        step4b_.dog_x,step4b_.dog_y,1.0f,1.0f,0.41f);
                if(step4b_.dog.dog_zb2)
                    (void)renderer.draw_source_sprite(1075,0,0,
                        step4b_.dog_x,step4b_.dog_y,1.0f,1.0f,0.42f);
            }
            for(std::size_t i=0;i<kStep4bMaxGroundItems;++i){
                const auto& ground=step4b_.ground_items[i];
                if(!ground.active)continue;
                if(ground.x<camera_x-32.0f || ground.x>camera_x+view_w+32.0f ||
                   ground.y<camera_y-32.0f || ground.y>camera_y+view_h+32.0f)continue;
                const float depth=depth_slot(i,kStep4bMaxGroundItems);
                if(ground.object==1160 || ground.object==1180 ||
                   ground.is_firearm || ground.item_id){
                    const std::uint16_t item=ground.is_firearm?ground.item_id:
                        ground.object==1160?kSourceWeaponCaseItemId:
                        ground.object==1180?kSourcePistolHolsterItemId:
                        static_cast<std::uint16_t>(ground.object);
                    if(!renderer.draw_item_icon(item,ground.x,ground.y,
                          18.0f,18.0f,depth,0.0f,true))
                        (void)renderer.draw_source_sprite(ground.object?ground.object:1160,
                            0,0,ground.x,ground.y,1.0f,1.0f,depth);
                }else if(ground.object){
                    (void)renderer.draw_source_sprite(ground.object,0,0,
                        ground.x,ground.y,1.0f,1.0f,depth);
                }
            }
            for(std::size_t i=0;i<kStep4bMaxDogGround;++i){
                const auto& ground=step4b_.dog_ground[i];
                if(!ground.active || !ground.item.visible ||
                   ground.item.opacity<=0 || !ground.item.item_id)continue;
                (void)renderer.draw_item_icon(ground.item.item_id,
                    ground.item.x,ground.item.y,18.0f,18.0f,0.40f,0.0f,true);
            }
        }

        if(!p.alive)draw_player(false);
        draw_world_through(29);
        draw_npcs();
        draw_world_through(31);
        if(p.alive)draw_player(false);
        // Source shot particles: shell 523/524, muzzle dust 526, muzzle flash
        // 527 and ground hit 591. Frames follow the source animation speed
        // (10 fps shells/ground hit, 24 fps muzzle flash).
        for(const auto& particle:source_shot_particles_){
            if(particle.lifetime<=0.0f)continue;
            if(particle.x<camera_x-8.0f || particle.x>camera_x+view_w+8.0f ||
               particle.y<camera_y-8.0f || particle.y>camera_y+view_h+8.0f)
                continue;
            const std::uint32_t frame=
                minidayz::items::source_shot_particle_frame(
                    particle.object,particle.age);
            const float opacity=std::max(0.0f,
                1.0f-particle.age/particle.lifetime);
            (void)renderer.draw_source_sprite(particle.object,0,frame,
                particle.x,particle.y,1.0f,1.0f,
                minidayz::stage1::source_player_layer_depth(
                    minidayz::stage1::kSourcePlayerWeaponLayer)+0.002f,
                0.0f,opacity);
        }
        for(std::size_t vi=0;vi<source_c4_visuals_.size();++vi){
            const auto& visuals=source_c4_visuals_[vi];
            if(!visuals.active)continue;
            using SourceC4=minidayz::items::SourceC4;
            const float depth=minidayz::world_source::
                source_dynamic_layer_depth(SourceC4::kGroundBurstLayer,vi,
                                          source_c4_visuals_.size());
            const float ground_opacity=SourceC4::visual_opacity(
                visuals.elapsed,SourceC4::kGroundBurstWaitSeconds,
                SourceC4::kGroundBurstFadeSeconds);
            if(ground_opacity>0.0f)
                (void)renderer.draw_source_sprite(
                    SourceC4::kGroundBurstObject,0,
                    SourceC4::visual_frame(visuals.elapsed,
                        SourceC4::kGroundBurstFps,
                        SourceC4::kGroundBurstFrames),
                    visuals.x,visuals.y,1.0f,1.0f,depth,0.0f,
                    ground_opacity);
            const float car_opacity=SourceC4::visual_opacity(
                visuals.elapsed,SourceC4::kCarBurstWaitSeconds,
                SourceC4::kCarBurstFadeSeconds);
            if(car_opacity>0.0f)
                (void)renderer.draw_source_sprite(
                    SourceC4::kCarBurstObject,0,
                    SourceC4::visual_frame(visuals.elapsed,
                        SourceC4::kCarBurstFps,SourceC4::kCarBurstFrames),
                    visuals.x,visuals.y,1.0f,1.0f,depth,0.0f,
                    car_opacity);
        }
        draw_world_through(37);
        if(smoke_age_<1.2f){
            const float opacity=smoke_age_<0.2f ? smoke_age_/0.2f : 1.2f-smoke_age_;
            for(const auto& particle:cigarette_smoke_)
                (void)renderer.draw_source_sprite(579,0,0,
                    smoke_x_+particle.dx*smoke_age_,smoke_y_+particle.dy*smoke_age_,
                    1.0f,1.0f,minidayz::world_source::source_world_layer_depth(37,0,1),
                    particle.rotation,opacity);
        }
        draw_world_through(41);
        if(world_ready_){
            // Root event 622329722190205 also emits the original
            // object317 from test_bullet_hit-sheet0.png on Buildings41,
            // before Wait(1) and item50/hide restitution.
            if(source_bed_dismantle_.runtime_uid) {
                const auto* dying=world_.placement(source_bed_dismantle_.index);
                if(dying && dying->runtime_uid==source_bed_dismantle_.runtime_uid)
                    (void)renderer.draw_source_sprite(317,0,0,
                        dying->x,dying->y,1.0f,1.0f,
                        minidayz::world_source::source_world_layer_depth(41,0,1));
            }

            // The original Building_mode(12) spawns object573 Ghost frame12
            // on Buildings layer41; use its exact original atlas rectangle.
            if(source_bed_build_.active) {
                const auto& ghost=source_bed_build_;
                const bool flag=ghost.variant==minidayz::world_source::kSourceFlagBuildVariant;
                const bool wire=ghost.variant==2 || ghost.variant==3;
                const bool valid=flag ? flag_pole_site_valid(ghost.x,ghost.y) :
                    wire ? wire_site_valid(ghost.x,ghost.y,ghost.variant==3) :
                    source_bed_build_site_valid(ghost.x,ghost.y);
                if(!wire || !ghost.confirmed)(void)renderer.draw_source_sprite(
                    minidayz::world_source::kSourceBedGhostObject,0,
                    flag?minidayz::world_source::kSourceFlagGhostFrame:
                        wire?ghost.variant:minidayz::world_source::kSourceBedGhostFrame,
                    ghost.x,ghost.y,1.0f,1.0f,
                    minidayz::world_source::source_world_layer_depth(41,0,1),
                    0.0f,valid?0.90f:0.45f);
                renderer.draw_text(
                    flag ? (ghost.confirmed?"FLAG POLE: BUILDING (1s)":
                            valid?"A PLACE / B CANCEL":"FLAG POLE: INVALID SITE") :
                    wire ? (ghost.confirmed?"DEPLOYING WIRE":"X ROTATE / A PLACE / B CANCEL") :
                    ghost.confirmed?"BED: BUILDING (3s)":
                    valid?"A PLACE / B CANCEL":"NEAR HOUSE WALL: A CHECK",
                    ghost.x-45.0f,ghost.y-34.0f,0.18f);
            }

            // Bridge source features are separate from native placement records.
            // Bunker feature975 is z_spawner metadata, not entrance art.
            for (std::size_t i = 0; i < world_.feature_count(); ++i) {
                const auto* feature = world_.feature(i);
                if (!feature) continue;
                const bool bridge = feature->kind ==
                    minidayz::WorldFeatureKind::Bridge &&
                    (feature->variant & 1u) != 0u;
                if (!bridge || minidayz::world_source::source_world_logic_marker_not_art(feature->source_object)) continue;
                const auto* object =
                    minidayz::stage1::find_object(feature->source_object);
                if (!object || object->type != 18) continue;
                const float x = feature->position.x;
                const float y = feature->position.y;
                if (x < camera_x - 128.0f || x > camera_x + view_w + 128.0f ||
                    y < camera_y - 128.0f || y > camera_y + view_h + 128.0f)
                    continue;
                (void)renderer.draw_source_sprite(
                    feature->source_object, 0, 0, x, y,
                    1.0f, 1.0f, minidayz::world_source::source_world_layer_depth(feature->source_layer,0,1));
            }
        }
        for (std::size_t i = 0; i < tents_.tent_count(); ++i) {
            const auto* tent = tents_.tent(i);
            if (!tent || tent->x < camera_x - 49.0f ||
                tent->x > camera_x + view_w + 49.0f ||
                tent->y < camera_y - 65.0f ||
                tent->y > camera_y + view_h + 65.0f) continue;
            // Root deployment events 297398672474814 / 1391504325547996:
            // Sprite398 is the base; Sprite397 is the separate roof.
            // The renderer selects each original atlas rectangle (49x65),
            // never the entire civilian_tent_deploy_up sprite sheet.
            minidayz::WorldPlacement roof{};
            roof.object=397;
            roof.x=tent->x;roof.y=tent->y;
            roof.width=49.0f;roof.height=65.0f;
            roof.scale_x=1.0f;
            const minidayz::WorldPoint actor{player_.state().x,player_.state().y};
            // Root events 3450973739819458 / 8566394378489923.
            // Exact source frame vertices relative to its (25,33) hotspot:
            // (-25,-33), (12,-33), (12,32), (-25,32).
            const bool overlap=actor.x+15.0f>=roof.x-25.0f &&
                               actor.x-15.0f<=roof.x+12.0f &&
                               actor.y+15.0f>=roof.y-33.0f &&
                               actor.y-15.0f<=roof.y+32.0f;
            (void)renderer.draw_source_sprite(397,0,0,tent->x,tent->y,
                                               1.0f,1.0f,minidayz::world_source::source_dynamic_layer_depth(41,i,tents_.tent_count()),0.0f,
                                               overlap?0.25f:1.0f);
        }

        draw_world_through(43);
        if (rain_timer_.active()) {
            (void)renderer.draw_source_sprite_fitted(
                minidayz::stage1::kOriginalRainFadeArt.object,
                minidayz::stage1::kOriginalRainFadeArt.animation,
                minidayz::stage1::kOriginalRainFadeArt.frame,
                camera_x, camera_y, view_w, view_h,
                minidayz::world_source::source_world_layer_depth(44,0,0));
        }
        draw_world_through(45);
        if (night_layer_visible && !renderer.draw_source_night_mask(world_,
                visible_world_placements_,camera_x,camera_y,night_opacity,
                minidayz::world_source::source_world_layer_depth(46,0,0))) {
            (void)renderer.draw_source_sprite_fitted(
                minidayz::stage1::kOriginalNightOverlayArt.object,
                minidayz::stage1::kOriginalNightOverlayArt.animation,
                minidayz::stage1::kOriginalNightOverlayArt.frame,
                camera_x, camera_y, view_w, view_h,
                minidayz::world_source::source_world_layer_depth(46,0,0),night_opacity);
        }
        for(std::size_t vi=0;vi<source_c4_visuals_.size();++vi){
            const auto& visuals=source_c4_visuals_[vi];
            if(!visuals.active)continue;
            using SourceC4=minidayz::items::SourceC4;
            const float opacity=SourceC4::visual_opacity(
                visuals.elapsed,0.0f,SourceC4::kMuzzleFlashFadeSeconds);
            if(opacity<=0.0f)continue;
            (void)renderer.draw_source_sprite(SourceC4::kMuzzleFlashObject,
                0,0,visuals.x,visuals.y,1.0f,1.0f,
                minidayz::world_source::source_dynamic_layer_depth(
                    SourceC4::kMuzzleFlashLayer,vi,
                    source_c4_visuals_.size()),0.0f,opacity);
        }
        draw_world_through(0xffff);
        // Original GUI Color_effect Sprite971 is pinned to the view, above Map/night.
        // The original 2.5-device-size rectangle covers the entire viewport.
        if(twilight_fade_.opacity()>0.0f)
            (void)renderer.draw_source_sprite_fitted(
                minidayz::items::SourceTwilightFade::kObject,0,twilight_fade_.frame(),
                camera_x,camera_y,view_w,view_h,0.82f,twilight_fade_.opacity());
        renderer.set_world_sprite_stats(
            visible_world_placements_.size(),world_source_requested,
            world_source_drawn,world_source_bad_frames);
        // Original Mag_reload pins t640 to the survivor and t641 to
        // t640's Imagepoint 1 (x=13,y=18; origin x=12,y=85).
        if(reload_timeline_.busy() && p.alive){
            (void)renderer.draw_source_sprite(640,0,0,p.x,p.y,1.0f,1.0f,0.87f);
            (void)renderer.draw_source_sprite(641,0,reload_timeline_.frame(),
                p.x+1.0f,p.y-67.0f,1.0f,1.0f,0.88f);
        }
        render_original_survival_hud(renderer);
        render_nearby_item_label(renderer,camera_x,camera_y);
    }

private:
    const minidayz::items::SourceReloadRule* equipped_reload_rule(bool quick) const noexcept {
        using namespace minidayz::items;
        const auto weapon=quick ? equipment_.quick_pistol() : equipment_.equipped(EquipmentSlot::weapon);
        const auto loaded=equipment_.loaded_ammo(quick);
        if (loaded.ammo) return source_reload_rule(weapon,loaded.ammo);
        for (const auto& rule : kSourceReloadRules)
            if (rule.weapon==weapon) return &rule;
        return nullptr;
    }

    void draw_world_clock(minidayz::Renderer& renderer) const noexcept {
        // Source Timer_Hours / Timer_Minutes are formatted with leading zeros
        // for the live HUD text (t287, action UID 1678749694532307).
        char time[8]{};
        std::snprintf(time,sizeof(time),"%02u:%02u",
                      day_night_.hour(),day_night_.minute());
        // t287 is pinned to t196, the original clock background sprite.
        if (renderer.draw_source_sprite_fitted(196,0,0,340,3,59,24,0.88f))
            renderer.draw_text(time,357,7,0.43f,C2D_Color32(34,29,23,255));
        else {
            renderer.draw_solid_rect(347,7,46,16,C2D_Color32(31,28,23,230),0.88f);
            renderer.draw_text(time,353,7,0.43f);
        }
    }

    void render_original_survival_hud(minidayz::Renderer& renderer) noexcept {
        renderer.reset_camera();
        const auto& p=player_.state();
        // GUI_controls original coordinates; 0.5x display projection, centered
        // across 400px. Source Update_Stats UID 6090484104052963 scales body
        // temperature, food, water and blood by .72 (normal 100-point state).
        // Temperature is actor var16, NOT the signed weather exposure.
        const auto x=[](float source){return 60.0f+(source-261.0f)*0.5f;};
        const auto y=[](float source){return 3.0f+(source-9.0f)*0.5f;};
        const auto art=[&](std::uint16_t object,std::uint32_t frame,float sx,
                           float sy,float w,float h,float depth){
            (void)renderer.draw_source_sprite_fitted(object,0,frame,
                x(sx),y(sy),w*0.5f,h*0.5f,depth);
        };
        const auto bar=[&](std::uint16_t object,float sx,float sy,float value){
            const float w=std::clamp(value,0.0f,100.0f)*0.72f;
            if(w>0.0f) art(object,0,sx,sy,w,10.0f,0.91f);
        };
        // Draw the source fill strips behind the original GUI panel frames.
        bar(2,304,23,p.health);
        bar(8,438,23,p.thirst);
        bar(3,584,24,p.hunger);
        bar(11,743,24,p.temperature);
        art(0,0,261,9,120,40,0.92f);
        art(0,1,395,9,120,40,0.92f);
        art(0,2,541,10,120,40,0.92f);
        art(0,3,700,10,120,40,0.92f);
        // Original status icons and two-frame starvation/dehydration/cold
        // state from Player stats / States and Update_Stats.
        art(20,p.hunger<=0.0f?1u:0u,553,14,28,36,0.94f);
        art(21,p.thirst<=0.0f?1u:0u,411,13,22,34,0.94f);
        art(23,p.temperature<=0.0f?1u:0u,716,14,22,36,0.94f);
        // Flash(0.5,0.5,1) starts hidden on each original bleed tick.
        if(p.bleeding>0.0f && source_bleed_flash_started_ &&
           source_bleeding_tick_elapsed_>=0.5f)art(15,0,331,16,14,22,0.95f);
        if(p.infection>0.0f || source_survival_.immune())
            (void)renderer.draw_source_sprite_fitted(440,source_survival_.immune()?1:0,0,
                x(347),y(15),13,15,0.95f);
        if(source_survival_.smoked_seconds()>0.0f){
            const auto frame=minidayz::stage1::source_object_animation_frame(
                1021,0,60.0f-source_survival_.smoked_seconds());
            art(1021,frame,454,5,40,40,0.95f);
            art(1021,frame,601,6,40,40,0.95f);
        }
        if(source_survival_.cold_sick())art(1111,0,848,6,32,32,0.95f);
        // Original GUI_controls instance 2357, object1185 (LP icon).
        if(source_survival_.isolated()){
            const auto frame=minidayz::stage1::source_equipment_animation_frame(
                1186,"gl",240.0f-source_survival_.snapshot().isolation_cycle_seconds);
            art(1186,frame,386,53,32,32,0.95f);
        }
        if(source_survival_.radiation_medication_active())art(1185,0,361,31,26,30,0.95f);
        if(source_survival_.contaminated()){
            const auto frame=minidayz::stage1::source_equipment_animation_frame(1132,"wr",
                source_survival_.contamination_animation_elapsed());
            art(1132,frame,824,75,32,32,0.95f);
        }
        // Source t17 regeneration indicator is authored on GUI_controls.
        // Actual passive-healing guards determine frame1/2, not health
        // percentage alone; inactive vitamin Waits still use original frame2.
        const bool eligible=minidayz::items::source_regeneration_conditions_met(
            source_survival_.regeneration_conditions(p));
        art(17,eligible?(source_survival_.regenerating()?2u:1u):0u,263,13,38,34,0.95f);
        // Original temperature trend frames: 0 cooling, 1 warming.
        if(p.temperature>0.0f && source_weather_exposure_!=0.0f)
            art(16,source_weather_exposure_>0.0f?1u:0u,754,42,24,26,0.95f);
        render_source_compass(renderer);
        draw_world_clock(renderer);
        // The active firearm's loaded count is available during play too.
        if (const auto* rule=equipped_reload_rule(active_quick_pistol_)) {
            const auto active_weapon=active_quick_pistol_
                ? equipment_.quick_pistol()
                : equipment_.equipped(minidayz::items::EquipmentSlot::weapon);
            const bool auto_mode=minidayz::items::source_fire_mode_group(active_weapon)
                !=minidayz::items::SourceFireModeGroup::none &&
                source_fire_modes_.is_auto(active_weapon);
            char label[40]{};
            std::snprintf(label,sizeof(label),"%s %u/%u%s",
                reload_timeline_.busy()?"RELOAD":"AMMO",
                static_cast<unsigned>(equipment_.loaded_ammo(active_quick_pistol_).count),
                static_cast<unsigned>(minidayz::items::source_apply_weapon_capacity(
                    active_weapon,equipment_.weapon_state(active_quick_pistol_),
                    source_reload_capacity(*rule,
                        equipment_.weapon_state(active_quick_pistol_).belt))),
                auto_mode?" AUTO":"");
            renderer.draw_solid_rect(290,31,auto_mode?122:102,16,
                C2D_Color32(31,28,23,230),0.89f);
            renderer.draw_text(label,295,32,0.32f);
        }
        if(source_combat_feedback_seconds_>0.0f && source_combat_feedback_[0])
            renderer.draw_text(source_combat_feedback_,8,41,0.26f,
                C2D_Color32(255,225,120,255));
        // Gameplay notifications must remain accessible after moving the HUD.
        if(item_use_runtime_.busy()){
            char treatment[48]{};
            std::snprintf(treatment,sizeof(treatment),"%.1fs",
                static_cast<double>(item_use_runtime_.remaining()));
            renderer.draw_text(treatment,8.0f,29.0f,0.22f);
        } else if(source_furniture_feedback_seconds_>0.0f &&
                  (source_furniture_feedback_==kMissingIgnitionMessage ||
                   source_furniture_feedback_==kIncompatibleLinerMessage ||
                   source_furniture_feedback_==kIsolationGearMessage ||
                   source_furniture_feedback_==kIsolationCooldownMessage))
            renderer.draw_text(source_furniture_feedback_,8,29,0.22f,C2D_Color32(255,0,0,255));
        else if(near_bunker_entrance()) renderer.draw_text("A: ENTER BUNKER",8,29,0.22f);
        else if(near_bridge_platform()) renderer.draw_text("A: ENTER BRIDGE",8,29,0.22f);
        else if(source_furniture_feedback_seconds_>0.0f && source_furniture_feedback_)
            renderer.draw_text(source_furniture_feedback_,8,29,0.22f);
    }

    void reserve_original_interface(minidayz::Renderer& renderer) noexcept {
        if(reload_timeline_.busy()){
            (void)renderer.pin_source_sprite_texture(640,0,0);
            (void)renderer.pin_source_sprite_texture(641,0,reload_timeline_.frame());
        }
        // The sprite cache is shared between TOP and BOTTOM. Reserve the
        // source HUD and inventory before the world consumes its atlas slots.
        const auto pin=[&](std::uint16_t o,std::uint32_t f){
            (void)renderer.pin_source_sprite_texture(o,0,f);
        };
        pin(0,0);pin(0,2);pin(2,0);pin(3,0);pin(8,0);pin(11,0);
        pin(20,0);pin(21,0);pin(23,0);
        if(player_.state().bleeding>0.0f)pin(15,0);
        if(player_.state().infection>0.0f)pin(440,0);
        if(source_survival_.immune())(void)renderer.pin_source_sprite_texture(440,1,0);
        if(source_survival_.smoked_seconds()>0.0f){pin(1021,0);pin(1021,1);}
        if(source_survival_.cold_sick())pin(1111,0);
        if(source_survival_.isolated())pin(1186,minidayz::stage1::source_equipment_animation_frame(
            1186,"gl",240.0f-source_survival_.snapshot().isolation_cycle_seconds));
        if(source_survival_.radiation_medication_active())pin(1185,0);
        if(source_survival_.contaminated()){pin(1132,0);pin(1132,1);}
        pin(17,0);pin(17,1);pin(17,2);
        if(source_weather_exposure_!=0.0f)pin(16,0);
        pin(196,0);
        if (minimap_open_) {
            for (std::uint32_t frame=0;frame<minidayz::map_overlay::kOriginalMinimapFrameCount;++frame)
                pin(minidayz::map_overlay::kOriginalMinimapSprite,frame);
            pin(631,0);
            return;
        }
        if(nearby_open_)return;
        pin(22,0);pin(628,0);pin(628,1);pin(292,0);pin(537,0);
        pin(5,0);pin(19,0);pin(1141,1);pin(294,0);
        constexpr std::uint16_t cards[]{496,502,503,504};
        constexpr int first[]{6,0,3};
        for(unsigned n=0;n<3;++n){
            unsigned slots=0;
            for(int i=0;i<3;++i)if(inventory_.slot_enabled(first[n]+i))++slots;
            pin(cards[n],slots);
        }
        {
            const auto bag=active_bag_page();
            std::uint32_t frame=static_cast<std::uint32_t>(bag.count);
            if(bag.kind==1){
                const auto satchel=inventory_.equipped_satchel();
                frame=(satchel==460 || satchel==754)?11u:10u;
            }
            pin(504,frame);
        }
        const auto pin_item=[&](std::uint16_t id){
            const auto art=minidayz::items::ui::original_gui_icon(id);
            if(id && art.object!=65535)pin(art.object,art.frame);
        };
        for(int i=0;i<9;++i)
            pin_item(i==5?inventory_.equipped_backpack():
                i==6?inventory_.equipped_satchel():i==8?equipment_.quick_pistol():
                equipment_.equipped(displayed_gear_for_card(i)));
        for(int i=0;i<16;++i){
            const int index=visible_inventory_index(i,inventory_page_);
            if(index>=0){const auto* item=inventory_.slot(static_cast<std::size_t>(index));
                if(item && !item->empty())pin_item(item->item_id);}
        }
        const auto pile=nearby_loot_page(nearby_page_);
        for(std::size_t i=0;i<pile.rows;++i){
            const auto* e=ground_loot_.entry(pile.indices[i]);
            if(!e)continue;
            pin_item(e->item.item_id);
        }
        pin(628,7);pin(628,8);pin(628,9);
    }

    void play_original_drop_audio(std::uint16_t item_id) noexcept {
        if (minidayz::items::is_backpack_item(item_id)) {
            stage2_audio_.play_equipment_drop();
            return;
        }
        minidayz::items::EquipmentSlot source_slot{};
        if (minidayz::items::EquipmentSystem::source_slot_for_item(
                item_id, source_slot) &&
            (source_slot == minidayz::items::EquipmentSlot::outerwear ||
             source_slot == minidayz::items::EquipmentSlot::vest ||
             source_slot == minidayz::items::EquipmentSlot::pants)) {
            stage2_audio_.play_equipment_drop();
            return;
        }
        stage2_audio_.play_item_drop();
    }

    struct StorageTarget {
        std::size_t index{};
        bool stash{};
        bool found{};
    };

    StorageTarget nearest_source_storage() const noexcept {
        const auto x = player_.state().x;
        const auto y = player_.state().y;
        const auto tent_index = tents_.nearest(x,y,36.0f);
        const auto stash_index = stashes_.nearest(x,y,36.0f);
        const auto* tent = tents_.tent(tent_index);
        const auto* stash = stashes_.stash(stash_index);
        if (!tent && !stash) return {};
        if (!tent) return {stash_index,true,true};
        if (!stash) return {tent_index,false,true};
        const auto tx = tent->x-x, ty = tent->y-y;
        const auto sx = stash->x-x, sy = stash->y-y;
        return sx*sx+sy*sy <= tx*tx+ty*ty
            ? StorageTarget{stash_index,true,true}
            : StorageTarget{tent_index,false,true};
    }

    bool deploy_source_storage(std::size_t slot) noexcept {
        const auto* item = inventory_.slot(slot);
        if (!item || item->empty()) return false;
        if (item->item_id == minidayz::items::kOriginalCivilianTentItemId) {
            if (stashes_.nearest(player_.state().x, player_.state().y, 16.0f) <
                stashes_.count()) return false;
            return tents_.deploy_from_inventory_checked(
                inventory_, slot, player_.state().x, player_.state().y,
                &WorldPreviewScene::blocked, this);
        }
        if (item->item_id == minidayz::items::kOriginalSuppliesStashItemId) {
            if (tents_.nearest(player_.state().x, player_.state().y, 16.0f) <
                tents_.tent_count()) return false;
            return stashes_.deploy_from_inventory_checked(
                inventory_, slot, player_.state().x, player_.state().y,
                &WorldPreviewScene::blocked, this);
        }
        return false;
    }

    static bool award_source_experience(void* context,
                                        std::uint32_t amount) noexcept {
        auto* perks = static_cast<minidayz::items::SourcePerkSystem*>(context);
        return perks && perks->award_experience(amount);
    }

    static constexpr std::size_t kInventoryPageSize = minidayz::items::ui::kPageSize;

    // Root item_activate pins t768/t769/t774/t949 to t1's named
    // scope/silencer/belt/gl imagepoints. Pin mode 1 is position-only:
    // rotate the parent's coordinates, not the already vertical child art.
    // Fit the entire source composition to the 3DS card, not each image
    // separately, so installed attachments preserve their relative size.
    static bool draw_original_firearm_card(minidayz::Renderer& renderer,
        std::uint16_t item,const minidayz::items::WeaponItemState& state,
        float x,float y,float width,float height) noexcept {
        using namespace minidayz::stage1;
        const auto gui=minidayz::items::ui::original_gui_icon(item);
        if(gui.object!=1 || gui.frame>=sizeof(kFirearmGuiPins)/sizeof(kFirearmGuiPins[0])
           || width<=0 || height<=0)return false;
        const auto find_frame=[](std::uint16_t object,std::uint32_t frame)
            ->const SpriteFrameDef* {
            const auto* end=kSpriteFrames+kSpriteFrameCount;
            const auto key=std::tuple<std::uint16_t,std::uint16_t,std::uint32_t>{object,0,frame};
            const auto* f=std::lower_bound(kSpriteFrames,end,key,[](const auto& a,const auto& b){
                return std::tuple<std::uint16_t,std::uint16_t,std::uint32_t>{a.object,a.animation,a.frame}<b;
            });
            return f!=end && f->object==object && f->animation==0 && f->frame==frame
                && f->width>0 && f->height>0?f:nullptr;
        };
        const auto* base=find_frame(1,gui.frame);
        if(!base || base->width<=1 || base->height<=1)return false;
        struct Overlay {const SpriteFrameDef* frame{};float x{},y{};};
        Overlay overlay[4]{};
        constexpr std::uint16_t objects[]={768,769,774,949};
        // Rotated base rectangle relative to the original frame hotspot.
        float left=-base->origin_y*base->height;
        float right=(1.0f-base->origin_y)*base->height;
        float top=-(1.0f-base->origin_x)*base->width;
        float bottom=base->origin_x*base->width;
        for(unsigned j=0;j<4;++j){
            const auto var=static_cast<std::uint8_t>(17+j);
            const auto value=state.value(var);
            const auto& pin=kFirearmGuiPins[gui.frame][j];
            if(!value || !pin.present ||
               !minidayz::items::source_attached_item(item,false,var,value))continue;
            const auto* f=find_frame(objects[j],value);
            if(!f || f->width<=1 || f->height<=1)continue;
            const float px=(pin.y-base->origin_y)*base->height;
            const float py=-(pin.x-base->origin_x)*base->width;
            overlay[j]={f,px,py};
            left=std::min(left,px-f->origin_x*f->width);
            right=std::max(right,px+(1.0f-f->origin_x)*f->width);
            top=std::min(top,py-f->origin_y*f->height);
            bottom=std::max(bottom,py+(1.0f-f->origin_y)*f->height);
        }
        const float scale=std::min(width/(right-left),height/(bottom-top));
        const float bx=x-(left+right)*scale*0.5f;
        const float by=y-(top+bottom)*scale*0.5f;
        if(!renderer.draw_source_sprite(1,0,gui.frame,bx,by,
            scale,scale,0.86f,-1.5707963268f))return false;
        for(const auto& o:overlay)if(o.frame)
            (void)renderer.draw_source_sprite(o.frame->object,0,o.frame->frame,
                bx+o.x*scale,by+o.y*scale,scale,scale,0.87f);
        return true;
    }

    static void draw_inventory_item(minidayz::Renderer& renderer,
                                    std::uint16_t item_id, float x, float y,
                                    float width, float height,
                                    float depth = 0.87f, float rotation = 0.0f) noexcept {
        const auto gui=minidayz::items::ui::original_gui_icon(item_id);
        if(gui.object!=65535){
            const auto* first=minidayz::stage1::kSpriteFrames;
            const auto* end=first+minidayz::stage1::kSpriteFrameCount;
            const auto key=std::tuple<std::uint16_t,std::uint16_t,std::uint32_t>{gui.object,0,gui.frame};
            const auto* f=std::lower_bound(first,end,key,[](const auto& a,const auto& b){
                return std::tuple<std::uint16_t,std::uint16_t,std::uint32_t>{a.object,a.animation,a.frame}<b;
            });
            if(f!=end && f->object==gui.object && f->animation==0 && f->frame==gui.frame &&
               f->width>0 && f->height>0){
                const bool turn=std::fabs(rotation)>1.0f;
                const float scale=std::min(width/(turn?f->height:f->width),
                                            height/(turn?f->width:f->height));
                const float dx=(f->origin_x-0.5f)*f->width*scale;
                const float dy=(f->origin_y-0.5f)*f->height*scale;
                if(renderer.draw_source_sprite(gui.object,0,gui.frame,
                    x+dx*std::cos(rotation)-dy*std::sin(rotation),
                    y+dx*std::sin(rotation)+dy*std::cos(rotation),
                    scale,scale,depth,rotation))return;
            }
        }
        if (renderer.draw_item_icon(item_id, x, y, width, height, depth, rotation))
            return;
        // Legacy items and missing textures must remain visible and selectable.
        char label[6]{};
        std::snprintf(label, sizeof(label), "%u", static_cast<unsigned>(item_id));
        renderer.draw_text(label, x - width * 0.45f, y - 3.0f, 0.16f);
    }

    static int equipment_slot_at(int x, int y) noexcept {
        return minidayz::items::ui::equipment_at(x,y);
    }
    // UI cards 0-4 match the native armor/melee equipment indices.
    // Card 7 is the original dedicated firearm category, whose legacy
    // EquipmentSnapshot index is 6. Cards 5/6 are native bags, not armor.
    static constexpr minidayz::items::EquipmentSlot gear_slot_for_card(int ui) noexcept {
        return ui==7 ? minidayz::items::EquipmentSlot::weapon
                     : static_cast<minidayz::items::EquipmentSlot>(ui);
    }
    minidayz::items::EquipmentSlot displayed_gear_for_card(int ui) const noexcept {
        using minidayz::items::EquipmentSlot;
        if(ui==0 && !equipment_.equipped(EquipmentSlot::head) && equipment_.equipped(EquipmentSlot::underlayer))
            return EquipmentSlot::underlayer;
        return gear_slot_for_card(ui);
    }
    std::size_t gear_index_for_card(int ui) const noexcept {
        return static_cast<std::size_t>(displayed_gear_for_card(ui));
    }

    std::size_t first_available_inventory_slot(std::uint16_t item_id,
                                               std::uint8_t condition,
                                               std::uint8_t fractional_loss) const noexcept {
        const auto limit = minidayz::items::source_max_stack(item_id);
        std::size_t first_empty = inventory_.capacity();
        for (std::size_t i = 0; i < inventory_.capacity(); ++i) {
            if (!inventory_.slot_accepts(i, item_id)) continue;
            const auto* item = inventory_.slot(i);
            if (!item) continue;
            if (item->empty()) {
                if (first_empty == inventory_.capacity()) first_empty = i;
            } else if (item->item_id == item_id &&
                       item->condition == condition &&
                       item->fractional_loss == fractional_loss &&
                       item->count < limit) {
                // Preserve free space by merging only matching-condition stacks.
                return i;
            }
        }
        return first_empty;
    }

    // The original backpack equipment slot is outside the 15 base slots.
    // Unequipping must return it to a base slot; an empty backpack-storage
    // slot cannot be used as the destination while shrinking the grid.
    std::size_t first_available_base_inventory_slot() const noexcept {
        // Backpack/satchel unequip requires an EMPTY surviving base cell.
        // A matching partial stack cannot receive a whole equipped bag.
        for (std::size_t i = 0; i < minidayz::items::kInventorySlotCount; ++i) {
            const auto* item = inventory_.slot(i);
            if (item && item->empty()) return i;
        }
        return minidayz::items::kInventorySlotCount;
    }

    // Native pagination uses the source bag's actual six visible cells per
    // page, with larger backpacks and independent satchels kept separate.
    struct BagPage {
        std::array<int,6> indices{};
        std::size_t count{};
        int kind{}; // main bag, satchel, legacy overflow
    };
    // 33 extra ALICE slots use 6 bag pages, plus satchel and legacy overflow.
    struct BagPages {std::array<BagPage,10> pages{};std::size_t count{1};};
    BagPages inventory_bag_pages() const noexcept {
        using namespace minidayz::items;
        BagPages out{};
        auto& first=out.pages[0];
        const std::size_t main=inventory_.equipped_backpack()
            ?source_backpack_capacity(inventory_.equipped_backpack()):kInventorySlotCount;
        for(std::size_t i=kInventorySlotCount;i<main && i<inventory_.capacity();++i){
            auto* page=&out.pages[out.count-1];
            if(page->count==page->indices.size())page=&out.pages[out.count++];
            page->indices[page->count++]=static_cast<int>(i);
        }
        if(inventory_.equipped_satchel() && main<inventory_.capacity()){
            auto& satchel=out.pages[out.count++];
            satchel.kind=1;
            for(std::size_t i=main;i<inventory_.capacity() && satchel.count<satchel.indices.size();++i)
                satchel.indices[satchel.count++]=static_cast<int>(i);
        }
        BagPage old{};
        old.kind=2;
        for(std::size_t i=10;i<kInventorySlotCount;++i){
            const auto* item=inventory_.slot(i);
            if(item && !item->empty())old.indices[old.count++]=static_cast<int>(i);
        }
        if(old.count)out.pages[out.count++]=old;
        (void)first;
        return out;
    }
    BagPage active_bag_page() const noexcept {
        const auto pages=inventory_bag_pages();
        return pages.pages[std::min(inventory_page_,pages.count-1)];
    }
    std::size_t standard_page_for_slot(std::size_t slot) const noexcept {
        if(slot<10)return inventory_page_;
        const auto pages=inventory_bag_pages();
        for(std::size_t p=0;p<pages.count;++p)
            for(std::size_t i=0;i<pages.pages[p].count;++i)
                if(pages.pages[p].indices[i]==static_cast<int>(slot))return p;
        return 0;
    }
    static minidayz::items::ui::Rect visible_inventory_cell(int local) noexcept {
        using namespace minidayz::items::ui;
        if(local<9)return inventory_cell(local);
        if(local==9)return kHandCell;
        return inventory_cell(local-1); // source bag anchors 9..14
    }
    int visible_inventory_index(int local,std::size_t page) const noexcept {
        if(local<0 || local>=16)return -1;
        if(local<10)return local;
        const auto pages=inventory_bag_pages();
        if(page>=pages.count)return -1;
        const auto& bag=pages.pages[page];
        const auto i=static_cast<std::size_t>(local-10);
        return i<bag.count?bag.indices[i]:-1;
    }
    int inventory_slot_at(int x,int y,std::size_t page) const noexcept {
        for(int local=0;local<16;++local){
            if(!visible_inventory_cell(local).contains(x,y))continue;
            const int slot=visible_inventory_index(local,page);
            if(slot<0)return -1;
            const auto index=static_cast<std::size_t>(slot);
            const auto* item=inventory_.slot(index);
            return inventory_.slot_enabled(index) || (item && !item->empty()) ? slot : -1;
        }
        return -1;
    }
    static constexpr float kNearbyLootRadius=minidayz::items::kSourceLootReach;
    minidayz::items::GroundLootAccess ground_loot_access() const noexcept {
        return {this, [](const void* context,
                        const minidayz::items::GroundLootEntry& loot) noexcept {
            const auto* scene=static_cast<const WorldPreviewScene*>(context);
            const auto& player=scene->player_.state();
            return minidayz::items::source_loot_path_is_clear(
                player.x,player.y,loot.x,loot.y,[scene](float x,float y) noexcept {
                    return blocked_at(scene,x,y,nullptr);
                });
        }};
    }
    bool headgear_pickup_locked(std::uint16_t item_id) const noexcept {
        using namespace minidayz::items;
        return item_use_runtime_.recharging_mask() &&
               !source_headgear_compatible(item_id,equipment_.equipped(EquipmentSlot::underlayer));
    }
    minidayz::items::GroundLootAccess ground_loot_pickup_access() const noexcept {
        if(!item_use_runtime_.recharging_mask())return ground_loot_access();
        return {this, [](const void* context, const minidayz::items::GroundLootEntry& loot) noexcept {
            const auto* scene=static_cast<const WorldPreviewScene*>(context);
            return !scene->headgear_pickup_locked(loot.item.item_id) &&
                   scene->ground_loot_access().allows(loot);
        }};
    }
    // Use the very same original 20-unit checkpile reach and solid-path
    // filter as pickup and the live left-hand inventory list.
    void render_nearby_item_label(minidayz::Renderer& renderer,float camera_x,float camera_y) noexcept {
        if(!player_.state().alive)return;
        const auto& p=player_.state();
        const auto access=ground_loot_access();
        const minidayz::items::GroundLootEntry* nearest=nullptr;
        float best=kNearbyLootRadius*kNearbyLootRadius;
        for(std::size_t i=0;i<ground_loot_.count();++i){
            const auto* e=ground_loot_.entry(i);
            if(!e || !access.allows(*e))continue;
            const float dx=e->x-p.x,dy=e->y-p.y,d=dx*dx+dy*dy;
            if(!nearest || d<best){nearest=e;best=d;}
        }
        if(!nearest)return;
        const char* name=minidayz::items::source_item_name(nearest->item.item_id);
        if(!name || !*name)return;
        const float x=std::clamp(nearest->x-camera_x+5.0f,2.0f,400.0f-std::min(240.0f,static_cast<float>(std::strlen(name))*7.0f+4.0f));
        const float y=std::clamp(nearest->y-camera_y-14.0f,40.0f,222.0f);
        // The original nearby-item caption is mint with a dark outline.
        const auto outline=C2D_Color32(17,24,22,255);
        renderer.draw_text(name,x-1,y,0.29f,outline);
        renderer.draw_text(name,x+1,y,0.29f,outline);
        renderer.draw_text(name,x,y-1,0.29f,outline);
        renderer.draw_text(name,x,y+1,0.29f,outline);
        renderer.draw_text(name,x,y,0.29f,C2D_Color32(193,232,213,255));
    }
    struct ItemPopup {
        std::uint16_t id{};
        minidayz::items::ui::Rect rect{};
        std::array<int,8> actions{};
        std::array<const char*,8> labels{};
        int count{};
        void add(int action,const char* label) noexcept {
            if(count>=static_cast<int>(actions.size()))return;
            actions[count]=action;labels[count++]=label;
        }
    };
    ItemPopup selected_item_popup() const noexcept {
        using namespace minidayz::items;
        using namespace minidayz::items::ui;
        ItemPopup menu{};
        Rect anchor{};
        if(selected_inventory_slot_>=0){
            const auto* item=inventory_.slot(static_cast<std::size_t>(selected_inventory_slot_));
            if(!item || item->empty())return menu;
            bool found=false;
            for(int local=0;local<16;++local)if(visible_inventory_index(local,inventory_page_)==selected_inventory_slot_){
                anchor=visible_inventory_cell(local);found=true;break;
            }
            if(!found)return menu;
            menu.id=item->item_id;
            const auto id=menu.id;
            const auto weapon=active_quick_pistol_?equipment_.quick_pistol():equipment_.equipped(EquipmentSlot::weapon);
            ItemUseEffect effect{};
            // Source localization l_eng_ui.xml: 318 Eat, 319 Drink,
            // 322 Fill with water, 324 Use, 325 Apply bandage, 331 Split.
            for(int secondary=0;secondary<2;++secondary){
                const auto* rule=source_consume_rule(id,secondary!=0);
                const bool stat=source_item_use_effect(id,secondary!=0,effect);
                const char* label=nullptr;
                if(rule){
                    switch(rule->sound){
                    case SourceConsumeSound::soft:case SourceConsumeSound::crunchy:label="Eat";break;
                    case SourceConsumeSound::drink:case SourceConsumeSound::whiskey:case SourceConsumeSound::nuko:label="Drink";break;
                    case SourceConsumeSound::vitamins:label=id==29?"Take vitamins":"Use";break;
                    default:label="Use";break;
                    }
                }else if(stat)label="Use";
                if(!secondary){
                    if(source_water_charge_per_unit(id))label="Drink";
                    if(ItemUseRuntime::medical_rule(id))label=id==18 || id==26 || id==118?"Apply bandage":"Use";
                    if(id==19)label="Blood transfusion";
                    if(id==28)label="Saline transfusion";
                    if(source_accessory_slot(id)>=0)label="Equip";
                    if(source_inner_headgear(id))label="Equip";
                    if(id==70)label="Deploy";
                    if(id==minidayz::world_source::kSourceLockpickItem ||
                       id==minidayz::world_source::kSourceFlagPoleKitItem)label="Use";
                    if(id==120)label="Use";
                    if(id==minidayz::source_compass::kItemId)label="Use";
                    // Root item 45 has no stat row but a verified activation.
                    if(id==45)label="Use";
                    if(id==49 || id==82 || id==116 || id==749)label="Use";
                    if(id==123)label="Fertilize";
                    if(id==47 || id==48 || id==68)label="Plant";
                    if(id==86 || id==87)label="Start fishing";
                    if(id==22)label="Use";
                    if(id==214)label="Deploy generator";
                    if(id==146 || id==723)label="Install flashlight";
                    if(id==103)label="Use";
                    if(id==788)label="Install over tent";
                    if(id==41)label="Equip";
                    if(id==42 || id==43 || id==44)label="Flay";
                    if(id==716 || id==717)label="Equip";
                    if(id==709)label="Recall dog";
                    if(id==40)label="Bag chicken";
                    if(id==778 || id==779)label="Release";
                    if(id==755)label="Store main firearm";
                    if(id==756)label="Holster in boots";
                    if(id==143 && ItemUseRuntime::can_use_charcoal(equipment_.source_mask_filter_charge()))label="Use";
                    if(id==462 && source_player_overlaps_terminal())label="Refuel";
                    if(is_ammo_box(id))label="Use";
                    if(source_reload_rule(weapon,id))label=active_quick_pistol_?"Load secondary":"Load primary";
                }else{
                    if(source_water_charge_per_unit(id))label="Fill with water";
                    if(id==kOriginalCivilianTentItemId || id==kOriginalSuppliesStashItemId)label="Deploy";
                    if(id==minidayz::world_source::kSourceFlagPoleKitItem)label="Use";
                    if(id==26 && item->count>=3)label="Craft rope";
                    if(id==40)label="Bag pig";
                    if(id==22)label="Charge battery";
                    if(id==755)label="Take out";
                }
                if(label)menu.add(secondary,label);
            }
            if(item->count>1)menu.add(4,"Split");
            if(id==759)menu.add(5,"Filter lake water");
            if(const char* mode=source_fire_mode_submenu_label(
                   id,source_fire_modes_.is_auto(id)))
                menu.add(7,mode);
            // Native drop remains on L, while drag-and-drop equipment and
            // attachment operations remain unchanged.
        }else if(selected_equipment_slot_>=0 && selected_equipment_slot_<7){
            const int card=selected_equipment_slot_;
            const auto gear=displayed_gear_for_card(card);
            menu.id=card==5?inventory_.equipped_backpack():
                card==6?inventory_.equipped_satchel():equipment_.equipped(gear);
            anchor=kEquipment[static_cast<std::size_t>(card)];
            if(card==2){
                if(!menu.id)menu.id=source_survival_.accessory(0).item ?
                    source_survival_.accessory(0).item : source_survival_.accessory(1).item;
                if(isolation_menu_available(equipment_.equipped(gear)))
                    menu.add(0,"Isolation");
                if(source_survival_.accessory(0).item)menu.add(4,"Remove gloves");
                if(source_survival_.accessory(1).item)menu.add(5,"Remove boots");
            }
            if(card==0 && equipment_.equipped(EquipmentSlot::underlayer) &&
               step4b_headgear_var7(equipment_.equipped(EquipmentSlot::head))==0)
                menu.add(5,"Remove");
            if(card==0 && step4b_headgear_var7(equipment_.equipped(EquipmentSlot::head))!=0){
                // Source l_eng_ui.xml 304 Toggle, 302 Eject.
                menu.add(4,"Toggle");
                if(step4b_.headgear_battery.battery_present_var20)
                    menu.add(5,"Eject");
            }
            if(card==4 && step4b_.sling.rope_equipped){
                // Source l_eng_ui.xml 464 Store, 448 Take out.
                menu.add(5,step4b_.sling.slung_item_id!=0 &&
                    !equipment_.equipped(EquipmentSlot::hands)?
                    "Take out":"Store");
            }
            if(card<2 && equipment_.can_tear_equipped(gear))
                menu.add(1,"Tear into rags");
        }else if(selected_equipment_slot_==7 ||
                 (selected_equipment_slot_==8 && step4b_.holster.equipped)){
            const bool quick=selected_equipment_slot_==8;
            if(quick)menu.id=equipment_.quick_pistol()?equipment_.quick_pistol():
                minidayz::items::kSourcePistolHolsterItemId;
            else menu.id=equipment_.equipped(EquipmentSlot::weapon);
            anchor=kEquipment[static_cast<std::size_t>(selected_equipment_slot_)];
            if(menu.id && !(quick && !equipment_.quick_pistol())){
                const auto weapon=quick?equipment_.quick_pistol():
                    equipment_.equipped(EquipmentSlot::weapon);
                const auto state=equipment_.weapon_state(quick);
                constexpr std::uint8_t variables[]{17,18,19,20};
                constexpr const char* labels[]={
                    "Detach Scope","Detach Suppressor",
                    "Detach Bandolier","Detach attachments"};
                for(int j=0;j<4;++j){
                    if(minidayz::items::source_attached_item(
                        weapon,quick,variables[j],state.value(variables[j])))
                        menu.add(17+j,labels[j]);
                }
                if(const char* mode=source_fire_mode_submenu_label(
                       weapon,source_fire_modes_.is_auto(weapon)))
                    menu.add(7,mode);
            }
            if(quick && step4b_.holster.equipped)
                menu.add(5,equipment_.quick_pistol()?"Store":"Take out");
        }
        if(menu.id)menu.rect=item_popup(anchor,menu.count);
        return menu;
    }
    void render_source_compass_remove_popup(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::items::ui;
        const auto box=kCompassRemovePopup;
        const auto light=C2D_Color32(236,226,200,255);
        const auto dark=C2D_Color32(34,30,24,240);
        renderer.draw_solid_rect(box.x,box.y,box.w,box.h,dark,0.93f);
        renderer.draw_solid_rect(box.x,box.y,box.w,1.0f,light,0.94f);
        renderer.draw_solid_rect(box.x,box.y+box.h-1.0f,box.w,1.0f,light,0.94f);
        renderer.draw_solid_rect(box.x,box.y,1.0f,box.h,light,0.94f);
        renderer.draw_solid_rect(box.x+box.w-1.0f,box.y,1.0f,box.h,light,0.94f);
        renderer.draw_text(minidayz::source_compass::kRemoveRowMessage,
            static_cast<float>(box.x)+5.0f,static_cast<float>(box.y)+5.0f,
            0.17f,light);
    }

    void render_source_compass(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::source_compass;
        if(!source_compass_active_)return;
        const auto& p=player_.state();
        const auto x=[](float source){return 60.0f+(source-261.0f)*0.5f;};
        const auto y=[](float source){return 3.0f+(source-9.0f)*0.5f;};
        constexpr float kBarLeft=304.0f,kBarTop=23.0f,kBarBottom=33.0f;
        const float bar_right=kBarLeft+
            std::clamp(p.health,0.0f,100.0f)*0.72f;
        const float icon_cx=x(source_compass_icon_center_x(bar_right));
        const float icon_cy=y(source_compass_icon_center_y(kBarTop,kBarBottom));
        const auto light=C2D_Color32(kLightRed,kLightGreen,kLightBlue,255);
        const auto dark=C2D_Color32(kDarkRed,kDarkGreen,kDarkBlue,225);
        renderer.draw_solid_rect(icon_cx-6.5f,icon_cy-6.5f,13.0f,13.0f,dark,0.94f);
        const char* direction=kDirectionNames[source_compass_direction_&7];
        const float direction_width=renderer.measure_text(direction,0.18f);
        renderer.draw_text(direction,icon_cx-direction_width*0.5f,
            icon_cy-3.5f,0.18f,light);
        if(source_compass_text_[0]){
            constexpr float kTextScale=0.21f;
            const float text_width=renderer.measure_text(
                source_compass_text_,kTextScale);
            const float panel_width=text_width+8.0f;
            const float anchor_center=x((kBarLeft+bar_right)*0.5f);
            const float panel_left=anchor_center-panel_width*0.5f;
            const float panel_center_y=y(source_compass_panel_center_y(kBarBottom));
            const float panel_top=panel_center_y-kPanelHeight*0.25f;
            renderer.draw_solid_rect(panel_left,panel_top,panel_width,
                kPanelHeight*0.5f,dark,0.93f);
            const float text_x=panel_left+4.0f;
            const float text_y=y(source_compass_panel_text_y(kBarBottom));
            renderer.draw_text(source_compass_text_,text_x+1.0f,text_y+1.0f,
                kTextScale,C2D_Color32(kDarkRed,kDarkGreen,kDarkBlue,255));
            renderer.draw_text(source_compass_text_,text_x,text_y,
                kTextScale,light);
        }
    }

    void render_selected_item_popup(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::items;
        using namespace minidayz::items::ui;
        const auto menu=selected_item_popup();
        if(!menu.id)return;
        const auto box=menu.rect;
        // Original submenu art: t648 dark title bar and t292 parchment rows.
        const auto head=item_popup_row(box,0);
        (void)renderer.draw_source_sprite_fitted(648,0,0,
            static_cast<float>(head.x),static_cast<float>(head.y),
            static_cast<float>(head.w),static_cast<float>(head.h),0.89f);
        const char* name=source_item_name(menu.id);
        if(name)renderer.draw_text(name,
            static_cast<float>(head.x)+static_cast<float>(head.w)*0.2131f,
            static_cast<float>(head.y)+static_cast<float>(head.h)*0.1154f-2.0f,
            0.20f,C2D_Color32(255,255,255,255));
        for(int i=0;i<menu.count;++i){
            const auto row=item_popup_row(box,i+1);
            (void)renderer.draw_source_sprite_fitted(292,0,0,
                static_cast<float>(row.x),static_cast<float>(row.y),
                static_cast<float>(row.w),static_cast<float>(row.h),0.89f);
            renderer.draw_text(menu.labels[i],
                static_cast<float>(row.x)+static_cast<float>(row.w)*0.0246f+2.0f,
                static_cast<float>(row.y)+5.0f,0.20f,
                C2D_Color32(38,31,24,255));
        }
    }
    struct CombinePopup {
        int count{}, target_id{};
        minidayz::items::ui::Rect rect{};
        std::array<int,4> actions{};
        std::array<const char*,4> labels{};
        void clear() noexcept {
            count=0; target_id=0; rect={};
        }
        void add(int action,const char* label) noexcept {
            if(count>=static_cast<int>(actions.size()))return;
            actions[static_cast<std::size_t>(count)]=action;
            labels[static_cast<std::size_t>(count++)]=label;
        }
    };
    static const char* source_craft_action_label(std::size_t index) noexcept {
        // Source submenu labels (l_eng_ui 308-311/317/389 and l_eng_new
        // 625/663/664/665/615) attached to the original Craft functions.
        switch(index){
        case 0:return "Craft bow";
        case 1:return "Craft bag";
        case 2:return "Craft backpack";
        case 3:case 4:case 5:return "Craft campfire kit";
        case 6:case 7:case 8:return "Craft arrows";
        case 9:return "Craft rope";
        case 10:case 11:return "Combine";
        case 12:return "Craft molotov";
        case 13:return "Craft canvas";
        case 14:return "Craft suppressor";
        case 15:return "Craft fishing rod";
        default:return "Craft";
        }
    }
    bool open_combine_popup(int from_slot,int to_slot) noexcept {
        using namespace minidayz::items;
        using namespace minidayz::items::ui;
        combine_popup_.clear();
        if(from_slot<0 || to_slot<0 || from_slot==to_slot) return false;
        const auto* source=inventory_.slot(static_cast<std::size_t>(from_slot));
        const auto* target=inventory_.slot(static_cast<std::size_t>(to_slot));
        if(!source || source->empty() || !target || target->empty()) return false;
        Rect anchor{};
        bool found=false;
        for(int local=0;local<16;++local)
            if(visible_inventory_index(local,inventory_page_)==to_slot){
                anchor=visible_inventory_cell(local); found=true; break;
            }
        if(!found) return false;
        const auto a=source->item_id, b=target->item_id;
        for(std::size_t i=0;i<kSourceCraftRecipeCount;++i){
            const auto* recipe=source_craft_recipe(i);
            if(!recipe || recipe->selected_stack_only) continue;
            const auto& i0=recipe->ingredients[0];
            const auto& i1=recipe->ingredients[1];
            const bool same_item=i1.count==0;
            const bool match=same_item
                ? (i0.count>1 && a==i0.item_id && b==a)
                : ((a==i0.item_id && b==i1.item_id) ||
                   (a==i1.item_id && b==i0.item_id));
            if(!match) continue;
            if(!can_craft_from_inventory(inventory_,ground_loot_,
                    player_.state().x,player_.state().y,i)) continue;
            combine_popup_.add(static_cast<int>(i),
                source_craft_action_label(i));
        }
        using namespace minidayz::world_source;
        const auto bed=[&](std::uint16_t hide,std::uint8_t variant){
            if(((a==kSourceBedWoodpiles && b==hide) ||
                (a==hide && b==kSourceBedWoodpiles)) &&
               source_bed_materials_available(inventory_,variant))
                combine_popup_.add(100+variant,"Craft bed");
        };
        bed(kSourceBedDeerskin,0);
        bed(kSourceBedBearHide,1);
        if(!combine_popup_.count) return false;
        combine_popup_.target_id=b;
        combine_popup_.rect=item_popup(anchor,combine_popup_.count);
        return true;
    }
    void render_craft_combine_popup(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::items;
        using namespace minidayz::items::ui;
        if(!combine_popup_.count) return;
        const auto box=combine_popup_.rect;
        const auto head=item_popup_row(box,0);
        (void)renderer.draw_source_sprite_fitted(648,0,0,
            static_cast<float>(head.x),static_cast<float>(head.y),
            static_cast<float>(head.w),static_cast<float>(head.h),0.89f);
        const char* name=source_item_name(combine_popup_.target_id);
        if(name) renderer.draw_text(name,
            static_cast<float>(head.x)+static_cast<float>(head.w)*0.2131f,
            static_cast<float>(head.y)+static_cast<float>(head.h)*0.1154f-2.0f,
            0.20f,C2D_Color32(255,255,255,255));
        for(int i=0;i<combine_popup_.count;++i){
            const auto row=item_popup_row(box,i+1);
            (void)renderer.draw_source_sprite_fitted(292,0,0,
                static_cast<float>(row.x),static_cast<float>(row.y),
                static_cast<float>(row.w),static_cast<float>(row.h),0.89f);
            renderer.draw_text(combine_popup_.labels[static_cast<std::size_t>(i)],
                static_cast<float>(row.x)+static_cast<float>(row.w)*0.0246f+2.0f,
                static_cast<float>(row.y)+5.0f,0.20f,
                C2D_Color32(38,31,24,255));
        }
    }
    struct NearbyLootPage {
        std::array<std::size_t,minidayz::items::ui::kLiveNearbyRows> indices{};
        std::size_t total{},rows{};
    };
    NearbyLootPage nearby_loot_page(std::size_t page_index) const noexcept {
        NearbyLootPage page{};
        const auto access=ground_loot_access();
        const auto skip=page_index*page.indices.size();
        for(std::size_t i=0;i<ground_loot_.count();++i){
            const auto* e=ground_loot_.entry(i);
            if(!e || !access.allows(*e))continue;
            if(page.total++>=skip && page.rows<page.indices.size())
                page.indices[page.rows++]=i;
        }
        return page;
    }
    bool update_live_nearby(const minidayz::InputState& input) noexcept {
        using namespace minidayz::items::ui;
        auto page=nearby_loot_page(nearby_page_);
        if(page.rows==0 && nearby_page_>0){
            nearby_page_=page.total?(page.total-1)/page.indices.size():0;
            page=nearby_loot_page(nearby_page_);
        }
        if(page.rows==0 || (nearby_pickup_feedback_==NearbyPickupFeedback::mask_recharging &&
                           !item_use_runtime_.recharging_mask()))
            nearby_pickup_feedback_=NearbyPickupFeedback::none;
        if(!input.touching || touch_down_)return false;
        const int x=input.touch.px,y=input.touch.py;
        nearby_pickup_feedback_=NearbyPickupFeedback::none;
        if(kLiveNearbyPrevious.contains(x,y) && nearby_page_>0){
            --nearby_page_;return true;
        }
        if(kLiveNearbyNext.contains(x,y) &&
           (nearby_page_+1)*page.indices.size()<page.total){
            ++nearby_page_;return true;
        }
        for(std::size_t row=0;row<page.rows;++row){
            if(!live_nearby_row(static_cast<int>(row)).contains(x,y))continue;
            const auto index=page.indices[row];
            const auto* entry=ground_loot_.entry(index);
            if(entry && headgear_pickup_locked(entry->item.item_id)){
                nearby_pickup_feedback_=NearbyPickupFeedback::mask_recharging;
                return true;
            }
            const auto& p=player_.state();
            if(ground_loot_.equip_or_pickup_at(
                inventory_,equipment_,index,p.x,p.y,kNearbyLootRadius,ground_loot_pickup_access()))
                stage2_audio_.play_item_pickup();
            else nearby_pickup_feedback_=NearbyPickupFeedback::no_room;
            return true;
        }
        return false;
    }
    static void draw_wrapped_item_name(minidayz::Renderer& renderer,const char* name,
        float x,float y,unsigned chars,unsigned lines) noexcept {
        if(!name || !chars)return;
        for(unsigned row=0;row<lines && *name;++row){
            char buf[32]{};
            unsigned n=0;
            while(name[n] && n<chars && n+1<sizeof(buf))++n;
            if(name[n] && name[n]!=' '){
                unsigned split=n;
                while(split>0 && name[split-1]!=' ')--split;
                if(split>0)n=split;
            }
            std::memcpy(buf,name,n);
            renderer.draw_text(buf,x,y+row*8,0.15f);
            name+=n;while(*name==' ')++name;
        }
    }
    void render_live_nearby(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::items;
        using namespace minidayz::items::ui;
        const auto page=nearby_loot_page(nearby_page_);
        for(std::size_t row=0;row<page.rows;++row){
            const auto* e=ground_loot_.entry(page.indices[row]);
            if(!e)continue;
            const auto box=live_nearby_row(static_cast<int>(row));
            (void)renderer.draw_source_sprite_fitted(537,0,0,box.x,box.y,box.w,box.h,0.32f);
            draw_inventory_item(renderer,e->item.item_id,
                box.x+13.0f,box.y+box.h*0.5f,22.0f,26.0f,0.84f);
            draw_wrapped_item_name(renderer,source_item_name(e->item.item_id),
                                   box.x+26,box.y+2,9,3);
            char amount[12]{};
            std::snprintf(amount,sizeof(amount),"x%u",static_cast<unsigned>(e->item.count));
            const float amount_width=6.0f*static_cast<float>(std::strlen(amount));
            renderer.draw_text(amount,
                box.x+box.w-2.0f-amount_width,box.y+1.0f,0.16f);
        }
        if(nearby_page_>0)
            (void)renderer.draw_source_sprite(611,0,0,
                static_cast<float>(kLiveNearbyPrevious.x)+20.0f,
                static_cast<float>(kLiveNearbyPrevious.y)+7.0f,
                0.28f,0.28f,0.62f,3.14159265f);
        if((nearby_page_+1)*page.indices.size()<page.total)
            (void)renderer.draw_source_sprite_fitted(611,0,0,
                static_cast<float>(kLiveNearbyNext.x)+13.0f,
                static_cast<float>(kLiveNearbyNext.y),14.0f,14.0f,0.62f);
    }

    const minidayz::WorldPlacement* near_bunker_entrance() const noexcept {
        if (!world_ready_ || world_level_==0) return nullptr;
        const auto& player=player_.state();
        for (std::size_t i=0;i<world_.placement_count();++i) {
            const auto* entrance=world_.placement(i);
            if (!entrance || entrance->object!=785 ||
                entrance->source_uid!=644090747484030ULL) continue;
            if (std::fabs(player.x-entrance->x)<=76 &&
                std::fabs(player.y-entrance->y)<=54) return entrance;
        }
        return nullptr;
    }

    bool near_bridge_platform() const noexcept {
        if (!world_ready_ || world_level_ >= 5) return false;
        const auto& player = player_.state();
        for(std::size_t i=0;i<world_.feature_count();++i){
            const auto* feature=world_.feature(i);
            if (!feature ||
                feature->kind!=minidayz::WorldFeatureKind::Bridge ||
                (feature->variant & 1u)==0u ||
                feature->source_object != 318)continue;
            const float dx=player.x-feature->position.x;
            const float dy=player.y-feature->position.y;
            if(dx*dx+dy*dy<100.0f*100.0f)return true;
        }
        return false;
    }

    static minidayz::PlayerInput read_player_movement(
            const minidayz::InputState& input) noexcept {
        auto movement=minidayz::player_input_from_circle_pad(input.circle.dx,input.circle.dy);
        if (input.held & KEY_DLEFT) movement.move_x-=1.0f;
        if (input.held & KEY_DRIGHT) movement.move_x+=1.0f;
        if (input.held & KEY_DUP) movement.move_y-=1.0f;
        if (input.held & KEY_DDOWN) movement.move_y+=1.0f;
        movement.run=(input.held & KEY_B)!=0;
        return movement;
    }

    const char* passage_exit_prompt() const noexcept {
        const auto* entrance=near_bunker_entrance();
        if (!entrance || (entrance->source_variable_0 & 1u)) return "A: RETURN TO SURFACE";
        return bridge_crossing_.area()==minidayz::Passage::final_stand
            ? "A: ACTIVATE TERMINAL" : "A: TAKE SUPPLIES";
    }

    minidayz::NpcAiContext make_npc_ai_context(bool map_layout) noexcept {
        // Step 6: original walker intelligence (controller 256).
        // Difficulty start events set Zed_dmg/Zed_army_dmg/Zed_fast_dmg:
        // Novice 6/8/6, Regular 9/13/7, Veteran and Legend 10/15/8.
        minidayz::NpcAiContext npc_ai{};
        npc_ai.map_layout=map_layout;
        if(selected_difficulty_==minidayz::SurvivalDifficulty::novice){
            npc_ai.zed_damage=6.0f;
            npc_ai.zed_army_damage=8.0f;
            npc_ai.zed_fast_damage=6.0f;
        }else if(selected_difficulty_==minidayz::SurvivalDifficulty::veteran){
            npc_ai.zed_damage=10.0f;
            npc_ai.zed_army_damage=15.0f;
            npc_ai.zed_fast_damage=8.0f;
        }
        npc_ai.day_mode=day_night_.day_mode();
        // A burning thrown flare lights the 300 px area (t261 family 1050).
        // Target 1036 overlapping that light counts as visible at night.
        npc_ai.player_in_light=false;
        for(const auto& flare:source_flares_){
            if(flare.active() && std::hypot(flare.x()-player_.state().x,
                   flare.y()-player_.state().y)<=150.0f){
                npc_ai.player_in_light=true;
                break;
            }
        }
        npc_ai.player_alive=player_.state().alive;
        npc_ai.on_player_hit=[](void* context,float damage) noexcept {
            static_cast<WorldPreviewScene*>(context)
                ->source_apply_player_hit(false,damage);
        };
        npc_ai.player_hit_context=this;
        return npc_ai;
    }

    void start_passage_encounters() noexcept {
        passage_npcs_.reset();
        passage_cache_feedback_=nullptr;
        passage_strike_cooldown_=0.0f;
        if (!bridge_crossing_.active()) return;
        (void)passage_npcs_.spawn_at(340,138,0,2,1);
        if (bridge_crossing_.area()==minidayz::Passage::final_stand)
            (void)passage_npcs_.spawn_at(565,100,0,3,2);
    }

    void update_passage_encounters(bool strike,float dt) noexcept {
        if (!std::isfinite(dt) || dt<=0) return;
        const auto position=bridge_crossing_.position();
        // Step 6: passage walkers use the decoded controller 256 AI.
        // The passage is not the Construct "Map" layout, so the Map-only
        // Walk timer is off (map_layout=false). A lethal hit leaves the trip.
        auto npc_ai=make_npc_ai_context(false);
        npc_ai.on_player_hit=[](void* context,float damage) noexcept {
            auto* scene=static_cast<WorldPreviewScene*>(context);
            scene->source_apply_player_hit(false,damage);
            if(!scene->player_.state().alive) scene->bridge_crossing_.leave();
        };
        passage_npcs_.update_original_ai(dt,position.x,position.y,
            &minidayz::BridgeCrossing::npc_blocked,&bridge_crossing_,npc_ai);
        passage_strike_cooldown_=std::max(0.0f,passage_strike_cooldown_-dt);
        auto nearest=passage_npcs_.count();
        float range=32.0f;
        for (std::size_t i=0;i<passage_npcs_.count();++i) {
            const auto* actor=passage_npcs_.actor(i);
            if (!actor || !actor->alive) continue;
            const float distance=std::hypot(actor->x-position.x,actor->y-position.y);
            if (distance<range && !minidayz::BridgeCrossing::npc_blocked(
                &bridge_crossing_,(actor->x+position.x)*0.5f,(actor->y+position.y)*0.5f)) {
                nearest=i;
                range=distance;
            }
        }
        if (nearest==passage_npcs_.count()) return;
        if (strike && passage_strike_cooldown_==0) {
            const auto tool=equipment_.equipped(minidayz::items::EquipmentSlot::hands);
            passage_npcs_.damage(nearest,tool ? 40.0f : 20.0f,source_byt_hp_);
            passage_strike_cooldown_=0.4f;
        }
    }

    struct PassageEquipmentCache {
        minidayz::Passage area;
        float x,y;
        int category;
        std::uint8_t bit;
    };
    static constexpr PassageEquipmentCache passage_equipment_caches_[]{
        {minidayz::Passage::bunker,420,126,23,2},
        {minidayz::Passage::final_stand,375,124,1020,4},
        {minidayz::Passage::final_stand,615,112,1021,8}
    };

    const PassageEquipmentCache* near_passage_equipment_cache() const noexcept {
        if (bridge_crossing_.area()==minidayz::Passage::bridge) return nullptr;
        const auto* entrance=near_bunker_entrance();
        if (!entrance) return nullptr;
        const auto position=bridge_crossing_.position();
        for (const auto& cache:passage_equipment_caches_) {
            if (cache.area==position.area && !(entrance->source_variable_0 & cache.bit) &&
                std::hypot(position.x-cache.x,position.y-cache.y)<=28)
                return &cache;
        }
        return nullptr;
    }

    void open_passage_equipment_cache(const PassageEquipmentCache& cache) noexcept {
        const auto* entrance=near_bunker_entrance();
        if (!entrance) return;
        auto drops=std::unique_ptr<minidayz::items::GroundLootSystem>(
            new(std::nothrow) minidayz::items::GroundLootSystem{});
        // Reopening the same intact cache after Continue uses the same roll.
        std::mt19937 random(world_seed_ ^ static_cast<std::uint32_t>(entrance->runtime_uid) ^
            static_cast<std::uint32_t>(cache.category));
        if (!drops || !minidayz::items::source_box_special_equipment(
                cache.category,random,*drops,0,0)) {
            passage_cache_feedback_="COULD NOT OPEN CACHE";
            return;
        }
        auto next=inventory_;
        for (std::size_t i=0;i<drops->count();++i) {
            auto item=drops->entry(i)->item;
            if (!next.pickup(item)) {
                passage_cache_feedback_="BACKPACK FULL";
                return;
            }
        }
        if (!world_.mark_passage_cache_claimed(entrance->runtime_uid,cache.bit)) return;
        inventory_=next;
        passage_cache_feedback_="EQUIPMENT ADDED TO BACKPACK";
        stage2_audio_.play_item_pickup();
    }

    void interact_with_passage_exit() noexcept {
        if (bridge_crossing_.area()==minidayz::Passage::bridge) {
            start_next_source_map();
            return;
        }
        const auto* entrance=near_bunker_entrance();
        if (!entrance || (entrance->source_variable_0 & 1u)) {
            bridge_crossing_.leave();
            return;
        }
        auto next=inventory_;
        if (bridge_crossing_.area()==minidayz::Passage::bunker && !next.add(18,2)) {
            passage_cache_feedback_="BACKPACK FULL";
            return;
        }
        if (world_.mark_passage_cache_claimed(entrance->runtime_uid))
            inventory_=next;
    }

    void update_bridge_crossing(const minidayz::InputState& input,float dt) noexcept {
        touch_down_=input.touching;
        if (input.pressed & KEY_B) {
            bridge_crossing_.leave();
            travel_failed_=false;
            return;
        }
        const bool in_bunker=bridge_crossing_.area()!=minidayz::Passage::bridge;
        (void)day_night_.update(dt,in_bunker);
        auto movement=read_player_movement(input);
        movement.run=false;
        auto rules=preview_rules_;
        if (rules.walk_speed<=0.0f)
            rules.walk_speed=minidayz::stage1::source_player_altmove_max_speed({});
        bridge_crossing_.move(movement,dt,rules);
        update_passage_encounters((input.pressed & KEY_X)!=0,dt);
        if ((input.pressed & KEY_A) && bridge_crossing_.active()) {
            passage_cache_feedback_=nullptr;
            if (const auto* cache=near_passage_equipment_cache())
                open_passage_equipment_cache(*cache);
            else if (bridge_crossing_.at_exit())
                interact_with_passage_exit();
        }
    }

    void render_bridge_crossing(minidayz::Renderer& renderer) noexcept {
        using minidayz::BridgeCrossing;
        const auto& walker=bridge_crossing_.walker();
        const auto& position=walker.state();
        constexpr float view_width=400.0f;
        const float camera_x=std::floor(std::clamp(position.x-view_width*0.5f,
            -40.0f,BridgeCrossing::kLength-view_width+40.0f));
        constexpr float deck_top=BridgeCrossing::kCenterY-BridgeCrossing::kHalfWidth;
        constexpr float deck_height=2.0f*BridgeCrossing::kHalfWidth;
        renderer.reset_camera();
        renderer.draw_solid_rect(0,0,view_width,240,bridge_crossing_.area()==minidayz::Passage::bridge ?
            C2D_Color32(35,63,75,255) : C2D_Color32(23,24,22,255),0.01f);
        renderer.set_camera(camera_x,0);
        renderer.draw_solid_rect(0,deck_top,BridgeCrossing::kLength,deck_height,
            C2D_Color32(63,67,65,255),0.10f);
        renderer.draw_solid_rect(0,deck_top,BridgeCrossing::kLength,5,
            C2D_Color32(118,132,125,255),0.15f);
        renderer.draw_solid_rect(0,deck_top+deck_height-5,BridgeCrossing::kLength,5,
            C2D_Color32(118,132,125,255),0.15f);
        const auto area=bridge_crossing_.area();
        if (area!=minidayz::Passage::bridge) {
            for (std::size_t i=0;i<2;++i) {
                if (!BridgeCrossing::has_partition(area,i)) continue;
                const auto& partition=BridgeCrossing::partitions[i];
                renderer.draw_solid_rect(partition.x,partition.top,24,
                    partition.bottom-partition.top,C2D_Color32(109,106,92,255),0.23f);
            }
        }
        constexpr int deck_tile_width=20;
        for (int x=0;x<BridgeCrossing::kLength;x+=deck_tile_width) {
            if (area!=minidayz::Passage::bridge || x+deck_tile_width<=camera_x || x>=camera_x+view_width) continue;
            (void)renderer.draw_original_image("bridge_bg.png",static_cast<float>(x),
                deck_top,deck_tile_width,deck_height,0.16f);
        }
        renderer.draw_solid_rect(BridgeCrossing::kExitStart,deck_top+5,
            BridgeCrossing::kLength-BridgeCrossing::kExitStart,deck_height-10,
            C2D_Color32(127,165,107,130),0.18f);
        for (std::size_t i=0;i<passage_npcs_.count();++i) {
            const auto* actor=passage_npcs_.actor(i);
            if (actor && actor->alive)
                (void)renderer.draw_source_sprite(actor->source_object,actor->animation_index,
                    actor->animation_frame,actor->x,actor->y,1,1,0.44f);
        }
        if (const auto* entrance=area==minidayz::Passage::bridge ? nullptr : near_bunker_entrance()) {
            for (const auto& cache:passage_equipment_caches_) {
                if (cache.area!=area || (entrance->source_variable_0 & cache.bit)) continue;
                // Root Map instance 2279: Sprite796, lootbox animation 0,
                // unopened frame 0, 24x16, centered hotspot. The cache
                // positions above remain a native passage adaptation.
                (void)renderer.draw_source_sprite(796,0,0,cache.x,cache.y,
                    1.0f,1.0f,0.4f);
            }
        }
        (void)renderer.draw_source_sprite(walker.source_skin(),walker.source_animation_index(),
            walker.source_animation_frame(),position.x,position.y,1.0f,1.0f,0.45f);
        renderer.reset_camera();
        draw_world_clock(renderer);
    }

    void update_wire_contacts(float x,float y,float dt) {
        wire_slowdown_.update(dt);
        const auto count=world_.placement_count();
        for(;wire_scanned_count_<count;++wire_scanned_count_){
            const auto* placement=world_.placement(wire_scanned_count_);
            if(placement && placement->object==572)
                wire_placements_.push_back({wire_scanned_count_,false});
        }
        for(auto& wire:wire_placements_){
            const auto* placement=world_.placement(wire.index);
            // Both wire frames use their full authored rectangle, just
            // like a wall zone tested against the PlayerBase polygon.
            const bool touching=placement && placement->object==572 &&
                world_.source_placement_active(*placement) &&
                minidayz::world_source::source_player_base_overlaps_wall(*placement,{x,y});
            wire_slowdown_.contact(touching,wire.touching);
        }
    }

    void rebuild_source_contamination_zones() {
        source_survival_.clear_contamination();
        source_contamination_indices_.clear();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* zone=world_.placement(i);
            if(zone && zone->object==minidayz::world_source::kOriginalRadioactiveSprite)
                source_contamination_indices_.push_back(i);
        }
    }

    bool source_player_in_contamination(bool exposure_radius=true) const noexcept {
        const auto& player=player_.state();
        for(const auto index:source_contamination_indices_){
            const auto* zone=world_.placement(index);
            if(!zone || !world_.source_placement_active(*zone))continue;
            const float dx=player.x-zone->x,dy=player.y-zone->y;
            if(exposure_radius
               ? minidayz::world_source::source_contamination_contact(dx,dy)
               : minidayz::world_source::source_contamination_overlap(dx,dy))
                return true;
        }
        return false;
    }

    bool source_player_has_contamination_mask() const noexcept {
        return equipment_.source_mask_filter_charge()>=10;
    }

    void rebuild_source_house_roofs() {
        wire_site_obstacles_.clear();
        source_roof_indices_.clear();
        source_house_interior_indices_.clear();
        source_house_wall_indices_.clear();
        source_house_foundation_indices_.clear();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p)continue;
            if(minidayz::stage1::source_family_contains(1049,p->object))
                source_roof_indices_.push_back(static_cast<std::uint32_t>(i));
            if(minidayz::stage1::source_family_contains(1041,p->object))
                source_house_interior_indices_.push_back(static_cast<std::uint32_t>(i));
            if(minidayz::stage1::source_family_contains(1048,p->object) || p->object==345 ||
               p->object==348 || p->object==346 || p->object==786)
                wire_site_obstacles_.push_back(i);
            if(minidayz::stage1::source_family_contains(1048,p->object))
                source_house_foundation_indices_.push_back(static_cast<std::uint32_t>(i));
            if(p->object==346)
                source_house_wall_indices_.push_back(static_cast<std::uint32_t>(i));
        }
        source_roof_background_layer_=source_roof_buildings_layer_=
            source_roof_base_layer_=source_roof_base_top_layer_=0xffff;
        if(const auto* map=minidayz::stage1::find_layout("Map")){
            const auto layout=static_cast<std::uint16_t>(
                map-minidayz::stage1::kLayoutTable);
            for(const auto& layer:minidayz::stage1::kLayerTable){
                if(layer.layout!=layout)continue;
                if(std::strcmp(layer.name,"Buildings_bg")==0)
                    source_roof_background_layer_=layer.index;
                else if(std::strcmp(layer.name,"Buildings")==0)
                    source_roof_buildings_layer_=layer.index;
                else if(std::strcmp(layer.name,"Buildings_base")==0)
                    source_roof_base_layer_=layer.index;
                else if(std::strcmp(layer.name,"Buildings_base_top")==0)
                    source_roof_base_top_layer_=layer.index;
            }
        }
        source_roof_elapsed_=source_interior_elapsed_=0.0f;
        source_overlapping_wall_indices_.clear();
        source_foundation_tint_.assign(world_.placement_count(),0u);
        source_player_outline_=false;
    }

    void update_source_house_roofs(float dt) noexcept {
        if(!world_ready_ || !player_.state().alive)return;
        using namespace minidayz::world_source;
        const float step=std::max(0.0f,dt);
        source_roof_elapsed_+=step;
        source_interior_elapsed_+=step;
        const minidayz::WorldPoint player_pos{player_.state().x,player_.state().y};
        // Source family1041 has its own 0.5 second layer event, not
        // the foundation-selection condition of the roof-opacity branch.
        if(source_interior_elapsed_>=0.5f){
            source_interior_elapsed_=std::fmod(source_interior_elapsed_,0.5f);
            for(const auto i:source_house_interior_indices_){
                const auto* p=world_.placement(i);
                if(!p || !world_.source_placement_active(*p) || !source_player_overlaps_world_sprite(
                        *p,player_pos,p->origin_x,p->origin_y))continue;
                const auto layer=player_pos.y>p->y?
                    source_roof_background_layer_:source_roof_buildings_layer_;
                if(layer!=0xffff && p->layer!=layer)
                    (void)world_.set_placement_layer(i,layer);
            }
        }
        if(source_roof_elapsed_<0.1f)return;
        source_roof_elapsed_=std::fmod(source_roof_elapsed_,0.1f);
        // 193 is the authored 2x2 PlayerBase with hotspot (1,1);
        // 181 is the separate 30x30 collision Sprite. The original
        // wall-zone condition uses 193, NOT the 30px collision rectangle.

        // Retain the picked wall instances, not a global boolean: an
        // adjacent building must not inherit another house's wall zone.
        source_overlapping_wall_indices_.clear();
        for(const auto i:source_house_wall_indices_){
            const auto* wall=world_.placement(i);
            if(wall && world_.source_placement_active(*wall) && source_player_base_overlaps_wall(*wall,player_pos)){
                source_overlapping_wall_indices_.push_back(i);
            }
        }
        bool sheltered=false;
        bool any_roof_overlap=false;
        for(const auto index:source_roof_indices_){
            const auto* roof=world_.placement(index);
            if(!roof || !world_.source_placement_active(*roof))continue;
            const auto* frame=source_roof_member_point(
                roof->object,roof->source_animation,roof->source_frame);
            if(!frame)continue;
            const bool overlap=source_player_overlaps_world_sprite(
                *roof,player_pos,frame->origin_x,frame->origin_y);
            any_roof_overlap=any_roof_overlap || overlap;
            // Root event 6583602733022543 (System Pick nearest 1048)
            // selects the foundation at the roof's X/Y. Do not substitute
            // the procedural parent UID for this source picking condition.
            if(!overlap && roof->opacity==1.0f &&
               roof->layer==source_roof_background_layer_)continue;
            std::size_t base_index=world_.placement_count();
            float best=std::numeric_limits<float>::max();
            for(const auto i:source_house_foundation_indices_){
                const auto* p=world_.placement(i);
                if(!p || !world_.source_placement_active(*p))continue;
                const float dx=p->x-roof->x,dy=p->y-roof->y;
                const float d=dx*dx+dy*dy;
                if(d<best){best=d;base_index=i;}
            }
            const auto* base=world_.placement(base_index);
            const bool has_base=base!=nullptr;
            // Original 8794469330826744 selects foundations by actual
            // overlap with the picked 346 wall-zone, not generated UIDs.
            // Root UID 8794469330826744 picks a 1048 foundation
            // overlapping the SAME wall346 that the player overlaps.
            // Do not let a wall in another house fade this roof: the old
            // code checked ANY foundation here, so every touched wall
            // could force every neighboring overlapped roof transparent.
            const bool player_in_wall=!source_overlapping_wall_indices_.empty();
            bool touching_wall=false;
            if(overlap && base){
                for(const auto w:source_overlapping_wall_indices_){
                    const auto* wall=world_.placement(w);
                    if(wall && source_picked_house_foundation_overlaps_wall(
                            *base,*wall)){
                        touching_wall=true;
                        break;
                    }
                }
            }
            // Original root Rain event UID 1706727368417029 is a
            // sibling of the 1048-foundation pick: PlayerBase193 touching
            // ANY wall346 while under 1049 is enough for sheltered rain.
            sheltered=sheltered || (overlap && player_in_wall);
            auto decision=source_house_roof_decision(
                *roof,*frame,player_pos,has_base,touching_wall);
            // The wall-zone branch does not evaluate the outside thresholds.
            if(overlap && player_in_wall){
                decision.opacity=touching_wall?0.0f:roof->opacity;
                decision.move_background=touching_wall ||
                    roof->layer==source_roof_background_layer_;
            }
            if(overlap && !player_in_wall && base){
                const auto* anim=source_roof_foundation_animations(base->object);
                if(anim && base->source_animation!=anim->out_animation)
                    (void)world_.set_placement_sprite_state(
                        base_index,anim->out_animation,0,base->opacity);
            }
            if(std::fabs(roof->opacity-decision.opacity)>0.001f)
                (void)world_.set_placement_sprite_state(
                    index,roof->source_animation,roof->source_frame,decision.opacity);
            const auto roof_layer=decision.move_background?
                source_roof_background_layer_:source_roof_buildings_layer_;
            if(roof_layer!=0xffff && roof->layer!=roof_layer)
                (void)world_.set_placement_layer(index,roof_layer);
            // Root events 4153213040695326 / 7058744064425045
            // pick the nearest roof to the selected foundation again.
            // Do not change another house's foundation layer if that
            // reverse pick selects a different roof.
            bool reverse_pick_matches=false;
            if(base){
                float nearest=std::numeric_limits<float>::max();
                std::size_t picked=world_.placement_count();
                for(const auto i:source_roof_indices_){
                    const auto* candidate=world_.placement(i);
                    if(!candidate || !world_.source_placement_active(*candidate))continue;
                    const float dx=candidate->x-base->x,dy=candidate->y-base->y;
                    const float d=dx*dx+dy*dy;
                    if(d<nearest){nearest=d;picked=i;}
                }
                reverse_pick_matches=picked==index;
            }
            if(base && reverse_pick_matches && !player_in_wall &&
               (overlap || base->layer==source_roof_base_top_layer_)){
                const auto base_layer=decision.foundation_top?
                    source_roof_base_top_layer_:source_roof_base_layer_;
                if(base_layer!=0xffff && base->layer!=base_layer)
                    (void)world_.set_placement_layer(base_index,base_layer);
                if(overlap){
                    // Original effects 7294047492931295 / 8381343549210222:
                    // Map t1048 members author Tint RGB=(0.5,0.5,0.5).
                    // 181 instance variable 42 enables family 1064 Outline.
                    if(base_index<source_foundation_tint_.size())
                        source_foundation_tint_[base_index]=decision.foundation_top?1u:0u;
                    source_player_outline_=decision.foundation_top;
                }else if(base_index<source_foundation_tint_.size() &&
                         source_house_sprites_overlap(*base,*roof)){
                    source_foundation_tint_[base_index]=0u;
                }
            }
            // Original events 6437471853562815 / 7764770537466591
            // pick door 349 by mask overlap with the roof (outside a wall)
            // or with the picked wall346 (inside a wall). 7764770537466591
            // is independent of the foundation pick 8794469330826744: a
            // door overlapping the picked wall fades to 25% even when the
            // nearest foundation does not overlap that wall.
            if(overlap){
                for(const auto i:source_door_indices_){
                    const auto* door=world_.placement(i);
                    if(!door || !world_.source_placement_active(*door))continue;
                    bool picked=false;
                    if(player_in_wall){
                        for(const auto w:source_overlapping_wall_indices_){
                            const auto* wall=world_.placement(w);
                            if(wall && source_house_sprites_overlap(*door,*wall)){
                                picked=true;break;
                            }
                        }
                    }else{
                        picked=source_house_sprites_overlap(*door,*roof);
                    }
                    if(!picked)continue;
                    const float opacity=player_in_wall?0.25f:1.0f;
                    if(std::fabs(door->opacity-opacity)>0.001f)
                        (void)world_.set_placement_sprite_state(
                            i,door->source_animation,door->source_frame,opacity);
                }
            }
        }
        // Event 9848716569903957 clears the Outline flag when no roof
        // is overlapped, and child 7529401044727926 disables Tint.
        if(!any_roof_overlap){
            source_player_outline_=false;
            std::fill(source_foundation_tint_.begin(),source_foundation_tint_.end(),0u);
        }
        if(rain_timer_.active())stage2_audio_.set_rain_sheltered(sheltered);
    }


    // The source does not encode arbitrary furniture searches: actual
    // buildable beds and water pumps are separate Sprite951 / Sprite442.
    // The house interior furniture is often painted into a single original
    // base PNG and cannot legitimately be treated as separate items.
    bool source_player_near_fire(const minidayz::WorldPoint& position) const noexcept {
        for(const auto index:source_fire_indices_){
            const auto* fire=world_.placement(index);
            if(fire && fire->object==284 && world_.source_placement_active(*fire) &&
               minidayz::world_source::source_player_overlaps_world_sprite(
                   *fire,position,fire->origin_x,fire->origin_y))return true;
        }
        return false;
    }

    void rebuild_source_furniture() noexcept {
        source_furniture_indices_.clear();
        source_fire_indices_.clear();
        source_bed_build_={};
        source_bed_dismantle_={};
        source_flag_wait_={};
        source_sleep_={};
        source_pump_pending_={};
        source_bed_selected_uid_=0;
        source_furniture_feedback_seconds_=0.0f;
        source_furniture_feedback_="";
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(p && p->object==284)
                source_fire_indices_.push_back(static_cast<std::uint32_t>(i));
            if(p && minidayz::world_source::source_furniture_active(*p))
                source_furniture_indices_.push_back(
                    static_cast<std::uint32_t>(i));
        }
    }

    // Original Player181/PlayerBase193 interact with Sprite241 trunk at
    // source distance <= 100 (UID711142196261088). Loot is conditional;
    // searching always
    // destroys the original trunk and awards two source XP.
    bool request_source_car_trunk() noexcept {
        const float x=player_.state().x,y=player_.state().y;
        float distance=minidayz::items::kOriginalCarTrunkInteractionRange;
        std::size_t nearest=world_.placement_count();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || !world_.source_placement_active(*p) || p->object!=241 || !p->runtime_uid ||
               p->source_variable_0!=0 || p->opacity<=0.0f)continue;
            const float d=std::hypot(p->x-x,p->y-y);
            if(d<=distance){distance=d;nearest=i;}
        }
        if(nearest==world_.placement_count())return false;
        // Original mobile car action 711142196261088 (distance <=100)
        // also requires its child 1792234758292318: Player181 overlaps
        // the selected Sprite241. A nearby but unreachable wreck must
        // not grant loot through walls or outside the marker mask.
        const auto* marker=world_.placement(nearest);
        if(!marker || !minidayz::world_source::source_player_overlaps_world_sprite(
                *marker,{x,y},marker->origin_x,marker->origin_y))return false;
        const auto outcome=minidayz::items::source_search_original_car_trunk(
            world_,nearest,ground_loot_,perks_.source_trunk_bonus(),
            perks_.level(minidayz::items::SourcePerk::trunkster),
            world_.source_random(),perks_.level(minidayz::items::SourcePerk::farmer));
        using Result=minidayz::items::OriginalCarSearchResult;
        if(outcome==Result::invalid)return false;
        if(outcome==Result::capacity_failure){
            source_furniture_feedback_="CAR TRUNK: GROUND LOOT FULL";
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        // Root Game_events UID 7711324247664447 plays "open" (-5dB)
        // ONCE when Sprite241 is searched. Do not duplicate the source
        // cue or substitute a door/car sample.
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::carTrunkOpen);
        (void)perks_.award_experience(2);
        source_furniture_feedback_=outcome==Result::found
            ?"CAR TRUNK: LOOT FOUND":"CAR TRUNK: EMPTY";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    // Root 737222181568007 places one terminal 1113 on levels >= 4.
    // Root 797144812481933 is its refuel event and root 770067287012560
    // its marker736 frame6 interaction. Both guard on PlayerBase181
    // overlapping the terminal, so the native A action uses the same
    // authored overlap geometry. No GUI button art is invented.
    void rebuild_source_terminal() noexcept {
        source_terminal_index_=0xffffffffu;
        source_terminal_wait_={};
        source_refuel_wait_=0.0f;
        // The terminal, fuel and map_fs mode belong to one generated world;
        // Continue reapplies its saved values immediately after this call.
        source_terminal_.reset(0);
        source_terminal_map_fs_=false;
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(p && p->object==minidayz::items::SourceRadiationTerminal::object &&
               p->source_uid==
                   minidayz::world_source::kOriginalRadiationTerminalSpawnAction){
                source_terminal_index_=static_cast<std::uint32_t>(i);
                break;
            }
        }
    }
    const minidayz::WorldPlacement* source_terminal_placement() const noexcept {
        if(source_terminal_index_>=world_.placement_count())return nullptr;
        return world_.placement(source_terminal_index_);
    }
    bool source_player_overlaps_terminal() const noexcept {
        const auto* p=source_terminal_placement();
        if(!p || !world_.source_placement_active(*p))return false;
        return minidayz::world_source::source_player_overlaps_world_sprite(
            *p,{player_.state().x,player_.state().y},p->origin_x,p->origin_y);
    }
    bool source_terminal_guards_clear() const noexcept {
        // Click group 622335141267763 guards. Player var27 is the original
        // throwable fuse variable: the native build has no throwable
        // runtime, so it is always zero. Tutor_hint_moveblock likewise has
        // no native writer. Neither is fabricated as a new game rule.
        minidayz::items::SourceTerminalGuards guards{};
        guards.item_lock=item_use_runtime_.busy() || source_refuel_wait_>0.0f;
        guards.inventory_reloader=reload_timeline_.busy();
        guards.building_mode=source_bed_build_.active ||
            source_lockpick_.active || source_bed_dismantle_.runtime_uid!=0 ||
            source_flag_wait_.runtime_uid!=0;
        return guards.clear();
    }
    minidayz::items::SourceRadiationTerminal::Snapshot
    source_terminal_snapshot() const noexcept {
        const auto* p=source_terminal_placement();
        return source_terminal_.snapshot(source_terminal_map_fs_,p?p->x:0.0f);
    }
    void apply_saved_source_terminal() noexcept {
        if(!saved_terminal_pending_)return;
        saved_terminal_pending_=false;
        const auto* p=source_terminal_placement();
        // An older save has no terminal section and leaves the default
        // zero snapshot. Never move the generated terminal to x = 0.
        if(!p || saved_terminal_.x<=0.0f ||
           !minidayz::items::SourceRadiationTerminal::valid(saved_terminal_))return;
        // A transition Wait is never resumed across a load. Keep the saved
        // fuel, mode, frame and x, and restart from the idle phase.
        auto snapshot=saved_terminal_;
        snapshot.phase=minidayz::items::SourceRadiationTerminal::Phase::idle;
        if(!source_terminal_.restore(snapshot))return;
        source_terminal_map_fs_=snapshot.map_fs;
        (void)world_.set_placement_x(source_terminal_index_,snapshot.x);
        (void)world_.set_placement_sprite_state(source_terminal_index_,
            p->source_animation,source_terminal_.frame(),p->opacity);
        if(source_terminal_map_fs_)(void)world_.load_source_bunker_spawns(true);
    }
    bool request_source_radiation_terminal() noexcept {
        if(!source_player_overlaps_terminal())return false;
        const auto* p=source_terminal_placement();
        if(source_terminal_wait_.active || !source_terminal_guards_clear()){
            source_furniture_feedback_="TERMINAL: BUSY";
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        // 770067287012560: terminal var1 > 0 and var2 == 0.
        if(!source_terminal_.begin(6)){
            source_furniture_feedback_=source_terminal_.fuel()<=0
                ?"TERMINAL: NO FUEL":"TERMINAL: BUSY";
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        source_terminal_wait_={true,true,p->runtime_uid,
            source_terminal_index_,
            minidayz::items::SourceRadiationTerminal::start_wait_seconds};
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::carEngineStart);
        source_furniture_feedback_="TERMINAL: ENGINE STARTING";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }
    // Root 797144812481933 child 584941161199006/737398725858576: one
    // 25-unit Fuel Pack 462 transfer. The source action subtracts 25 from
    // the picked fuel source; the native item is that source and carries
    // no fractional charge of its own.
    bool refuel_source_terminal(std::size_t slot) noexcept {
        static constexpr std::uint16_t kFuelPack=462;
        static constexpr float kRefuelWaitSeconds=3.0f;
        const auto* item=inventory_.slot(slot);
        if(!item || item->item_id!=kFuelPack || item->count!=1 ||
           !player_.state().alive || item_use_runtime_.busy() ||
           reload_timeline_.busy() || source_terminal_wait_.active ||
           source_refuel_wait_>0.0f)return false;
        if(!source_player_overlaps_terminal() || !source_terminal_guards_clear())
            return false;
        auto next=source_terminal_;
        const auto result=next.refuel(
            minidayz::items::SourceRadiationTerminal::refuel_transfer);
        if(!result.accepted()){
            source_furniture_feedback_=result.result==
                minidayz::items::SourceRadiationTerminal::Refuel::tank_full
                ?"TERMINAL: TANK FULL":"TERMINAL: FUEL SOURCE EMPTY";
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        if(!inventory_.remove(slot,1))return false;
        source_terminal_=next;
        source_refuel_wait_=kRefuelWaitSeconds;
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::refuel);
        source_furniture_feedback_="TERMINAL: REFUELED";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }
    void advance_source_radiation_terminal(float dt) noexcept {
        if(source_refuel_wait_>0.0f && std::isfinite(dt) && dt>0.0f){
            source_refuel_wait_-=dt;
            if(source_refuel_wait_<0.0f)source_refuel_wait_=0.0f;
        }
        if(!source_terminal_wait_.active || !std::isfinite(dt) || dt<0.0f)return;
        source_terminal_wait_.seconds-=dt;
        if(source_terminal_wait_.seconds>0.0f)return;
        const auto* p=source_terminal_placement();
        if(!p || p->runtime_uid!=source_terminal_wait_.runtime_uid){
            source_terminal_wait_={};
            return;
        }
        if(source_terminal_wait_.starting){
            // Root 912026894127838/368947078411327 after Wait(2):
            // deduct 5 fuel, set map_fs, dispatch the zed damage table,
            // shift terminal 610 px, set frame, then Wait(1).
            if(!source_terminal_.complete_start_wait()){
                source_terminal_wait_={};
                return;
            }
            source_terminal_map_fs_=source_terminal_.active();
            (void)world_.load_source_bunker_spawns(source_terminal_map_fs_);
            (void)world_.set_placement_x(source_terminal_wait_.index,
                p->x+static_cast<float>(
                    source_terminal_.terminal_delta_x()));
            (void)world_.set_placement_sprite_state(
                source_terminal_wait_.index,p->source_animation,
                source_terminal_.frame(),p->opacity);
            source_terminal_wait_.starting=false;
            source_terminal_wait_.seconds=
                minidayz::items::SourceRadiationTerminal::stop_wait_seconds;
            source_furniture_feedback_=source_terminal_map_fs_
                ?"TERMINAL: ENTERING PASSAGE":"TERMINAL: LEAVING PASSAGE";
            source_furniture_feedback_seconds_=3.0f;
            return;
        }
        // After Wait(1): player x = terminal.x + 50 entering or - 50 leaving.
        if(!source_terminal_.complete_stop_wait()){
            source_terminal_wait_={};
            return;
        }
        const auto* placed=source_terminal_placement();
        if(placed){
            // Source SetPosition [193,47] is terminal.x + 50 in BOTH
            // directions: the terminal itself moved 610 px first.
            float x=minidayz::stage1::terminal_player_x(placed->x);
            if(x<0.0f)x=0.0f;
            if(x>world_.bounds().width)
                x=world_.bounds().width;
            player_.state_for_setup().x=x;
        }
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::carEngineStop);
        source_terminal_wait_={};
        source_furniture_feedback_="TERMINAL: ARRIVED";
        source_furniture_feedback_seconds_=3.0f;
    }

    // Called when A is pressed with no inventory selection, after the
    // original manual door event has had priority.
    std::size_t nearest_overlapping_furniture(std::uint16_t object=0) const noexcept {
        using namespace minidayz::world_source;
        const minidayz::WorldPoint actor{
            player_.state().x,player_.state().y};
        std::size_t chosen=world_.placement_count();
        float best=std::numeric_limits<float>::max();
        for(auto idx:source_furniture_indices_){
            const auto* p=world_.placement(idx);
            if(!p || (object && p->object!=object) ||
               !world_.source_placement_active(*p) || !source_furniture_active(*p))continue;
            if(!source_player_overlaps_world_sprite(*p,actor,
                    p->origin_x,p->origin_y))continue;
            const float d=std::hypot(p->x-actor.x,p->y-actor.y);
            if(d<best){best=d;chosen=idx;}
        }
        return chosen;
    }

    bool refill_water_container(std::size_t slot,
                                const minidayz::items::InventorySlot& item) noexcept {
        using namespace minidayz::items;
        if (item_use_runtime_.busy() || source_pump_pending_.runtime_uid ||
            !player_.state().alive || item.count!=1) return false;
        const auto chosen=nearest_overlapping_furniture(minidayz::world_source::kFurniturePump);
        const auto* pump=world_.placement(chosen);
        if (!pump) return false;
        const auto water=minidayz::world_source::source_pump_water_scaled(*pump);
        const auto charge=item.condition*100u-item.fractional_loss;
        const auto result=source_water_refill_scaled(item.item_id,charge,water);
        if (!result.pump_used) return false;
        auto next_inventory=inventory_;
        auto next_use=item_use_runtime_;
        if (!next_inventory.remove(slot,1) || !next_inventory.add_to_slot(slot,item.item_id,1,0,
                static_cast<std::uint8_t>((result.new_charge+99u)/100u),
                static_cast<std::uint8_t>((100u-result.new_charge%100u)%100u)) ||
            (result.new_charge==10000u && !next_use.begin_water_use(item.item_id,false)) ||
            !world_.set_source_pump_water_scaled(chosen,water-result.pump_used))
            return false;
        inventory_=next_inventory;
        item_use_runtime_=next_use;
        stage2_audio_.play_original_world_sound(minidayz::OriginalWorldSound::canteenFill);
        return true;
    }

    void request_source_furniture() noexcept {
        using namespace minidayz::world_source;
        if(step4b_lock_seconds_>0.0f || item_use_runtime_.busy())return;
        if(try_detonate_source_c4())return;
        const auto chosen=nearest_overlapping_furniture();
        if(chosen==world_.placement_count()){
            const auto flag_index=nearest_source_flag_pole(kSourceFlagToolRange);
            const auto* flag_pole=world_.placement(flag_index);
            if(flag_pole && !source_flag_wait_.runtime_uid){
                const std::uint16_t held=equipment_.equipped(
                    minidayz::items::EquipmentSlot::hands);
                if(source_flag_dismantle_tool_ok(held))
                    source_furniture_feedback_=kSourceFlagToolHintMessage;
                else if(flag_pole->source_variable_0!=0)
                    source_furniture_feedback_=kSourceFlagTakeHintMessage;
                else
                    source_furniture_feedback_=kSourceFlagHangHintMessage;
                source_furniture_feedback_seconds_=3.0f;
                return;
            }
            const auto& p=player_.state();
            if(step4b_.dog.perk_dog &&
               std::hypot(step4b_.dog_x-p.x,step4b_.dog_y-p.y)<=60.0f){
                const auto outcome=minidayz::items::source_recall_dog(
                    step4b_.dog,inventory_);
                (void)outcome;
                step4b_feedback("DOG RECALLED");
                return;
            }
            if(step4b_harvest_interact())return;
            if(step4b_open_airdrop_crate())return;
            if(step4b_pickup_runtime_ground())return;
            if(auto* gen=step4b_nearest_generator(p.x,p.y,40.0f)){
                gen->state_var5=minidayz::items::source_generator_toggle_state(
                    gen->state_var5);
                step4b_update_dianli();
                step4b_feedback(minidayz::items::source_generator_active(
                    gen->state_var5)?"GENERATOR ON":"GENERATOR OFF");
                return;
            }
            const std::uint16_t held=equipment_.equipped(
                minidayz::items::EquipmentSlot::hands);
            if((held==201 || held==206 || held==207) &&
               !step4b_player_in_house_zone346()){
                if(auto* field=minidayz::items::add_step4b_ground_item(
                       step4b_,p.x,p.y,1176)){
                    (void)field;
                    (void)ground_loot_.add(minidayz::items::GroundItem{728,1},
                        p.x,p.y);
                    step4b_lock_seconds_=2.0f;
                    step4b_feedback("FIELD READY");
                }
            }
            return;
        }
        const auto* p=world_.placement(chosen);
        if(p->object==kFurnitureBed){
            // Root event 948724703580895 chooses bed Sprite951 frame1
            // in the interaction picker; it is the SECOND frame in the
            // original bed-sheet0.png atlas, not a new artwork sheet.
            if(world_.set_placement_sprite_state(chosen,0,1,p->opacity))
                source_bed_selected_uid_=p->runtime_uid;
            // The original SleepApproved/GotoSleep hierarchy is separate:
            // do not skip days, heal or fake sleep without its full guards.
            // Bed_activated -> SleepApproved: show accurate original
            // rejection conditions; this is NOT full GotoSleep. The
            // remaining original guards/side effects must be ported first.
            const auto precheck=source_bed_sleep_precheck(
                day_night_.snapshot().timer_all,source_weather_exposure_,
                player_.state().hunger,player_.state().thirst);
            source_furniture_feedback_=source_bed_precheck_feedback(precheck);
            if(precheck==SourceBedSleepPrecheck::passed_known_conditions) {
                bool sheltered=false;
                const minidayz::WorldPoint player_pos{
                    player_.state().x,player_.state().y};
                // Root UID 145774090408998 requires collision with the
                // actual wall trigger 346 unless source perk_cn is active.
                // That perk is not yet represented, so do not invent it.
                for(const auto i:source_house_wall_indices_){
                    const auto* wall=world_.placement(i);
                    if(wall && world_.source_placement_active(*wall) && source_player_overlaps_world_sprite(
                        *wall,player_pos,wall->origin_x,wall->origin_y)){
                        sheltered=true;break;
                    }
                }
                if(!sheltered) {
                    source_furniture_feedback_="SLEEP RESTRICTED: NEED SHELTER";
                } else if(player_.state().bleeding>0.0f ||
                          player_.state().infection>0.0f) {
                    // Preserve source var22/35 medical exclusion rather
                    // than granting sleep through an unported condition.
                    source_furniture_feedback_="SLEEP RESTRICTED: WOUNDED";
                } else {
                    bool danger=false;
                    for(std::size_t n=0;n<npcs_.count();++n){
                        const auto* npc=npcs_.actor(n);
                        if(npc && npc->alive &&
                           std::hypot(npc->x-player_pos.x,
                                      npc->y-player_pos.y)<300.0f){
                            danger=true;break;
                        }
                    }
                    if(danger){
                        source_furniture_feedback_="SLEEP RESTRICTED: NEARBY THREAT";
                    }else{
                        const auto rules=preview_rules_;
                        const auto time=source_count_sleep_seconds(
                            day_night_.snapshot().timer_all,
                            player_.state().hunger,player_.state().thirst,
                            rules.hunger_drain_per_second*5.0f,
                            rules.thirst_drain_per_second*5.0f,
                            perks_.level(minidayz::items::SourcePerk::hamster),
                            perks_.level(minidayz::items::SourcePerk::camel));
                        if(time>=1.5f && std::isfinite(time)) {
                            source_sleep_={p->runtime_uid,1.0f,time};
                            // Bed button 422434553865245 resets perk_pilao at
                            // sleep start unless the Blood Bath night event
                            // perk_xieyue is active.
                            if(!source_blood_bath_.active())
                                source_fatigue_.reset();
                            source_furniture_feedback_="SLEEP APPROVED - FADING";
                        }else{
                            source_furniture_feedback_="SLEEP RESTRICTED: NO TIME";
                        }
                    }
                }
            }
            source_furniture_feedback_seconds_=3.0f;
            return;
        }
        if(p->object!=kFurniturePump)return;
        if(source_pump_pending_.runtime_uid)return;
        const auto water=source_pump_water_scaled(*p);
        if(water==0){
            source_furniture_feedback_="WATER PUMP EMPTY";
        }else if(player_.state().thirst>=preview_rules_.max_thirst){
            source_furniture_feedback_="THIRST ALREADY FULL";
        }else{
            const auto use=source_pump_draw_scaled(player_.state().thirst,
                water,preview_rules_.max_thirst);
            if(!use.can_use)return;
            // Root 401776724287473 deducts water BEFORE the wait.
            // Root 5981791044814398 captures the remaining low volume
            // and empties the pump AFTER the wait.
            if(use.consume_before_wait && !world_.set_source_pump_water_scaled(
                    chosen,water-use.consumed))return;
            source_pump_pending_={
                p->runtime_uid,static_cast<std::uint32_t>(chosen),
                kPumpUseDelay,use.thirst_gain,use.consume_before_wait};
            source_furniture_feedback_="DRINKING FROM WATER PUMP";
        }
        source_furniture_feedback_seconds_=3.0f;
    }

    void advance_source_furniture_wait(float dt) noexcept {
        if(!source_pump_pending_.runtime_uid || !std::isfinite(dt) ||
           dt<0.0f || !player_.state().alive)return;
        source_pump_pending_.seconds-=dt;
        if(source_pump_pending_.seconds>0.0f)return;
        const auto waiting=source_pump_pending_;
        source_pump_pending_={};
        const auto* p=world_.placement(waiting.index);
        if(!p || !world_.source_placement_active(*p) || p->runtime_uid!=waiting.runtime_uid ||
           !minidayz::world_source::source_furniture_active(*p) ||
           p->object!=minidayz::world_source::kFurniturePump)return;
        if(!waiting.consumed_before_wait &&
           !world_.set_source_pump_water(waiting.index,0))return;
        // The original adds the captured amount, then Update_Stats clamps
        // it; do not recalculate the drink using post-wait thirst.
        player_.adjust_thirst(waiting.thirst_gain,preview_rules_.max_thirst);
        source_furniture_feedback_="DRANK ORIGINAL PUMP WATER";
        source_furniture_feedback_seconds_=3.0f;
    }

    void update_source_furniture_bed_frame() noexcept {
        const minidayz::WorldPoint actor{
            player_.state().x,player_.state().y};
        // Root events 903835777805920 / 948724703580895 reset
        // every 951 to frame0, then highlight overlapping 951 at frame1.
        // The original does not require pressing A to show bed selection.
        source_bed_selected_uid_=0;
        for(auto idx:source_furniture_indices_){
            const auto* p=world_.placement(idx);
            if(!p || !world_.source_placement_active(*p) || p->object!=minidayz::world_source::kFurnitureBed)
                continue;
            const bool overlap=
                minidayz::world_source::source_furniture_active(*p) &&
                minidayz::world_source::source_player_overlaps_world_sprite(
                    *p,actor,p->origin_x,p->origin_y);
            const auto frame=minidayz::world_source::source_bed_overlap_frame(
                *p,overlap);
            if(p->source_frame!=frame || p->source_animation!=0)
                (void)world_.set_placement_sprite_state(idx,0,frame,p->opacity);
            if(overlap)source_bed_selected_uid_=p->runtime_uid;
        }
    }

    // Native circle-pad/D-pad cursor replaces Construct's mobile touch
    // Build-mode ghost position; all eligibility/mechanics come from root.
    bool wire_site_valid(float x,float y,bool vertical) const noexcept {
        if(!world_.bounds().contains({x,y}) ||
           std::hypot(x-player_.state().x,y-player_.state().y)>100.0f)return false;
        minidayz::WorldPlacement ghost{};
        ghost.object=573;ghost.source_frame=vertical?3:2;
        ghost.x=x;ghost.y=y;
        ghost.width=vertical?14:65;ghost.height=vertical?57:11;
        ghost.origin_x=vertical?0.5f:34.f/65;ghost.origin_y=vertical?30.f/57:6.f/11;
        ghost.scale_x=1;ghost.opacity=1;
        for(const auto i:wire_site_obstacles_){
            const auto* obstacle=world_.placement(i);
            if(obstacle && world_.source_placement_active(*obstacle) &&
               minidayz::world_source::source_house_sprites_overlap(ghost,*obstacle))return false;
        }
        const float side=std::min(ghost.width,ghost.height);
        const float length=std::max(ghost.width,ghost.height);
        const float left=x-ghost.width*ghost.origin_x,top=y-ghost.height*ghost.origin_y;
        for(float offset=0;offset<length;offset+=side){
            const float along=std::min(offset,length-side);
            const float cx=left+side/2+(vertical?0:along);
            const float cy=top+side/2+(vertical?along:0);
            if(terrain_collision_.tilemap_overlaps(208,cx,cy,side/2) ||
               terrain_collision_.tilemap_overlaps(211,cx,cy,side/2) ||
               world_.source_pond_overlaps(cx,cy,side/2))return false;
        }
        return true;
    }

    bool source_house_door_locked(std::uint64_t uid) const noexcept {
        return uid!=0 && std::binary_search(source_locked_house_doors_.begin(),
            source_locked_house_doors_.end(),uid);
    }

    void toggle_source_house_door_lock(std::uint64_t uid) noexcept {
        if(!uid)return;
        const auto it=std::lower_bound(source_locked_house_doors_.begin(),
                                       source_locked_house_doors_.end(),uid);
        if(it==source_locked_house_doors_.end() || *it!=uid)
            source_locked_house_doors_.insert(it,uid);
        else source_locked_house_doors_.erase(it);
    }

    bool return_source_lockpick_item() noexcept {
        using namespace minidayz::world_source;
        if(inventory_.add(kSourceLockpickItem,1))return true;
        return ground_loot_.add(minidayz::items::GroundItem{
            kSourceLockpickItem,1},player_.state().x,player_.state().y);
    }

    void refund_source_flag_pole_kit(std::size_t slot) noexcept {
        using namespace minidayz::world_source;
        if(slot<inventory_.capacity() &&
           inventory_.add_to_slot(slot,kSourceFlagPoleKitItem,1))return;
        if(inventory_.add(kSourceFlagPoleKitItem,1))return;
        const auto& actor=player_.state();
        (void)ground_loot_.add(minidayz::items::GroundItem{
            kSourceFlagPoleKitItem,1},actor.x,actor.y);
    }

    bool flag_pole_site_valid(float x,float y) const noexcept {
        using namespace minidayz::world_source;
        if(!world_ready_ || !world_.bounds().contains({x,y}) ||
           !source_flag_pole_site_within_range(
               player_.state().x,player_.state().y,x,y))return false;
        minidayz::WorldPlacement ghost{};
        ghost.layer=41; // original "Buildings" layer
        ghost.object=kSourceFlagGhostObject;
        ghost.source_frame=kSourceFlagGhostFrame;
        ghost.width=kSourceFlagGhostWidth;
        ghost.height=kSourceFlagGhostHeight;
        ghost.origin_x=kSourceFlagGhostOriginX;
        ghost.origin_y=kSourceFlagGhostOriginY;
        ghost.opacity=1.0f;
        ghost.x=x;ghost.y=y;
        for(const auto i:wire_site_obstacles_){
            const auto* obstacle=world_.placement(i);
            if(obstacle && world_.source_placement_active(*obstacle) &&
               source_house_sprites_overlap(ghost,*obstacle))return false;
        }
        const float left=x-ghost.width*ghost.origin_x;
        const float top=y-ghost.height*ghost.origin_y;
        const float side=std::min(ghost.width,ghost.height);
        const float length=std::max(ghost.width,ghost.height);
        for(float offset=0;offset<length;offset+=side){
            const float along=std::min(offset,length-side);
            const float cx=left+side/2+along;
            const float cy=top+side/2;
            if(terrain_collision_.tilemap_overlaps(208,cx,cy,side/2) ||
               terrain_collision_.tilemap_overlaps(211,cx,cy,side/2) ||
               world_.source_pond_overlaps(cx,cy,side/2))return false;
        }
        return true;
    }

    enum class SourceCodelockKind : std::uint8_t {none,classic,digital};

    std::uint64_t source_gate_time_minutes() const noexcept {
        return static_cast<std::uint64_t>(source_day_survived_)*1440u+
               day_night_.snapshot().timer_all;
    }

    std::uint64_t source_gate_time_seconds() const noexcept {
        return source_gate_time_minutes()*60u;
    }

    void play_source_gate_cue(
            minidayz::world_source::SourceGateCue cue) noexcept {
        using minidayz::world_source::SourceGateCue;
        using minidayz::OriginalWorldSound;
        switch(cue){
        case SourceGateCue::doorOpen:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::doorOpen);
            break;
        case SourceGateCue::doorMetalOpen:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::doorMetalOpen);
            break;
        case SourceGateCue::doorClose:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::doorClose);
            break;
        case SourceGateCue::doorMetalClose:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::doorMetalClose);
            break;
        case SourceGateCue::zippero:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::zippero);
            break;
        case SourceGateCue::sksClose1:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::sksClose1);
            break;
        case SourceGateCue::shotgunOpen:
            stage2_audio_.play_original_world_sound(OriginalWorldSound::shotgunOpen);
            break;
        default:break;
        }
    }

    std::size_t nearest_source_gate(float range,bool lockable_only) const noexcept {
        if(!world_ready_ || !std::isfinite(range) || range<0.0f)
            return world_.placement_count();
        const auto& actor=player_.state();
        std::size_t best=world_.placement_count();
        float best_distance=range+1.0f;
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* gate=world_.placement(i);
            if(!gate || gate->object!=minidayz::world_source::kSourceGateObject ||
               !world_.source_placement_active(*gate) ||
               gate->opacity<=0.0f)continue;
            if(lockable_only && !minidayz::world_source::source_gate_lockable(
                   gate->source_frame,gate->source_variable_1,
                   gate->source_variable_4))continue;
            const float distance=std::hypot(actor.x-gate->x,actor.y-gate->y);
            if(distance<=range && distance<best_distance){
                best=i;
                best_distance=distance;
            }
        }
        return best;
    }

    void set_source_codelock_message(const char* text) noexcept {
        if(!text)text="";
        std::snprintf(source_codelock_.message,
            sizeof(source_codelock_.message),"%s",text);
    }

    void open_source_codelock(SourceCodelockKind kind,
            std::uint8_t mode,std::size_t gate_index,std::uint16_t item_id,
            std::uint32_t master_code=0) noexcept {
        const auto* gate=world_.placement(gate_index);
        if(!gate || gate->object!=minidayz::world_source::kSourceGateObject)
            return;
        source_codelock_={};
        source_codelock_.active=true;
        source_codelock_.kind=kind;
        source_codelock_.mode=mode;
        source_codelock_.item_id=item_id;
        source_codelock_.master_code=master_code;
        source_codelock_.gate_uid=gate->runtime_uid;
        source_codelock_.length=
            kind==SourceCodelockKind::classic?4u:0u;
        if(kind==SourceCodelockKind::classic)
            set_source_codelock_message(mode==1u
                ? minidayz::world_source::kSourceGatePromptSet
                : minidayz::world_source::kSourceGatePromptEnter);
        else if(mode==1u)
            set_source_codelock_message(
                minidayz::world_source::kSourceGatePromptDigitalSet);
        else if(mode==3u)
            set_source_codelock_message(
                minidayz::world_source::kSourceGatePromptDigitalGuest);
        else
            set_source_codelock_message(
                minidayz::world_source::kSourceGatePromptEnter);
    }

    void close_source_codelock(bool refund_item) noexcept {
        if(refund_item && source_codelock_.item_id!=0)
            (void)add_source_flag_item(source_codelock_.item_id,1);
        source_codelock_=SourceCodelockUi{};
    }

    void set_source_codelock_feedback(const char* message) noexcept {
        source_furniture_feedback_=message?message:"";
        source_furniture_feedback_seconds_=3.0f;
    }

    std::size_t source_codelock_gate_index() const noexcept {
        if(!source_codelock_.gate_uid)return world_.placement_count();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* gate=world_.placement(i);
            if(gate && gate->runtime_uid==source_codelock_.gate_uid &&
               gate->object==minidayz::world_source::kSourceGateObject)
                return i;
        }
        return world_.placement_count();
    }

    bool use_source_codelock_item(std::size_t slot,
            std::uint16_t item_id) noexcept {
        using namespace minidayz::world_source;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=item_id)return false;
        if(!world_ready_ || !player_.state().alive ||
           source_bed_build_.active || source_bed_dismantle_.runtime_uid ||
           source_flag_wait_.runtime_uid || source_lockpick_.active ||
           source_codelock_.active || bridge_crossing_.active() ||
           item_use_runtime_.busy() || reload_timeline_.busy())return false;
        const std::size_t gate_index=nearest_source_gate(
            kSourceGateItemRange,true);
        if(gate_index>=world_.placement_count()){
            set_source_codelock_feedback(kSourceGateItemHintMessage);
            return true;
        }
        if(!inventory_.remove(slot,1))return false;
        open_source_codelock(item_id==kSourceGateDigitalCodelockItem
                ? SourceCodelockKind::digital:SourceCodelockKind::classic,
            1u,gate_index,item_id);
        selected_inventory_slot_=-1;
        return true;
    }

    bool request_source_gate_interaction() noexcept {
        using namespace minidayz::world_source;
        const std::size_t gate_index=nearest_source_gate(
            kSourceGateInteractRange,false);
        if(gate_index>=world_.placement_count())return false;
        const auto* gate=world_.placement(gate_index);
        if(!gate)return false;
        const auto& actor=player_.state();
        if(gate->source_variable_4==1u && source_gate_window_inside(
               gate->source_variable_4,
               static_cast<std::int8_t>(gate->source_variable_5&0xffu),
               gate->x,gate->y,actor.x,actor.y)){
            set_source_codelock_feedback(kSourceGateInsideWindowMessage);
            return true;
        }
        if(gate->source_frame==0u && gate->source_variable_1==1u){
            open_source_codelock(gate->source_variable_3==1u
                    ? SourceCodelockKind::digital
                    : SourceCodelockKind::classic,
                2u,gate_index,0);
            return true;
        }
        if(gate->source_frame==0u){
            const std::uint16_t animation=gate->source_animation;
            if(world_.open_source_gate(gate_index))
                play_source_gate_cue(source_gate_open_cue(animation));
            return true;
        }
        if(gate->source_frame==1u){
            const std::uint16_t animation=gate->source_animation;
            if(world_.close_source_gate(gate_index))
                play_source_gate_cue(source_gate_close_cue(animation));
            return true;
        }
        return false;
    }

    void update_source_gate_batteries() noexcept {
        if(!world_ready_)return;
        const std::uint64_t now=source_gate_time_minutes();
        if(now==source_gate_battery_minute_)return;
        source_gate_battery_minute_=now;
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* gate=world_.placement(i);
            if(gate && gate->object==minidayz::world_source::kSourceGateObject &&
               world_.source_placement_active(*gate))
                (void)world_.tick_source_gate_battery(i,now);
        }
    }

    bool source_codelock_valid_entry() const noexcept {
        return source_codelock_.length>=4u && source_codelock_.length<=6u;
    }

    void source_codelock_show_lock_result(
            const minidayz::world_source::SourceGateDigitalTry& result) noexcept {
        using namespace minidayz::world_source;
        if(result.status==SourceGateTryStatus::lock){
            char buffer[64]{};
            std::snprintf(buffer,sizeof(buffer),"%s%u s",
                kSourceGateKeypadLockedPrefix,result.retry_seconds);
            set_source_codelock_message(buffer);
        }else{
            set_source_codelock_message(kSourceGateWrongMessage);
        }
    }

    void update_source_codelock(const minidayz::InputState& input) noexcept {
        using namespace minidayz::world_source;
        const bool touch_pressed=input.touching && !touch_down_;
        touch_down_=input.touching;
        if(input.pressed & KEY_B){
            const bool refund=source_codelock_.mode==1u &&
                source_codelock_.item_id!=0;
            close_source_codelock(refund);
            return;
        }
        if(!touch_pressed)return;
        const int px=input.touch.px,py=input.touch.py;
        const auto hit=[&](float x,float y,float w,float h)noexcept{
            return px>=x && py>=y && px<x+w && py<y+h;
        };
        const std::size_t gate_index=source_codelock_gate_index();
        if(source_codelock_.kind==SourceCodelockKind::classic){
            for(std::size_t i=0;i<4u;++i){
                if(hit(36.0f+static_cast<float>(i)*64.0f,
                       72.0f,52.0f,44.0f)){
                    source_codelock_.digits[i]=source_gate_classic_digit_next(
                        source_codelock_.digits[i]);
                    return;
                }
            }
            if(source_codelock_.mode==1u){
                if(hit(40.0f,168.0f,110.0f,40.0f)){
                    const auto* gate=world_.placement(gate_index);
                    const std::uint32_t code=source_gate_classic_code(
                        source_codelock_.digits);
                    if(gate && world_.set_source_gate_lock(
                           gate_index,code,false,0)){
                        play_source_gate_cue(SourceGateCue::sksClose1);
                        set_source_codelock_feedback(kSourceGateSetMessage);
                        close_source_codelock(false);
                    }else{
                        set_source_codelock_feedback(
                            kSourceGateAlreadyLockedMessage);
                        close_source_codelock(true);
                    }
                }else if(hit(170.0f,168.0f,110.0f,40.0f))
                    close_source_codelock(true);
                return;
            }
            if(source_codelock_.mode==2u){
                const auto* gate=world_.placement(gate_index);
                const std::uint32_t code=source_gate_classic_code(
                    source_codelock_.digits);
                const bool match=gate && gate->source_variable_1==1u &&
                    static_cast<std::uint32_t>(gate->source_variable_2)==code;
                if(hit(8.0f,168.0f,96.0f,40.0f)){
                    if(match){
                        const std::uint16_t animation=gate->source_animation;
                        if(world_.open_source_gate(gate_index)){
                            play_source_gate_cue(
                                source_gate_open_cue(animation));
                            set_source_codelock_feedback(
                                kSourceGateUnlockedMessage);
                        }else set_source_codelock_feedback(
                            kSourceGateLockedMessage);
                        close_source_codelock(false);
                    }else set_source_codelock_message(kSourceGateWrongMessage);
                }else if(hit(112.0f,168.0f,112.0f,40.0f)){
                    if(match){
                        if(world_.remove_source_gate_lock(gate_index))
                            play_source_gate_cue(SourceGateCue::shotgunOpen);
                        (void)add_source_flag_item(
                            kSourceGateCodelockItem,1);
                        set_source_codelock_feedback(
                            kSourceGateRemovedMessage);
                        close_source_codelock(false);
                    }else set_source_codelock_message(kSourceGateWrongMessage);
                }else if(hit(232.0f,168.0f,80.0f,40.0f))
                    close_source_codelock(false);
            }
            return;
        }
        // Digital keypad: 1..9, 0, clear (10), backspace (11).
        static constexpr int keypad[12]={1,2,3,4,5,6,7,8,9,10,0,11};
        for(int i=0;i<12;++i){
            const int row=i/3,col=i%3;
            const float x=68.0f+static_cast<float>(col)*64.0f;
            const float y=66.0f+static_cast<float>(row)*30.0f;
            if(!hit(x,y,56.0f,26.0f))continue;
            const int key=keypad[i];
            if(key==10u){
                source_codelock_.length=0;
                for(auto& d:source_codelock_.digits)d=0;
            }else if(key==11u){
                if(source_codelock_.length>0u){
                    --source_codelock_.length;
                    source_codelock_.digits[source_codelock_.length]=0;
                }
            }else if(source_codelock_.length<6u){
                source_codelock_.digits[source_codelock_.length++]=key;
            }
            return;
        }
        auto confirm_digits=[&](std::uint32_t& entry)->bool{
            if(!source_codelock_valid_entry()){
                set_source_codelock_message(kSourceGateInvalidDigitsMessage);
                return false;
            }
            return source_gate_digital_code(
                source_codelock_.digits,source_codelock_.length,entry);
        };
        if(source_codelock_.mode==1u){
            if(hit(20.0f,198.0f,130.0f,32.0f)){
                std::uint32_t code{};
                if(!confirm_digits(code))return;
                const auto* gate=world_.placement(gate_index);
                if(gate && world_.set_source_gate_lock(gate_index,code,true,
                       source_gate_time_minutes())){
                    play_source_gate_cue(SourceGateCue::sksClose1);
                    set_source_codelock_feedback(kSourceGateSetMessage);
                    close_source_codelock(false);
                }else{
                    set_source_codelock_feedback(kSourceGateAlreadyLockedMessage);
                    close_source_codelock(true);
                }
            }else if(hit(170.0f,198.0f,130.0f,32.0f))
                close_source_codelock(true);
            return;
        }
        if(source_codelock_.mode==2u){
            const auto* gate=world_.placement(gate_index);
            const bool locked=gate && gate->source_variable_1==1u &&
                gate->source_variable_3==1u;
            auto try_code=[&](std::uint32_t& entry,
                    SourceGateDigitalTry& result)->bool{
                if(!confirm_digits(entry))return false;
                result=world_.source_gate_try_code(
                    gate_index,entry,source_gate_time_seconds());
                return true;
            };
            if(hit(8.0f,198.0f,70.0f,32.0f)){
                std::uint32_t entry{};
                SourceGateDigitalTry result{};
                if(!try_code(entry,result))return;
                if(result.status==SourceGateTryStatus::ok ||
                   result.status==SourceGateTryStatus::guest){
                    const std::uint16_t animation=gate->source_animation;
                    if(world_.open_source_gate(gate_index)){
                        play_source_gate_cue(source_gate_open_cue(animation));
                        set_source_codelock_feedback(
                            kSourceGateUnlockedMessage);
                    }else set_source_codelock_feedback(kSourceGateLockedMessage);
                    close_source_codelock(false);
                }else source_codelock_show_lock_result(result);
            }else if(hit(82.0f,198.0f,86.0f,32.0f)){
                std::uint32_t entry{};
                SourceGateDigitalTry result{};
                if(!try_code(entry,result))return;
                if(result.status==SourceGateTryStatus::ok){
                    if(world_.remove_source_gate_lock(gate_index))
                        play_source_gate_cue(SourceGateCue::shotgunOpen);
                    (void)add_source_flag_item(
                        kSourceGateDigitalCodelockItem,1);
                    set_source_codelock_feedback(kSourceGateRemovedMessage);
                    close_source_codelock(false);
                }else if(result.status==SourceGateTryStatus::guest){
                    set_source_codelock_message(
                        kSourceGateGuestRemoveRefusedMessage);
                }else source_codelock_show_lock_result(result);
            }else if(hit(172.0f,198.0f,80.0f,32.0f)){
                std::uint32_t entry{};
                SourceGateDigitalTry result{};
                if(!try_code(entry,result))return;
                if(result.status==SourceGateTryStatus::ok && locked){
                    source_codelock_.mode=3u;
                    source_codelock_.master_code=entry;
                    source_codelock_.length=0;
                    for(auto& d:source_codelock_.digits)d=0;
                    set_source_codelock_message(
                        kSourceGatePromptDigitalGuest);
                }else if(result.status==SourceGateTryStatus::guest){
                    set_source_codelock_message(
                        kSourceGateGuestOwnerOnlyMessage);
                }else source_codelock_show_lock_result(result);
            }else if(hit(256.0f,198.0f,60.0f,32.0f))
                close_source_codelock(false);
            return;
        }
        if(source_codelock_.mode==3u){
            if(hit(8.0f,198.0f,112.0f,32.0f)){
                std::uint32_t guest_code{};
                if(!confirm_digits(guest_code))return;
                const auto* gate=world_.placement(gate_index);
                if(gate && gate->source_variable_3==1u &&
                   gate->source_variable_1==1u &&
                   static_cast<std::uint32_t>(gate->source_variable_2)==
                       source_codelock_.master_code &&
                   world_.set_source_gate_guest(gate_index,guest_code)){
                    play_source_gate_cue(SourceGateCue::sksClose1);
                    set_source_codelock_feedback(kSourceGateGuestSetMessage);
                    close_source_codelock(false);
                }else set_source_codelock_message(
                    kSourceGateGuestOwnerOnlyMessage);
            }else if(hit(124.0f,198.0f,112.0f,32.0f)){
                const auto* gate=world_.placement(gate_index);
                if(gate && gate->source_variable_3==1u &&
                   gate->source_variable_1==1u &&
                   static_cast<std::uint32_t>(gate->source_variable_2)==
                       source_codelock_.master_code &&
                   world_.set_source_gate_guest(gate_index,0)){
                    play_source_gate_cue(SourceGateCue::sksClose1);
                    set_source_codelock_feedback(
                        kSourceGateGuestRemovedMessage);
                    close_source_codelock(false);
                }else set_source_codelock_message(
                    kSourceGateGuestOwnerOnlyMessage);
            }else if(hit(240.0f,198.0f,72.0f,32.0f))
                close_source_codelock(false);
        }
    }

    void render_source_codelock(minidayz::Renderer& renderer) noexcept {
        using namespace minidayz::world_source;
        const auto panel=C2D_Color32(35,31,27,255);
        const auto box=C2D_Color32(78,59,41,255);
        const auto edge=C2D_Color32(176,146,94,255);
        const auto text=C2D_Color32(239,227,196,255);
        const auto error=C2D_Color32(255,142,116,255);
        renderer.draw_solid_rect(0.0f,0.0f,320.0f,240.0f,panel,0.05f);
        const bool classic=source_codelock_.kind==SourceCodelockKind::classic;
        renderer.draw_text(classic?kSourceGateClassicTitle:kSourceGateDigitalTitle,
            classic?88.0f:75.0f,6.0f,0.40f,text);
        const char* prompt=source_codelock_.mode==1u
            ? (classic?kSourceGatePromptSet:kSourceGatePromptDigitalSet)
            : (source_codelock_.mode==3u
                ? kSourceGatePromptDigitalGuest
                : (classic?kSourceGatePromptEnter:
                            kSourceGatePromptEnter));
        renderer.draw_text(prompt,18.0f,28.0f,0.24f,text);
        if(classic){
            for(std::size_t i=0;i<4u;++i){
                const float x=36.0f+static_cast<float>(i)*64.0f;
                renderer.draw_solid_rect(x,72.0f,52.0f,44.0f,box,0.30f);
                renderer.draw_solid_rect(x,72.0f,52.0f,2.0f,edge,0.32f);
                const char digit=static_cast<char>('0'+
                    source_codelock_.digits[i]%10u);
                const char label[2]={digit,'\0'};
                renderer.draw_text(label,x+20.0f,82.0f,0.55f,text);
            }
            const auto button=[&](float x,const char* label,float tx){
                renderer.draw_solid_rect(x,168.0f,
                    x==40.0f?110.0f:(x==112.0f?112.0f:(x==232.0f?80.0f:110.0f)),
                    40.0f,box,0.35f);
                renderer.draw_solid_rect(x,168.0f,
                    x==40.0f?110.0f:(x==112.0f?112.0f:(x==232.0f?80.0f:110.0f)),
                    2.0f,edge,0.37f);
                renderer.draw_text(label,tx,181.0f,0.23f,text);
            };
            if(source_codelock_.mode==1u){
                button(40.0f,"Set code",76.0f);
                button(170.0f,"Cancel",210.0f);
            }else{
                button(8.0f,"Unlock",28.0f);
                button(112.0f,"Remove lock",132.0f);
                button(232.0f,"Cancel",250.0f);
            }
            if(source_codelock_.message[0])
                renderer.draw_text(source_codelock_.message,18.0f,132.0f,
                    0.21f,error);
            renderer.draw_text("TOUCH A DIGIT TO CHANGE IT",34.0f,220.0f,
                0.18f,text);
            return;
        }
        char display[8]{};
        for(std::uint8_t i=0;i<source_codelock_.length;++i)
            display[i]=static_cast<char>('0'+source_codelock_.digits[i]);
        renderer.draw_solid_rect(58.0f,46.0f,204.0f,22.0f,
            C2D_Color32(20,26,22,255),0.30f);
        renderer.draw_text(display[0]?display:"----",72.0f,51.0f,0.30f,text);
        static constexpr const char* key_labels[12]={
            "1","2","3","4","5","6","7","8","9","C","0","<"
        };
        for(int i=0;i<12;++i){
            const int row=i/3,col=i%3;
            const float x=68.0f+static_cast<float>(col)*64.0f;
            const float y=66.0f+static_cast<float>(row)*30.0f;
            renderer.draw_solid_rect(x,y,56.0f,26.0f,box,0.32f);
            renderer.draw_solid_rect(x,y,56.0f,2.0f,edge,0.34f);
            renderer.draw_text(key_labels[i],x+22.0f,y+6.0f,0.26f,text);
        }
        const auto action=[&](float x,float w,const char* label,float tx){
            renderer.draw_solid_rect(x,198.0f,w,32.0f,box,0.35f);
            renderer.draw_solid_rect(x,198.0f,w,2.0f,edge,0.37f);
            renderer.draw_text(label,tx,207.0f,0.19f,text);
        };
        if(source_codelock_.mode==1u){
            action(20.0f,130.0f,"Set code",62.0f);
            action(170.0f,130.0f,"Cancel",212.0f);
        }else if(source_codelock_.mode==2u){
            action(8.0f,70.0f,"Unlock",20.0f);
            action(82.0f,86.0f,"Remove lock",90.0f);
            action(172.0f,80.0f,"Guest code",180.0f);
            action(256.0f,60.0f,"Cancel",266.0f);
        }else{
            action(8.0f,112.0f,"Set guest",22.0f);
            action(124.0f,112.0f,"No guest",142.0f);
            action(240.0f,72.0f,"Cancel",252.0f);
        }
        if(source_codelock_.message[0])
            renderer.draw_text(source_codelock_.message,12.0f,182.0f,
                0.17f,error);
    }

    bool use_source_lockpick(std::size_t slot) noexcept {
        using namespace minidayz::world_source;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kSourceLockpickItem)return false;
        if(!world_ready_ || !player_.state().alive ||
           source_bed_build_.active || source_lockpick_.active ||
           bridge_crossing_.active() || item_use_runtime_.busy())return false;
        const auto& actor=player_.state();
        std::size_t gate_index=world_.placement_count();
        float gate_distance=std::numeric_limits<float>::max();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || p->object!=kSourceLockpickGate ||
               !world_.source_placement_active(*p) ||
               !source_lockpick_gate_target(
                   p->source_frame,p->source_variable_1))continue;
            const float d=std::hypot(p->x-actor.x,p->y-actor.y);
            if(source_lockpick_target_in_range(true,d) && d<gate_distance){
                gate_index=i;gate_distance=d;
            }
        }
        if(gate_index!=world_.placement_count()){
            const auto* gate=world_.placement(gate_index);
            if(!gate || !gate->runtime_uid)return false;
            if(source_lockpick_gate_digital_refusal(
                   gate->source_variable_1,gate->source_variable_3)){
                source_furniture_feedback_=kSourceLockpickDigitalMessage;
                source_furniture_feedback_seconds_=3.0f;
                return true;
            }
            if(!inventory_.remove(slot,1))return false;
            source_lockpick_={true,kSourceLockpickTotalSeconds,1,gate->runtime_uid};
            source_furniture_feedback_="";
            source_furniture_feedback_seconds_=0.0f;
            return true;
        }
        std::size_t door_index=world_.placement_count();
        float door_distance=std::numeric_limits<float>::max();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || p->object!=kSourceLockpickHouseDoor ||
               !world_.source_placement_active(*p) ||
               !source_lockpick_door_target(p->source_frame))continue;
            const float d=std::hypot(p->x-actor.x,p->y-actor.y);
            if(source_lockpick_target_in_range(false,d) && d<door_distance){
                door_index=i;door_distance=d;
            }
        }
        if(door_index!=world_.placement_count()){
            const auto* door=world_.placement(door_index);
            if(!door || !door->runtime_uid)return false;
            if(!inventory_.remove(slot,1))return false;
            source_lockpick_={true,kSourceLockpickTotalSeconds,2,door->runtime_uid};
            source_furniture_feedback_="";
            source_furniture_feedback_seconds_=0.0f;
            return true;
        }
        source_furniture_feedback_=kSourceLockpickHintMessage;
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    void advance_source_lockpick(float dt) noexcept {
        using namespace minidayz::world_source;
        if(!source_lockpick_.active)return;
        if(!std::isfinite(dt) || dt<0.0f)return;
        source_lockpick_.remaining-=dt;
        if(source_lockpick_.remaining>0.0f)return;
        const auto pending=source_lockpick_;
        source_lockpick_={};
        std::size_t index=world_.placement_count();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(p && p->runtime_uid==pending.runtime_uid){index=i;break;}
        }
        if(pending.target==1){
            if(index==world_.placement_count())return;
            const auto* gate=world_.placement(index);
            if(!gate || gate->object!=kSourceLockpickGate ||
               !source_lockpick_gate_target(
                   gate->source_frame,gate->source_variable_1))return;
            const auto roll=static_cast<std::uint32_t>(
                world_.source_random()()%101u);
            switch(source_lockpick_roll(roll)){
            case SourceLockpickRoll::success:
                (void)return_source_lockpick_item();
                (void)world_.open_source_picked_gate(
                    index,pending.runtime_uid);
                source_furniture_feedback_=kSourceLockpickSuccessMessage;
                break;
            case SourceLockpickRoll::held:
                (void)return_source_lockpick_item();
                source_furniture_feedback_=kSourceLockpickHeldMessage;
                break;
            case SourceLockpickRoll::broke:
                source_furniture_feedback_=kSourceLockpickBrokeMessage;
                break;
            }
            source_furniture_feedback_seconds_=3.0f;
            return;
        }
        if(pending.target==2){
            if(index==world_.placement_count())return;
            const auto* door=world_.placement(index);
            if(!door || door->object!=kSourceLockpickHouseDoor ||
               door->source_frame!=0u)return;
            const bool locked=source_house_door_locked(pending.runtime_uid);
            const auto action=source_lockpick_door_action(locked);
            if(action==SourceHouseDoorLockAction::none)return;
            toggle_source_house_door_lock(pending.runtime_uid);
            source_furniture_feedback_=
                action==SourceHouseDoorLockAction::pick
                    ?"HOUSE DOOR UNLOCKED":"HOUSE DOOR LOCKED";
            source_furniture_feedback_seconds_=3.0f;
        }
    }

    std::size_t nearest_source_flag_pole(float range) const noexcept {
        using namespace minidayz::world_source;
        if(!world_ready_ || !std::isfinite(range) || range<0.0f)
            return world_.placement_count();
        const auto& actor=player_.state();
        std::size_t chosen=world_.placement_count();
        float best=std::numeric_limits<float>::max();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(!p || p->object!=kSourceFlagPoleObject ||
               p->opacity<=0.0f || p->runtime_uid==0 ||
               !world_.source_placement_active(*p))continue;
            if(!source_flag_range_ok(
                   actor.x,actor.y,p->x,p->y,range))continue;
            const float d=std::hypot(p->x-actor.x,p->y-actor.y);
            if(d<best){best=d;chosen=i;}
        }
        return chosen;
    }

    bool remove_source_flag_rags() noexcept {
        using namespace minidayz::world_source;
        std::size_t total=0;
        for(std::size_t i=0;i<inventory_.capacity();++i){
            const auto* slot=inventory_.slot(i);
            if(slot && !slot->empty() && slot->item_id==kSourceFlagRagItem)
                total+=slot->count;
        }
        if(total<kSourceFlagRagsRequired)return false;
        auto next=inventory_;
        std::size_t left=kSourceFlagRagsRequired;
        for(std::size_t i=0;i<next.capacity() && left;++i){
            const auto* slot=next.slot(i);
            if(!slot || slot->empty() || slot->item_id!=kSourceFlagRagItem)
                continue;
            const std::size_t take=std::min<std::size_t>(left,slot->count);
            if(!next.remove(i,static_cast<std::uint16_t>(take)))return false;
            left-=take;
        }
        if(left)return false;
        inventory_=next;
        return true;
    }

    bool add_source_flag_item(std::uint16_t id,std::uint32_t count) noexcept {
        for(std::uint32_t i=0;i<count;++i){
            if(inventory_.add(id,1))continue;
            if(!ground_loot_.add({id,1,
                   minidayz::items::kUseSourceItemCondition,0},
                   player_.state().x,player_.state().y))return false;
        }
        return true;
    }

    bool use_source_flag_rags_hang(std::size_t slot) noexcept {
        using namespace minidayz::world_source;
        if(!world_ready_ || !player_.state().alive ||
           source_bed_build_.active || source_bed_dismantle_.runtime_uid ||
           source_lockpick_.active || bridge_crossing_.active() ||
           source_flag_wait_.runtime_uid || item_use_runtime_.busy() ||
           reload_timeline_.busy() || step4b_lock_seconds_>0.0f)return false;
        const auto index=nearest_source_flag_pole(kSourceFlagHangRange);
        const auto* pole=world_.placement(index);
        if(!pole || pole->source_variable_0!=0)return false;
        (void)slot;
        if(!remove_source_flag_rags()){
            source_furniture_feedback_=kSourceFlagHangHintMessage;
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        source_flag_wait_={pole->runtime_uid,index,kSourceFlagHangDelay,
            SourceFlagWaitKind::hang};
        selected_inventory_slot_=-1;
        source_furniture_feedback_="HANGING FLAG - ORIGINAL 3S";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    bool use_source_flag_dye(std::size_t slot) noexcept {
        using namespace minidayz::world_source;
        if(!world_ready_ || !player_.state().alive)return false;
        if(source_bed_build_.active || source_bed_dismantle_.runtime_uid ||
           source_lockpick_.active || bridge_crossing_.active() ||
           source_flag_wait_.runtime_uid || item_use_runtime_.busy() ||
           reload_timeline_.busy() || step4b_lock_seconds_>0.0f)return false;
        (void)slot;
        const auto index=nearest_source_flag_pole(kSourceFlagHangRange);
        const auto* pole=world_.placement(index);
        if(!pole || pole->source_variable_0==0){
            source_furniture_feedback_=kSourceFlagDyeHintMessage;
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        if(!world_.cycle_source_flag_pole_dye(index))return false;
        stage2_audio_.play_original_world_sound(
            minidayz::OriginalWorldSound::zippero);
        source_furniture_feedback_="FLAG DYED";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    bool request_source_flag_interaction() noexcept {
        using namespace minidayz::world_source;
        if(source_flag_wait_.runtime_uid)return true;
        if(!world_ready_ || !player_.state().alive)return false;
        const auto index=nearest_source_flag_pole(kSourceFlagToolRange);
        const auto* pole=world_.placement(index);
        if(!pole)return false;
        const std::uint16_t held=equipment_.equipped(
            minidayz::items::EquipmentSlot::hands);
        if(source_flag_dismantle_tool_ok(held)){
            source_flag_wait_={pole->runtime_uid,index,
                kSourceFlagDismantleDelay,SourceFlagWaitKind::dismantle};
            source_furniture_feedback_="DISMANTLING FLAG POLE - ORIGINAL 5S";
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        if(pole->source_variable_0!=0){
            source_flag_wait_={pole->runtime_uid,index,
                kSourceFlagTakeDelay,SourceFlagWaitKind::take};
            source_furniture_feedback_="TAKING FLAG DOWN - ORIGINAL 2S";
            source_furniture_feedback_seconds_=3.0f;
            return true;
        }
        source_furniture_feedback_=kSourceFlagHangHintMessage;
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    void advance_source_flag_wait(float dt) noexcept {
        using namespace minidayz::world_source;
        if(!source_flag_wait_.runtime_uid)return;
        source_flag_wait_.remaining-=std::max(0.0f,dt);
        if(source_flag_wait_.remaining>0.0f)return;
        const auto pending=source_flag_wait_;
        source_flag_wait_={};
        if(!world_ready_ || !player_.state().alive)return;
        const auto* pole=world_.placement(pending.index);
        if(!pole || pole->runtime_uid!=pending.runtime_uid ||
           pole->object!=kSourceFlagPoleObject || pole->opacity<=0.0f ||
           !world_.source_placement_active(*pole))return;
        if(pending.kind==SourceFlagWaitKind::hang){
            if(pole->source_variable_0!=0)return;
            if(!source_flag_range_ok(player_.state().x,player_.state().y,
                   pole->x,pole->y,kSourceFlagHangRange))return;
            if(world_.set_source_flag_pole_raised(pending.index,true)){
                stage2_audio_.play_original_world_sound(
                    minidayz::OriginalWorldSound::zippero);
                source_furniture_feedback_="FLAG HUNG";
                source_furniture_feedback_seconds_=3.0f;
            }
            return;
        }
        if(pending.kind==SourceFlagWaitKind::take){
            if(pole->source_variable_0==0)return;
            (void)add_source_flag_item(kSourceFlagRagItem,
                kSourceFlagRagsRequired);
            if(world_.set_source_flag_pole_raised(pending.index,false))
                stage2_audio_.play_original_world_sound(
                    minidayz::OriginalWorldSound::zippero);
            source_furniture_feedback_=kSourceFlagTakenMessage;
            source_furniture_feedback_seconds_=3.0f;
            return;
        }
        if(pending.kind==SourceFlagWaitKind::dismantle){
            (void)add_source_flag_item(kSourceFlagRagItem,
                kSourceFlagRagsRequired);
            (void)add_source_flag_item(kSourceFlagPoleKitItem,1);
            if(world_.dismantle_source_flag_pole(pending.index)){
                stage2_audio_.play_original_world_sound(
                    minidayz::OriginalWorldSound::trapBear0);
                source_furniture_feedback_=kSourceFlagPoleTakenMessage;
                source_furniture_feedback_seconds_=3.0f;
                rebuild_source_furniture();
                visibility_index_.rebuild(world_);
            }
        }
    }

    bool use_source_flag_pole_kit(std::size_t slot) noexcept {
        using namespace minidayz::world_source;
        const auto* item=inventory_.slot(slot);
        if(!item || item->empty() || item->item_id!=kSourceFlagPoleKitItem)
            return false;
        if(!world_ready_ || !player_.state().alive ||
           source_bed_build_.active || source_bed_dismantle_.runtime_uid ||
           source_flag_wait_.runtime_uid ||
           source_lockpick_.active || bridge_crossing_.active() ||
           item_use_runtime_.busy() || reload_timeline_.busy())return false;
        const auto& actor=player_.state();
        const float x=actor.x+50.0f,y=actor.y;
        if(!world_.bounds().contains({x,y}))return false;
        // item_activate returns -1, so the caller removes one kit before
        // Building_mode(22). Cancel child 7330696568217781 refunds it.
        if(!inventory_.remove(slot,1))return false;
        source_bed_build_={true,false,kSourceFlagBuildVariant,x,y,0.0f};
        source_bed_build_.wire_slot=slot;
        selected_inventory_slot_=-1;
        source_furniture_feedback_="FLAG POLE: MOVE, A PLACE, B CANCEL";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    bool source_bed_build_site_valid(float x,float y) const noexcept {
        using namespace minidayz::world_source;
        if(!world_ready_ || !world_.bounds().contains({x,y}) ||
           !source_bed_site_within_range(
                player_.state().x,player_.state().y,x,y))return false;
        minidayz::WorldPlacement ghost{};
        ghost.layer=41; // original "Buildings" layer
        ghost.object=kSourceBedGhostObject;
        ghost.source_frame=kSourceBedGhostFrame;
        ghost.width=kSourceBedGhostWidth;
        ghost.height=kSourceBedGhostHeight;
        ghost.origin_x=kSourceBedGhostOriginX;
        ghost.origin_y=kSourceBedGhostOriginY;
        ghost.opacity=1.0f;
        ghost.x=x;ghost.y=y;
        // Original 811103055423252 requires object573 collision overlap
        // with wall zone346. Use source per-frame collision polygons.
        // Reuse source-extracted 346 wall slots built once per world.
        // Scanning every authored Map placement each frame on a 3DS
        // would turn the original ghost preview into an O(world) stall.
        for(const auto i:source_house_wall_indices_){
            const auto* wall=world_.placement(i);
            if(wall && world_.source_placement_active(*wall) && source_house_sprites_overlap(ghost,*wall))
                return true;
        }
        return false;
    }

    void attempt_source_craft(std::size_t recipe) noexcept {
        using namespace minidayz::items;
        const auto* source_recipe=source_craft_recipe(recipe);
        if(!source_recipe ||
           pending_craft_recipe_<kSourceCraftRecipeCount) return;
        if(source_recipe->delay_seconds>0.0f){
            if(can_craft_from_inventory(inventory_,ground_loot_,
                    player_.state().x,player_.state().y,recipe)){
                pending_craft_recipe_=recipe;
                pending_craft_seconds_=source_recipe->delay_seconds;
                crafting_feedback_=CraftFeedback::pending;
            }else{
                crafting_feedback_=CraftFeedback::missing_or_full;
            }
        }else{
            const bool crafted=craft_from_inventory(inventory_,ground_loot_,
                player_.state().x,player_.state().y,recipe);
            crafting_feedback_=crafted
                ?CraftFeedback::success:CraftFeedback::missing_or_full;
            if(crafted)stage2_audio_.play_crafting();
        }
        crafting_feedback_elapsed_=0.0f;
    }

    bool begin_source_bed_craft(std::uint8_t variant) noexcept {
        using namespace minidayz::world_source;
        if(source_bed_build_.active ||
           source_bed_dismantle_.runtime_uid ||
           source_flag_wait_.runtime_uid ||
           pending_craft_recipe_<minidayz::items::kSourceCraftRecipeCount ||
           !source_bed_materials_available(inventory_,variant) ||
           world_.capture_source_constructed_beds().size()>=kSourceMaxBeds)
            return false;
        const float x=player_.state().x+50.0f;
        const float y=player_.state().y;
        if(!world_.bounds().contains({x,y}))return false;
        source_bed_build_={true,false,variant,x,y,0.0f};
        crafting_open_=false;
        selected_inventory_slot_=-1;
        source_furniture_feedback_="BED GHOST: MOVE, A PLACE, B CANCEL";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    void advance_source_bed_build(const minidayz::InputState& input,
                                  float dt) noexcept {
        using namespace minidayz::world_source;
        if(!source_bed_build_.active)return;
        auto& build=source_bed_build_;
        if(!build.confirmed){
            if(input.pressed & KEY_B){
                if(build.variant==kSourceFlagBuildVariant)
                    refund_source_flag_pole_kit(build.wire_slot);
                build={};return;
            }
            float mx=static_cast<float>(input.circle.dx)/156.0f;
            float my=-static_cast<float>(input.circle.dy)/156.0f;
            if(input.held & KEY_DLEFT)mx-=1.0f;
            if(input.held & KEY_DRIGHT)mx+=1.0f;
            if(input.held & KEY_DUP)my-=1.0f;
            if(input.held & KEY_DDOWN)my+=1.0f;
            const float speed=100.0f; // same native source 100 movement
            build.x+=mx*std::max(0.0f,dt)*speed;
            build.y+=my*std::max(0.0f,dt)*speed;
            if(build.variant==2 || build.variant==3){
                if(input.pressed & KEY_X)build.variant=build.variant==2?3:2;
                if((input.pressed & KEY_A) && wire_site_valid(build.x,build.y,build.variant==3)){
                    build.confirmed=true;
                    build.remaining=3.0f;
                }
                return;
            }
            if(build.variant==kSourceFlagBuildVariant){
                if(input.pressed & KEY_A){
                    if(flag_pole_site_valid(build.x,build.y)){
                        build.confirmed=true;
                        build.remaining=kSourceFlagBuildDelay;
                        source_furniture_feedback_="FLAG POLE: BUILDING (1s)";
                    }else source_furniture_feedback_="FLAG POLE: INVALID SITE";
                    source_furniture_feedback_seconds_=3.0f;
                }
                return;
            }
            if(input.pressed & KEY_A){
                if(source_bed_build_site_valid(build.x,build.y) &&
                   minidayz::world_source::source_bed_materials_available(
                       inventory_,build.variant)){
                    build.confirmed=true;
                    build.remaining=minidayz::world_source::kSourceBedBuildDelay;
                    source_furniture_feedback_="BUILDING BED - ORIGINAL 3S";
                }else source_furniture_feedback_="BED NEEDS HOUSE WALL + MATERIALS";
                source_furniture_feedback_seconds_=3.0f;
            }
            return;
        }
        build.remaining-=std::max(0.0f,dt);
        if(build.remaining>0.0f)return;
        auto inventory_after=inventory_;
        const auto x=build.x,y=build.y;
        if(build.variant==kSourceFlagBuildVariant){
            if(flag_pole_site_valid(x,y) && world_.add_source_flag_pole(x,y)){
                visibility_index_.rebuild(world_);
                source_furniture_feedback_="FLAG POLE BUILT";
            }else{
                refund_source_flag_pole_kit(build.wire_slot);
                source_furniture_feedback_="FLAG POLE BUILD CANCELLED";
            }
            source_furniture_feedback_seconds_=3.0f;
            build={};
            return;
        }
        if(build.variant==2 || build.variant==3){
            const auto* wire=inventory_after.slot(build.wire_slot);
            if(wire && wire->item_id==70 && inventory_after.remove(build.wire_slot,1) &&
               wire_site_valid(x,y,build.variant==3) &&
               world_.capture_source_constructed_beds().size()<minidayz::world_source::kSourceMaxBeds &&
               world_.add_source_deployed_wire(x,y,build.variant==3)){
                inventory_=inventory_after;
                visibility_index_.rebuild(world_);
            }
            build={};
            return;
        }
        const bool valid=source_bed_build_site_valid(x,y);
        const bool materials=
            minidayz::world_source::source_bed_consume_materials(
                inventory_after,build.variant);
        if(valid && materials &&
           world_.add_source_constructed_bed(x,y,build.variant)){
            inventory_=inventory_after;
            rebuild_source_furniture();
            visibility_index_.rebuild(world_);
            source_furniture_feedback_="BED BUILT FROM ORIGINAL MATERIALS";
            stage2_audio_.play_crafting();
        }else{
            source_furniture_feedback_="BED BUILD CANCELLED: INVALID SITE";
        }
        source_furniture_feedback_seconds_=3.0f;
        build={};
    }

    bool request_source_bed_dismantle() noexcept {
        if(source_bed_dismantle_.runtime_uid)return true;
        if(source_flag_wait_.runtime_uid)return true;
        const minidayz::WorldPoint actor{player_.state().x,player_.state().y};
        std::size_t chosen=world_.placement_count();
        float distance=std::numeric_limits<float>::max();
        for(auto idx:source_furniture_indices_){
            const auto* bed=world_.placement(idx);
            if(!bed || !world_.source_placement_active(*bed) || bed->object!=minidayz::world_source::kFurnitureBed ||
               !minidayz::world_source::source_furniture_active(*bed) ||
               bed->source_variable_0>1 ||
               !minidayz::world_source::source_player_overlaps_world_sprite(
                   *bed,actor,bed->origin_x,bed->origin_y))continue;
            const float d=std::hypot(bed->x-actor.x,bed->y-actor.y);
            if(d<distance){chosen=idx;distance=d;}
        }
        if(chosen==world_.placement_count())return false;
        const auto* bed=world_.placement(chosen);
        source_bed_dismantle_={bed->runtime_uid,chosen,
            minidayz::world_source::kSourceBedDismantleDelay};
        // Source UID 622329722190205 selects a random original chop
        // sample before its Wait(1), and spawns 317 at the bed hotspot.
        const auto noise=static_cast<std::uint32_t>(
            (bed->runtime_uid ^ world_seed_) & 3ULL);
        stage2_audio_.play_original_world_sound(
            static_cast<minidayz::OriginalWorldSound>(noise));
        source_furniture_feedback_="DISMANTLING BED - ORIGINAL 1S";
        source_furniture_feedback_seconds_=3.0f;
        return true;
    }

    void play_tree_contact_cues(
            const minidayz::world_source::SourceTreeCollisionResult& result) noexcept {
        using minidayz::OriginalWorldSound;
        constexpr const char* chop_names[]={"chop","chop2","chop3","chop4"};
        constexpr OriginalWorldSound chop_cues[]={
            OriginalWorldSound::chop1,OriginalWorldSound::chop2,
            OriginalWorldSound::chop3,OriginalWorldSound::chop4
        };
        for (std::size_t i=0; i<4; ++i) {
            if (std::strcmp(result.chop_sound,chop_names[i])==0) {
                stage2_audio_.play_original_world_sound(chop_cues[i]);
                break;
            }
        }
        if (result.outcome==minidayz::world_source::TreeHitOutcome::Fallen) {
            stage2_audio_.play_original_world_sound(
                std::strcmp(result.fall_sound,"treefall_02")==0
                    ? OriginalWorldSound::treefall02 : OriginalWorldSound::treefall03);
        }
    }

    void chop_facing_tree() noexcept {
        using minidayz::PlayerFacing;
        using minidayz::items::EquipmentSlot;
        using minidayz::world_source::TreeHitOutcome;

        const auto& actor=player_.state();
        const float dx=actor.facing==PlayerFacing::left ? -1.0f :
                       actor.facing==PlayerFacing::right ? 1.0f : 0.0f;
        const float dy=actor.facing==PlayerFacing::up ? -1.0f :
                       actor.facing==PlayerFacing::down ? 1.0f : 0.0f;
        constexpr int kChopReach=30;
        auto trunk=world_.placement_count();
        for (int distance=1; distance<=kChopReach; ++distance)
            if (blocked_at(this,actor.x+dx*distance,actor.y+dy*distance,&trunk))
                break;
        if (trunk==world_.placement_count()) return;

        const auto tool=equipment_.equipped(EquipmentSlot::hands);
        constexpr std::uint16_t kHatchet=202, kFireAxe=204;
        if (tool!=kHatchet && tool!=kFireAxe) {
            source_furniture_feedback_="EQUIP AN AXE TO CHOP";
            source_furniture_feedback_seconds_=3.0f;
            return;
        }
        const auto result=minidayz::world_source::apply_tree_trunk_contact(
            world_,trunk,ground_loot_,world_.source_random());
        if (result.outcome==TreeHitOutcome::Rejected) return;

        // The native X chop replaces the original held-tool melee strike.
        // Root Melee_2_auto event 2098275646157213, action 622291358919957:
        // subtract 0.25 condition (unless perk_wxnj == 1). Wear only once for
        // an accepted chop, including the final hit.
        (void)equipment_.apply_verified_wear_action(EquipmentSlot::hands,
            3528035038609865ULL,2098275646157213ULL,622291358919957ULL,
            true,source_world_rule_wxnj_);

        play_tree_contact_cues(result);
        if (result.outcome==TreeHitOutcome::Fallen) {
            source_furniture_feedback_="TREE FELLED";
            source_furniture_feedback_seconds_=3.0f;
        }
    }

    void advance_source_bed_dismantle(float dt) noexcept {
        if(!source_bed_dismantle_.runtime_uid)return;
        source_bed_dismantle_.remaining-=std::max(0.0f,dt);
        if(source_bed_dismantle_.remaining>0.0f)return;
        const auto pending=source_bed_dismantle_;
        source_bed_dismantle_={};
        const auto* bed=world_.placement(pending.index);
        if(!bed || bed->runtime_uid!=pending.runtime_uid ||
           bed->object!=minidayz::world_source::kFurnitureBed ||
           bed->opacity<=0.0f || bed->source_variable_0>1)return;
        const auto material=minidayz::world_source::source_bed_hides(
            static_cast<std::uint8_t>(bed->source_variable_0));
        // Root Check_space_inventory gives back Woodpiles50 and the
        // original Deer714 / Bear784 hide. Use ground if bag is full.
        auto after_inventory=inventory_;
        auto after_ground=std::unique_ptr<minidayz::items::GroundLootSystem>(
            new(std::nothrow) minidayz::items::GroundLootSystem(ground_loot_));
        if(!after_ground){
            source_furniture_feedback_="BED RECOVERY: MEMORY FULL";
            source_furniture_feedback_seconds_=3.0f;
            return;
        }
        const auto add=[&](std::uint16_t id) noexcept {
            if(after_inventory.add(id,1))return true;
            return after_ground->add({id,1,
                minidayz::items::kUseSourceItemCondition,0},
                bed->x,bed->y);
        };
        if(!material || !add(50) || !add(material)){
            source_furniture_feedback_="BED RECOVERY: BAG/GROUND FULL";
        }else if(world_.dismantle_source_bed(pending.index)){
            inventory_=after_inventory;
            ground_loot_=*after_ground;
            source_furniture_feedback_="BED DISMANTLED: MATERIALS RETURNED";
            rebuild_source_furniture();
            visibility_index_.rebuild(world_);
        }else source_furniture_feedback_="BED DISMANTLE CANCELLED";
        source_furniture_feedback_seconds_=3.0f;
    }

    // Root Bed_activated waits 1 original second before GotoSleep.
    // Do not advance time until the approval and source Count_sleep_hours
    // branch have both succeeded. Original 5s stat loops are discrete.
    void advance_source_sleep_wait(float dt) noexcept {
        if(!source_sleep_.runtime_uid || !std::isfinite(dt) || dt<0.0f)
            return;
        source_sleep_.remaining-=dt;
        if(source_sleep_.remaining>0.0f)return;
        const auto pending=source_sleep_;
        source_sleep_={};
        if(!player_.state().alive || !world_ready_)return;
        bool bed_valid=false;
        for(const auto index:source_furniture_indices_){
            const auto* bed=world_.placement(index);
            if(bed && world_.source_placement_active(*bed) && bed->runtime_uid==pending.runtime_uid &&
               minidayz::world_source::source_furniture_active(*bed)){
                bed_valid=true;break;
            }
        }
        if(!bed_valid)return;
        const auto steps=static_cast<unsigned>(
            std::floor(pending.sleep_seconds/5.0f));
        const auto minutes=static_cast<unsigned>(
            std::floor(pending.sleep_seconds/1.5f));
        // Source UID 985925996128270: repeat floor(sleep_seconds/5).
        for(unsigned i=0;i<steps && player_.state().alive;++i){
            player_.apply_source_needs_tick(preview_rules_,
                perks_.level(minidayz::items::SourcePerk::camel)>0,
                perks_.level(minidayz::items::SourcePerk::hamster)>0,
                perks_.source_sweethome_needs_gain());
            (void)player_.apply_source_body_temperature_tick(
                source_weather_exposure_);
            source_survival_.five_second_tick(player_,preview_rules_,
                selected_difficulty_,perks_,world_.source_random(),true);
        }
        // Root 717349066493382: floor(sleep_seconds/1.5) time ticks.
        const auto sleep_before=day_night_.snapshot();
        (void)day_night_.update(static_cast<float>(minutes)*1.5f);
        // Day_survived and perk_xieyue advance once per Timer_ALL minute
        // during sleep (2114731591979627/436554923290527).
        if(minutes>0){
            unsigned timer=sleep_before.timer_all;
            for(unsigned i=0;i<minutes;++i){
                if(++timer>1440u){timer=0; ++source_day_survived_;}
                source_blood_bath_.tick(source_world_rule_xgzz_,timer,
                    source_day_survived_);
            }
        }
        source_fatigue_.reset(); // Source sleep event 927813765637396.
        source_temperature_initialized_=false;
        stage2_audio_.set_environment_ambience(
            !day_night_.day_mode(),world_level_==4);
        source_furniture_feedback_=player_.state().alive?
            "WOKE UP - ORIGINAL SURVIVAL TICKS":
            "SLEEP ENDED - SURVIVOR DIED";
        source_furniture_feedback_seconds_=3.0f;
    }

    // Original bunker Sprite796 is a collision-triggered one-time lootbox
    // (event 389950912936355), NOT a searchable city-house cabinet.
    // Do not synthesize 796 objects for unrelated rooms: only act on
    // instances created by an original bunker event.
    void rebuild_source_interior_containers() noexcept {
        source_interior_container_indices_.clear();
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(p && p->object==minidayz::world_source::kSourceBunkerLootbox &&
               p->layer==minidayz::world_source::kSourceInteriorContainerLayer)
                source_interior_container_indices_.push_back(
                    static_cast<std::uint32_t>(i));
        }
    }

    void update_source_interior_containers(float dt) noexcept {
        const minidayz::WorldPoint player_pos{
            player_.state().x,player_.state().y};
        for(const auto idx:source_interior_container_indices_){
            const auto* box=world_.placement(idx);
            if(!box)continue;
            if(box->source_variable_1==1 && box->source_frame==minidayz::world_source::kSourceBunkerLootboxOpenedFrame){
                (void)world_.advance_source_bunker_lootbox_fade(idx,dt);
                continue;
            }
            if(!world_.source_placement_active(*box) || !minidayz::world_source::source_bunker_lootbox_closed(*box))continue;
            // Root 181.OnCollision(796): use the original active-frame
            // collider and hotspot, not a guessed radius or touch button.
            if(!minidayz::world_source::source_player_overlaps_world_sprite(
                  *box,player_pos,box->origin_x,box->origin_y))continue;
            // Do not consume an unopened box before its original contents
            // can be created. Unsupported source categories remain closed.
            const auto category=box->source_variable_0;
            if(minidayz::items::source_open_simple_box(
                world_,idx,player_pos,ground_loot_,world_.source_random(),perks_.level(minidayz::items::SourcePerk::farmer)) &&
                minidayz::items::source_box_requests_run_save(category)){
                // Source Save_run_progress (398740622982942) requires
                // levelchanging=0, saveandexit=0, sav_checked!=-2.
                // This normal Map update excludes menu/exit/level transitions
                // and has no tutorial save slot; use the existing run save.
                if(write_scene_save()){
                    has_saved_game_=true;
                    autosave_.reset();
                }else{
                    // Keep the opened box and loot; retry through autosave.
                    autosave_.request_retry();
                }
            }
        }
    }

    void rebuild_source_world_after_location_change() noexcept {
        rebuild_source_terminal();
        collision_index_.rebuild(world_);
        visibility_index_.rebuild(world_);
        rebuild_source_automatic_doors();
        rebuild_source_house_roofs();
        rebuild_source_contamination_zones();
        wire_placements_.clear();
        wire_scanned_count_=0;
        wire_slowdown_={};
        source_bleeding_decals_.clear();
        rebuild_source_furniture();
        rebuild_source_interior_containers();
        if(npc_ready_)
            (void)npcs_.update_source_markers(
                world_,player_.state().x,player_.state().y);
        step4b_scan_lazy_static_entities();
    }

    void restore_source_house_door_locks() noexcept {
        if(saved_house_door_locks_.empty())return;
        for(const auto uid:saved_house_door_locks_){
            if(source_locked_house_doors_.size()>=kMaxSavedHouseDoorLocks)break;
            for(std::size_t i=0;i<world_.placement_count();++i){
                const auto* p=world_.placement(i);
                if(p && p->object==349 && p->runtime_uid==uid &&
                   p->source_frame==0u && world_.source_placement_active(*p)){
                    source_locked_house_doors_.push_back(uid);
                    break;
                }
            }
        }
        saved_house_door_locks_.clear();
    }

    void rebuild_source_automatic_doors() {
        source_door_indices_.clear();
        source_locked_house_doors_.clear();
        source_lockpick_={};
        for(std::size_t i=0;i<world_.placement_count();++i){
            const auto* p=world_.placement(i);
            if(p && p->object==349)
                source_door_indices_.push_back(static_cast<std::uint32_t>(i));
        }
        // Rebuild when loading/generating the original source Map. This
        // vector is a per-frame transition guard, not a saved gameplay
        // state or a substitute for the original door Sprite frame.
        source_door_changed_this_tick_.assign(source_door_indices_.size(),0u);
        source_door_waits_.assign(source_door_indices_.size(),{});
    }

    void play_source_door_effect(
        minidayz::world_source::AutomaticDoorEffect effect) noexcept {
        using minidayz::world_source::AutomaticDoorEffect;
        switch(effect){
        case AutomaticDoorEffect::open_wood:
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::doorOpen);break;
        case AutomaticDoorEffect::close_wood:
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::doorClose);break;
        case AutomaticDoorEffect::open_metal:
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::doorMetalOpen);break;
        case AutomaticDoorEffect::close_metal:
            stage2_audio_.play_original_world_sound(
                minidayz::OriginalWorldSound::doorMetalClose);break;
        default:break;
        }
    }

    // Mobile GUI original marker506 type 2 arrives at the selected door.
    // On 3DS, A while overlapping a door replaces mobile marker arrival;
    // it is not a reproduction of the original touchscreen pathfinding.
    bool request_source_manual_door() noexcept {
        using namespace minidayz::world_source;
        const minidayz::WorldPoint actor{player_.state().x,player_.state().y};
        std::size_t best=source_door_indices_.size();
        float distance=std::numeric_limits<float>::max();
        for(std::size_t slot=0;slot<source_door_indices_.size();++slot){
            if(slot>=source_door_waits_.size() ||
               source_door_changed_this_tick_[slot] ||
               source_door_waits_[slot].effect!=AutomaticDoorEffect::none)continue;
            const auto* p=world_.placement(source_door_indices_[slot]);
            if(!p || !world_.source_placement_active(*p) || p->source_frame>1 ||
               !p->runtime_uid || source_house_door_locked(p->runtime_uid))continue;
            const auto* frame=source_door_point(p->source_animation,p->source_frame);
            if(!frame || !source_door_overlaps_player(*p,*frame,actor))continue;
            const float d=std::hypot(p->x-actor.x,p->y-actor.y);
            if(d<distance){distance=d;best=slot;}
        }
        if(best==source_door_indices_.size())return false;
        const auto index=source_door_indices_[best];
        const auto* p=world_.placement(index);
        const auto* frame=source_door_point(p->source_animation,p->source_frame);
        const bool opening=p->source_frame==0;
        const auto effect=opening ?
            (frame->metal?AutomaticDoorEffect::open_metal:AutomaticDoorEffect::open_wood):
            (frame->metal?AutomaticDoorEffect::close_metal:AutomaticDoorEffect::close_wood);
        if(opening && p->linked_runtime_uid)
            (void)world_.set_linked_door_solid_present(index,false);
        source_door_waits_[best]={effect,p->runtime_uid,0.01f,true};
        source_door_changed_this_tick_[best]=1u;
        return true;
    }

    void advance_source_door_waits(float dt) noexcept {
        if(!world_ready_ || !player_.state().alive ||
           !std::isfinite(dt))return;
        for(std::size_t slot=0;slot<source_door_waits_.size();++slot){
            auto& pending=source_door_waits_[slot];
            if(pending.effect==
                minidayz::world_source::AutomaticDoorEffect::none)continue;
            pending.seconds-=std::max(0.0f,dt);
            if(pending.seconds>0.0f)continue;
            const auto effect=pending.effect;
            const auto uid=pending.runtime_uid;
            const bool manual=pending.manual;
            pending={};
            if(slot>=source_door_indices_.size())continue;
            const auto index=source_door_indices_[slot];
            const auto* active_door=world_.placement(index);
            if(!active_door || !world_.source_placement_active(*active_door))continue;
            // A door's pending event always belongs to THAT generated
            // instance, even after loading a saved world or moving away.
            using minidayz::world_source::AutomaticDoorEffect;
            const bool opening=effect==AutomaticDoorEffect::open_wood ||
                               effect==AutomaticDoorEffect::open_metal;
            const bool applied=manual ?
                minidayz::world_source::apply_verified_door_frame_at_index(
                    world_,index,uid,opening?7258332154939593ULL:353730214514351ULL):
                minidayz::world_source::source_apply_auto_door_intention(
                    world_,index,uid,effect);
            if(applied){
                source_door_changed_this_tick_[slot]=1u;
                play_source_door_effect(effect);
            }else{
                // A failed/stale pending event must not leave an original
                // closed 349 with its Solid 348 already destroyed. Restore
                // only its own original collider from the live door frame.
                if(const auto* door=world_.placement(index);
                   door && door->runtime_uid==uid)
                    (void)world_.set_linked_door_solid_present(
                        index,door->source_frame==0u);
            }
        }
    }

    void update_source_automatic_doors() noexcept {
        if(!world_ready_ || !player_.state().alive)return;
        const minidayz::WorldPoint player_pos{
            player_.state().x,player_.state().y
        };
        for(std::size_t slot=0;slot<source_door_indices_.size();++slot){
            if(slot<source_door_changed_this_tick_.size() &&
               source_door_changed_this_tick_[slot])continue;
            if(slot<source_door_waits_.size() &&
               source_door_waits_[slot].effect!=
                   minidayz::world_source::AutomaticDoorEffect::none)
                continue;
            const auto index=source_door_indices_[slot];
            const auto* p=world_.placement(index);
            if(!p || !world_.source_placement_active(*p) ||
               source_house_door_locked(p->runtime_uid))continue;
            // Check the real source door dimensions and hotspot, not a
            // guessed 96px range that can suppress large doors and their
            // original wood/metal open/close sound events.
            if(!minidayz::world_source::source_sprite_might_touch_player(
                    p->x,p->y,p->width,p->height,p->scale_x,
                    player_pos.x,player_pos.y))continue;
            const auto event=
                minidayz::world_source::source_auto_door_intended_for_placement(
                    world_,index,player_pos);
            using minidayz::world_source::AutomaticDoorEffect;
            if(event!=AutomaticDoorEffect::none &&
               slot<source_door_waits_.size()){
                // Open source UID 6061166023614368 DESTROYS the
                // linked Solid 348 BEFORE System Wait(0.01), allowing
                // the player into the building immediately. After the
                // wait it selects door sprite frame 1 and plays its WAV.
                // Close UID 243854400993751 waits first; its SetFrame0
                // and linked Solid-348 Spawn happen on commit.
                const bool opening=
                    event==AutomaticDoorEffect::open_wood ||
                    event==AutomaticDoorEffect::open_metal;
                if(opening && p->linked_runtime_uid!=0)
                    (void)world_.set_linked_door_solid_present(index,false);
                source_door_waits_[slot]={event,p->runtime_uid,0.01f};
                source_door_changed_this_tick_[slot]=1u;
            }
        }
    }

    void start_next_source_map() noexcept {
        if (world_level_ >= 5) return;
        const auto destination_level = static_cast<std::uint8_t>(world_level_ + 1);
        auto destination_seed = world_seed_ ^
            (0x9e3779b9u + static_cast<std::uint32_t>(destination_level) * 0x85ebca6bu);
        if (destination_seed == 0) destination_seed = 0x6d696e69u;

        // Keep the active world and its save state usable until the
        // destination has generated and accepted the survivor's spawn.
        if (!travel_.begin(destination_seed, destination_level, 0, true, true, true, true, true, true, true, true, true,
                active_map_options_)) {
            travel_failed_ = true;
            return;
        }
        travel_failed_ = false;
        loading_world_ = true;
    }

    void fail_world_generation(bool traveling = false) noexcept {
        loading_world_ = false;
        if (traveling) {
            travel_.cancel();
            travel_failed_ = true;
            return;
        }
        world_ready_ = false;
        generation_failed_ = true;
        menu_active_ = true;
        menu_page_ = minidayz::menu::BootPage::main;
        menu_selection_ = minidayz::menu::default_selection(has_saved_game_);
        boot_input_gate_.reset();
    }

    void start_new_game() noexcept {
        bridge_crossing_.leave();
        continue_world_visual_state_=false;
        world_seed_ = make_new_world_seed();
        stage2_audio_.stop_environment_ambience();
        stage2_audio_.stop_rain_loop();
        footstep_elapsed_=0.0f;
        world_level_ = 0;
        active_map_options_ = map_menu_.options;
        legacy_world_generation_ = false;
        legacy_split_roads_ = false;
        legacy_crash_coordinates_ = false;
        legacy_site_generation_ = false;
        legacy_start_order_ = false;
        legacy_category3_events_ = false;
        legacy_category5_events_ = false;
        legacy_category46_events_ = false;
        legacy_category7_events_ = false;
        legacy_exact_crash_selection_ = false;
        legacy_active_location_events_ = false;
        legacy_service_quotas_ = false;
        legacy_service_locations_ = false;
        player_ = minidayz::PlayerSystem(make_initial_state());
        player_.set_source_skin(
            minidayz::stage1::kOriginalPlayerSkins[selected_skin_].object);
        inventory_.clear();
        equipment_.clear();
        inventory_.bind_source_storage(equipment_.clothing_pockets());
        ground_loot_.clear();
        tents_.clear();
        stashes_.clear();
        day_night_.reset();
        twilight_fade_.reset();
        rain_timer_.reset();
        loot_timer_.reset();
        item_use_runtime_.clear();
        source_campfires_.clear();
        for(auto& explosion:source_c4_explosions_)explosion={};
        for(auto& visuals:source_c4_visuals_)visuals={};
        if(!minidayz::items::reset_step4b_runtime(step4b_)){
            fail_world_generation();
            return;
        }
        step4b_progress_=minidayz::items::Step4bProgressSnapshot{};
        source_map_reveal_={};
        step4b_lock_seconds_=0.0f;
        source_dead_animation_elapsed_=0.0f;
        source_energy_drink_.clear();
        source_survival_.clear();
        smoke_age_=1.2f;
        perks_.clear();
        source_temperature_initialized_ = false;
        source_weather_exposure_ = 0.0f;
        source_body_tick_elapsed_ = 0.0f;
        source_bleeding_tick_elapsed_=0.0f;
        source_bleed_flash_started_=false;
        source_furniture_indices_.clear();
        source_flag_wait_={};
        source_flag_cloth_elapsed_=0.0f;
        source_codelock_=SourceCodelockUi{};
        source_gate_battery_minute_=~std::uint64_t{0};
        source_pump_pending_={};
        source_terminal_={};
        source_terminal_index_=0xffffffffu;
        source_terminal_wait_={};
        source_refuel_wait_=0.0f;
        source_terminal_map_fs_=false;
        saved_terminal_={};
        saved_terminal_pending_=false;
        source_bed_selected_uid_=0;
        source_furniture_feedback_="";
        source_furniture_feedback_seconds_=0.0f;
        last_source_warmth_ = 0.0f;
        last_source_snowborn_level_ = 0;
        minimap_open_=false;
        nearby_open_=false;
        inventory_page_ = 0;
        storage_page_ = 0;
        crafting_page_ = 0;
        selected_perk_ = 0;
        crafting_feedback_ = CraftFeedback::none;
        crafting_feedback_elapsed_ = 0.0f;
        pending_craft_recipe_ = minidayz::items::kSourceCraftRecipeCount;
        pending_craft_seconds_ = 0.0f;
        storage_open_ = false;
        crafting_open_ = false;
        perks_open_ = false;
        details_open_ = false;
        details_scroll_=0;
        tap_was_selected_ = false;
        selected_inventory_slot_ = -1;
        selected_equipment_slot_=-1;
        active_held_slot_=minidayz::items::EquipmentSlot::hands;
        active_quick_pistol_=false;
        reload_timeline_.clear();
        source_combat_reset();
        drag_moved_=false;
        drag_source_slot_=-1;
        drag_equipped_source_slot_=-1;
        drag_target_slot_=-1;
        drag_target_equipment_slot_=-1;
        combine_popup_.clear();
        saved_house_door_locks_.clear();
        source_compass_active_=false;
        source_compass_remove_open_=false;
        source_compass_tick_remaining_=0.0f;
        source_compass_direction_=0;
        source_compass_degrees_=0;
        source_compass_text_[0]='\0';
        autosave_.reset();
        new_game_generation_ = true;
        death_saved_ = false;
        paused_ = false;
        // Keep the old Continue entry available if the new world fails.
        // The save file is replaced only after successful generation.
        begin_world_generation();
    }

    // Original Construct Game_events "Start events":
    // PlayerBase SetPosition UID 9846853259707545: (600,
    // 1500 + random(LayoutHeight-5000)) on Map.
    // CurrentLevel>4 overrides with UID 641409757696071:
    // (random(1000,16500),373).
    // Never retry, snap to a road, or shift the position on collision:
    // those extra rules changed the original starting position.
    bool place_new_player_on_generated_map(minidayz::WorldSystem& destination,
                                           minidayz::PlayerState& state) noexcept {
        const auto& bounds=destination.bounds();
        if(!(bounds.width>0.0f && bounds.height>0.0f))return false;
        minidayz::WorldPoint start{};
        if (destination.source_start_position(start)) {
            if (!bounds.contains(start)) return false;
            state.x=start.x;
            state.y=start.y;
            return true; // no additional random draw after loot generation
        }
        // Compatibility for a caller using the pre-v27 native pipeline.
        // Continue restores its saved XY and never calls this fallback.
        auto& source_rng=destination.source_random();
        const double unit=static_cast<double>(source_rng())/4294967296.0;
        const bool snow=destination.generation_level()==4u; // legacy native rule
        const double range=std::max(0.0,
            static_cast<double>(bounds.height)-
            minidayz::stage1::kNormalPlayerStartLayoutMargin);
        const float px=snow?
            static_cast<float>(minidayz::stage1::kSnowPlayerStartXMin+
                unit*(minidayz::stage1::kSnowPlayerStartXMax-
                      minidayz::stage1::kSnowPlayerStartXMin))
            :minidayz::stage1::kNormalPlayerStartX;
        const float py=snow?minidayz::stage1::kSnowPlayerStartY:
            static_cast<float>(
                minidayz::stage1::kNormalPlayerStartYBase+unit*range);
        if(!std::isfinite(px)||!std::isfinite(py))return false;
        state.x=px;
        state.y=py;
        return true;
    }

    void begin_world_generation() noexcept {
        generation_failed_ = false;
        travel_failed_ = false;
        world_ready_ = false;
        npc_ready_ = false;
        menu_active_ = true;
        source_door_indices_.clear();
        source_door_changed_this_tick_.clear();
        source_door_waits_.clear();
        source_roof_indices_.clear();
        source_house_interior_indices_.clear();
        source_house_wall_indices_.clear();
        source_overlapping_wall_indices_.clear();
        source_foundation_tint_.clear();
        source_player_outline_=false;
        source_roof_elapsed_=0.0f;
        source_roof_background_layer_=0xffff;
        world_.set_source_map_options(active_map_options_);
        loading_world_ = world_.begin_source_generation(world_seed_, "Map", world_level_, 0, legacy_world_generation_, legacy_split_roads_, legacy_crash_coordinates_, legacy_site_generation_, !legacy_start_order_, !legacy_category3_events_, !legacy_category5_events_, !legacy_category46_events_, !legacy_category7_events_, !legacy_exact_crash_selection_, !legacy_active_location_events_, !legacy_service_quotas_, !legacy_service_locations_);
        if (!loading_world_) fail_world_generation();
    }

    static minidayz::PlayerState make_initial_state() noexcept {
        minidayz::PlayerState state{};
        state.x = 160.0f;
        state.y = 120.0f;
        state.health = 100.0f;
        // Original Map Sprite181 UID923 starting body stats. The
        // perk_pz=1 special seed override is not ordinary New Game.
        state.hunger = 75.0f;
        state.thirst = 75.0f;
        state.temperature = 75.0f;
        state.alive = true;
        return state;
    }

    float source_terrain_movement_penalty(float x,float y) const noexcept {
        const int frame=world_.source_ground_frame_at(x,y);
        if(frame!=13 && frame!=14)return 0.0f;
        bool indoors=false;
        for(const auto index:source_house_wall_indices_){
            const auto* zone=world_.placement(index);
            if(zone && world_.source_placement_active(*zone) &&
               minidayz::world_source::source_player_base_overlaps_wall(*zone,{x,y})){
                indoors=true;break;
            }
        }
        // Source 181 is the 30x30 interaction sprite, not the independent
        // 2x2 PlayerBase used by the original house-zone overlap condition.
        // Rain Boots 1401 (perk_xie 6) and legacy perks 7/8 clear var7.
        const auto boot_perk=minidayz::items::source_boot_perk_value(
            source_survival_.accessory(1).item);
        return minidayz::stage1::source_player_terrain_slowdown(frame,
            terrain_collision_.sand_overlaps(x,y,15.0f),indoors,false,
            minidayz::stage1::source_boot_ignores_terrain_slowdown(boot_perk));
    }
    void play_source_footsteps(float x,float y) noexcept {
        using minidayz::terrain::FootstepSurface;
        bool indoors=false, wood=false, concrete=false;
        for(const auto index:source_house_wall_indices_){
            const auto* zone=world_.placement(index);
            if(!zone || !world_.source_placement_active(*zone) || !minidayz::world_source::source_player_base_overlaps_wall(*zone,{x,y}))
                continue;
            indoors=true;
            wood |= zone->source_variable_1==1;
            concrete |= zone->source_variable_1==2;
        }
        // Each material is a separate picked-instance subevent of overlap 346.
        if(wood)stage2_audio_.play_footstep(FootstepSurface::wood,world_.source_random()());
        if(concrete)stage2_audio_.play_footstep(FootstepSurface::concrete,world_.source_random()());
        if(!indoors)stage2_audio_.play_footstep(terrain_surface_at(x,y),world_.source_random()());
    }

    minidayz::terrain::FootstepSurface terrain_surface_at(
        float x,float y) const noexcept {
        if(world_.source_pond_contains(x,y,false))
            return minidayz::terrain::FootstepSurface::shallow_water;
        const auto surface=terrain_collision_.surface_at(x,y);
        if (surface!=minidayz::terrain::FootstepSurface::ground)
            return surface;
        const auto& grid=world_.grid();
        const auto& bounds=world_.bounds();
        if(grid.width()==0||grid.height()==0||
           bounds.width<=0.0f||bounds.height<=0.0f||x<0.0f||y<0.0f||
           x>=bounds.width||y>=bounds.height)
            return surface;
        if(world_.source_ground_frame_at(x,y)==15)
            return minidayz::terrain::FootstepSurface::road;
        // The fifth original ground sheet is snow and has its own
        // snow_run WAV set; don't use ordinary hard-earth footsteps there.
        if(world_level_==4)
            return minidayz::terrain::FootstepSurface::snow;
        return surface;
    }

    static bool blocked(void* context, float x, float y) noexcept {
        return blocked_at(context,x,y,nullptr);
    }

    static bool blocked_at(const void* context,float x,float y,std::size_t* trunk) noexcept {
        const auto* scene = static_cast<const WorldPreviewScene*>(context);
        if (!scene || !std::isfinite(x) || !std::isfinite(y) ||
            x < 0.0f || y < 0.0f ||
            x > scene->world_.bounds().width ||
            y > scene->world_.bounds().height)
            return true;
        const auto* map_layout = minidayz::stage1::find_layout("Map");
        if (!map_layout) return true;
        const auto map_index = static_cast<std::uint16_t>(
            map_layout - minidayz::stage1::kLayoutTable);
        // Original Construct instance positions are relative to their
        // sprite origins, not always their upper-left corners.
        for(const auto& solid:scene->world_.source_bridge_solids()){
            bool known=false;
            if(minidayz::world_source::source_building_polygon_contains(
                    solid,{x,y},known))return true;
            if(!known && minidayz::terrain::source_solid_sprite_contains(
                    solid.x,solid.y,solid.width,solid.height,
                    solid.origin_x,solid.origin_y,solid.angle,x,y,solid.scale_x))
                return true;
        }
        if (scene->terrain_collision_.blocked(x,y) ||
            scene->world_.source_pond_contains(x,y,true)) return true;
        // Original deployed tent foundation Sprite398 has Solid behavior.
        // It lives in the survivor tent store, not the static world index.
        // Root frame[10] is a concave U-shaped wall with an open entrance.
        // Use the source mask in pixel coordinates relative to its hotspot
        // (25,33), leaving the interior walkable; never block the roof PNG.
        for(std::size_t i=0;i<scene->tents_.tent_count();++i){
            const auto* tent=scene->tents_.tent(i);
            if(!tent)continue;
            const auto* frame=minidayz::stage1::source_building_frame_geometry(398,0,0);
            if(!frame)continue;
            minidayz::WorldPlacement solid{};
            solid.object=398;solid.x=tent->x;solid.y=tent->y;
            solid.width=frame->width;solid.height=frame->height;
            solid.origin_x=frame->origin_x;solid.origin_y=frame->origin_y;
            solid.scale_x=1.0f;
            if(minidayz::terrain::source_world_solid_mask_contains(solid,x,y))return true;
        }
        for (const auto i : scene->collision_index_.candidates(x,y)) {
            const auto* placement = scene->world_.placement(i);
            // A tilemap's rectangular bounds mostly contain EMPTY cells.
            // Only actual original Solid cells (above) are obstacles.
            if (placement) {
                const auto* kind= minidayz::stage1::find_object(placement->object);
                if (kind && kind->type==16) continue;
            }
            if (!placement || !scene->world_.source_placement_active(*placement) ||
                placement->width <= 0.0f || placement->height <= 0.0f ||
                minidayz::terrain::source_visual_roof_overlay(
                    placement->object)) continue;
            const auto* layer = minidayz::stage1::find_layer(
                map_index, placement->layer);
            if (!layer) continue;
            const bool building = minidayz::terrain::source_building_collision_layer(
                layer->name,placement->object);
            // Construct sprite collision is behavior-based. Visible
            // building floors/decor must not become opaque solid walls.
            // A Solid may live on any source layer. The tree fallback
            // below is the only canopy exception; paired trees use their
            // actual source companion, including its changed stump frame.
            // Opening a source door removes the linked Solid object
            // from collision/picking and drawing. A parked native sprite
            // with opacity 0 preserves its stable original UID linkage.
            if(placement->object==348 &&
               placement->linked_runtime_uid!=0 &&
               placement->opacity<=0.0f)continue;
            if(placement->object==minidayz::world_source::kSourceGateObject){
                // Closed gate uses the decoded linked Solid 348 footprint
                // (22x6, angle+6). Open gates stay walkable.
                if(placement->source_frame==0u){
                    constexpr float radians=0.01745329251994329577f;
                    const float angle=(placement->angle+6.0f)*radians;
                    const float dx=x-placement->x;
                    const float dy=y-placement->y;
                    const float lx=dx*std::cos(angle)+dy*std::sin(angle);
                    const float ly=-dx*std::sin(angle)+dy*std::cos(angle);
                    if(std::fabs(lx)<=11.0f && std::fabs(ly)<=3.0f)return true;
                }
                continue;
            }
            if(placement->object==349){
                // A linked original Solid 348 owns this doorway's actual
                // collision. Don't test its decorative door sheet twice.
                if(placement->linked_runtime_uid!=0)continue;
                // Source fallback for an unpaired/unmapped original door.
                if(!building || placement->source_frame!=0)continue;
                bool source_collider_known=false;
                const bool hit=
                    minidayz::world_source::original_closed_door_solid_contains(
                        *placement,{x,y},source_collider_known);
                if(hit)return true;
                if(source_collider_known)continue;
                // Unmapped original animations must remain safely closed
                // rather than silently creating a walk-through wall.
                if(minidayz::terrain::source_solid_sprite_contains(
                        placement->x,placement->y,
                        placement->width,placement->height,
                        placement->origin_x,placement->origin_y,
                        placement->angle,x,y,placement->scale_x))
                    return true;
                continue;
            }
            // Original tree trunks are linked invisible Sprite345 on
            // zed_resp. Keep player collision consistent with the world
            // broadphase: ordinary zombie/loot respawn markers stay nonsolid.
            // Grounded tree trunk fallback for unlinked/authored originals.
            // Test the original Sprite345 Imagepoint1 footprint, not the
            // entire visible tree canopy. The linked 345 companion still
            // participates in collision independently.
            if (std::strcmp(layer->name,"Trees")==0 &&
                (minidayz::world_source::source_tree_impact_point(
                    placement->object)!=nullptr ||
                 placement->object==210)) {
                if(placement->linked_runtime_uid==0 &&
                   (minidayz::terrain::source_standing_tree_trunk_contains(
                        *placement,x,y) ||
                   minidayz::terrain::source_tree_block_solid_contains(
                        *placement,x,y)))return true;
                continue;
            }
            if(!minidayz::stage1::source_object_has_solid_behavior(
                   placement->object))continue;
            if(minidayz::terrain::source_world_solid_mask_contains(
                   *placement,x,y)){
                if(trunk && placement->object==minidayz::world_source::kOriginalTreeHitboxObject &&
                   placement->source_frame==minidayz::world_source::kOriginalTreeStandingHitboxFrame &&
                   placement->linked_runtime_uid)
                    *trunk=i;
                return true;
            }
        }
        return false;
    }

    minidayz::WorldSystem world_{};
    minidayz::WorldSpecialTerrain menu_source_terrain_{};
    minidayz::terrain::SolidTerrain terrain_collision_{};
    minidayz::terrain::SourceObstacleIndex collision_index_{};
    struct SourceDoorWait {
        minidayz::world_source::AutomaticDoorEffect effect{
            minidayz::world_source::AutomaticDoorEffect::none};
        std::uint64_t runtime_uid{};
        float seconds{};
        bool manual{};
    };
    struct SourcePumpWait {
        std::uint64_t runtime_uid{};
        std::uint32_t index{};
        float seconds{};
        float thirst_gain{};
        bool consumed_before_wait{};
    };
    struct SourceBedBuild {
        bool active{};
        bool confirmed{};
        std::uint8_t variant{};
        float x{},y{},remaining{};
        std::size_t wire_slot{};
    };
    struct SourceBedDismantle {
        std::uint64_t runtime_uid{};
        std::size_t index{};
        float remaining{};
    };
    SourceBedBuild source_bed_build_{};
    SourceBedDismantle source_bed_dismantle_{};
    enum class SourceFlagWaitKind : std::uint8_t {none,hang,take,dismantle};
    struct SourceFlagWait {
        std::uint64_t runtime_uid{};
        std::size_t index{};
        float remaining{};
        SourceFlagWaitKind kind{SourceFlagWaitKind::none};
    };
    SourceFlagWait source_flag_wait_{};
    float source_flag_cloth_elapsed_{};
    struct SourceLockpickAction {
        bool active{};
        float remaining{};
        std::uint8_t target{};
        std::uint64_t runtime_uid{};
    };
    SourceLockpickAction source_lockpick_{};
    struct SourceCodelockUi {
        bool active{};
        SourceCodelockKind kind{SourceCodelockKind::none};
        std::uint8_t mode{};
        std::uint16_t item_id{};
        std::uint32_t master_code{};
        std::uint64_t gate_uid{};
        std::uint8_t digits[6]{};
        std::uint8_t length{};
        char message[64]{};
    };
    SourceCodelockUi source_codelock_{};
    std::uint64_t source_gate_battery_minute_{~std::uint64_t{0}};
    static constexpr std::size_t kMaxSavedHouseDoorLocks=512u;
    std::vector<std::uint64_t> source_locked_house_doors_{};
    std::vector<std::uint64_t> saved_house_door_locks_{};
    bool source_compass_active_{};
    bool source_compass_remove_open_{};
    float source_compass_tick_remaining_{};
    int source_compass_direction_{};
    int source_compass_degrees_{};
    char source_compass_text_[64]{};
    struct SourceSleepWait {
        std::uint64_t runtime_uid{};
        float remaining{};
        float sleep_seconds{};
    };
    SourceSleepWait source_sleep_{};
    std::vector<std::uint32_t> source_furniture_indices_{};
    std::vector<std::uint32_t> source_interior_container_indices_{};
    SourcePumpWait source_pump_pending_{};
    struct SourceTerminalWait {
        bool active{};
        bool starting{};
        std::uint64_t runtime_uid{};
        std::uint32_t index{};
        float seconds{};
    };
    minidayz::items::SourceRadiationTerminal source_terminal_{};
    std::uint32_t source_terminal_index_{0xffffffffu};
    SourceTerminalWait source_terminal_wait_{};
    float source_refuel_wait_{};
    bool source_terminal_map_fs_{};
    minidayz::items::SourceRadiationTerminal::Snapshot saved_terminal_{};
    bool saved_terminal_pending_{};
    std::uint64_t source_bed_selected_uid_{};
    const char* source_furniture_feedback_="";
    float source_furniture_feedback_seconds_{};
    std::vector<std::uint32_t> source_door_indices_{};
    std::vector<std::uint8_t> source_door_changed_this_tick_{};
    std::vector<SourceDoorWait> source_door_waits_{};
    std::vector<std::uint32_t> source_roof_indices_{};
    std::vector<std::uint32_t> source_house_interior_indices_{};
    std::vector<std::uint32_t> wire_site_obstacles_{};
    std::vector<std::uint32_t> source_house_wall_indices_{};
    struct WirePlacement {std::size_t index;bool touching;};
    std::vector<WirePlacement> wire_placements_{};
    std::size_t wire_scanned_count_{};
    minidayz::stage1::SourceWireSlowdown wire_slowdown_{};
    std::vector<std::size_t> source_contamination_indices_{};
    std::vector<std::uint32_t> source_house_foundation_indices_{};
    std::vector<std::uint32_t> source_overlapping_wall_indices_{};
    std::vector<std::uint8_t> source_foundation_tint_{};
    bool source_player_outline_{};
    float source_roof_elapsed_{};
    float source_interior_elapsed_{};
    std::uint16_t source_roof_buildings_layer_{0xffff};
    std::uint16_t source_roof_base_layer_{0xffff};
    std::uint16_t source_roof_base_top_layer_{0xffff};
    std::uint16_t source_roof_background_layer_{0xffff};
    minidayz::terrain::VisibleSourcePlacementIndex visibility_index_{};
    std::vector<std::uint32_t> visible_world_placements_{};
    minidayz::NpcSystem npcs_{};
    minidayz::NpcSystem passage_npcs_{};
    const char* passage_cache_feedback_{};
    float passage_strike_cooldown_{};
    std::uint32_t world_seed_{};
    bool legacy_world_generation_{};
    bool legacy_split_roads_{};
    bool legacy_crash_coordinates_{};
    bool legacy_site_generation_{};
    bool legacy_start_order_{};
    bool legacy_category3_events_{};
    bool legacy_category5_events_{};
    bool legacy_category46_events_{};
    bool legacy_category7_events_{};
    bool legacy_exact_crash_selection_{};
    bool legacy_active_location_events_{};
    bool legacy_service_quotas_{};
    bool legacy_service_locations_{};
    bool source_location_creation_retry_{};
    std::size_t source_location_creation_retry_count_{};
    std::uint8_t world_level_{};
    WorldVisualSlot world_visual_slot_{WorldVisualSlot::legacy};
    minidayz::WorldTravel travel_;
    minidayz::BridgeCrossing bridge_crossing_{};
    bool travel_failed_{};
    bool continue_world_visual_state_{};
    minidayz::persistence::IdleAutosave autosave_{};
    float footstep_elapsed_{};
    bool world_ready_{};
    bool npc_ready_{};
    std::array<std::uint8_t,4096> step4b_scanned_locations_{};
    bool menu_active_{true};
    minidayz::menu::StartInputGate boot_input_gate_{};
    minidayz::menu::BootPage menu_page_{minidayz::menu::BootPage::main};
    std::size_t world_rules_selection_{};
    std::size_t map_setup_selection_{};
    minidayz::SourceMapMenuState map_menu_{};
    minidayz::SourceMapOptions active_map_options_{};
    minidayz::menu::MenuEntry menu_selection_{minidayz::menu::MenuEntry::new_game};
    minidayz::SurvivalDifficulty selected_difficulty_{minidayz::SurvivalDifficulty::regular};
    std::size_t difficulty_index_{1};
    std::size_t menu_list_index_{};
    bool unlock_weapons_page_{};
    bool menu_detail_open_{};
    std::size_t menu_detail_scroll_{};
    bool paused_{};
    bool death_saved_{};
    bool pause_save_feedback_{};
    bool pause_save_attempted_{};
    bool loading_world_{};
    bool new_game_generation_{};
    bool generation_failed_{};
    bool has_saved_game_{};
    minidayz::PlayerSystem player_;
    std::size_t selected_skin_{}; // Default original skin 679, first in generated catalog.
    minidayz::items::InventorySystem inventory_{};
    minidayz::items::EquipmentSystem equipment_{};
    minidayz::items::GroundLootSystem ground_loot_{};
#ifdef MINIDAYZ_ITEM_TEST
    minidayz::ItemTestConsole item_test_console_{};
#endif
    minidayz::items::TentStorageSystem tents_{};
    minidayz::items::StashStorageSystem stashes_{};
    minidayz::items::SourceDayNightClock day_night_{};
    minidayz::items::SourceTwilightFade twilight_fade_{};
    minidayz::items::SourceRainTimer rain_timer_{};
    minidayz::items::SourceLootTimer loot_timer_{};
    minidayz::items::ItemUseRuntime item_use_runtime_{};
    minidayz::items::MapRevealState source_map_reveal_{};
    minidayz::items::Step4bRuntimeSnapshot step4b_{};
    minidayz::items::Step4bProgressSnapshot step4b_progress_{};
    float step4b_lock_seconds_{};
    minidayz::stage1::SourceEnergyDrinkBoost source_energy_drink_{};
    minidayz::stage1::SourceAdrenaline source_adrenaline_{};
    minidayz::stage1::SourceStimulant source_stimulant_{};
    minidayz::stage1::SourceThrowable source_throwable_{};
    minidayz::items::SourcePoxCloudField source_pox_clouds_{};
    static constexpr std::size_t kSourceEffectFieldCount=4;
    std::array<minidayz::stage1::SourceFireField,kSourceEffectFieldCount>
        source_fires_{};
    std::array<minidayz::stage1::SourceFlareLight,kSourceEffectFieldCount>
        source_flares_{};
    struct SourceSmokeField { float x{},y{},seconds{}; };
    std::array<SourceSmokeField,kSourceEffectFieldCount> source_smokes_{};
    std::size_t source_fire_field_cursor_{};
    std::size_t source_smoke_cursor_{};
    struct SourceShrapnel {
        float x{},y{},vx{},vy{},life{};
        bool active{};
    };
    static constexpr std::size_t kSourceShrapnelCount=104;
    std::array<SourceShrapnel,kSourceShrapnelCount> source_shrapnel_{};
    std::size_t next_source_pellet_{};
    struct SourceC4Explosion {
        float x{},y{};
        float timer{};
        int remaining_waves{};
        bool active{};
    };
    std::array<SourceC4Explosion,4> source_c4_explosions_{};
    struct SourceC4Visuals {
        float x{},y{};
        float elapsed{};
        bool active{};
    };
    std::array<SourceC4Visuals,4> source_c4_visuals_{};
    std::size_t throw_slot_{};
    std::uint16_t throw_item_{};
    bool throw_drag_active_{};
    float throw_drag_start_x_{},throw_drag_start_y_{};
    minidayz::items::SourceSurvivalState source_survival_{};
    minidayz::items::CampfireSystem source_campfires_{};
    float source_dead_animation_elapsed_{};
    minidayz::items::SourcePerkSystem perks_{};
    minidayz::Stage2Audio stage2_audio_{};
    minidayz::PlayerRules preview_rules_{};
    bool source_temperature_initialized_{};
    float source_weather_exposure_{};
    float source_body_tick_elapsed_{};
    float source_bleeding_tick_elapsed_{};
    bool source_bleed_flash_started_{};
    minidayz::world_source::SourceBleedingDecals source_bleeding_decals_{};
    float last_source_warmth_{};
    float last_source_accessory_warmth_{};
    std::uint8_t last_source_snowborn_level_{};
    bool last_source_day_mode_{true};
    bool last_source_weather_indoors_{};
    float last_source_shelter_bonus_{};
    bool last_source_rain_coat_{};
    bool last_source_fire_warmth_{};
    std::vector<std::uint32_t> source_fire_indices_{};
    int selected_inventory_slot_{-1};
    int drag_source_slot_{-1};
    int drag_equipped_source_slot_{-1};
    int selected_equipment_slot_{-1};
    minidayz::items::EquipmentSlot active_held_slot_{
        minidayz::items::EquipmentSlot::hands};
    bool active_quick_pistol_{};
    minidayz::items::SourceReloadTimeline reload_timeline_{};
    int drag_start_x_{};
    int drag_start_y_{};
    int drag_touch_x_{};
    int drag_touch_y_{};
    bool drag_moved_{};
    int drag_target_slot_{-1};
    int drag_target_equipment_slot_{-1};
    std::size_t inventory_page_{};
    std::size_t storage_page_{};
    std::size_t crafting_page_{};
    std::size_t selected_perk_{};
    enum class CraftFeedback : std::uint8_t { none, success, missing_or_full, pending };
    CombinePopup combine_popup_{};
    CraftFeedback crafting_feedback_{CraftFeedback::none};
    float crafting_feedback_elapsed_{};
    std::size_t pending_craft_recipe_{minidayz::items::kSourceCraftRecipeCount};
    float pending_craft_seconds_{};
    bool touch_down_{};
    bool minimap_open_{};
    bool nearby_open_{};
    enum class NearbyPickupFeedback { none, no_room, mask_recharging };
    NearbyPickupFeedback nearby_pickup_feedback_{NearbyPickupFeedback::none};
    std::size_t nearby_page_{};
    bool tap_was_selected_{};
    bool crafting_open_{};
    bool storage_open_{};
    bool perks_open_{};
    bool details_open_{};
    std::size_t details_scroll_{};
};

} // namespace

namespace {
// Native startup diagnostics only; do not change original game events or saves.
void boot_checkpoint(const char* stage, bool reset) noexcept {
    (void)mkdir("sdmc:/3ds",0777);
    (void)mkdir("sdmc:/3ds/Minidayz",0777);
    if(auto* file=std::fopen("sdmc:/3ds/Minidayz/boot.log",reset?"w":"a")){
        std::fprintf(file,"%s\n",stage);
        std::fclose(file);
    }
}
void show_boot_failure(const char* stage) noexcept {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM,nullptr);
    std::printf("Mini DAYZ 3DS startup failed\n%s\nPress START to exit.\n",stage);
    while(aptMainLoop()){
        hidScanInput();
        if(hidKeysDown()&KEY_START)break;
        gspWaitForVBlank();
    }
    gfxExit();
}
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    boot_checkpoint("main entered",true);
    // The expanded 128-page cache made Engine roughly 13 KiB larger.
    // Keep the renderer and its cache metadata off the limited main stack.
    static minidayz::Engine engine;
    if (!engine.initialize()) {
        boot_checkpoint("engine initialization failed");
        show_boot_failure("Engine / RomFS / GPU initialization");
        return 1;
    }
    boot_checkpoint("engine initialized");
    {
        auto& renderer=engine.renderer();
        renderer.begin_frame();
        renderer.begin_screen(GFX_TOP);
        renderer.draw_text("MINI DAYZ - STARTING",40.0f,100.0f,0.6f);
        renderer.begin_screen(GFX_BOTTOM);
        renderer.draw_text("LOADING MENU",20.0f,100.0f,0.45f);
        renderer.end_frame();
    }

    std::unique_ptr<SavedGame> restored(new(std::nothrow) SavedGame{});
    if(!restored){
        boot_checkpoint("save buffer allocation failed");
        engine.shutdown();
        show_boot_failure("Save buffer allocation");
        return 1;
    }
    boot_checkpoint("reading save");
    auto visual_slot=WorldVisualSlot::legacy;
    const bool has_saved_game = load_saved_game(*restored,nullptr,&visual_slot);
    boot_checkpoint(has_saved_game?"save validated":"no valid save");
    std::unique_ptr<WorldPreviewScene> scene(new(std::nothrow)
        WorldPreviewScene(has_saved_game ? restored.get() : nullptr,visual_slot));
    if (!scene) {
        boot_checkpoint("scene allocation failed");
        engine.shutdown();
        show_boot_failure("Scene allocation");
        return 1;
    }
    restored.reset();
    boot_checkpoint("attaching scene");
    if (!engine.set_scene(scene.get())) {
        boot_checkpoint("scene attachment failed");
        engine.shutdown();
        show_boot_failure("Scene attachment");
        return 1;
    }
    boot_checkpoint("entering main loop");
    engine.run();
    engine.shutdown();
    return 0;
}
