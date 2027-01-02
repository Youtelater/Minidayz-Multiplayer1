#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "minidayz/generated/location_template_source.hpp"
#include "minidayz/source_unity_map_rules.hpp"
#include "minidayz/source_gate_codelock.hpp"

namespace minidayz {
namespace items { class GroundLootSystem; }

enum class WorldFeatureKind : std::uint8_t {
    Terrain, Road, Building, Bunker, Bridge, SpawnPoint, Obstacle, Water
};

struct WorldPoint {
    float x{};
    float y{};
};

struct WorldBounds {
    float width{36850.0f};
    float height{20000.0f};

    bool contains(WorldPoint point) const noexcept;
    WorldPoint clamp(WorldPoint point) const noexcept;
};

struct WorldFeature {
    WorldFeatureKind kind{WorldFeatureKind::Terrain};
    WorldPoint position{};
    std::uint64_t source_uid{};
    std::uint32_t variant{};
    std::uint16_t source_layer{};
    std::uint16_t source_object{};
    float width{};
    float height{};
    float angle{};
    std::uint32_t source_value{};
};

// Source-authored sprite state of one distinct object, addressed by its
// stable runtime identity rather than the reused Construct event UID.
// The snapshot is also used for door/tree/roof state replay after generating
// the same world seed; it deliberately contains no invented gameplay rule.
struct WorldSpriteState {
    std::uint64_t runtime_uid{};
    std::uint16_t object{};
    std::uint16_t animation{};
    std::uint32_t frame{};
    float opacity{};
    // Original House_transparenting moves individual roofs to Buildings_bg.
    // Keep this layer state in the versioned world save. 0xffff is the
    // legacy v1 snapshot sentinel: retain generated source layer.
    std::uint16_t layer{0xffff};
    // Original source variable0 for fixtures; old v1/v2 save sentinel.
    std::uint64_t source_variable_0{~std::uint64_t{0}};
    bool source_initial_loot_consumed{};
    // Pump-only fractional water, in 1/200 units; zero for every other object.
    std::uint8_t source_pump_fraction{};
};

// Exact Construct 573.SpawnAnotherObject(951,items_on_ground,0) record.
struct SourceConstructedBed {
    std::uint64_t runtime_uid{};
    float x{},y{};
    std::uint8_t material_variant{}; // bear_pi 0=Deerskin 714, 1=Bear Hide 784
    bool active{true};
};

// Exact placed flag pole 1539 record. var0 is flag hung (0/1), var4 is
// decoded dye index 0..13; object 1540 cloth is derived from this state.
struct SourceFlagPole {
    std::uint64_t runtime_uid{};
    float x{},y{};
    std::uint8_t dye{};
    bool raised{};
    bool active{true};
};

// Complete gate 1527 state record. The first six variables use the
// decoded gate layout: var0 linked solid UID, var1 lock state, var2 code,
// var3 digital, var4 window, var5 signed window side. The remaining
// decoded variables are kept in dedicated fields for journal v8.
struct SourceGate {
    std::uint64_t runtime_uid{};
    std::uint64_t linked_solid_uid{};
    std::uint64_t lock_state{};
    std::uint64_t code{};
    std::uint64_t digital{};
    std::uint64_t window{};
    std::int32_t window_side{};
    std::uint32_t guest_code{};
    std::uint64_t lockout_until{};
    std::uint64_t last_wrong{};
    std::uint64_t battery_timestamp{};
    float x{},y{};
    float opacity{1.0f};
    float battery{};
    std::uint16_t layer{};
    std::uint16_t animation{};
    std::uint32_t frame{};
    std::uint8_t wrong{};
    bool constructed{};
};

struct WorldMapMarker {
    std::uint8_t cell_x{};
    std::uint8_t cell_y{};
    std::uint16_t source_code{};
    std::uint16_t marker_type{};
};

// Decoded Spawn_drop pools from the original create_map_location secret-cache
// branches: marker type 24 branch 771312781706538 -> 348790484192299 and
// marker type 28 branch 993549307845473 -> 383604741677199. Item IDs and
// offsets are the exact source values. Offsets are relative to the
// pre-shift mapgen hotspot used by the native world. The native world now
// stores these pools for the loot layer; they are not auto-added to ground
// loot until the caller explicitly uses them.
struct SourceSecretCacheDropPool {
    std::uint16_t marker_type{};
    std::uint64_t source_action_uid{};
    std::int16_t offset_x{}, offset_y{};
    const std::uint16_t* items{};
    std::size_t item_count{};
    bool choose_one{};
};
inline constexpr std::uint16_t kSourceSecretCachePoolA[] = {
    25, 3, 1, 256, 254, 20, 24, 202, 13, 14, 17,
    25, 3, 1, 256, 254, 20, 24, 202, 13, 14, 17,
    303, 352, 260, 402, 154, 155, 156, 157, 34, 261, 164,
    52, 42, 38, 38, 37, 364, 306, 167, 138, 195, 231
};
inline constexpr std::uint16_t kSourceSecretCachePoolB[] = {
    18, 250, 257, 300, 301, 354, 356, 357, 402, 151, 152, 153,
    155, 156, 157, 161, 12, 13, 14, 15, 16, 17, 450, 400, 401,
    451, 360, 304, 264, 21, 165, 166, 58, 169, 170, 69, 138,
    195, 231
};
inline constexpr std::uint16_t kSourceSecretCachePoolC[] = {
    1, 2, 3, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 18, 20, 30, 30, 32, 31, 33
};
inline constexpr std::uint16_t kSourceSecretCachePoolItem20[] = {20};
inline constexpr std::uint16_t kSourceSecretCachePoolItem39[] = {39};
inline constexpr std::uint16_t kSourceSecretCachePoolItem24[] = {24};
inline constexpr std::uint16_t kSourceSecretCachePoolItem22[] = {22};
inline constexpr SourceSecretCacheDropPool kSourceSecretCacheDropPools[] = {
    {24, 225506639841437ULL, 683, 523, kSourceSecretCachePoolA, 44, true},
    {24, 136266909489473ULL, 657, 612, kSourceSecretCachePoolA, 44, true},
    {24, 672679642905230ULL, 533, 676, kSourceSecretCachePoolA, 44, true},
    {24, 200822176505037ULL, 627, 441, kSourceSecretCachePoolB, 39, true},
    {24, 791979968184069ULL, 481, 368, kSourceSecretCachePoolB, 39, true},
    {24, 387497679074922ULL, 326, 579, kSourceSecretCachePoolB, 39, true},
    {24, 911536437694695ULL, 469, 503, kSourceSecretCachePoolC, 20, true},
    {24, 263146132602180ULL, 533, 512, kSourceSecretCachePoolC, 20, true},
    {28, 777279323635218ULL, 385, 471, kSourceSecretCachePoolItem20, 1, false},
    {28, 734870290148168ULL, 415, 487, kSourceSecretCachePoolItem39, 1, false},
    {28, 272258800028439ULL, 381, 511, kSourceSecretCachePoolItem24, 1, false},
    {28, 748281873513561ULL, 387, 535, kSourceSecretCachePoolItem22, 1, false},
};
inline constexpr std::size_t kSourceSecretCacheDropPoolCount =
    sizeof(kSourceSecretCacheDropPools) / sizeof(kSourceSecretCacheDropPools[0]);
// Sparse original Tilemap230 SetTile result for one Mapgen514 location.
struct WorldScatterTile { std::uint16_t local_index{}, original_frame{}; };
struct WorldScatterPatch {
    std::size_t marker_index{};
    std::vector<WorldScatterTile> tiles{};
    std::int16_t offset_x{-500},offset_y{-500};
};
// Independently authored Tilemap230 for bridge/tutorial/menu events.
// Raw source frame descriptors retain the original flip bits and RLE cells.
struct WorldSpecialTerrain {
    float x{},y{},width{},height{};
    std::uint16_t columns{},rows{},layer{};
    std::uint64_t source_action_uid{};
    std::vector<std::uint32_t> cells{};
    std::uint32_t writes{};
    bool empty() const noexcept {return cells.empty();}
};
struct WorldGroundPatch {
    std::size_t marker_index{};
    std::uint16_t source_object{};
    std::int16_t offset_x{-500},offset_y{-500};
    std::array<std::int16_t,17*17> cells{};
};

struct WorldPlacement {
    std::uint16_t layer{};
    std::uint16_t object{};
    std::uint64_t source_uid{};
    float x{}, y{}, z{}, width{}, height{}, angle{}, opacity{}, scale_x{}, origin_x{}, origin_y{};
    std::uint8_t image_point{};
    // Original Construct Set animation frame actions on created world sprites.
    std::uint32_t source_frame{};
    // Dynamic animation/frame selected by the original Construct events.
    // Separate from object identity: different instances may have different
    // door, foliage or damage states without changing the original atlas.
    std::uint16_t source_animation{};
    // Original LOOT_respawn instance variable 0, when a source event
    // actually creates and configures a category marker.
    std::uint16_t source_loot_category{};
    std::uint64_t runtime_uid{};
    // Original source world events link trees to obst_base (345) and
    // automatic doors (349) to their Solid companion (348). This runtime link is rebuilt
    // deterministically during world generation, not guessed by distance.
    std::uint64_t linked_runtime_uid{};
    // One-based, deterministic index within this world generation.
    // Fast lookup for local interactions; runtime_uid is the globally
    // distinguished original/static or generated world object identity.
    std::uint64_t instance_id{};
    // Exact root Construct SpawnAnotherObject parent, distinct from
    // linked_runtime_uid: a door's latter points to companion Solid 348,
    // while its authored parent is exterior roof 321/322/323/324/333.
    // Retain both relationships without clobbering source tree hitboxes.
    std::uint64_t parent_runtime_uid{};
    // Original nested house children (especially door 349 var1) retain
    // the source foundation UID even when SpawnAnotherObject used roof
    // 1049 as their immediate parent. Distinct from linked Solid 348.
    std::uint64_t house_base_runtime_uid{};
    // The original house companion SetInstanceVariable(88) uses slots
    // 0 and 1 for wall solidity settings, selected parent UIDs and
    // original object-218 loot marker categories. Preserve exact
    // source data without inferring extra items, sounds or loot tables.
    std::uint64_t source_variable_0{};
    std::uint64_t source_variable_1{};
    // Source Trigger_spawn was called immediately after setting this marker.
    bool source_initial_loot_trigger{};
    bool source_constructed_bed{};
    bool source_constructed_flag_pole{};
    bool source_constructed_gate{};
    // Decoded gate variables 6..11 and lockout attempt state.
    std::uint64_t source_gate_guest_code{};
    std::uint64_t source_gate_lockout_until{};
    std::uint64_t source_gate_last_wrong{};
    std::uint64_t source_gate_battery_timestamp{};
    float source_gate_battery{};
    std::uint8_t source_gate_wrong{};
    // Sprite785 var2 identifies the second-half bunker. Marker index is
    // native provenance, one-based; it is not a Construct instance variable.
    std::uint64_t source_variable_2{};
    std::size_t source_map_marker_index{};
    // One-based owner of an element created by create_map_location;
    // zero means persistent/authored or otherwise not a streamed element.
    std::size_t source_reload_marker{};
    // Root house creation also sets wall var3 and foundation var5.
    // Flag pole object 1539 var4 stores decoded dye index 0..13.
    std::uint64_t source_variable_3{}, source_variable_4{}, source_variable_5{};
    bool source_secret_house_drop{};
    // Original Array525 element var3==0 berry/pump recreation guards.
    bool source_reload_randomize{};
    // Tombstone of an original normal-mode Trigger_spawn marker.
    bool source_initial_loot_consumed{};
    // Pump-only fractional water, in 1/200 units; zero for every other object.
    std::uint8_t source_pump_fraction{};
    // Transient equivalent of Destroy(tree) and Destroy(linked solid)
    // during original create_map_element overlap rejection.
    bool source_overlap_rejected{};
    // Native timer for the original Sprite796 Fade behavior; not a source variable.
    float source_bunker_fade_elapsed{};
    float source_bunker_fade_initial_opacity{1.0f};
};

// The source game uses a zero-based 2D Array for POI placement. Out-of-range
// reads return zero, matching the Construct Array behavior used by the map events.
class WorldGrid {
public:
    bool resize(std::uint8_t width, std::uint8_t height);
    void clear() noexcept;
    std::uint16_t at(int x, int y) const noexcept;
    bool set(int x, int y, std::uint16_t value) noexcept;
    bool has_empty_3x3(int x, int y) const noexcept;
    std::uint8_t width() const noexcept { return width_; }
    std::uint8_t height() const noexcept { return height_; }

private:
    std::uint8_t width_{};
    std::uint8_t height_{};
    std::vector<std::uint16_t> cells_{};
};

struct WorldGenerationProfile {
    std::uint8_t map_size_x{16};
    std::uint8_t map_size_y{16}; // active source loop range
    std::uint8_t grid_height{16}; // allocated Array height
    std::uint8_t second_half_start_y{};
    // Unity 3.0.2 map setup values (event 3859276903081638).
    std::int32_t map_kx{1};
    std::int32_t map_dx{};
    std::int32_t map_dy{};
    std::int32_t map_left_end{15};
    std::int32_t map_right_start{17};
    std::int32_t map_rows{16};
    bool isle_split{};
    bool map_three{};
    // Quotas can exceed 255 after the source map_kx multiplier.
    std::uint16_t villages{};
    std::uint16_t militaries{};
    std::uint16_t cities{};
    std::uint16_t hospitals{};
    std::uint16_t firestations{};
    std::uint16_t chaoshi{};
    std::uint16_t gas_stations{};
    std::uint16_t lite_shop{};
    std::uint16_t roadside_cafes{};
    std::uint16_t second_half_villages{};
    std::uint16_t second_half_militaries{};
    std::uint16_t second_half_cities{};
    std::uint16_t second_half_hospitals{};
    std::uint16_t second_half_firestations{};
    std::uint16_t second_half_chaoshi{};
};

// exact_service_quotas selects the root campaign's service counters; false retains v33-and-earlier world identity.
// map_rules supplies Unity 3.0.2 map scaling; null uses the classic 16x16 defaults.
bool source_world_profile(std::uint8_t level, WorldGenerationProfile& profile,
                          bool exact_service_quotas = false,
                          const SourceUnityMapRules* map_rules = nullptr) noexcept;

// Source-backed dispatch descriptors extracted from the original generate_location function.
inline constexpr std::size_t source_location_template_count() noexcept {
    return stage1::kLocationTemplateSourceCount;
}
inline const stage1::LocationTemplateSource* source_location_template(std::size_t index) noexcept {
    return index < stage1::kLocationTemplateSourceCount ? &stage1::kLocationTemplateSource[index] : nullptr;
}
inline const stage1::LocationTemplateSource* find_source_location_template(std::uint16_t tile_code) noexcept {
    for (const auto& entry : stage1::kLocationTemplateSource) {
        for (std::uint8_t i = 0; i < entry.tile_code_count; ++i)
            if (entry.tile_codes[i] == tile_code) return &entry;
    }
    return nullptr;
}

class WorldSystem {
public:
    static constexpr float kSourceMapWidth = 36850.0f;
    static constexpr float kSourceMapHeight = 20000.0f;
    // Largest Unity Map Array: 64 columns x 98 rows (map_big=2 split).
    static constexpr std::size_t kMaxSourceMapMarkers = 64u * 98u;

