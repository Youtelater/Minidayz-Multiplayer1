#include "minidayz/npc_system.hpp"
#include "minidayz/source_combat_extra.hpp"
#include "minidayz/source_equipment_animation.hpp"
#include "minidayz/source_npc_roster.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace minidayz {
namespace {
float clamp_delta(float value) noexcept {
    if (!std::isfinite(value) || value <= 0.0f) return 0.0f;
    // Keep autonomous actors on the same measured simulation clock as the
    // survivor when 3DS rendering takes more than 50 ms per frame.
    return std::min(value, 0.25f);
}
std::uint32_t next_random(std::uint32_t& state) noexcept {
    if (state == 0) state = 0x9e3779b9u;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}
float random_unit(std::uint32_t& state) noexcept {
    return static_cast<float>(next_random(state) & 0x00ffffffu) / 16777215.0f;
}
float random_range(std::uint32_t& state, float minimum, float maximum) noexcept {
    return minimum + (maximum - minimum) * random_unit(state);
}
bool random_first_of_two(std::uint32_t& state) noexcept {
    // Source choose(1,2)==1.
    return (next_random(state) & 1u) == 0u;
}
std::uint32_t random_choose_four(std::uint32_t& state) noexcept {
    // Source choose(1,2,3,4).
    return 1u + next_random(state) % 4u;
}
float random_symmetric(std::uint32_t& state, float radius) noexcept {
    return (random_unit(state) * 2.0f - 1.0f) * radius;
}

// Decoded controller 256 / z_walker values (Step 6).
constexpr float kDegreesPerRadian = 57.2957795130823208768f;
constexpr float kRadiansPerDegree = 0.01745329251994329577f;
constexpr float kMainLookRange = 335.0f;
constexpr float kMainLookHalfAngle = 90.0f; // "Cone of view" 180
constexpr float kShortLookRange = 70.0f;    // "Cone of view" 360
constexpr float kTurretRange = 335.0f;
constexpr float kTurretDefaultRotateSpeed = 600.0f;
constexpr float kAttackSpeedMin = 90.0f;
constexpr float kAttackSpeedMax = 100.0f;
constexpr float kWarnSpeedMin = 80.0f;
constexpr float kWarnSpeedMax = 90.0f;
constexpr float kWarnPositionJitter = 50.0f;
constexpr float kWalkTimerMin = 4.0f;
constexpr float kWalkTimerMax = 9.0f;
constexpr float kWanderSpeed = 20.0f;
constexpr float kWanderHoldSeconds = 3.0f;
constexpr float kWarnMode0Seconds = 2.0f;
constexpr float kWarnMode1Seconds = 1.0f;
constexpr float kDodgeSpeed = 300.0f;
constexpr float kDodgeAcceleration = -600.0f;
constexpr float kDodgeSeconds = 0.5f;
constexpr float kDodgeAngleJitter = 80.0f;
constexpr float kDodgeMinDistance = 50.0f;
constexpr float kDodgeMaxDistance = 400.0f;
constexpr float kRunAnimationDistance = 51.0f;
constexpr float kNightChaseDistance = 175.0f;
constexpr float kBodyHalfExtent = 15.0f; // 30 x 30 source bodies and player boxes
constexpr float kLookStepPixels = 8.0f;

float normalize_angle(float angle) noexcept {
    if (!std::isfinite(angle)) return 0.0f;
    angle = std::fmod(angle, 360.0f);
    return angle < 0.0f ? angle + 360.0f : angle;
}
float rotate_toward(float current, float target, float maximum_step) noexcept {
    if (!(maximum_step > 0.0f) || !std::isfinite(maximum_step))
        return normalize_angle(current);
    float difference = normalize_angle(target - current);
    if (difference > 180.0f) difference -= 360.0f;
    if (std::fabs(difference) <= maximum_step) return normalize_angle(target);
    return normalize_angle(current +
        (difference > 0.0f ? maximum_step : -maximum_step));
}
enum class FacingSector : std::uint8_t { right, down, left, up };
FacingSector sector_for_angle(float angle_deg) noexcept {
    const float angle = normalize_angle(angle_deg);
    if (angle >= 45.0f && angle < 135.0f) return FacingSector::down;
    if (angle >= 135.0f && angle < 225.0f) return FacingSector::left;
    if (angle >= 225.0f && angle < 315.0f) return FacingSector::up;
    return FacingSector::right;
}
SourceNpcDirection npc_direction(FacingSector sector) noexcept {
    switch (sector) {
    case FacingSector::down: return SourceNpcDirection::down;
    case FacingSector::up: return SourceNpcDirection::up;
    case FacingSector::left: return SourceNpcDirection::left;
    case FacingSector::right: default: return SourceNpcDirection::right;
    }
}
bool pose_index(std::uint16_t object, SourceNpcPose pose,
                FacingSector sector, std::uint8_t& index) noexcept {
    std::uint16_t found = 0;
    if (!source_npc_pose_index(object, pose, npc_direction(sector), found))
        return false;
    index = static_cast<std::uint8_t>(found);
    return true;
}
bool overlaps_target(const NpcActor& actor, float x, float y) noexcept {
    return std::fabs(actor.x - x) < 2.0f * kBodyHalfExtent &&
           std::fabs(actor.y - y) < 2.0f * kBodyHalfExtent;
}
bool line_clear(NpcCollisionQuery blocked, void* context,
                float x1, float y1, float x2, float y2) noexcept {
    if (!blocked) return true;
    const float dx = x2 - x1, dy = y2 - y1;
    const float distance = std::hypot(dx, dy);
    if (!(distance > 0.001f)) return true;
    // Sample every <= 8 px across the full segment, including both
    // endpoints, so short-range walls are never skipped.
    const int steps = std::max(1, static_cast<int>(
        std::ceil(distance / kLookStepPixels)));
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        if (blocked(context, x1 + dx * t, y1 + dy * t)) return false;
    }
    return true;
}
bool main_look_sees(const NpcActor& actor, float player_x, float player_y,
                    NpcCollisionQuery blocked, void* context) noexcept {
    const float dx = player_x - actor.x, dy = player_y - actor.y;
    const float distance = std::hypot(dx, dy);
    if (distance > kMainLookRange) return false;
    if (distance > 0.001f) {
        const float target = normalize_angle(
            std::atan2(dy, dx) * kDegreesPerRadian);
        float difference = std::fabs(normalize_angle(target - actor.angle_deg));
        if (difference > 180.0f) difference = 360.0f - difference;
        if (difference > kMainLookHalfAngle) return false;
    }
    return line_clear(blocked, context, actor.x, actor.y, player_x, player_y);
}
bool short_look_sees(const NpcActor& actor, float player_x, float player_y,
                     NpcCollisionQuery blocked, void* context) noexcept {
    const float dx = player_x - actor.x, dy = player_y - actor.y;
    if (std::hypot(dx, dy) > kShortLookRange) return false;
    return line_clear(blocked, context, actor.x, actor.y, player_x, player_y);
}
void set_attack_bullet(NpcActor& actor, bool enabled) noexcept {
    if (actor.attack_bullet_enabled == enabled) return;
    actor.attack_bullet_enabled = enabled;
    actor.attack_distance = 0.0f;
}
void enter_chase(NpcActor& actor) noexcept {
    actor.chase = true;
    set_attack_bullet(actor, true);
    actor.turret_enabled = true;
    actor.warn_bullet_enabled = false;
    actor.walking = false;
}
// warn_zed 87027259076358: mode 0 teleports +-50 px, mode 1 keeps position.
bool warn_actor(NpcActor& actor, float x, float y, std::uint8_t mode) noexcept {
    if (actor.chase || actor.warned || actor.attacking) return false;
    if (mode == 0) {
        actor.x = x + random_symmetric(actor.random_state, kWarnPositionJitter);
        actor.y = y + random_symmetric(actor.random_state, kWarnPositionJitter);
        actor.walking = false;
        actor.warn_speed = random_range(actor.random_state,
            kWarnSpeedMin, kWarnSpeedMax);
        actor.warn_acceleration = 0.0f;
        actor.warn_bullet_enabled = true;
        actor.warned = true;
        actor.warn_seconds = kWarnMode0Seconds;
    } else {
        actor.angle_deg = random_range(actor.random_state, 0.0f, 360.0f);
        actor.walking = false;
        actor.warn_speed = random_range(actor.random_state,
            kWarnSpeedMin, kWarnSpeedMax);
        actor.warn_acceleration = 0.0f;
        actor.warn_bullet_enabled = true;
        actor.warned = true;
        actor.warn_seconds = kWarnMode1Seconds;
    }
    return true;
}
// Zed_dodge 300662354922573 / 450741097959761.
void start_dodge(NpcActor& actor, float x, float y) noexcept {
    actor.dodging = true;
    actor.x = x;
    actor.y = y;
    // Zed_dodge action 504148447857151 is choose(80,-80), not a uniform
    // -80..80 jitter. Draw one value and select the first/second argument.
    const bool first_choice = random_first_of_two(actor.random_state);
    actor.angle_deg = normalize_angle(actor.angle_deg +
        (first_choice ? kDodgeAngleJitter : -kDodgeAngleJitter));
    set_attack_bullet(actor, false);
    actor.warn_bullet_enabled = true;
    actor.warn_speed = kDodgeSpeed;
    actor.warn_acceleration = kDodgeAcceleration;
    actor.turret_enabled = false;
    actor.dodge_seconds = kDodgeSeconds;
}
float ai_damage(const NpcAiContext& ai, std::uint8_t damage_type) noexcept {
    switch (damage_type) {
    case 2: return ai.zed_army_damage;
    case 3: return ai.zed_fast_damage;
    default: return ai.zed_damage;
    }
}
void move_actor(NpcActor& actor, float dt, NpcCollisionQuery blocked,
                void* context) noexcept {
    float speed = 0.0f;
    if (actor.attack_bullet_enabled) {
        speed = actor.attack_speed;
        actor.attack_distance += speed * dt;
    } else if (actor.warn_bullet_enabled) {
        actor.warn_speed = std::max(0.0f,
            actor.warn_speed + actor.warn_acceleration * dt);
        speed = actor.warn_speed;
    } else {
        return;
    }
    if (!(speed > 0.0f)) return;
    const float radians = actor.angle_deg * kRadiansPerDegree;
    const float step_x = std::cos(radians) * speed * dt;
    const float step_y = std::sin(radians) * speed * dt;
    constexpr float kCollisionRadius = 5.0f;
    const auto is_blocked = [&](float x, float y) noexcept {
        return blocked && blocked(context, x, y);
    };
    if (!is_blocked(actor.x + step_x - kCollisionRadius, actor.y) &&
        !is_blocked(actor.x + step_x + kCollisionRadius, actor.y))
        actor.x += step_x;
    if (!is_blocked(actor.x, actor.y + step_y - kCollisionRadius) &&
        !is_blocked(actor.x, actor.y + step_y + kCollisionRadius))
        actor.y += step_y;
}
void update_actor_animation(NpcActor& actor, float dt) noexcept {
    bool has_pose = false;
    std::uint8_t wanted = actor.animation_index;
    const FacingSector sector = sector_for_angle(actor.angle_deg);
    // Only bodies with original dodge_* animations (956/982) enter this
    // branch; the six walker bodies keep the previous authored pose.
    if (actor.dodging && pose_index(actor.source_object, SourceNpcPose::dodge,
                                    sector, wanted)) {
        has_pose = true;
    }
    if (!has_pose && actor.attacking &&
        pose_index(actor.source_object, SourceNpcPose::attack, sector, wanted))
        has_pose = true;
    if (!has_pose && !actor.attacking &&
        (actor.chase || actor.warned) && !actor.walking && !actor.dodging &&
        pose_index(actor.source_object,
            actor.attack_distance > kRunAnimationDistance
                ? SourceNpcPose::run : SourceNpcPose::walk, sector, wanted))
        has_pose = true;
    if (!has_pose && !actor.chase && !actor.warned && !actor.attacking &&
        pose_index(actor.source_object,
            actor.walking ? SourceNpcPose::walk : SourceNpcPose::idle,
            sector, wanted))
        has_pose = true;
    if (!has_pose) return;
    if (actor.animation_index != wanted) {
        actor.animation_index = wanted;
        actor.animation_elapsed = 0.0f;
    }
    actor.animation_elapsed += dt;
    actor.animation_frame = stage1::source_object_animation_frame(
        actor.source_object, actor.animation_index, actor.animation_elapsed);
}
std::uint16_t body_for_skin(std::uint8_t skin_id) noexcept {
    switch (skin_id) {
    case 1: return 600;
    case 2: return 206;
    case 3: return 582;
    case 4: return 583;
    case 5: return 586;
    case 6: return 587;
    default: return 0;
    }
}
std::uint64_t stable_spawn_uid(const WorldPlacement& placement) noexcept {
    // Legacy/imported placements without a runtime instance ID use
    // stable source coordinates/object as an identity fallback. Never
    // substitute a shared original event ACTION UID for instance identity.
    std::uint32_t x{}, y{};
    std::memcpy(&x, &placement.x, sizeof(x));
    std::memcpy(&y, &placement.y, sizeof(y));
    std::uint64_t value = (static_cast<std::uint64_t>(x) << 32) | y;
    value ^= static_cast<std::uint64_t>(placement.object) * 0x9e3779b97f4a7c15ULL;
    value ^= value >> 30;
    value *= 0xbf58476d1ce4e5b9ULL;
    value ^= value >> 27;
    value *= 0x94d049bb133111ebULL;
    value ^= value >> 31;
    return value ? value : 0x6d696e696461797au;
}
}

