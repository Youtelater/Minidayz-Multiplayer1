#include "minidayz/npc_system.hpp"
#include "minidayz/source_npc_roster.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace {
using namespace minidayz;

std::uint16_t expected_index(std::uint16_t object, const char* name) {
    std::uint16_t index = 0;
    for (std::size_t i = 0; i < stage1::kAnimationCount; ++i) {
        const auto& a = stage1::kAnimations[i];
        if (a.object != object) continue;
        if (std::strcmp(a.name, name) == 0) return index;
        ++index;
    }
    return 0xffffu;
}

void check_def(std::uint8_t type, std::uint16_t controller,
               std::initializer_list<std::uint16_t> bodies, float health,
               SourceNpcKind kind) {
    const auto* def = source_npc_roster(type);
    assert(def != nullptr);
    assert(def->spawn_type == type);
    assert(def->controller == controller);
    assert(def->body_count == bodies.size());
    std::uint8_t i = 0;
    for (const auto body : bodies) assert(def->bodies[i++] == body);
    assert(def->health == health);
    assert(def->kind == kind);
    assert(def->riot_locked == (type == 5));
    assert(def->dodge_enabled == (type == 17 || type == 19));
}

void test_roster_table() {
    static_assert(kSourceNpcRosterCount == 31);
    for (std::uint8_t type = 1; type <= 31; ++type) {
        const auto* def = source_npc_roster(type);
        assert(def != nullptr);
        // Table has one row per source spawn type and no duplicate rows.
        std::size_t matches = 0;
        for (std::size_t i = 0; i < kSourceNpcRosterCount; ++i)
            if (kSourceNpcRoster[i].spawn_type == type) ++matches;
        assert(matches == 1);
    }
    assert(source_npc_roster(0) == nullptr);
    assert(source_npc_roster(32) == nullptr);
    check_def(1, 256, {600, 206, 582, 583, 586, 587}, 60.0f, SourceNpcKind::zombie);
    check_def(2, 0, {}, 0.0f, SourceNpcKind::none);
    check_def(3, 400, {401, 588, 589}, 80.0f, SourceNpcKind::zombie);
    check_def(4, 719, {886}, 100.0f, SourceNpcKind::zombie);
    check_def(5, 256, {932}, 200.0f, SourceNpcKind::zombie);
    check_def(6, 715, {716}, 0.0f, SourceNpcKind::zombie);
    check_def(7, 256, {718}, 80.0f, SourceNpcKind::zombie);
    check_def(8, 400, {783}, 120.0f, SourceNpcKind::zombie);
    check_def(9, 279, {221, 584, 585}, 100.0f, SourceNpcKind::zombie);
    check_def(10, 719, {729}, 120.0f, SourceNpcKind::zombie);
    check_def(11, 719, {732}, 175.0f, SourceNpcKind::zombie);
    check_def(12, 850, {849}, 0.0f, SourceNpcKind::zombie);
    check_def(13, 475, {476}, 50.0f, SourceNpcKind::animal);
    check_def(14, 478, {479}, 75.0f, SourceNpcKind::animal);
    check_def(15, 615, {616}, 15.0f, SourceNpcKind::animal);
    check_def(16, 935, {934}, 0.0f, SourceNpcKind::zombie);
    check_def(17, 256, {956}, 50.0f, SourceNpcKind::zombie);
    check_def(18, 719, {964}, 100.0f, SourceNpcKind::zombie);
    check_def(19, 256, {982}, 120.0f, SourceNpcKind::zombie);
    check_def(20, 478, {479}, 75.0f, SourceNpcKind::animal);
    check_def(21, 1221, {1222}, 5.0f, SourceNpcKind::animal);
    check_def(22, 279, {1250}, 500.0f, SourceNpcKind::zombie);
    check_def(23, 400, {1316}, 0.0f, SourceNpcKind::zombie);
    check_def(24, 400, {1331}, 0.0f, SourceNpcKind::zombie);
    check_def(25, 719, {1376}, 100.0f, SourceNpcKind::zombie);
    check_def(26, 475, {476}, 500.0f, SourceNpcKind::animal);
    check_def(27, 1221, {1222}, 20.0f, SourceNpcKind::animal);
    check_def(28, 400, {1413}, 0.0f, SourceNpcKind::zombie);
    check_def(29, 829, {829}, 0.0f, SourceNpcKind::survivor);
    check_def(30, 400, {1882}, 0.0f, SourceNpcKind::zombie);
    check_def(31, 279, {1886}, 100.0f, SourceNpcKind::zombie);
}

