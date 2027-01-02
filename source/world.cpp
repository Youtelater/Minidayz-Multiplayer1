#include "minidayz/world.hpp"
#include "minidayz/source_mapgen_geometry.hpp"
#include "minidayz/source_unity_map_data.hpp"
#include "minidayz/source_location_terrain.hpp"
#include "minidayz/source_roof_interaction.hpp"
#include "minidayz/source_special_terrain.hpp"
#include "minidayz/source_pond_paint.hpp"
#include "minidayz/source_tilemap_solid_collision.hpp"
#include "minidayz/original_initial_building_loot.hpp"
#include "minidayz/stage1_data_access.hpp"
#include "minidayz/generated/world_source_data.hpp"
#include "minidayz/generated/terrain_scatter_source.hpp"
#include "minidayz/location_event_runtime.hpp"
#include "minidayz/generated/source_tree_impact_points.hpp"
#include "minidayz/generated/source_door_points.hpp"
#include "minidayz/generated/source_house_companions.hpp"
#include "minidayz/generated/source_car_wreck_trunks.hpp"
#include "minidayz/generated/category46_source.hpp"
#include "minidayz/generated/source_family_members.hpp"
#include "minidayz/generated/source_building_frame_geometry.hpp"
#include "minidayz/source_furniture_interaction.hpp"
#include "minidayz/source_flag_pole.hpp"
#include "minidayz/source_lockpick.hpp"
#include "minidayz/source_interior_container.hpp"
#include "minidayz/source_crash_site_geometry.hpp"
#include "minidayz/source_road_vehicle_geometry.hpp"
#include "minidayz/source_radiation_zone.hpp"
#include "minidayz/source_day_night.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <random>
#include <initializer_list>

namespace minidayz {
namespace {

constexpr std::uint64_t kRuntimeUidGenerated = std::uint64_t{1} << 63;
constexpr std::uint64_t kRuntimeUidStaticMap = std::uint64_t{1} << 62;
constexpr std::uint64_t kRuntimeUidDynamic = std::uint64_t{1} << 61;
constexpr unsigned kStaticLocationUidLocalBits = 20;
constexpr std::uint64_t kStaticLocationUidLocalMask =
    (std::uint64_t{1} << kStaticLocationUidLocalBits) - 1u;

bool equals(const char* value, const char* expected) noexcept {
    return value && std::strcmp(value, expected) == 0;
}

bool contains(const char* value, const char* fragment) noexcept {
    if (!value || !fragment) return false;
    const std::string_view text(value);
    return text.find(fragment) != std::string_view::npos;
}

bool classify_source_layer(const char* name, WorldFeatureKind& kind) noexcept {
    if (equals(name, "asphalt")) {
        kind = WorldFeatureKind::Road;
        return true;
    }
    if (equals(name, "Buildings") || equals(name, "Buildings_bg") ||
        equals(name, "Buildings_base") || equals(name, "Buildings_base_top") ||
        equals(name, "Buildings_shadows")) {
        kind = WorldFeatureKind::Building;
        return true;
    }
    if (equals(name, "zed_resp") || equals(name, "Zed_resp") ||
        equals(name, "LOOT_respawn") || equals(name, "Bot_respawn") ||
        equals(name, "Tourist_points")) {
        kind = WorldFeatureKind::SpawnPoint;
        return true;
    }
    if (contains(name, "Bunker")) {
        kind = WorldFeatureKind::Bunker;
        return true;
    }
    if (contains(name, "Bridge")) {
        kind = WorldFeatureKind::Bridge;
        return true;
    }
    if (equals(name, "Water")) {
        kind = WorldFeatureKind::Water;
        return true;
    }
    if (equals(name, "Obstacle_enviroment") || equals(name, "Forests") ||
        equals(name, "Trees")) {
        kind = WorldFeatureKind::Obstacle;
        return true;
    }
    if (equals(name, "bg") || equals(name, "snow") || equals(name, "sand") ||
        equals(name, "swamp") || equals(name, "ground_enviroment")) {
        kind = WorldFeatureKind::Terrain;
        return true;
    }
    return false;
}


bool compare_source_value(std::uint8_t op, double actual,
                          std::uint8_t expected) noexcept {
    switch (op) {
    case 0: return actual == expected;
    case 1: return actual != expected;
    case 2: return actual < expected;
    case 3: return actual <= expected;
    case 4: return actual > expected;
    case 5: return actual >= expected;
    case 255: return true; // Explicit unguarded source-table field.
    default: return false; // Unknown Construct opcode: fail CLOSED.

    }
}

// Source close event 243854400993751 creates object 348 from Door's
// frame-0 Imagepoint 1, assigns animation 0/frame 15 and Door.Angle+6.
// Keep the exact original companion transform when the door opens/closes.
// Root c2runtime.js Sprite frame-change handler r.Zi:
// width *= new.width/old.width; height *= new.height/old.height;
// update hotspot and collision data. Preserve authored SetSize scaling
// instead of stretching the opened door into its closed frame dimensions.
WorldSpriteState sprite_state_from_placement(const WorldPlacement& p) noexcept {
    return {p.runtime_uid,p.object,p.source_animation,p.source_frame,p.opacity,
            p.layer,p.source_variable_0,p.source_initial_loot_consumed,
            p.source_pump_fraction};
}

bool sprite_state_matches_baseline(const WorldPlacement& p,
                                   const WorldSpriteState& base) noexcept {
    return p.source_animation==base.animation &&
        p.source_frame==base.frame && p.opacity==base.opacity &&
        p.layer==base.layer &&
        p.source_variable_0==base.source_variable_0 &&
        p.source_initial_loot_consumed==base.source_initial_loot_consumed &&
        p.source_pump_fraction==base.source_pump_fraction;
}

bool source_animation_frame_valid(std::uint16_t object,
    std::uint16_t animation,std::uint32_t frame) noexcept {
    // Unity 3.0.2 object 1539 pole: animation 0 "pole", animation 1 "flag",
    // each one frame in the decoded sprite override catalog.
    if(object==world_source::kSourceFlagPoleObject)
        return animation<=world_source::kSourceFlagRaisedAnimationIndex && frame==0u;
    // Unity 3.0.2 object 1527 gate: 22 decoded animations, 2 frames each.
    if(object==world_source::kSourceGateObject)
        return world_source::source_gate_animation_frame_valid(animation,frame);
    if(object==world_source::kSourceFlagClothObject)
        return animation==0u && frame<world_source::kSourceFlagClothFrames;
    const auto frames=stage1::animations_for_object(object);
    return frames.data && animation<frames.size &&
           frame<frames.data[animation].frames;
}

void apply_source_building_frame_geometry(WorldPlacement& p,
    std::uint16_t animation,std::uint32_t frame) noexcept {
    if(p.source_animation==animation && p.source_frame==frame)return;
    if(p.object==world_source::kSourceGateObject){
        const auto old_gate=world_source::source_gate_frame_geometry(
            p.source_animation,p.source_frame);
        const auto new_gate=world_source::source_gate_frame_geometry(
            animation,frame);
        if(old_gate.width<=0.0f || old_gate.height<=0.0f ||
           new_gate.width<=0.0f || new_gate.height<=0.0f)return;
        if(p.width>0.0f)p.width*=new_gate.width/old_gate.width;
        if(p.height>0.0f)p.height*=new_gate.height/old_gate.height;
        p.origin_x=new_gate.origin_x;
        p.origin_y=new_gate.origin_y;
        return;
    }
    const auto* old_frame=stage1::source_building_frame_geometry(
        p.object,p.source_animation,p.source_frame);
    const auto* new_frame=stage1::source_building_frame_geometry(
        p.object,animation,frame);
    if(!old_frame || !new_frame || old_frame->width<=0 || old_frame->height<=0)return;
    if(p.width>0.0f)p.width*=new_frame->width/old_frame->width;
    if(p.height>0.0f)p.height*=new_frame->height/old_frame->height;
    p.origin_x=new_frame->origin_x;
    p.origin_y=new_frame->origin_y;
}

bool sync_source_door_solid_placement(
    const WorldPlacement& door,WorldPlacement& solid) noexcept {
    if(door.object!=349 ||
       solid.object!=world_source::door_solid348::kObject)return false;
    const auto* point=world_source::source_door_point(
        door.source_animation,0);
    if(!point || !(door.width>0.0f) || !(door.height>0.0f))
        return false;
    constexpr float radians=0.01745329251994329577f;
    const float angle=door.angle*radians;
    // Initial/reloaded doors may be open. The parked companion still
    // belongs to the CLOSED frame's size, not the taller open artwork.
    const auto* active=world_source::source_door_point(
        door.source_animation,door.source_frame);
    const float closed_width=active&&active->width>0.0f?
        door.width*point->width/active->width:door.width;
    const float closed_height=active&&active->height>0.0f?
        door.height*point->height/active->height:door.height;
    const float dx=closed_width*
        (point->solid_anchor_x-point->origin_x)*
        (door.scale_x<0.0f?-1.0f:1.0f);
    const float dy=closed_height*
        (point->solid_anchor_y-point->origin_y);
    const float x=door.x+dx*std::cos(angle)-dy*std::sin(angle);
    const float y=door.y+dx*std::sin(angle)+dy*std::cos(angle);
    if(!std::isfinite(x)||!std::isfinite(y))return false;
    solid.x=x;
    solid.y=y;
    solid.width=world_source::door_solid348::kWidth;
    solid.height=world_source::door_solid348::kHeight;
    solid.origin_x=world_source::door_solid348::kOriginX;
    solid.origin_y=world_source::door_solid348::kOriginY;
    solid.angle=door.angle+
        world_source::door_solid348::kDoorAngleOffsetDegrees;
    solid.source_animation=0;
    solid.source_frame=world_source::door_solid348::kClosedFrame;
    solid.opacity=door.source_frame==0?1.0f:0.0f;
    return true;
}

std::uint16_t find_layer_index_by_name(std::uint16_t layout,
                                       const char* name) noexcept {
    if (!name) return 0xffff;
    for (const auto& layer : stage1::kLayerTable) {
        if (layer.layout == layout && std::strcmp(layer.name, name) == 0)
            return layer.index;
    }
    return 0xffff;
}

// Secret-location cache branches use source random(-500,500) for the five
// crows. Native resident generation must not consume the shared map RNG for
// a runtime create_map_location action, so derive a stable offset from the
// marker identity inside the exact decoded [-500,500] range.
std::uint64_t secret_cache_hash(std::uint64_t value) noexcept {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31);
}
float secret_cache_jitter(std::size_t marker_index,
                          std::uint64_t salt) noexcept {
    const auto value = secret_cache_hash(
        (static_cast<std::uint64_t>(marker_index) << 32) ^ salt);
    return static_cast<float>(value % 1001u) - 500.0f;
}

bool is_road_anchor(std::uint16_t code) noexcept {
    return code == 9 || code == 6 || code == 103 || code == 11 || code == 15;
}

void generate_source_roads(WorldGrid& grid, std::uint8_t level, std::uint8_t active_y_count,
                           bool legacy_split_roads, int second_half_row_offset) {
    // Root generate_array_roads_1 UID 921061167763666: Map_size_X
    // repeats on both axes. Separate UID 218522443826106 additionally
    // repeats 33 on both axes when CurrentLevel >= 4. Out-of-bounds
    // Array.At reads return zero, which cannot be a road anchor.
    const auto add_horizontal_roads = [&grid](int count) {
    for (int row = 0; row < count && row < grid.height(); ++row) {
        int first = -1;
        int second = -1;
        for (int x = 0; x < count && x < grid.width(); ++x) {
            if (!is_road_anchor(grid.at(x, row))) continue;
            if (first == -1) first = x;
            else if (second == -1) second = x;
        }
        if (first >= 0 && second > first) {
            for (int offset = 0; offset < second - first; ++offset) {
                const int x = first + offset;
                if (grid.at(x, row) == 0) grid.set(x, row, 13);
            }
        }
    }

    };
    add_horizontal_roads(grid.width());
    if (level >= 4 && !legacy_split_roads) add_horizontal_roads(grid.height());

    const auto add_vertical_roads = [&grid, active_y_count](int y_offset) {
        // generate_array_roads_2 loops Map_size_Y on both axes. Array reads
        // outside the declared dimensions return zero and writes are ignored.
        for (int column = 0; column < active_y_count; ++column) {
            int first = -1;
            int second = -1;
            for (int offset = 0; offset < active_y_count; ++offset) {
                const int y = offset + y_offset;
                if (!is_road_anchor(grid.at(column, y))) continue;
                if (first == -1) first = y;
                else if (second == -1) second = y;
            }
            if (first < 0 || second <= first) continue;
            for (int offset = 0; offset < second - first; ++offset) {
                const int y = first + offset;
                const std::uint16_t cell = grid.at(column, y);
                if (cell == 13) grid.set(column, y, 14);
                else if (cell == 0) grid.set(column, y, 12);
            }
        }
    };

    add_vertical_roads(0);
    if (level >= 4) add_vertical_roads(second_half_row_offset);
}

// Original c2runtime.js: both System.choose (k.prototype.Fv) and
// picked random instances (f.prototype.Yn) use floor(Math.random()*N).
// They are NOT modulo/rejection on a 32-bit raw RNG value. One draw is
// consumed even if N==1. Our numeric seeded MT is an adaptation only:
// preserve original expression semantics and per-call ordering here.
double source_random_unit(std::mt19937& rng) noexcept {
    return static_cast<double>(rng())/4294967296.0;
}
std::uint32_t source_floor_random_bounded(
    std::mt19937& rng,std::uint32_t span) noexcept {
    if(span==0)return 0;
    return static_cast<std::uint32_t>(
        std::floor(source_random_unit(rng)*static_cast<double>(span)));
}
std::uint32_t source_random_bounded(
    std::mt19937& rng,std::uint32_t bound) noexcept {
    return source_floor_random_bounded(rng,bound);
}

template <std::size_t N>
std::uint16_t choose_marker(const std::uint16_t (&values)[N], std::mt19937& rng) {
    return values[source_random_bounded(rng, static_cast<std::uint32_t>(N))];
}

std::uint16_t source_marker_type(std::uint16_t code, std::uint8_t level,
                                 std::mt19937& rng) {
    static constexpr std::uint16_t kDefaultMarkers[] =
        {3,1,2,8,10,1,2,8,10,52,52};
    static constexpr std::uint16_t kLevelFourMarkers[] =
        {1,2,8,10,1,2,8,10,52,52};
    static constexpr std::uint16_t kVillageMarkers[] = {9,4,16,17};
    static constexpr std::uint16_t kCityMarkers[] = {6,21};
    static constexpr std::uint16_t kCodeTwoMarkers[] =
        {23,24,25,26,27,28,29,40,42,43,44,45,46,47,48,49,60,61,62,63,64};

    switch (code) {
    case 0:
        return level >= 4 ? choose_marker(kLevelFourMarkers, rng)
                          : choose_marker(kDefaultMarkers, rng);
    case 9: return choose_marker(kVillageMarkers, rng);
    case 6: return choose_marker(kCityMarkers, rng);
    case 5: return 22;
    case 14: case 15: case 13: case 12: case 11: case 50: case 51: case 52:
    case 53: case 54: case 55: case 56: case 57: case 99: case 100: case 101:
    case 102: case 103: case 104: case 105: return code;
    case 17: return 51;
    case 1: return 20;
    case 2: return choose_marker(kCodeTwoMarkers, rng);
    default: return code;
    }
}

bool place_poi_count(WorldGrid& grid, std::uint16_t count, std::uint16_t code,
                     std::mt19937& rng, int min_y, int max_y) {
    if (count == 0) return true;
    if (grid.width() < 3 || min_y < 0 || max_y >= grid.height() || min_y > max_y) return false;
    // Root generate_array_locations event 214943915460313 (and
    // corresponding level branches) sets check_X=floor(random(1,Map_size_X))
    // and check_Y=floor(random(1,Map_size_Y)), then writes Array at
    // check_X-1/check_Y-1. Construct random() has an EXCLUSIVE upper
    // limit: for Map_size_X=16, possible centers are columns 0..14,
    // NOT 0..15. The previous inclusive range shifted POIs toward the
    // outermost column/row, breaking original road and location placement.
    const std::uint32_t x_bound = static_cast<std::uint32_t>(grid.width() - 1u);
    const std::uint32_t y_bound = static_cast<std::uint32_t>(max_y - min_y + 1);
    const int max_attempts = static_cast<int>(grid.width()) *
                             static_cast<int>(grid.height()) * 64;
    for (std::uint16_t placed = 0; placed < count; ++placed) {
        bool found = false;
        for (int attempt = 0; attempt < max_attempts; ++attempt) {
            // The source stores at check_X - 1 and check_Y - 1.
            const int x = static_cast<int>(source_floor_random_bounded(rng, x_bound));
            const int y = min_y + static_cast<int>(source_floor_random_bounded(rng, y_bound)) - 1;
            if (!grid.has_empty_3x3(x, y)) continue;
            if (!grid.set(x, y, code)) return false;
            found = true;
            break;
        }
        if (!found) return false;
    }
    return true;
}
 
// Root generate_array_tomap (UID 1694439930581699) places gas stations,
// roadside cafes and lite shops AFTER Array518 roads become Sprite514
// markers. It uses Repeat(count), OR(type==12,type==13), PickRandom(514)
// and SetInstanceVariable(0). These are ROAD MARKER REPLACEMENTS, not
// Array518 3x3 placements; the raw road stays intact for its connections.
void replace_source_road_markers(
    std::vector<WorldMapMarker>& markers,std::mt19937& rng,
    std::uint8_t repetitions,bool second_half,
    std::uint16_t from_12,std::uint16_t from_13,
    int left_end,int right_start) {
    for(std::uint8_t n=0;n<repetitions;++n){
        std::vector<std::size_t> eligible;
        for(std::size_t i=0;i<markers.size();++i){
            const auto& m=markers[i];
            // Original first map tests Sprite514.var1 <= map_left_end.
            // Its second-half counterpart tests var1 >= map_right_start.
            if(second_half ? (m.cell_y<right_start) : (m.cell_y>left_end))continue;
            if(m.marker_type!=12 && m.marker_type!=13)continue;
            eligible.push_back(i);
        }
        // A Construct Pick Random Instance with an empty selection does
        // nothing; it does not fabricate a station or reject the world.
        if(eligible.empty())continue;
        auto& m=markers[eligible[source_floor_random_bounded(
            rng,static_cast<std::uint32_t>(eligible.size()))]];
        m.marker_type=m.marker_type==12?from_12:from_13;
    }
}

// Original generate_array_tomap executes PickRandom(514) only among the
// instances selected by its own source conditions. Selection updates the
// picked 514.var0; the Array518 road/POI value remains unchanged.
void source_pick_marker(
    std::vector<WorldMapMarker>& markers,std::mt19937& rng,
    int min_row,int max_row,int min_col,int max_col,
    std::initializer_list<std::uint16_t> allowed,
    std::initializer_list<std::uint16_t> outputs,
    int repetitions=1) {
    if(!allowed.size()||!outputs.size()||repetitions<=0)return;
    for(int n=0;n<repetitions;++n){
        std::vector<std::size_t> matching;
        for(std::size_t i=0;i<markers.size();++i){
            const auto& m=markers[i];
            if(m.cell_y<min_row||m.cell_y>max_row||
               m.cell_x<min_col||m.cell_x>max_col)continue;
            if(std::find(allowed.begin(),allowed.end(),m.marker_type)==
               allowed.end())continue;
            matching.push_back(i);
        }
        if(matching.empty())continue; // Original PickRandom empty selection.
        auto& selected=markers[matching[source_floor_random_bounded(
            rng,static_cast<std::uint32_t>(matching.size()))]];
        // Construct SetInstanceVariable(0,<literal>) does not call
        // Math.random(). Only a source choose(...) expression does so.
        // PickRandom above already consumed its source random draw; an
        // extra choose(only_one_literal) would shift every subsequent
        // generated POI, terrain tile, vehicle and loot placement.
        if(outputs.size()==1) {
            selected.marker_type=*outputs.begin();
        } else {
            const auto chosen=source_random_bounded(
                rng,static_cast<std::uint32_t>(outputs.size()));
            selected.marker_type=outputs.begin()[chosen];
        }
    }
}

// Root generate_array_tomap nodes 424890147621748 and
// 688300943103455: a 14x14 Repeat checks the four adjacent Mapgen
// instances for the ORIGINAL wilderness codes {1,2,3,8,10,52}, and
// multiplies the CENTER type by 1000 only if it is {1,2,3,8,10}.
// Keep in-place, nested-repeat order: multiplying one center affects
// the next neighbor's predicate, and prevents overlapping special sites.
void source_flag_interior_markers(
    std::vector<WorldMapMarker>& markers,int row_start,int columns,
    int row_count=14,int col_start=1,int col_count=14){
    if(columns<3 || markers.size()%static_cast<std::size_t>(columns)!=0)
        return;
    const int rows=static_cast<int>(markers.size()/columns);
    const auto at=[&](int row,int col)->WorldMapMarker*{
        if(row<0||row>=rows||col<0||col>=columns)return nullptr;
        return &markers[static_cast<std::size_t>(row)*columns+col];
    };
    const auto wilderness=[](std::uint16_t code,bool include_52){
        switch(code){
        case 1:case 2:case 3:case 8:case 10:return true;
        case 52:return include_52;
        default:return false;
        }
    };
    for(int row=row_start;row<row_start+row_count;++row){
        for(int col=col_start;col<col_start+col_count;++col){
            auto* center=at(row,col);
            auto* left=at(row,col-1);
            auto* right=at(row,col+1);
            auto* up=at(row-1,col);
            auto* down=at(row+1,col);
            if(!center||!left||!right||!up||!down||
               !wilderness(center->marker_type,false)||
               !wilderness(left->marker_type,true)||
               !wilderness(right->marker_type,true)||
               !wilderness(up->marker_type,true)||
               !wilderness(down->marker_type,true))continue;
            center->marker_type=static_cast<std::uint16_t>(
                center->marker_type*1000u);
        }
    }
}

} // namespace

bool WorldBounds::contains(WorldPoint p) const noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y) &&
           p.x >= 0.0f && p.y >= 0.0f && p.x <= width && p.y <= height;
}

WorldPoint WorldBounds::clamp(WorldPoint p) const noexcept {
    if (!std::isfinite(p.x)) p.x = 0.0f;
    if (!std::isfinite(p.y)) p.y = 0.0f;
    return {
        std::clamp(p.x, 0.0f, std::max(0.0f, width)),
        std::clamp(p.y, 0.0f, std::max(0.0f, height))
    };
}

bool WorldGrid::resize(std::uint8_t width, std::uint8_t height) {
    if (width == 0 || height == 0) return false;
    width_ = width;
    height_ = height;
    cells_.assign(static_cast<std::size_t>(width) * height, 0);
    return true;
}

void WorldGrid::clear() noexcept {
    width_ = 0;
    height_ = 0;
    cells_.clear();
}

std::uint16_t WorldGrid::at(int x, int y) const noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
    return cells_[static_cast<std::size_t>(y) * width_ + static_cast<std::size_t>(x)];
}

bool WorldGrid::set(int x, int y, std::uint16_t value) noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return false;
    cells_[static_cast<std::size_t>(y) * width_ + static_cast<std::size_t>(x)] = value;
    return true;
}

bool WorldGrid::has_empty_3x3(int x, int y) const noexcept {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (at(x + dx, y + dy) != 0) return false;
        }
    }
    return true;
}

bool source_world_profile(std::uint8_t level, WorldGenerationProfile& p,
                          bool exact_service_quotas,
                          const SourceUnityMapRules* map_rules) noexcept {
    p = {};
    p.map_size_x = 16;
    p.map_size_y = 16;
    p.grid_height = 16;
    SourceUnityMapRules classic_rules{};
    if (!map_rules) {
        classic_rules = source_unity_map_rules(level, SourceMapOptions{});
        map_rules = &classic_rules;
    }
    p.map_kx = map_rules->map_kx;
    p.map_dx = map_rules->map_dx;
    p.map_dy = map_rules->map_dy;
    p.map_left_end = map_rules->map_left_end;
    p.map_right_start = map_rules->map_right_start;
    p.map_rows = map_rules->map_rows;
    p.isle_split = map_rules->isle_split != 0;
    p.map_three = map_rules->map_three != 0;
    // Unity 3.0.2 32x32/64x64 maps resize the procedural Array. Split
    // maps extend the row count to map_size_y and start the second half
    // at map_right_start; classic 16x16 keeps its old 16x33 profile.
    const bool big_map = map_rules->map_rows > 16;
    if (big_map) {
        p.map_size_x = static_cast<std::uint8_t>(map_rules->map_rows);
        p.map_size_y = static_cast<std::uint8_t>(map_rules->map_rows);
        p.grid_height = static_cast<std::uint8_t>(map_rules->map_size_y);
        if (p.isle_split && map_rules->map_right_start > 17) {
            p.second_half_start_y =
                static_cast<std::uint8_t>(map_rules->map_right_start + 1);
        }
    }
    // Unity 3.0.2 events 3854740437275218 / 7151969850732377 multiply all
    // nine location counters by map_kx when map_kx != 1.
    const auto apply_map_kx = [&p, map_rules]() noexcept {
        if (map_rules->map_kx == 1) return;
        const std::uint32_t kx = static_cast<std::uint32_t>(map_rules->map_kx);
        const auto scale = [kx](std::uint16_t& value) noexcept {
            value = static_cast<std::uint16_t>(value * kx);
        };
        scale(p.villages); scale(p.militaries); scale(p.cities);
        scale(p.hospitals); scale(p.firestations); scale(p.chaoshi);
        scale(p.gas_stations); scale(p.roadside_cafes); scale(p.lite_shop);
        scale(p.second_half_villages); scale(p.second_half_militaries);
        scale(p.second_half_cities); scale(p.second_half_hospitals);
        scale(p.second_half_firestations); scale(p.second_half_chaoshi);
    };

    switch (level) {
    case 0:
        p.villages=20; p.cities=3; p.hospitals=1; p.firestations=1;
        p.gas_stations=1; p.roadside_cafes=1; apply_map_kx(); return true;
    case 1:
        p.villages=15; p.militaries=2; p.cities=5; p.hospitals=2;
        p.firestations=2; p.chaoshi=1; p.gas_stations=2;
        p.lite_shop=1; p.roadside_cafes=2; apply_map_kx(); return true;
    case 2:
        p.villages=6; p.militaries=4; p.cities=10; p.hospitals=3;
        p.firestations=3; p.chaoshi=1; p.gas_stations=3;
        p.roadside_cafes=3; p.lite_shop=exact_service_quotas?1:0;
        apply_map_kx(); return true;
    case 3:
        p.villages=3; p.militaries=5; p.cities=11; p.hospitals=4;
        p.firestations=2; p.chaoshi=1; p.gas_stations=4;
        p.roadside_cafes=4; p.lite_shop=exact_service_quotas?1:0;
        apply_map_kx(); return true;
    case 4:
        if(!big_map){p.grid_height=33; p.second_half_start_y=18;}
        p.villages=4; p.militaries=8; p.cities=6; p.hospitals=4;
        p.firestations=4; p.chaoshi=1;
        p.second_half_villages=4; p.second_half_militaries=6;
        p.second_half_cities=3; p.second_half_hospitals=2;
        p.second_half_firestations=2; p.second_half_chaoshi=2;
        // Root 996290260027148 SETS each counter to 4; it does not add 4.
        // generate_array_tomap repeats the final value independently in both halves.
        // lite_shop is a sheet-global counter (713197208292162): level 4 sets 2,
        // and level 5 retains that value along normal campaign travel.
        p.gas_stations=exact_service_quotas?4:8;
        p.roadside_cafes=exact_service_quotas?4:8;
        p.lite_shop=exact_service_quotas?2:0;
        apply_map_kx(); return true;
    default:
        if (level != 5) return false;
        // The source's CurrentLevel > 4 and >= 4 branches combine a first
        // and second map half with these independent POI quotas.
        if(!big_map){p.grid_height=33; p.second_half_start_y=18;}
        p.villages=3; p.militaries=6; p.cities=3; p.hospitals=2;
        p.firestations=2; p.chaoshi=2;
        p.second_half_villages=4; p.second_half_militaries=6;
        p.second_half_cities=3; p.second_half_hospitals=2;
        p.second_half_firestations=2; p.second_half_chaoshi=2;
        // Root 996290260027148 SETS each counter to 4; it does not add 4.
        // generate_array_tomap repeats the final value independently in both halves.
        // lite_shop is a sheet-global counter (713197208292162): level 4 sets 2,
        // and level 5 retains that value along normal campaign travel.
        p.gas_stations=exact_service_quotas?4:8;
        p.roadside_cafes=exact_service_quotas?4:8;
        p.lite_shop=exact_service_quotas?2:0;
        apply_map_kx(); return true;
    }
}

