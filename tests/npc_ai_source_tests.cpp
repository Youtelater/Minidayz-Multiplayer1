#include "minidayz/npc_system.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>

namespace {
struct HitLog {
    int count{};
    float last_damage{};
};
void record_hit(void* context, float damage) noexcept {
    auto* log = static_cast<HitLog*>(context);
    ++log->count;
    log->last_damage = damage;
}
void advance(minidayz::NpcSystem& npcs, int frames, float player_x,
             float player_y, minidayz::NpcCollisionQuery blocked,
             void* collision_context, const minidayz::NpcAiContext& ai) noexcept {
    for (int i = 0; i < frames; ++i)
        npcs.update_original_ai(0.25f, player_x, player_y, blocked,
                                collision_context, ai);
}
bool wall_between(void*, float x, float y) noexcept {
    return x > 90.0f && x < 110.0f && std::fabs(y) < 40.0f;
}
}

int main() {
    using namespace minidayz;

    // Spawn_NPC controller setup: speeds gather random(90,100) and the
    // repeated z_walker "Walk" timer uses random(4,9). 25% of walkers get
    // Turret rotate speed random(0,100); others keep 600 deg/s.
    NpcSystem initial;
    assert(initial.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x1001u));
    const auto* spawn = initial.actor(0);
    assert(spawn && spawn->alive && spawn->skin_id == 1);
    assert(spawn->attack_speed >= 90.0f && spawn->attack_speed <= 100.0f);
    assert(spawn->walk_interval >= 4.0f && spawn->walk_interval <= 9.0f);
    assert(spawn->walk_timer == spawn->walk_interval);
    assert(spawn->turret_enabled && !spawn->attack_bullet_enabled);
    assert(!spawn->warn_bullet_enabled && !spawn->dodge_enabled);
    assert(!spawn->chase && !spawn->warned && !spawn->attacking);
    assert(spawn->damage_type == 1);
    assert(spawn->health == 60.0f); // Spawn_NPC var0 = 60
    assert(spawn->turret_speed == 600.0f ||
           (spawn->turret_speed >= 0.0f && spawn->turret_speed <= 100.0f));
    // Walker bodies map to family 1062: full byt_hp without fs_buff, half
    // byt_hp with fs_buff (NPC_get_damage 865556630856137).
    initial.damage(0, 10.0f, 1.0f);
    assert(initial.actor(0)->health == 50.0f);
    initial.set_all_fs_buff(true);
    initial.damage(0, 10.0f, 1.0f);
    assert(initial.actor(0)->health == 45.0f);
    initial.set_all_fs_buff(false);
    initial.damage(0, 10.0f, 1.0f);
    assert(initial.actor(0)->health == 35.0f);

    // Idle right until the Every 1 second state event; then MainLook 335 /
    // 180 degree sees the survivor straight ahead and chase starts. The
    // Puncher loop uses walk_* until Bullet "attack" distance > 51 px.
    NpcAiContext ai{};
    ai.map_layout = false;
    ai.day_mode = true;
    NpcSystem chase;
    assert(chase.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x2002u));
    chase.update_original_ai(0.25f, 170.0f, 0.0f, nullptr, nullptr, ai);
    auto* runner = chase.actor(0);
    assert(runner && !runner->chase && runner->animation_index == 2u);
    assert(runner->has_target);
    advance(chase, 3, 170.0f, 0.0f, nullptr, nullptr, ai);
    runner = chase.actor(0);
    assert(runner && runner->chase && runner->attack_bullet_enabled);
    assert(!runner->attacking && runner->animation_index == 15u);
    float walked_x = runner->x;
    for (int i = 0; i < 12 && runner->attack_distance <= 51.0f; ++i) {
        chase.update_original_ai(0.25f, 170.0f, 0.0f, nullptr, nullptr, ai);
        runner = chase.actor(0);
    }
    assert(runner->attack_distance > 51.0f);
    assert(runner->animation_index == 6u); // run_right
    assert(runner->x > walked_x);

    // Line of sight samples short segments too: a wall 10 px away must block
    // chase; the old 8 px interval skipped every sample below 16 px.
    const auto short_wall = [](void*, float x, float y) noexcept {
        return x >= 13.0f && x <= 16.0f && std::fabs(y) <= 20.0f;
    };
    NpcSystem blocked_close;
    assert(blocked_close.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x3333u));
    advance(blocked_close, 4, 30.0f, 0.0f, short_wall, nullptr, ai);
    assert(blocked_close.actor(0) && !blocked_close.actor(0)->chase);
    NpcSystem open_close;
    assert(open_close.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x3334u));
    advance(open_close, 4, 30.0f, 0.0f, nullptr, nullptr, ai);
    assert(open_close.actor(0) && open_close.actor(0)->chase);

    // Attack trigger 667647323944931: body 600 must overlap target family
    // 1036 ([1062,178,[4,1036]]) before ShortLook 70 / 360 degrees can fire.
    // A target only inside ShortLook must not be attacked or teleported to.
    // Once overlapping, Turret rotates first, the controller is moved to
    // target 1036.x/y, body var2=1 calls the zed_normal hit (default Regular
    // Zed_dmg = 9) on choose(1,2)==1.
    NpcSystem attacker;
    bool has_600_turner = false;
    for (std::uint64_t seed = 1; seed <= 64 && !has_600_turner; ++seed) {
        attacker.reset();
        assert(attacker.spawn_at(0.0f, 0.0f, 0.0f, 2, 0xC000u + seed));
        has_600_turner = attacker.actor(0)->turret_speed == 600.0f;
    }
    assert(has_600_turner);
    HitLog hit{};
    ai.on_player_hit = record_hit;
    ai.player_hit_context = &hit;
    attacker.update_original_ai(0.25f, 40.0f, 40.0f, nullptr, nullptr, ai);
    const auto* far = attacker.actor(0);
    assert(far && !far->attacking && far->x == 0.0f && far->y == 0.0f);
    assert(far->angle_deg == 45.0f);
    assert(hit.count == 0);
    attacker.update_original_ai(0.25f, 10.0f, 20.0f, nullptr, nullptr, ai);
    const auto* strike = attacker.actor(0);
    assert(strike && strike->attacking && strike->x == 10.0f &&
           strike->y == 20.0f);
    assert(strike->angle_deg >= 45.0f && strike->angle_deg < 135.0f);
    assert(strike->animation_index == 8u); // attack_down
    assert(!strike->attack_bullet_enabled && !strike->warn_bullet_enabled);
    assert(strike->turret_enabled);
    assert(hit.count <= 1 && (hit.count == 0 || hit.last_damage == 9.0f));

    // Many walkers rolling choose(1,2)==1 prove the 50% damage gate and the
    // one-attack lock (var4==1) until the survivor moves out of overlap.
    NpcSystem crowd;
    for (int i = 0; i < 16; ++i)
        assert(crowd.spawn_at(-35.0f + static_cast<float>(i) * 4.0f, 10.0f,
                              0.0f, 1, 0x4000u + static_cast<std::uint64_t>(i)));
    HitLog crowd_hits{};
    ai.on_player_hit = record_hit;
    ai.player_hit_context = &crowd_hits;
    crowd.update_original_ai(0.25f, 0.0f, 0.0f, nullptr, nullptr, ai);
    assert(crowd_hits.count > 0 && crowd_hits.count < 16);
    assert(crowd_hits.last_damage == 9.0f);
    const int first_hits = crowd_hits.count;
    crowd.update_original_ai(0.25f, 0.0f, 0.0f, nullptr, nullptr, ai);
    assert(crowd_hits.count == first_hits); // standing target: var4 stays 1
    advance(crowd, 5, 40.0f, 0.0f, nullptr, nullptr, ai);
    assert(crowd_hits.count > first_hits);
    assert(crowd_hits.last_damage == 9.0f);
    // Custom difficulty damage input (Novice Zed_dmg = 6) is passed through.
    NpcSystem novice;
    assert(novice.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x5005u));
    NpcAiContext novice_ai{};
    novice_ai.map_layout = false;
    novice_ai.zed_damage = 6.0f;
    HitLog novice_hits{};
    novice_ai.on_player_hit = record_hit;
    novice_ai.player_hit_context = &novice_hits;
    for (int attempt = 0; attempt < 30 && novice_hits.count == 0; ++attempt) {
        const float px = (attempt % 2) == 0 ? 50.0f : 90.0f;
        advance(novice, 4, px, 0.0f, nullptr, nullptr, novice_ai);
    }
    assert(novice_hits.count > 0 && novice_hits.last_damage == 6.0f);

    // Day_mode==0: MainLook still needs distance <= 175 px unless target
    // 1036 overlaps light family 1050 (player_in_light).
    NpcSystem night;
    assert(night.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x6006u));
    NpcAiContext night_ai{};
    night_ai.map_layout = false;
    night_ai.day_mode = false;
    advance(night, 4, 200.0f, 0.0f, nullptr, nullptr, night_ai);
    assert(!night.actor(0)->chase && !night.actor(0)->attack_bullet_enabled);
    night_ai.player_in_light = true;
    advance(night, 4, 200.0f, 0.0f, nullptr, nullptr, night_ai);
    assert(night.actor(0)->chase);
    NpcSystem night_close;
    assert(night_close.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x6007u));
    NpcAiContext night_close_ai{};
    night_close_ai.map_layout = false;
    night_close_ai.day_mode = false;
    advance(night_close, 4, 170.0f, 0.0f, nullptr, nullptr, night_close_ai);
    assert(night_close.actor(0)->chase);
    NpcSystem night_far;
    assert(night_far.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x6008u));
    advance(night_far, 4, 180.0f, 0.0f, nullptr, nullptr, night_close_ai);
    assert(!night_far.actor(0)->chase);

    // MainLook cone/LOS: first park the target out of range so the 1 s tick
    // disables Turret; then a survivor behind (outside 180 degrees) is not
    // seen, and a wall blocks line of sight until it is removed.
    NpcSystem cone;
    assert(cone.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x7007u));
    advance(cone, 4, 800.0f, 800.0f, nullptr, nullptr, ai);
    assert(!cone.actor(0)->turret_enabled && !cone.actor(0)->chase);
    advance(cone, 4, -200.0f, 0.0f, nullptr, nullptr, ai);
    assert(!cone.actor(0)->chase && cone.actor(0)->angle_deg == 0.0f);
    advance(cone, 4, 200.0f, 0.0f, nullptr, nullptr, ai);
    assert(cone.actor(0)->chase);
    NpcSystem blocked_los;
    assert(blocked_los.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x7008u));
    advance(blocked_los, 4, 200.0f, 0.0f, wall_between, nullptr, ai);
    assert(!blocked_los.actor(0)->chase);
    assert(!blocked_los.actor(0)->turret_enabled);
    advance(blocked_los, 4, 200.0f, 0.0f, nullptr, nullptr, ai);
    assert(blocked_los.actor(0)->chase);

    // State exit after the survivor leaves MainLook/ShortLook and overlap.
    NpcSystem leaving;
    assert(leaving.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x8008u));
    advance(leaving, 4, 170.0f, 0.0f, nullptr, nullptr, ai);
    assert(leaving.actor(0)->chase);
    advance(leaving, 4, 800.0f, 800.0f, nullptr, nullptr, ai);
    assert(!leaving.actor(0)->chase);
    assert(!leaving.actor(0)->attack_bullet_enabled);
    assert(!leaving.actor(0)->turret_enabled);
    assert(!leaving.actor(0)->attacking);

    // noice -> warn_zed mode 0: only non-chasing controller var9==0 walkers,
    // radius check, random +-50 px teleport, speed random(80,90), Wait 2 s.
    NpcSystem noisy;
    assert(noisy.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x9009u));
    advance(noisy, 4, 800.0f, 800.0f, nullptr, nullptr, ai);
    assert(noisy.noise(300.0f, 0.0f, 200.0f) == 0);
    assert(noisy.noise(300.0f, 0.0f, 400.0f) == 1);
    const auto* warned = noisy.actor(0);
    assert(warned->warned && warned->warn_bullet_enabled);
    assert(std::fabs(warned->x - 300.0f) <= 50.001f);
    assert(std::fabs(warned->y) <= 50.001f);
    assert(warned->warn_speed >= 80.0f && warned->warn_speed <= 90.0f);
    assert(warned->warn_seconds == 2.0f);
    assert(noisy.noise(3000.0f, 0.0f, 100.0f) == 0);
    const float warn_start_x = warned->x;
    noisy.update_original_ai(0.25f, 800.0f, 800.0f, nullptr, nullptr, ai);
    warned = noisy.actor(0);
    assert(warned->warned && warned->x > warn_start_x);
    advance(noisy, 7, 800.0f, 800.0f, nullptr, nullptr, ai);
    assert(!warned->warned && !warned->warn_bullet_enabled);
    // Chasing actors ignore noise (var0==1).
    NpcSystem chasing_noise;
    assert(chasing_noise.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x9010u));
    advance(chasing_noise, 4, 170.0f, 0.0f, nullptr, nullptr, ai);
    assert(chasing_noise.actor(0)->chase);
    assert(chasing_noise.noise(300.0f, 0.0f, 400.0f) == 0);
    assert(!chasing_noise.actor(0)->warned);

    // z_walker "Walk": repeats random(4,9) s, only on layout "Map", passes
    // choose(1,2), then moves at speed 20 for Wait 3 s and resets speed.
    bool saw_wander = false;
    std::uint64_t wander_seed = 0;
    for (std::uint64_t seed = 1; seed <= 64 && !saw_wander; ++seed) {
        NpcSystem wander;
        assert(wander.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x5000u + seed));
        NpcAiContext wander_ai{};
        wander_ai.map_layout = true;
        wander_ai.day_mode = true;
        for (int frame = 0; frame < 56; ++frame) {
            wander.update_original_ai(0.25f, 800.0f, 800.0f, nullptr, nullptr,
                                      wander_ai);
            const auto* walker = wander.actor(0);
            if (!walker->walking) continue;
            saw_wander = true;
            wander_seed = seed;
            assert(!walker->warned && !walker->attack_bullet_enabled);
            assert(walker->warn_bullet_enabled);
            assert(std::fabs(walker->warn_speed - 20.0f) < 0.001f);
            assert(walker->angle_deg >= 0.0f && walker->angle_deg < 360.0f);
            assert(std::fabs(walker->wander_seconds - 3.0f) < 0.001f);
            advance(wander, 12, 800.0f, 800.0f, nullptr, nullptr, wander_ai);
            const auto* done = wander.actor(0);
            assert(!done->walking && !done->warn_bullet_enabled);
            assert(done->warn_speed >= 80.0f && done->warn_speed <= 90.0f);
            break;
        }
    }
    assert(saw_wander && wander_seed != 0);
    NpcSystem no_wander;
    assert(no_wander.spawn_at(0.0f, 0.0f, 0.0f, 1, 0x5000u + wander_seed));
    NpcAiContext no_wander_ai{};
    no_wander_ai.map_layout = false;
    no_wander_ai.day_mode = true;
    for (int frame = 0; frame < 56; ++frame) {
        no_wander.update_original_ai(0.25f, 800.0f, 800.0f, nullptr, nullptr,
                                     no_wander_ai);
        assert(!no_wander.actor(0)->walking);
    }

    // Zed_dodge (controller var9==1 only): needs crosshair 507 overlap,
    // dodge_allowed, distance 50..400; sets position to noise, enables
    // b_warn 300 / -600 for 0.5 s, disables attack/Turret; dodge_end resets.
    NpcSystem normal_walker;
    assert(normal_walker.spawn_at(100.0f, 100.0f, 0.0f, 1, 0xA009u));
    assert(normal_walker.noise(250.0f, 100.0f, 200.0f, true) == 1);
    assert(!normal_walker.actor(0)->dodging && normal_walker.actor(0)->warned);
    NpcSystem dodger;
    assert(dodger.spawn_at(100.0f, 100.0f, 0.0f, 1, 0xA00Au));
    assert(dodger.set_dodge_enabled(0, true));
    assert(!dodger.set_dodge_enabled(9, true));
    dodger.update_original_ai(0.25f, 120.0f, 100.0f, nullptr, nullptr, ai);
    auto* dodging = dodger.actor(0);
    assert(dodging->attacking && dodging->x == 120.0f &&
           dodging->y == 100.0f);
    assert(dodger.noise(250.0f, 100.0f, 200.0f, false) == 0);
    assert(dodger.noise(250.0f, 100.0f, 200.0f, true) == 1);
    dodging = dodger.actor(0);
    // Zed_dodge 504148447857151 uses choose(80,-80), never a uniform
    // -80..80 jitter. The actor faced right (0 deg) before the dodge.
    assert(std::fabs(dodging->angle_deg - 80.0f) < 0.001f ||
           std::fabs(dodging->angle_deg - 280.0f) < 0.001f);
    assert(dodging->dodging && dodging->x == 250.0f &&
           dodging->y == 100.0f);
    assert(!dodging->attack_bullet_enabled &&
           dodging->warn_bullet_enabled);
    assert(dodging->warn_speed == 300.0f &&
           dodging->warn_acceleration == -600.0f);
    assert(!dodging->turret_enabled && dodging->dodge_seconds == 0.5f);
    assert(dodger.noise(260.0f, 100.0f, 200.0f, true) == 0);
    const float dodge_x = dodging->x;
    const float dodge_y = dodging->y;
    dodger.update_original_ai(0.25f, 120.0f, 100.0f, nullptr, nullptr, ai);
    dodging = dodger.actor(0);
    assert(dodging->dodging && dodging->dodge_seconds == 0.25f);
    assert(std::hypot(dodging->x - dodge_x, dodging->y - dodge_y) > 1.0f);
    dodger.update_original_ai(0.25f, 120.0f, 100.0f, nullptr, nullptr, ai);
    dodging = dodger.actor(0);
    assert(!dodging->dodging && !dodging->warn_bullet_enabled);
    assert(dodging->warn_speed == 0.0f &&
           dodging->warn_acceleration == 0.0f);
    assert(dodging->attack_bullet_enabled && dodging->turret_enabled);
    NpcSystem no_crosshair;
    assert(no_crosshair.spawn_at(100.0f, 100.0f, 0.0f, 1, 0xA00Bu));
    assert(no_crosshair.set_dodge_enabled(0, true));
    no_crosshair.update_original_ai(0.25f, 800.0f, 800.0f, nullptr, nullptr,
                                    ai);
    assert(no_crosshair.noise(250.0f, 100.0f, 200.0f, true) == 1);
    assert(!no_crosshair.actor(0)->dodging && no_crosshair.actor(0)->warned);

    // Death event stops controller movement/attacks; dead actors ignore
    // noise and updates. Drops and marker release remain explicit limits.
    NpcSystem dead;
    assert(dead.spawn_at(0.0f, 0.0f, 0.0f, 1, 0xB00Bu));
    advance(dead, 4, 170.0f, 0.0f, nullptr, nullptr, ai);
    assert(dead.actor(0)->chase);
    dead.damage(0, 1000.0f);
    const auto* corpse = dead.actor(0);
    assert(!corpse->alive && !corpse->chase && !corpse->attacking);
    assert(!corpse->attack_bullet_enabled && !corpse->warn_bullet_enabled);
    assert(!corpse->turret_enabled && corpse->health == 0.0f);
    const float corpse_x = corpse->x, corpse_y = corpse->y;
    assert(dead.noise(corpse_x, corpse_y, 1000.0f) == 0);
    advance(dead, 4, corpse_x + 20.0f, corpse_y, nullptr, nullptr, ai);
    assert(dead.actor(0)->x == corpse_x && dead.actor(0)->y == corpse_y);
    return 0;
}