    bool initialize(std::uint32_t seed, WorldBounds bounds = {}) noexcept;
    bool generate_from_source(std::uint32_t seed, std::string_view layout_name = "Map",
                              std::uint8_t level = 0, std::uint8_t perk_dao = 0);
    bool begin_source_generation(std::uint32_t seed, std::string_view layout_name = "Map",
                                 std::uint8_t level = 0, std::uint8_t perk_dao = 0,
                                 bool legacy_world_generation = false,
                                 bool legacy_split_roads = false,
                                 bool legacy_crash_coordinates = false,
                                 bool legacy_site_generation = false,
                                 bool source_start_events = false,
                                 bool source_category3_events = false,
                                 bool source_category5_events = false,
                                 bool source_category46_events = false,
                                 bool source_category7_events = false,
                                 bool source_exact_crash_selection = false,
                                 bool source_active_location_events = false,
                                 bool source_exact_service_quotas = false,
                                 bool group_service_locations = false);
    bool advance_source_generation();
    std::uint8_t generation_phase() const noexcept { return generation_phase_; }
    bool generation_complete() const noexcept { return generation_phase_ == 6; }
    // Unity 3.0.2 map setup inputs for the next generation. The default is
    // the original 16x16 campaign map. 32x32/64x64 and the baked static
    // chernarus64 map are generated by WorldSystem.
    void set_source_map_options(const SourceMapOptions& options) noexcept {
        source_map_options_ = options;
    }
    const SourceMapOptions& source_map_options() const noexcept {
        return source_map_options_;
    }
    // Static chernarus64 keeps only active-location placements resident.
    bool source_static_map_locations_lazy() const noexcept {
        return source_static_lazy_;
    }
    const SourceUnityMapRules& source_map_rules() const noexcept {
        return source_map_rules_;
    }
    bool generate_procedural_grid(std::uint8_t level, std::uint32_t seed);
    bool build_map_markers(std::uint8_t level, std::uint32_t seed);
    std::size_t expand_map_element(std::uint8_t var1, std::uint8_t var2,
                                   std::uint8_t var6, WorldPoint position, double var3 = 0.0);
    bool load_source_layout(std::string_view layout_name);
    bool load_source_bunker_spawns(bool map_fs = false);
    bool load_source_bridge_elements();
    // Source Doors_auto creates/destroys companion Sprite 348 for each
    // door 349. Reserve stable source-compatible linked placements when
    // world generation completes, before snapshot/save indices are fixed.
    bool create_source_door_companions(std::size_t first_index = 0);
    void reset() noexcept;