bool WorldSystem::initialize(std::uint32_t seed, WorldBounds bounds) noexcept {
    if (!std::isfinite(bounds.width) || !std::isfinite(bounds.height) ||
        bounds.width <= 0.0f || bounds.height <= 0.0f) return false;
    bounds_ = bounds;
    seed_ = seed;
    rng_.seed(seed);
    source_special_terrain_={};
    source_bridge_solids_.clear();
    source_layout_is_map_=false;
    grid_.clear();
    map_markers_.clear();
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_location_proposals_.clear();
    source_pond_patches_.clear();
    features_.clear();
    feature_reload_markers_.clear();
    placements_.clear();
    original_sprite_states_.clear();
    source_static_pending_states_.clear();
    source_static_next_dynamic_uid_ = 1;
    source_static_lazy_ = false;
    authored_placement_count_=0;
    source_location_spawn_count_ = 0;
    generation_phase_ = 0;
    generation_level_ = 0;
    source_map_rules_ = {};
    legacy_world_generation_ = false;
    legacy_split_roads_ = false;
    legacy_crash_coordinates_ = false;
    legacy_site_generation_ = false;
    source_start_events_ = false;
    source_category3_events_ = false;
    source_category5_events_ = false;
    source_category46_events_ = false;
    source_category7_events_ = false;
    source_exact_crash_selection_ = false;
    source_active_location_events_ = false;
    source_exact_service_quotas_ = false;
    group_service_locations_ = false;
    source_start_ready_ = false;
    source_start_position_ = {};
    clear_source_location_reload();
    generation_perk_dao_ = 0;
    generation_is_map_ = false;
    initialized_ = true;
    return true;
}

bool WorldSystem::begin_source_generation(std::uint32_t seed,
                                          std::string_view name,
                                          std::uint8_t level,
                                          std::uint8_t perk_dao, bool legacy_world_generation,
                                          bool legacy_split_roads,
                                          bool legacy_crash_coordinates,
                                          bool legacy_site_generation,
                                          bool source_start_events, bool source_category3_events,
                                          bool source_category5_events, bool source_category46_events,
                                          bool source_category7_events, bool source_exact_crash_selection,
                                          bool source_active_location_events, bool source_exact_service_quotas,
                                          bool group_service_locations) {
    if (!initialize(seed) || !load_source_layout(name)) {
        reset();
        return false;
    }
    if (name == "Map") {
        bounds_ = {
            static_cast<float>(source_unity_map_layout_width(source_map_options_)),
            static_cast<float>(source_unity_map_layout_height(source_map_options_))};
    }
    legacy_world_generation_ = legacy_world_generation;
    legacy_split_roads_ = legacy_world_generation || legacy_split_roads;
    legacy_crash_coordinates_ = legacy_split_roads_ || legacy_crash_coordinates;
    legacy_site_generation_ = legacy_crash_coordinates_ || legacy_site_generation;
    source_start_events_ = source_start_events && !legacy_site_generation_ && name == "Map";
    source_category3_events_ = source_category3_events && name == "Map";
    source_category5_events_ = source_category5_events && name == "Map";
    source_category46_events_ = source_category46_events && name == "Map";
    source_category7_events_ = source_category7_events && name == "Map";
    source_exact_crash_selection_ = source_exact_crash_selection && name == "Map";
    source_active_location_events_ = source_active_location_events && name == "Map";
    source_exact_service_quotas_ = source_exact_service_quotas && name == "Map";
    group_service_locations_ = group_service_locations && name == "Map";
    generation_level_ = level;
    generation_perk_dao_ = perk_dao;
    generation_is_map_ = name == "Map";
    source_static_lazy_ = generation_is_map_ &&
        source_map_options_.map_static == kSourceMapStaticChernarus64;
    generation_phase_ = 1;
    return true;
}

bool WorldSystem::advance_source_generation() {
    if (!initialized_ || generation_phase_ == 0) return false;
    if (generation_phase_ == 6) return true;
    bool ok = false;
    switch (generation_phase_) {
    case 1: ok = generate_procedural_grid(generation_level_, seed_); break;
    case 2: ok = build_map_markers(generation_level_, seed_); break;
    case 3: ok = !generation_is_map_ ||
        (source_map_options_.map_static != kSourceMapStaticNone
            ? generate_static_map_proposals(generation_level_)
            : generate_source_location_proposals(generation_level_)); break;
    case 4: ok = !generation_is_map_ ||
        (source_map_options_.map_static != kSourceMapStaticNone ? true :
        (generate_source_crash_sites() && generate_source_bunker_entrances()
            && load_source_bunker_spawns(false)
            && generate_source_radiation_sites())); break;
    case 5: ok = !generation_is_map_ ||
        (source_map_options_.map_static != kSourceMapStaticNone
            ? materialize_source_locations()
            : (generate_source_road_vehicles() && load_source_bridge_elements()
                && materialize_source_locations())); break;
    default: return false;
    }
    if (!ok) {
        reset();
        return false;
    }
    ++generation_phase_;
    if (generation_phase_ == 6) {
        // The original Doors_auto close event creates a separate Solid
        // Sprite 348 linked to each visual door 349. Do this AFTER the
        // original terrain/locations, before assigning snapshot IDs.
        if (!create_source_door_companions()) {
            reset();
            return false;
        }
        // Save the generated baseline for change-only snapshots. This runs
        // after ALL source location/bunker/bridge creation has completed.
        original_sprite_states_.clear();
        authored_placement_count_=placements_.size();
        original_sprite_states_.reserve(placements_.size());
        for (const auto& p : placements_)
            original_sprite_states_.push_back({
                p.runtime_uid,p.object,p.source_animation,
                p.source_frame,p.opacity,p.layer,p.source_variable_0,p.source_initial_loot_consumed,p.source_pump_fraction});
    }
    return true;
}

bool WorldSystem::generate_from_source(std::uint32_t seed, std::string_view name,
                                       std::uint8_t level, std::uint8_t perk_dao) {
    if (!begin_source_generation(seed, name, level, perk_dao)) return false;
    while (!generation_complete()) {
        if (!advance_source_generation()) return false;
    }
    return true;
}

bool WorldSystem::generate_procedural_grid(std::uint8_t level, std::uint32_t seed) {
    if (!initialized_) return false;
    map_markers_.clear();
    clear_source_location_reload();
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_location_proposals_.clear();
    source_pond_patches_.clear();
    if (source_map_options_.map_big < 0 || source_map_options_.map_big > 2) return false;
    if (source_map_options_.map_static != kSourceMapStaticNone &&
        source_map_options_.map_static != kSourceMapStaticChernarus64) return false;
    if (source_map_options_.map_static == kSourceMapStaticChernarus64) {
        // Extract mode selection forces the static chernarus64 map, 64x64,
        // location multiplier 1 and PUBG seed off (event 224857992938750).
        source_map_options_.map_big = 2;
        source_map_options_.map_loc_mult = 1;
        source_map_options_.seed_pubg = false;
        source_map_rules_ = source_unity_map_rules(level, source_map_options_,
            source_map_rules_.map_ext);
        const auto* static_world = unity_302_map_chernarus64();
        if (!static_world || static_world->size != 64 ||
            static_world->place_count == 0) return false;
        if (!grid_.resize(64, 64)) return false;
        for (int row = 0; row < 64; ++row) {
            for (int col = 0; col < 64; ++col) {
                const std::uint16_t code = unity_302_map_cell(
                    *static_world, col, row);
                if (!grid_.set(col, row, code)) return false;
            }
        }
        seed_ = seed;
        rng_.seed(seed);
        // StaticMap.Spawn selects a land cell from the baked map. The shipped
        // map has no start field; use the first decoded place-name capital
        // (Chernogorsk at col=28,row=54, cell code 6) as the stable start.
        const auto start_hotspot = world_source::mapgen_hotspot(28, 54);
        source_start_position_ = {start_hotspot.x + 500.0f,
                                  start_hotspot.y + 500.0f};
        source_start_ready_ = true;
        generation_poi_profile_ = {};
        return true;
    }
    source_map_rules_ = source_unity_map_rules(level, source_map_options_,
        source_map_rules_.map_ext);
    WorldGenerationProfile profile{};
    generation_poi_profile_ = {};
    if (!source_world_profile(level, profile, false, &source_map_rules_) ||
        !grid_.resize(profile.map_size_x, profile.grid_height)) return false;

    seed_ = seed;
    rng_.seed(seed);
    source_start_ready_=false;
    if (source_start_events_) {
        // Root Game_events / Start events 9183183159438441: this draw
        // happens on layout start, BEFORE generate_array_locations.
        // Preserve the draw even when the later snow branch overwrites XY.
        source_start_position_={600.0f,static_cast<float>(1500.0+
            source_random_unit(rng_)*(static_cast<double>(bounds_.height)-5000.0))};
    }
    // Original start-of-layout event 3298356887887951 selects
    // choose(4,5,7) for CurrentLevel>=5 and default map_dao=0.
    if(level>=5 && generation_perk_dao_==0){
        constexpr std::uint16_t variants[]={4,5,7};
        generation_perk_dao_=static_cast<std::uint8_t>(choose_marker(variants,rng_));
    }
    if (source_start_events_) {
        // Root 980530989134876 uses comparison opcode 4 (strict >),
        // not equality or >=. CurrentLevel 4 keeps the beach spawn.
        if (level>4u) source_start_position_={static_cast<float>(1000.0+
            source_random_unit(rng_)*(16500.0-1000.0)),373.0f};
        source_start_ready_=true;
    }
    // Root 475915567392596 adds random POIs after the base quota event
    // and before the six placement loops: level-5 first half Repeat(12),
    // level>=4 second half Repeat(10). Each pass draws randy=choose(1..5)
    // and adds one to villages/cities/militaries/hospitals/firestations.
    const auto apply_source_bonus_pois = [&](int draws,
            std::uint16_t& villages, std::uint16_t& cities,
            std::uint16_t& militaries, std::uint16_t& hospitals,
            std::uint16_t& firestations) noexcept {
        for(int i=0;i<draws;++i){
            switch(source_floor_random_bounded(rng_,5u)){
            case 0: ++villages; break;
            case 1: ++cities; break;
            case 2: ++militaries; break;
            case 3: ++hospitals; break;
            default: ++firestations; break;
            }
        }
    };
    // Unity 3.0.2 event 475915567392596 uses Repeat(12 * map_kx) in the
    // first half and Repeat(10 * map_kx) in the second half.
    const int map_kx = std::max(1, static_cast<int>(profile.map_kx));
    if(level>4u)
        apply_source_bonus_pois(12 * map_kx, profile.villages, profile.cities,
            profile.militaries, profile.hospitals, profile.firestations);
    const int first_min_y = 1;
    // Floor(random(1,Map_size_Y)) has an exclusive end; for 16 rows it
    // yields check_Y 1..15 and stores at Y-1 -> rows 0..14.
    // On split maps rows 15/16 remain the original separator.
    const int first_max_y = static_cast<int>(profile.map_size_y) - 1;
    // Root generate_array_locations writes only village/military/city/
    // hospital/fire station/chaoshi POIs to Array518. The source creates
    // gas/cafe/shop locations later by picking road markers in
    // generate_array_tomap; writing their fake 99/100/101 footprints here
    // removed original roads and altered every later random choice.
    const auto place_shops_and_firestations = [&](std::uint8_t shops, std::uint8_t stations,
                                                 int min_y, int max_y) {
        if (legacy_world_generation_)
            return place_poi_count(grid_, stations, 15, rng_, min_y, max_y) &&
                   place_poi_count(grid_, shops, 103, rng_, min_y, max_y);
        return place_poi_count(grid_, shops, 103, rng_, min_y, max_y) &&
               place_poi_count(grid_, stations, 15, rng_, min_y, max_y);
    };
    bool placed =
        place_poi_count(grid_, profile.villages, 9, rng_, first_min_y, first_max_y) &&
        place_poi_count(grid_, profile.militaries, 5, rng_, first_min_y, first_max_y) &&
        place_poi_count(grid_, profile.cities, 6, rng_, first_min_y, first_max_y) &&
        place_poi_count(grid_, profile.hospitals, 11, rng_, first_min_y, first_max_y) &&
        place_shops_and_firestations(profile.chaoshi, profile.firestations, first_min_y, first_max_y);
    if (!placed) return false;

    if (profile.second_half_start_y != 0) {
        if(level>=4u)
            apply_source_bonus_pois(10 * map_kx, profile.second_half_villages,
                profile.second_half_cities, profile.second_half_militaries,
                profile.second_half_hospitals, profile.second_half_firestations);
        const int second_min_y = profile.second_half_start_y;
        // Original second-half random(18,Map_size_Y+17) yields 18..32,
        // and Array writes at Y-1 -> rows 17..31; upper bound 33 excluded.
        const int second_max_y = static_cast<int>(profile.grid_height) - 1;
        placed =
            place_poi_count(grid_, profile.second_half_villages, 9, rng_, second_min_y, second_max_y) &&
            place_poi_count(grid_, profile.second_half_militaries, 5, rng_, second_min_y, second_max_y) &&
            place_poi_count(grid_, profile.second_half_cities, 6, rng_, second_min_y, second_max_y) &&
            place_poi_count(grid_, profile.second_half_hospitals, 11, rng_, second_min_y, second_max_y) &&
            place_shops_and_firestations(profile.second_half_chaoshi, profile.second_half_firestations, second_min_y, second_max_y);
        if (!placed) return false;
    }

    generation_poi_profile_ = profile;
    generate_source_roads(grid_, level, profile.map_size_y, legacy_split_roads_,
        profile.map_right_start);
    return true;
}

bool WorldSystem::build_map_markers(std::uint8_t level, std::uint32_t seed) {
    if (!initialized_ || grid_.width() == 0 || grid_.height() == 0) return false;
    map_markers_.clear();
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_location_proposals_.clear();
    source_pond_patches_.clear();
    map_markers_.reserve(static_cast<std::size_t>(grid_.width()) * grid_.height());
    (void)seed; // The source uses one global random stream across generation stages.
    if (source_map_options_.map_static == kSourceMapStaticChernarus64) {
        // Baked cells already store the final Sprite514 marker kinds; do not
        // re-roll classic wilderness/POI marker types over them.
        for (std::uint8_t y = 0; y < grid_.height(); ++y) {
            for (std::uint8_t x = 0; x < grid_.width(); ++x) {
                const std::uint16_t code = grid_.at(x, y);
                map_markers_.push_back({x, y, code, code});
            }
        }
        return true;
    }
    source_map_rules_ = source_unity_map_rules(level, source_map_options_,
        source_map_rules_.map_ext);
    WorldGenerationProfile profile{};
    if(!source_world_profile(level,profile,source_exact_service_quotas_,
            &source_map_rules_))return false;
    for (std::uint8_t y = 0; y < grid_.height(); ++y) {
        for (std::uint8_t x = 0; x < grid_.width(); ++x) {
            const std::uint16_t source_code = grid_.at(x, y);
            map_markers_.push_back({
                x, y, source_code, source_marker_type(source_code, level, rng_)
            });
        }
    }
    const int left_end = profile.map_left_end;
    const int right_start = profile.second_half_start_y
        ? profile.second_half_start_y - 1 : profile.map_right_start;
    const int col_last = static_cast<int>(profile.map_rows) - 1;
    const int col_inner_last = static_cast<int>(profile.map_rows) - 2;
    const int second_last = static_cast<int>(grid_.height()) - 1;
    const int first_center_last = col_inner_last;
    const int second_center_first = right_start + 1;
    const int second_center_last = second_last - 1;
    // Root generate_array_tomap first runs these three functions on
    // first-half road markers, then repeats them in the second map half
    // at levels 4/5. The source repeats the FULL count in EACH half:
    // splitting one count across the halves silently halves locations.
    const int halves=profile.second_half_start_y?2:1;
    for(int half=0;half<halves;++half){
        const bool second_half=half==1;
        replace_source_road_markers(map_markers_,rng_,
            profile.gas_stations,second_half,30,31,left_end,right_start);
        replace_source_road_markers(map_markers_,rng_,
            profile.roadside_cafes,second_half,50,51,left_end,right_start);
        replace_source_road_markers(map_markers_,rng_,
            profile.lite_shop,second_half,108,109,left_end,right_start);
    }

    // Root generate_array_tomap branch 148779630202671 selects one
    // original wilderness marker and changes 514.var0 to 32 on maps
    // 1+, with an additional second-half selection at levels 4/5.
    if(level>=1)
        source_pick_marker(map_markers_,rng_,0,left_end,0,col_last,
            {2,8,1,10,3},{32});
    if(level>=4)
        source_pick_marker(map_markers_,rng_,right_start,second_last,0,col_last,
            {2,8,1,10,3},{32});

    // Root default sav_checked=0, not challenge-menu -2. The two
    // 105 branches use the same OR selection before interior marking.
    source_pick_marker(map_markers_,rng_,0,left_end,0,col_last,
        {2,8,1,10,3},{105});
    if(level>=4)
        source_pick_marker(map_markers_,rng_,right_start,second_last,0,col_last,
            {2,8,1,10,3},{105});

    // Root 14x14 interior tagging: first b_x=1..14, then 18..31.
    const int first_interior_rows = static_cast<int>(profile.map_rows) - 2;
    const int second_interior_rows =
        second_center_last - second_center_first + 1;
    source_flag_interior_markers(map_markers_,1,grid_.width(),
        first_interior_rows,1,col_inner_last);
    if(level>=4)
        source_flag_interior_markers(map_markers_,second_center_first,
            grid_.width(),second_interior_rows,1,col_inner_last);

    // Root selected 514.var0 values 1000/2000/3000/8000/10000
    // are SOURCE TEMPORARY TYPES, not placed permanent scenery.
    // The ordered PickRandom branches below instantiate the authored
    // special map location variants before resetting every leftover.
    constexpr std::uint16_t chosen_source_types[]={
        23,24,25,26,27,28,29,40,42,43,44,45,46,47,48,49,
        60,61,62,63,64,66
    };
    const auto pick_source_special=[&](
        int first_row,int last_row,
        std::initializer_list<std::uint16_t> out) {
        source_pick_marker(map_markers_,rng_,
            first_row,last_row,1,col_inner_last,
            {2000,8000,1000,10000,3000},out);
    };
    const auto choose_source_special=[&](int first_row,int last_row){
        std::vector<std::size_t> matching;
        for(std::size_t i=0;i<map_markers_.size();++i){
            const auto& m=map_markers_[i];
            if(m.cell_y<first_row||m.cell_y>last_row||
               m.cell_x<1||m.cell_x>col_inner_last)continue;
            if(m.marker_type!=2000&&m.marker_type!=8000&&
               m.marker_type!=1000&&m.marker_type!=10000&&
               m.marker_type!=3000)continue;
            matching.push_back(i);
        }
        if(matching.empty())return;
        auto& m=map_markers_[matching[source_floor_random_bounded(
            rng_,static_cast<std::uint32_t>(matching.size()))]];
        m.marker_type=choose_marker(chosen_source_types,rng_);
    };
    if(level>=4){
        pick_source_special(second_center_first,second_center_last,{104});
        pick_source_special(second_center_first,second_center_last,{102});
        pick_source_special(second_center_first,second_center_last,{106});
    }
    if(level>=5){
        pick_source_special(1,first_center_last,{102});
        pick_source_special(1,first_center_last,{110});
    }
    if(level>=2)pick_source_special(1,first_center_last,{107});
    if(level>=4)pick_source_special(second_center_first,second_center_last,{107});
    choose_source_special(1,first_center_last); // Source branch 871254110967877
    if(level>=5){
        choose_source_special(1,first_center_last);
        choose_source_special(second_center_first,second_center_last);
    }
    if(level>=4)pick_source_special(second_center_first,second_center_last,{65});
    // Source DLC conditional (dlc_2==1) produces 67. Normal new-game
    // initialization resets dlc_2 to zero; do not invent this marker.
    for(auto& marker:map_markers_){
        switch(marker.marker_type){
        case 1000:case 2000:case 3000:case 8000:case 10000:
            marker.marker_type=static_cast<std::uint16_t>(
                marker.marker_type/1000);
            break;
        default:break;
        }
    }

    // Original level-five return-to-wilderness branches convert six
    // first-half and four second-half markers to Sprite514 type 3.
    if(level>=5){
        source_pick_marker(map_markers_,rng_,0,left_end,0,col_last,
            {2,8,1,10},{3},6);
        source_pick_marker(map_markers_,rng_,right_start,second_last,0,col_last,
            {2,8,1,10},{3},4);
    }

    // Root generate_array_tomap military subtypes (UIDs
    // 234786497469423/972939048496615/200534481265776/
    // 957929406510728). Raw Array518 code 5 initially maps to
    // Sprite514 type22; the source THEN converts picked 22s to
    // types 5 and 70. Do not create additional military POIs.
    const auto military_pick=[&](int min_row,int max_row,int count,
                                 std::uint16_t result) {
        if(!count)return;
        for(int n=0;n<count;++n)
            source_pick_marker(map_markers_,rng_,min_row,max_row,0,col_last,
                {22},{result});
    };
    if(level==1)military_pick(0,left_end,1,5);
    if(level==2)military_pick(0,left_end,2,5);
    if(level==3){
        military_pick(0,left_end,1,70);
        military_pick(0,left_end,3,5);
    }
    if(level>=4){
        for(const auto& bounds: {std::pair<int,int>{0,left_end},
                                std::pair<int,int>{right_start,second_last}}){
            military_pick(bounds.first,bounds.second,2,70);
            military_pick(bounds.first,bounds.second,3,5);
        }
    }
    return true;
}

bool WorldSystem::load_source_layout(std::string_view name) {
    const auto* layout = stage1::find_layout(name);
    if (!layout) return false;
    const auto index = static_cast<std::uint16_t>(layout - stage1::kLayoutTable);
    const auto range = stage1::instances_for_layout(index);
    bounds_ = {layout->width, layout->height};
    source_special_terrain_={};
    source_bridge_solids_.clear();
    source_layout_is_map_=name=="Map";
    clear_source_location_reload();
    grid_.clear();
    map_markers_.clear();
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_location_proposals_.clear();
    source_pond_patches_.clear();
    features_.clear();
    placements_.clear();
    original_sprite_states_.clear();
    authored_placement_count_=0;
    source_location_spawn_count_=0;
    // An authored Map layout is not a fully generated procedural world.
    // Replacing a layout must invalidate its old terrain and phase state.
    generation_phase_=0;
    generation_perk_dao_=0;
    generation_is_map_=false;
    placements_.reserve(range.size);
    features_.reserve(range.size + stage1::kBunkerSpawnSourceCount +
                      stage1::kBridgeElementSourceCount);

    for (std::size_t i = 0; i < range.size; ++i) {
        const auto& src = range.data[i];
        placements_.push_back({
            src.layer, src.object, src.uid, src.x, src.y, src.z, src.w, src.h,
            src.angle, src.opacity, src.scale_x, src.ox, src.oy
        });
        // Keep Construct's original UID as evidence, but never assume it
        // uniquely identifies a runtime object. The source export repeats
        // some authored UIDs. Give duplicates an index-namespaced ID just
        // as we do for procedural creations, without rewriting source_uid.
        std::uint64_t runtime_id = src.uid;
        const auto already_assigned = std::find_if(
            placements_.begin(), placements_.end()-1,
            [runtime_id](const WorldPlacement& p) {
                return p.runtime_uid == runtime_id;
            });
        if (runtime_id == 0 || already_assigned != placements_.end()-1)
            runtime_id = (std::uint64_t{1} << 63) |
                static_cast<std::uint64_t>(placements_.size());
        placements_.back().runtime_uid = runtime_id;
        placements_.back().instance_id = static_cast<std::uint64_t>(placements_.size());
        const auto* layer = stage1::find_layer(index, src.layer);
        WorldFeatureKind kind{};
        if (!layer || !classify_source_layer(layer->name, kind)) continue;
        features_.push_back({kind,{src.x,src.y},src.uid,src.object,src.layer,
                             src.object,src.w,src.h,src.angle,0});
    }
    initialized_ = true;
    if(name=="Tutorial"||name=="Menu"){
        const auto event=name=="Tutorial"?
            world_source::SourceSpecialTerrainEvent::TutorialStart:
            world_source::SourceSpecialTerrainEvent::MenuStart;
        if(!world_source::build_special_terrain(event,rng_,source_special_terrain_))
            return false;
    }
    return true;
}

