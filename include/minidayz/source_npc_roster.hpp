#pragma once
// Decoded Construct Spawn_NPC roster (event 180375540292947, function
// 149528699891902) from data.deobfuscated.js, checked against Unity 3.0.2
// project data. Spawn_NPC Param3 (argument index 2) selects one of these
// spawn types. Only real source body objects are listed; no art or body
// variants are invented. A zero health value means the source branch does
// not assign a constant body health through SetInstanceVariable.
#include "minidayz/source_equipment_animation.hpp"

#include <cstdint>
#include <cstring>

namespace minidayz {

enum class SourceNpcKind : std::uint8_t {
    none = 0,
    zombie,
    animal,
    survivor,
};

struct SourceNpcSpawnDef {
    std::uint8_t spawn_type{};
    std::uint16_t controller{};
    std::uint16_t bodies[6]{};
    std::uint8_t body_count{};
    // Decoded health constant (body var0 for zombies, body var1 for
    // animals). 0 means the branch has no constant and the native fallback
    // health is kept.
    float health{};
    // Decoded controller var9 (dodge enabled) for source types 17 and 19.
    bool dodge_enabled{};
    // Spawn branch requires the source Zombies_active_riot global (type 5).
    bool riot_locked{};
    SourceNpcKind kind{SourceNpcKind::none};
};

// Source order is not numeric for the last entries; lookup scans by type.
inline constexpr SourceNpcSpawnDef kSourceNpcRoster[] = {
    { 1, 256, {600, 206, 582, 583, 586, 587}, 6,  60.0f, false, false, SourceNpcKind::zombie},
    { 2,   0, {0, 0, 0, 0, 0, 0},             0,   0.0f, false, false, SourceNpcKind::none},
    { 3, 400, {401, 588, 589, 0, 0, 0},       3,  80.0f, false, false, SourceNpcKind::zombie},
    { 4, 719, {886, 0, 0, 0, 0, 0},           1, 100.0f, false, false, SourceNpcKind::zombie},
    { 5, 256, {932, 0, 0, 0, 0, 0},           1, 200.0f, false, true,  SourceNpcKind::zombie},
    { 6, 715, {716, 0, 0, 0, 0, 0},           1,   0.0f, false, false, SourceNpcKind::zombie},
    { 7, 256, {718, 0, 0, 0, 0, 0},           1,  80.0f, false, false, SourceNpcKind::zombie},
    { 8, 400, {783, 0, 0, 0, 0, 0},           1, 120.0f, false, false, SourceNpcKind::zombie},
    { 9, 279, {221, 584, 585, 0, 0, 0},       3, 100.0f, false, false, SourceNpcKind::zombie},
    {10, 719, {729, 0, 0, 0, 0, 0},           1, 120.0f, false, false, SourceNpcKind::zombie},
    {11, 719, {732, 0, 0, 0, 0, 0},           1, 175.0f, false, false, SourceNpcKind::zombie},
    {12, 850, {849, 0, 0, 0, 0, 0},           1,   0.0f, false, false, SourceNpcKind::zombie},
    {13, 475, {476, 0, 0, 0, 0, 0},           1,  50.0f, false, false, SourceNpcKind::animal},
    {14, 478, {479, 0, 0, 0, 0, 0},           1,  75.0f, false, false, SourceNpcKind::animal},
    {15, 615, {616, 0, 0, 0, 0, 0},           1,  15.0f, false, false, SourceNpcKind::animal},
    {16, 935, {934, 0, 0, 0, 0, 0},           1,   0.0f, false, false, SourceNpcKind::zombie},
    {17, 256, {956, 0, 0, 0, 0, 0},           1,  50.0f, true,  false, SourceNpcKind::zombie},
    {18, 719, {964, 0, 0, 0, 0, 0},           1, 100.0f, false, false, SourceNpcKind::zombie},
    {19, 256, {982, 0, 0, 0, 0, 0},           1, 120.0f, true,  false, SourceNpcKind::zombie},
    {20, 478, {479, 0, 0, 0, 0, 0},           1,  75.0f, false, false, SourceNpcKind::animal},
    {21,1221, {1222, 0, 0, 0, 0, 0},          1,   5.0f, false, false, SourceNpcKind::animal},
    {22, 279, {1250, 0, 0, 0, 0, 0},          1, 500.0f, false, false, SourceNpcKind::zombie},
    {23, 400, {1316, 0, 0, 0, 0, 0},          1,   0.0f, false, false, SourceNpcKind::zombie},
    {24, 400, {1331, 0, 0, 0, 0, 0},          1,   0.0f, false, false, SourceNpcKind::zombie},
    {25, 719, {1376, 0, 0, 0, 0, 0},          1, 100.0f, false, false, SourceNpcKind::zombie},
    {26, 475, {476, 0, 0, 0, 0, 0},           1, 500.0f, false, false, SourceNpcKind::animal},
    {27,1221, {1222, 0, 0, 0, 0, 0},          1,  20.0f, false, false, SourceNpcKind::animal},
    {28, 400, {1413, 0, 0, 0, 0, 0},          1,   0.0f, false, false, SourceNpcKind::zombie},
    {29, 829, {829, 0, 0, 0, 0, 0},           1,   0.0f, false, false, SourceNpcKind::survivor},
    {30, 400, {1882, 0, 0, 0, 0, 0},          1,   0.0f, false, false, SourceNpcKind::zombie},
    // Unity 3.0.2 type 31 branch sets body 1886 var0 (health) to 100.
    {31, 279, {1886, 0, 0, 0, 0, 0},          1, 100.0f, false, false, SourceNpcKind::zombie},
};

inline constexpr std::size_t kSourceNpcRosterCount =
    sizeof(kSourceNpcRoster) / sizeof(kSourceNpcRoster[0]);

inline const SourceNpcSpawnDef* source_npc_roster(std::uint8_t spawn_type) noexcept {
    for (std::size_t i = 0; i < kSourceNpcRosterCount; ++i)
        if (kSourceNpcRoster[i].spawn_type == spawn_type)
            return &kSourceNpcRoster[i];
    return nullptr;
}

enum class SourceNpcDirection : std::uint8_t { down, up, left, right };
enum class SourceNpcPose : std::uint8_t { idle, walk, run, attack, dodge };

struct SourceNpcAnimationMatch {
    std::uint16_t index{};
    std::uint32_t frame{};
    bool found{};
};

namespace detail {
inline bool source_npc_name_equal(const char* a, const char* b) noexcept {
    if (!a || !b) return false;
    while (*a && *b) {
        char ca = *a++, cb = *b++;
        if (ca >= 'A' && ca <= 'Z') ca = static_cast<char>(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = static_cast<char>(cb - 'A' + 'a');
        if (ca != cb) return false;
    }
    return *a == *b;
}
inline bool source_npc_find_animation_index(
    std::uint16_t object, const char* name, std::uint16_t& index) noexcept {
    if (!name || !name[0]) return false;
    const auto* begin = stage1::kAnimations;
    const auto* end = begin + stage1::kAnimationCount;
    const auto* it = begin;
    while (it != end && it->object < object) ++it;
    std::uint16_t i = 0;
    for (; it != end && it->object == object; ++it, ++i) {
        if (source_npc_name_equal(it->name, name)) {
            index = i;
            return true;
        }
    }
    return false;
}
inline SourceNpcAnimationMatch source_npc_find_pose(
    std::uint16_t object, std::uint8_t pose, std::uint8_t direction,
    float elapsed) noexcept {
    static constexpr const char* kDirections[] = {"down", "up", "left", "right"};
    static constexpr const char* kPoses[] = {"idle_", "walk_", "run_", "attack_", "dodge_"};
    // Fallback names preserve the source body's own available poses. No
    // frame from another object is substituted when a pose is absent.
    static constexpr std::uint8_t kFallbacks[5][4] = {
        // idle: idle_dir, idle_down
        {0, 0, 255, 255},
        // walk: walk_dir, run_dir, idle_dir
        {1, 2, 0, 255},
        // run: run_dir, walk_dir, idle_dir
        {2, 1, 0, 255},
        // attack: attack_dir, walk_dir, run_dir, idle_dir
        {3, 1, 2, 0},
        // dodge: dodge_dir only (walkers have no dodge art)
        {4, 255, 255, 255},
    };
    char name[32]{};
    const auto* begin = stage1::kAnimations;
    const auto* end = begin + stage1::kAnimationCount;
    const auto* it = begin;
    while (it != end && it->object < object) ++it;
    const auto* object_end = it;
    while (object_end != end && object_end->object == object) ++object_end;
    if (it == object_end) return {};
    for (std::uint8_t attempt = 0; attempt < 4; ++attempt) {
        const std::uint8_t mode = kFallbacks[pose][attempt];
        if (mode == 255) break;
        const char* dir = kDirections[direction & 3u];
        if (pose == 0 && attempt > 0) dir = "down";
        std::size_t length = 0;
        const char* prefix = kPoses[mode];
        while (prefix[length] && length + 1 < sizeof(name)) {
            name[length] = prefix[length];
            ++length;
        }
        std::size_t d = 0;
        while (dir[d] && length + 1 < sizeof(name)) name[length++] = dir[d++];
        name[length] = '\0';
        std::uint16_t index = 0;
        for (const auto* scan = it; scan != object_end; ++scan, ++index) {
            if (source_npc_name_equal(scan->name, name)) {
                SourceNpcAnimationMatch result{};
                result.index = index;
                result.frame = stage1::source_animation_frame_at_time(*scan, elapsed);
                result.found = true;
                return result;
            }
        }
    }
    return {};
}
} // namespace detail

// Resolve a body animation by its source name, so bodies with different
// animation orders (886 has walk then attack; 1882 has an A row; animals
// have idle/run only) animate with their own original frame metadata.
inline SourceNpcAnimationMatch source_npc_pose_animation(
    std::uint16_t object, SourceNpcPose pose, SourceNpcDirection direction,
    float elapsed_seconds) noexcept {
    return detail::source_npc_find_pose(object,
        static_cast<std::uint8_t>(pose), static_cast<std::uint8_t>(direction),
        elapsed_seconds);
}

// Source animation index of a body pose (used for native animation state).
inline bool source_npc_pose_index(std::uint16_t object, SourceNpcPose pose,
                                  SourceNpcDirection direction,
                                  std::uint16_t& index) noexcept {
    const auto match = detail::source_npc_find_pose(object,
        static_cast<std::uint8_t>(pose), static_cast<std::uint8_t>(direction), 0.0f);
    if (!match.found) return false;
    index = match.index;
    return true;
}

} // namespace minidayz