    bool add_feature(const WorldFeature& feature);
    const WorldFeature* feature(std::size_t index) const noexcept;
    std::size_t feature_count() const noexcept { return features_.size(); }
    std::size_t feature_count(WorldFeatureKind kind) const noexcept;

    const WorldPlacement* placement(std::size_t index) const noexcept;
    const WorldPlacement* placement_by_instance_id(std::uint64_t id) const noexcept;
    const WorldPlacement* placement_by_id(std::uint32_t id) const noexcept;
    // Original object 216 zed_resp markers are consumed once by Spawn_NPC.
    // source_variable_0 stores the original consumed state (0 -> 1) and is
    // persisted by the existing WorldSpriteState.source_variable_0 field.
    // source_frame remains the original marker frame/spawn type.
    bool consume_source_npc_marker(std::uint64_t runtime_uid) noexcept;
    // Apply an event-resolved original sprite frame to ONE existing instance.
    // Reject nonexistent atlas frames rather than drawing a guessed image.
    // Does not itself infer the triggering event, audio, collision or drops.
    bool set_placement_sprite_state(std::size_t index,
                                    std::uint16_t animation,
                                    std::uint32_t frame,
                                    float opacity) noexcept;
    // Original door-open sequence destroys object 348 BEFORE Wait(0.01)
    // and door frame changes. Close creates its 348 AFTER the wait.
    // Keep the stable native companion ID while changing effective
    // source object presence, collision and rendering immediately.
    bool set_linked_door_solid_present(std::size_t door_index,
                                       bool present) noexcept;
    // Original House_transparenting event 9848716569903957 moves the
    // specific roof sprite to Buildings_bg on leaving its overlap area.
    // Sprite state and source UID remain unchanged.
    bool set_placement_layer(std::size_t index,
                             std::uint16_t layer) noexcept;
    // Original terminal 1113 shifts 610 px on each map_fs transition.
    // Position is not part of WorldSpriteState; the terminal save section
    // owns this value and re-applies it after generation.
    bool set_placement_x(std::size_t index,float x) noexcept;
    bool set_source_pump_water(std::size_t index,std::uint64_t water) noexcept;
    bool set_source_pump_water_scaled(std::size_t index,unsigned water) noexcept;
    // Original tree var0: independent HP stored in existing world sprite state.
    bool set_source_tree_health(std::size_t index,std::uint64_t health) noexcept;
    // Original collision-on-796 transition: frame1 and instance bool1
    // must change together, exactly once per source box instance.
    bool mark_passage_cache_claimed(std::uint64_t entrance_uid, std::uint8_t cache_bit=1) noexcept;
    bool open_source_bunker_lootbox(std::size_t index) noexcept;
    bool advance_source_bunker_lootbox_fade(std::size_t index,float dt) noexcept;
    // Original car trunk Sprite241 is destroyed on first search even if
    // its 50% loot roll fails; keep a stable save-state identity.
    bool mark_source_car_trunk_searched(std::size_t index) noexcept;
    bool add_source_deployed_wire(float x,float y,bool vertical) noexcept;
    bool add_source_build_placement(float x,float y,std::uint8_t variant) noexcept;
    bool add_source_flag_pole(float x,float y) noexcept;
    // Original flag_hang/flag_dye/flag_take/flag_dismantle actions on 1539.
    bool set_source_flag_pole_raised(std::size_t index,bool raised) noexcept;
    bool cycle_source_flag_pole_dye(std::size_t index) noexcept;
    bool dismantle_source_flag_pole(std::size_t index) noexcept;
    // Unity 3.0.2 gate 1527 and codelocks 84/150.
    bool add_source_gate(float x,float y,std::uint8_t animation=0,
        bool window=false,std::int8_t window_side=0) noexcept;
    bool open_source_gate(std::size_t index) noexcept;
    bool close_source_gate(std::size_t index) noexcept;
    bool set_source_gate_lock(std::size_t index,std::uint32_t code,
        bool digital,std::uint64_t now_minutes=0) noexcept;
    bool remove_source_gate_lock(std::size_t index) noexcept;
    bool set_source_gate_guest(std::size_t index,
        std::uint32_t guest_code) noexcept;
    world_source::SourceGateDigitalTry source_gate_try_code(
        std::size_t index,std::uint32_t entry,
        std::uint64_t now_seconds) noexcept;
    bool tick_source_gate_battery(std::size_t index,
        std::uint64_t now_minutes,
        std::uint32_t battery_days=world_source::kSourceGateBatteryDays) noexcept;
    bool open_source_picked_gate(std::size_t index,std::uint64_t uid) noexcept;
    bool add_source_constructed_bed(float x,float y,std::uint8_t bear_pi) noexcept;
    bool dismantle_source_bed(std::size_t index) noexcept;
    std::vector<SourceConstructedBed> capture_source_constructed_beds() const;
    bool restore_source_constructed_beds(
        const std::vector<SourceConstructedBed>& beds) noexcept;
    std::vector<SourceFlagPole> capture_source_flag_poles() const;
    bool restore_source_flag_poles(
        const std::vector<SourceFlagPole>& poles) noexcept;
    std::vector<SourceGate> capture_source_gates() const;
    bool restore_source_gates(const std::vector<SourceGate>& gates) noexcept;
    // Journal v7/v8 restores beds, flag poles and gates in shared UID order.
    bool restore_source_constructed_state(
        const std::vector<SourceConstructedBed>& beds,
        const std::vector<SourceFlagPole>& poles,
        const std::vector<SourceGate>& gates={}) noexcept;
    // Capture only sprite states different from the generated original.
    // No 3DS rendering resources are needed; replay validates every frame.
    std::vector<WorldSpriteState> capture_sprite_states() const;
    bool restore_sprite_states(const std::vector<WorldSpriteState>& states) noexcept;
    bool set_sprite_state_by_runtime_uid(std::uint64_t uid,
                                         std::uint16_t animation,
                                         std::uint32_t frame,
                                         float opacity) noexcept;
    std::size_t placement_count() const noexcept { return placements_.size(); }