bool WorldSystem::run_source_bridge_terrain(bool on_bridge,bool after_save) {
    if(!initialized_||!source_layout_is_map_||!on_bridge)return false;
    const auto event=after_save?world_source::SourceSpecialTerrainEvent::BridgeReload:
        world_source::SourceSpecialTerrainEvent::BridgeLoad;
    if(!world_source::build_special_terrain(event,rng_,source_special_terrain_))
        return false;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto index=static_cast<std::uint16_t>(layout-stage1::kLayoutTable);
    for(const auto& layer:stage1::kLayerTable)
        if(layer.layout==index&&std::strcmp(layer.name,"ground_enviroment")==0){
            source_special_terrain_.layer=layer.index;
            const auto buildings=find_layer_index_by_name(index,"Buildings");
            if(buildings==0xffff)return false;
            source_bridge_solids_.clear();
            for(const auto& piece:world_source::kSourceBridgeBasePieces){
                if(piece.object!=348)continue;
                WorldPlacement p{};
                p.object=piece.object;p.source_frame=piece.frame;
                p.source_uid=after_save?piece.reload_uid:piece.uid;
                p.layer=buildings;p.x=piece.x;p.y=piece.y;
                p.width=piece.w;p.height=piece.h;
                p.origin_x=piece.ox;p.origin_y=piece.oy;
                p.scale_x=1.0f;p.opacity=1.0f;
                source_bridge_solids_.push_back(p);
            }
            return source_bridge_solids_.size()==4;
        }
    source_special_terrain_={};
    source_bridge_solids_.clear();
    return false;
}

// Compile and execute the actual original location terrain tree, including
// every source family1066 range, single tile, edge scan and the ordered
// Tilemap208/230 writes. No separate random terrain generator.
bool WorldSystem::build_source_location_terrain(std::size_t marker_index) {
    if(marker_index>=map_markers_.size()||generation_level_>=6)return false;
    const auto& marker=map_markers_[marker_index];
    world_source::SourceLocationTerrain p(grid_,rng_,marker.cell_x,marker.cell_y,
        marker.marker_type,generation_level_,generation_perk_dao_);
    if(!p.execute())return false;
    // Keep dense marker indexing so collision/audio can query the same
    // generated source frame in O(1) rather than re-derive a road corridor.
    WorldGroundPatch ground{};
    ground.marker_index=marker_index;
    ground.source_object=static_cast<std::uint16_t>(p.ground_object);
    // Root startup action 8480552636662138 moves every Sprite514 by
    // (+500,+500) AFTER generate_mapgen_toelements and site selection,
    // BEFORE Reload_locations_start calls create_map_location. Proposals
    // keep the pre-shift hotspot; terrain Create uses the shifted one.
    // Store offsets relative to the pre-shift mapgen_hotspot used by
    // rendering, collision and audio. A source Create at X-500/Y-500
    // thus starts at the original marker, not 500px toward the beach.
    constexpr int reload_marker_shift=500;
    ground.offset_x=static_cast<std::int16_t>(p.ground_x+reload_marker_shift);
    ground.offset_y=static_cast<std::int16_t>(p.ground_y+reload_marker_shift);
    ground.cells=p.ground;
    if(source_active_location_events_){
        if(source_ground_patches_.size()!=map_markers_.size())return false;
        source_ground_patches_[marker_index]=std::move(ground);
    }else source_ground_patches_.push_back(std::move(ground));
    const auto append=[&](const auto& cells,bool created,int ox,int oy,auto& patches){
        if(!created)return;
        WorldScatterPatch patch{};
        patch.marker_index=marker_index;
        patch.offset_x=static_cast<std::int16_t>(ox+reload_marker_shift);
        patch.offset_y=static_cast<std::int16_t>(oy+reload_marker_shift);
        for(std::size_t i=0;i<cells.size();++i)
            if(cells[i]>=0)
                patch.tiles.push_back({static_cast<std::uint16_t>(i),
                                       static_cast<std::uint16_t>(cells[i])});
        if(!patch.tiles.empty())patches.push_back(std::move(patch));
    };
    append(p.scatter,p.scatter_created,p.scatter_x,p.scatter_y,source_scatter_patches_);
    append(p.water,p.water_created,p.water_x,p.water_y,source_pond_patches_);
    return true;
}

int WorldSystem::source_ground_frame_at(float x,float y) const noexcept {
    if(!std::isfinite(x)||!std::isfinite(y))return -1;
    // The original reload shifts the marker by 500 before creating the
    // ground at marker minus 500. Its tilemap origin is consequently
    // the PRE-shift marker, not a tilemap centered on that marker.
    const int col=static_cast<int>(std::floor((y-world_source::kMapgenStartY)/world_source::kMapgenStride));
    const int row=static_cast<int>(std::floor((x-world_source::kMapgenStartX)/world_source::kMapgenStride));
    if(col<0||row<0||col>=grid_.width()||row>=grid_.height())return -1;
    const auto index=static_cast<std::size_t>(row)*grid_.width()+col;
    if(!source_location_active(index))return -1;
    const WorldGroundPatch* found=nullptr;
    if(source_static_lazy_){
        for(const auto& candidate:source_ground_patches_)
            if(candidate.marker_index==index){found=&candidate;break;}
    }else if(index<source_ground_patches_.size()){
        found=&source_ground_patches_[index];
    }
    if(!found||!found->source_object||found->marker_index!=index)return -1;
    const auto& patch=*found;
    const auto center=world_source::mapgen_hotspot(col,row);
    const int tx=static_cast<int>(std::floor((x-center.x-patch.offset_x)/60.0f));
    const int ty=static_cast<int>(std::floor((y-center.y-patch.offset_y)/60.0f));
    if(tx<0||ty<0||tx>=17||ty>=17)return -1;
    return patch.cells[static_cast<std::size_t>(ty)*17+tx];
}

bool WorldSystem::generate_source_location_proposals(std::uint8_t level) {
    if (!initialized_ || grid_.width() == 0 || grid_.height() == 0) return false;
    const auto* layout = stage1::find_layout("Map");
    if (!layout) return false;
    const auto layout_index = static_cast<std::uint16_t>(layout - stage1::kLayoutTable);

    // Feed the generated grid into the original Construct map Array. The
    // location event interpreter then runs the actual per-tile event branch;
    // no pre-expanded System Create offset table is used here.
    construct::Array map_array;
    if (!map_array.set_size(grid_.width(), grid_.height(), 1)) return false;
    for (int y = 0; y < grid_.height(); ++y) {
        for (int x = 0; x < grid_.width(); ++x) {
            if (!map_array.set_at_xy(x, y,
                    construct::Value::from_number(grid_.at(x, y)))) return false;
        }
    }

    construct::SourceLocationEventRuntime runtime;
    if (!runtime.initialize(level, map_array, rng_, legacy_world_generation_, group_service_locations_)) return false;

    const double cell_width = bounds_.width / static_cast<double>(grid_.width());
    const double cell_height = bounds_.height / static_cast<double>(grid_.height());
    // Construct generates a terrain/location marker for EVERY source Array
    // cell, including cells whose raw POI/road code is zero. Those empty
    // cells are assigned one of the original wilderness marker types by
    // build_map_markers(). Routing only raw nonzero codes loses virtually
    // all grassland, forest, and other procedurally placed world objects.
    if (map_markers_.size() !=
        static_cast<std::size_t>(grid_.width()) * grid_.height()) return false;
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_location_proposals_.clear();
    source_pond_patches_.clear();
    source_scatter_patches_.reserve(map_markers_.size());
    source_ground_patches_.reserve(map_markers_.size());
    std::size_t added = 0;
    for (int y = 0; y < grid_.height(); ++y) {
        for (int x = 0; x < grid_.width(); ++x) {
            const auto& marker = map_markers_[
                static_cast<std::size_t>(y) * grid_.width() + x];
            const std::uint16_t code = marker.marker_type;
            // Original Mapgen514 physical position is transposed and
            // uses 1020px pitch, not normalized world-layout cell centres.
            const auto source_hotspot=world_source::mapgen_hotspot(x,y);
            const WorldPoint hotspot{source_hotspot.x,source_hotspot.y};
            if(!bounds_.contains(hotspot))return false;

            // The root game's create_map_location reads Array 525 after
            // each generate_location() call. Rows 0, 1, 2, 3, 5 and 6
            // supply create_map_element with var1, var2, x, y, var3 and var6.
            // Without translating these location proposals, only invisible
            // zombie respawn markers are created and the map looks empty.
            if (!runtime.reset_location_array()) return false;
            for (const auto& source : stage1::kLocationTemplateSource) {
                bool tile_matches = false;
                for (std::uint8_t i = 0; i < source.tile_code_count; ++i) {
                    if (source.tile_codes[i] == code) {
                        tile_matches = true;
                        break;
                    }
                }
                if (!tile_matches) continue;

                runtime.set_mapgen(code, static_cast<std::uint8_t>(x),
                                   static_cast<std::uint8_t>(y),
                                   hotspot.x, hotspot.y, cell_width, cell_height);
                bool matched = false;
                if (!runtime.execute_branch(source.event_uid, matched)) return false;
                if (!matched) continue;
            }
            const auto& locations=runtime.location_array();
            // Construct's original location templates legitimately resize
            // Array 525 to 5, 6, 7 or 8 rows. The element's X/Y are in
            // rows 2/3; optional row 6 is an out-of-range zero on short
            // arrays, exactly like Construct Array.at(x,6).
            if (locations.height()<4 || locations.width()>256)
                return false;
            for (std::size_t entry=0;entry<locations.width();++entry) {
                const double raw_type=locations.at(static_cast<int>(entry),0).as_number();
                const double raw_variant=locations.at(static_cast<int>(entry),1).as_number();
                const double raw_x=locations.at(static_cast<int>(entry),2).as_number();
                const double raw_y=locations.at(static_cast<int>(entry),3).as_number();
                const double element_state=locations.at(static_cast<int>(entry),5).as_number();
                const double raw_extra=locations.at(static_cast<int>(entry),6).as_number();
                if (!std::isfinite(raw_type)||!std::isfinite(raw_variant)||
                    !std::isfinite(raw_x)||!std::isfinite(raw_y)||
                    !std::isfinite(element_state)||!std::isfinite(raw_extra)) return false;
                // The source Array includes unused rows. Only populated
                // entries select one of the original element categories.
                // Category5's root <12 condition includes variant zero.
                // Blank Array525 rows have type zero, not category5.
                if (raw_type<1.0 || raw_variant<0.0 ||
                    (raw_variant==0.0 && !(source_category7_events_ && raw_type==5.0)))continue;
                if (raw_type>255.0 || raw_variant>255.0 ||
                    raw_extra<0.0 || raw_extra>255.0) continue;
                source_location_proposals_.push_back({
                    static_cast<std::size_t>(y)*grid_.width()+x,
                    static_cast<std::uint8_t>(raw_type),
                    static_cast<std::uint8_t>(raw_variant),
                    static_cast<std::uint8_t>(raw_extra),
                    WorldPoint{static_cast<float>(raw_x),
                               static_cast<float>(raw_y)}, element_state});
            }
            // Do not execute create_map_element / terrain random draws
            // while generate_mapgen_toelements is still proposing locations.
            // Root startup calls the crash, bunker, radiation and car
            // functions before Reload_locations_start.
        }
    }

    for (const auto& spawn : runtime.spawns()) {
        const std::uint16_t layer =
            find_layer_index_by_name(layout_index, spawn.layer.c_str());
        if (layer == 0xffff) return false;
        const WorldPoint position{static_cast<float>(spawn.x),
                                  static_cast<float>(spawn.y)};
        if (!bounds_.contains(position)) continue;

        const auto* object = stage1::find_object(spawn.object);
        // Construct SetFrame selects a different original atlas rectangle
        // whose dimensions and hotspot can differ from the first image.
        // Preserve explicit SetSize overrides before falling back to the
        // source frame dimensions, then the original Sprite defaults.
        const auto* frame=stage1::source_building_frame_geometry(
            spawn.object,0,static_cast<std::uint32_t>(
                std::max(0,spawn.frame)));
        float object_width = static_cast<float>(spawn.width);
        float object_height = static_cast<float>(spawn.height);
        if (object_width <= 0.0f && frame) object_width = frame->width;
        if (object_height <= 0.0f && frame) object_height = frame->height;
        if (object_width <= 0.0f && object) object_width = object->width;
        if (object_height <= 0.0f && object) object_height = object->height;
        if (object_width <= 0.0f || object_height <= 0.0f) {
            for (const auto& instance : stage1::kInstances) {
                if (instance.object != spawn.object ||
                    instance.w <= 0.0f || instance.h <= 0.0f) continue;
                if (object_width <= 0.0f) object_width = instance.w;
                if (object_height <= 0.0f) object_height = instance.h;
                break;
            }
        }

        const auto runtime_id = (std::uint64_t{1} << 63) |
            (static_cast<std::uint64_t>(placements_.size()) + 1);
        placements_.push_back({
            layer, spawn.object, spawn.source_action_uid, position.x, position.y, 0.0f,
            object_width, object_height,
            static_cast<float>(spawn.angle),
            static_cast<float>(spawn.opacity), 1.0f,
            frame ? frame->origin_x :
                (object ? object->origin_x : 0.0f),
            frame ? frame->origin_y :
                (object ? object->origin_y : 0.0f), 0,
            static_cast<std::uint32_t>(std::max(0, spawn.frame))
        });
        auto& placed = placements_.back();
        placed.runtime_uid = runtime_id;
        placed.instance_id = static_cast<std::uint64_t>(placements_.size());
        if (spawn.object == 216) {
            // Preserve the decoded location marker instance state. var2 is
            // the marker kind (0 ordinary, 1 bandit, 7 airfield guard) and
            // var3 is the source one-shot guard flag. source_variable_0
            // stays 0 as the native consume state until Spawn_NPC uses it.
            const auto copy_variable = [&](std::size_t slot,
                                           std::uint64_t& out) {
                const double v = spawn.instance_variables[slot].as_number();
                if (std::isfinite(v) && v >= 0.0 &&
                    v <= 4294967295.0 && std::floor(v) == v)
                    out = static_cast<std::uint64_t>(v);
            };
            copy_variable(2, placed.source_variable_2);
            copy_variable(3, placed.source_variable_3);
        }
        // Construct Sprite Set Instance Variable command 88 is executed
        // by the source location runtime. Only expose original loot
        // category 15 when the original object 218 has received it.
        if (spawn.object == 218) {
            const double c = spawn.instance_variables[0].as_number();
            if (std::isfinite(c) && c >= 1.0 && c <= 65535.0 &&
                std::floor(c) == c)
                {
                    // Preserve the original Sprite218 variable as well as
                    // the native category index. Otherwise the location
                    // loader's source SetInstanceVariable has no matching
                    // per-instance state after creating this marker.
                    placed.source_variable_0 = static_cast<std::uint64_t>(c);
                    placed.source_loot_category =
                        static_cast<std::uint16_t>(c);
                }
        }
        WorldFeatureKind kind{};
        if (const auto* source_layer = stage1::find_layer(layout_index, layer);
            source_layer && classify_source_layer(source_layer->name, kind)) {
            features_.push_back({
                kind, position, spawn.source_action_uid, spawn.object, layer, spawn.object,
                object_width, object_height,
                static_cast<float>(spawn.angle), 0
            });
        }
        ++added;
    }
    source_location_spawn_count_ = added;
    return true;
}

// Unity 3.0.2 StaticMap: the baked chernarus64 map replaces procedural
// location proposals and ground tiles. Places are keyed "col,row" and each
// element position is relative to its cell centre (hotspot + 500,500).
// Unity 3.0.2 static chernarus64 is loaded per active location instead of
// expanding all 48,826 in-bounds baked elements at startup. This phase only
// validates the decoded grid and baked map; materialize_source_locations
// loads the locations around the static start cell.
bool WorldSystem::generate_static_map_proposals(std::uint8_t level) {
    (void)level;
    if (!initialized_ || grid_.width() != 64 || grid_.height() != 64 ||
        map_markers_.size() != 64u * 64u) return false;
    const auto* world = unity_302_map_chernarus64();
    return world && world->size == 64 && world->place_count != 0;
}

bool WorldSystem::materialize_source_locations() {
    if(!initialized_ || !generation_is_map_ || map_markers_.empty())
        return false;
    if(source_static_lazy_) return initialize_static_map_locations();
    // The native world is currently resident, rather than browser
    // distance-streamed. Preserve the source startup function order
    // nevertheless: all proposal and site-selection RNG has run before
    // the first location is materialized.
    std::size_t next=0;
    const bool static_map =
        source_map_options_.map_static == kSourceMapStaticChernarus64;
    if(source_active_location_events_)source_ground_patches_.resize(map_markers_.size());
    for(std::size_t marker=0;marker<map_markers_.size();++marker){
        while(next<source_location_proposals_.size() &&
              source_location_proposals_[next].marker_index==marker){
            const auto& p=source_location_proposals_[next++];
            const auto first=placements_.size();
            (void)expand_map_element(p.type,p.variant,p.extra,p.position,p.state);
            for(std::size_t i=first;i<placements_.size();++i)
                placements_[i].source_reload_marker=marker+1;
        }
        if(!static_map && !add_source_secret_cache_placements(marker))return false;
        if(!static_map && !source_active_location_events_ &&
           !build_source_location_terrain(marker))return false;
    }
    if(next!=source_location_proposals_.size())return false;
    source_location_proposals_.clear();
    return true;
}

std::size_t WorldSystem::placement_index_by_runtime_uid(
    std::uint64_t uid) const noexcept {
    if(uid==0) return placements_.size();
    if((uid&(kRuntimeUidGenerated|kRuntimeUidStaticMap|kRuntimeUidDynamic))==
       kRuntimeUidGenerated){
        const auto slot=uid&~kRuntimeUidGenerated;
        if(slot>0 && slot<=placements_.size() &&
           placements_[static_cast<std::size_t>(slot-1)].runtime_uid==uid)
            return static_cast<std::size_t>(slot-1);
    }
    for(std::size_t i=0;i<placements_.size();++i)
        if(placements_[i].runtime_uid==uid) return i;
    return placements_.size();
}

void WorldSystem::apply_sprite_state(
    WorldPlacement& placement, const WorldSpriteState& state) noexcept {
    apply_source_building_frame_geometry(
        placement,state.animation,state.frame);
    placement.source_animation=state.animation;
    placement.source_frame=state.frame;
    placement.opacity=state.opacity;
    placement.source_initial_loot_consumed=state.source_initial_loot_consumed;
    placement.source_pump_fraction=state.source_pump_fraction;
    if(state.layer!=0xffff) placement.layer=state.layer;
    if(state.source_variable_0!=~std::uint64_t{0})
        placement.source_variable_0=state.source_variable_0;
    if(placement.object==world_source::kSourceBunkerLootbox){
        placement.source_variable_1=
            placement.source_frame==world_source::kSourceBunkerLootboxOpenedFrame?1u:0u;
        placement.source_bunker_fade_initial_opacity=1.0f;
        placement.source_bunker_fade_elapsed=
            placement.source_variable_1 && placement.opacity<1.0f
                ?world_source::kSourceBunkerBoxFadeWait+
                    (1.0f-placement.opacity)*world_source::kSourceBunkerBoxFadeOut
                :0.0f;
    }
}

bool WorldSystem::initialize_static_map_locations() {
    if(!initialized_ || !source_static_lazy_ ||
       grid_.width()!=64 || grid_.height()!=64 ||
       map_markers_.size()!=64u*64u || !source_start_ready_) return false;
    source_static_pending_states_.clear();
    source_static_next_dynamic_uid_=1;
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_pond_patches_.clear();
    feature_reload_markers_.assign(features_.size(),0);
    select_source_active_locations(source_start_position_,2800.0f);
    for(std::size_t marker=0;marker<map_markers_.size();++marker){
        if(!source_active_locations_[marker]) continue;
        if(!load_static_map_marker(marker,false)) return false;
    }
    rebuild_static_ground_patches();
    return true;
}

bool WorldSystem::load_static_map_marker(std::size_t marker_index,
                                         bool record_baseline) {
    if(!initialized_ || !source_static_lazy_ ||
       marker_index>=map_markers_.size()) return false;
    const auto* world=unity_302_map_chernarus64();
    if(!world) return false;
    const auto& marker=map_markers_[marker_index];
    const auto* place=unity_302_map_find_place(*world,marker.cell_x,marker.cell_y);
    if(!place) return true;
    const auto hotspot=world_source::mapgen_hotspot(marker.cell_x,marker.cell_y);
    const WorldPoint base{hotspot.x+500.0f,hotspot.y+500.0f};
    const std::size_t first_placement=placements_.size();
    const std::size_t first_feature=features_.size();
    const auto* elements=unity_302_map_place_elements(*world,*place);
    if(elements){
        for(std::uint32_t i=0;i<place->element_count;++i){
            const auto& element=elements[i];
            if(element.var1==0) continue;
            const WorldPoint position{
                base.x+static_cast<float>(element.x),
                base.y+static_cast<float>(element.y)};
            if(!bounds_.contains(position)) continue;
            (void)expand_map_element(element.var1,element.var2,
                element.var6,position,static_cast<double>(element.var3));
        }
    }
    if(!create_source_door_companions(first_placement)) return false;
    if(feature_reload_markers_.size()==first_feature){
        while(feature_reload_markers_.size()<features_.size())
            feature_reload_markers_.push_back(
                static_cast<std::uint16_t>(marker_index+1));
    }
    const std::size_t added=placements_.size()-first_placement;
    if(added==0) return true;
    if(static_cast<std::uint64_t>(added)>kStaticLocationUidLocalMask)
        return false;
    std::unordered_map<std::uint64_t,std::uint64_t> remap;
    remap.reserve(added*2);
    for(std::size_t j=0;j<added;++j){
        const std::uint64_t old=placements_[first_placement+j].runtime_uid;
        if(old==0) continue;
        const std::uint64_t fresh=kRuntimeUidGenerated|kRuntimeUidStaticMap|
            (static_cast<std::uint64_t>(marker_index+1)<<kStaticLocationUidLocalBits)|
            (static_cast<std::uint64_t>(j)+1);
        remap.emplace(old,fresh);
    }
    const auto mapped=[&](std::uint64_t value)->std::uint64_t{
        const auto it=remap.find(value);
        return it==remap.end()?value:it->second;
    };
    for(std::size_t j=0;j<added;++j){
        const std::size_t index=first_placement+j;
        auto& p=placements_[index];
        p.runtime_uid=kRuntimeUidGenerated|kRuntimeUidStaticMap|
            (static_cast<std::uint64_t>(marker_index+1)<<kStaticLocationUidLocalBits)|
            (static_cast<std::uint64_t>(j)+1);
        p.instance_id=static_cast<std::uint64_t>(index+1);
        p.linked_runtime_uid=mapped(p.linked_runtime_uid);
        p.parent_runtime_uid=mapped(p.parent_runtime_uid);
        p.house_base_runtime_uid=mapped(p.house_base_runtime_uid);
        p.source_variable_0=mapped(p.source_variable_0);
        p.source_variable_1=mapped(p.source_variable_1);
        p.source_variable_2=mapped(p.source_variable_2);
        p.source_variable_3=mapped(p.source_variable_3);
        p.source_variable_5=mapped(p.source_variable_5);
        p.source_reload_marker=marker_index+1;
        if(record_baseline)
            original_sprite_states_.push_back(sprite_state_from_placement(p));
    }
    for(std::size_t j=0;j<added;++j){
        auto& p=placements_[first_placement+j];
        const auto it=source_static_pending_states_.find(p.runtime_uid);
        if(it==source_static_pending_states_.end()) continue;
        if(it->second.object==p.object){
            apply_sprite_state(p,it->second);
            if(p.source_initial_loot_consumed &&
               !p.source_initial_loot_trigger && !p.source_secret_house_drop)
                p.source_initial_loot_consumed=false;
        }
        source_static_pending_states_.erase(it);
    }
    return true;
}

void WorldSystem::rebuild_static_ground_patches() {
    source_ground_patches_.clear();
    const auto* world=unity_302_map_chernarus64();
    if(!world) return;
    for(std::size_t marker_index=0;marker_index<map_markers_.size();++marker_index){
        if(marker_index>=source_active_locations_.size() ||
           !source_active_locations_[marker_index]) continue;
        const auto& marker=map_markers_[marker_index];
        const auto* place=unity_302_map_find_place(*world,marker.cell_x,marker.cell_y);
        if(!place) continue;
        const auto* tiles=unity_302_map_place_tiles(*world,*place);
        if(!tiles || place->tile_count==0) continue;
        WorldGroundPatch ground{};
        ground.marker_index=marker_index;
        ground.source_object=1066;
        ground.offset_x=0;
        ground.offset_y=0;
        ground.cells.fill(-1);
        for(std::uint32_t i=0;i<place->tile_count;++i){
            const auto& tile=tiles[i];
            if(tile.family!=1066) continue;
            const int tx=(static_cast<int>(tile.x)+470)/60;
            const int ty=(static_cast<int>(tile.y)+470)/60;
            if((static_cast<int>(tile.x)+470)%60!=0 ||
               (static_cast<int>(tile.y)+470)%60!=0 ||
               tx<0 || ty<0 || tx>=17 || ty>=17) continue;
            ground.cells[static_cast<std::size_t>(ty)*17u+
                         static_cast<std::size_t>(tx)]=
                static_cast<std::int16_t>(tile.value);
        }
        source_ground_patches_.push_back(ground);
    }
}

