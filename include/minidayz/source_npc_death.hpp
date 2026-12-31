#pragma once
#include <cstddef>
#include <cstdint>

namespace minidayz::stage1 {

// Root Game_events NPC death event 5981886151615424, decoded from
// data.deobfuscated.js (old Construct source) and checked against the Unity
// 3.0.2 project_decoded.json reference.
//
// Root condition: object 1062 (the source zed actor/controller family owner)
// has instance variable 0 <= 0, and the trigger is object 1062.
// The event has no root actions; its ordered child events do the cleanup,
// corpse/death animation, drop spawning, marker decrement and kill credit.
//
// Decoded source command ids used here:
//   53 Destroy, 69 call function (Spawn_drop / Player_check_targets),
//   73 SpawnAnotherObject, 87 SubtractFromInstanceVariable,
//   88 SetInstanceVariable, 99 SetScale, 122 AddGlobal,
//   160 SetAnimation, 325 set behavior enabled (Turret).
//
// Every Spawn_drop call in the Unity 3.0.2 death event wraps its pool id in
//   (fr_on == 1 ? -1 : pool)
// while the old Construct death event passes the pool id directly. The old
// behaviour is source_npc_death_drop_pool(pool, false); pass fr_on == 1 to
// get the Unity 3.0.2 disabled-drop value (-1).
//
// Undecoded details deliberately kept explicit instead of guessed:
//   - System expression 295 is used in the corpse start-frame expressions.
//     Its exact semantics are not decoded; the raw expression text is kept
//     on each corpse row.
//   - System expression 326 is used for Unity 3.0.2 global fanger_next
//     (`[19,326,[0,600]]`); its exact semantics are not decoded.
//   - Object 400 instance variable 8 comparison to string "ws_" is kept as
//     a boolean input to the helper; the meaning of "ws_" is not decoded.
//   - The meanings of kill flags 1062.var5 and 1062.var7 are not decoded.
//     The event awards one kill and XP independently for each flag == 1.
//   - Object 608/hp bar linkage (`608.var0 == 1062.var0`) and linked object
//     1414 cleanup (`1414.var0 == [20,400,151,false,null]`) are decoded as
//     source conditions; the gameplay meaning of those linked objects is not.
//   - Unity 3.0.2 adds multiplayer calls (MDZNet.inst.tkKeyDrop and
//     MDZVault.zedDeath) to the destroy branches. They are excluded from
//     this single-player Step 1-3 data header.

inline constexpr std::uint64_t kSourceNpcDeathEventUid = 5981886151615424ULL;
inline constexpr std::uint64_t kSourceNpcSpawnDropFunctionUid = 5418835019314848ULL;
inline constexpr std::uint16_t kSourceNpcDeathActorObject = 1062;
inline constexpr std::uint8_t kSourceNpcDeathHealthVariable = 0;
inline constexpr std::uint8_t kSourceNpcDeathTypeVariable = 3;
inline constexpr std::uint8_t kSourceNpcDeathKillFlagA = 5;
inline constexpr std::uint8_t kSourceNpcDeathKillFlagB = 7;
inline constexpr std::uint16_t kSourceNpcDeathMarkerObject = 216;
inline constexpr std::uint8_t kSourceNpcDeathMarkerCounterVariable = 0;
inline constexpr std::uint8_t kSourceNpcDeathMarkerStateVariable = 3;
inline constexpr std::int8_t kSourceNpcDeathMarkerCounterDelta = -1;
inline constexpr std::uint16_t kSourceNpcDeathHpBarObject = 608;
inline constexpr std::uint16_t kSourceNpcDeathLinkedCleanupObject = 1414;
inline constexpr std::uint16_t kSourceNpcDeathWsExtraCorpseObject = 1421;
// Unity 3.0.2 controller 400 type 16 cleanup child 343069269298407
// spawns object 772 from corpse 782 and sets its scale to 0.75.
inline constexpr std::uint16_t kSourceNpcDeath400Type16ExtraObject = 772;
inline constexpr float kSourceNpcDeath400Type16ExtraScale = 0.75f;
inline constexpr float kSourceNpcDeathNearPlayerDistance = 500.0f;
inline constexpr float kSourceNpcDeathDropYOffset = 15.0f;
inline constexpr float kSourceNpcDeathType31Scale = 1.1f;
inline constexpr std::uint32_t kSourceNpcDeathCharUnlockGoal = 5;
inline constexpr std::uint32_t kSourceNpcDeathSaiga12UnlockGoal = 155;
inline constexpr std::uint32_t kSourceNpcDeathGround719CountVariable = 6;
inline constexpr std::uint32_t kSourceNpcDeathGround719StateVariable = 5;
inline constexpr std::int32_t kSourceNpcDeathGround719StateValue = -1;
inline constexpr std::uint8_t kSourceNpcDeathGround719CountMin = 10;
inline constexpr std::uint8_t kSourceNpcDeathGround719CountMax = 30;

// Per-controller death cleanup (root children 3272260674718994 for 256,
// 804007681414056 for 720, 9734571940412876 for 279, 9930876758120665 for
// 400 and 887276524055684 for 719).
struct SourceNpcDeathController {
    std::uint16_t controller_object;
    // Source expression [21, controller, false, null, N] used to identify the
    // owning 216 marker: N is 1 for 256/720/279/400 and 2 for 719.
    std::uint8_t marker_lookup_index;
    bool disables_turret;
    bool destroys_controller;
    bool destroys_actor_1062;
    bool calls_player_check_targets;
    bool destroys_linked_1414;
    bool clears_linked_hp_bar_608;
};

inline constexpr SourceNpcDeathController kSourceNpcDeathControllers[] = {
    {256, 1, true, true, true, true, false, true},
    {720, 1, true, true, true, true, false, true},
    {279, 1, true, true, true, true, false, true},
    {400, 1, true, true, true, true, true, true},
    {719, 2, true, true, true, true, false, true},
};
inline constexpr std::size_t kSourceNpcDeathControllerCount =
    sizeof(kSourceNpcDeathControllers) / sizeof(kSourceNpcDeathControllers[0]);

inline constexpr const SourceNpcDeathController* source_npc_death_controller(
    std::uint16_t controller_object) noexcept {
    for (const auto& entry : kSourceNpcDeathControllers)
        if (entry.controller_object == controller_object) return &entry;
    return nullptr;
}

// Corpse/death sprite spawned by [1062, 73, [4, corpse], items_on_ground].
// Row keys are controller object + source 1062.var3 value/range.
struct SourceNpcDeathCorpse {
    std::uint16_t controller_object;
    std::uint8_t zed_type_min;
    std::uint8_t zed_type_max;
    std::uint16_t corpse_object;
    const char* layer;
    // nullptr when the source branch has no SetAnimation action.
    const char* animation;
    // Non-null only for controller 400 types 30..31 (object 1863): the
    // source ternary is (var3 == 31 ? "die" : "die1"). animation holds
    // "die1"; this field holds "die".
    const char* animation_at_max_type;
    // Exact source start-frame expression; system expression 295 is not
    // decoded beyond the choose(1,2) / literal arguments in this string.
    const char* start_frame_expression;
    // 0.0f when the branch has no SetScale action.
    float scale;
    // Controller 400 type 21 sets marker 216.var3 = 0 in child
    // 593247515795195 when the owning marker exists.
    bool resets_marker_state;
};

inline constexpr SourceNpcDeathCorpse kSourceNpcDeathCorpses[] = {
    // Controller 256 (event branch 3272260674718994).
    {256, 1, 1, 219, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 2, 2, 598, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 3, 3, 599, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 4, 4, 594, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 5, 5, 596, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 6, 6, 601, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 12, 12, 717, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 18, 18, 933, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 19, 19, 957, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {256, 20, 20, 983, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    // Controller 720 (event branch 804007681414056).
    {720, 13, 13, 721, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    // Controller 279 (event branch 9734571940412876).
    {279, 6, 6, 222, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    // Type 7 spawns corpse 595 only; no SetAnimation action exists.
    {279, 7, 7, 595, "items_on_ground", nullptr, nullptr, nullptr, 0.0f, false},
    {279, 8, 8, 592, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {279, 9, 9, 1251, "items_on_ground", "die", nullptr,
     "[19,295,[[0,1]]]", 1.1f, false},
    // Unity 3.0.2 addition: type 26 spawns corpse 1888, no SetAnimation.
    {279, 26, 26, 1888, "items_on_ground", nullptr, nullptr, nullptr, 0.0f, false},
    // Controller 400 (event branch 9930876758120665).
    {400, 9, 9, 403, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {400, 10, 10, 606, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {400, 11, 11, 607, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {400, 16, 16, 782, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {400, 21, 21, 1317, "items_on_ground", "die", nullptr, nullptr, 1.1f, true},
    {400, 22, 22, 1332, "items_on_ground", "die", nullptr, nullptr, 1.1f, false},
    {400, 24, 24, 1415, "items_on_ground", "die", nullptr, nullptr, 0.0f, false},
    // Unity 3.0.2 addition: type 25 spawns corpse 1883, no SetAnimation.
    {400, 25, 25, 1883, "items_on_ground", nullptr, nullptr, nullptr, 0.0f, false},
    // Unity 3.0.2 addition: types >= 30 spawn corpse 1863. Source animation
    // is chosen by var3: type 30 -> "die1", type 31 -> "die"; SetScale 1.1.
    {400, 30, 31, 1863, "items_on_ground", "die1", "die", nullptr, 1.1f, false},
    // Controller 719 (event branch 887276524055684).
    {719, 14, 14, 731, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {719, 15, 15, 733, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {719, 17, 17, 887, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {719, 20, 20, 965, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
    {719, 23, 23, 1378, "items_on_ground", "die", nullptr,
     "[19,295,[[19,82,[[0,1],[0,2]]]]]", 0.0f, false},
};
inline constexpr std::size_t kSourceNpcDeathCorpseCount =
    sizeof(kSourceNpcDeathCorpses) / sizeof(kSourceNpcDeathCorpses[0]);

inline constexpr const SourceNpcDeathCorpse* source_npc_death_corpse(
    std::uint16_t controller_object, std::uint8_t zed_type) noexcept {
    for (const auto& entry : kSourceNpcDeathCorpses)
        if (entry.controller_object == controller_object &&
            zed_type >= entry.zed_type_min && zed_type <= entry.zed_type_max)
            return &entry;
    return nullptr;
}

inline constexpr const char* source_npc_death_corpse_animation(
    const SourceNpcDeathCorpse& entry, std::uint8_t zed_type) noexcept {
    if (entry.animation_at_max_type && zed_type == entry.zed_type_max)
        return entry.animation_at_max_type;
    return entry.animation;
}

// Source 216 marker release condition used by every controller branch:
// if the owning 216 marker exists, 216.var0 -= 1; Player_check_targets is
// called (immediately for 256/279/400/719, in child 580507223345143 for 720).
inline constexpr std::int8_t source_npc_death_marker_delta(
    bool marker_exists) noexcept {
    return marker_exists ? kSourceNpcDeathMarkerCounterDelta : 0;
}

inline constexpr bool source_npc_death_resets_marker_state(
    std::uint16_t controller_object, std::uint8_t zed_type) noexcept {
    return controller_object == 400 && zed_type == 21;
}

// Unity 3.0.2 extra corpse 1421 for controller 400 type 24 when 400.var8
// equals "ws_" (child 641091556461498 of 678884448680612).
inline constexpr std::uint16_t source_npc_death_ws_extra_corpse(
    std::uint16_t controller_object, std::uint8_t zed_type,
    bool var8_equals_ws) noexcept {
    return controller_object == 400 && zed_type == 24 && var8_equals_ws
        ? kSourceNpcDeathWsExtraCorpseObject : 0;
}

// ---------------------------------------------------------------------------
// Kill credit and progression (root children 901084120280919 and 761535533598242).
// ---------------------------------------------------------------------------
// 901084120280919 requires 1062.var5 == 1:
//   Stats_Zeds_killed += 1
//   expierence_points += XP(var3)
//   child 740992638725574: if SEED_RUN == 0 -> char_unlock_4_progress += 1
//     grandchild 356553868081767: if char_unlock_4_progress == 5 -> unlock_char_4
//   child 842256894503887: if Difficulty in {Veteran, Regular, Legend}
//     -> saiga12_unlock_progress += 1
//     grandchild 366478423959972: if saiga12_unlock_progress >= 155
//       -> unlock_wpn_saiga12
// 761535533598242 requires 1062.var7 == 1:
//   Stats_Zeds_killed += 1
//   expierence_points += XP(var3)
//
// XP expression (old and Unity 3.0.2 are identical):
//   [18, [12, [21,1062,false,null,3], [0,21]], [0,150],
//        [18, [12, [21,1062,false,null,3], [0,21]], [0,50], [0,8]]]
// Both nested comparisons test var3 == 21, so the inner 50 branch is
// unreachable: type 21 -> 150, every other type -> 8.
inline constexpr std::uint32_t kSourceNpcDeathXpType21 = 150;
inline constexpr std::uint32_t kSourceNpcDeathXpOther = 8;
inline constexpr std::uint32_t kSourceNpcDeathXpUnreachableBranch = 50;
inline constexpr std::uint32_t source_npc_death_xp(
    std::uint8_t zed_type) noexcept {
    return zed_type == 21 ? kSourceNpcDeathXpType21
                          : kSourceNpcDeathXpOther;
}

inline constexpr const char* kSourceNpcDeathSaigaDifficulties[] = {
    "Veteran", "Regular", "Legend"
};
inline constexpr std::size_t kSourceNpcDeathSaigaDifficultyCount =
    sizeof(kSourceNpcDeathSaigaDifficulties) /
    sizeof(kSourceNpcDeathSaigaDifficulties[0]);

struct SourceNpcDeathKillReward {
    std::uint32_t zed_kill_increment;
    std::uint32_t experience_increment;
    bool seed_run_char_unlock_progress;
    bool saiga12_unlock_progress;
};

inline constexpr SourceNpcDeathKillReward source_npc_death_kill_reward(
    std::uint8_t zed_type, bool kill_flag_var5, bool kill_flag_var7,
    bool seed_run, bool difficulty_regular_veteran_legend) noexcept {
    const std::uint32_t flags = (kill_flag_var5 ? 1u : 0u) +
                                (kill_flag_var7 ? 1u : 0u);
    return {flags, flags * source_npc_death_xp(zed_type),
            kill_flag_var5 && !seed_run,
            kill_flag_var5 && difficulty_regular_veteran_legend};
}

inline constexpr bool source_npc_death_unlocks_char4(
    std::uint32_t char_unlock_4_progress) noexcept {
    return char_unlock_4_progress == kSourceNpcDeathCharUnlockGoal;
}

inline constexpr bool source_npc_death_unlocks_saiga12(
    std::uint32_t saiga12_unlock_progress) noexcept {
    return saiga12_unlock_progress >= kSourceNpcDeathSaiga12UnlockGoal;
}

// ---------------------------------------------------------------------------
// Spawn_drop calls (function event 5418835019314848).
// ---------------------------------------------------------------------------
inline constexpr int source_npc_death_drop_pool(int pool,
                                                bool fr_on) noexcept {
    return fr_on ? -1 : pool;
}

// Probability divisor convention used by the tables below:
//   1  = always
//   2  = random(100) < 50
//   7  = choose(0,1,2,3,4,5,6) <= 1  (1/7; the 279 branch uses < 1 = choose==0)
//   3  = choose(0,1,2) == 1          (1/3)
//   10 = choose(1..10) == 1          (1/10)
struct SourceNpcDeathDirectDrop {
    std::uint16_t controller_object;
    std::uint8_t zed_type_min;
    std::uint8_t zed_type_max;
    std::uint16_t pool;
    std::uint8_t probability_divisor;
    std::int8_t x_offset;
    bool requires_near_player; // distance(player 181, zed 1062) <= 500
    bool requires_seed_td0;    // global SEED_TD == 0
    bool requires_400_var8_ws; // Unity 3.0.2 type24 child 641091556461498
};

inline constexpr SourceNpcDeathDirectDrop kSourceNpcDeathDirectDrops[] = {
    {256, 18, 18, 100, 1, 0, true, true, false},
    // Controller 279 type 26 issues two separate Spawn_drop(21) calls.
    {279, 26, 26, 21, 1, 0, false, false, false},
    {279, 26, 26, 21, 1, 0, false, false, false},
    {400, 21, 21, 710, 1, 0, false, false, false},
    {400, 21, 21, 758, 1, 0, false, false, false},
    {400, 22, 22, 29, 1, 0, false, false, false},
    {400, 22, 22, 138, 1, 0, false, false, false},
    // Unity 3.0.2 controller 400 type >= 30 (child 180431376691619).
    {400, 30, 31, 138, 1, 0, false, false, false},
    {400, 30, 31, 855, 1, -12, false, false, false},
    {400, 30, 31, 855, 1, 12, false, false, false},
    {400, 30, 31, 758, 1, 0, false, false, false},
    {400, 30, 31, 870, 2, -16, false, false, false},
    // Unity 3.0.2 controller 400 type 24 when 400.var8 == "ws_".
    {400, 24, 24, 6, 1, 0, false, false, true},
    {400, 24, 24, 216, 1, 0, false, false, true},
};
inline constexpr std::size_t kSourceNpcDeathDirectDropCount =
    sizeof(kSourceNpcDeathDirectDrops) / sizeof(kSourceNpcDeathDirectDrops[0]);

// Random choose(pool list) fallback drops.
inline constexpr std::uint8_t kSourceNpcDeathPools256[] = {
    2, 6, 33, 8, 9, 30, 20, 2, 6, 33, 8, 9, 30, 26, 20, 13, 58, 16, 17, 138
};
inline constexpr std::size_t kSourceNpcDeathPools256Count =
    sizeof(kSourceNpcDeathPools256) / sizeof(kSourceNpcDeathPools256[0]);

inline constexpr std::uint8_t kSourceNpcDeathPools720[] = {
    2, 6, 33, 8, 9, 30, 18, 20, 2, 6, 33, 8, 9, 30, 26, 20, 13, 58, 16, 17, 138
};
inline constexpr std::size_t kSourceNpcDeathPools720Count =
    sizeof(kSourceNpcDeathPools720) / sizeof(kSourceNpcDeathPools720[0]);

inline constexpr std::uint8_t kSourceNpcDeathPools279[] = {
    3, 11, 12, 14, 15, 69, 21, 20, 43, 34, 58, 100
};
inline constexpr std::size_t kSourceNpcDeathPools279Count =
    sizeof(kSourceNpcDeathPools279) / sizeof(kSourceNpcDeathPools279[0]);

inline constexpr std::uint8_t kSourceNpcDeathPools400[] = {
    2, 6, 33, 8, 9, 30, 26, 20, 2, 6, 33, 8, 9, 30, 18, 20, 13, 58, 16, 17, 138
};
inline constexpr std::size_t kSourceNpcDeathPools400Count =
    sizeof(kSourceNpcDeathPools400) / sizeof(kSourceNpcDeathPools400[0]);

// Unity 3.0.2 controller 400 type 25 (node 690078811485795).
inline constexpr std::uint8_t kSourceNpcDeathPools400Type25[] = {
    11, 13, 14, 15, 17, 101, 138, 105, 106
};
inline constexpr std::size_t kSourceNpcDeathPools400Type25Count =
    sizeof(kSourceNpcDeathPools400Type25) /
    sizeof(kSourceNpcDeathPools400Type25[0]);

struct SourceNpcDeathChooseRule {
    std::uint16_t controller_object;
    std::uint8_t zed_type_min;
    std::uint8_t zed_type_max;
    const std::uint8_t* pools;
    std::size_t pool_count;
    const std::uint8_t* excluded_types;
    std::size_t excluded_count;
    std::uint8_t probability_divisor;
    bool requires_near_player;
    bool requires_seed_td0;
};

inline constexpr std::uint8_t kSourceNpcDeath400ExcludedTypes[] = {
    21, 22, 24, 25
};

inline constexpr SourceNpcDeathChooseRule kSourceNpcDeathChooseRules[] = {
    {256, 0, 255, kSourceNpcDeathPools256, kSourceNpcDeathPools256Count,
     nullptr, 0, 7, true, true},
    {720, 0, 255, kSourceNpcDeathPools720, kSourceNpcDeathPools720Count,
     nullptr, 0, 7, true, true},
    {279, 0, 255, kSourceNpcDeathPools279, kSourceNpcDeathPools279Count,
     nullptr, 0, 7, true, true},
    {400, 0, 255, kSourceNpcDeathPools400, kSourceNpcDeathPools400Count,
     kSourceNpcDeath400ExcludedTypes,
     sizeof(kSourceNpcDeath400ExcludedTypes) /
         sizeof(kSourceNpcDeath400ExcludedTypes[0]),
     7, true, true},
    {400, 25, 25, kSourceNpcDeathPools400Type25,
     kSourceNpcDeathPools400Type25Count, nullptr, 0, 1, false, false},
};
inline constexpr std::size_t kSourceNpcDeathChooseRuleCount =
    sizeof(kSourceNpcDeathChooseRules) /
    sizeof(kSourceNpcDeathChooseRules[0]);

inline constexpr bool source_npc_death_choose_rule_applies(
    const SourceNpcDeathChooseRule& rule, std::uint8_t zed_type) noexcept {
    if (zed_type < rule.zed_type_min || zed_type > rule.zed_type_max)
        return false;
    for (std::size_t i = 0; i < rule.excluded_count; ++i)
        if (rule.excluded_types[i] == zed_type) return false;
    return true;
}

inline constexpr const SourceNpcDeathChooseRule* source_npc_death_choose_rule(
    std::uint16_t controller_object, std::uint8_t zed_type) noexcept {
    for (const auto& rule : kSourceNpcDeathChooseRules)
        if (rule.controller_object == controller_object &&
            source_npc_death_choose_rule_applies(rule, zed_type))
            return &rule;
    return nullptr;
}

// Controller 719 death drops keyed by controller 719.var8 == 1..11:
//   fixed ground item object (items_on_ground at zed x, y + 15), then
//   Spawn_drop(pool_one_in_three) at 1/3 chance and, when non-zero,
//   Spawn_drop(pool_one_in_ten) at 1/10 chance.
// The fixed ground item gets var6 = random(10..30) and var5 = -1.
struct SourceNpcDeath719Drop {
    std::uint8_t var8;
    std::uint16_t ground_object;
    std::uint16_t pool_one_in_three;
    std::uint16_t pool_one_in_ten;
};

inline constexpr SourceNpcDeath719Drop kSourceNpcDeath719Drops[] = {
    {1, 39, 12, 126},
    {2, 71, 12, 126},
    {3, 113, 69, 126},
    {4, 52, 15, 0},
    {5, 54, 15, 0},
    {6, 53, 14, 0},
    {7, 45, 11, 0},
    {8, 112, 69, 0},
    {9, 117, 12, 0},
    {10, 70, 17, 0},
    {11, 140, 100, 0},
};
inline constexpr std::size_t kSourceNpcDeath719DropCount =
    sizeof(kSourceNpcDeath719Drops) / sizeof(kSourceNpcDeath719Drops[0]);

inline constexpr const SourceNpcDeath719Drop* source_npc_death_719_drop(
    std::uint8_t var8) noexcept {
    for (const auto& entry : kSourceNpcDeath719Drops)
        if (entry.var8 == var8) return &entry;
    return nullptr;
}

} // namespace minidayz::stage1