    std::size_t source_location_spawn_count() const noexcept { return source_location_spawn_count_; }
    const WorldGrid& grid() const noexcept { return grid_; }
    const WorldMapMarker* map_marker(std::size_t index) const noexcept;
    std::size_t map_marker_count() const noexcept { return map_markers_.size(); }
    // The world generator, never camera visibility, determines source tiles.
    const std::vector<WorldScatterPatch>& source_scatter_patches() const noexcept {
        return source_scatter_patches_;
    }
    const std::vector<WorldGroundPatch>& source_ground_patches() const noexcept {
        return source_ground_patches_;
    }
    int source_ground_frame_at(float x,float y) const noexcept;
    const WorldSpecialTerrain& source_special_terrain() const noexcept {
        return source_special_terrain_;
    }
    // Only the source onBridge state may execute bridge-specific writes.
    // Reload_locations_aftersave has its own original tilemap origin.
    bool run_source_bridge_terrain(bool on_bridge,bool after_save);
    // Active bridge Solid348 geometry is separate from ordinary Map art.
    const std::vector<WorldPlacement>& source_bridge_solids() const noexcept {
        return source_bridge_solids_;
    }
    bool source_bridge_active() const noexcept {
        return !source_bridge_solids_.empty();
    }
    const std::vector<WorldScatterPatch>& source_pond_patches() const noexcept {
        return source_pond_patches_;
    }
    bool source_pond_contains(float x,float y,bool solid_only) const noexcept;
    bool source_pond_overlaps(float x,float y,float half_extent) const noexcept;
    bool start_source_location_reload(WorldPoint player) noexcept;
    bool update_source_location_reload(WorldPoint actor,float seconds) noexcept;
    bool execute_source_location_creation(items::GroundLootSystem& ground,
        std::uint8_t farmer_level=0) noexcept;
    bool source_active_location_events() const noexcept {return source_active_location_events_;}
    bool source_location_active(std::size_t marker_index) const noexcept {
        return !source_reload_started_ || (marker_index<map_markers_.size() &&
            marker_index<source_active_locations_.size() && source_active_locations_[marker_index]!=0);
    }
    bool source_placement_active(const WorldPlacement& placement) const noexcept {
        return !placement.source_overlap_rejected &&
            (!placement.source_reload_marker || source_location_active(placement.source_reload_marker-1));
    }
    std::uint8_t generation_level() const noexcept { return generation_level_; }
    std::uint8_t generation_perk_dao() const noexcept { return generation_perk_dao_; }
    // Final POI quota counters after the root level-4/5 bonus draws
    // (475915567392596). Valid after generate_procedural_grid succeeds.
    const WorldGenerationProfile& generation_poi_profile() const noexcept {
        return generation_poi_profile_;
    }
    bool source_start_position(WorldPoint& point) const noexcept {
        if (!source_start_ready_) return false;
        point=source_start_position_;
        return true;
    }