bool WorldSystem::refresh_static_map_locations() {
    if(!source_static_lazy_ || !generation_complete() ||
       original_sprite_states_.size()!=placements_.size()) return false;
    std::vector<WorldPlacement> kept_placements;
    std::vector<WorldSpriteState> kept_states;
    kept_placements.reserve(placements_.size());
    kept_states.reserve(placements_.size());
    for(std::size_t i=0;i<placements_.size();++i){
        const auto& p=placements_[i];
        const std::size_t marker=p.source_reload_marker;
        const bool keep=marker==0 ||
            (marker<=source_active_locations_.size() &&
             source_active_locations_[marker-1]!=0);
        if(keep){
            kept_placements.push_back(p);
            kept_states.push_back(original_sprite_states_[i]);
            continue;
        }
        const auto& base=original_sprite_states_[i];
        if(!sprite_state_matches_baseline(p,base))
            source_static_pending_states_[p.runtime_uid]=
                sprite_state_from_placement(p);
    }
    std::vector<WorldFeature> kept_features;
    std::vector<std::uint16_t> kept_tags;
    if(feature_reload_markers_.size()==features_.size()){
        kept_features.reserve(features_.size());
        kept_tags.reserve(features_.size());
        for(std::size_t i=0;i<features_.size();++i){
            const std::size_t marker=feature_reload_markers_[i];
            if(marker!=0 &&
               (marker>source_active_locations_.size() ||
                !source_active_locations_[marker-1])) continue;
            kept_features.push_back(features_[i]);
            kept_tags.push_back(feature_reload_markers_[i]);
        }
    }else{
        kept_features=features_;
        kept_tags=feature_reload_markers_;
    }
    placements_.swap(kept_placements);
    original_sprite_states_.swap(kept_states);
    features_.swap(kept_features);
    feature_reload_markers_.swap(kept_tags);
    std::vector<std::uint8_t> loaded(map_markers_.size(),0);
    for(const auto& p:placements_){
        if(p.source_reload_marker>0 &&
           p.source_reload_marker<=loaded.size())
            loaded[p.source_reload_marker-1]=1;
    }
    for(std::size_t marker=0;marker<map_markers_.size();++marker){
        if(!source_active_locations_[marker] || loaded[marker]) continue;
        if(!load_static_map_marker(marker,true)) return false;
    }
    rebuild_static_ground_patches();
    return true;
}

std::size_t WorldSystem::append_source_build_placement(
    float x,float y,std::uint8_t bear_pi,std::uint64_t uid) {
    if(!generation_complete() || !generation_is_map_ ||
       !bounds_.contains({x,y}) || bear_pi>3 ||
       original_sprite_states_.size()!=placements_.size() ||
       placements_.size()>=100000 || uid==0) return placements_.size();
    const auto* map=stage1::find_layout("Map");
    if(!map) return placements_.size();
    const auto layout_index=static_cast<std::uint16_t>(map-stage1::kLayoutTable);
    const auto layer=find_layer_index_by_name(layout_index,"items_on_ground");
    if(layer==0xffff) return placements_.size();
    const bool wire=bear_pi>=2, vertical=bear_pi==3;
    const std::uint16_t object=wire?572:world_source::kFurnitureBed;
    const auto frames=stage1::animations_for_object(object);
    if(!frames.data || frames.size==0 || frames.data[0].frames<2)
        return placements_.size();
    placements_.push_back({layer,object,0,
        x,y,0.0f,wire?(vertical?14.0f:65.0f):37.0f,
        wire?(vertical?57.0f:11.0f):21.0f,0.0f,1.0f,1.0f,
        wire&&!vertical?33.f/65.f:0.5f,
        wire?(vertical?31.f/57.f:6.f/11.f):0.5f,0,vertical?1u:0u});
    const std::size_t index=placements_.size()-1;
    auto& p=placements_[index];
    p.runtime_uid=uid;
    p.instance_id=placements_.size();
    p.source_variable_0=bear_pi;
    p.source_constructed_bed=true;
    original_sprite_states_.push_back(
        {uid,p.object,0,p.source_frame,1.0f,p.layer,bear_pi});
    return index;
}

std::size_t WorldSystem::append_source_flag_pole(
    float x,float y,std::uint64_t uid) {
    if(!generation_complete() || !generation_is_map_ ||
       !bounds_.contains({x,y}) ||
       original_sprite_states_.size()!=placements_.size() ||
       placements_.size()>=100000 || uid==0) return placements_.size();
    const auto* map=stage1::find_layout("Map");
    if(!map) return placements_.size();
    const auto layout_index=static_cast<std::uint16_t>(
        map-stage1::kLayoutTable);
    const auto layer=find_layer_index_by_name(
        layout_index,world_source::kSourceFlagPoleLayer);
    if(layer==0xffff) return placements_.size();
    if(!source_animation_frame_valid(
           world_source::kSourceFlagPoleObject,0u,0u) ||
       !source_animation_frame_valid(
           world_source::kSourceFlagPoleObject,1u,0u)) return placements_.size();
    placements_.push_back({layer,world_source::kSourceFlagPoleObject,0,
        x,y,0.0f,world_source::kSourceFlagPoleWidth,
        world_source::kSourceFlagPoleHeight,0.0f,1.0f,1.0f,
        world_source::kSourceFlagPoleOriginX,
        world_source::kSourceFlagPoleOriginY,0,0u});
    const std::size_t index=placements_.size()-1;
    auto& p=placements_[index];
    p.runtime_uid=uid;
    p.instance_id=placements_.size();
    p.source_variable_0=0;
    p.source_variable_1=0;
    p.source_variable_2=0;
    p.source_variable_3=0;
    p.source_variable_4=0;
    p.source_constructed_flag_pole=true;
    original_sprite_states_.push_back({uid,p.object,0,0,1.0f,layer,0});
    return index;
}

std::size_t WorldSystem::append_source_gate(
    float x,float y,std::uint64_t uid,std::uint8_t animation,
    bool window,std::int8_t window_side) {
    if(!generation_complete() || !generation_is_map_ ||
       !bounds_.contains({x,y}) ||
       !source_animation_frame_valid(world_source::kSourceGateObject,
           animation,0u) || animation>=world_source::kSourceGateAnimationCount ||
       window_side<-2 || window_side>2 || (window_side==0 && window) ||
       original_sprite_states_.size()!=placements_.size() ||
       placements_.size()>=100000 || uid==0) return placements_.size();
    const auto* map=stage1::find_layout("Map");
    if(!map) return placements_.size();
    const auto layout_index=static_cast<std::uint16_t>(
        map-stage1::kLayoutTable);
    const auto layer=find_layer_index_by_name(
        layout_index,world_source::kSourceGateLayer);
    if(layer==0xffff) return placements_.size();
    const auto geometry=world_source::source_gate_frame_geometry(animation,0u);
    placements_.push_back({layer,world_source::kSourceGateObject,0,
        x,y,0.0f,geometry.width,geometry.height,0.0f,1.0f,1.0f,
        geometry.origin_x,geometry.origin_y,0,0u});
    const std::size_t index=placements_.size()-1;
    auto& p=placements_[index];
    p.runtime_uid=uid;
    p.instance_id=placements_.size();
    p.source_animation=animation;
    p.source_frame=0u;
    p.source_variable_0=0;
    p.source_variable_1=0;
    p.source_variable_2=0;
    p.source_variable_3=0;
    p.source_variable_4=window?1u:0u;
    p.source_variable_5=window_side<0
        ? (std::uint64_t{0x100u}+static_cast<std::uint64_t>(window_side))
        : static_cast<std::uint64_t>(window_side);
    p.source_constructed_gate=true;
    original_sprite_states_.push_back({
        uid,p.object,p.source_animation,0u,1.0f,layer,0});
    return index;
}

// Original create_map_location branches for secret-location marker types:
//   type 24: Game_events 771312781706538 -> 348790484192299
//   type 28: Game_events 993549307845473 -> 383604741677199
// The shared action event sets secret_location_spawned=0 and creates the
// cache. Static source placements are added here; source item pools are in
// kSourceSecretCacheDropPools and are not guessed or auto-spawned.
bool WorldSystem::add_source_secret_cache_placements(
    std::size_t marker_index) {
    if(marker_index>=map_markers_.size())return false;
    const auto& marker=map_markers_[marker_index];
    if(marker.marker_type!=24 && marker.marker_type!=28)return true;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto layout_index=static_cast<std::uint16_t>(
        layout-stage1::kLayoutTable);
    const auto ground=find_layer_index_by_name(layout_index,"items_on_ground");
    const auto night=find_layer_index_by_name(layout_index,"night");
    const auto color=find_layer_index_by_name(layout_index,"Color_effect");
    if(ground==0xffff)return false;
    if(marker.marker_type==24 && (night==0xffff || color==0xffff))return false;
    const auto hotspot=world_source::mapgen_hotspot(marker.cell_x,marker.cell_y);
    const auto append=[&](std::uint16_t layer,std::uint16_t object,
        std::uint64_t source_uid,float x,float y,
        std::uint16_t animation=0,
        std::uint32_t frame_index=0)->WorldPlacement* {
        if(layer==0xffff || !bounds_.contains({x,y}))return nullptr;
        const auto* frame=stage1::source_building_frame_geometry(
            object,animation,frame_index);
        const auto* definition=stage1::find_object(object);
        float width=frame?frame->width:(definition?definition->width:0.0f);
        float height=frame?frame->height:(definition?definition->height:0.0f);
        if(width<=0.0f || height<=0.0f){
            for(const auto& instance:stage1::kInstances){
                if(instance.object!=object || instance.w<=0.0f || instance.h<=0.0f)
                    continue;
                if(width<=0.0f)width=instance.w;
                if(height<=0.0f)height=instance.h;
                break;
            }
        }
        const auto runtime_id=(std::uint64_t{1}<<63)|
            (static_cast<std::uint64_t>(placements_.size())+1);
        placements_.push_back({layer,object,source_uid,x,y,0.0f,
            width,height,0.0f,1.0f,1.0f,
            frame?frame->origin_x:(definition?definition->origin_x:0.0f),
            frame?frame->origin_y:(definition?definition->origin_y:0.0f),
            0,frame_index});
        auto& placed=placements_.back();
        placed.source_animation=animation;
        placed.runtime_uid=runtime_id;
        placed.instance_id=static_cast<std::uint64_t>(placements_.size());
        placed.source_reload_marker=marker_index+1;
        return &placed;
    };
    if(marker.marker_type==24){
        // After the root +500 marker shift, Sprite514.x/y is the pre-shift
        // mapgen hotspot plus 500. Object 262 uses that position directly.
        const float x=hotspot.x+500.0f,y=hotspot.y+500.0f;
        if(auto* fire=append(ground,262,534090326285495ULL,x,y)){
            // 262.SetInstanceVariable 0/1 = 1; Timer Burn is 180 seconds.
            fire->source_variable_0=1;
            fire->source_variable_1=1;
        }
        (void)append(night,261,276660344761909ULL,x,y);
        (void)append(color,670,943765556404169ULL,x,y);
        constexpr std::uint64_t crow_actions[]={
            557994241746597ULL,546924234031474ULL,300943314447848ULL,
            468155347947179ULL,656847095720445ULL};
        for(std::size_t i=0;i<5;++i){
            const float cx=x+secret_cache_jitter(marker_index,
                0x100u+static_cast<std::uint64_t>(i));
            const float cy=y+secret_cache_jitter(marker_index,
                0x200u+static_cast<std::uint64_t>(i));
            (void)append(ground,693,crow_actions[i],cx,cy);
        }
    }else{
        // Marker 28: Sprite514 already moved +500. The source creates 796 at
        // (514.x - 500) + 601, (514.y - 500) + 502 on items_on_ground and
        // sets instance variable 0 = 103 (bunker lootbox category).
        if(auto* box=append(ground,796,974695371007282ULL,
                hotspot.x+601.0f,hotspot.y+502.0f)){
            box->source_variable_0=103;
            box->source_variable_1=0;
        }
    }
    return true;
}

// Original generate_helicrashes is called after mapgen_toelements and
// before Reload_locations_start. It selects original Sprite514 markers,
// creates Sprite344/Sprite434, and the selected marker's create_map_location
// child event creates crash artwork, Solid348, and exact loot category
// markers at authored Sprite imagepoints. All structures are rebuildable
// from the same world seed (no guessed extra wrecks or category items).
bool WorldSystem::generate_source_crash_sites() {
    if(!initialized_||!generation_is_map_||map_markers_.empty())
        return false;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto layout_id=static_cast<std::uint16_t>(layout-stage1::kLayoutTable);
    const auto buildings=find_layer_index_by_name(layout_id,"Buildings");
    const auto trees=find_layer_index_by_name(layout_id,"Trees");
    const auto zed=find_layer_index_by_name(layout_id,"zed_resp");
    const auto loot=find_layer_index_by_name(layout_id,"LOOT_respawn");
    if(buildings==0xffff||trees==0xffff||zed==0xffff||loot==0xffff)
        return false;
    const auto make=[&](const world_source::CrashSpriteGeometry& spec,
        std::uint16_t layer,std::uint64_t action_uid,float x,float y,
        std::uint64_t parent_uid=0)->std::size_t {
        const auto index=placements_.size();
        placements_.push_back({layer,spec.object,action_uid,x,y,0.0f,
            spec.width,spec.height,0.0f,1.0f,1.0f,
            spec.origin_x,spec.origin_y,0,spec.frame});
        auto& instance=placements_.back();
        instance.runtime_uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(index+1);
        instance.instance_id=index+1;
        instance.parent_runtime_uid=parent_uid;
        return index;
    };
    const auto point_position=[](const WorldPlacement& parent,
        world_source::CrashImagePoint point)->WorldPoint {
        return {parent.x+(point.x-parent.origin_x)*parent.width,
                parent.y+(point.y-parent.origin_y)*parent.height};
    };
    std::vector<bool> chosen(map_markers_.size(),false);
    const auto choose_site=[&](int first,int last,
        std::initializer_list<std::uint16_t> types)->std::size_t {
        std::vector<std::size_t> eligible;
        for(std::size_t i=0;i<map_markers_.size();++i){
            const auto& m=map_markers_[i];
            if(m.cell_y<first||m.cell_y>last||(!source_exact_crash_selection_ && chosen[i]))continue;
            if(std::find(types.begin(),types.end(),m.marker_type)==
               types.end())continue;
            eligible.push_back(i);
        }
        if(eligible.empty())return map_markers_.size();
        if(source_exact_crash_selection_)
            return world_source::source_pick_unused_crash_marker(eligible,chosen,rng_);
        const auto picked=eligible[source_floor_random_bounded(
            rng_,static_cast<std::uint32_t>(eligible.size()))];
        chosen[picked]=true; // Original Sprite514.var9 = 1
        return picked;
    };
    const auto spawn_markers=[&](const WorldPlacement& art,
        std::uint16_t category,
        const world_source::CrashImagePoint (&points)[3],
        const std::uint64_t (&action_uids)[3]) {
        for(std::size_t n=0;n<3;++n){
            const auto pos=point_position(art,points[n]);
            const auto idx=make(world_source::kCrashLoot,loot,
                action_uids[n],pos.x,pos.y,art.runtime_uid);
            auto& marker=placements_[idx];
            marker.image_point=points[n].index;
            marker.linked_runtime_uid=art.runtime_uid;
            marker.source_variable_0=category;
            marker.source_loot_category=category;
            // Root immediately calls Trigger_spawn(218.UID) after every
            // SetInstanceVariable(0,15/18), in this exact action order.
            marker.source_initial_loot_trigger=true;
        }
    };
    const int crash_first_last = source_map_rules_.map_left_end > 15
        ? source_map_rules_.map_left_end : 15;
    const int crash_second_first = source_map_rules_.map_left_end > 15
        ? source_map_rules_.map_right_start : 17;
    const int crash_second_last = source_map_rules_.map_left_end > 15
        ? std::min<int>(static_cast<int>(grid_.height()) - 1,
                        crash_second_first + 32)
        : 32;
    for(int half=0;half<(generation_level_>=4?2:1);++half){
        const int first=half==0?0:crash_second_first;
        const int last=half==0?crash_first_last:crash_second_last;
        const auto heli_quota=world_source::source_helicrash_quota(
            generation_level_);
        const auto hammer_quota=world_source::source_hammercrash_quota(
            generation_level_);
        for(int n=0;n<heli_quota;++n){
            const auto i=choose_site(first,last,{1,2,8,10,52});
            if(i==map_markers_.size())break;
            const auto& marker=map_markers_[i];
            const auto hotspot=world_source::mapgen_hotspot(
                marker.cell_x,marker.cell_y);
            // Root Spawn at Sprite514 imagepoint 0, then action 629217245088326
            // adds (+500,+500) BEFORE the startup marker shift. Art and
            // loot are later spawned from the anchor, not the old marker.
            const float offset=legacy_crash_coordinates_?-500.0f:500.0f;
            const float x=hotspot.x+offset,y=hotspot.y+offset;
            const auto anchor=make(world_source::kHeliAnchor,buildings,
                667245097137285ULL,x,y);
            auto& point=placements_[anchor];
            point.source_variable_0=1; // 344.var0 after first site reload
            // Original 344.var1 stores the selected 514 runtime UID.
            // Native Mapgen514 is represented by the deterministic
            // WorldMapMarker index, not a visible fake Sprite514.
            point.source_variable_1=static_cast<std::uint64_t>(i+1);
            const auto parent_uid=point.runtime_uid;
            const auto visual_uid=marker.marker_type==52
                ?453361015394042ULL
                :marker.marker_type==2||marker.marker_type==8
                    ?416326667732045ULL:439357571825697ULL;
            const auto model_idx=make(world_source::kHeliCrash,buildings,
                visual_uid,x,y,parent_uid);
            const auto model=placements_[model_idx];
            const auto solid_idx=make(world_source::kHeliSolid,zed,
                884735663000338ULL,x,y,model.runtime_uid);
            placements_[solid_idx].linked_runtime_uid=model.runtime_uid;
            placements_[model_idx].linked_runtime_uid=
                placements_[solid_idx].runtime_uid;
            const auto counter=make(world_source::kHeliCounter,zed,
                757293486782645ULL,x,y,model.runtime_uid);
            placements_[counter].width=300.0f;
            placements_[counter].height=300.0f;
            constexpr std::uint64_t loot_uids[]={
                239697520904115ULL,873380527087600ULL,
                571157701650261ULL};
            spawn_markers(model,15,world_source::kHeliLootPoints,
                loot_uids);
            const auto npc=make(world_source::kCrashZed,zed,
                567620764434094ULL,x+100.0f,y,parent_uid);
            // Object216 is an original special zombie spawn point.
            // Keep it in the world source spawn index as long as it is in
            // the Map bounds, without manufacturing extra zombies.
            if(bounds_.contains({x+100.0f,y}))
                features_.push_back({WorldFeatureKind::SpawnPoint,
                    {x+100.0f,y},567620764434094ULL,216,zed,216,
                    placements_[npc].width,placements_[npc].height,0.0f,0});
            if(source_active_location_events_)
                for(std::size_t j=model_idx;j<placements_.size();++j)
                    placements_[j].source_reload_marker=i+1;
        }
        for(int n=0;n<hammer_quota;++n){
            const auto i=choose_site(first,last,{5,15,13});
            if(i==map_markers_.size())break;
            const auto& marker=map_markers_[i];
            const auto hotspot=world_source::mapgen_hotspot(
                marker.cell_x,marker.cell_y);
            // Actions 525441183319823 / 207285229110160 add (+500,+600).
            const float sign=legacy_crash_coordinates_?-1.0f:1.0f;
            const float x=hotspot.x+sign*500.0f,y=hotspot.y+sign*600.0f;
            const auto anchor=make(world_source::kHammerAnchor,buildings,
                marker.marker_type==13?770992642019829ULL:
                    515255034690416ULL,x,y);
            auto& point=placements_[anchor];
            point.source_variable_0=1;
            // Original 434.var2 remembers 514.UID; link as the native
            // parent marker index, not as an unrelated object variable.
            point.house_base_runtime_uid=static_cast<std::uint64_t>(i+1);
            const auto parent_uid=point.runtime_uid;
            const bool fallen=marker.marker_type==13;
            const auto& frame=fallen
                ?world_source::kHammerCrashFallen
                :world_source::kHammerCrashStanding;
            const auto model_idx=make(frame,trees,
                fallen?832344210313130ULL:672392095922871ULL,
                x,y,parent_uid);
            const auto model=placements_[model_idx];
            const auto counter=make(world_source::kHammerCounter,zed,
                525953418179817ULL,x,y,model.runtime_uid);
            placements_[counter].width=300.0f;
            placements_[counter].height=300.0f;
            constexpr std::uint64_t loot_uids[]={
                629751421654089ULL,370030648544993ULL,
                200882605382924ULL};
            if(fallen)
                spawn_markers(model,18,
                    world_source::kHammerFallenLootPoints,loot_uids);
            else
                spawn_markers(model,18,
                    world_source::kHammerStandingLootPoints,loot_uids);
            const auto& wall=fallen?
                world_source::kHammerFallenWallPoints:
                world_source::kHammerStandingWallPoints;
            const auto start=point_position(model,wall[0]);
            const auto end=point_position(model,wall[1]);
            const auto wall_index=make(world_source::kHammerSolid,zed,
                812180985531328ULL,start.x,start.y,model.runtime_uid);
            auto& obstacle=placements_[wall_index];
            // Original Solid348 SetSize is the difference of named
            // Sprite441 ImagePoint("w2") and ImagePoint("w1").
            obstacle.width=end.x-start.x;
            obstacle.height=end.y-start.y;
            obstacle.linked_runtime_uid=model.runtime_uid;
            obstacle.source_variable_0=model.runtime_uid;
            placements_[model_idx].linked_runtime_uid=obstacle.runtime_uid;
            if(source_active_location_events_)
                for(std::size_t j=model_idx;j<placements_.size();++j)
                    placements_[j].source_reload_marker=i+1;
        }
    }
    return true;
}

// Root function generate_bunker_entrance (659670773379791).
// The bunker interior JSON is separate; it cannot replace this surface
// marker selection. Exclude Mapgen.var9 already set by crash selection.
bool WorldSystem::generate_source_bunker_entrances() {
    if (legacy_site_generation_ || generation_level_==0) return true;
    if (!initialized_ || !generation_is_map_ || map_markers_.empty()) return false;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto layer=find_layer_index_by_name(
        static_cast<std::uint16_t>(layout-stage1::kLayoutTable),"items_on_ground");
    if(layer==0xffff)return false;
    std::vector<bool> crash_used(map_markers_.size(),false);
    for(const auto& p:placements_){
        std::uint64_t marker=0;
        if(p.object==344 && p.source_uid==667245097137285ULL)
            marker=p.source_variable_1;
        if(p.object==434 && (p.source_uid==770992642019829ULL ||
                             p.source_uid==515255034690416ULL))
            marker=p.house_base_runtime_uid;
        if(marker>0 && marker<=crash_used.size())crash_used[marker-1]=true;
    }
    const auto spawn=[&](int lo,int hi,bool second){
        std::vector<std::size_t> eligible;
        for(std::size_t i=0;i<map_markers_.size();++i){
            const auto& m=map_markers_[i];
            if(crash_used[i] || m.cell_y<lo || m.cell_y>hi)continue;
            if(m.marker_type==1 || m.marker_type==10 ||
               m.marker_type==2 || m.marker_type==8)
                eligible.push_back(i);
        }
        if(eligible.empty())return; // Construct PickRandom has no selected instance.
        const auto i=eligible[source_floor_random_bounded(
            rng_,static_cast<std::uint32_t>(eligible.size()))];
        const auto& m=map_markers_[i];
        const auto h=world_source::mapgen_hotspot(m.cell_x,m.cell_y);
        // Source frame0/frame2: 150x94, centered hotspot; action
        // 741102546443797 moves Sprite785 +500,+500.
        placements_.push_back({layer,785,644090747484030ULL,
            h.x+500.0f,h.y+500.0f,0.0f,150.0f,94.0f,
            0.0f,1.0f,1.0f,0.5f,0.5f,0,
            second?2u:0u});
        auto& p=placements_.back();
        p.instance_id=placements_.size();
        p.runtime_uid=(std::uint64_t{1}<<63)|p.instance_id;
        p.source_variable_1=1; // original Map layout Sprite785 defaults
        p.source_variable_2=second?1:0; // action 189279164815981
        p.source_map_marker_index=i+1;
    };
    // Root 367378369903919: Sprite514.var1 <= 15 (opcode 3), so row 15
    // is eligible in the first half just like the second half's >= 17.
    spawn(0, source_map_rules_.map_left_end, false);
    if(generation_level_>=4)
        spawn(source_map_rules_.map_right_start,
              source_map_rules_.map_right_start + 15, true);
    return true;
}