void test_animation_name_lookup() {
    // Walker animation indices are unchanged by name-based lookup.
    std::uint16_t index = 0;
    assert(source_npc_pose_index(600, SourceNpcPose::idle,
                                 SourceNpcDirection::right, index));
    assert(index == 2);
    assert(source_npc_pose_index(600, SourceNpcPose::idle,
                                 SourceNpcDirection::left, index));
    assert(index == 3);
    assert(source_npc_pose_index(600, SourceNpcPose::run,
                                 SourceNpcDirection::right, index));
    assert(index == 6);
    assert(source_npc_pose_index(600, SourceNpcPose::attack,
                                 SourceNpcDirection::down, index));
    assert(index == 8);
    assert(source_npc_pose_index(600, SourceNpcPose::attack,
                                 SourceNpcDirection::left, index));
    assert(index == 9);
    assert(source_npc_pose_index(600, SourceNpcPose::walk,
                                 SourceNpcDirection::right, index));
    assert(index == 15);
    // Walker bodies have no dodge_* animation in the source.
    assert(!source_npc_pose_index(600, SourceNpcPose::dodge,
                                  SourceNpcDirection::right, index));

    // Body 886 has idle/walk/attack only (attack comes after walk in its
    // own atlas order), so attack_right resolves to its real index 11,
    // not the walker index 11 assumption.
    const auto torso_attack = source_npc_pose_animation(
        886, SourceNpcPose::attack, SourceNpcDirection::right, 0.0f);
    assert(torso_attack.found);
    assert(torso_attack.index ==
           expected_index(886, "attack_right"));
    const auto torso_walk_right = source_npc_pose_animation(
        886, SourceNpcPose::walk, SourceNpcDirection::right, 0.0f);
    assert(torso_walk_right.found);
    assert(torso_walk_right.index == expected_index(886, "walk_right"));
    const auto torso_run_fallback = source_npc_pose_animation(
        886, SourceNpcPose::run, SourceNpcDirection::up, 0.0f);
    assert(torso_run_fallback.found);
    assert(torso_run_fallback.index == expected_index(886, "walk_up"));

    // 1882 is a Unity 3.0.2 body; if the generated animation catalog has
    // its rows, the lookup must use names, not a fixed walker index offset.
    // With older generated data it reports no frame instead of inventing one.
    const auto special_attack = source_npc_pose_animation(
        1882, SourceNpcPose::attack, SourceNpcDirection::left, 0.0f);
    const auto special_attack_index = expected_index(1882, "attack_left");
    if (special_attack_index != 0xffffu) {
        assert(special_attack.found);
        assert(special_attack.index == special_attack_index);
    } else {
        assert(!special_attack.found);
    }

    // Animal body 476 has idle/run, with no walk_* rows; walking uses the
    // source run_* animation. Its bear_* variants are left for the animal
    // controller (not selected by this lookup).
    const auto wolf_walk = source_npc_pose_animation(
        476, SourceNpcPose::walk, SourceNpcDirection::up, 0.25f);
    assert(wolf_walk.found);
    assert(wolf_walk.index == expected_index(476, "run_up"));
    assert(wolf_walk.frame ==
           stage1::source_object_animation_frame(476, wolf_walk.index, 0.25f));
    // Deer/rabbit body 479 and 616 have only idle/run rows too.
    const auto deer_walk = source_npc_pose_animation(
        479, SourceNpcPose::walk, SourceNpcDirection::left, 0.0f);
    assert(deer_walk.found);
    assert(deer_walk.index == expected_index(479, "run_left"));
    const auto rabbit_walk = source_npc_pose_animation(
        616, SourceNpcPose::walk, SourceNpcDirection::down, 0.0f);
    assert(rabbit_walk.found);
    assert(rabbit_walk.index == expected_index(616, "run_down"));
    // Chicken/pig body 1222 has no attack_* row in the source; attack
    // falls back to its real run/idle pose rather than an invented frame.
    const auto pig_attack = source_npc_pose_animation(
        1222, SourceNpcPose::attack, SourceNpcDirection::right, 0.0f);
    assert(pig_attack.found);
    assert(pig_attack.index == expected_index(1222, "run_right"));
    // Animal body 476's root idle_dir is available as usual.
    const auto wolf_idle = source_npc_pose_animation(
        476, SourceNpcPose::idle, SourceNpcDirection::left, 0.0f);
    assert(wolf_idle.found);
    assert(wolf_idle.index == expected_index(476, "idle_left"));

    // Survivor body 829 only defines idle_down; name fallback resolves it.
    const auto survivor_idle = source_npc_pose_animation(
        829, SourceNpcPose::idle, SourceNpcDirection::right, 0.0f);
    assert(survivor_idle.found);
    assert(survivor_idle.index == expected_index(829, "idle_down"));

    // Newer 3DS bodies 956/982 have the four source dodge_* animations.
    const auto dodge = source_npc_pose_animation(
        982, SourceNpcPose::dodge, SourceNpcDirection::right, 0.125f);
    assert(dodge.found);
    assert(dodge.index == expected_index(982, "dodge_right"));
    assert(dodge.frame ==
           stage1::source_object_animation_frame(982, dodge.index, 0.125f));
}