bool NpcSystem::initialize(const WorldSystem& world) noexcept {
    reset();
    try {
        // Object 216 is the source zed_resp placement marker emitted by the
        // original generate_location event sheet. Spawn_NPC's Skin_id=0 path
        // selects one of its six original body variants.
        for (std::size_t i = 0; i < world.placement_count(); ++i) {
            const auto* placement = world.placement(i);
            if (!placement || placement->object != 216) continue;
            // Source UID identifies the Construct CREATE ACTION, not
            // its individual runtime instance. Several original
            // helicopter/zombie markers share one action UID. Seeding
            // each NPC from that UID cloned their skin and wander offset,
            // stacking distinct generated zombies at the same location.
            // Native WorldSystem assigns a stable unique runtime_uid to
            // each original instance; preserve source_uid for provenance.
            const std::uint64_t uid = placement->runtime_uid != 0
                ? placement->runtime_uid : stable_spawn_uid(*placement);
            if (!spawn_at(placement->x, placement->y, 0.0f, 0, uid)) {
                reset();
                return false;
            }
            actors_.back().spawn_source_object = placement->object;
        }
    } catch (...) {
        reset();
        return false;
    }
    return true;
}

bool NpcSystem::initialize_streamed() noexcept {
    reset();
    return true;
}

std::size_t NpcSystem::update_source_markers(
    WorldSystem& world, float player_x, float player_y) noexcept {
    if (!std::isfinite(player_x) || !std::isfinite(player_y) ||
        !world.generation_complete())
        return 0;
    // Zed_check 4887856514204788: only markers within 1500 px of the
    // survivor are considered. The source marker is consumed once
    // (216.var0 = 1 inside Spawn_NPC).
    constexpr float kSpawnRadius = 1500.0f;
    constexpr float kSpawnRadiusSq = kSpawnRadius * kSpawnRadius;
    struct OrdinaryChoice { std::uint8_t type; float offset; };
    // Decoded Zed_check Spawn_NPC call rows for ordinary markers. Type 2
    // has no body (ground object 723 only), type 5 needs the riot global,
    // and Unity 3.0.2 bodies 1882/1886 have no rows in the old atlas, so
    // those are not selected here.
    static constexpr OrdinaryChoice kOrdinary[] = {
        {1, 100.0f}, {1, 250.0f}, {1, 350.0f}, {1, 400.0f},
        {1, 500.0f}, {1, 500.0f}, {3, 100.0f}, {3, 250.0f},
        {3, 400.0f}, {3, 500.0f}, {4, 100.0f}, {4, 350.0f},
        {4, 500.0f}, {6, 100.0f}, {6, 250.0f}, {6, 500.0f},
        {7, 350.0f}, {7, 500.0f}, {8, 500.0f}, {9, 400.0f},
        {10, 100.0f}, {11, 350.0f}, {12, 1.0f}, {16, 250.0f},
        {16, 400.0f}, {17, 100.0f}, {17, 350.0f}, {18, 250.0f},
        {18, 350.0f}, {18, 400.0f}, {18, 500.0f}, {19, 400.0f},
        {22, 350.0f}, {23, 1.0f}, {24, 100.0f}, {25, 500.0f},
        {28, 100.0f}, {28, 250.0f},
    };
    std::size_t spawned = 0;
    for (std::size_t i = 0; i < world.placement_count(); ++i) {
        const auto* marker = world.placement(i);
        if (!marker || marker->object != 216 || marker->runtime_uid == 0)
            continue;
        if (marker->source_variable_0 != 0) continue;
        const float dx = marker->x - player_x;
        const float dy = marker->y - player_y;
        if (dx * dx + dy * dy > kSpawnRadiusSq) continue;
        std::uint32_t state = static_cast<std::uint32_t>(
            marker->runtime_uid ^ (marker->runtime_uid >> 32) ^ 0x9e3779b9u);
        if (state == 0) state = 0x6d2b79f5u;
        std::uint8_t type = 1;
        float offset = 350.0f;
        if (marker->source_variable_2 == 1) {
            // Bandit marker created by event 683004278691408.
            type = 29;
            offset = 350.0f;
        } else if (marker->source_variable_2 == 7) {
            // Airfield guard marker events choose type 12 or 23 with the
            // source Spawn_offset 1.
            type = (next_random(state) & 1u) ? 12u : 23u;
            offset = 1.0f;
        } else {
            const auto& pick = kOrdinary[
                next_random(state) % (sizeof(kOrdinary) / sizeof(kOrdinary[0]))];
            type = pick.type;
            offset = pick.offset;
        }
        const auto* def = source_npc_roster(type);
        bool drawable = false;
        if (def && def->body_count > 0) {
            std::uint16_t index = 0;
            drawable = source_npc_pose_index(def->bodies[0],
                SourceNpcPose::idle, SourceNpcDirection::down, index);
        }
        if (!drawable) {
            type = 1;
            offset = 350.0f;
        }
        if (!spawn_type_at(marker->x, marker->y, offset, type,
                           marker->runtime_uid, false))
            continue;
        auto& actor = actors_.back();
        actor.spawn_source_object = 216;
        actor.source_marker_uid = marker->runtime_uid;
        if (world.consume_source_npc_marker(marker->runtime_uid)) {
            ++spawned;
        } else {
            actors_.pop_back();
        }
    }
    return spawned;
}