// Root function "wuranqu" (UID316200290612230) follows
// generate_helicrashes and generate_bunker_entrance, BEFORE road vehicles.
// It spawns original Sprite1126 "duqu" zones on visible Rain layer44.
// Sprite514.var0 *= 1000 temporarily excludes a picked marker from later
// PickRandom calls. The final source event divides the marker by 1000.
// Keep original marker types unchanged after this function, including
// the minimap already generated BEFORE this source function.
bool WorldSystem::generate_source_radiation_sites(){
    if(!initialized_ || !generation_is_map_ || map_markers_.empty())
        return false;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto layout_index=static_cast<std::uint16_t>(
        layout-stage1::kLayoutTable);
    const auto rain=find_layer_index_by_name(layout_index,"Rain");
    if(rain==0xffff)return false;
    const auto spawn=[&](std::size_t marker_index,
                         std::uint64_t action_uid) {
        const auto& marker=map_markers_[marker_index];
        const auto point=world_source::mapgen_hotspot(
            marker.cell_x,marker.cell_y);
        const auto placed_index=placements_.size();
        // Original Construct permits an object hotspot just outside the
        // layout: its 2000px radiation art still overlaps the playfield.
        // Never silently discard edge zones by bounds.contains(hotspot).
        placements_.push_back({rain,world_source::kOriginalRadioactiveSprite,
            action_uid,
            point.x+(legacy_site_generation_?-1.0f:1.0f)*world_source::kOriginalRadioactiveOffsetX,
            point.y+(legacy_site_generation_?-1.0f:1.0f)*world_source::kOriginalRadioactiveOffsetY,0.0f,
            world_source::kOriginalRadioactiveWidth,
            world_source::kOriginalRadioactiveHeight,
            0.0f,1.0f,1.0f,
            world_source::kOriginalRadioactiveOriginX,
            world_source::kOriginalRadioactiveOriginY,
            0,world_source::kOriginalRadioactiveFrame});
        auto& zone=placements_.back();
        zone.runtime_uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(placed_index+1);
        zone.instance_id=placed_index+1;
        // Mapgen514 is a transient original source marker, not an
        // invented physical Sprite514. Retain its exact Array index.
        zone.source_variable_0=static_cast<std::uint64_t>(marker_index+1);
    };
    // Root Event849848542281325 picks EACH original military subtype70,
    // independently of the repeated radiation-site selections.
    for(std::size_t i=0;i<map_markers_.size();++i)
        if(map_markers_[i].marker_type==70)
            spawn(i,world_source::kOriginalRadioactiveMilitarySpawnAction);

    std::vector<bool> consumed(map_markers_.size(),false);
    const auto add_source_zone=[&](int min_row,int max_row,int count) {
        for(int repeat=0;repeat<count;++repeat){
            std::vector<std::size_t> eligible;
            for(std::size_t i=0;i<map_markers_.size();++i){
                const auto& marker=map_markers_[i];
                if(consumed[i]||marker.cell_y<min_row||
                   marker.cell_y>max_row||
                   !world_source::original_radioactive_site_type(
                       marker.marker_type))continue;
                eligible.push_back(i);
            }
            // Source System.PickRandom(514) does not create an object if
            // no marker is selected: it must never invent a radiation zone.
            if(eligible.empty())break;
            const auto selected=eligible[source_floor_random_bounded(
                rng_,static_cast<std::uint32_t>(eligible.size()))];
            consumed[selected]=true;
            spawn(selected,world_source::kOriginalRadioactivePickedSpawnAction);
        }
    };
    const int map_kx = std::max(1, static_cast<int>(source_map_rules_.map_kx));
    // Unity 3.0.2 event 389956509163909 adds map_static == "" to every
    // picked radiation branch. Classic map_static is empty; static map skips.
    const bool allow_picked_radiation =
        source_unity_map_static_procedural_allowed(source_map_rules_.map_static);
    if(allow_picked_radiation && generation_level_==3)
        add_source_zone(0, source_map_rules_.map_left_end, 2);
    if(allow_picked_radiation && generation_level_>=4 &&
       (legacy_site_generation_ || generation_perk_dao_!=7)){
        // Unity 3.0.2 event 389956509163909 repeats 3 * map_kx per half and
        // limits rows by map_left_end / map_right_start.
        add_source_zone(0, source_map_rules_.map_left_end, 3 * map_kx);
        add_source_zone(source_map_rules_.map_right_start,
            source_map_rules_.map_right_start + 15, 3 * map_kx);
    }
    // Both source perk_dao==7 branches independently repeat six,
    // without a CurrentLevel condition. Keep earlier picked markers
    // excluded until the original temporary types are restored.
    if(allow_picked_radiation && !legacy_site_generation_ &&
       generation_perk_dao_==7){
        add_source_zone(0, source_map_rules_.map_left_end, 6);
        add_source_zone(source_map_rules_.map_right_start,
            source_map_rules_.map_right_start + 15, 6);
    }
    // Root Game_events 737222181568007 is a separate CurrentLevel >= 4
    // action in wuranqu. t621 is the Map b_exit at source x=17241, so the
    // terminal x is fixed at 17291; y is random(1000,16500) with the
    // Construct upper bound exclusive ([1000,16500)).
    if(generation_level_>=4){
        const auto ground=find_layer_index_by_name(
            layout_index,"items_on_ground");
        if(ground==0xffff)return false;
        const auto placed_index=placements_.size();
        // Unity 3.0.2 event 737222181568007 uses random(1000, 16500 + map_dy).
        const double terminal_max_y = static_cast<double>(
            world_source::source_radiation_terminal_max_y(
                source_map_rules_.map_dy));
        const auto y=static_cast<float>(
            static_cast<double>(world_source::kOriginalRadiationTerminalMinY) +
            source_random_unit(rng_)*(terminal_max_y -
                world_source::kOriginalRadiationTerminalMinY));
        placements_.push_back({ground,
            world_source::kOriginalRadiationTerminalSprite,
            world_source::kOriginalRadiationTerminalSpawnAction,
            world_source::kOriginalRadiationTerminalX,y,0.0f,
            world_source::kOriginalRadiationTerminalWidth,
            world_source::kOriginalRadiationTerminalHeight,
            0.0f,1.0f,1.0f,0.5f,0.5f,0,
            world_source::kOriginalRadiationTerminalFrame});
        auto& terminal=placements_.back();
        terminal.runtime_uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(placed_index+1);
        terminal.instance_id=placed_index+1;
        // Root 891016014652532 marks the level>=4 terminal object as present.
        terminal.source_variable_0=1;
    }
    return true;
}

// Root Car_respawn_uaz/volga/hammer/ka functions (UIDs
// 862359914595848 / 431593263530698 / 992596827703911 /
// 410051924834415) are called AFTER the original crash-site pass.
// These are DIFFERENT from category-6 searchable wrecks. Preserve
// original marker filtering, offsets, angles and visual body frames.
// Driving, fuel and runtime Pin attachments are separate vehicle work.
bool WorldSystem::generate_source_road_vehicles(){
    if(!initialized_||!generation_is_map_||map_markers_.empty())return false;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto layout_index=static_cast<std::uint16_t>(
        layout-stage1::kLayoutTable);
    const auto buildings=find_layer_index_by_name(layout_index,"Buildings");
    if(buildings==0xffff)return false;
    const auto choose=[&](std::initializer_list<std::uint16_t> types,
                          int min_row,int max_row)->std::size_t{
        std::vector<std::size_t> eligible;
        for(std::size_t i=0;i<map_markers_.size();++i){
            const auto& marker=map_markers_[i];
            if(marker.cell_y<min_row||marker.cell_y>max_row)continue;
            if(std::find(types.begin(),types.end(),marker.marker_type)==
               types.end())continue;
            eligible.push_back(i);
        }
        // Source PickRandom(514) with no selected instance creates no car.
        if(eligible.empty())return map_markers_.size();
        return eligible[source_floor_random_bounded(
            rng_,static_cast<std::uint32_t>(eligible.size()))];
    };
    const auto spawn=[&](const world_source::OriginalRoadVehicleFrame& spec,
        std::uint64_t event,float x,float y,float angle,
        std::uint64_t overlay_event) {
        const std::size_t body_index=placements_.size();
        placements_.push_back({buildings,spec.object,event,
            x,y,0.0f,spec.width,spec.height,angle,
            1.0f,1.0f,spec.origin_x,spec.origin_y});
        auto& body=placements_.back();
        body.runtime_uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(body_index+1);
        body.instance_id=body_index+1;
        if(spec.overlay!=0){
            const auto parent_uid=body.runtime_uid;
            const std::size_t overlay_index=placements_.size();
            placements_.push_back({buildings,spec.overlay,
                overlay_event,x,y,0.0f,
                spec.overlay_width,spec.overlay_height,angle,
                1.0f,1.0f,spec.overlay_origin_x,spec.overlay_origin_y});
            auto& overlay=placements_.back();
            overlay.runtime_uid=(std::uint64_t{1}<<63) |
                static_cast<std::uint64_t>(overlay_index+1);
            overlay.instance_id=overlay_index+1;
            overlay.parent_runtime_uid=parent_uid;
            // push_back may reallocate placements_: the previous body
            // reference is invalid. Link by stable index after the spawn.
            placements_[body_index].linked_runtime_uid=overlay.runtime_uid;
        }
    };
    const int vehicle_first_last = source_map_rules_.map_left_end > 15
        ? source_map_rules_.map_left_end : 15;
    const int vehicle_full_last = source_map_rules_.map_left_end > 15
        ? static_cast<int>(grid_.height()) - 1 : 32;
    const auto spawn_road=[&](
        const world_source::OriginalRoadVehicleFrame& spec,
        std::uint64_t vertical_event,
        std::uint64_t horizontal_event,
        std::uint64_t overlay_event){
        const auto index=choose({12,13},0,vehicle_first_last);
        if(index==map_markers_.size())return;
        const auto& m=map_markers_[index];
        const auto pos=world_source::mapgen_hotspot(m.cell_x,m.cell_y);
        // Root System.Create: marker0==12 uses x+100+random(800),
        // y+400+random(200), angle choose(180,0).
        // marker0==13 uses x+400+random(200),
        // y+100+random(800), angle choose(90,270).
        const bool vertical=m.marker_type==12;
        const float x=pos.x+(vertical?100.0f:400.0f)+
            static_cast<float>(source_random_unit(rng_)*
                               (vertical?800.0:200.0));
        const float y=pos.y+(vertical?400.0f:100.0f)+
            static_cast<float>(source_random_unit(rng_)*
                               (vertical?200.0:800.0));
        const float angle=vertical?
            (source_random_bounded(rng_,2)==0?180.0f:0.0f):
            (source_random_bounded(rng_,2)==0?90.0f:270.0f);
        spawn(spec,vertical?vertical_event:horizontal_event,
              x,y,angle,overlay_event);
    };
    spawn_road(world_source::kRoadVehicleUaz,
        117612298080658ULL,812947475463361ULL,
        931809985139153ULL);
    spawn_road(world_source::kRoadVehicleVolga,
        375484843290557ULL,613501860905527ULL,
        262613965798799ULL);
    // Root hammer car function selects an original military marker70
    // only on the first 16 map rows. SetAngle(180) is its final action.
    const auto hammer=choose({70},0,vehicle_first_last);
    if(hammer<map_markers_.size()){
        const auto& m=map_markers_[hammer];
        const auto p=world_source::mapgen_hotspot(m.cell_x,m.cell_y);
        spawn(world_source::kRoadVehicleHammer,
            579079383275854ULL,p.x+874.0f,p.y+855.0f,180.0f,0);
    }
    // Root KA car function selects marker104 (second-half rare site
    // in levels4/5); no first-half predicate appears in this function.
    const auto ka=choose({104},0,vehicle_full_last);
    if(ka<map_markers_.size()){
        const auto& m=map_markers_[ka];
        const auto p=world_source::mapgen_hotspot(m.cell_x,m.cell_y);
        spawn(world_source::kRoadVehicleKa,
            117612298080658ULL,p.x+150.0f,p.y+500.0f,0.0f,0);
    }
    return true;
}

bool WorldSystem::create_source_door_companions(std::size_t first_index) {
    if (!initialized_ || first_index>placements_.size()) return false;
    const auto* layout=stage1::find_layout("Map");
    if(!layout)return false;
    const auto layout_id=static_cast<std::uint16_t>(
        layout-stage1::kLayoutTable);
    const auto buildings=find_layer_index_by_name(layout_id,"Buildings");
    if(buildings==0xffff)return false;
    const std::size_t original_count=placements_.size();
    for(std::size_t i=first_index;i<original_count;++i) {
        // Indexed relookup is required: push_back may reallocate.
        const auto door=placements_[i];
        if(door.object!=349 || door.runtime_uid==0 ||
           door.linked_runtime_uid!=0)continue;
        const auto* point=world_source::source_door_point(
            door.source_animation,door.source_frame);
        if(!point || !(door.width>0.0f) || !(door.height>0.0f))
            continue; // Unsupported animations stay source-verified later.
        // The helper uses the frame-0 Imagepoint 1 that the original
        // close event selects, even for a door initially spawned open.
        (void)point;
        // Original UID link is per-instance, and frame 15 belongs to
        // source Solid object 348, not the door sprite sheet 349.
        const auto runtime_id=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(placements_.size()+1);
        placements_.push_back({
            buildings,world_source::door_solid348::kObject,0,
            door.x,door.y,0.0f,
            world_source::door_solid348::kWidth,
            world_source::door_solid348::kHeight,
            door.angle+world_source::door_solid348::kDoorAngleOffsetDegrees,
            door.source_frame==0?1.0f:0.0f,1.0f,
            world_source::door_solid348::kOriginX,
            world_source::door_solid348::kOriginY,
            0,world_source::door_solid348::kClosedFrame
        });
        auto& solid=placements_.back();
        solid.runtime_uid=runtime_id;
        solid.instance_id=static_cast<std::uint64_t>(placements_.size());
        solid.linked_runtime_uid=door.runtime_uid;
        solid.parent_runtime_uid=door.runtime_uid;
        solid.house_base_runtime_uid=door.house_base_runtime_uid;
        solid.source_reload_marker=door.source_reload_marker;
        if(!sync_source_door_solid_placement(door,solid))return false;
        placements_[i].linked_runtime_uid=runtime_id;
        // Original close event 243854400993751 writes
        // 349.SetInstanceVariable(0, 348.UID) after spawning its Solid.
        if(placements_[i].source_frame==0)
            placements_[i].source_variable_0=runtime_id;
    }
    return true;
}

bool WorldSystem::load_source_bunker_spawns(bool map_fs) {
    if (!initialized_) return false;
    std::vector<WorldFeature> replacements;
    replacements.reserve(stage1::kBunkerSpawnSourceCount);
    // Unity 3.0.2 Bunker_generate events use map_b/map_c and map_dy.
    // The old base has no big-map slots, so map_fs is the map_b switch
    // and map_c stays false. Classic origin values are unchanged.
    const float origin_x=items::source_bunker_generate_x(map_fs,false);
    const float origin_y=items::source_bunker_generate_y(
        source_map_rules_.map_dy);
    for (const auto& source : stage1::kBunkerSpawnSource) {
        const WorldPoint pos{origin_x+source.x,origin_y+source.y};
        if (!bounds_.contains(pos)) return false;
        const std::uint32_t source_value =
            (static_cast<std::uint32_t>(source.slot) << 16) | source.weight;
        replacements.push_back({WorldFeatureKind::Bunker,pos,source.uid,source.kind,
                             18,975,0,0,0,source_value});
    }
    features_.reserve(features_.size() + replacements.size());
    features_.erase(std::remove_if(features_.begin(), features_.end(),
        [](const WorldFeature& item) { return item.kind == WorldFeatureKind::Bunker; }),
        features_.end());
    features_.insert(features_.end(), replacements.begin(), replacements.end());
    return true;
}

bool WorldSystem::load_source_bridge_elements() {
    if (!initialized_) return false;
    std::vector<WorldFeature> replacements;
    replacements.reserve(stage1::kBridgeElementSourceCount);
    for (const auto& source : stage1::kBridgeElementSource) {
        const WorldPoint pos{static_cast<float>(source.x),static_cast<float>(source.y)};
        if (!bounds_.contains(pos)) return false;
        const std::uint32_t variant =
            (static_cast<std::uint32_t>(source.family) << 1) | (source.enabled?1u:0u);
        replacements.push_back({WorldFeatureKind::Bridge,pos,source.uid,variant,
                             41,source.object,0,0,0,source.element});
    }
    features_.reserve(features_.size() + replacements.size());
    features_.erase(std::remove_if(features_.begin(), features_.end(),
        [](const WorldFeature& item) { return item.kind == WorldFeatureKind::Bridge; }),
        features_.end());
    features_.insert(features_.end(), replacements.begin(), replacements.end());
    return true;
}

void WorldSystem::reset() noexcept {
    source_special_terrain_={};
    source_bridge_solids_.clear();
    source_layout_is_map_=false;
    grid_.clear();
    map_markers_.clear();
    source_scatter_patches_.clear();
    source_ground_patches_.clear();
    source_location_proposals_.clear();
    source_pond_patches_.clear();
    features_.clear();
    feature_reload_markers_.clear();
    placements_.clear();
    original_sprite_states_.clear();
    source_static_pending_states_.clear();
    source_static_next_dynamic_uid_ = 1;
    source_static_lazy_ = false;
    source_location_spawn_count_ = 0;
    generation_phase_ = 0;
    generation_level_ = 0;
    source_map_rules_ = {};
    legacy_world_generation_ = false;
    legacy_split_roads_ = false;
    legacy_crash_coordinates_ = false;
    legacy_site_generation_ = false;
    source_start_events_ = false;
    source_category3_events_ = false;
    source_category5_events_ = false;
    source_category46_events_ = false;
    source_category7_events_ = false;
    source_exact_crash_selection_ = false;
    source_active_location_events_ = false;
    source_exact_service_quotas_ = false;
    group_service_locations_ = false;
    source_start_ready_ = false;
    source_start_position_ = {};
    clear_source_location_reload();
    generation_perk_dao_ = 0;
    generation_is_map_ = false;
    seed_ = 0;
    initialized_ = false;
}

bool WorldSystem::add_feature(const WorldFeature& f) {
    if (!initialized_ || !bounds_.contains(f.position)) return false;
    const bool track_reload = source_static_lazy_ &&
        feature_reload_markers_.size() == features_.size();
    features_.push_back(f);
    if (track_reload) feature_reload_markers_.push_back(0);
    return true;
}


