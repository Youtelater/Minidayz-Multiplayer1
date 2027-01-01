#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "minidayz/source_reload_types.hpp"
#include "minidayz/generated/unity_302_weapon_catalog.hpp"

namespace minidayz::items {
// Root Construct Game_events Mag_reload callers (item_activate UID
// 8381242860269222 branch 9737449694186199), using the source Map instance
// item ID, ammo parameter, t*.var3 cap, cue family, and Wait duration.
// Source caller expression: if gun var19 == fast_var19 then fast_seconds
// else seconds. var19 is set by attached item 83 (ammo belt, value 1) or
// item 89 (rubber magazine pull, values 2 and 3); 0 means no conditional.
inline constexpr SourceReloadRule kSourceReloadRules[]{
    {151,12,15,0,2.0f,0.0f,0},
    {152,12,7,0,2.0f,0.0f,0},
    {153,16,6,10,3.0f,0.0f,0},
    {154,17,2,8,3.0f,2.0f,1},
    {155,17,6,3,3.0f,2.0f,1},
    {156,13,5,7,4.0f,2.8f,1},
    {157,14,10,7,3.0f,2.0f,1},
    {158,11,30,2,2.5f,1.75f,3},
    {159,14,30,1,2.5f,1.75f,2},
    {160,15,30,1,2.5f,1.75f,2},
    {161,15,30,1,2.5f,1.75f,2},
    {162,11,30,2,3.0f,2.0f,3},
    {163,51,1,11,2.0f,0.0f,0},
    {163,52,1,11,2.0f,0.0f,0},
    {164,51,1,11,2.0f,0.0f,0},
    {164,52,1,11,2.0f,0.0f,0},
    {165,58,10,0,2.0f,0.0f,0},
    {166,58,30,6,2.5f,0.0f,0},
    {167,16,7,9,3.0f,2.0f,1},
    {168,13,10,6,3.0f,0.0f,0},
    {169,69,30,5,2.0f,0.0f,0},
    {170,69,18,0,2.0f,0.0f,0},
    {171,17,2,8,3.0f,0.0f,0},
    {172,13,5,7,3.0f,0.0f,0},
    {173,12,30,5,2.0f,0.0f,0},
    {174,14,40,1,3.0f,2.25f,2},
    {175,138,20,2,2.5f,1.75f,3},
    {176,12,12,0,2.0f,0.0f,0},
    {177,11,30,2,3.0f,2.0f,3},
    {178,17,8,1,3.0f,2.0f,3},
    {179,69,30,5,2.0f,0.0f,0},
    {180,16,7,9,3.0f,0.0f,0},
    {181,100,8,0,2.0f,0.0f,0},
    {182,100,8,0,2.0f,0.0f,0},
    {183,100,64,5,3.5f,0.0f,0},
    {184,101,30,1,3.0f,2.0f,1},
    {185,101,20,6,3.0f,2.0f,3},
    {186,13,10,6,3.0f,2.0f,1},
    {187,13,30,6,3.0f,0.0f,0},
    {188,15,30,1,2.5f,1.75f,2},
    {189,16,9,0,2.0f,0.0f,0},
    {190,17,6,3,3.0f,2.0f,1},
    {191,11,30,2,2.5f,1.75f,3},
    {192,12,30,5,2.0f,0.0f,0},
    {193,11,100,2,3.5f,1.75f,3},
    {194,14,75,1,3.5f,1.75f,2},
    {195,138,5,7,4.0f,2.8f,1},
    {196,17,20,1,4.0f,2.0f,3},
    {197,14,75,1,3.5f,2.25f,2},
    {198,11,100,2,3.0f,1.75f,3},
    {199,11,100,2,3.5f,2.0f,3},
    {230,105,6,10,2.5f,0.0f,0},
    {230,794,6,10,2.5f,0.0f,0},
    {231,138,2,8,3.0f,2.1f,1},
    {232,11,25,2,2.5f,1.75f,3},
    {233,11,20,2,2.5f,1.75f,3},
    {234,105,1,8,3.0f,0.0f,0},
    {234,794,1,8,3.0f,0.0f,0},
    {235,138,2,8,3.0f,0.0f,0},
    {236,138,1,7,3.0f,0.0f,0},
    {237,15,95,1,3.5f,1.75f,2},
    {238,15,95,1,3.5f,1.75f,2},
    {239,12,22,5,2.0f,0.0f,0},
    {240,101,30,6,3.0f,2.0f,3},
    {241,11,200,2,4.0f,1.75f,3},
    {242,758,5,7,4.0f,2.8f,2},
    {244,138,2,8,3.0f,0.0f,0},
    {245,138,300,2,4.0f,2.0f,3},
    {246,13,100,6,3.0f,0.0f,0},
};
constexpr const SourceReloadRule* source_reload_rule(std::uint16_t weapon,
                                                     std::uint16_t ammo) noexcept {
    for(const auto& rule:kSourceReloadRules)
        if(rule.weapon==weapon && rule.ammo==ammo)return &rule;
    if(const auto* rule=unity_302_reload_rule(weapon,ammo))return rule;
    return nullptr;
}
constexpr std::uint16_t source_reload_capacity(const SourceReloadRule& rule,
                                               std::uint8_t var19) noexcept {
    return unity_302_reload_capacity(rule,var19);
}
constexpr std::uint16_t source_reload_max_capacity(const SourceReloadRule& rule) noexcept {
    return unity_302_reload_max_capacity(rule);
}
constexpr float source_reload_seconds(const SourceReloadRule& rule,
                                      std::uint8_t var19) noexcept {
    return (rule.fast_var19!=0 && var19==rule.fast_var19 && rule.fast_seconds>0.0f)
        ? rule.fast_seconds : rule.seconds;
}
struct LoadedAmmo {
    std::uint16_t ammo{}, count{};
};
struct LoadedAmmoSnapshot {
    LoadedAmmo primary{}, quick{};
};
static_assert(sizeof(LoadedAmmoSnapshot)==8);
inline bool valid_loaded_ammo(LoadedAmmo ammo,std::uint16_t weapon) noexcept {
    if(!ammo.count)return ammo.ammo==0;
    const auto* rule=source_reload_rule(weapon,ammo.ammo);
    if(!rule)return false;
    auto maximum=source_reload_max_capacity(*rule);
    // Unity 3.0.2 PMAG D-50 item 817 raises weapon 248 capacity to 50.
    if(weapon==248 && rule->ammo==138 && maximum<50u)maximum=50u;
    return ammo.count<=maximum;
}
enum class SourceReloadCue : std::uint8_t {
    none, pistol_magout,pistol_magin,pistol_charge,
    ak_magout,ak_magin,ak_chamber,m4_magout,m4_magin,m4_chamber,
    shotgun_reload_1,shotgun_reload_2,shotgun_pump,reload_pistol,reload_rifle,
    smg_magout,smg_magin,smg_charge,sniper_magout,sniper_magin,sniper_cycle,
    mosin_reloadstart,mosin_magin,mosin_cycle,shotgun_open,shotgun_close,
    repeater_cycle,magnum_reload
};
inline constexpr const char* kSourceReloadWavs[]{
    nullptr,
    "pistol_magout","pistol_magin","pistol_charge",
    "ak_magout","ak_magin","ak_chamber","m4_magout","m4_magin","m4_chamber",
    "shotgun_reload_1","shotgun_reload_2","shotgun_pump","reload_pistol","reload_rifle",
    "smg_magout","smg_magin","smg_charge","sniper_magout","sniper_magin","sniper_cycle",
    "mosin_reloadstart","mosin_magin","mosin_cycle","shotgun_open","shotgun_close",
    "repeater_cycle","magnum_reload"
};
constexpr unsigned source_reload_cue_count(unsigned family) noexcept {
    return family==3 || family==9?7:family==4?2:family==10?1:family==11?0:3;
}
constexpr SourceReloadCue source_reload_cue(unsigned family,unsigned step,bool alternate) noexcept {
    using C=SourceReloadCue;
    if(step>=source_reload_cue_count(family))return C::none;
    switch(family){
    case 0:return std::array<C,3>{C::pistol_magout,C::pistol_magin,C::pistol_charge}[step];
    case 1:return std::array<C,3>{C::ak_magout,C::ak_magin,C::ak_chamber}[step];
    case 2:return std::array<C,3>{C::m4_magout,C::m4_magin,C::m4_chamber}[step];
    case 3:case 9:return step==6?(family==3?C::shotgun_pump:C::repeater_cycle):
                         alternate?C::shotgun_reload_2:C::shotgun_reload_1;
    case 4:return step==0?C::reload_pistol:C::reload_rifle;
    case 5:return std::array<C,3>{C::smg_magout,C::smg_magin,C::smg_charge}[step];
    case 6:return std::array<C,3>{C::sniper_magout,C::sniper_magin,C::sniper_cycle}[step];
    case 7:return std::array<C,3>{C::mosin_reloadstart,C::mosin_magin,C::mosin_cycle}[step];
    case 8:return std::array<C,3>{C::shotgun_open,C::shotgun_reload_2,C::shotgun_close}[step];
    case 10:return C::magnum_reload;
    default:return C::none;
    }
}
constexpr float source_reload_cue_gain(unsigned family,unsigned step) noexcept {
    // Source audio Play volume is -5dB except the random shell sounds and
    // the repeater cycle, which explicitly use 0dB.
    return ((family==3 || family==9) && (step<6 || family==9))?1.0f:0.56234133f;
}
// Original t640 / t641: spinner speed is 19 / mareloadtime. Its
// 19 frames are selected from the original atlas, never a generated icon.
class SourceReloadTimeline {
public:
    bool busy() const noexcept{return rule_!=nullptr;}
    bool quick() const noexcept{return quick_;}
    std::uint16_t weapon() const noexcept{return rule_?rule_->weapon:0;}
    float seconds() const noexcept{return seconds_;}
    unsigned frame() const noexcept {
        return rule_?std::min(18u,static_cast<unsigned>(elapsed_*19.0f/seconds_)):0u;
    }
    void clear() noexcept{rule_=nullptr;elapsed_=0;seconds_=0;next_=0;quick_=false;}
    template<class Emit>
    bool begin(const SourceReloadRule& rule,bool quick,float seconds,Emit emit) noexcept {
        if(busy() || !std::isfinite(seconds) || seconds<=0)return false;
        rule_=&rule;quick_=quick;elapsed_=0;next_=0;seconds_=seconds;
        dispatch(emit);
        return true;
    }
    template<class Emit>
    void update(float dt,Emit emit) noexcept {
        if(!rule_ || !std::isfinite(dt) || dt<=0)return;
        elapsed_=std::min(seconds_,elapsed_+dt);
        dispatch(emit);
        if(elapsed_>=seconds_)clear();
    }
private:
    template<class Emit>void dispatch(Emit emit) noexcept {
        const unsigned count=source_reload_cue_count(rule_->family);
        const unsigned divisor=rule_->family==4?1u:std::max(1u,count);
        while(next_<count && elapsed_>=seconds_*next_/divisor){
            emit(rule_->family,next_);
            ++next_;
        }
    }
    const SourceReloadRule* rule_{};
    float elapsed_{};
    float seconds_{};
    unsigned next_{};
    bool quick_{};
};
} // namespace minidayz::items