bool NpcSystem::spawn_at(float x, float y, float spawn_offset,
                         std::uint8_t skin_id, std::uint64_t source_uid) noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(spawn_offset) || spawn_offset < 0.0f ||
        spawn_offset > 10000.0f || skin_id > 6)
        return false;
    std::uint32_t state = static_cast<std::uint32_t>(
        source_uid ^ (source_uid >> 32) ^ 0x9e3779b9u);
    if (state == 0) state = 0x6d2b79f5u;
    if (skin_id == 0)
        skin_id = static_cast<std::uint8_t>(1u + next_random(state) % 6u);
    const std::uint16_t body = body_for_skin(skin_id);
    if (body == 0) return false;

    NpcActor actor{};
    actor.source_object = body;
    actor.eyes_object = 256;
    actor.controller_object = 256;
    actor.spawn_source_object = 216;
    actor.spawn_type = 1;
    actor.skin_id = skin_id;
    actor.x = x + random_symmetric(state, spawn_offset);
    actor.y = y + random_symmetric(state, spawn_offset);
    actor.home_x = actor.x;
    actor.home_y = actor.y;
    // Spawn_NPC 943134110152762 decoded controller setup.
    actor.angle_deg = 0.0f;
    actor.attack_speed = random_range(state, kAttackSpeedMin, kAttackSpeedMax);
    actor.warn_speed = random_range(state, kWarnSpeedMin, kWarnSpeedMax);
    actor.walk_interval = random_range(state, kWalkTimerMin, kWalkTimerMax);
    actor.walk_timer = actor.walk_interval;
    actor.turret_enabled = true;
    actor.attack_bullet_enabled = false;
    actor.warn_bullet_enabled = false;
    actor.damage_type = 1;
    // Child 184507596226545: choose(1,2,3,4)==1 sets Turret rotate=true and
    // rotate speed random(0,100); every other walker keeps 600 deg/s.
    if (random_choose_four(state) == 1u)
        actor.turret_speed = random_range(state, 0.0f, 100.0f);
    else
        actor.turret_speed = kTurretDefaultRotateSpeed;
    actor.random_state = state;
    try {
        actors_.push_back(actor);
    } catch (...) {
        return false;
    }
    return true;
}

