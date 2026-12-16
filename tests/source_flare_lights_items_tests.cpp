#include "minidayz/source_flare_lights_items.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>

using namespace minidayz::items;
using namespace minidayz::items::source_airdrop;

namespace {
bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
}

int main() {
    // Flare Gun 103 source guards and request effects.
    {
        SourceAirdropCall call;
        call.set_marker_position(120.0f, 340.0f);
        RequestContext context{};
        context.player_near_fire = true;
        const auto rejected = call.request(context);
        assert(!rejected.accepted);
        assert(rejected.reject == RequestReject::near_fire);
        assert(rejected.source_log_code == 90);
        assert(!rejected.consumes_flare_gun);
        assert(call.phase() == Phase::idle);
    }
    {
        SourceAirdropCall call;
        RequestContext context{};
        context.in_raid = true;
        const auto rejected = call.request(context);
        assert(!rejected.accepted && rejected.reject == RequestReject::in_raid);
        assert(rejected.source_log_code == 201 && !rejected.consumes_flare_gun);
    }
    {
        SourceAirdropCall call;
        RequestContext context{};
        context.player_overlaps_house_zone346 = true;
        const auto rejected = call.request(context);
        assert(!rejected.accepted &&
               rejected.reject == RequestReject::inside_house_zone346);
        assert(rejected.source_log_code == 201 && !rejected.consumes_flare_gun);
    }
    {
        SourceAirdropCall call;
        call.set_marker_position(120.0f, 340.0f);
        const auto accepted = call.request({});
        assert(accepted.accepted && accepted.reject == RequestReject::none);
        assert(accepted.consumes_flare_gun);
        assert(accepted.spawns_rocket_928);
        assert(accepted.spawns_smoke_929_pinned_to_rocket);
        assert(accepted.spawns_light_261_pinned_to_rocket);
        assert(accepted.spawns_player_light_261);
        assert(accepted.spawns_color_effect_670);
        assert(accepted.spawns_landing_marker_987);
        assert(accepted.closes_inventory && accepted.plays_flaregun_shot);
        assert(near(accepted.noise_delay_seconds, 2.0f));
        assert(near(accepted.landing_delay_seconds, 15.0f));
        assert(near(accepted.flare_throw_sound_delay_seconds, 2.0f));
        assert(call.phase() == Phase::landing_wait);
        const auto busy = call.request({});
        assert(!busy.accepted && busy.reject == RequestReject::busy &&
               !busy.consumes_flare_gun);

        auto update = call.advance(1.5f);
        assert(!update.noise_called && !update.plays_flare_throw_sound &&
               !update.spawns_falling_drop);
        update = call.advance(0.5f);
        assert(update.noise_called && near(update.noise_radius, 1500.0f));
        assert(near(update.noise_x, 120.0f) && near(update.noise_y, 340.0f));
        assert(update.plays_flare_throw_sound);
        update = call.advance(12.9f);
        assert(!update.spawns_falling_drop);
        update = call.advance(0.1f);
        assert(update.spawns_falling_drop);
        assert(update.falling_object == 711);
        assert(near(update.falling_x, 120.0f));
        assert(near(update.falling_y, 165.0f));
        assert(near(update.falling_bullet_angle_degrees, 90.0f));
        assert(call.phase() == Phase::falling);
        assert(!call.advance(10.0f).spawns_falling_drop);

        const auto drop = call.drop_crate_on_impact(130.0f, 500.0f);
        assert(drop.spawned && drop.crate_object == 796 && drop.crate_type == 53);
        assert(near(drop.x, 130.0f) && near(drop.y, 500.0f));
        assert(drop.spawns_parachute_725 && drop.destroys_falling_711);
        assert(call.phase() == Phase::crate_present);
        assert(call.crate().present && !call.crate().opened);

        const auto opened = call.open_crate(0u);
        assert(opened.opened && opened.tier == 1u && opened.count == 2u);
        assert(opened.calls_save_run_progress);
        assert(opened.first[0].item == 80u && opened.first[0].dx == 0 &&
               opened.first[0].dy == 5);
        assert(opened.first[1].item == 15u && opened.first[1].dx == 10 &&
               opened.first[1].dy == 5);
        assert(!call.open_crate(0u).opened);
    }

    // Landing over the object346 zone uses centre X and centre Y - 110.
    {
        SourceAirdropCall call;
        call.set_marker_position(10.0f, 20.0f);
        assert(call.request({}).accepted);
        const HouseLandingZone zone{100.0f, 200.0f, 80.0f, 40.0f};
        const auto update = call.advance(15.0f, &zone);
        assert(update.spawns_falling_drop);
        assert(near(update.falling_x, 140.0f));
        assert(near(update.falling_y, 110.0f));
    }

    // A saved falling object keeps its stored value only on sav_checked == -2.
    {
        SourceAirdropCall call;
        assert(call.request({}).accepted);
        assert(call.advance(15.0f, nullptr, 103u).spawns_falling_drop);
        const auto saved = call.drop_crate_on_impact(1.0f, 2.0f, true, 103u);
        assert(saved.spawned && saved.crate_type == 103u);
        SourceAirdropCall normal;
        assert(normal.request({}).accepted);
        assert(normal.advance(15.0f).spawns_falling_drop);
        assert(normal.drop_crate_on_impact(1.0f, 2.0f, false, 103u).crate_type == 53u);
    }

    // Source choose(15 values), 25 rows, values 10 and 17 are absent.
    {
        assert(kAirdropTierChoiceCount == 15);
        assert(kAirdropTierDropCount == 25);
        const std::uint8_t expected_choices[] =
            {1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16};
        for (std::size_t i = 0; i < kAirdropTierChoiceCount; ++i)
            assert(kAirdropTierChoices[i] == expected_choices[i]);
        for (std::size_t i = 0; i < kAirdropTierChoiceCount; ++i) {
            const std::uint32_t draw = i == 0
                ? 0u
                : static_cast<std::uint32_t>(
                      ((static_cast<std::uint64_t>(i) << 32) + 14u) / 15u);
            const auto tier = source_airdrop_tier_choice(draw);
            assert(tier == expected_choices[i]);
            const auto range = source_airdrop_tier_drops(tier);
            assert(range.count > 0);
            for (std::size_t r = 0; r < range.count; ++r)
                assert(range.first[r].tier == tier);
        }
        assert(source_airdrop_tier_choice(0xffffffffu) == 16u);
        assert(source_airdrop_tier_drops(10).count == 0);
        assert(source_airdrop_tier_drops(17).count == 0);
        const auto tier13 = source_airdrop_tier_drops(13);
        assert(tier13.count == 3);
        assert(tier13.first[0].item == 85 && tier13.first[0].dy == 5);
        assert(tier13.first[1].item == 85 && tier13.first[1].dy == -5);
        assert(tier13.first[2].item == 85 && tier13.first[2].dy == -5);
        std::mt19937 random(7u);
        const auto item = source_airdrop_tier_item(tier13.first[0], random);
        assert(item.item_id == 85u);
    }

    // Christmas Lights 788 guards, 2 s lock, 2 s cooldown and spawn.
    {
        source_christmas_lights::SourceChristmasLightsState state;
        auto rejected = state.request(true, true, 700, 100.0f, 200.0f);
        assert(!rejected.accepted);
        assert(rejected.reject ==
               source_christmas_lights::InstallReject::near_fire);
        assert(rejected.source_log_code == 90);
        assert(!rejected.consumes_christmas_lights);
        rejected = state.request(false, false, 700, 100.0f, 200.0f);
        assert(!rejected.accepted);
        assert(rejected.reject ==
               source_christmas_lights::InstallReject::no_overlapping_tent397);
        assert(rejected.source_log_code == 253);
        assert(!rejected.consumes_christmas_lights);

        const auto accepted = state.request(false, true, 777, 300.0f, 400.0f);
        assert(accepted.accepted);
        assert(accepted.consumes_christmas_lights);
        assert(accepted.sets_player_var21);
        assert(accepted.calls_wpn_cooldown);
        assert(near(accepted.cooldown_seconds, 2.0f));
        assert(accepted.waits && near(accepted.wait_seconds, 2.0f));
        assert(accepted.clears_player_var21_after_wait);
        assert(accepted.spawn_object == 1424);
        assert(accepted.spawn_layer &&
               std::string(accepted.spawn_layer) == "Buildings");
        assert(accepted.sets_object_var0_to_tent_uid && accepted.calls_dianli);
        assert(state.installing() && state.player_var21_locked());
        assert(near(state.cooldown_remaining(), 2.0f));
        const auto busy = state.request(false, true, 777, 300.0f, 400.0f);
        assert(!busy.accepted &&
               busy.reject == source_christmas_lights::InstallReject::busy);
        assert(!busy.consumes_christmas_lights);

        auto completion = state.advance(1.9f);
        assert(!completion.spawned && state.installing() &&
               state.player_var21_locked());
        assert(near(state.cooldown_remaining(), 0.1f));
        completion = state.advance(0.1f);
        assert(completion.spawned);
        assert(completion.object == 1424);
        assert(completion.layer &&
               std::string(completion.layer) == "Buildings");
        assert(near(completion.x, 300.0f) && near(completion.y, 400.0f));
        assert(completion.tent_uid == 777);
        assert(completion.clears_player_var21);
        assert(completion.sets_object_var0_to_tent_uid);
        assert(completion.calls_dianli);
        assert(!state.installing() && !state.player_var21_locked());
        assert(near(state.cooldown_remaining(), 0.0f));
        assert(!state.advance(1.0f).spawned);
    }

    // dianli resets frames, destroys glows, applies 888 generator power and
    // creates the exact night halos/glows.
    {
        using namespace minidayz::items::source_christmas_lights;
        DianliInput input{};
        input.gas_station_lights1239 = {
            {10, 100.0f, 150.0f, false},
            {11, 200.0f, 250.0f, true},
        };
        input.tent_lights1424 = {
            {20, 300.0f, 400.0f, true},
            {21, 500.0f, 600.0f, false},
        };
        input.gas_pumps779 = {
            {30, 700.0f, 800.0f, true},
            {31, 900.0f, 1000.0f, false},
        };
        input.bunkers785 = {
            {40, 18000.0f, false, false},
            {41, 18000.0f, true, true},
            {42, 18000.0f, true, false},
            {43, 1000.0f, true, true},
        };
        const auto result = source_dianli(input);
        assert(result.resets_all_gas_light_frames);
        assert(result.resets_all_tent_light_frames);
        assert(result.destroys_all_gas_pump_glows1181);
        assert(result.destroys_all_night_halos1240);
        assert(result.frames.size() == 4);
        assert(result.frames[0].object == 1239 && result.frames[0].frame == 0);
        assert(result.frames[1].object == 1239 && result.frames[1].frame == 1);
        assert(result.frames[2].object == 1424 && result.frames[2].frame == 1);
        assert(result.frames[3].object == 1424 && result.frames[3].frame == 0);

        assert(result.halos.size() == 2);
        assert(result.halos[0].owner_object == 1239);
        assert(result.halos[0].owner_uid == 11);
        assert(near(result.halos[0].x, 200.0f) &&
               near(result.halos[0].y, 250.0f));
        assert(near(result.halos[0].scale, 1.0f));
        assert(!result.halos[0].plays_shengdan);
        assert(result.halos[1].owner_object == 1424);
        assert(result.halos[1].owner_uid == 20);
        assert(near(result.halos[1].x, 305.0f) &&
               near(result.halos[1].y, 400.0f));
        assert(near(result.halos[1].scale, 4.0f));
        assert(result.halos[1].plays_shengdan);

        assert(result.pump_glows.size() == 1);
        assert(result.pump_glows[0].pump_uid == 30);
        assert(result.pump_glows[0].object == 1181);
        assert(result.pump_glows[0].layer &&
               std::string(result.pump_glows[0].layer) == "night");
        assert(near(result.pump_glows[0].x, 700.0f) &&
               near(result.pump_glows[0].y, 800.0f));

        assert(result.bunkers.size() == 4);
        assert(result.bunkers[0].touched && result.bunkers[0].var2 == 1 &&
               result.bunkers[0].frame == 2);
        assert(result.bunkers[1].touched && result.bunkers[1].var2 == 0 &&
               result.bunkers[1].frame == 0);
        assert(result.bunkers[2].touched && result.bunkers[2].var2 == 0 &&
               result.bunkers[2].frame == 1);
        assert(!result.bunkers[3].touched);
    }
    return 0;
}
