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
struct SourceAccessory {
    std::uint16_t item{};
    std::uint8_t condition{100},fraction{};
};
constexpr int source_accessory_slot(std::uint16_t item) noexcept {
    if(item==701 || item==137 || item==757 || item==1398 ||
       item==1411 || item==1415 || item==1416)return 0;
    if(item==700 || (item>=139 && item<=141) || item==1400 ||
       item==1401 || (item>=1412 && item<=1414))return 1;
    return -1;
}
struct SourceSurvivalSnapshot {
    float resistance{100.0f};
    float immune_seconds{};
    float smoked_seconds{};
    std::array<float,32> regeneration_waits{};
    std::uint8_t cold_sickness{};
    std::uint8_t regeneration_active{};
    float wound_seconds{};
    float radiation_medication_seconds{};
    float isolation_cycle_seconds{};
    std::array<SourceAccessory,2> accessories{};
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
        if(!std::isfinite(s.isolation_cycle_seconds) || s.isolation_cycle_seconds<0 ||
           s.isolation_cycle_seconds>240 || !std::isfinite(s.resistance)||s.resistance<0||s.resistance>100 ||
           !std::isfinite(s.immune_seconds)||s.immune_seconds<0||s.immune_seconds>60 ||
           !std::isfinite(s.smoked_seconds)||s.smoked_seconds<0||s.smoked_seconds>60 ||
           s.cold_sickness>1||s.regeneration_active>1 ||
           !std::isfinite(s.wound_seconds)||s.wound_seconds<0||s.wound_seconds>60 ||
           !std::isfinite(s.radiation_medication_seconds)||s.radiation_medication_seconds<0||
           s.radiation_medication_seconds>120)return false;
        for(int i=0;i<2;++i){
            const auto& a=s.accessories[i];
            if((a.item && source_accessory_slot(a.item)!=i) || a.condition>100 ||
               a.fraction>=100 || (!a.condition && a.fraction))return false;
        }
        bool any=false;
        for(float t:s.regeneration_waits){
            if(!std::isfinite(t)||t<0||t>60)return false;
            any|=t>0;
        }
        return !s.regeneration_active || any;
    }
    bool restore(const SourceSurvivalSnapshot& s) noexcept {
        if(!valid(s))return false;
        state_=s;clear_contamination();clear_bunker_radiation();mask_wear_elapsed_=0;return true;
    }
    void clear() noexcept {state_={};clear_contamination();clear_bunker_radiation();mask_wear_elapsed_=0;}
    float smoked_seconds() const noexcept {return state_.smoked_seconds;}
    bool contaminated() const noexcept {return contamination_seconds_>0;}
    float contamination_animation_elapsed() const noexcept {return contamination_animation_elapsed_;}
    void clear_contamination() noexcept {
        contamination_seconds_=0;
        contamination_animation_elapsed_=0.0f;
    }
    // Game_events 1542390308775335 and 1610582154600209.
    // Six one-second hits of exposure are sufficient for infection.
    void contamination_tick(PlayerSystem& player,const PlayerRules& rules,
                            bool protected_from_contamination) noexcept {
        if(!player.state().alive)return;
        // Six is the highest exposure threshold used by this event family.
        if(contamination_seconds_<6)++contamination_seconds_;
        if(contamination_seconds_>=6 && !protected_from_contamination && !isolated() && !immune())
            player.set_infection(1.0f,rules.max_infection);
    }
    // Root 6134271940340673 resets perk_fushe outside map_fs; the
    // separate Every(1) event 9150695052054836 increments it even when
    // protective equipment or LP medication is active. UID3972034425184914
    // sets player variable22 (bleeding), not the ordinary infection flag.
    // Unity 3.0.2 replaces the map_fs boolean with PlayerBase.x >= map_cx
    // (915069 child 9889143913431482) and requires pox_in == 0 for the
    // reset branch 6134271940340673. Classic map_cx is 999999.
    void clear_bunker_radiation() noexcept {bunker_radiation_seconds_=0;}
    bool bunker_irradiated() const noexcept {return bunker_radiation_seconds_>0;}
    unsigned bunker_radiation_seconds() const noexcept {return bunker_radiation_seconds_;}
    // Legacy single-source overload used by earlier regression fixtures.
    void bunker_radiation_tick(PlayerSystem& player,const PlayerRules& rules,
                               bool in_radiation_zone,bool radiation_protected) noexcept {
        bunker_radiation_tick(player,rules,in_radiation_zone,false,
                              radiation_protected);
    }
    // Unity 3.0.2: Every(1) 6954302895239200 adds one when pox_in==1 and
    // Every(1) 9150695052054836 child 9889143913431482 adds one when
    // PlayerBase.x >= map_cx. Both can apply in the same second. Reset
    // branch 6134271940340673 requires PlayerBase.x < map_cx and pox_in==0.
    void bunker_radiation_tick(PlayerSystem& player,const PlayerRules& rules,
                               bool pox_in,bool map_cx_zone,
                               bool radiation_protected) noexcept {
        if(!pox_in && !map_cx_zone){clear_bunker_radiation();return;}
        if(!player.state().alive)return;
        const unsigned increments=(pox_in?1u:0u)+(map_cx_zone?1u:0u);
        // 11 is the final threshold used by the source hazard rules.
        bunker_radiation_seconds_=static_cast<unsigned>(std::min<unsigned>(
            11u,bunker_radiation_seconds_+increments));
        if(bunker_radiation_seconds_>=11 && !radiation_protected && !radiation_medication_active())
            player.set_bleeding(1.0f,rules.max_bleeding);
    }
    static constexpr bool source_bunker_radiation_zone_x(
        float player_x,std::int32_t map_cx) noexcept {
        return player_x>=static_cast<float>(map_cx);
    }
    static constexpr bool source_bunker_radiation_reset_allowed(
        float player_x,std::int32_t map_cx,bool pox_in) noexcept {
        return player_x<static_cast<float>(map_cx) && !pox_in;
    }
    static constexpr bool source_bleed_expiry_clears(
        std::uint8_t bleed_stage) noexcept {
        return bleed_stage<2u;
    }
    const SourceAccessory& accessory(unsigned slot) const noexcept {return state_.accessories[slot];}
    void set_accessory(unsigned slot,SourceAccessory value) noexcept {state_.accessories[slot]=value;}
    bool nbc_accessories() const noexcept {
        return accessory(0).item==701 && accessory(1).item==700;
    }
    bool start_isolation(bool eligible) noexcept {
        if(!eligible || state_.isolation_cycle_seconds>0)return false;
        state_.isolation_cycle_seconds=240.0f;
        return true;
    }
    bool isolated() const noexcept {return state_.isolation_cycle_seconds>120.0f;}
    void check_isolation_gear(bool eligible) noexcept {
        if(isolated() && !eligible)state_.isolation_cycle_seconds=120.0f;
    }
    void update(float dt) noexcept {
        if(!std::isfinite(dt)||dt<=0)return;
        if(contaminated())
            contamination_animation_elapsed_=std::fmod(contamination_animation_elapsed_+dt,2.0f);
        state_.isolation_cycle_seconds=std::max(0.0f,state_.isolation_cycle_seconds-dt);
        state_.immune_seconds=std::max(0.0f,state_.immune_seconds-dt);
        state_.radiation_medication_seconds=std::max(0.0f,state_.radiation_medication_seconds-dt);
        // Construct Every(0.6) records wall/game time since the previous
        // firing, including time while earlier mask/exposure guards fail.
        mask_wear_elapsed_=std::min(0.64f,mask_wear_elapsed_+dt);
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
        if(id==120)state_.smoked_seconds=60.0f;
        if(id==46){state_.cold_sickness=0;state_.immune_seconds=60;}
        // Root item708 completion: start named Timer LP for 120 seconds.
        if(id==708)state_.radiation_medication_seconds=120.0f;
        for(const auto& r:kSourceRegenItems)if(r.id==id){
            // Six source activation paths have >=2s initial Wait and
            // <=60s regeneration Wait. At most 31 can be outstanding.
            for(auto& t:state_.regeneration_waits)if(t==0){
                t=r.seconds;state_.regeneration_active=1;break;
            }
            break;
        }
    }
    // Original accepted zombie hit children 791147402355693 and
    // 507447921773060. Caller supplies source choose(0..4) after hit/defence.
    bool apply_verified_zombie_wound(PlayerSystem& player,
        std::uint8_t metabolism_level,bool fresh,unsigned source_choice) noexcept {
        if(!player.state().alive || (!fresh && source_choice!=1))return false;
        state_.wound_seconds=metabolism_level==2?30.0f:60.0f;
        player.set_bleeding(1.0f,1.0f);
        return true;
    }
    // UID 577333753615269 clears var22 on Bleed expiry. Medical cure
    // stops the timer. Legacy wounds without a timer retain prior state.
    // Unity 3.0.2 adds bleed_stage < 2 to this clear branch. Old saves
    // have no bleed_stage field, so their default stage 0 still clears.
    void update_wound(float dt,PlayerSystem& player) noexcept {
        if(player.state().bleeding!=1.0f){state_.wound_seconds=0;return;}
        if(!std::isfinite(dt)||dt<=0||state_.wound_seconds<=0)return;
        state_.wound_seconds=std::max(0.0f,state_.wound_seconds-dt);
        if(state_.wound_seconds==0)player.set_bleeding(0.0f,1.0f);
    }
    bool radiation_medication_active() const noexcept {return state_.radiation_medication_seconds>0;}
    // Source 1111579851506865: a functioning mask loses 0.1 condition
    // every 0.6s while perk_wuran>0 and isolation is not active.
    bool consume_contamination_mask_wear(bool functioning_mask,
                                         bool isolation_active=false) noexcept {
        if(!functioning_mask || isolated() || isolation_active || !contaminated() || mask_wear_elapsed_<0.6f)
            return false;
        // c2runtime Every drops backlog when the next firing is at least
        // 0.04s overdue; at most one action fires in a frame.
        mask_wear_elapsed_=mask_wear_elapsed_>=0.64f?0.0f:mask_wear_elapsed_-0.6f;
        return true;
    }
    // Root live States 742352879249613 is the empty Smoked branch;
    // its Else 750455457463727 performs the ordinary needs deduction.
    bool ordinary_needs_drain(bool sleeping=false) const noexcept {
        return sleeping || state_.smoked_seconds==0.0f;
    }
    bool cold_sick() const noexcept {return state_.cold_sickness!=0;}
    bool immune() const noexcept {return state_.immune_seconds>0;}
    bool regenerating() const noexcept {return state_.regeneration_active!=0;}
    float resistance() const noexcept {return state_.resistance;}
    // Unity 3.0.2 Unknown Can 1404 action [181,87] subtracts
    // floor(random(0,20)) from source Player variable50 (resistance).
    void apply_resistance_delta(int delta) noexcept {
        state_.resistance=std::clamp(state_.resistance+static_cast<float>(delta),
                                     0.0f,100.0f);
    }

    SourceRegenerationConditions regeneration_conditions(
        const PlayerState& p,bool sleeping=false) const noexcept {
        return {p.thirst,p.hunger,p.temperature,state_.resistance,p.bleeding,p.infection,
            sleeping || state_.smoked_seconds==0,!cold_sick(),true};
    }

    // Normal single-player source States and GotoSleep repeat. The
    // separate radiation mode and isolation effects have their own events.
    template<class Random>
    void five_second_tick(PlayerSystem& player,const PlayerRules& rules,
        SurvivalDifficulty difficulty,const SourcePerkSystem& perks,
        Random& random,bool sleeping=false,
        bool protected_from_contamination=false, bool radiation_protected=false) noexcept {
        if(!player.state().alive)return;
        const auto& p=player.state();
        apply_source_regeneration_event(player,regeneration_conditions(p,sleeping),
            difficulty,perks,regenerating());

        // Sickness extra hunger/thirst loss occurs after the original
        // negative-needs checks and before the normal resistance events.
        if(cold_sick()){
            player.adjust_hunger(-1,rules.max_hunger);
            player.adjust_thirst(-1,rules.max_thirst);
        }
        if(!sleeping){
            // Source 4582345524187135,889181923843214,470531797163066,
            // 4099574974484127,6324513475332280,6798600554023797.
            if(p.hunger>=50 && p.thirst>=50 && p.temperature>=50 &&
               p.infection==0 && !cold_sick())state_.resistance+=1;
            if(p.hunger<=0)state_.resistance-=1;
            if(p.thirst<=0)state_.resistance-=1;
            if(p.infection==1)state_.resistance-=1;
            if(cold_sick())state_.resistance-=1;
            if(contaminated() && !protected_from_contamination && !isolated())
                state_.resistance-=2; // Game_events 1908476774148344
            // Source 2397020030647152: radiation is independent of ordinary
            // contamination, mask filtration, immunity and isolation timers.
            if(bunker_irradiated() && !radiation_protected && !radiation_medication_active())
                state_.resistance-=3;
            if(state_.resistance<=0)player.apply_damage(1);
            player.apply_source_infection_tick();
        }
        // C2 random(50)>28 occurs before the live immunity subcondition.
        // Sleep's source branch has no immunity condition. The following
        // good-condition choose(1,2)==1 clears illness and infection.
        if(p.temperature<=0 &&
           static_cast<double>(random())/4294967296.0*50.0>28.0 &&
           (sleeping || !immune()))state_.cold_sickness=1;
        // The live source evaluates choose(1,2) before its child tests
        // both sickness and infection. Sleep has unconditional cure actions
        // in the parent event. Preserve RNG consumption even when the
        // live child does not match (137772881941509 / 252081482521525).
        if(p.hunger>=80 && p.thirst>=80 && p.temperature>=80 &&
           state_.resistance>=50 && p.bleeding==0 &&
           static_cast<std::uint32_t>(random())<0x80000000u){
            if(sleeping || (cold_sick() && p.infection==1)){
                state_.cold_sickness=0;
                player.set_infection(0,rules.max_infection);
            }
        }
        state_.resistance=std::clamp(state_.resistance,0.0f,100.0f);
    }
private:
    SourceSurvivalSnapshot state_{};
    std::uint8_t contamination_seconds_{};
    std::uint8_t bunker_radiation_seconds_{};
    float contamination_animation_elapsed_{};
    float mask_wear_elapsed_{};
};

} // namespace minidayz::items