std::size_t WorldSystem::expand_map_element(std::uint8_t var1, std::uint8_t var2,
                                            std::uint8_t var6, WorldPoint position,
                                            double var3) {
    if (!initialized_ || !bounds_.contains(position)) return 0;
    const auto* layout = stage1::find_layout("Map");
    if (!layout) return 0;
    const auto layout_index = static_cast<std::uint16_t>(layout - stage1::kLayoutTable);

    // Root category4/6 are deterministic action chains, not just Spawn
    // tables. Their compiled records preserve original conditional frames,
    // signed sizing, named/numeric imagepoints, UID links and loot dispatch.
    // The legacy path below remains only for older saved world identities.
    if((source_category46_events_ && (var1==4 || var1==6)) ||
       (source_category7_events_ && var1==7)){
        const unsigned state=var3==0.0?0u:var3==1.0?1u:2u;
        const unsigned subtype=var1==7?0u:std::min<unsigned>(var6,7u);
        const unsigned count=var1==4?48u:17u;
        if(var1!=7 && (var2==0 || var2>count))return 0;
        const unsigned index=var1==7?(48u+17u)*24u+var2*3u+state:
            (var1==6?48u*24u:0u)+(var2-1u)*24u+subtype*3u+state;
        const auto& rule=world_source::kCategory46Cases[index];
        if(rule.category!=var1 || rule.variant!=var2 ||
           rule.subtype!=subtype || rule.state!=state)return 0;
        const auto first=placements_.size();
        for(unsigned j=0;j<rule.count;++j){
            const auto& r=world_source::kCategory46Placements[rule.first+j];
            if(find_layer_index_by_name(layout_index,r.layer)==0xffff)return 0;
        }
        const auto uid=[&](unsigned j){
            return (std::uint64_t{1}<<63)|static_cast<std::uint64_t>(first+j+1);
        };
        const auto value=[&](int encoded)->std::uint64_t{
            return encoded<0?uid(static_cast<unsigned>(-encoded-1)):
                static_cast<std::uint64_t>(encoded);
        };
        std::size_t roots=0;
        for(unsigned j=0;j<rule.count;++j){
            const auto& r=world_source::kCategory46Placements[rule.first+j];
            const auto layer=find_layer_index_by_name(layout_index,r.layer);
            // Preserve primary event and trunk event provenance used by
            // the existing original-source rendering/interaction gates.
            const auto source_uid=(r.parent<0 || r.object==241)?r.event_uid:r.action_uid;
            placements_.push_back({layer,r.object,source_uid,
                position.x+r.x,position.y+r.y,0.0f,r.w,r.h,0.0f,1.0f,
                r.sx,r.ox,r.oy,0,r.frame,r.animation});
            auto& created=placements_.back();
            created.instance_id=placements_.size();
            created.runtime_uid=uid(j);
            created.source_variable_0=value(r.var0);
            created.source_variable_1=value(r.var1);
            created.source_variable_2=value(r.var2);
            created.source_variable_3=value(r.var3);
            created.source_variable_5=value(r.var5);
            created.source_secret_house_drop=var1==7 && var2==35 && r.object==702;
            if(r.object==218){
                created.source_loot_category=static_cast<std::uint16_t>(created.source_variable_0);
                created.source_initial_loot_trigger=r.loot;
            }
            if(r.parent>=0){
                const auto pi=first+static_cast<unsigned>(r.parent);
                auto& parent=placements_[pi];
                created.parent_runtime_uid=parent.runtime_uid;
                created.house_base_runtime_uid=parent.house_base_runtime_uid?
                    parent.house_base_runtime_uid:parent.runtime_uid;
                if(r.object!=349)created.linked_runtime_uid=parent.runtime_uid;
                if(r.object==345 || r.object==348)
                    parent.linked_runtime_uid=created.runtime_uid;
            }else{
                ++roots;
                WorldFeatureKind kind{};
                if(classify_source_layer(r.layer,kind)){
                    const std::uint32_t variant=(static_cast<std::uint32_t>(var1)<<16)|
                        (static_cast<std::uint32_t>(var2)<<8)|var6;
                    features_.push_back({kind,{created.x,created.y},source_uid,variant,
                        layer,r.object,r.w,r.h,0.0f,0});
                }
            }
        }
        return roots;
    }
    std::size_t added = 0;
    // Apply precisely one original source Spawn descriptor. The primary
    // original world table has some known stale/missing house branches;
    // root-only literal house Spawn entries may be safely appended below
    // without copying the building renderer/collision logic.
    const auto emit_source_rule=[&](
        const stage1::WorldElementSpawnSource& rule) {
        const std::uint16_t layer =
            find_layer_index_by_name(layout_index, rule.layer_name);
        if (layer == 0xffff) return;

        const auto runtime_id = (std::uint64_t{1} << 63) |
            (static_cast<std::uint64_t>(placements_.size()) + 1);
        // The source's System Create action doesn't carry a Set Size.
        // Runtime-created vegetation/buildings inherit their own Construct
        // Sprite's initial frame dimensions and hotspot; 0x0 placements
        // previously had no collision, and were poorly culled/rendered.
        const auto* source_object=stage1::find_object(rule.object);
        // ObjectDef width/height/origin are zero in the root snapshot's
        // metadata (stage1_data.hpp); reading them made every generated
        // house foundation 0x0. Original Spawn inherits the ACTUAL Sprite
        // animation0/frame0 dimensions and hotspot. In particular, child
        // roofs/walls/doors compute their named imagepoint offsets using
        // this parent's width and height. A zero-sized parent collapses
        // those offsets even though the renderer can draw frame pixels.
        const auto* initial_frame=stage1::source_building_frame_geometry(
            rule.object,0,0);
        // Original trees are NOT members of the building frame-geometry
        // table. Derive all SIX tree species' size and hotspot from their
        // actual source frame0/Imagepoint1 record. An ObjectDef with 0x0
        // editor dimensions otherwise collapses the 345 trunk offset to
        // the tree's sprite hotspot while the real PNG renders elsewhere.
        const auto* tree_frame=world_source::source_tree_impact_point(rule.object);
        // Original Sprite210 variants 7..10 use distinct standing frames
        // and frame-specific 348 Solids, NOT the six 345-trunk species.
        const auto* block_frame=(var1==1 && rule.object==210)
            ? world_source::source_tree_block_variant(var2) : nullptr;
        const std::size_t primary_index=placements_.size();
        placements_.push_back({
            layer, rule.object, rule.uid, position.x, position.y, 0.0f,
            block_frame ? block_frame->width :
            tree_frame ? tree_frame->width :
                initial_frame ? initial_frame->width :
                    (source_object ? source_object->width : 0.0f),
            block_frame ? block_frame->height :
            tree_frame ? tree_frame->height :
                initial_frame ? initial_frame->height :
                    (source_object ? source_object->height : 0.0f),
            0.0f, 1.0f, 1.0f,
            block_frame ? block_frame->origin_x :
            tree_frame ? tree_frame->origin_x :
                initial_frame ? initial_frame->origin_x :
                    (source_object ? source_object->origin_x : 0.0f),
            block_frame ? block_frame->origin_y :
            tree_frame ? tree_frame->origin_y :
                initial_frame ? initial_frame->origin_y :
                    (source_object ? source_object->origin_y : 0.0f),
            rule.image_point,
            block_frame ? block_frame->tree_frame : 0
        });
        placements_.back().runtime_uid = runtime_id;
        placements_.back().instance_id = static_cast<std::uint64_t>(placements_.size());
        // Construct Spawn uses the original tree template variable 0 (HP=3).
        // All six tree types have this default in the root Tutorial layout;
        // create_map_element sets their linked obst_base UID, not their HP.
        if(tree_frame)placements_.back().source_variable_0=3;
        // The source create_map_element action may directly Spawn Sprite218
        // on a non-house landmark. Only the EXACT source event UID and
        // SetInstanceVariable(0) grant a category and initial Trigger_spawn.
        if(rule.object==218){
            std::uint16_t category{};
            if(items::source_initial_marker_event_category(rule.uid,category)){
                placements_.back().source_variable_0=category;
                placements_.back().source_loot_category=category;
                placements_.back().source_initial_loot_trigger=
                    items::source_event_triggers_initial_loot(rule.uid);
            }
        }
        // Root event 8279941300293499 / child 3903561981802149:
        // when Mapgen508.var3=0, Sprite442.var0=choose(100,200).
        if(rule.object==world_source::kFurniturePump &&
           var1==3 && var2==2 && var3==0.0 && !source_active_location_events_)
            placements_.back().source_variable_0=
                100u + 100u * source_random_bounded(rng_, 2u);

        // Root category3 create_map_element: the berry-bush animation
        // and guarded Choose(0,1) actions were absent from the spawn-only
        // descriptor table. Other category3 scenery likewise uses the
        // exact original frame geometry rather than a zero-sized object.
        if(source_category3_events_ && var1==3){
            auto& base=placements_[primary_index];
            base.source_reload_randomize=var3==0.0 && (base.object==296 || base.object==442);
            struct Geometry {std::uint16_t object; float w,h,ox,oy;};
            static constexpr Geometry geometry[]={
                {442,20,28,0.3499999940395355f,0.75f},
                {1249,126,77,0.5f,0.5f},
                {1258,310,350,0.5135135054588318f,0.52380955219268f},
                {1324,121,63,0.5f,0.5f},{1325,121,63,0.5f,0.5f},
                {1326,121,63,0.5f,0.5f},{1327,121,73,0.5f,0.5f},
                {1328,370,130,0.5f,0.5f},{1330,146,153,0.5f,0.5f},
                {1392,64,47,0.5f,0.5f},{1416,29,28,0.5f,0.5f},
                {1417,29,28,0.5f,0.5f},{1418,24,28,0.5f,0.5f},
                {1419,24,28,0.5f,0.5f},{1420,200,125,0.5f,0.5f}
            };
            for(const auto& g:geometry)if(g.object==base.object){
                base.width=g.w;base.height=g.h;base.origin_x=g.ox;base.origin_y=g.oy;
                break;
            }
            if(base.object==296){
                // Source variants 1/3/4/5 SetAnimation red/blue/yellow/black.
                // Preserve frame dimensions and origin per selected source
                // animation, including its original animation index.
                static constexpr Geometry bush[]={
                    {296,32,23,0.5f,0.3913043439388275f},
                    {296,28,18,0.5f,0.5f},
                    {296,32,29,0.5f,0.4137931168079376f},
                    {296,30,21,0.5333333611488342f,0.5714285969734192f}
                };
                const auto anim=var2==3?2u:var2==4?1u:var2==5?3u:0u;
                const auto& g=bush[anim];
                base.source_animation=static_cast<std::uint16_t>(anim);
                base.source_frame=var3==0.0 && !source_active_location_events_?source_random_bounded(rng_,2u):0u;
                base.width=g.w;base.height=g.h;base.origin_x=g.ox;base.origin_y=g.oy;
            }
            // Root 296267016054731 / 188361261127918: only state 0
            // creates a Sprite218 at imagepoint 1 and calls Trigger_spawn.
            // The original parent frames have no named imagepoints, so
            // Construct's out-of-range imagepoint resolves to the hotspot.
            const bool stones=base.object==1249 && var2==6;
            const bool fields=base.object>=1324 && base.object<=1327 && var2>=8 && var2<=11;
            if(var3==0.0 && (stones||fields)){
                const auto dest=find_layer_index_by_name(layout_index,"zed_resp");
                if(dest!=0xffff){
                    const auto parent=base;
                    placements_.push_back({dest,218,
                        stones?762479183284581ULL:262746706364034ULL,
                        parent.x,parent.y,0.0f,1.0f,1.0f,0.0f,1.0f,1.0f,0.0f,1.0f,1});
                    auto& loot=placements_.back();
                    loot.runtime_uid=(std::uint64_t{1}<<63)|placements_.size();
                    loot.instance_id=placements_.size();
                    loot.parent_runtime_uid=parent.runtime_uid;
                    loot.source_variable_0=stones?29u:37u;
                    loot.source_loot_category=stones?29u:37u;
                    loot.source_initial_loot_trigger=true;
                }
            }
        }

        // Original category5 group 3897109388014934, Sprite439.
        // Branches below 12 choose their actual frame, >=12 use frame12
        // and a different obstacle; variants 12/13/14 spawn light663.
        // No random draws: all choices are exact Mapgen508.var2 values.
        if(source_category5_events_ && var1==5 && rule.object==439){
            const unsigned frame=std::min<unsigned>(var2,12);
            struct Frame {float w,h,ox,oy;};
            static constexpr Frame frames[]={
                {73,143,.3835616409778595f,.9720279574394226f},
                {40,72,.2249999940395355f,.9722222089767456f},
                {40,72,.2249999940395355f,.9722222089767456f},
                {1,1,0,1},{1,1,0,1},{1,1,0,1},{1,1,0,1},{1,1,0,1},
                {42,85,.0476190485060215f,.9058823585510254f},
                {1,1,0,1},{1,1,0,1},{1,1,0,1},
                {93,179,.2473118305206299f,.9720670580863953f}
            };
            auto& base=placements_[primary_index];
            const auto& g=frames[frame];
            base.source_frame=frame;
            base.width=g.w;base.height=g.h;base.origin_x=g.ox;base.origin_y=g.oy;
            const auto parent=base;
            static constexpr std::uint64_t obstacle_actions[]={
                6050888076990166ULL,9992093912913937ULL,
                7389302102398237ULL,9052307172457579ULL,4199885202842253ULL};
            const auto dest=find_layer_index_by_name(layout_index,"zed_resp");
            if(dest!=0xffff){
                const bool small=var2<12;
                const unsigned branch=small?0u:static_cast<unsigned>(var2)-11u;
                placements_.push_back({dest,345,obstacle_actions[branch],
                    parent.x,parent.y,0.0f,small?5.0f:30.0f,small?5.0f:14.0f,
                    0.0f,1.0f,1.0f,small?.4000000059604645f:.2666666805744171f,
                    small?.6000000238418579f:.4285714328289032f,0,small?23u:27u});
                auto& obstacle=placements_.back();
                obstacle.instance_id=placements_.size();
                obstacle.runtime_uid=(std::uint64_t{1}<<63)|obstacle.instance_id;
                obstacle.parent_runtime_uid=parent.runtime_uid;
                obstacle.linked_runtime_uid=parent.runtime_uid;
                obstacle.source_variable_0=parent.runtime_uid;
                placements_[primary_index].linked_runtime_uid=obstacle.runtime_uid;
            }
            if(var2>=12 && var2<=14){
                // Source frame12 has l1/l2/l3 named points. Variant14
                // executes 663.SetMirrored(0) after choosing frame1.
                static constexpr float light_points[][2]={
                    {.09677419066429138f,.2011173218488693f},
                    {.2365591377019882f,.212290495634079f},
                    {.3655914068222046f,.2011173218488693f}};
                static constexpr std::uint64_t light_actions[]={
                    341262524995903ULL,5644133325728841ULL,5580795606807771ULL};
                const unsigned n=var2-12;
                const bool tall=var2==13;
                const auto light_layer=find_layer_index_by_name(layout_index,"night");
                if(light_layer!=0xffff){
                    placements_.push_back({light_layer,663,light_actions[n],
                        parent.x+(light_points[n][0]-g.ox)*g.w,
                        parent.y+(light_points[n][1]-g.oy)*g.h,
                        0.0f,125.0f,tall?199.0f:119.0f,0.0f,0.5f,
                        var2==14?-1.0f:1.0f,
                        tall?.4639999866485596f:.9279999732971191f,
                        tall?.02010050229728222f:.03361344709992409f,
                        static_cast<std::uint8_t>(n+3),tall?0u:1u});
                    auto& light=placements_.back();
                    light.instance_id=placements_.size();
                    light.runtime_uid=(std::uint64_t{1}<<63)|light.instance_id;
                    light.parent_runtime_uid=parent.runtime_uid;
                    light.source_variable_0=parent.runtime_uid;
                }
            }
        }

        // A root Construct map-element "house" is a SEQUENCE of Sprite
        // Spawn-another-object actions, not one Building-base texture.
        // Source UIDs 6055506806351951 etc. spawn matching roof/door,
        // interior/wall collider and shadow sprites at ORIGINAL imagepoints.
        // These per-frame imagepoints come from source frame[9], including
        // named w1/s1 and numeric 3, not guessed PNG texture rectangles.
        if(var1==7 || var1==4 || var1==6) {
        // Category 6 is the root original car-wreck scenery family.
        // Each Sprite213/212/487/... spawns an authored Sprite241 trunk
        // (and usually a 345/348 Solid). The old 4/7-only filter dropped
        // the ENTIRE car-trunk and collision companion chain.
        std::vector<std::pair<std::uint16_t,std::size_t>> spawned;
        spawned.emplace_back(rule.object,placements_.size()-1);
        for(const auto& action:world_source::kSourceHouseCompanionSpawns){
            // Source child condition is Mapgen508.var2 == variant.
            // The archived world element table contains a known stale
            // UID for house 312; the source event's actual variant/base
            // predicate is authoritative and avoids missing its roof.
            if(action.variant!=var2 || action.base_object!=rule.object)continue;
            // Category 4 has repeated subtype variants and needs its
            // exact source event UID. Category 6 car-wreck primaries come
            // from a parent var2 branch, but their Sprite241/345/348
            // SpawnAnotherObject actions occur in a NESTED child event:
            // that child's UID is necessarily different. Comparing
            // action.event_uid to the parent's cached rule.uid silently
            // omitted every original car/trunk companion. Category 6
            // source branches have a distinct (var2, base_object) pair,
            // so matching both is the original branch picker.
            if(var1==4 && action.event_uid!=rule.uid)continue;
            auto parent_index=placements_.size();
            for(auto it=spawned.rbegin();it!=spawned.rend();++it){
                if(it->first==action.parent_object){
                    parent_index=it->second;break;
                }
            }
            if(parent_index>=placements_.size())continue;
            const WorldPlacement parent=placements_[parent_index];
            const auto destination=find_layer_index_by_name(
                layout_index,action.layer);
            if(destination==0xffff)continue;
            const auto* child_obj=stage1::find_object(action.object);
            if(!child_obj)continue;
            const auto* child_frame=stage1::source_building_frame_geometry(
                action.object,action.animation,action.frame);
            float w=child_frame?child_frame->width:child_obj->width;
            float h=child_frame?child_frame->height:child_obj->height;
            float mirror_x=1.0f;
            // The original source immediately resizes wall-trigger 346
            // from base.ImagePointX/Y("w2")-("w1") (SetSize 103),
            // and shadow 347 from "s2"-"s1" (SetHeight 169).
            // Default 346 is 1x1: ignoring this creates an invisible
            // near-zero wall trigger and breaks roof transparency.
            const auto source_delta=[&](
                std::uint16_t object,const char* hi,const char* lo,
                bool horizontal,float& output) noexcept {
                if(object==0xffff || !hi || !lo || !hi[0] || !lo[0])
                    return false;
                for(auto it=spawned.rbegin();it!=spawned.rend();++it){
                    if(it->first!=object)continue;
                    const auto& base=placements_[it->second];
                    const auto* a=world_source::source_house_image_point(
                        object,base.source_animation,base.source_frame,hi,0);
                    const auto* b=world_source::source_house_image_point(
                        object,base.source_animation,base.source_frame,lo,0);
                    if(!a || !b)return false;
                    const float angle=base.angle*0.01745329251994329577f;
                    const float dx=base.width*(a->x-b->x)*
                        (base.scale_x<0.0f?-1.0f:1.0f);
                    const float dy=base.height*(a->y-b->y);
                    const float delta=horizontal?
                        dx*std::cos(angle)-dy*std::sin(angle):
                        dx*std::sin(angle)+dy*std::cos(angle);
                    if(!std::isfinite(delta)||std::fabs(delta)<0.001f)
                        return false;
                    output=delta;
                    return true;
                }
                return false;
            };
            float authored_width=0.0f,authored_height=0.0f;
            if(source_delta(action.width_parent,
                            action.width_hi,action.width_lo,
                            true,authored_width)){
                mirror_x=authored_width<0.0f?-1.0f:1.0f;
                w=std::fabs(authored_width);
            }
            if(source_delta(action.height_parent,
                            action.height_hi,action.height_lo,
                            false,authored_height))
                h=std::fabs(authored_height);
            if(!(w>0.0f) || !(h>0.0f))continue;
            float x=parent.x,y=parent.y;
            if(action.point_index!=0 ||
               (action.point_name && action.point_name[0])) {
                const auto* point=world_source::source_house_image_point(
                    parent.object,parent.source_animation,
                    parent.source_frame,action.point_name,
                    action.point_index);
                if (point) {
                    const float angle = parent.angle * 0.01745329251994329577f;
                    const float dx = parent.width * (point->x - point->origin_x) *
                        (parent.scale_x < 0.0f ? -1.0f : 1.0f);
                    const float dy = parent.height * (point->y - point->origin_y);
                    x += dx * std::cos(angle) - dy * std::sin(angle);
                    y += dx * std::sin(angle) + dy * std::cos(angle);
                }
                // c2runtime.js Sprite.ai returns the parent's hotspot for
                // both unknown names and out-of-range numeric points.
            }
            if(!std::isfinite(x)||!std::isfinite(y))continue;
            const auto new_uid=(std::uint64_t{1}<<63) |
                static_cast<std::uint64_t>(placements_.size()+1);
            placements_.push_back({
                // Retain the actual original SpawnAnotherObject action UID;
                // its enclosing event UID is distinct and can create more
                // than one companion in an authored building cluster.
                destination,action.object,action.action_uid,
                x,y,0.0f,w,h,
                action.angle_degrees==99999.0f ?
                    parent.angle : action.angle_degrees,
                action.opacity,mirror_x,
                child_frame?child_frame->origin_x:child_obj->origin_x,
                child_frame?child_frame->origin_y:child_obj->origin_y,
                0,action.frame,action.animation
            });
            auto& child=placements_.back();
            child.runtime_uid=new_uid;
            child.instance_id=static_cast<std::uint64_t>(placements_.size());
            child.parent_runtime_uid=parent.runtime_uid;
            child.house_base_runtime_uid=
                parent.house_base_runtime_uid!=0 ?
                parent.house_base_runtime_uid : parent.runtime_uid;
            // Original same-event SetInstanceVariable(88): 346 walls
            // receive numeric slots, while 347 shadows and 349 doors
            // record the UID of the original chosen parent Sprite.
            // Original object 218 receives the location loot category
            // directly from its source Spawn event, not a guessed roll.
            for(const auto& setting:world_source::kSourceHouseCompanionVariables){
                if(setting.event_uid!=action.event_uid ||
                   setting.base_object!=action.base_object ||
                   setting.variant!=action.variant ||
                   setting.sequence!=action.sequence ||
                   setting.child!=action.object)continue;
                std::uint64_t value=0;
                if(setting.kind==1 && setting.literal_value>=0)
                    value=static_cast<std::uint64_t>(
                        setting.literal_value);
                else if(setting.kind==2){
                    for(auto it=spawned.rbegin();it!=spawned.rend();++it)
                        if(it->first==setting.uid_object){
                            value=placements_[it->second].runtime_uid;
                            break;
                        }
                }
                if(setting.slot==0)child.source_variable_0=value;
                if(setting.slot==1)child.source_variable_1=value;
            }
            if(child.object==218 && child.source_variable_0>0 &&
               child.source_variable_0<=65535)
                child.source_loot_category=static_cast<std::uint16_t>(
                    child.source_variable_0);
            if(child.object==218 && child.source_loot_category!=0)
                child.source_initial_loot_trigger=
                    items::source_event_triggers_initial_loot(action.event_uid);
            // The visual door 349 reserves this link for its separately
            // spawned original Solid 348. Other house pieces remember
            // the original parent Sprite selected by command 73.
            if(child.object!=349)
                child.linked_runtime_uid=parent.runtime_uid;
            spawned.emplace_back(action.object,placements_.size()-1);
        }
        // Separate original var1=7 loot branch (4949969985883762).
        // Markers use the selected source furniture/foundation imagepoints,
        // even when no Trigger_spawn call followed SetInstanceVariable.
        for(const auto& action:world_source::kSourceHouseLootMarkers){
            if(var1!=7 || action.variant!=var2)continue;
            const auto found=std::find_if(spawned.rbegin(),spawned.rend(),
                [&](const auto& pair){return pair.first==action.parent;});
            if(found==spawned.rend())continue;
            const WorldPlacement parent=placements_[found->second];
            const auto destination=find_layer_index_by_name(layout_index,action.layer);
            if(destination==0xffff)continue;
            float x=parent.x,y=parent.y;
            const auto* point=world_source::source_house_image_point(
                parent.object,parent.source_animation,parent.source_frame,
                action.point_name,action.point_index);
            if(point){
                const float angle=parent.angle*0.01745329251994329577f;
                const float dx=parent.width*(point->x-point->origin_x)*
                    (parent.scale_x<0.0f?-1.0f:1.0f);
                const float dy=parent.height*(point->y-point->origin_y);
                x+=dx*std::cos(angle)-dy*std::sin(angle);
                y+=dx*std::sin(angle)+dy*std::cos(angle);
            }
            // An absent numeric or named image point resolves to the hotspot.
            if(action.offset_y)y+=parent.height*0.5f+15.0f;
            if(!std::isfinite(x)||!std::isfinite(y))continue;
            const auto new_uid=(std::uint64_t{1}<<63)|
                static_cast<std::uint64_t>(placements_.size()+1);
            placements_.push_back({
                destination,218,action.action_uid,x,y,0.0f,1.0f,1.0f,
                parent.angle,1.0f,1.0f,0.0f,1.0f,action.point_index
            });
            auto& marker=placements_.back();
            marker.runtime_uid=new_uid;
            marker.instance_id=static_cast<std::uint64_t>(placements_.size());
            marker.parent_runtime_uid=parent.runtime_uid;
            marker.house_base_runtime_uid=placements_[spawned.front().second].runtime_uid;
            marker.source_variable_0=action.category;
            marker.source_loot_category=action.category;
            marker.source_initial_loot_trigger=action.trigger_spawn;
        }
        }

        // Original create_map_element branches 5221960099677299,
        // 1639594650416124, 7109935635557623, 2584406677664733,
        // 2788700463962024, 5413722554242966 do NOT create a visible
        // tree alone. Each immediately creates obst_base object 345 on
        // zed_resp at Tree.ImagePoint("Imagepoint 1"), sets its frame 10,
        // and saves the companion UID in a tree instance variable.
        // Previously those hitboxes were absent, so original projectile
        // Hitting_obstacles branches had nothing to collide with.
        if(const auto* point=world_source::source_tree_impact_point(rule.object)){
            const auto hitbox_layer=
                find_layer_index_by_name(layout_index,"zed_resp");
            if(hitbox_layer!=0xffff){
                const std::size_t tree_index=primary_index;
                const auto tree=placements_[tree_index];
                const float angle=tree.angle*0.01745329251994329577f;
                const float dx=(point->point_x-point->origin_x)*tree.width;
                const float dy=(point->point_y-point->origin_y)*tree.height;
                const float bx=tree.x+dx*std::cos(angle)-dy*std::sin(angle);
                const float by=tree.y+dx*std::sin(angle)+dy*std::cos(angle);
                const std::uint64_t hitbox_uid=(std::uint64_t{1}<<63) |
                    (static_cast<std::uint64_t>(placements_.size())+1);
                placements_.push_back({
                    hitbox_layer,world_source::kOriginalTreeHitboxObject,0,
                    bx,by,0.0f,
                    world_source::kOriginalTreeHitboxWidth,
                    world_source::kOriginalTreeHitboxHeight,
                    tree.angle,1.0f,1.0f,
                    world_source::kOriginalTreeHitboxOriginX,
                    world_source::kOriginalTreeHitboxOriginY,
                    0,world_source::kOriginalTreeStandingHitboxFrame
                });
                auto& hitbox=placements_.back();
                hitbox.runtime_uid=hitbox_uid;
                hitbox.instance_id=static_cast<std::uint64_t>(placements_.size());
                hitbox.linked_runtime_uid=tree.runtime_uid;
                placements_[tree_index].linked_runtime_uid=hitbox_uid;
                // zed_resp is an invisible gameplay trigger layer; do
                // NOT also add every trunk hitbox as an NPC spawn feature.
            }
        }

        // Root create_map_element branches 6033785432522481,
        // 7238212881044891, 9881460187187066, 1618691315170714
        // spawn 348 on zed_resp at 210.Imagepoint1. Each uses original
        // Solid frames 17/21/22/23; omitting them causes walkthroughs.
        if(block_frame){
            const auto dest=find_layer_index_by_name(layout_index,"zed_resp");
            if(dest!=0xffff){
                const std::size_t index=placements_.size()-1;
                const auto tree=placements_[index];
                const float angle=tree.angle*0.01745329251994329577f;
                const float dx=(block_frame->point_x-block_frame->origin_x)*
                    tree.width*(tree.scale_x<0.0f?-1.0f:1.0f);
                const float dy=(block_frame->point_y-block_frame->origin_y)*
                    tree.height;
                const float x=tree.x+dx*std::cos(angle)-dy*std::sin(angle);
                const float y=tree.y+dx*std::sin(angle)+dy*std::cos(angle);
                const std::uint64_t uid=(std::uint64_t{1}<<63) |
                    static_cast<std::uint64_t>(placements_.size()+1);
                placements_.push_back({
                    dest,348,rule.uid,x,y,0.0f,
                    block_frame->solid_width,block_frame->solid_height,
                    tree.angle,1.0f,1.0f,
                    block_frame->solid_origin_x,block_frame->solid_origin_y,
                    0,block_frame->solid_frame
                });
                auto& solid=placements_.back();
                solid.runtime_uid=uid;
                solid.instance_id=static_cast<std::uint64_t>(placements_.size());
                solid.linked_runtime_uid=tree.runtime_uid;
                solid.parent_runtime_uid=tree.runtime_uid;
                solid.source_variable_0=tree.runtime_uid; // 348.var0
                placements_[index].linked_runtime_uid=uid;
                placements_[index].source_variable_1=uid; // 210.var1
            }
        }

        // Category6 original Mapgen508.var2 car-wreck parent (body)
        // executes a nested child event when Mapgen508.var3 == 0,
        // and Body.SpawnAnotherObject(241) on Sunset_Dawn at Imagepoint1.
        // This action was dropped because the generic house extractor
        // reads only same-event companions; a nested event has its own UID.
        // Every variant/frame below is extracted from the original source,
        // not a guessed car count, position or randomized frame.
        if(var1==6 && var3==0.0) {
            for(const auto& car:world_source::kSourceCarWreckTrunks) {
                if(car.variant!=var2||car.body_object!=rule.object)
                    continue;
                const WorldPlacement base=placements_[primary_index];
                const auto dest=find_layer_index_by_name(
                    layout_index,car.layer);
                if(dest==0xffff)continue;
                const auto* point=world_source::source_house_image_point(
                    base.object,base.source_animation,base.source_frame,
                    "",car.image_point);
                const float rad=base.angle*0.01745329251994329577f;
                const float dx=point ? base.width*(point->x-point->origin_x)*
                               (base.scale_x<0.0f?-1.0f:1.0f) : 0.0f;
                const float dy=point ? base.height*(point->y-point->origin_y) : 0.0f;
                const float child_x=base.x+dx*std::cos(rad)-dy*std::sin(rad);
                const float child_y=base.y+dx*std::sin(rad)+dy*std::cos(rad);
                if(!std::isfinite(child_x)||!std::isfinite(child_y))
                    continue;
                const std::uint64_t uid=(std::uint64_t{1}<<63)|
                    static_cast<std::uint64_t>(placements_.size()+1);
                placements_.push_back({
                    dest,241,car.source_uid,child_x,child_y,0.0f,
                    car.width,car.height,base.angle,1.0f,1.0f,
                    car.origin_x,car.origin_y,car.image_point,car.frame
                });
                auto& trunk=placements_.back();
                trunk.runtime_uid=uid;
                trunk.instance_id=placements_.size();
                trunk.parent_runtime_uid=base.runtime_uid;
                trunk.house_base_runtime_uid=base.runtime_uid;
                trunk.linked_runtime_uid=base.runtime_uid;
                // Original same-child Body.SetInstanceVariable(1,241.UID)
                // ensures the car body retains its searchable trunk.
                placements_[primary_index].source_variable_1=uid;
            }
        }

        WorldFeatureKind kind{};
        if (classify_source_layer(rule.layer_name, kind)) {
            const std::uint32_t source_variant =
                (static_cast<std::uint32_t>(var1) << 16) |
                (static_cast<std::uint32_t>(var2) << 8) | var6;
            features_.push_back({kind, position, rule.uid, source_variant,
                                 layer, rule.object, 0.0f, 0.0f, 0.0f,
                                 rule.image_point});
        }
        ++added;
    };
    // Category 7 is owned by the authoritative root source, not the
    // older cached map-element table. Preserve original action order and
    // avoid creating stale cached buildings for removed variants.
    if(var1==7) {
        for(const auto& original:world_source::kSourceHousePrimarySpawns) {
            if(original.variant!=var2)continue;
            const stage1::WorldElementSpawnSource rule{
                original.event_uid,0,7,0,original.variant,255,255,
                original.object,original.layer,original.point_index
            };
            emit_source_rule(rule);
        }
    } else {
        for(const auto& rule:stage1::kWorldElementSpawnSource) {
            if(!compare_source_value(rule.var1_op,var1,rule.var1_value) ||
               !compare_source_value(rule.var2_op,var2,rule.var2_value) ||
               !compare_source_value(rule.var3_op,var3,rule.var3_value) ||
               !compare_source_value(rule.var6_op,var6,rule.var6_value))
                continue;
            emit_source_rule(rule);
        }
    }
    return added;
}

const WorldMapMarker* WorldSystem::map_marker(std::size_t i) const noexcept {
    return i < map_markers_.size() ? &map_markers_[i] : nullptr;
}

const WorldFeature* WorldSystem::feature(std::size_t i) const noexcept {
    return i < features_.size() ? &features_[i] : nullptr;
}

std::size_t WorldSystem::feature_count(WorldFeatureKind kind) const noexcept {
    return static_cast<std::size_t>(std::count_if(features_.begin(),features_.end(),
        [kind](const WorldFeature& item){return item.kind==kind;}));
}

bool WorldSystem::set_placement_layer(
    std::size_t index,std::uint16_t layer) noexcept {
    if(index>=placements_.size() || !initialized_)return false;
    const auto* map=stage1::find_layout("Map");
    if(!map)return false;
    const auto map_index=static_cast<std::uint16_t>(
        map-stage1::kLayoutTable);
    if(!stage1::find_layer(map_index,layer))return false;
    placements_[index].layer=layer;
    return true;
}

bool WorldSystem::set_source_pump_water(
    std::size_t index,std::uint64_t water) noexcept {
    if(water>world_source::kPumpMaxWater)return false;
    return set_source_pump_water_scaled(index,static_cast<unsigned>(water)*200u);
}

bool WorldSystem::set_source_pump_water_scaled(std::size_t index,unsigned water) noexcept {
    if(!initialized_ || index>=placements_.size() ||
       water>world_source::kPumpMaxWater*200u)return false;
    auto& p=placements_[index];
    if(p.object!=world_source::kFurniturePump ||
       p.layer!=world_source::kFurnitureLayer)return false;
    p.source_variable_0=water/200u;
    p.source_pump_fraction=static_cast<std::uint8_t>(water%200u);
    return true;
}

bool WorldSystem::set_source_tree_health(
    std::size_t index,std::uint64_t health) noexcept {
    if(!initialized_ || index>=placements_.size() || health>3)return false;
    auto& p=placements_[index];
    if(!world_source::source_tree_impact_point(p.object) ||
       !source_placement_active(p))return false;
    if((p.source_frame==0 && health==0) ||
       (p.source_frame==1 && health!=0) ||
       p.source_frame>1)return false;
    p.source_variable_0=health;
    return true;
}

