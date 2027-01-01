#include "minidayz/source_chemical_protection.hpp"
#include "minidayz/source_survival_state.hpp"
#include "minidayz/source_radiation_zone.hpp"
#include "minidayz/source_bleeding_decals.hpp"
#include <cassert>
#include <limits>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    {
        assert(source_chemical_protection(409,5000,-1,true).radiation);
        assert(!source_chemical_protection(409,4999,10000,true).isolation);
        assert(source_chemical_protection(413,5000,-1,true).isolation);
        assert(!source_chemical_protection(413,5000,-1,true).radiation);
        assert(source_chemical_protection(410,100,5000,true).radiation);
        assert(!source_chemical_protection(412,10000,4999,true).isolation);
        assert(!source_chemical_protection(411,10000,-1,true).isolation);
        assert(source_chemical_protection(415,5000,-1,false).rain);
        assert(!source_chemical_protection(415,5000,-1,false).radiation);
        // fanghuafu_check: ordinary armor/liner thresholds and Pox flags.
        for(int vest=409;vest<=415;++vest){
            if(vest==409 || vest>=413){
                const auto p=source_pox_protection(
                    static_cast<std::uint16_t>(vest),5000,-1);
                assert(p.fangyu && p.fanghua &&
                       p.fangfushe==(vest!=413));
                const auto low=source_pox_protection(
                    static_cast<std::uint16_t>(vest),4999,10000);
                assert(!low.fangyu && !low.fanghua && !low.fangfushe);
            }
        }
        for(int vest=410;vest<=412;++vest){
            const auto p=source_pox_protection(
                static_cast<std::uint16_t>(vest),10000,5000);
            assert(p.fangyu && p.fanghua && p.fangfushe);
            const auto low=source_pox_protection(
                static_cast<std::uint16_t>(vest),10000,4999);
            assert(!low.fangyu && !low.fanghua && !low.fangfushe);
        }
        const auto none=source_pox_protection(408,10000,-1);
        assert(!none.fangyu && !none.fanghua && !none.fangfushe);
        SourceRadiationTerminal terminal;
        assert(!terminal.begin(6));
        terminal.reset(10);
        assert(!terminal.begin(5) && terminal.begin(6));
        assert(!terminal.begin(6) && !terminal.complete_stop_wait());
        assert(!terminal.active() && terminal.frame()==0 && terminal.fuel()==10);
        assert(terminal.complete_start_wait());
        assert(terminal.active() && terminal.frame()==1 && terminal.fuel()==5);
        assert(terminal.terminal_delta_x()==610 && terminal.player_delta_x()==50);
        assert(!terminal.begin(6) && !terminal.complete_start_wait());
        assert(terminal.complete_stop_wait() && terminal.begin(6));
        assert(terminal.complete_start_wait() && !terminal.active());
        assert(terminal.fuel()==0 && terminal.frame()==0);
        assert(terminal.terminal_delta_x()==-610 && terminal.player_delta_x()==-50);
        assert(terminal.complete_stop_wait() && !terminal.begin(6));
    }
    {
        // Root 797144812481933: source < 25 refused, 25..<50 tank fills
        // to 50, lower tank adds 25, 50 is full.
        SourceRadiationTerminal refuel;
        auto low=refuel.refuel(24);
        assert(!low.accepted() && low.source_debit==0 && refuel.fuel()==0);
        auto added=refuel.refuel(25);
        assert(added.accepted() &&
               added.result==SourceRadiationTerminal::Refuel::added &&
               added.source_debit==25 && refuel.fuel()==25);
        auto filled=refuel.refuel(25);
        assert(filled.accepted() &&
               filled.result==SourceRadiationTerminal::Refuel::filled_to_capacity &&
               refuel.fuel()==50);
        assert(refuel.refuel(50).result==
               SourceRadiationTerminal::Refuel::tank_full && refuel.fuel()==50);
        refuel.reset(10);
        assert(refuel.refuel(25).accepted() && refuel.fuel()==35);
        const auto snapshot=refuel.snapshot(true,17901.0f);
        assert(SourceRadiationTerminal::valid(snapshot));
        SourceRadiationTerminal restored;
        assert(restored.restore(snapshot));
        assert(restored.fuel()==35 && !restored.active() &&
               restored.phase()==SourceRadiationTerminal::Phase::idle);
        auto bad=snapshot;bad.fuel=51;
        assert(!SourceRadiationTerminal::valid(bad) && !restored.restore(bad));
        bad=snapshot;bad.x=-1.0f;
        assert(!SourceRadiationTerminal::valid(bad));
        assert(restored.fuel()==35);
        assert(source_terminal_button_ready(6,{}));
        assert(!source_terminal_button_ready(5,{}));
        SourceTerminalGuards guards{};
        guards.item_lock=true;
        assert(!source_terminal_button_ready(6,guards));
    }
    {
        // Root map_fs exposure: protection and LP suppress effects, not
        // the counter. The original >=11 branch sets bleeding (var22).
        SourceSurvivalState radiation;
        PlayerState initial{};
        initial.health=100;initial.hunger=50;initial.thirst=50;initial.temperature=50;
        PlayerSystem actor(initial);
        const auto rules=source_survival_rules(SurvivalDifficulty::regular);
        SourcePerkSystem plain;
        auto low=[](){return std::uint32_t{0};};
        auto snap=radiation.snapshot();snap.resistance=50;
        assert(radiation.restore(snap));
        for(int i=0;i<10;++i)radiation.bunker_radiation_tick(actor,rules,true,false);
        assert(radiation.bunker_radiation_seconds()==10 && actor.state().bleeding==0);
        radiation.bunker_radiation_tick(actor,rules,true,true);
        assert(radiation.bunker_radiation_seconds()==11 && actor.state().bleeding==0);
        radiation.complete_item(708,false);
        radiation.bunker_radiation_tick(actor,rules,true,false);
        assert(actor.state().bleeding==0);
        radiation.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(radiation.resistance()==51);
        radiation.update(120);
        radiation.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low,false,false,true);
        assert(radiation.resistance()==52);
        radiation.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(radiation.resistance()==50);
        radiation.bunker_radiation_tick(actor,rules,true,false);
        assert(actor.state().bleeding==1 && actor.state().infection==0);
        radiation.bunker_radiation_tick(actor,rules,false,false);
        assert(!radiation.bunker_irradiated());
        radiation.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(radiation.resistance()==51);
        // Unity 3.0.2 radiation zone uses PlayerBase.x >= map_cx, reset
        // requires x < map_cx and pox_in == 0, and Bleed expiry clears
        // only while bleed_stage < 2.
        assert(SourceSurvivalState::source_bunker_radiation_zone_x(51320.0f,51320));
        assert(!SourceSurvivalState::source_bunker_radiation_zone_x(51319.5f,51320));
        assert(SourceSurvivalState::source_bunker_radiation_reset_allowed(51319.0f,51320,false));
        assert(!SourceSurvivalState::source_bunker_radiation_reset_allowed(51319.0f,51320,true));
        assert(!SourceSurvivalState::source_bunker_radiation_reset_allowed(51320.0f,51320,false));
        // Source dual Every(1) increments and map_cx/pox_in reset guard.
        SourceSurvivalState map_zone;
        PlayerSystem map_actor(initial);
        for(int i=0;i<10;++i)
            map_zone.bunker_radiation_tick(map_actor,rules,false,true,false);
        assert(map_zone.bunker_radiation_seconds()==10 &&
               map_actor.state().bleeding==0 &&
               map_zone.source_bunker_radiation_zone_x(51320.0f,51320));
        map_zone.bunker_radiation_tick(map_actor,rules,false,false,false);
        assert(!map_zone.bunker_irradiated());
        for(int i=0;i<5;++i)
            map_zone.bunker_radiation_tick(map_actor,rules,true,false,false);
        map_zone.bunker_radiation_tick(map_actor,rules,true,false,false);
        assert(map_zone.bunker_radiation_seconds()==6);
        map_zone.bunker_radiation_tick(map_actor,rules,false,true,false);
        assert(map_zone.bunker_radiation_seconds()==7);
        map_zone.bunker_radiation_tick(map_actor,rules,true,true,false);
        assert(map_zone.bunker_radiation_seconds()==9);
        map_zone.bunker_radiation_tick(map_actor,rules,true,true,false);
        assert(map_zone.bunker_radiation_seconds()==11 &&
               map_actor.state().bleeding==1);
        map_zone.bunker_radiation_tick(map_actor,rules,true,false,true);
        assert(map_zone.bunker_radiation_seconds()==11 &&
               !SourceSurvivalState::source_bunker_radiation_reset_allowed(
                   51319.0f,51320,true));
        map_zone.bunker_radiation_tick(map_actor,rules,false,false,false);
        assert(!map_zone.bunker_irradiated());
        assert(SourceSurvivalState::source_bleed_expiry_clears(0));
        assert(SourceSurvivalState::source_bleed_expiry_clears(1));
        assert(!SourceSurvivalState::source_bleed_expiry_clears(2));
    }
    {
        SourceSurvivalState isolation;
        assert(!isolation.start_isolation(false));
        assert(isolation.start_isolation(true));
        isolation.update(119);
        assert(isolation.isolated());
        isolation.update(1);
        assert(!isolation.isolated() && !isolation.start_isolation(true));
        isolation.update(120);
        assert(isolation.start_isolation(true));
        isolation.check_isolation_gear(false);
        assert(!isolation.isolated() && isolation.snapshot().isolation_cycle_seconds==120);
    }

    {
        SourceSurvivalState survival;
        assert(survival.ordinary_needs_drain());
        survival.complete_item(120,false);
        auto snapshot=survival.snapshot();
        assert(snapshot.smoked_seconds==60.0f);
        assert(survival.restore(snapshot));
        assert(!survival.ordinary_needs_drain());
        assert(survival.ordinary_needs_drain(true)); // Sleep source has no Smoked guard.
        survival.update(59.0f);
        assert(!survival.ordinary_needs_drain());
        survival.update(1.0f);
        assert(survival.ordinary_needs_drain());
    }
    assert(source_regeneration_per_original_tick(SurvivalDifficulty::novice) == 2.0f);
    assert(source_regeneration_per_original_tick(SurvivalDifficulty::regular) == 1.75f);
    assert(source_regeneration_per_original_tick(SurvivalDifficulty::veteran) == 1.5f);
    SourceRegenerationConditions guards{};
    guards.stat14 = guards.stat13 = guards.stat16 = guards.stat50 = 55.0f;
    guards.source_status52_inactive = true;
    guards.source_perk_shengbing_inactive = true;
    guards.original_five_second_event = true;
    assert(source_regeneration_conditions_met(guards));
    PlayerState state{};
    state.health=40.0f;
    state.hunger=100.0f;
    state.thirst=100.0f;
    PlayerSystem player(state);
    SourcePerkSystem perks;
    assert(apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    assert(player.state().health == 41.75f);
    assert(perks.award_experience(100u));
    assert(perks.buy(SourcePerk::regen));
    assert(apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    assert(player.state().health == 45.25f);
    assert(apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    assert(player.state().health == 48.75f);
    assert(apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    assert(player.state().health == 50.5f);
    // Base healing crossed 50 before evaluating the original child.
    assert(apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    assert(player.state().health == 52.25f);
    const float unchanged = player.state().health;
    guards.original_five_second_event = false;
    assert(!apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    assert(player.state().health == unchanged);
    guards.original_five_second_event = true;
    guards.stat14 = guards.stat13 = guards.stat16 = guards.stat50 = 50.0f;
    assert(source_regeneration_conditions_met(guards));
    guards.stat16 = 49.99f;
    assert(!apply_source_regeneration_event(player, guards, SurvivalDifficulty::regular, perks));
    guards.stat16 = std::numeric_limits<float>::quiet_NaN();
    assert(!source_regeneration_conditions_met(guards));
    guards.stat16 = 51.0f;
    guards.stat22 = 1.0f;
    assert(!source_regeneration_conditions_met(guards));
    guards.stat22 = 0.0f;
    guards.source_status52_inactive = false;
    assert(!source_regeneration_conditions_met(guards));
    guards.source_status52_inactive = true;
    guards.source_perk_shengbing_inactive = false;
    assert(!source_regeneration_conditions_met(guards));
    {
        SourceSurvivalState wounds;
        PlayerState initial{}; initial.health=100;
        PlayerSystem actor(initial);
        assert(!wounds.apply_verified_zombie_wound(actor,0,false,0));
        assert(wounds.apply_verified_zombie_wound(actor,1,false,1));
        assert(actor.state().bleeding==1 && wounds.snapshot().wound_seconds==60);
        wounds.update_wound(59,actor);
        assert(actor.state().bleeding==1);
        assert(wounds.apply_verified_zombie_wound(actor,2,true,0));
        assert(wounds.snapshot().wound_seconds==30);
        SourceSurvivalState restored;
        assert(restored.restore(wounds.snapshot()));
        restored.update_wound(29,actor);
        assert(actor.state().bleeding==1);
        restored.update_wound(1,actor);
        assert(actor.state().bleeding==0);
        assert(restored.apply_verified_zombie_wound(actor,0,true,4));
        actor.set_bleeding(0,1);
        restored.update_wound(0,actor);
        assert(restored.snapshot().wound_seconds==0);
        auto invalid=restored.snapshot();invalid.wound_seconds=61;
        assert(!restored.restore(invalid));
    }
    {
        SourceSurvivalState survival;
        PlayerState healthy{};
        healthy.health=40;healthy.hunger=90;healthy.thirst=90;healthy.temperature=90;
        PlayerSystem actor(healthy);
        auto rules=source_survival_rules(SurvivalDifficulty::regular);
        SourcePerkSystem plain;
        auto low=[](){return std::uint32_t{0};};
        auto high=[](){return std::uint32_t{0xffffffffu};};
        survival.complete_item(29,false);
        assert(survival.regenerating());
        survival.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(actor.state().health==43.5f);
        survival.update(50);
        survival.complete_item(73,false);
        survival.update(10);
        // The first independent Wait clears var33 even while the
        // later Wait is still pending, as in Construct.
        assert(!survival.regenerating());
        survival.complete_item(751,false);
        assert(survival.resistance()==90);
        actor.set_source_temperature(0);
        survival.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,high);
        assert(survival.cold_sick());
        survival.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,high);
        assert(actor.state().hunger==89 && actor.state().thirst==89);
        assert(survival.resistance()==89);
        survival.complete_item(46,false);
        assert(survival.immune() && !survival.cold_sick());
        survival.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,high);
        assert(!survival.cold_sick());
        SourceSurvivalState resumed;
        assert(resumed.restore(survival.snapshot()));
        resumed.update(60);
        assert(!resumed.immune());
        resumed.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,high);
        assert(resumed.cold_sick());
        actor.set_source_temperature(90);
        resumed.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(resumed.cold_sick()); // Live source child requires both flags.
        actor.set_infection(1,1);
        resumed.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(!resumed.cold_sick() && actor.state().infection==0);
        auto malformed=resumed.snapshot();
        malformed.resistance=101;
        assert(!resumed.restore(malformed));
        // Live infection damages, but the sleep repeat has no such action.
        actor.set_infection(1,1);
        const auto before=actor.state().health;
        resumed.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,high,true);
        assert(actor.state().health==before);
        resumed.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,high);
        assert(actor.state().health==before-1);
    }
    {
        // Opcode 5 is >=, including exact authored thresholds.
        SourceSurvivalState survival;
        PlayerState initial{};
        initial.health=100;initial.hunger=50;initial.thirst=50;initial.temperature=50;
        PlayerSystem actor(initial);
        const auto rules=source_survival_rules(SurvivalDifficulty::regular);
        SourcePerkSystem plain;
        auto low=[](){return std::uint32_t{0};};
        auto snap=survival.snapshot();snap.resistance=50;
        assert(survival.restore(snap));
        survival.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,low);
        assert(survival.resistance()==51);
        initial.hunger=80;initial.thirst=80;initial.temperature=80;initial.infection=1;
        PlayerSystem infected(initial);
        snap.resistance=50;snap.cold_sickness=0;
        assert(survival.restore(snap));
        unsigned draws=0;
        auto counted=[&](){++draws;return std::uint32_t{0};};
        survival.five_second_tick(infected,rules,SurvivalDifficulty::regular,plain,counted);
        // Resistance falls to 49 first, so no recovery draw.
        assert(draws==0 && infected.state().infection==1);
        snap.resistance=51;
        assert(survival.restore(snap));
        survival.five_second_tick(infected,rules,SurvivalDifficulty::regular,plain,counted);
        assert(draws==1 && infected.state().infection==1);
        survival.five_second_tick(infected,rules,SurvivalDifficulty::regular,plain,counted,true);
        assert(draws==2 && infected.state().infection==0);
    }
    {
        using namespace minidayz::world_source;
        assert(source_contamination_contact(800,0));
        assert(source_contamination_contact(480,640));
        assert(!source_contamination_contact(801,0));
        assert(!source_contamination_contact(650,650));
        // Source overlap geometry extends beyond the exposure radius.
        assert(source_contamination_overlap(801,0));
        assert(source_contamination_overlap(1000,1000));
        assert(source_contamination_overlap(-1014,0));
        assert(!source_contamination_overlap(1016,0));
        assert(!source_contamination_overlap(0,-1016));
        assert(!source_contamination_mask(250,10));
        assert(source_contamination_mask(133,10));
        assert(source_contamination_mask(135,10000));
        assert(!source_contamination_mask(133,9));
        assert(!source_contamination_mask(134,10000));
        assert(!source_contamination_mask(136,10000));
        assert(!source_contamination_mask(271,10000));
        assert(!source_contamination_mask(250,9));
        assert(!source_contamination_mask(251,10000));
        // Unity 3.0.2 mask equip rejects player var7 value 63; the exposure
        // clear branches require pox_in == 0.
        assert(source_contamination_mask_equip_allowed(0));
        assert(source_contamination_mask_equip_allowed(62));
        assert(!source_contamination_mask_equip_allowed(63));
        assert(source_contamination_clear_allowed(false));
        assert(!source_contamination_clear_allowed(true));
        // Unity 3.0.2 terminal spawn guard and map_dy upper Y bound.
        assert(!source_radiation_terminal_spawn_allowed(0,0));
        assert(source_radiation_terminal_spawn_allowed(1,0));
        assert(!source_radiation_terminal_spawn_allowed(1,1));
        assert(source_radiation_terminal_max_y(0)==16500);
        assert(source_radiation_terminal_max_y(16320)==32820);
        SourceSurvivalState exposure;
        PlayerState initial{};
        initial.health=100;initial.hunger=25;initial.thirst=25;initial.temperature=75;
        PlayerSystem actor(initial);
        const auto rules=source_survival_rules(SurvivalDifficulty::regular);
        SourcePerkSystem plain;
        auto random=[](){return std::uint32_t{0};};
        for(int second=0;second<5;++second)exposure.contamination_tick(actor,rules,false);
        assert(exposure.contaminated() && actor.state().infection==0);
        // The outer band is still overlapping, but original reset child
        // 683836144144955 clears the accumulated exposure there too.
        assert(source_contamination_overlap(900,0));
        if(!source_contamination_contact(900,0))exposure.clear_contamination();
        assert(!exposure.contaminated());
        for(int second=0;second<5;++second)exposure.contamination_tick(actor,rules,false);
        exposure.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,random);
        assert(exposure.resistance()==98);
        exposure.contamination_tick(actor,rules,true);
        assert(actor.state().infection==0);
        exposure.five_second_tick(actor,rules,SurvivalDifficulty::regular,plain,random,false,true);
        assert(exposure.resistance()==98);
        exposure.complete_item(46,false);
        exposure.contamination_tick(actor,rules,false);
        assert(actor.state().infection==0);
        exposure.update(60);
        exposure.contamination_tick(actor,rules,false);
        assert(actor.state().infection==1);
        exposure.clear_contamination();
        actor.set_infection(0,rules.max_infection);
        exposure.contamination_tick(actor,rules,false);
        assert(actor.state().infection==0);
    }
    {
        SourceSurvivalState state;
        state.complete_item(708,true);
        assert(!state.radiation_medication_active());
        state.complete_item(708,false);
        assert(state.snapshot().radiation_medication_seconds==120);
        state.update(119);
        assert(state.radiation_medication_active());
        state.complete_item(708,false); // Named Timer restarts, not additive.
        state.update(120);
        assert(!state.radiation_medication_active());
        auto invalid=state.snapshot();invalid.radiation_medication_seconds=121;
        assert(!state.restore(invalid));
        PlayerState initial{};initial.health=100;
        PlayerSystem actor(initial);
        const auto rules=source_survival_rules(SurvivalDifficulty::regular);
        assert(!state.consume_contamination_mask_wear(true));
        state.contamination_tick(actor,rules,true);
        assert(!state.consume_contamination_mask_wear(false));
        assert(!state.consume_contamination_mask_wear(true,true));
        assert(state.consume_contamination_mask_wear(true));
        assert(!state.consume_contamination_mask_wear(true));
        state.update(0.5f);
        assert(!state.consume_contamination_mask_wear(true));
        state.update(0.11f);
        assert(state.consume_contamination_mask_wear(true));
        state.clear_contamination();state.update(3);
        assert(!state.consume_contamination_mask_wear(true));
    }
    {
        minidayz::world_source::SourceBleedingDecals decals;
        decals.spawn(10,20,0,0,0);
        auto newest=decals.at_in_creation_order(decals.size()-1);
        assert(newest.frame==1 && newest.x==10 && newest.y==37 && newest.angle==0);
        assert(newest.opacity()==1);
        decals.update(50.5f);
        assert(decals.at_in_creation_order(decals.size()-1).opacity()==0.5f);
        decals.update(0.5f);
        assert(decals.at_in_creation_order(decals.size()-1).opacity()==0);
        decals.spawn(1,2,0x80000000u,0x80000000u,0.25f);
        newest=decals.at_in_creation_order(decals.size()-1);
        assert(newest.frame==2 && newest.angle>3.14f && newest.angle<3.15f);
        assert(newest.remaining==50.75f);
        decals.spawn(1,2,0xffffffffu,1,0);
        assert(decals.at_in_creation_order(decals.size()-1).frame==0);
        decals.clear();
        assert(decals.at_in_creation_order(decals.size()-1).opacity()==0);
    }
    return 0;
}