bool NpcSystem::spawn_type_at(float x, float y, float spawn_offset,
                              std::uint8_t spawn_type,
                              std::uint64_t source_uid, bool special) noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(spawn_offset) || spawn_offset < 0.0f ||
        spawn_offset > 10000.0f)
        return false;
    if (spawn_type == 1) {
        // Spawn_NPC 943134110152762 chooses one of the six walker bodies
        // through Skin_id = choose(1..6). Preserve spawn_at's exact stream.
        if (!spawn_at(x, y, spawn_offset, 0, source_uid)) return false;
        auto& walker = actors_.back();
        walker.spawn_type = 1;
        walker.controller_object = 256;
        walker.eyes_object = 256;
        walker.special = special;
        return true;
    }
    const auto* def = source_npc_roster(spawn_type);
    if (!def || def->body_count == 0 || def->body_count > 6) return false;
    std::uint32_t state = static_cast<std::uint32_t>(
        source_uid ^ (source_uid >> 32) ^ 0x9e3779b9u);
    if (state == 0) state = 0x6d2b79f5u;
    // Spawn_NPC branches with more than one body use Skin_id choose(1..N)
    // (types 1, 3 and 9); single-body branches use their authored object.
    const std::uint8_t variant = def->body_count > 1
        ? static_cast<std::uint8_t>(next_random(state) % def->body_count) : 0;
    const std::uint16_t body = def->bodies[variant];
    if (body == 0) return false;
    NpcActor actor{};
    actor.source_object = body;
    actor.controller_object = def->controller ? def->controller : body;
    actor.eyes_object = actor.controller_object;
    actor.spawn_source_object = 216;
    actor.spawn_type = spawn_type;
    actor.skin_id = static_cast<std::uint8_t>(variant + 1);
    actor.animal = def->kind == SourceNpcKind::animal;
    actor.survivor = def->kind == SourceNpcKind::survivor;
    actor.health = def->health > 0.0f ? def->health : 60.0f;
    actor.x = x + random_symmetric(state, spawn_offset);
    actor.y = y + random_symmetric(state, spawn_offset);
    actor.home_x = actor.x;
    actor.home_y = actor.y;
    actor.angle_deg = 0.0f;
    actor.attack_speed = random_range(state, kAttackSpeedMin, kAttackSpeedMax);
    actor.warn_speed = random_range(state, kWarnSpeedMin, kWarnSpeedMax);
    actor.walk_interval = random_range(state, kWalkTimerMin, kWalkTimerMax);
    actor.walk_timer = actor.walk_interval;
    actor.turret_enabled = true;
    actor.attack_bullet_enabled = false;
    actor.warn_bullet_enabled = false;
    actor.damage_type = 1;
    if (random_choose_four(state) == 1u)
        actor.turret_speed = random_range(state, 0.0f, 100.0f);
    else
        actor.turret_speed = kTurretDefaultRotateSpeed;
    actor.special = special;
    // Source decoder sets controller var9=1 for spawn types 17 and 19;
    // their bodies 956/982 also have original dodge_* animations.
    actor.dodge_enabled = def->dodge_enabled;
    actor.random_state = state;
    try {
        actors_.push_back(actor);
    } catch (...) {
        return false;
    }
    return true;
}