void test_spawn_type_at() {
    using namespace minidayz;
    NpcSystem npcs;
    std::uint64_t uid = 0x1000;
    for (std::uint8_t type : {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
                              15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
                              26, 27, 28, 29, 30, 31}) {
        const auto* def = source_npc_roster(type);
        assert(def != nullptr);
        assert(npcs.spawn_type_at(100.0f, 200.0f, 25.0f, type, ++uid));
        const auto* actor = npcs.actor(npcs.count() - 1);
        assert(actor != nullptr);
        assert(actor->spawn_type == type);
        assert(actor->controller_object == def->controller);
        assert(actor->eyes_object == def->controller);
        assert(actor->health == (def->health > 0.0f ? def->health : 60.0f));
        assert(actor->animal == (def->kind == SourceNpcKind::animal));
        assert(actor->survivor == (def->kind == SourceNpcKind::survivor));
        assert(actor->dodge_enabled == def->dodge_enabled);
        assert(std::fabs(actor->x - 100.0f) <= 25.0f);
        assert(std::fabs(actor->y - 200.0f) <= 25.0f);
        bool body_matches = false;
        for (std::uint8_t i = 0; i < def->body_count; ++i)
            if (def->bodies[i] == actor->source_object) body_matches = true;
        assert(body_matches);
    }
    // Type 1 still uses the original six skin walkers.
    const auto before = npcs.count();
    assert(npcs.spawn_type_at(10.0f, 20.0f, 0.0f, 1, ++uid));
    assert(npcs.count() == before + 1);
    const auto* walker = npcs.actor(npcs.count() - 1);
    assert(walker != nullptr);
    assert(walker->spawn_type == 1);
    assert(walker->controller_object == 256);
    assert(walker->health == 60.0f);
    assert(!walker->animal && !walker->survivor);
    assert(walker->source_object == 600 || walker->source_object == 206 ||
           walker->source_object == 582 || walker->source_object == 583 ||
           walker->source_object == 586 || walker->source_object == 587);
    // No-body/out-of-range spawn types are rejected without adding actors.
    const auto fixed = npcs.count();
    assert(!npcs.spawn_type_at(0.0f, 0.0f, 0.0f, 0, ++uid));
    assert(!npcs.spawn_type_at(0.0f, 0.0f, 0.0f, 2, ++uid));
    assert(!npcs.spawn_type_at(0.0f, 0.0f, 0.0f, 32, ++uid));
    assert(!npcs.spawn_type_at(0.0f, 0.0f, -1.0f, 3, ++uid));
    assert(!npcs.spawn_type_at(NAN, 0.0f, 0.0f, 3, ++uid));
    assert(npcs.count() == fixed);
    // The two source dodge-enabled body types can use their original
    // dodge_* pose through the normal AI update path.
    NpcSystem dodge;
    assert(dodge.spawn_type_at(0.0f, 0.0f, 0.0f, 19, 0xABCDu));
    const auto* dodger = dodge.actor(0);
    assert(dodger && dodger->dodge_enabled && dodger->source_object == 982);
    NpcAiContext ai{};
    dodge.update_original_ai(0.25f, 20.0f, 0.0f, nullptr, nullptr, ai);
    dodge.update_original_ai(0.25f, 20.0f, 0.0f, nullptr, nullptr, ai);
    const auto* target = dodge.actor(0);
    assert(target && target->animation_index < 20);
    // Type 4 body 886 has 12 own animations; attack/walk/run fallbacks
    // must stay within its real atlas rows after AI updates.
    NpcSystem torso;
    assert(torso.spawn_type_at(0.0f, 0.0f, 0.0f, 4, 0x1234u));
    bool chased = false;
    for (int i = 0; i < 12 && !chased; ++i) {
        torso.update_original_ai(0.25f, 60.0f, 0.0f, nullptr, nullptr, ai);
        chased = torso.actor(0)->chase;
    }
    assert(chased);
    const auto* actor = torso.actor(0);
    assert(actor && actor->animation_index < 12);
    assert(actor->animation_frame == stage1::source_object_animation_frame(
        actor->source_object, actor->animation_index, actor->animation_elapsed));
}

} // namespace

int main() {
    test_roster_table();
    test_animation_name_lookup();
    test_spawn_type_at();
    return 0;
}