bool WorldSystem::mark_passage_cache_claimed(
    std::uint64_t entrance_uid, std::uint8_t cache_bit) noexcept {
    if (!generation_complete() || !entrance_uid ||
        (cache_bit!=1 && cache_bit!=2 && cache_bit!=4 && cache_bit!=8)) return false;
    for (auto& placement : placements_) {
        if (placement.runtime_uid!=entrance_uid || placement.object!=785 ||
            placement.source_uid!=644090747484030ULL) continue;
        if (placement.source_variable_0 & cache_bit) return false;
        placement.source_variable_0|=cache_bit;
        return true;
    }
    return false;
}

bool WorldSystem::open_source_bunker_lootbox(std::size_t index) noexcept {
    if(!generation_complete() || index>=placements_.size())return false;
    const auto box=placements_[index];
    if(!world_source::source_bunker_lootbox_closed(box) ||
       box.source_variable_1!=0)return false;
    // Root event UID389950912936355: Sprite796.SetFrame(1) then
    // Fade.StartFade and Boolean instance variable1=true.
    // Guard both effects as one original per-instance state change.
    if(!set_placement_sprite_state(index,box.source_animation,
             world_source::kSourceBunkerLootboxOpenedFrame,box.opacity))
        return false;
    placements_[index].source_variable_1=1;
    placements_[index].source_bunker_fade_elapsed=0.0f;
    placements_[index].source_bunker_fade_initial_opacity=box.opacity;
    return true;
}

bool WorldSystem::advance_source_bunker_lootbox_fade(std::size_t index,float dt) noexcept {
    if(index>=placements_.size() || !std::isfinite(dt) || dt<0.0f)return false;
    auto& box=placements_[index];
    if(box.object!=world_source::kSourceBunkerLootbox ||
       box.source_frame!=world_source::kSourceBunkerLootboxOpenedFrame ||
       box.source_variable_1!=1)return false;
    if(box.opacity<=0.0f)return true;
    const float elapsed=std::min(box.source_bunker_fade_elapsed+dt,
        world_source::kSourceBunkerBoxFadeWait+world_source::kSourceBunkerBoxFadeOut);
    const float opacity=world_source::source_bunker_box_fade_opacity(
        elapsed,box.source_bunker_fade_initial_opacity);
    if(opacity!=box.opacity && !set_placement_sprite_state(index,box.source_animation,box.source_frame,opacity))return false;
    box.source_bunker_fade_elapsed=elapsed;
    // Original Fade.Destroy: retain an invisible, latched native tombstone
    // so the stable source UID and consumed loot survive Continue.
    return true;
}

bool WorldSystem::add_source_constructed_bed(
    float x,float y,std::uint8_t bear_pi) noexcept {
    return bear_pi<=1 && add_source_build_placement(x,y,bear_pi);
}

bool WorldSystem::add_source_deployed_wire(float x,float y,bool vertical) noexcept {
    return add_source_build_placement(x,y,vertical?3:2);
}

bool WorldSystem::add_source_build_placement(float x,float y,std::uint8_t bear_pi) noexcept {
    if(!generation_complete() || !generation_is_map_ ||
       !bounds_.contains({x,y}) || bear_pi>3 ||
       original_sprite_states_.size()!=placements_.size() ||
       placements_.size()>=100000)return false;
    std::uint64_t uid{};
    if(source_static_lazy_){
        uid=kRuntimeUidGenerated|kRuntimeUidDynamic|
            source_static_next_dynamic_uid_;
    }else{
        // Original object951 frame0: 37x21 with (0.5,0.5) hotspot.
        uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(placements_.size()+1);
    }
    const std::size_t index=append_source_build_placement(x,y,bear_pi,uid);
    if(index==placements_.size()) return false;
    if(source_static_lazy_) ++source_static_next_dynamic_uid_;
    return true;
}

bool WorldSystem::add_source_flag_pole(float x,float y) noexcept {
    if(!generation_complete() || !generation_is_map_ ||
       !bounds_.contains({x,y}) ||
       original_sprite_states_.size()!=placements_.size() ||
       placements_.size()>=100000)return false;
    std::uint64_t uid{};
    if(source_static_lazy_){
        uid=kRuntimeUidGenerated|kRuntimeUidDynamic|
            source_static_next_dynamic_uid_;
    }else{
        uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(placements_.size()+1);
    }
    const std::size_t index=append_source_flag_pole(x,y,uid);
    if(index==placements_.size()) return false;
    if(source_static_lazy_) ++source_static_next_dynamic_uid_;
    return true;
}

bool WorldSystem::add_source_gate(float x,float y,std::uint8_t animation,
        bool window,std::int8_t window_side) noexcept {
    if(!generation_complete() || !generation_is_map_ ||
       !bounds_.contains({x,y}) ||
       original_sprite_states_.size()!=placements_.size() ||
       placements_.size()>=100000)return false;
    std::uint64_t uid{};
    if(source_static_lazy_){
        uid=kRuntimeUidGenerated|kRuntimeUidDynamic|
            source_static_next_dynamic_uid_;
    }else{
        uid=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(placements_.size()+1);
    }
    const std::size_t index=append_source_gate(
        x,y,uid,animation,window,window_side);
    if(index==placements_.size()) return false;
    if(source_static_lazy_) ++source_static_next_dynamic_uid_;
    return true;
}

bool WorldSystem::set_source_flag_pole_raised(
        std::size_t index,bool raised) noexcept {
    if(index>=placements_.size())return false;
    auto& p=placements_[index];
    if(p.object!=world_source::kSourceFlagPoleObject ||
       p.opacity<=0.0f || p.runtime_uid==0)return false;
    const std::uint16_t animation=raised
        ? world_source::kSourceFlagRaisedAnimationIndex
        : world_source::kSourceFlagPoleAnimationIndex;
    if(!set_placement_sprite_state(index,animation,0u,p.opacity))return false;
    placements_[index].source_variable_0=raised?1u:0u;
    // flag_hang 654586559838247 also sets pole var4=0; flag_take
    // 5553213093360323 only clears var0 and keeps var4.
    if(raised)placements_[index].source_variable_4=0;
    return true;
}

bool WorldSystem::cycle_source_flag_pole_dye(std::size_t index) noexcept {
    if(index>=placements_.size())return false;
    auto& p=placements_[index];
    if(p.object!=world_source::kSourceFlagPoleObject ||
       p.opacity<=0.0f || p.runtime_uid==0 || p.source_variable_0==0)
        return false;
    p.source_variable_4=world_source::source_flag_dye_next(
        static_cast<std::uint8_t>(p.source_variable_4));
    return true;
}

bool WorldSystem::dismantle_source_flag_pole(std::size_t index) noexcept {
    if(index>=placements_.size())return false;
    const auto& p=placements_[index];
    if(p.object!=world_source::kSourceFlagPoleObject ||
       p.opacity<=0.0f || p.runtime_uid==0)return false;
    // Original Destroy is adapted as an invisible stable tombstone so the
    // journal replays removal without reusing the source runtime UID.
    if(!set_placement_sprite_state(
           index,p.source_animation,p.source_frame,0.0f))return false;
    placements_[index].source_variable_0=0;
    return true;
}

bool WorldSystem::open_source_picked_gate(
    std::size_t index,std::uint64_t uid) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.runtime_uid!=uid || gate.object!=world_source::kSourceLockpickGate ||
       gate.source_frame!=0u || gate.source_variable_1==0u)return false;
    // gate_rmlock 6500187344757719 clears codelock variables 1/2/3/6..9;
    // gate_open 2420586229751696 then changes the gate frame to open.
    gate.source_variable_1=0;
    gate.source_variable_2=0;
    gate.source_variable_3=0;
    gate.source_gate_battery=0.0f;
    gate.source_gate_guest_code=0;
    gate.source_gate_wrong=0;
    gate.source_gate_lockout_until=0;
    gate.source_gate_last_wrong=0;
    gate.source_gate_battery_timestamp=0;
    return open_source_gate(index);
}

bool WorldSystem::open_source_gate(std::size_t index) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.source_frame!=0u || gate.opacity<=0.0f)return false;
    if(!set_placement_sprite_state(
           index,gate.source_animation,1u,gate.opacity))return false;
    const auto linked=gate.linked_runtime_uid;
    if(linked!=0){
        const auto solid_index=placement_index_by_runtime_uid(linked);
        if(solid_index<placements_.size()){
            auto& solid=placements_[solid_index];
            if(solid.runtime_uid==linked &&
               solid.object==world_source::kSourceGateSolidObject &&
               solid.linked_runtime_uid==gate.runtime_uid)
                solid.opacity=0.0f;
        }
    }
    return true;
}

bool WorldSystem::close_source_gate(std::size_t index) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.source_frame!=1u || gate.opacity<=0.0f)return false;
    if(!set_placement_sprite_state(
           index,gate.source_animation,0u,gate.opacity))return false;
    const auto linked=gate.linked_runtime_uid;
    if(linked!=0){
        const auto solid_index=placement_index_by_runtime_uid(linked);
        if(solid_index<placements_.size()){
            auto& solid=placements_[solid_index];
            if(solid.runtime_uid==linked &&
               solid.object==world_source::kSourceGateSolidObject &&
               solid.linked_runtime_uid==gate.runtime_uid)
                solid.opacity=1.0f;
        }
    }
    return true;
}

bool WorldSystem::set_source_gate_lock(std::size_t index,
        std::uint32_t code,bool digital,
        std::uint64_t now_minutes) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.opacity<=0.0f ||
       !world_source::source_gate_lockable(
           gate.source_frame,gate.source_variable_1,
           gate.source_variable_4))return false;
    if(digital){
        if(code<10000u || code>1999999u)return false;
    }else if(code>9999u)return false;
    // gate_set 5762194276290681 plus gate_dset 440858697381349.
    gate.source_variable_1=1;
    gate.source_variable_2=code;
    gate.source_variable_3=digital?1u:0u;
    gate.source_gate_battery=digital?100.0f:0.0f;
    gate.source_gate_guest_code=0;
    gate.source_gate_wrong=0;
    gate.source_gate_lockout_until=0;
    gate.source_gate_last_wrong=0;
    gate.source_gate_battery_timestamp=digital?now_minutes:0;
    return true;
}

bool WorldSystem::remove_source_gate_lock(std::size_t index) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.opacity<=0.0f || gate.source_variable_1==0u)return false;
    // gate_rmlock 6500187344757719.
    gate.source_variable_1=0;
    gate.source_variable_2=0;
    gate.source_variable_3=0;
    gate.source_gate_battery=0.0f;
    gate.source_gate_guest_code=0;
    gate.source_gate_wrong=0;
    gate.source_gate_lockout_until=0;
    gate.source_gate_last_wrong=0;
    gate.source_gate_battery_timestamp=0;
    return true;
}

bool WorldSystem::set_source_gate_guest(std::size_t index,
        std::uint32_t guest_code) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.opacity<=0.0f || gate.source_variable_1==0u ||
       gate.source_variable_3==0u || guest_code>1999999u)return false;
    // gate_dguest 1083366320662222.
    gate.source_gate_guest_code=guest_code;
    return true;
}

world_source::SourceGateDigitalTry WorldSystem::source_gate_try_code(
        std::size_t index,std::uint32_t entry,
        std::uint64_t now_seconds) noexcept {
    world_source::SourceGateDigitalTry result{};
    if(index>=placements_.size())return result;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.opacity<=0.0f || gate.source_variable_3==0u)return result;
    result=world_source::source_gate_digital_try(
        static_cast<std::uint32_t>(gate.source_variable_2),
        static_cast<std::uint32_t>(gate.source_gate_guest_code),
        gate.source_gate_wrong,gate.source_gate_last_wrong,
        gate.source_gate_lockout_until,entry,now_seconds,
        static_cast<std::uint8_t>(gate.source_variable_1),true);
    gate.source_gate_wrong=result.wrong;
    gate.source_gate_last_wrong=result.last_wrong;
    gate.source_gate_lockout_until=result.lockout_until;
    return result;
}

bool WorldSystem::tick_source_gate_battery(std::size_t index,
        std::uint64_t now_minutes,std::uint32_t battery_days) noexcept {
    if(index>=placements_.size())return false;
    auto& gate=placements_[index];
    if(gate.object!=world_source::kSourceGateObject ||
       gate.source_variable_1!=1u || gate.source_variable_3==0u)return false;
    if(gate.source_gate_battery_timestamp==0){
        gate.source_gate_battery_timestamp=now_minutes;
        gate.source_gate_battery=100.0f;
        return true;
    }
    if(now_minutes<gate.source_gate_battery_timestamp)return true;
    if(battery_days==0){
        gate.source_gate_battery_timestamp=now_minutes;
        return true;
    }
    const float next=world_source::source_gate_battery_next(
        gate.source_gate_battery,
        gate.source_gate_battery_timestamp,now_minutes,battery_days);
    gate.source_gate_battery=next;
    gate.source_gate_battery_timestamp=now_minutes;
    if(gate.source_gate_battery<=0.0f || !std::isfinite(
           gate.source_gate_battery)){
        gate.source_gate_battery=0.0f;
        gate.source_variable_1=world_source::kSourceGateLockDeadBattery;
    }
    return true;
}

bool WorldSystem::dismantle_source_bed(std::size_t index) noexcept {
    if(!generation_complete() || index>=placements_.size())return false;
    const auto& p=placements_[index];
    if(p.object!=world_source::kFurnitureBed ||
       p.layer!=world_source::kFurnitureLayer || p.opacity<=0.0f ||
       p.source_variable_0>1)return false;
    // Preserve stable runtime UIDs of doors, buildings and all other beds.
    return set_placement_sprite_state(index,0,0,0.0f);
}

std::vector<SourceConstructedBed> WorldSystem::capture_source_constructed_beds() const {
    std::vector<SourceConstructedBed> result;
    if(!generation_complete())return result;
    for(const auto& p:placements_)if(p.source_constructed_bed){
        result.push_back({p.runtime_uid,p.x,p.y,
            static_cast<std::uint8_t>(p.source_variable_0),p.opacity>0.0f});
    }
    return result;
}

std::vector<SourceFlagPole> WorldSystem::capture_source_flag_poles() const {
    std::vector<SourceFlagPole> result;
    if(!generation_complete())return result;
    for(const auto& p:placements_)if(p.source_constructed_flag_pole){
        result.push_back({p.runtime_uid,p.x,p.y,
            static_cast<std::uint8_t>(p.source_variable_4),
            p.source_variable_0!=0,p.opacity>0.0f});
    }
    return result;
}

std::vector<SourceGate> WorldSystem::capture_source_gates() const {
    std::vector<SourceGate> result;
    if(!generation_complete())return result;
    for(const auto& p:placements_){
        if(p.object!=world_source::kSourceGateObject)continue;
        SourceGate gate{};
        gate.runtime_uid=p.runtime_uid;
        gate.linked_solid_uid=p.source_variable_0;
        gate.lock_state=p.source_variable_1;
        gate.code=p.source_variable_2;
        gate.digital=p.source_variable_3;
        gate.window=p.source_variable_4;
        gate.window_side=static_cast<std::int8_t>(
            p.source_variable_5&0xffu);
        gate.guest_code=static_cast<std::uint32_t>(
            p.source_gate_guest_code);
        gate.lockout_until=p.source_gate_lockout_until;
        gate.last_wrong=p.source_gate_last_wrong;
        gate.battery_timestamp=p.source_gate_battery_timestamp;
        gate.x=p.x;
        gate.y=p.y;
        gate.opacity=p.opacity;
        gate.battery=p.source_gate_battery;
        gate.layer=p.layer;
        gate.animation=p.source_animation;
        gate.frame=p.source_frame;
        gate.wrong=p.source_gate_wrong;
        gate.constructed=p.source_constructed_gate;
        result.push_back(gate);
    }
    return result;
}

bool WorldSystem::restore_source_constructed_state(
    const std::vector<SourceConstructedBed>& beds,
    const std::vector<SourceFlagPole>& poles,
    const std::vector<SourceGate>& gates) noexcept {
    if(!generation_complete() || !generation_is_map_ ||
       beds.size()>256 || poles.size()>256 || gates.size()>512 ||
       original_sprite_states_.size()!=placements_.size())return false;
    struct Record {
        std::uint64_t uid{};
        std::uint8_t kind{}; // 0 bed, 1 pole, 2 constructed gate
        std::size_t index{};
    };
    std::vector<Record> records;
    records.reserve(beds.size()+poles.size()+gates.size());
    for(std::size_t i=0;i<beds.size();++i){
        const auto& b=beds[i];
        if(b.material_variant>3 || (b.material_variant>=2 && !b.active) ||
           !bounds_.contains({b.x,b.y}))return false;
        records.push_back({b.runtime_uid,0,i});
    }
    for(std::size_t i=0;i<poles.size();++i){
        const auto& p=poles[i];
        if(p.dye>world_source::kSourceFlagMaxDye ||
           (p.raised && !p.active) || !bounds_.contains({p.x,p.y}))
            return false;
        records.push_back({p.runtime_uid,1,i});
    }
    const auto* map=stage1::find_layout("Map");
    if(!map)return false;
    const auto layout_id=static_cast<std::uint16_t>(
        map-stage1::kLayoutTable);
    std::vector<std::pair<std::size_t,std::size_t>> authored_gates;
    for(std::size_t i=0;i<gates.size();++i){
        const auto& g=gates[i];
        if(g.runtime_uid==0 || !bounds_.contains({g.x,g.y}) ||
           !std::isfinite(g.opacity) || g.opacity<0.0f || g.opacity>1.0f ||
           !world_source::source_gate_animation_frame_valid(
               g.animation,g.frame) ||
           !std::isfinite(g.battery) || g.battery<0.0f || g.battery>100.0f ||
           g.lock_state>world_source::kSourceGateLockDeadBattery ||
           g.digital>1u || g.window>1u || g.window_side<-2 ||
           g.window_side>2 || (g.window==0u && g.window_side!=0) ||
           (g.window==1u && g.window_side==0) ||
           g.code>(g.digital?1999999u:9999u) ||
           g.guest_code>1999999u) return false;
        if(g.layer!=0xffff && !stage1::find_layer(layout_id,g.layer))
            return false;
        const std::size_t existing=placement_index_by_runtime_uid(g.runtime_uid);
        if(existing<placements_.size()){
            if(placements_[existing].object!=world_source::kSourceGateObject)
                return false;
            authored_gates.emplace_back(existing,i);
        }else{
            records.push_back({g.runtime_uid,2,i});
        }
    }
    const auto apply_gate=[&](std::size_t index,const SourceGate& g)->bool{
        auto& p=placements_[index];
        if(!set_placement_sprite_state(index,g.animation,g.frame,g.opacity))
            return false;
        p.source_variable_0=g.linked_solid_uid;
        p.source_variable_1=g.lock_state;
        p.source_variable_2=g.code;
        p.source_variable_3=g.digital;
        p.source_variable_4=g.window;
        p.source_variable_5=g.window_side<0
            ? (std::uint64_t{0x100u}+static_cast<std::uint64_t>(g.window_side))
            : static_cast<std::uint64_t>(g.window_side);
        p.source_gate_guest_code=g.guest_code;
        p.source_gate_wrong=g.wrong;
        p.source_gate_lockout_until=g.lockout_until;
        p.source_gate_last_wrong=g.last_wrong;
        p.source_gate_battery=g.battery;
        p.source_gate_battery_timestamp=g.battery_timestamp;
        if(g.constructed)p.source_constructed_gate=true;
        return true;
    };
    if(source_static_lazy_){
        for(const auto& p:placements_)
            if(p.source_constructed_bed || p.source_constructed_flag_pole ||
               p.source_constructed_gate)return false;
        std::uint64_t next=1;
        for(std::size_t i=0;i<records.size();++i){
            const std::uint64_t id=records[i].uid;
            if((id&(kRuntimeUidGenerated|kRuntimeUidStaticMap|
                    kRuntimeUidDynamic))!=
                   (kRuntimeUidGenerated|kRuntimeUidDynamic)) return false;
            for(std::size_t k=0;k<i;++k)
                if(records[k].uid==id) return false;
            for(const auto& p:placements_)
                if(p.runtime_uid==id) return false;
            const std::uint64_t ordinal=
                id&~(kRuntimeUidGenerated|kRuntimeUidStaticMap|
                     kRuntimeUidDynamic);
            if(ordinal==0) return false;
            if(ordinal+1>next) next=ordinal+1;
        }
        std::sort(records.begin(),records.end(),
            [](const Record& a,const Record& b){return a.uid<b.uid;});
        for(const auto& r:records){
            if(r.kind==0){
                const auto& b=beds[r.index];
                const std::size_t index=append_source_build_placement(
                    b.x,b.y,b.material_variant,r.uid);
                if(index==placements_.size()) return false;
                if(!b.active && !dismantle_source_bed(index)) return false;
            }else if(r.kind==1){
                const auto& pole=poles[r.index];
                const std::size_t index=append_source_flag_pole(
                    pole.x,pole.y,r.uid);
                if(index==placements_.size()) return false;
                if(!pole.active){
                    if(!dismantle_source_flag_pole(index)) return false;
                    placements_[index].source_variable_4=pole.dye;
                }else{
                    if(pole.raised && !set_source_flag_pole_raised(index,true))
                        return false;
                    placements_[index].source_variable_4=pole.dye;
                }
            }else{
                const auto& g=gates[r.index];
                const std::size_t index=append_source_gate(
                    g.x,g.y,r.uid,static_cast<std::uint8_t>(g.animation),
                    g.window!=0u,static_cast<std::int8_t>(g.window_side));
                if(index==placements_.size() || !apply_gate(index,g))
                    return false;
            }
        }
        for(const auto& item:authored_gates)
            if(!apply_gate(item.first,gates[item.second]))return false;
        if(!records.empty())source_static_next_dynamic_uid_=next;
        return true;
    }
    if(placements_.size()!=authored_placement_count_)return false;
    std::sort(records.begin(),records.end(),
        [](const Record& a,const Record& b){return a.uid<b.uid;});
    // Non-lazy dynamic objects occupy the exact original contiguous UIDs
    // after authored placements, regardless of bed/pole/gate interleaving.
    for(std::size_t i=0;i<records.size();++i){
        const auto expected=(std::uint64_t{1}<<63) |
            static_cast<std::uint64_t>(authored_placement_count_+i+1);
        if(records[i].uid!=expected)return false;
    }
    for(const auto& r:records){
        if(r.kind==0){
            const auto& b=beds[r.index];
            const std::size_t before=placements_.size();
            if(!add_source_build_placement(b.x,b.y,b.material_variant) ||
               placements_.size()!=before+1)return false;
            if(!b.active && !dismantle_source_bed(before))return false;
        }else if(r.kind==1){
            const auto& pole=poles[r.index];
            const std::size_t before=placements_.size();
            if(append_source_flag_pole(pole.x,pole.y,r.uid)==placements_.size() ||
               placements_.size()!=before+1)return false;
            if(!pole.active){
                if(!dismantle_source_flag_pole(before))return false;
                placements_[before].source_variable_4=pole.dye;
            }else{
                if(pole.raised && !set_source_flag_pole_raised(before,true))
                    return false;
                placements_[before].source_variable_4=pole.dye;
            }
        }else{
            const auto& g=gates[r.index];
            const std::size_t before=placements_.size();
            if(append_source_gate(g.x,g.y,r.uid,
                   static_cast<std::uint8_t>(g.animation),
                   g.window!=0u,static_cast<std::int8_t>(g.window_side))==
                   placements_.size() ||
               placements_.size()!=before+1)return false;
            if(!apply_gate(before,g))return false;
        }
    }
    for(const auto& item:authored_gates)
        if(!apply_gate(item.first,gates[item.second]))return false;
    return true;
}

bool WorldSystem::restore_source_constructed_beds(
    const std::vector<SourceConstructedBed>& beds) noexcept {
    return restore_source_constructed_state(beds,{});
}

bool WorldSystem::restore_source_flag_poles(
    const std::vector<SourceFlagPole>& poles) noexcept {
    return restore_source_constructed_state({},poles);
}

bool WorldSystem::restore_source_gates(
    const std::vector<SourceGate>& gates) noexcept {
    return restore_source_constructed_state({},{},gates);
}

bool WorldSystem::set_linked_door_solid_present(
    std::size_t door_index,bool present) noexcept {
    if(door_index>=placements_.size())return false;
    const auto& door=placements_[door_index];
    if(door.object!=349 || door.linked_runtime_uid==0)return false;
    const std::uint64_t uid=door.linked_runtime_uid;
    if((uid&(std::uint64_t{1}<<63))==0)return false;
    const std::size_t solid_index=placement_index_by_runtime_uid(uid);
    if(solid_index>=placements_.size())return false;
    auto& solid=placements_[solid_index];
    if(solid.object!=world_source::door_solid348::kObject ||
       solid.runtime_uid!=uid ||
       solid.linked_runtime_uid!=door.runtime_uid)return false;
    solid.opacity=present?1.0f:0.0f;
    return true;
}

bool WorldSystem::mark_source_car_trunk_searched(
    std::size_t index) noexcept {
    if(index>=placements_.size())return false;
    auto& p=placements_[index];
    if(p.object!=241 || !p.runtime_uid || p.source_variable_0!=0)
        return false;
    // Root Game_events UID 1074032691412307 selects the linked
    // Family1041 car body and SetFrame(1) BEFORE the Sprite241 marker is
    // destroyed. Preserve BOTH effects; otherwise an opened wreck still
    // looks unopened after searching it (and after Continue).
    const auto parent_uid=p.parent_runtime_uid;
    if(!parent_uid)return false;
    const auto it=std::find_if(placements_.begin(),placements_.end(),
        [parent_uid](const WorldPlacement& candidate){
            return candidate.runtime_uid==parent_uid;});
    if(it==placements_.end() ||
       !stage1::source_family_contains(1041,it->object))return false;
    const auto parent_index=static_cast<std::size_t>(
        it-placements_.begin());
    const auto frames=stage1::animations_for_object(it->object);
    if(!frames.data||frames.size==0||frames.data[0].frames<=1)
        return false;
    if(!set_placement_sprite_state(parent_index,0,1,it->opacity))
        return false;
    // Original 241.Destroy is adapted as a permanently hidden stable
    // instance so the one-shot state replays from the world save sidecar.
    p.source_variable_0=1;
    p.opacity=0.0f;
    return true;
}

