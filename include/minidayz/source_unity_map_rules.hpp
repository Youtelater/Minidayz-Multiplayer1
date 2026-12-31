#pragma once

#include <cstdint>

namespace minidayz {

inline constexpr std::int16_t kSourceMapStaticNone = 0;
inline constexpr std::int16_t kSourceMapStaticChernarus64 = 1;
inline constexpr int kSourceUnityMapOldWidth = 36850;
inline constexpr int kSourceUnityMapOldHeight = 20000;
inline constexpr int kSourceUnityMapUnityWidth = 102400;
inline constexpr int kSourceUnityMapUnityHeight = 70140;

// Unity 3.0.2 world setup inputs. The defaults reproduce the original
// 16x16 campaign map used by the current 3DS New Game flow.
struct SourceMapOptions {
    std::int16_t map_big{0};       // 0 = 16x16, 1 = 32x32, 2 = 64x64
    std::int16_t map_loc_mult{2};  // MDZ_MP_join_world global default
    bool seed_pubg{false};         // Game_events SEED_pubg
    bool map_fs{false};            // Game_events map_fs
    std::int16_t map_static{kSourceMapStaticNone}; // 0 none, 1 chernarus64
};

// Derived values of Unity 3.0.2 Game_events event 3859276903081638 (the same
// action list is duplicated as event 6153349823496056). The event sets map
// globals when the Map layout starts and SEED_TD == 0.
struct SourceUnityMapRules {
    std::int32_t current_level{};
    std::int32_t map_big{};
    std::int32_t map_loc_mult{};
    bool seed_pubg{};
    bool map_fs{};
    std::int32_t map_static{};
    std::int32_t isle_split{};
    std::int32_t map_rows{};
    std::int32_t map_dy{};
    std::int32_t map_dx{};
    std::int32_t map_kx{};
    std::int32_t map_left_end{};
    std::int32_t map_right_start{};
    std::int32_t map_skip_col{};
    std::int32_t map_last_row{};
    std::int32_t map_rx{};
    std::int32_t map_cols_gen{};
    std::int32_t map_size_x{};
    std::int32_t map_size_y{};
    std::int32_t map_ext{};
    std::int32_t map_three{};
    std::int32_t map_cx{};
    std::int32_t map_east{};
};

// Source system expression 342 is min(a, b) (old Player event 752404218580088
// computes TimeAvalible = min(Foodlimit, Waterlimit)).
inline std::int32_t source_unity_map_min(std::int32_t a,
                                         std::int32_t b) noexcept {
    return a < b ? a : b;
}

// Evaluate all 41 actions in source order. previous_map_ext is the value of
// the persistent map_ext global before this event runs (default 0 on a fresh
// game). It is read once by map_cols_gen before map_ext is rewritten.
inline SourceUnityMapRules source_unity_map_rules(
    std::int32_t current_level, const SourceMapOptions& options,
    std::int32_t previous_map_ext = 0) noexcept {
    SourceUnityMapRules r{};
    r.current_level = current_level;
    r.map_big = options.map_big;
    r.map_loc_mult = options.map_loc_mult;
    r.seed_pubg = options.seed_pubg;
    r.map_fs = options.map_fs;
    r.map_static = options.map_static;
    const std::int32_t loc = options.map_loc_mult < 1
        ? 1 : source_unity_map_min(4, options.map_loc_mult);
    const bool big_enabled = options.map_big >= 1 && !options.seed_pubg;

    // Source order matches actions 4443762471913843..2757145038489164.
    r.isle_split = current_level < 4 ? 0
        : (current_level == 4 ? 1
        : (options.map_big == 0 ? 1
        : (options.seed_pubg ? 1 : 1)));
    r.map_rows = big_enabled
        ? ((options.map_big == 2 && r.isle_split == 0) ? 64 : 32) : 16;
    r.map_dy = big_enabled
        ? ((options.map_big == 2 && r.isle_split == 0) ? 48960 : 16320) : 0;
    r.map_dx = (big_enabled && r.isle_split == 0)
        ? (options.map_big == 2 ? 48960 : 16320) : 0;
    r.map_kx = big_enabled
        ? (r.isle_split == 1 ? source_unity_map_min(2, loc)
        : ((options.map_big == 2 && r.isle_split == 0) ? loc * 4 : loc)) : 1;
    r.map_left_end = r.isle_split == 1 ? 15 : r.map_rows - 1;
    r.map_right_start = r.map_dx > 0 ? 99999 : 17;
    r.map_skip_col = r.map_dx > 0 ? -1 : 16;
    r.map_last_row = r.map_rows - 1;
    r.map_rx = r.map_dx > 0 ? 999999 : 17350;
    r.map_cols_gen = r.isle_split == 1
        ? (options.map_fs ? 16 : 16 + previous_map_ext / 1020) : r.map_rows;
    r.map_size_x = r.map_rows;
    r.map_size_y = r.isle_split == 1 ? 33 : r.map_rows;

    if (r.isle_split == 1 && options.map_big == 1 && !options.seed_pubg) {
        r.map_dx = 16320;
        r.map_kx = loc;
        r.map_left_end = 31;
        r.map_right_start = 33;
        r.map_skip_col = 32;
        r.map_rx = 33670;
    }
    if (r.isle_split == 1 && options.map_big == 2 && !options.seed_pubg) {
        r.map_rows = 64;
        r.map_dy = 48960;
        r.map_dx = 48960;
        r.map_kx = loc * 4;
        r.map_left_end = 63;
        r.map_skip_col = 64;
        r.map_right_start = 65;
        r.map_rx = 66310;
        r.map_cols_gen = 64;
        r.map_size_x = 64;
        r.map_size_y = 81;
        r.map_last_row = 63;
    }
    r.map_ext = r.map_rx < 99999 ? r.map_rx - 17350
        : (r.map_dx > 16320 ? r.map_dx - 16320 : 0);
    if (r.isle_split == 1 && options.map_big == 1 && !options.seed_pubg) {
        r.map_cols_gen = 32;
        r.map_size_y = 49;
    }
    r.map_ext = r.map_rx < 99999 ? r.map_rx - 17350
        : (r.map_dx > 16320 ? r.map_dx - 16320 : 0);
    r.map_three = r.isle_split == 1 ? 1 : 0;
    r.map_cx = r.map_three == 1 ? r.map_rx + 17650 : 999999;
    r.map_east = r.map_three == 1 ? r.map_cx + 17900 : 36350 + r.map_ext;
    r.map_size_y = r.map_three == 1 ? r.map_right_start + 33 : r.map_size_y;
    return r;
}

// The event's first action draws random(100) only when acid is enabled and
// isle_roll_lvl differs from CurrentLevel. random_100 is [0, 100).
inline bool source_unity_map_needs_acid_roll(bool mp_no_acid,
                                             std::int32_t previous_isle_roll_lvl,
                                             std::int32_t current_level) noexcept {
    return !mp_no_acid && previous_isle_roll_lvl != current_level;
}

inline std::int32_t source_unity_map_acid_roll(
    bool mp_no_acid, std::int32_t previous_isle_roll_lvl,
    std::int32_t current_level, std::int32_t previous_isle_rad_roll,
    std::int32_t random_100) noexcept {
    if (mp_no_acid) return 0;
    if (previous_isle_roll_lvl != current_level)
        return random_100 < 34 ? 1 : 0;
    return previous_isle_rad_roll;
}

// Unity 3.0.2 map_static global is an empty string for the classic map and
// "chernarus64" for the extracted static map (MDZ_round43 / MDZ_static_map).
inline constexpr const char* source_unity_map_static_name(
    std::int32_t map_static) noexcept {
    return map_static == kSourceMapStaticChernarus64 ? "chernarus64" : "";
}

// Unity 3.0.2 menu extract selection event 224857992938750. When ng_extract
// is 1 the event sets the static map, map_big=2, map_loc_mult=1,
// SEED_pubg=0, isle_roll_lvl=-1 and perk_tarkov=1; when it is 0 the
// map_static and mdz_extract globals are cleared and the other values stay.
struct SourceMapMenuState {
    SourceMapOptions options{};
    std::int16_t map_static{kSourceMapStaticNone};
    std::int16_t mdz_extract{0};
    std::int16_t isle_roll_lvl{-1};
    std::int16_t perk_tarkov{0};
    std::int16_t mp_loc_prev{2}; // MDZ_map64 global default
    bool ng_extract{false}; // Menu_Events extract toggle
};

inline constexpr SourceMapMenuState source_unity_map_menu_apply(
    bool ng_extract, const SourceMapMenuState& current) noexcept {
    SourceMapMenuState result = current;
    result.ng_extract = ng_extract;
    if (ng_extract) {
        result.options.map_static = kSourceMapStaticChernarus64;
        result.options.map_big = 2;
        result.options.map_loc_mult = 1;
        result.options.seed_pubg = false;
        result.map_static = kSourceMapStaticChernarus64;
        result.mdz_extract = 1;
        result.isle_roll_lvl = -1;
        result.perk_tarkov = 1;
    } else {
        result.options.map_static = kSourceMapStaticNone;
        result.map_static = kSourceMapStaticNone;
        result.mdz_extract = 0;
    }
    return result;
}

// Unity 3.0.2 Menu_Events 8891602108231515 / 8461146660057108 map size cycle.
inline constexpr SourceMapMenuState source_unity_map_menu_cycle(
    const SourceMapMenuState& current) noexcept {
    SourceMapMenuState result = current;
    const std::int32_t old_big = current.options.map_big;
    if (old_big == 1) result.mp_loc_prev = current.options.map_loc_mult;
    if (old_big == 1)
        result.options.map_loc_mult = 1;
    else if (old_big == 2)
        result.options.map_loc_mult = current.mp_loc_prev;
    result.options.map_big = static_cast<std::int16_t>(
        (old_big + 1) % 3);
    return result;
}

// MDZ_round29 event 8775954312446556 refresh on level load.
struct SourceMapRound29State {
    std::int32_t isle_split{};
    std::int32_t isle_rad_roll{};
    std::int32_t isle_roll_lvl{};
};

inline constexpr SourceMapRound29State source_unity_map_round29_refresh(
    std::int32_t current_level, std::int32_t map_rx) noexcept {
    SourceMapRound29State result{};
    result.isle_split = current_level < 4 ? 0
        : (map_rx < 99999 ? 1 : 0);
    result.isle_rad_roll = result.isle_split;
    result.isle_roll_lvl = current_level;
    return result;
}

// MDZ_round39_wide event 3554353293430330 map extension update.
struct SourceMapWideUpdate {
    std::int32_t map_ext{};
    std::int32_t map_three{};
    std::int32_t map_cx{};
    std::int32_t map_east{};
};

inline constexpr SourceMapWideUpdate source_unity_map_wide_update(
    std::int32_t isle_split, std::int32_t map_rx,
    std::int32_t map_dx) noexcept {
    SourceMapWideUpdate result{};
    result.map_ext = map_rx < 99999 ? map_rx - 17350
        : (map_dx > 16320 ? map_dx - 16320 : 0);
    result.map_three = isle_split == 1 ? 1 : 0;
    result.map_cx = result.map_three == 1 ? map_rx + 17650 : 999999;
    result.map_east = result.map_three == 1 ? result.map_cx + 17900
        : 36350 + result.map_ext;
    return result;
}

// Unity 3.0.2 map layout size. The classic 16x16 map keeps the old port
// bounds; 32x32/64x64 and the extracted chernarus64 map use the decoded
// 102400x70140 Unity Map layout.
inline constexpr bool source_unity_map_uses_unity_layout(
    const SourceMapOptions& options) noexcept {
    return options.map_static == kSourceMapStaticChernarus64 ||
        (options.map_big >= 1 && !options.seed_pubg);
}

inline constexpr int source_unity_map_layout_width(
    const SourceMapOptions& options) noexcept {
    return source_unity_map_uses_unity_layout(options)
        ? kSourceUnityMapUnityWidth : kSourceUnityMapOldWidth;
}

inline constexpr int source_unity_map_layout_height(
    const SourceMapOptions& options) noexcept {
    return source_unity_map_uses_unity_layout(options)
        ? kSourceUnityMapUnityHeight : kSourceUnityMapOldHeight;
}

// Unity 3.0.2 radiation event 389956509163909 adds map_static == "" to
// every picked site branch; static chernarus64 skips those picks.
inline constexpr bool source_unity_map_static_procedural_allowed(
    std::int32_t map_static) noexcept {
    return source_unity_map_static_name(map_static)[0] == '\0';
}

} // namespace minidayz