    const WorldBounds& bounds() const noexcept { return bounds_; }
    std::uint32_t seed() const noexcept { return seed_; }
    // Original location-generation RNG stream continues into the
    // initial Trigger_spawn event family; never seed a guessed second stream.
    std::mt19937& source_random() noexcept { return rng_; }
    bool initialized() const noexcept { return initialized_; }

private:
    WorldBounds bounds_{};
    std::uint32_t seed_{};
    // One continuous random stream for the original generation pipeline:
    // POI placement consumes it before map-marker selection.
    std::mt19937 rng_{};
    WorldGrid grid_{};
    std::vector<WorldMapMarker> map_markers_{};
    std::vector<WorldScatterPatch> source_scatter_patches_{};
    std::vector<WorldGroundPatch> source_ground_patches_{};
    WorldSpecialTerrain source_special_terrain_{};
    std::vector<WorldPlacement> source_bridge_solids_{};
    bool source_layout_is_map_{};
    std::vector<WorldScatterPatch> source_pond_patches_{};
    std::vector<WorldFeature> features_{};
    std::vector<WorldPlacement> placements_{};
    std::vector<WorldSpriteState> original_sprite_states_{};
    std::size_t authored_placement_count_{};

    std::size_t source_location_spawn_count_{};
    std::uint8_t generation_phase_{};
    bool legacy_world_generation_{};
    bool legacy_split_roads_{};
    bool legacy_crash_coordinates_{};
    bool legacy_site_generation_{};
    bool source_start_events_{};
    bool source_category3_events_{};
    bool source_category5_events_{};
    bool source_category46_events_{};
    bool source_category7_events_{};
    bool source_exact_crash_selection_{};
    bool source_active_location_events_{};
    bool source_exact_service_quotas_{};
    bool group_service_locations_{};
    bool source_start_ready_{};
    WorldPoint source_start_position_{};
    // Root Array518 grows to 64x98 on Unity 3.0.2 split maps; retain dormant
    // native geometry and stable save IDs while applying the active set.
    std::array<std::uint8_t,kMaxSourceMapMarkers> source_active_locations_{};
    std::array<std::uint8_t,kMaxSourceMapMarkers> source_previously_loaded_locations_{};
    std::array<std::uint8_t,kMaxSourceMapMarkers> source_pending_location_creation_{};
    WorldPoint source_reload_anchor_{};
    float source_reload_elapsed_{};
    bool source_reload_started_{};
    void clear_source_location_reload() noexcept;
    void select_source_active_locations(WorldPoint actor,float radius) noexcept;
    void replay_source_location_transitions(
        const std::array<std::uint8_t,kMaxSourceMapMarkers>& previous) noexcept;
    std::uint8_t generation_level_{};
    std::uint8_t generation_perk_dao_{};
    WorldGenerationProfile generation_poi_profile_{};
    SourceMapOptions source_map_options_{};
    SourceUnityMapRules source_map_rules_{};
    bool generation_is_map_{};
    bool source_static_lazy_{};
    // Changed visual states of unloaded static-map locations. Reloading the
    // marker restores them; saves include them with active changes.
    std::unordered_map<std::uint64_t, WorldSpriteState> source_static_pending_states_{};
    std::uint64_t source_static_next_dynamic_uid_{1};
    // Parallel to features_: 0 for persistent features, otherwise marker+1.
    std::vector<std::uint16_t> feature_reload_markers_{};
    // Source generate_mapgen_toelements stores proposals before crash,
    // bunker, radiation and road-vehicle functions consume randomness.
    // Reload_locations_start creates the actual location elements later.
    struct SourceLocationProposal {
        std::size_t marker_index{};
        std::uint8_t type{},variant{},extra{};
        WorldPoint position{};
        double state{};
    };
    std::vector<SourceLocationProposal> source_location_proposals_{};
    bool generate_source_location_proposals(std::uint8_t level);
    bool generate_static_map_proposals(std::uint8_t level);
    bool materialize_source_locations();
    bool initialize_static_map_locations();
    bool load_static_map_marker(std::size_t marker_index, bool record_baseline);
    bool refresh_static_map_locations();
    void rebuild_static_ground_patches();
    std::size_t placement_index_by_runtime_uid(std::uint64_t uid) const noexcept;
    std::size_t append_source_build_placement(
        float x, float y, std::uint8_t bear_pi, std::uint64_t uid);
    std::size_t append_source_flag_pole(
        float x, float y, std::uint64_t uid);
    std::size_t append_source_gate(
        float x, float y, std::uint64_t uid, std::uint8_t animation,
        bool window, std::int8_t window_side);
    void apply_sprite_state(
        WorldPlacement& placement, const WorldSpriteState& state) noexcept;
    bool add_source_secret_cache_placements(std::size_t marker_index);
    bool build_source_location_terrain(std::size_t marker_index);
    bool generate_source_crash_sites();
    bool generate_source_bunker_entrances();
    bool generate_source_road_vehicles();
    bool generate_source_radiation_sites();
    bool initialized_{};
};

// Hold the destination until all generation phases succeed. The caller can
// discard or retry a failed load while continuing to use its active map.
class WorldTravel {
public:
    bool begin(std::uint32_t seed, std::uint8_t level,
               std::uint8_t perk_dao = 0, bool source_start_events = false,
               bool source_category3_events = false,
               bool source_category5_events = false,
               bool source_category46_events = false,
               bool source_category7_events = false,
               bool source_exact_crash_selection = false,
               bool source_active_location_events = false,
               bool source_exact_service_quotas = false,
               bool group_service_locations = false,
               const SourceMapOptions& map_options = {}) noexcept;
    bool advance() noexcept;
    WorldSystem* destination() const noexcept { return destination_.get(); }
    void cancel() noexcept { destination_.reset(); }

private:
    std::unique_ptr<WorldSystem> destination_;
};

} // namespace minidayz