void NpcSystem::reset() noexcept {
    actors_.clear();
    deaths_.clear();
    deaths_read_ = 0;
    zed_kills_ = 0;
    ai_state_tick_ = 0.0f;
    ai_player_x_ = 0.0f;
    ai_player_y_ = 0.0f;
    ai_has_player_ = false;
}

void NpcSystem::update(float delta_seconds, float player_x, float player_y,
                       NpcCollisionQuery blocked, void* collision_context) noexcept {
    const float dt = clamp_delta(delta_seconds);
    if (dt == 0.0f || !std::isfinite(player_x) || !std::isfinite(player_y)) return;
    constexpr float kNoticeRadius = 190.0f;
    constexpr float kMoveSpeed = 25.0f;
    constexpr float kWanderRadius = 30.0f;
    constexpr float kCollisionRadius = 5.0f;
    for (auto& actor : actors_) {
        if (!actor.alive) continue;
        const float dx = player_x - actor.x;
        const float dy = player_y - actor.y;
        // Nintendo 3DS: a generated Map can hold hundreds of source zeds.
        // Don't spend CPU on off-camera actor collision checks. Dormant
        // actors keep their source spawn and resume AI when approached.
        // This is a native scheduling optimization, not a new zed rule.
        constexpr float kActiveWorldRadius = 1200.0f;
        if (std::fabs(dx) > kActiveWorldRadius ||
            std::fabs(dy) > kActiveWorldRadius) continue;
        const float distance_sq = dx * dx + dy * dy;
        float vx = 0.0f, vy = 0.0f;
        if (distance_sq > 1.0f && distance_sq < kNoticeRadius * kNoticeRadius) {
            const float inverse = 1.0f / std::sqrt(distance_sq);
            vx = dx * inverse; vy = dy * inverse;
        } else {
            const float hx = actor.home_x - actor.x;
            const float hy = actor.home_y - actor.y;
            const float home_sq = hx * hx + hy * hy;
            if (home_sq > kWanderRadius * kWanderRadius) {
                const float inverse = 1.0f / std::sqrt(home_sq);
                vx = hx * inverse; vy = hy * inverse;
            } else if ((next_random(actor.random_state) & 0x3ffu) < 8u) {
                const float angle = static_cast<float>(next_random(actor.random_state) & 0xffffu)
                    * (6.28318530718f / 65536.0f);
                vx = std::cos(angle); vy = std::sin(angle);
            }
        }
        const float step_x = vx * kMoveSpeed * dt;
        const float step_y = vy * kMoveSpeed * dt;
        const auto is_blocked = [&](float x, float y) noexcept {
            return blocked && blocked(collision_context, x, y);
        };
        if (!is_blocked(actor.x + step_x - kCollisionRadius, actor.y) &&
            !is_blocked(actor.x + step_x + kCollisionRadius, actor.y)) actor.x += step_x;
        if (!is_blocked(actor.x, actor.y + step_y - kCollisionRadius) &&
            !is_blocked(actor.x, actor.y + step_y + kCollisionRadius)) actor.y += step_y;
        if (std::fabs(step_x) + std::fabs(step_y) > 0.01f) {
            // These walk_* animation indices come from the six original
            // MiniDAYZ NPC body sprites (600,206,582,583,586,587).
            // The original bodies use their own walk animation metadata,
            // including 3-frame up/down versus 4-frame left/right.
            const std::uint8_t wanted=std::fabs(vx)>std::fabs(vy)
                ? (vx<0.0f?14u:15u) : (vy<0.0f?13u:12u);
            if(actor.animation_index!=wanted){
                actor.animation_index=wanted;
                actor.animation_elapsed=0.0f;
            }
            actor.animation_elapsed += dt;
            actor.animation_frame=stage1::source_object_animation_frame(
                actor.source_object,actor.animation_index,
                actor.animation_elapsed);
        } else {
            if (actor.animation_index == 12u) actor.animation_index = 0u;
            else if (actor.animation_index == 13u) actor.animation_index = 1u;
            else if (actor.animation_index == 15u) actor.animation_index = 2u;
            else if (actor.animation_index == 14u) actor.animation_index = 3u;
            actor.animation_elapsed = 0.0f;
            actor.animation_frame = 0;
        }
    }
}

