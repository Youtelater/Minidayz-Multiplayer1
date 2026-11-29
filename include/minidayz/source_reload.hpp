#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace minidayz::items {
// Root Construct Game_events Mag_reload callers, using the source Map
// instance item ID, ammo parameter, t*.var3 cap, cue family, and unmodified
// (no attachment) Wait duration. These are game data, not real-world specs.
struct SourceReloadRule {
    std::uint16_t weapon, ammo, capacity;
    std::uint8_t family;
    float seconds;
};
inline constexpr SourceReloadRule kSourceReloadRules[]{
    {151,12,15,0,2.0f},
    {152,12,7,0,2.0f},
    {153,16,6,10,3.0f},
    {154,17,2,8,3.0f},
    {155,17,6,3,3.0f},
    {156,13,5,7,4.0f},
    {157,14,10,7,3.0f},
    {158,11,30,2,2.5f},
    {159,14,30,1,2.5f},
    {160,15,30,1,2.5f},
    {161,15,30,1,2.5f},
    {162,11,30,2,3.0f},
    {163,51,1,11,2.0f},
    {163,52,1,11,2.0f},
    {164,51,1,11,2.0f},
    {164,52,1,11,2.0f},
    {165,58,10,0,2.0f},
    {166,58,30,6,2.5f},
    {167,16,7,9,3.0f},
    {168,13,10,6,3.0f},
    {169,69,30,5,2.0f},
    {170,69,18,0,2.0f},
    {171,17,2,8,3.0f},
    {172,13,5,7,3.0f},
    {173,12,30,5,2.0f},
    {174,14,40,1,3.0f},
    {175,138,20,2,2.5f},
    {176,12,12,0,2.0f},
    {177,11,30,2,3.0f},
    {178,17,8,1,3.0f},
    {179,69,30,5,2.0f},
    {180,16,7,9,3.0f},
    {181,100,8,0,2.0f},
    {182,100,8,0,2.0f},
    {183,100,64,5,3.5f},
    {184,101,30,1,3.0f},
    {185,101,20,6,3.0f},
    {186,13,10,6,3.0f},
    {187,13,30,6,3.0f},
    {188,15,30,1,2.5f},
    {189,16,9,0,2.0f},
    {190,17,6,3,3.0f},
    {191,11,30,2,2.5f},
    {192,12,30,5,2.0f},
    {193,11,100,2,3.5f},
    {194,14,75,1,3.5f},
    {195,138,5,7,4.0f},
    {196,17,20,1,4.0f},
    {197,14,75,1,3.5f},
    {198,11,100,2,3.0f},
    {199,11,100,2,3.5f},
    {230,105,6,10,2.5f},
    {231,138,2,8,3.0f},
    {232,11,25,2,2.5f},
    {233,11,20,2,2.5f},
    {234,105,1,8,3.0f},
    {235,138,2,8,3.0f},
    {236,138,1,7,3.0f},
    {237,15,95,1,3.5f},
    {238,15,95,1,3.5f},
    {239,12,22,5,2.0f},
    {240,101,30,6,3.0f},
    {241,11,200,2,4.0f},
    {242,758,5,7,4.0f},
    {244,138,2,8,3.0f},
    {245,138,300,2,4.0f},
    {246,13,100,6,3.0f},
};
constexpr const SourceReloadRule* source_reload_rule(std::uint16_t weapon,
                                                     std::uint16_t ammo) noexcept {
    for(const auto& rule:kSourceReloadRules)
        if(rule.weapon==weapon && rule.ammo==ammo)return &rule;
    return nullptr;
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
    return rule && ammo.count<=rule->capacity;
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
    unsigned frame() const noexcept {
        return rule_?std::min(18u,static_cast<unsigned>(elapsed_*19.0f/rule_->seconds)):0u;
    }
    void clear() noexcept{rule_=nullptr;elapsed_=0;next_=0;quick_=false;}
    template<class Emit>
    bool begin(const SourceReloadRule& rule,bool quick,Emit emit) noexcept {
        if(busy() || rule.seconds<=0)return false;
        rule_=&rule;quick_=quick;elapsed_=0;next_=0;
        dispatch(emit);
        return true;
    }
    template<class Emit>
    void update(float dt,Emit emit) noexcept {
        if(!rule_ || !std::isfinite(dt) || dt<=0)return;
        elapsed_=std::min(rule_->seconds,elapsed_+dt);
        dispatch(emit);
        if(elapsed_>=rule_->seconds)clear();
    }
private:
    template<class Emit>void dispatch(Emit emit) noexcept {
        const unsigned count=source_reload_cue_count(rule_->family);
        const unsigned divisor=rule_->family==4?1u:std::max(1u,count);
        while(next_<count && elapsed_>=rule_->seconds*next_/divisor){
            emit(rule_->family,next_);
            ++next_;
        }
    }
    const SourceReloadRule* rule_{};
    float elapsed_{};
    unsigned next_{};
    bool quick_{};
};
} // namespace minidayz::items
