#pragma once
#include "minidayz/regeneration_source.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace minidayz::items {

// Source player variable50 (resistance), variable51 (immune), variable33
// (temporary regeneration), variable52 (Smoked), and perk_shengbing.
// Save independently of the historical PlayerState disk layout.
struct SourceSurvivalSnapshot {
    float resistance{100.0f};
    float immune_seconds{};
    float smoked_seconds{};
    std::array<float,32> regeneration_waits{};
    std::uint8_t cold_sickness{};
    std::uint8_t regeneration_active{};
};
struct SourceResistanceItem { std::uint16_t id; bool secondary; int delta; std::uint64_t event_uid; };
inline constexpr SourceResistanceItem kSourceResistanceItems[]{
    {19,false,50,3636204879010892ULL},{28,false,25,284692480162693ULL},
    {29,false,10,2168555140666765ULL},{45,false,-10,152074196643812ULL},
    {46,false,10,2685722908167941ULL},{751,false,-10,373541556816380ULL},
    {781,false,-10,619477226779511ULL},{783,false,-10,178173509683316ULL},
    {724,false,5,238711856603528ULL},{725,false,30,479904166108363ULL},
    {726,false,10,917490604215278ULL},{728,false,-10,270299840095838ULL},
    {750,true,-10,892501986510439ULL},{780,true,-10,233896282709709ULL},
    {782,true,-10,853483478000684ULL}
};
struct SourceRegenItem {std::uint16_t id;float seconds;std::uint64_t event_uid;};
inline constexpr SourceRegenItem kSourceRegenItems[]{
    {29,60,2168555140666765ULL},{62,60,184273689853649ULL},
    {73,30,819211957383240ULL},{724,10,238711856603528ULL},
    {725,60,479904166108363ULL},{726,30,917490604215278ULL}
};

class SourceSurvivalState {
public:
    SourceSurvivalSnapshot snapshot() const noexcept {return state_;}
    static bool valid(const SourceSurvivalSnapshot& s) noexcept {
        if(!std::isfinite(s.resistance)||s.resistance<0||s.resistance>100 ||
           !std::isfinite(s.immune_seconds)||s.immune_seconds<0||s.immune_seconds>60 ||
           !std::isfinite(s.smoked_seconds)||s.smoked_seconds<0||s.smoked_seconds>60 ||
           s.cold_sickness>1||s.regeneration_active>1)return false;
        bool any=false;
        for(float t:s.regeneration_waits){
            if(!std::isfinite(t)||t<0||t>60)return false;
            any|=t>0;
        }
        return !s.regeneration_active || any;
    }
    bool restore(const SourceSurvivalSnapshot& s) noexcept {
        if(!valid(s))return false;
        state_=s;return true;
    }
    void clear() noexcept {state_={};}
    void update(float dt) noexcept {
        if(!std::isfinite(dt)||dt<=0)return;
        state_.immune_seconds=std::max(0.0f,state_.immune_seconds-dt);
        state_.smoked_seconds=std::max(0.0f,state_.smoked_seconds-dt);
        // Source Wait continuations are independent, not a restarting
        // Timer: any earlier outstanding expiry clears variable33.
        for(auto& t:state_.regeneration_waits)if(t>0){
            t=std::max(0.0f,t-dt);
            if(t==0)state_.regeneration_active=0;
        }
    }
    void complete_item(std::uint16_t id,bool secondary) noexcept {
        for(const auto& r:kSourceResistanceItems)if(r.id==id && r.secondary==secondary){
            state_.resistance=std::clamp(state_.resistance+r.delta,0.0f,100.0f);break;
        }
        if(secondary)return;
        if(id==46){state_.cold_sickness=0;state_.immune_seconds=60;}
        for(const auto& r:kSourceRegenItems)if(r.id==id){
            // Six source activation paths have >=2s initial Wait and
            // <=60s regeneration Wait. At most 31 can be outstanding.
            for(auto& t:state_.regeneration_waits)if(t==0){
                t=r.seconds;state_.regeneration_active=1;break;
            }
            break;
        }
    }
    bool cold_sick() const noexcept {return state_.cold_sickness!=0;}
    bool immune() const noexcept {return state_.immune_seconds>0;}
    bool regenerating() const noexcept {return state_.regeneration_active!=0;}
    float resistance() const noexcept {return state_.resistance;}

    // Normal single-player source States and GotoSleep repeat. The
    // radioactive/chemical zone and special equipment modifiers are
    // separate original event paths and are not approximated here.
    template<class Random>
    void five_second_tick(PlayerSystem& player,const PlayerRules& rules,
        SurvivalDifficulty difficulty,const SourcePerkSystem& perks,
        Random& random,bool sleeping=false) noexcept {
        if(!player.state().alive)return;
        const auto& p=player.state();
        SourceRegenerationConditions c{};
        c.stat14=p.thirst;c.stat13=p.hunger;c.stat16=p.temperature;
        c.stat50=state_.resistance;c.stat22=p.bleeding;c.stat35=p.infection;
        c.source_status52_inactive=sleeping || state_.smoked_seconds==0;
        c.source_perk_shengbing_inactive=!cold_sick();
        c.original_five_second_event=true;
        apply_source_regeneration_event(player,c,difficulty,perks,regenerating());

        // Sickness extra hunger/thirst loss occurs after the original
        // negative-needs checks and before the normal resistance events.
        if(cold_sick()){
            player.adjust_hunger(-1,rules.max_hunger);
            player.adjust_thirst(-1,rules.max_thirst);
        }
        if(!sleeping){
            // Source 4582345524187135,889181923843214,470531797163066,
            // 4099574974484127,6324513475332280,6798600554023797.
            if(p.hunger>50 && p.thirst>50 && p.temperature>50 &&
               p.infection==0 && !cold_sick())state_.resistance+=1;
            if(p.hunger<=0)state_.resistance-=1;
            if(p.thirst<=0)state_.resistance-=1;
            if(p.infection==1)state_.resistance-=1;
            if(cold_sick())state_.resistance-=1;
            if(state_.resistance<=0)player.apply_damage(1);
            player.apply_source_infection_tick();
        }
        // C2 random(50)>28 occurs before the live immunity subcondition.
        // Sleep's source branch has no immunity condition. The following
        // good-condition choose(1,2)==1 clears illness and infection.
        if(p.temperature<=0 &&
           static_cast<double>(random())/4294967296.0*50.0>28.0 &&
           (sleeping || !immune()))state_.cold_sickness=1;
        if(p.hunger>80 && p.thirst>80 && p.temperature>80 &&
           state_.resistance>50 && p.bleeding==0 &&
           static_cast<std::uint32_t>(random())<0x80000000u){
            state_.cold_sickness=0;
            player.set_infection(0,rules.max_infection);
        }
        state_.resistance=std::clamp(state_.resistance,0.0f,100.0f);
    }
private:
    SourceSurvivalSnapshot state_{};
};

} // namespace minidayz::items