void NpcSystem::update_original_ai(float delta_seconds, float player_x,
                                   float player_y, NpcCollisionQuery blocked,
                                   void* collision_context,
                                   const NpcAiContext& ai) noexcept {
    const float dt = clamp_delta(delta_seconds);
    if (dt == 0.0f || !std::isfinite(player_x) || !std::isfinite(player_y))
        return;
    ai_player_x_ = player_x;
    ai_player_y_ = player_y;
    ai_has_player_ = true;
    ai_state_tick_ += dt;
    bool state_tick = false;
    if (ai_state_tick_ >= 1.0f) {
        ai_state_tick_ = std::fmod(ai_state_tick_, 1.0f);
        state_tick = true;
    }
    for (auto& actor : actors_) {
        if (!actor.alive) continue;
        const float dx = player_x - actor.x;
        const float dy = player_y - actor.y;
        // Same native 3DS scheduling guard as update(): distant source
        // actors sleep until the survivor comes within 1200 px.
        constexpr float kActiveWorldRadius = 1200.0f;
        if (std::fabs(dx) > kActiveWorldRadius ||
            std::fabs(dy) > kActiveWorldRadius) continue;
        const float distance = std::hypot(dx, dy);

        if (actor.wander_seconds > 0.0f) {
            actor.wander_seconds -= dt;
            if (actor.wander_seconds <= 0.0f) {
                actor.wander_seconds = 0.0f;
                actor.walking = false;
                actor.warn_speed = random_range(actor.random_state,
                    kWarnSpeedMin, kWarnSpeedMax);
                actor.warn_bullet_enabled = false;
            }
        }
        if (actor.warned) {
            actor.warn_seconds -= dt;
            if (actor.warn_seconds <= 0.0f) {
                actor.warn_seconds = 0.0f;
                actor.warned = false;
                actor.warn_bullet_enabled = false;
            }
        }
        if (actor.dodging) {
            actor.dodge_seconds -= dt;
            if (actor.dodge_seconds <= 0.0f) {
                actor.dodge_seconds = 0.0f;
                actor.dodging = false;
                actor.warn_speed = 0.0f;
                actor.warn_acceleration = 0.0f;
                actor.warn_bullet_enabled = false;
                set_attack_bullet(actor, true);
                actor.turret_enabled = true;
                // dodge_end 990719834675169 child 253499921273051 uses
                // source condition [1036,78]; native treats it as target
                // visible in the controller's line of sight.
                if (ai.player_alive && main_look_sees(actor, player_x,
                        player_y, blocked, collision_context)) {
                    actor.x = player_x;
                    actor.y = player_y;
                }
            }
        }

        // z_walker timer "Walk" 2664002165487092 (repeats random(4,9) s).
        actor.walk_timer -= dt;
        if (actor.walk_timer <= 0.0f) {
            actor.walk_timer += actor.walk_interval > 0.0f
                ? actor.walk_interval : kWalkTimerMin;
            if (!actor.attacking && !actor.warned && !actor.chase &&
                ai.map_layout && !actor.dodging &&
                random_first_of_two(actor.random_state)) {
                actor.warn_bullet_enabled = true;
                actor.warn_speed = kWanderSpeed;
                actor.warn_acceleration = 0.0f;
                actor.angle_deg = random_range(actor.random_state, 0.0f, 360.0f);
                actor.walking = true;
                actor.wander_seconds = kWanderHoldSeconds;
            }
        }

        // Turret behavior: range 335, rotate speed 600 or the decoded
        // random(0,100) child value; target list contains family 1036.
        if (actor.turret_enabled && ai.player_alive && distance < kTurretRange) {
            actor.has_target = true;
            if (distance > 0.001f) {
                const float target = normalize_angle(
                    std::atan2(dy, dx) * kDegreesPerRadian);
                actor.angle_deg = rotate_toward(actor.angle_deg, target,
                    actor.turret_speed * dt);
            }
        } else {
            actor.has_target = false;
        }

        // Zeds_common state transition 5074256885950383 (Every 1 second).
        if (state_tick) {
            const bool seen_main = ai.player_alive &&
                main_look_sees(actor, player_x, player_y, blocked,
                               collision_context);
            const bool seen_short = ai.player_alive &&
                short_look_sees(actor, player_x, player_y, blocked,
                                collision_context);
            const bool overlaps = overlaps_target(actor, player_x, player_y);
            const bool can_chase = ai.day_mode || ai.player_in_light ||
                distance <= kNightChaseDistance;
            if (!seen_main && !seen_short && !overlaps) {
                actor.chase = false;
                set_attack_bullet(actor, false);
                actor.turret_enabled = false;
                actor.attacking = false;
            } else if (seen_main) {
                if (!overlaps) {
                    actor.attacking = false;
                    if (can_chase) enter_chase(actor);
                }
            } else if (seen_short) {
                if (!overlaps) {
                    actor.attacking = false;
                    if (can_chase) enter_chase(actor);
                }
            }
        }

        // Attack trigger 667647323944931 (runs every tick). Its first
        // condition [1062,178,[4,1036]] requires a zed body (family 1062)
        // to overlap the survivor family before ShortLook can start the
        // attack. Without this gate the controller position write teleports
        // a zombie that is only inside ShortLook (up to 70 px away).
        const bool overlaps = overlaps_target(actor, player_x, player_y);
        if (ai.player_alive && !actor.attacking && overlaps &&
            short_look_sees(actor, player_x, player_y, blocked,
                            collision_context)) {
            set_attack_bullet(actor, false);
            actor.turret_enabled = true;
            actor.warn_bullet_enabled = false;
            actor.x = player_x;
            actor.y = player_y;
            actor.attacking = true;
            // Child 202572072349556: body overlaps 181, interactor 193 LOS
            // sees body, choose(1,2)==1, then Player_get_hit by body var2.
            const bool player_los = line_clear(blocked, collision_context,
                player_x, player_y, actor.x, actor.y);
            const bool damage_roll = random_first_of_two(actor.random_state);
            if (player_los && damage_roll && ai.on_player_hit)
                ai.on_player_hit(ai.player_hit_context,
                    ai_damage(ai, actor.damage_type));
        }

        move_actor(actor, dt, blocked, collision_context);
        update_actor_animation(actor, dt);
    }
}