bool WorldSystem::set_placement_x(std::size_t index,float x) noexcept {
    if(index>=placements_.size() || !std::isfinite(x) ||
       x<0.0f || x>bounds_.width)return false;
    placements_[index].x=x;
    return true;
}

bool WorldSystem::set_placement_sprite_state(
    std::size_t index, std::uint16_t animation, std::uint32_t frame,
    float opacity) noexcept {
    if (index >= placements_.size() || !std::isfinite(opacity) ||
        opacity < 0.0f || opacity > 1.0f) return false;
    auto& placement = placements_[index];
    // Both native tests and the 3DS renderer share the source Construct
    // animation table. The generated T3X atlas is a build-time artifact and
    // is deliberately NOT a dependency of the native WorldSystem.
    if(!source_animation_frame_valid(placement.object,animation,frame))
        return false;
    const bool frame_changed=placement.source_animation!=animation ||
        placement.source_frame!=frame;
    apply_source_building_frame_geometry(placement,animation,frame);
    placement.source_animation = animation;
    placement.source_frame = frame;
    placement.opacity = opacity;
    // A roof-driven door opacity update is not a door frame transition.
    // Do not respawn a collider during the original 0.01-second wait.
    if(frame_changed && placement.object==349 && placement.linked_runtime_uid!=0) {
        // Original open event destroys the linked 348 Solid, while close
        // event creates frame 15 at the authored imagepoint. A stable
        // parked native placement preserves source UID/save identity;
        // transparent 348 has no collision and cannot be rendered.
        const std::uint64_t linked=placement.linked_runtime_uid;
        const auto companion_index=placement_index_by_runtime_uid(linked);
        if(companion_index<placements_.size()){
            auto& candidate=placements_[companion_index];
            if(candidate.runtime_uid==linked &&
               candidate.object==world_source::door_solid348::kObject &&
               candidate.linked_runtime_uid==placement.runtime_uid){
                (void)sync_source_door_solid_placement(
                    placement,candidate);
                // Construct destroys the selected 348 when opening but
                // does not clear 349.var0. On closing its new 348 UID is
                // written to var0. The parked native 348 has a stable
                // per-door identity across transitions.
                if(frame==0)placement.source_variable_0=linked;
            }
        }
    }
    return true;
}

std::vector<WorldSpriteState> WorldSystem::capture_sprite_states() const {
    std::vector<WorldSpriteState> result;
    // Until generation has completed there is no stable authored baseline.
    if (!generation_complete() ||
        original_sprite_states_.size() != placements_.size()) return result;
    for (std::size_t i=0;i<placements_.size();++i) {
        const auto& p=placements_[i];
        // Full dynamic bed/flag-pole/gate records live in their save sections.
        if(p.source_constructed_bed || p.source_constructed_flag_pole ||
           p.object==world_source::kSourceGateObject)continue;
        const auto& base=original_sprite_states_[i];
        if (sprite_state_matches_baseline(p,base)) continue;
        result.push_back(sprite_state_from_placement(p));
    }
    if(source_static_lazy_){
        std::vector<WorldSpriteState> pending;
        pending.reserve(source_static_pending_states_.size());
        for(const auto& entry:source_static_pending_states_)
            pending.push_back(entry.second);
        std::sort(pending.begin(),pending.end(),
            [](const WorldSpriteState& a,const WorldSpriteState& b){
                return a.runtime_uid<b.runtime_uid;
            });
        for(const auto& state:pending){
            bool loaded=false;
            for(const auto& p:placements_)
                if(p.runtime_uid==state.runtime_uid){loaded=true;break;}
            if(!loaded) result.push_back(state);
        }
    }
    return result;
}

bool WorldSystem::set_sprite_state_by_runtime_uid(
    std::uint64_t uid, std::uint16_t animation,
    std::uint32_t frame, float opacity) noexcept {
    if (!generation_complete() || uid==0) return false;
    for (std::size_t i=0;i<placements_.size();++i)
        if (placements_[i].runtime_uid==uid)
            return set_placement_sprite_state(i,animation,frame,opacity);
    return false;
}

bool WorldSystem::restore_sprite_states(
    const std::vector<WorldSpriteState>& states) noexcept {
    if (!generation_complete() ||
        original_sprite_states_.size()!=placements_.size()) return false;
    const bool lazy_static=source_static_lazy_;
    // Fully validate every requested state BEFORE changing any placement.
    // Reject unknown/duplicate runtime IDs, mismatched original object
    // types and unsupported atlas frames; do not corrupt the loaded world.
    std::vector<WorldSpriteState> deferred;
    for (std::size_t j=0;j<states.size();++j) {
        const auto& state=states[j];
        if (state.runtime_uid==0 || !std::isfinite(state.opacity) ||
            state.opacity<0.0f || state.opacity>1.0f) return false;
        for (std::size_t k=0;k<j;++k)
            if (states[k].runtime_uid==state.runtime_uid) return false;
        if(!source_animation_frame_valid(
               state.object,state.animation,state.frame)) return false;
        if(state.source_pump_fraction>=200 || (state.source_pump_fraction &&
           (state.object!=world_source::kFurniturePump || state.source_variable_0>=world_source::kPumpMaxWater)))return false;
        if(state.object==world_source::kFurniturePump &&
           state.source_variable_0!=~std::uint64_t{0} &&
           state.source_variable_0>world_source::kPumpMaxWater)return false;
        if(state.layer!=0xffff){
            const auto* map=stage1::find_layout("Map");
            if(!map)return false;
            const auto layout=static_cast<std::uint16_t>(map-stage1::kLayoutTable);
            if(!stage1::find_layer(layout,state.layer))return false;
        }
        const auto index=placement_index_by_runtime_uid(state.runtime_uid);
        if(index<placements_.size()){
            const auto& placed=placements_[index];
            if(placed.object!=state.object) return false;
            if(state.source_initial_loot_consumed &&
               !placed.source_initial_loot_trigger &&
               !placed.source_secret_house_drop)return false;
        }else{
            if(!lazy_static ||
               (state.runtime_uid&(kRuntimeUidGenerated|kRuntimeUidStaticMap))!=
                   (kRuntimeUidGenerated|kRuntimeUidStaticMap)) return false;
            const std::uint64_t local=
                state.runtime_uid&kStaticLocationUidLocalMask;
            const std::uint64_t marker_index=
                (state.runtime_uid>>kStaticLocationUidLocalBits)&0xffffu;
            if(local==0 || marker_index==0 ||
               marker_index>map_markers_.size()) return false;
            const auto& marker=map_markers_[static_cast<std::size_t>(marker_index-1)];
            const auto* world=unity_302_map_chernarus64();
            if(!world || !unity_302_map_find_place(
                   *world,marker.cell_x,marker.cell_y)) return false;
            deferred.push_back(state);
        }
    }
    // An empty snapshot resets all visual states to the source-generated
    // baseline. This is needed for New Game and save-slot replacement.
    for(std::size_t i=0;i<placements_.size();++i) {
        const auto& baseline=original_sprite_states_[i];
        auto& placed=placements_[i];
        apply_source_building_frame_geometry(placed,baseline.animation,baseline.frame);
        placed.source_animation=baseline.animation;
        placed.source_frame=baseline.frame;
        placed.opacity=baseline.opacity;
        placed.layer=baseline.layer;
        placed.source_variable_0=baseline.source_variable_0;
        placed.source_initial_loot_consumed=baseline.source_initial_loot_consumed;
        placed.source_pump_fraction=baseline.source_pump_fraction;
        if(placed.object==world_source::kSourceBunkerLootbox){
            placed.source_variable_1=
                placed.source_frame==world_source::kSourceBunkerLootboxOpenedFrame?1u:0u;
            placed.source_bunker_fade_elapsed=0.0f;
            placed.source_bunker_fade_initial_opacity=1.0f;
        }
    }
    if(lazy_static) source_static_pending_states_.clear();
    for(const auto& state:states){
        const auto index=placement_index_by_runtime_uid(state.runtime_uid);
        if(index<placements_.size()){
            apply_sprite_state(placements_[index],state);
            if(placements_[index].source_initial_loot_consumed &&
               !placements_[index].source_initial_loot_trigger &&
               !placements_[index].source_secret_house_drop)
                placements_[index].source_initial_loot_consumed=false;
        }
    }
    for(const auto& state:deferred)
        source_static_pending_states_[state.runtime_uid]=state;
    // Companion visibility is derived from its linked source door frame.
    // This also repairs pre-companion v1 saves that only stored object 349.
    for(const auto& door:placements_) {
        if(door.object!=349 || !door.linked_runtime_uid)continue;
        const std::uint64_t linked=door.linked_runtime_uid;
        const auto index=placement_index_by_runtime_uid(linked);
        if(index>=placements_.size())continue;
        auto& solid=placements_[index];
        if(solid.runtime_uid==linked &&
           solid.object==world_source::door_solid348::kObject &&
           solid.linked_runtime_uid==door.runtime_uid)
            (void)sync_source_door_solid_placement(door,solid);
    }
    return true;
}

const WorldPlacement* WorldSystem::placement(std::size_t i) const noexcept {
    return i < placements_.size() ? &placements_[i] : nullptr;
}

const WorldPlacement* WorldSystem::placement_by_id(
    std::uint32_t id) const noexcept {
    if (id == 0 || static_cast<std::size_t>(id)>placements_.size()) return nullptr;
    const auto& object = placements_[static_cast<std::size_t>(id)-1];
    return object.instance_id==id ? &object : nullptr;
}

const WorldPlacement* WorldSystem::placement_by_instance_id(
    std::uint64_t id) const noexcept {
    if (id == 0 || id > placements_.size() ||
        id > static_cast<std::uint64_t>(UINT32_MAX)) return nullptr;
    return placement_by_id(static_cast<std::uint32_t>(id));
}

bool WorldSystem::consume_source_npc_marker(
    std::uint64_t runtime_uid) noexcept {
    if(!generation_complete() || runtime_uid==0)return false;
    for(auto& p:placements_){
        if(p.runtime_uid!=runtime_uid)continue;
        if(p.object!=216 || p.source_variable_0!=0)return false;
        p.source_variable_0=1;
        return true;
    }
    return false;
}

bool WorldTravel::begin(std::uint32_t seed, std::uint8_t level,
                        std::uint8_t perk_dao, bool source_start_events, bool source_category3_events,
                        bool source_category5_events, bool source_category46_events,
                        bool source_category7_events, bool source_exact_crash_selection,
                        bool source_active_location_events, bool source_exact_service_quotas,
                        bool group_service_locations, const SourceMapOptions& map_options) noexcept {
    cancel();
    try {
        auto candidate = std::make_unique<WorldSystem>();
        candidate->set_source_map_options(map_options);
        if (!candidate->begin_source_generation(seed, "Map", level, perk_dao,
                                               false, false, false, false, source_start_events, source_category3_events, source_category5_events, source_category46_events, source_category7_events, source_exact_crash_selection, source_active_location_events, source_exact_service_quotas, group_service_locations)) return false;
        destination_ = std::move(candidate);
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool WorldTravel::advance() noexcept {
    if (!destination_) return false;
    try {
        if (destination_->advance_source_generation()) return true;
    } catch (const std::bad_alloc&) {
        // The active map still belongs to the caller.
    }
    cancel();
    return false;
}

// Root Game_events Reload_locations_start / Reload_locations:
// 1456743768298146 -> 4231114617418879, distance <= radius2+1000;
// 4959923607871348 -> 312510647899376 / 597693887903437,
// erase > radius2, create <= radius2, with per-marker var3 state.
// Root respawn_radius2 declaration 3289331792847243 is 1800.
// A 3DS resident cache preserves stable object IDs and changed element
// state; activation controls terrain and geometry rather than freeing
// and reallocating the cached objects or pretending to replay all events.
void WorldSystem::clear_source_location_reload() noexcept {
    source_active_locations_.fill(0);
    source_previously_loaded_locations_.fill(0);
    source_pending_location_creation_.fill(0);
    source_reload_anchor_={};
    source_reload_elapsed_=0;
    source_reload_started_=false;
}
void WorldSystem::select_source_active_locations(WorldPoint actor,float radius) noexcept {
    for(std::size_t i=0;i<map_markers_.size();++i){
        const auto& marker=map_markers_[i];
        const auto h=world_source::mapgen_hotspot(marker.cell_x,marker.cell_y);
        // 8480552636662138 shifts all Sprite514 by (+500,+500)
        // before the original distance-pick functions.
        const double dx=static_cast<double>(actor.x)-(h.x+500.0);
        const double dy=static_cast<double>(actor.y)-(h.y+500.0);
        source_active_locations_[i]=(dx*dx+dy*dy<=static_cast<double>(radius)*radius)?1:0;
    }
}
bool WorldSystem::start_source_location_reload(WorldPoint player) noexcept {
    clear_source_location_reload();
    if(!generation_complete() || !generation_is_map_ || map_markers_.empty() ||
       map_markers_.size()>source_active_locations_.size() ||
       !std::isfinite(player.x)||!std::isfinite(player.y))return false;
    select_source_active_locations(player,2800.0f);
    source_previously_loaded_locations_=source_active_locations_;
    if(source_active_location_events_ &&
       source_map_options_.map_static == kSourceMapStaticNone)
        source_pending_location_creation_=source_active_locations_;
    if(source_static_lazy_ && !refresh_static_map_locations()) return false;
    source_reload_anchor_=player;
    source_reload_started_=true;
    return true;
}
bool WorldSystem::update_source_location_reload(WorldPoint actor,float seconds) noexcept {
    if(!source_reload_started_ || !std::isfinite(actor.x)||!std::isfinite(actor.y)||
       !std::isfinite(seconds)||seconds<=0.0f)return false;
    // Root 583575774431491: Every 1 second AND distance(517,225)>400.
    source_reload_elapsed_+=seconds;
    if(source_reload_elapsed_<1.0f)return false;
    source_reload_elapsed_=std::fmod(source_reload_elapsed_,1.0f);
    const double dx=static_cast<double>(actor.x)-source_reload_anchor_.x;
    const double dy=static_cast<double>(actor.y)-source_reload_anchor_.y;
    if(dx*dx+dy*dy<=400.0*400.0)return false;
    // Source Reload_locations destroys previous anchor517 and spawns a
    // fresh one at 225 before erasing and creating selected locations.
    source_reload_anchor_=actor;
    const auto previous=source_active_locations_;
    select_source_active_locations(actor,1800.0f);
    if(source_static_lazy_){
        return refresh_static_map_locations();
    }
    // New-generation maps apply the source's transient instance lifetime
    // to the stable native cache. Earlier saves retain their prior behavior.
    if(source_category7_events_)replay_source_location_transitions(previous);
    if(source_active_location_events_){
        for(std::size_t i=0;i<map_markers_.size();++i){
            if(source_map_options_.map_static == kSourceMapStaticNone){
                if(previous[i] && !source_active_locations_[i]){
                    source_pending_location_creation_[i]=0;
                    if(i<source_ground_patches_.size())source_ground_patches_[i]={};
                }else if(!previous[i] && source_active_locations_[i])
                    source_pending_location_creation_[i]=1;
            }
        }
        const auto inactive=[&](const WorldScatterPatch& patch){return !source_location_active(patch.marker_index);};
        source_scatter_patches_.erase(std::remove_if(source_scatter_patches_.begin(),source_scatter_patches_.end(),inactive),source_scatter_patches_.end());
        source_pond_patches_.erase(std::remove_if(source_pond_patches_.begin(),source_pond_patches_.end(),inactive),source_pond_patches_.end());
    }
    return true;
}

void WorldSystem::replay_source_location_transitions(
    const std::array<std::uint8_t,kMaxSourceMapMarkers>& previous) noexcept {
    // Root erase_map_element 185349761267888 destroys each selected tree,
    // house roof/foundation, wall, door and their linked solids. These
    // instances have no persisted frame/opacity state in Array525 row5.
    // Car bodies are different: event 7367536008994206 explicitly stores
    // searched frame1 into element var3. Preserve cars and one-shot loot.
    // Stable native slots are retained to keep save IDs and indexes valid.
    const auto count=std::min(placements_.size(),original_sprite_states_.size());
    for(std::size_t i=0;i<count;++i){
        auto& p=placements_[i];
        if(!p.source_reload_marker || p.source_reload_marker>previous.size())continue;
        const auto owner=p.source_reload_marker-1;
        if(!previous[owner] || source_active_locations_[owner])continue;
        p.source_overlap_rejected=false;
        const auto linked_index=[&](std::uint64_t uid)->const WorldPlacement*{
            if(!(uid&(std::uint64_t{1}<<63)))return nullptr;
            const std::size_t index=placement_index_by_runtime_uid(uid);
            return index<placements_.size()?&placements_[index]:nullptr;
        };
        const auto tree=[](std::uint16_t obj){return obj==210 || world_source::source_tree_impact_point(obj)!=nullptr;};
        const auto* link=linked_index(p.linked_runtime_uid);
        const bool reset_tree=tree(p.object) || ((p.object==345 || p.object==348) && link && tree(link->object));
        const bool reset_door=p.object==349 || (p.object==348 && link && link->object==349);
        const bool reset_house=stage1::source_family_contains(1048,p.object) ||
            stage1::source_family_contains(1049,p.object) || p.object==346 || p.object==347;
        if(!reset_tree && !reset_door && !reset_house &&
           !(source_active_location_events_ && p.source_reload_randomize))continue;
        const auto& baseline=original_sprite_states_[i];
        apply_source_building_frame_geometry(p,baseline.animation,baseline.frame);
        p.source_animation=baseline.animation;
        p.source_frame=baseline.frame;
        p.opacity=baseline.opacity;
        p.layer=baseline.layer;
        p.source_variable_0=baseline.source_variable_0;
        p.source_pump_fraction=baseline.source_pump_fraction;
    }
    // Reset door collider transform as well as visibility after its
    // original frame0 is recreated. The collider belongs to this owner.
    for(auto& p:placements_){
        if(p.object!=349 || !p.source_reload_marker || p.source_reload_marker>previous.size())continue;
        const auto owner=p.source_reload_marker-1;
        if(!previous[owner] || source_active_locations_[owner])continue;
        const std::size_t solid_index=
            placement_index_by_runtime_uid(p.linked_runtime_uid);
        if(solid_index<placements_.size()){
            auto& solid=placements_[solid_index];
            if(solid.object==348 && solid.linked_runtime_uid==p.runtime_uid)
                (void)sync_source_door_solid_placement(p,solid);
        }
    }
    // Root create_map_element berry events 524169683856062 / etc. and
    // pump 3903561981802149 re-run Choose on each creation when var3=0.
    // First activation still uses the existing eager startup materialization;
    // only previously loaded and erased locations consume fresh draws here.
    if(!source_active_location_events_)for(auto& p:placements_){
        if(!p.source_reload_randomize || !p.source_reload_marker || p.source_reload_marker>previous.size())continue;
        const auto owner=p.source_reload_marker-1;
        if(previous[owner] || !source_active_locations_[owner] || !source_previously_loaded_locations_[owner])continue;
        if(p.object==296)p.source_frame=source_random_bounded(rng_,2u);
        else if(p.object==442){p.source_variable_0=100u+100u*source_random_bounded(rng_,2u);p.source_pump_fraction=0;}
    }
    for(std::size_t i=0;i<source_active_locations_.size();++i)
        if(source_active_locations_[i])source_previously_loaded_locations_[i]=1;
}
bool WorldSystem::execute_source_location_creation(items::GroundLootSystem& ground,
    std::uint8_t farmer_level) noexcept {
    if(!source_active_location_events_)return true;
    if(!source_reload_started_ || !generation_complete())return false;
    // Root normal-mode Trigger_spawn 723893136813997 destroys its marker.
    // Stable native tombstones preserve one-shot behavior across Continue.
    auto dispatch=[&](WorldPlacement& p)->bool{
        if(p.source_initial_loot_consumed)return true;
        if(p.source_secret_house_drop){
            if(ground.count()+3>items::kMaximumGroundLootItems)return false;
            for(const auto& pool:world_source::kSecretHouseDrops){
                const auto* point=world_source::source_house_image_point(
                    p.object,p.source_animation,p.source_frame,pool.point,0);
                if(!point)return false;
                const auto item=items::source_initial_item_after_default_unlocks(
                    pool.items[items::source_initial_loot_choice_index(rng_(),pool.count)]);
                if(!item || !items::source_item_exists(item))continue;
                const float x=p.x+(point->x-point->origin_x)*p.width;
                const float y=p.y+(point->y-point->origin_y)*p.height;
                if(!ground.add(items::source_new_loot_item(item,rng_,farmer_level),x,y))return false;
            }
            for(auto& other:placements_)
                if(other.source_secret_house_drop)other.source_initial_loot_consumed=true;
            return true;
        }
        if(p.object!=218 || !p.source_initial_loot_trigger ||
           !bounds_.contains({p.x,p.y}))return true;
        const auto before=rng_;
        const auto result=items::source_spawn_initial_loot_for_marker(ground,p,rng_,farmer_level);
        if(result==items::InitialBuildingLootResult::capacity_failure){
            rng_=before;
            return false;
        }
        p.source_initial_loot_consumed=true;
        return true;
    };
    const auto crash_loot=[](const WorldPlacement& p){
        return p.object==218 &&
            (p.source_uid==239697520904115ULL || p.source_uid==873380527087600ULL ||
             p.source_uid==571157701650261ULL || p.source_uid==629751421654089ULL ||
             p.source_uid==370030648544993ULL || p.source_uid==200882605382924ULL);
    };
    bool complete=true;
    for(auto& p:placements_)if(!p.source_reload_marker && !dispatch(p))complete=false;
    // Original create_map_location: Array525 element actions, terrain,
    // then crash branches, in the order the selected Mapgen514s are picked.
    for(std::size_t marker=0;marker<map_markers_.size();++marker){
        if(!source_active_locations_[marker])continue;
        const bool create=source_pending_location_creation_[marker]!=0 &&
            source_map_options_.map_static == kSourceMapStaticNone;
        for(auto& p:placements_){
            if(p.source_reload_marker!=marker+1 || crash_loot(p))continue;
            if(create && (p.object==210 || world_source::source_tree_impact_point(p.object))){
                // The source rejects the just-created tree against already
                // existing Sprite246/430/433, not against future elements.
                // Resident slots for later locations are not yet created.
                for(const auto& target:placements_){
                    if(target.object!=246 && target.object!=430 && target.object!=433)
                        continue;
                    if(!source_placement_active(target))continue;
                    if(target.source_reload_marker){
                        const auto owner=target.source_reload_marker-1;
                        if(owner==marker){
                            // Helicopter artwork is created after Array525
                            // element actions in this location, never before.
                            if(target.object==246 || &target>=&p)continue;
                        }else if(source_pending_location_creation_[owner])continue;
                    }
                    if(!world_source::source_tree_creation_rejects_overlap(p,target))continue;
                    p.source_overlap_rejected=true;
                    const auto uid=p.linked_runtime_uid;
                    const std::size_t solid_index=
                        placement_index_by_runtime_uid(uid);
                    if(solid_index<placements_.size()){
                        auto& solid=placements_[solid_index];
                        if((solid.object==345 || solid.object==348) &&
                           solid.linked_runtime_uid==p.runtime_uid)
                            solid.source_overlap_rejected=true;
                    }
                    break;
                }
            }
            if(create && p.source_reload_randomize){
                if(p.object==296)p.source_frame=source_random_bounded(rng_,2u);
                else if(p.object==442){p.source_variable_0=100u+100u*source_random_bounded(rng_,2u);p.source_pump_fraction=0;}
            }
            if(!dispatch(p))complete=false;
        }
        if(create){
            try {
                if(!build_source_location_terrain(marker))return false;
            }catch(const std::bad_alloc&){return false;}
            source_pending_location_creation_[marker]=0;
        }
        for(auto& p:placements_)
            if(p.source_reload_marker==marker+1 && crash_loot(p) && !dispatch(p))
                complete=false;
    }
    return complete;
}

bool WorldSystem::source_pond_overlaps(float x,float y,float half_extent) const noexcept {
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(half_extent)||half_extent<0)return false;
    for(const auto& patch:source_pond_patches_){
        if(!source_location_active(patch.marker_index))continue;
        const auto* marker=map_marker(patch.marker_index);
        if(!marker)continue;
        const auto center=world_source::mapgen_hotspot(marker->cell_x,marker->cell_y);
        const float l=(x-half_extent-center.x-patch.offset_x)/world_source::kPondTileSize;
        const float t=(y-half_extent-center.y-patch.offset_y)/world_source::kPondTileSize;
        const float r=(x+half_extent-center.x-patch.offset_x)/world_source::kPondTileSize;
        const float b=(y+half_extent-center.y-patch.offset_y)/world_source::kPondTileSize;
        if(r<0||b<0||l>world_source::kPondSide||t>world_source::kPondSide)continue;
        for(const auto& tile:patch.tiles){
            const int col=tile.local_index%world_source::kPondSide;
            const int row=tile.local_index/world_source::kPondSide;
            if(terrain::source_water_tile_overlaps_rect(tile.original_frame,l-col,t-row,r-col,b-row))
                return true;
        }
    }
    return false;
}

bool WorldSystem::source_pond_contains(float x,float y,bool solid_only) const noexcept {
    if(!std::isfinite(x)||!std::isfinite(y))return false;
    for(const auto& patch:source_pond_patches_){
        if(!source_location_active(patch.marker_index))continue;
        const auto* marker=map_marker(patch.marker_index);
        if(!marker)continue;
        const auto center=world_source::mapgen_hotspot(marker->cell_x,marker->cell_y);
        const float fx=(x-center.x-patch.offset_x)/world_source::kPondTileSize;
        const float fy=(y-center.y-patch.offset_y)/world_source::kPondTileSize;
        if(fx<0||fy<0||fx>=world_source::kPondSide||fy>=world_source::kPondSide)continue;
        const int col=static_cast<int>(fx),row=static_cast<int>(fy);
        const int index=row*world_source::kPondSide+col;
        for(const auto& tile:patch.tiles){
            if(tile.local_index!=index)continue;
            if(!solid_only||terrain::source_solid_tile_contains(
                208,tile.original_frame,fx-col,fy-row))return true;
        }
    }
    return false;
}
} // namespace minidayz
