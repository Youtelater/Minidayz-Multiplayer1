// Pin the original Throwable values decoded from data.deobfuscated.js.
// Build with g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude
// tests/source_throwable_tests.cpp -o /tmp/source_throwable_tests
#include "minidayz/source_throwable.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using minidayz::items::SourcePoxCloud;
using minidayz::items::SourcePoxCloudField;
using minidayz::stage1::SourceFireField;
using minidayz::stage1::SourceFlareLight;
using minidayz::stage1::SourceThrowable;

namespace {

int failures = 0;

void check(bool condition, const char* what) {
    if (condition) return;
    std::printf("FAIL: %s\n", what);
    ++failures;
}

void near(float actual, float expected, float tolerance, const char* what) {
    if (std::fabs(actual - expected) <= tolerance) return;
    std::printf("FAIL: %s (got %f, want %f)\n", what, actual, expected);
    ++failures;
}

void check_spec(std::uint16_t item, SourceThrowable::Kind kind,
                std::uint16_t body, std::uint16_t visual,
                std::uint8_t mode, float fuse, float light,
                const char* name) {
    const auto* spec = SourceThrowable::spec_for_item(item);
    if (!spec) {
        std::printf("FAIL: missing throwable spec %s (%u)\n", name, item);
        ++failures;
        return;
    }
    check(spec->kind == kind, name);
    check(spec->body_object == body, name);
    check(spec->visual_object == visual, name);
    check(spec->source_mode == mode, name);
    near(spec->fuse_seconds, fuse, 0.0001f, name);
    near(spec->light_seconds, light, 0.0001f, name);
}

void test_specs() {
    check_spec(20, SourceThrowable::Kind::flare, 265, 924,
               SourceThrowable::kSourceFlareMode, 0.0f,
               SourceThrowable::kSourceFlareFuelSeconds, "flare 20");
    check_spec(21, SourceThrowable::Kind::frag_grenade, 267, 919,
               SourceThrowable::kSourceFragMode,
               SourceThrowable::kSourceFuseSeconds, 0.0f, "F1 grenade 21");
    check_spec(102, SourceThrowable::Kind::molotov, 899, 925,
               SourceThrowable::kSourceMolotovMode, 0.0f, 0.0f,
               "molotov 102");
    check_spec(119, SourceThrowable::Kind::smoke_grenade, 1023, 1022,
               SourceThrowable::kSourceSmokeMode,
               SourceThrowable::kSourceFuseSeconds, 0.0f, "smoke 119");
    check_spec(729, SourceThrowable::Kind::vog25, 267, 919,
               SourceThrowable::kSourceVog25Mode,
               SourceThrowable::kSourceFuseSeconds, 0.0f, "VOG-25 729");
    check_spec(747, SourceThrowable::Kind::c4, 267, 919,
               SourceThrowable::kSourceC4Mode,
               SourceThrowable::kSourceFuseSeconds, 0.0f, "C-4 747 secondary");
    check_spec(793, SourceThrowable::Kind::pox_vial, 1442, 1443,
               SourceThrowable::kSourcePoxMode, 0.0f, 0.0f,
               "Pox vial 793");
    const auto* pox = SourceThrowable::spec_for_item(793);
    check(std::string(pox->arm_sound) == "gren pin", "pox vial arm sound");
    check(std::string(pox->effect_sound) == "bottle_break_0",
          "pox vial impact sound");
    check(pox->throw_sound == nullptr, "pox vial has no throw sound");

    check(SourceThrowable::throwable_item(21), "21 throwable");
    check(!SourceThrowable::throwable_item(45), "45 not throwable");
    check(!SourceThrowable::throwable_item(118), "118 not throwable");
    check(!SourceThrowable::throwable_item(0), "0 not throwable");
    check(SourceThrowable::spec_for_item(0) == nullptr, "spec 0 null");
    check(SourceThrowable::spec_for_kind(SourceThrowable::Kind::none) ==
              nullptr, "spec none null");

    const auto* molotov = SourceThrowable::spec_for_item(102);
    near(molotov->fire_seconds, 5.0f, 0.0001f, "fire 5 s");
    near(molotov->fire_radius, 100.0f, 0.0001f, "fire radius 100");
    const auto* smoke = SourceThrowable::spec_for_item(119);
    near(smoke->smoke_radius, 250.0f, 0.0001f, "smoke radius 250");
    check(std::string(molotov->arm_sound) == "Match_0", "molotov arm sound");
    check(std::string(molotov->effect_sound) == "bottle_break_0",
          "molotov break sound");
}

void test_arm_window() {
    SourceThrowable item;
    check(item.arm(21), "arm grenade");
    check(item.armed(), "armed");
    near(item.arm_remaining(), 10.0f, 0.0001f, "10 s arm window");
    check(item.source_mode() == SourceThrowable::kSourceFragMode,
          "grenade mode 2");
    item.update(9.0f, false);
    check(item.armed(), "still armed after 9 s");
    item.update(1.0f, false);
    check(!item.armed(), "arm window expired");
    check(!item.throw_at(0.0f, 0.0f, 100.0f, 0.0f), "expired arm cannot throw");

    check(item.arm(20), "arm flare");
    check(item.source_mode() == SourceThrowable::kSourceFlareMode, "flare mode 1");
    item.cancel();
    check(!item.armed(), "cancel disarms");
    check(!item.throw_at(0.0f, 0.0f, 100.0f, 0.0f), "cancelled cannot throw");
    check(!item.arm(45), "adrenaline cannot be armed");
}

void test_throw_speed_and_gravity() {
    SourceThrowable item;
    check(item.arm(21), "arm for speed test");
    check(item.throw_at(10.0f, 20.0f, 70.0f, 100.0f), "throw at target");
    // Distance is 100, so speed is 150 and gravity is 75 (1.5 and 0.75).
    near(std::sqrt(item.vx() * item.vx() + item.vy() * item.vy()), 150.0f,
         0.001f, "speed = distance * 1.5");
    near(item.gravity(), 75.0f, 0.001f, "gravity = distance * 0.75");
    near(item.vx(), 90.0f, 0.001f, "vx follows the direction");
    near(item.vy(), 120.0f, 0.001f, "vy follows the direction");
    near(item.fuse_remaining(), 2.0f, 0.001f, "grenade fuse 2 s");

    SourceThrowable zero;
    check(zero.arm(21), "arm for zero drag");
    check(!zero.throw_at(5.0f, 5.0f, 5.0f, 5.0f), "zero drag rejected");

    near(item.visual_spin(0.0f), 180.0f, 0.001f, "spin minimum 180");
    near(item.visual_spin(1.0f), 360.0f, 0.001f, "spin maximum 360");
}

void test_grenade_fuse_explosion() {
    SourceThrowable item;
    check(item.arm(21), "arm grenade fuse");
    check(item.throw_at(0.0f, 0.0f, 100.0f, 0.0f), "throw grenade");
    constexpr float step = 1.0f / 60.0f;
    float elapsed = 0.0f;
    SourceThrowable::Impact impact{};
    while (elapsed < 5.0f && !impact) {
        item.update(step, false);
        elapsed += step;
        item.take_impact(impact);
    }
    check(static_cast<bool>(impact), "grenade exploded");
    check(impact.type == SourceThrowable::Impact::Type::explosion,
          "explosion impact type");
    check(impact.kind == SourceThrowable::Kind::frag_grenade,
          "explosion keeps kind");
    near(elapsed, 2.0f, 0.05f, "explosion at 2 s");
    near(impact.x, 300.0f, 6.0f, "explosion travels 150 px/s for 2 s");
    check(impact.y > 0.0f, "gravity pulls the grenade down");
    check(!item.active(), "grenade consumed");
    SourceThrowable::Impact again{};
    check(!item.take_impact(again), "impact is single shot");
}

void test_molotov_fire() {
    SourceThrowable item;
    check(item.arm(102), "arm molotov");
    check(item.throw_at(0.0f, 0.0f, 100.0f, 0.0f), "throw molotov");
    item.update(0.5f, true);
    SourceThrowable::Impact impact{};
    check(item.take_impact(impact), "molotov impact");
    check(impact.type == SourceThrowable::Impact::Type::fire, "molotov fire");
    near(impact.radius, 100.0f, 0.001f, "molotov fire radius");
    near(impact.seconds, 5.0f, 0.001f, "molotov fire duration");
    near(impact.x, 75.0f, 0.001f, "molotov impact position");
    check(!item.active(), "molotov is consumed by the impact");
    item.update(0.5f, false);
    check(!item.take_impact(impact), "molotov does not detonate later");
}

void test_flare_and_smoke() {
    SourceThrowable flare;
    check(flare.arm(20), "arm flare");
    check(flare.throw_at(0.0f, 0.0f, 50.0f, 0.0f), "throw flare");
    flare.update(0.2f, true);
    SourceThrowable::Impact impact{};
    check(flare.take_impact(impact), "flare lands");
    check(impact.type == SourceThrowable::Impact::Type::flare_light,
          "flare light impact");
    near(impact.seconds, 100.0f, 0.001f, "flare burns 100 s");
    near(flare.visual_spin(0.5f), 270.0f, 0.001f, "flare spin midpoint");

    SourceThrowable smoke;
    check(smoke.arm(119), "arm smoke");
    check(smoke.throw_at(0.0f, 0.0f, 10.0f, 0.0f), "throw smoke");
    constexpr float step = 1.0f / 60.0f;
    SourceThrowable::Impact smoke_impact{};
    for (int i = 0; i < 300 && !smoke_impact; ++i) {
        smoke.update(step, false);
        smoke.take_impact(smoke_impact);
    }
    check(smoke_impact.type == SourceThrowable::Impact::Type::smoke,
          "smoke impact");
    near(smoke_impact.radius, 250.0f, 0.001f, "smoke radius 250");
}

void test_c4_secondary_throw() {
    SourceThrowable c4;
    check(c4.arm(747), "arm C-4 secondary");
    check(c4.throw_at(400.0f, 500.0f, 410.0f, 500.0f), "throw C-4 secondary");
    // Secondary throw uses body 267 Timer "zapal" 2 s; primary placement
    // is in source_c4.hpp and has no fuse.
    near(c4.fuse_remaining(), 2.0f, 0.001f, "C-4 secondary fuse 2 s");
    SourceThrowable::Impact impact{};
    c4.update(1.0f, false);
    check(!c4.take_impact(impact), "C-4 secondary not yet");
    c4.update(1.0f, false);
    check(c4.take_impact(impact), "C-4 secondary detonates");
    check(impact.type == SourceThrowable::Impact::Type::explosion,
          "C-4 secondary explosion");
    const auto* spec = SourceThrowable::spec_for_item(747);
    check(spec && std::string(spec->effect_sound) == "c4_boom",
          "C-4 secondary c4_boom cue");
}

void test_pox_vial_and_cloud() {
    SourceThrowable vial;
    check(vial.arm(793), "arm Pox vial");
    check(vial.source_mode() == SourceThrowable::kSourcePoxMode,
          "Pox vial mode 7");
    check(vial.throw_at(0.0f, 0.0f, 100.0f, 0.0f), "throw Pox vial");
    near(vial.fuse_remaining(), 0.0f, 0.001f, "Pox vial has no fuse");
    near(std::sqrt(vial.vx() * vial.vx() + vial.vy() * vial.vy()),
         150.0f, 0.001f, "Pox vial speed = distance * 1.5");
    near(vial.gravity(), 75.0f, 0.001f, "Pox vial gravity = distance * 0.75");
    vial.update(0.5f, true);
    SourceThrowable::Impact impact{};
    check(vial.take_impact(impact), "Pox vial impact");
    check(impact.type == SourceThrowable::Impact::Type::pox_cloud,
          "Pox vial impact creates cloud");
    near(impact.radius, 115.0f, 0.001f, "Pox cloud radius 115");
    near(impact.seconds, 63.0f, 0.001f, "Pox cloud lifetime 63 s");
    near(impact.x, 75.0f, 0.001f, "Pox vial impact position");
    check(!vial.active(), "Pox vial consumed by impact");

    SourcePoxCloudField field;
    check(field.active_count() == 0 && !field.any_active(), "empty Pox field");
    check(field.spawn(100.0f, 200.0f), "spawn Pox cloud");
    check(field.active_count() == 1 && field.any_active(), "Pox cloud active");
    const auto& cloud = field.at(0);
    near(cloud.opacity(), 0.0f, 0.0001f, "Pox fade-in starts at 0");
    field.update(0.5f);
    near(cloud.opacity(), 0.5f, 0.0001f, "Pox fade-in midpoint");
    field.update(0.5f);
    near(cloud.opacity(), 1.0f, 0.0001f, "Pox full opacity after 1 s");
    field.update(55.0f);
    near(cloud.opacity(), 1.0f, 0.0001f, "Pox wait holds 55 s");
    field.update(3.5f);
    near(cloud.opacity(), 0.5f, 0.0001f, "Pox fade-out midpoint");
    check(field.contains(215.0f, 200.0f), "Pox radius edge 115 included");
    check(!field.contains(215.1f, 200.0f), "Pox outside radius 115");
    field.update(6.5f);
    check(!field.at(0).active && !field.any_active(),
          "Pox cloud destroyed after 63 s");
    check(!field.contains(100.0f, 200.0f), "inactive Pox cloud has no area");
    check(SourcePoxCloud::damages_actor(true, false),
          "Pox damages animals");
    check(SourcePoxCloud::damages_actor(false, true),
          "Pox damages survivors");
    check(!SourcePoxCloud::damages_actor(false, false),
          "Pox leaves zombies immune");
    field.clear();
    check(field.active_count() == 0, "clear Pox field");
}

void test_fire_field() {
    SourceFireField fire;
    fire.start(10.0f, 20.0f);
    check(fire.active(), "fire active");
    near(fire.radius(), 100.0f, 0.001f, "fire field radius");
    check(fire.take_damage_tick(), "immediate first fire damage");
    near(SourceFireField::kSourceDamageInterval, 0.1f, 0.001f,
         "source Every 0.1 seconds cadence");
    check(!fire.take_damage_tick(), "one tick per 0.1 s");
    fire.update(0.1f);
    check(fire.take_damage_tick(), "fire damage after 0.1 s");
    fire.update(0.30f);
    check(fire.take_damage_tick(), "fire damage once per interval");
    fire.update(4.75f);
    check(!fire.active(), "fire ends after 5 s");
    check(!fire.take_damage_tick(), "dead fire does no damage");
    near(SourceFireField::kSourceDamage, 15.0f, 0.001f, "fire damage 15");
}

void test_flare_light() {
    SourceFlareLight light;
    light.start(5.0f, 6.0f);
    check(light.active(), "flare light active");
    near(light.remaining(), 100.0f, 0.001f, "flare light 100 s");
    light.update(99.0f);
    check(light.active(), "flare still lit at 99 s");
    light.update(1.0f);
    check(!light.active(), "flare out at 100 s");
}

} // namespace

int main() {
    test_specs();
    test_arm_window();
    test_throw_speed_and_gravity();
    test_grenade_fuse_explosion();
    test_molotov_fire();
    test_flare_and_smoke();
    test_c4_secondary_throw();
    test_pox_vial_and_cloud();
    test_fire_field();
    test_flare_light();
    if (failures != 0) {
        std::printf("%d throwable check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::printf("PASS: source throwable model matches the original values\n");
    return EXIT_SUCCESS;
}