std::size_t NpcSystem::noise(float x, float y, float radius,
                             bool dodge_allowed) noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(radius) ||
        radius < 0.0f) return 0;
    std::size_t affected = 0;
    for (auto& actor : actors_) {
        if (!actor.alive) continue;
        const float distance = std::hypot(actor.x - x, actor.y - y);
        if (distance > radius) continue;
        // noice 9136457099326052: controller var9==0 warns only; var9==1
        // tries the crosshair (507) dodge first, otherwise warns as well.
        const bool crosshair_overlap = ai_has_player_ &&
            overlaps_target(actor, ai_player_x_, ai_player_y_);
        if (actor.dodge_enabled && crosshair_overlap && dodge_allowed &&
            distance >= kDodgeMinDistance && distance <= kDodgeMaxDistance &&
            !actor.dodging) {
            start_dodge(actor, x, y);
            ++affected;
        } else if (!actor.chase) {
            if (warn_actor(actor, x, y, 0)) ++affected;
        }
    }
    return affected;
}

bool NpcSystem::set_dodge_enabled(std::size_t index, bool enabled) noexcept {
    if (index >= actors_.size()) return false;
    actors_[index].dodge_enabled = enabled;
    return true;
}

const NpcActor* NpcSystem::actor(std::size_t index) const noexcept {
    return index < actors_.size() ? &actors_[index] : nullptr;
}
void NpcSystem::damage(std::size_t index, float amount, float byt_hp) noexcept {
    if (index >= actors_.size() || !std::isfinite(amount) || amount <= 0.0f) return;
    auto& actor = actors_[index];
    if (!actor.alive) return;
    const float scaled = amount * minidayz::items::source_npc_damage_multiplier(
        actor.source_object, actor.fs_buff, byt_hp,
        actor.spawn_type).multiplier;
    actor.health = std::max(0.0f, actor.health - scaled);
    if (actor.health <= 0.0f) {
        // Death event 5981886151615424 disables Turret and removes the
        // controller/body. Record the decoded kill for the caller; corpse
        // and item drop placement are still handled separately.
        const NpcDeathEvent event{actor.controller_object,
            actor.source_object, actor.spawn_type, actor.animal,
            actor.survivor, actor.x, actor.y, actor.source_marker_uid};
        try {
            deaths_.push_back(event);
        } catch (...) {
            // Keep death state valid even if the host is out of memory.
        }
        if (!actor.animal && !actor.survivor) ++zed_kills_;
        actor.alive = false;
        actor.chase = false;
        actor.warned = false;
        actor.attacking = false;
        actor.walking = false;
        actor.dodging = false;
        actor.attack_bullet_enabled = false;
        actor.warn_bullet_enabled = false;
        actor.turret_enabled = false;
    }
}

bool NpcSystem::pop_death(NpcDeathEvent& event) noexcept {
    if (deaths_read_ >= deaths_.size()) {
        if (!deaths_.empty()) {
            deaths_.clear();
            deaths_read_ = 0;
        }
        return false;
    }
    event = deaths_[deaths_read_++];
    return true;
}

void NpcSystem::set_fs_buff(std::size_t index, bool buff) noexcept {
    if (index >= actors_.size()) return;
    actors_[index].fs_buff = buff;
}

void NpcSystem::set_all_fs_buff(bool buff) noexcept {
    fs_buff_applied_ = buff;
    for (auto& actor : actors_) actor.fs_buff = buff;
}
} // namespace minidayz
