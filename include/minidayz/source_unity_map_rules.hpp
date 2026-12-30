#pragma once

#include <cstdint>

namespace minidayz {

// Unity 3.0.2 world setup inputs. The defaults reproduce the original
// 16x16 campaign map used by the current 3DS New Game flow.
struct SourceMapOptions {
    std::int16_t map_big{0};       // 0 = 16x16, 1 = 32x32, 2 = 64x64
    std::int16_t map_loc_mult{2};  // MDZ_MP_join_world global default
    bool seed_pubg{false};         // Game_events SEED_pubg
    bool map_fs{false};            // Game_events map_fs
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

} // namespace minidayz
