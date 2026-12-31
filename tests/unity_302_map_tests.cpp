#include "minidayz/source_unity_map_data.hpp"
#include "minidayz/source_unity_map_rules.hpp"

#include <cassert>
#include <cstring>

using namespace minidayz;

namespace {
bool same(const char* a, const char* b) {
    return a && b && std::strcmp(a, b) == 0;
}
}

int main() {
    // Classic Unity 3.0.2 map setup defaults keep the old 16x16 layout.
    {
        const SourceMapOptions options{};
        assert(options.map_big == 0 && options.map_loc_mult == 2);
        assert(!options.seed_pubg && !options.map_fs);
        assert(options.map_static == kSourceMapStaticNone);
        const auto level0 = source_unity_map_rules(0, options);
        assert(level0.map_static == 0);
        assert(level0.isle_split == 0 && level0.map_three == 0);
        assert(level0.map_rows == 16 && level0.map_kx == 1);
        assert(level0.map_dy == 0 && level0.map_dx == 0);
        assert(level0.map_left_end == 15 && level0.map_right_start == 17);
        assert(level0.map_ext == 0);
        const auto level5 = source_unity_map_rules(5, options);
        assert(level5.isle_split == 1 && level5.map_three == 1);
        assert(level5.map_rows == 16 && level5.map_kx == 1);
        assert(level5.map_rx == 17350 && level5.map_ext == 0);
        assert(level5.map_cx == 35000 && level5.map_east == 52900);
        assert(level5.map_size_y == 50);
        assert(source_unity_map_layout_width(options) == 36850);
        assert(source_unity_map_layout_height(options) == 20000);
        SourceMapOptions big32{}; big32.map_big = 1;
        assert(source_unity_map_layout_width(big32) == 102400);
        assert(source_unity_map_layout_height(big32) == 70140);
        SourceMapOptions big64{}; big64.map_big = 2;
        assert(source_unity_map_layout_width(big64) == 102400);
        SourceMapOptions pubg64 = big64; pubg64.seed_pubg = true;
        assert(source_unity_map_layout_width(pubg64) == 36850);
        assert(source_unity_map_layout_height(pubg64) == 20000);
        assert(source_unity_map_static_name(0)[0] == '\0');
    }

    // Unity 3.0.2 menu extract selection event 224857992938750.
    {
        SourceMapMenuState state{};
        state.options.map_loc_mult = 3;
        state.options.map_fs = true;
        const auto on = source_unity_map_menu_apply(true, state);
        assert(on.ng_extract && on.options.map_big == 2);
        assert(on.options.map_loc_mult == 1);
        assert(!on.options.seed_pubg && on.options.map_fs);
        assert(on.options.map_static == kSourceMapStaticChernarus64);
        assert(on.map_static == kSourceMapStaticChernarus64);
        assert(on.mdz_extract == 1 && on.isle_roll_lvl == -1);
        assert(on.perk_tarkov == 1);
        assert(same(source_unity_map_static_name(on.map_static), "chernarus64"));
        assert(source_unity_map_layout_width(on.options) == 102400);
        assert(source_unity_map_layout_height(on.options) == 70140);
        const auto extract_rules = source_unity_map_rules(4, on.options);
        assert(extract_rules.map_static == kSourceMapStaticChernarus64);
        assert(extract_rules.map_big == 2 && extract_rules.isle_split == 1);
        assert(extract_rules.map_rows == 64 && extract_rules.map_kx == 4);
        assert(extract_rules.map_dy == 48960 && extract_rules.map_dx == 48960);
        assert(extract_rules.map_left_end == 63);
        assert(extract_rules.map_right_start == 65);
        assert(extract_rules.map_rx == 66310 && extract_rules.map_ext == 48960);
        assert(extract_rules.map_three == 1);
        assert(extract_rules.map_cx == 83960);
        assert(extract_rules.map_east == 101860);
        assert(extract_rules.map_size_x == 64 && extract_rules.map_size_y == 98);

        const auto off = source_unity_map_menu_apply(false, on);
        assert(!off.ng_extract && off.options.map_big == 2);
        assert(off.options.map_loc_mult == 1);
        assert(!off.options.seed_pubg && off.options.map_fs);
        assert(off.options.map_static == kSourceMapStaticNone);
        assert(off.map_static == kSourceMapStaticNone && off.mdz_extract == 0);
        assert(off.isle_roll_lvl == -1 && off.perk_tarkov == 1);
        assert(source_unity_map_static_name(off.map_static)[0] == '\0');

        SourceMapMenuState plain{};
        plain.options.map_big = 1;
        plain.options.map_loc_mult = 4;
        plain.options.seed_pubg = true;
        plain.mdz_extract = 1;
        plain.isle_roll_lvl = 4;
        plain.perk_tarkov = 1;
        const auto keep = source_unity_map_menu_apply(false, plain);
        assert(keep.options.map_big == 1 && keep.options.map_loc_mult == 4);
        assert(keep.options.seed_pubg && keep.mdz_extract == 0);
        assert(keep.isle_roll_lvl == 4 && keep.perk_tarkov == 1);
    }

    // Menu map-size cycle events 8891602108231515 / 8461146660057108.
    {
        SourceMapMenuState state{};
        state.options.map_loc_mult = 4;
        const auto first = source_unity_map_menu_cycle(state);
        assert(first.options.map_big == 1 && first.options.map_loc_mult == 4);
        assert(first.mp_loc_prev == 2);
        const auto second = source_unity_map_menu_cycle(first);
        assert(second.options.map_big == 2 && second.options.map_loc_mult == 1);
        assert(second.mp_loc_prev == 4);
        const auto third = source_unity_map_menu_cycle(second);
        assert(third.options.map_big == 0 && third.options.map_loc_mult == 4);
        assert(third.mp_loc_prev == 4);
    }

    // MDZ_round29 refresh event 8775954312446556.
    {
        const auto l3 = source_unity_map_round29_refresh(3, 17350);
        assert(l3.isle_split == 0 && l3.isle_rad_roll == 0 &&
               l3.isle_roll_lvl == 3);
        const auto l4 = source_unity_map_round29_refresh(4, 17350);
        assert(l4.isle_split == 1 && l4.isle_rad_roll == 1 &&
               l4.isle_roll_lvl == 4);
        const auto wide = source_unity_map_round29_refresh(4, 999999);
        assert(wide.isle_split == 0 && wide.isle_rad_roll == 0);
        const auto l5 = source_unity_map_round29_refresh(5, 66310);
        assert(l5.isle_split == 1 && l5.isle_rad_roll == 1 &&
               l5.isle_roll_lvl == 5);
    }

    // MDZ_round39_wide event 3554353293430330.
    {
        const auto classic0 = source_unity_map_wide_update(0, 17350, 0);
        assert(classic0.map_ext == 0 && classic0.map_three == 0);
        assert(classic0.map_cx == 999999 && classic0.map_east == 36350);
        const auto classic5 = source_unity_map_wide_update(1, 17350, 0);
        assert(classic5.map_ext == 0 && classic5.map_three == 1);
        assert(classic5.map_cx == 35000 && classic5.map_east == 52900);
        const auto split32 = source_unity_map_wide_update(1, 33670, 16320);
        assert(split32.map_ext == 16320 && split32.map_three == 1);
        assert(split32.map_cx == 51320 && split32.map_east == 69220);
        const auto split64 = source_unity_map_wide_update(1, 66310, 48960);
        assert(split64.map_ext == 48960 && split64.map_cx == 83960);
        assert(split64.map_east == 101860);
        const auto noext = source_unity_map_wide_update(0, 999999, 16320);
        assert(noext.map_ext == 0 && noext.map_three == 0);
        assert(noext.map_east == 36350);
    }

    // Unity 3.0.2 radiation event static-map guard and acid roll.
    {
        assert(source_unity_map_static_procedural_allowed(0));
        assert(!source_unity_map_static_procedural_allowed(1));
        assert(source_unity_map_needs_acid_roll(false, -1, 0));
        assert(!source_unity_map_needs_acid_roll(true, -1, 0));
        assert(source_unity_map_acid_roll(false, -1, 0, 0, 33) == 1);
        assert(source_unity_map_acid_roll(false, -1, 0, 0, 34) == 0);
        assert(source_unity_map_acid_roll(false, 2, 2, 1, 99) == 1);
    }

    // Generated map rule metadata from the decoded project.
    {
        static_assert(unity302_map::kUnity302MapSetupEventUid ==
                      3859276903081638ULL);
        static_assert(unity302_map::kUnity302MapMenuExtractEventUid ==
                      224857992938750ULL);
        static_assert(unity302_map::kUnity302MapUpdateEventUid ==
                      3554353293430330ULL);
        assert(unity302_map::kUnity302MapUnityWidth == 102400);
        assert(unity302_map::kUnity302MapUnityHeight == 70140);
        assert(unity302_map::kUnity302MapOldWidth == 36850);
        assert(unity302_map::kUnity302MapOldHeight == 20000);
        assert(unity302_map::kUnity302MapGenCellStride == 1020);
        assert(unity302_map::kUnity302MapGenHotspotOriginX == 700);
        assert(unity302_map::kUnity302MapGenHotspotOriginY == 320);
        assert(unity302_map::kUnity302MapAcidThreshold == 34);
        assert(unity302_map::kUnity302MapTerminalSprite == 1113);
        assert(unity302_map::kUnity302MapTerminalMinY == 1000);
        assert(unity302_map::kUnity302MapTerminalBaseMaxY == 16500);
    }

    // Decoded baked chernarus64 map data.
    {
        assert(unity_302_map_world_count() == 1);
        assert(unity_302_map_worlds()[0].id != nullptr);
        const auto* world = unity_302_map_find_world("chernarus64");
        assert(world != nullptr);
        assert(world == unity_302_map_chernarus64());
        assert(unity_302_map_find_world("missing") == nullptr);
        assert(unity_302_map_find_world(nullptr) == nullptr);
        assert(same(world->id, "chernarus64"));
        assert(same(world->name, "Chernarus"));
        assert(world->version == 3 && world->size == 64 && world->sea == 900);
        assert(same(world->baked_from, "one generated world"));
        assert(same(world->baked_at, "2026-11-07"));
        assert(world->draft_rev == 7);
        assert(same(world->r47_plan, "2026-11-07"));
        assert(same(world->r47_towns, "2026-11-07"));
        assert(world->r47_blocks == 100 && world->r47_edges == 99);
        assert(world->r47_loops == 4 && world->r47_gas == 14);
        assert(world->r47_bars == 7 && world->r47_hamlets == 30);
        assert(world->r47_cells == 233);
        assert(world->r47_added_count == 14 && world->r47_added != nullptr);
        assert(same(world->r47_added[0].name, "village building"));
        assert(world->r47_added[0].count == 1026);
        assert(same(world->r47_added[1].name, "fence"));
        assert(world->r47_added[1].count == 904);
        assert(same(world->r47_added[13].name, "road wreck"));
        assert(world->r47_added[13].count == 29);

        assert(world->cells != nullptr);
        assert(unity_302_map_cell(*world, 0, 0) == 2);
        assert(unity_302_map_cell(*world, 0, 63) == 900);
        assert(unity_302_map_cell(*world, 63, 0) == 900);
        assert(unity_302_map_cell(*world, 63, 63) == 900);
        assert(unity_302_map_cell(*world, -1, 0) == 900);
        assert(unity_302_map_cell(*world, 0, 64) == 900);
        std::size_t sea_cells = 0;
        for (int row = 0; row < 64; ++row)
            for (int col = 0; col < 64; ++col)
                if (unity_302_map_cell(*world, col, row) == 900) ++sea_cells;
        assert(sea_cells > 0 && sea_cells < 64 * 64);

        assert(unity_302_map_name_count(*world) == 114);
        const auto* names = unity_302_map_names(*world);
        assert(names != nullptr);
        assert(same(names[0].id, "Chernogorsk"));
        assert(same(names[0].ru, "Черногорск"));
        assert(same(names[0].type, "Capital"));
        assert(names[0].col == 28 && names[0].row == 54);
        const auto* novo = unity_302_map_find_name(*world, "Novodmitrovsk");
        assert(novo && same(novo->type, "Capital"));
        assert(novo->col == 47 && novo->row == 4);
        assert(unity_302_map_find_name(*world, "missing") == nullptr);
        assert(unity_302_map_find_name(*world, nullptr) == nullptr);
        for (std::size_t i = 0; i < world->name_count; ++i) {
            assert(names[i].id && names[i].ru && names[i].type);
            assert(names[i].col < 64 && names[i].row < 64);
        }

        assert(unity_302_map_place_count(*world) == 3200);
        assert(unity_302_map_element_count(*world) == 63319);
        assert(unity_302_map_tile_count(*world) == 77794);
        const auto* places = unity_302_map_places(*world);
        const auto* elements = unity_302_map_elements(*world);
        const auto* tiles = unity_302_map_tiles(*world);
        assert(places && elements && tiles);
        std::uint32_t next_element = 0;
        std::uint32_t next_tile = 0;
        std::size_t design_count = 0;
        std::size_t tpl_count = 0;
        for (std::size_t i = 0; i < world->place_count; ++i) {
            const auto& place = places[i];
            assert(place.col < 63 && place.row < 61);
            if (i > 0) {
                const auto& prev = places[i - 1];
                assert(prev.col < place.col ||
                       (prev.col == place.col && prev.row < place.row));
            }
            assert(place.element_offset == next_element);
            assert(place.tile_offset == next_tile);
            assert(unity_302_map_place_elements(*world, place) != nullptr);
            assert(unity_302_map_place_tiles(*world, place) != nullptr);
            next_element += place.element_count;
            next_tile += place.tile_count;
            design_count += unity_302_map_place_design_name(place) != nullptr;
            tpl_count += unity_302_map_place_tpl_name(place) != nullptr;
        }
        assert(next_element == world->element_count);
        assert(next_tile == world->tile_count);
        assert(design_count == 389 && tpl_count == 8);

        const auto* zero = unity_302_map_find_place(*world, 0, 0);
        assert(zero && zero == &places[0]);
        assert(zero->element_count == 18 && zero->tile_count == 0);
        assert(unity_302_map_place_design_name(*zero) == nullptr);
        assert(unity_302_map_place_tpl_name(*zero) == nullptr);
        const auto* zero_elements = unity_302_map_place_elements(*world, *zero);
        assert(zero_elements[0].var1 == 1 && zero_elements[0].var2 == 5);
        assert(zero_elements[0].x == -341 && zero_elements[0].y == -353);
        assert(zero_elements[0].var3 == 0 && zero_elements[0].var6 == 0);

        const auto* airfield = unity_302_map_find_place(*world, 49, 11);
        assert(airfield && airfield->element_count == 74);
        assert(airfield->tile_count == 80 && airfield->design == 0);
        assert(airfield->tpl == 1);
        assert(same(unity_302_map_place_tpl_name(*airfield), "airfield"));
        const auto* air_elements =
            unity_302_map_place_elements(*world, *airfield);
        assert(air_elements[0].var1 == 4 && air_elements[0].var2 == 9);
        assert(air_elements[0].x == -270 && air_elements[0].y == -70);
        assert(air_elements[0].var3 == 0 && air_elements[0].var6 == 0);
        assert(air_elements[73].var1 == 7 && air_elements[73].var2 == 128);
        assert(air_elements[73].x == -260 && air_elements[73].y == 100);
        const auto* air_tiles = unity_302_map_place_tiles(*world, *airfield);
        assert(air_tiles[0].family == 1066 && air_tiles[0].x == 430);
        assert(air_tiles[0].y == -110 && air_tiles[0].value == 15);

        const auto* five = unity_302_map_find_place(*world, 53, 11);
        assert(five != nullptr);
        const auto* five_elements = unity_302_map_place_elements(*world, *five);
        bool found_len5 = false;
        for (std::uint32_t i = 0; i < five->element_count; ++i) {
            const auto& e = five_elements[i];
            assert(e.var3 == 0 && e.var6 <= 6);
            if (e.var1 == 3 && e.var2 == 3 && e.x == -49 && e.y == -70 &&
                e.var6 == 0)
                found_len5 = true;
        }
        assert(found_len5);

        const auto* designed = unity_302_map_find_place(*world, 20, 1);
        assert(designed && designed->design == 1);
        assert(same(unity_302_map_place_design_name(*designed), "r47"));
        const auto* designed_empty = unity_302_map_find_place(*world, 23, 1);
        assert(designed_empty && designed_empty->design == 1);
        assert(designed_empty->tile_count == 0);
        assert(unity_302_map_find_place(*world, 63, 63) == nullptr);
        assert(unity_302_map_find_place(*world, -1, 0) == nullptr);

        for (std::size_t i = 0; i < world->tile_count; ++i)
            assert(tiles[i].family == 1066);
    }

    return 0;
}
