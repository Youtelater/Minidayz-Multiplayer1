#pragma once
#include <cstdint>
#include <cstddef>
#include "minidayz/source_reload.hpp"
#include "minidayz/source_weapon_attachment_types.hpp"
#include "minidayz/generated/unity_302_weapon_catalog.hpp"

namespace minidayz::items {
// Original item_activate root UID8381242860269222. Each row comes from
// a source player weapon-code guard, picked weapon UID and its Set
// instance variable 17/18/19/20 action. Item IDs resolved using the
// original Map instance variable16, not inferred from weapon names.
inline constexpr SourceAttachmentRule kSourceAttachmentRules[]{
    {76,157,17,1,false},
    {76,158,17,1,false},
    {76,159,17,1,false},
    {76,160,17,1,false},
    {76,161,17,1,false},
    {76,162,17,1,false},
    {76,164,17,1,false},
    {76,166,17,1,false},
    {76,168,17,1,false},
    {76,169,17,1,false},
    {76,173,17,1,false},
    {76,174,17,1,false},
    {76,175,17,1,false},
    {76,178,17,1,false},
    {76,183,17,1,false},
    {76,184,17,1,false},
    {76,185,17,1,false},
    {76,186,17,1,false},
    {76,188,17,1,false},
    {76,191,17,1,false},
    {76,192,17,1,false},
    {76,193,17,1,false},
    {76,194,17,1,false},
    {76,196,17,1,false},
    {76,197,17,1,false},
    {76,198,17,1,false},
    {76,233,17,1,false},
    {76,237,17,1,false},
    {76,238,17,1,false},
    {76,240,17,1,false},
    {76,241,17,1,false},
    {77,156,17,2,false},
    {77,157,17,2,false},
    {77,195,17,2,false},
    {77,231,17,2,false},
    {78,159,17,3,false},
    {78,160,17,3,false},
    {78,161,17,3,false},
    {78,168,17,3,false},
    {78,174,17,3,false},
    {78,178,17,3,false},
    {78,183,17,3,false},
    {78,184,17,3,false},
    {78,185,17,3,false},
    {78,188,17,3,false},
    {78,194,17,3,false},
    {78,196,17,3,false},
    {78,197,17,3,false},
    {78,237,17,3,false},
    {78,238,17,3,false},
    {78,242,17,3,false},
    {78,246,17,3,false},
    {79,158,17,4,false},
    {79,162,17,4,false},
    {79,164,17,4,false},
    {79,169,17,4,false},
    {79,173,17,4,false},
    {79,175,17,4,false},
    {79,186,17,4,false},
    {79,191,17,4,false},
    {79,192,17,4,false},
    {79,193,17,4,false},
    {79,198,17,4,false},
    {79,233,17,4,false},
    {79,240,17,4,false},
    {79,241,17,4,false},
    {80,160,18,1,false},
    {80,161,18,1,false},
    {80,188,18,1,false},
    {80,237,18,1,false},
    {80,238,18,1,false},
    {81,158,18,2,false},
    {81,162,18,2,false},
    {81,177,18,2,false},
    {81,191,18,2,false},
    {81,193,18,2,false},
    {81,198,18,2,false},
    {81,199,18,2,false},
    {81,241,18,2,false},
    {83,154,19,1,false},
    {83,155,19,1,false},
    {83,156,19,1,false},
    {83,157,19,1,false},
    {83,167,19,1,false},
    {83,190,19,1,false},
    {83,195,19,1,false},
    {83,231,19,1,false},
    {89,159,19,2,false},
    {89,160,19,2,false},
    {89,161,19,2,false},
    {89,174,19,2,false},
    {89,188,19,2,false},
    {89,158,19,3,false},
    {89,162,19,3,false},
    {89,175,19,3,false},
    {89,177,19,3,false},
    {89,178,19,3,false},
    {89,184,19,3,false},
    {89,185,19,3,false},
    {89,191,19,3,false},
    {89,232,19,3,false},
    {89,233,19,3,false},
    {89,240,19,3,false},
    {90,154,18,3,false},
    {90,155,18,3,false},
    {90,178,18,3,false},
    {90,196,18,3,false},
    {98,156,17,5,false},
    {98,157,17,5,false},
    {98,164,17,5,false},
    {98,166,17,5,false},
    {98,168,17,5,false},
    {98,175,17,5,false},
    {98,186,17,5,false},
    {98,195,17,5,false},
    {98,231,17,5,false},
    {98,233,17,5,false},
    {98,240,17,5,false},
    {98,242,17,5,false},
    {107,158,20,1,false},
    {107,162,20,1,false},
    {107,175,20,1,false},
    {107,191,20,1,false},
    {107,193,20,1,false},
    {107,198,20,1,false},
    {107,232,20,1,false},
    {108,159,20,2,false},
    {108,160,20,2,false},
    {108,188,20,2,false},
    {108,194,20,2,false},
    {108,237,20,2,false},
    {111,159,20,3,false},
    {111,160,20,3,false},
    {111,161,20,3,false},
    {111,174,20,3,false},
    {111,194,20,3,false},
    {111,197,20,3,false},
    {111,237,20,3,false},
    {111,238,20,3,false},
    {112,158,20,4,false},
    {112,162,20,4,false},
    {112,173,20,4,false},
    {112,192,20,4,false},
    {112,193,20,4,false},
    {124,158,20,5,false},
    {124,162,20,5,false},
    {124,173,20,5,false},
    {124,192,20,5,false},
    {124,193,20,5,false},
    {124,156,20,6,false},
    {124,157,20,6,false},
    {124,159,20,6,false},
    {124,160,20,6,false},
    {124,161,20,6,false},
    {124,168,20,6,false},
    {124,174,20,6,false},
    {124,178,20,6,false},
    {124,185,20,6,false},
    {124,186,20,6,false},
    {124,188,20,6,false},
    {124,194,20,6,false},
    {124,195,20,6,false},
    {124,196,20,6,false},
    {124,197,20,6,false},
    {124,231,20,6,false},
    {124,233,20,6,false},
    {124,237,20,6,false},
    {124,238,20,6,false},
    {124,240,20,6,false},
    {127,158,18,5,false},
    {127,159,18,5,false},
    {127,160,18,5,false},
    {127,161,18,5,false},
    {127,162,18,5,false},
    {127,175,18,5,false},
    {127,177,18,5,false},
    {127,188,18,5,false},
    {127,191,18,5,false},
    {127,193,18,5,false},
    {127,194,18,5,false},
    {127,198,18,5,false},
    {127,199,18,5,false},
    {127,232,18,5,false},
    {127,233,18,5,false},
    {127,237,18,5,false},
    {127,238,18,5,false},
    {127,241,18,5,false},
    {128,158,17,6,false},
    {128,162,17,6,false},
    {128,164,17,6,false},
    {128,169,17,6,false},
    {128,173,17,6,false},
    {128,175,17,6,false},
    {128,186,17,6,false},
    {128,191,17,6,false},
    {128,192,17,6,false},
    {128,193,17,6,false},
    {128,198,17,6,false},
    {128,233,17,6,false},
    {128,240,17,6,false},
    {128,241,17,6,false},
    {129,159,17,7,false},
    {129,160,17,7,false},
    {129,161,17,7,false},
    {129,168,17,7,false},
    {129,174,17,7,false},
    {129,178,17,7,false},
    {129,183,17,7,false},
    {129,184,17,7,false},
    {129,185,17,7,false},
    {129,188,17,7,false},
    {129,194,17,7,false},
    {129,196,17,7,false},
    {129,197,17,7,false},
    {129,237,17,7,false},
    {129,238,17,7,false},
    {129,242,17,7,false},
    {129,246,17,7,false},
    {146,156,20,7,false},
    {146,157,20,7,false},
    {146,159,20,7,false},
    {146,160,20,7,false},
    {146,161,20,7,false},
    {146,168,20,7,false},
    {146,174,20,7,false},
    {146,178,20,7,false},
    {146,185,20,7,false},
    {146,186,20,7,false},
    {146,188,20,7,false},
    {146,194,20,7,false},
    {146,195,20,7,false},
    {146,196,20,7,false},
    {146,197,20,7,false},
    {146,231,20,7,false},
    {146,233,20,7,false},
    {146,237,20,7,false},
    {146,238,20,7,false},
    {146,240,20,7,false},
    {146,158,20,8,false},
    {146,162,20,8,false},
    {146,173,20,8,false},
    {146,192,20,8,false},
    {146,193,20,8,false},
    {147,159,20,9,false},
    {147,160,20,9,false},
    {147,161,20,9,false},
    {147,174,20,9,false},
    {147,194,20,9,false},
    {147,197,20,9,false},
    {147,237,20,9,false},
    {147,238,20,9,false},
    {148,158,20,10,false},
    {148,162,20,10,false},
    {148,173,20,10,false},
    {148,192,20,10,false},
    {148,193,20,10,false},
    {721,151,18,1,true},
    {721,170,18,1,true},
    {721,189,18,1,true},
    {722,151,19,1,true},
    {722,152,19,1,true},
    {722,170,19,1,true},
    {722,179,19,1,true},
    {722,189,19,1,true},
    {722,239,19,1,true},
    {723,151,20,1,true},
    {723,152,20,1,true},
    {723,170,20,1,true},
    {723,176,20,1,true},
};
constexpr const SourceAttachmentRule* source_attachment_rule(
    std::uint16_t attachment,std::uint16_t weapon,bool quick) noexcept {
    return unity_302_attachment_rule(attachment,weapon,quick);
}
constexpr std::uint16_t source_attached_item(std::uint16_t weapon,bool quick,
    std::uint8_t variable,std::uint8_t value) noexcept {
    return unity_302_attached_item(weapon,quick,variable,value);
}
struct WeaponItemState {
    LoadedAmmo loaded{};
    std::uint8_t scope{},silencer{},belt{},grip{},launcher_loaded{};
    // Unity 3.0.2 weapon variables 22 and 23. Item 817 sets var22=1 on
    // weapon 248 (PMAG D-50, capacity 50); item 820 sets var23=1 on weapon
    // 249 (Harris bipod). Bayonets 1406/1407 set var18 9/10 and store their
    // remaining condition in var23.
    std::uint8_t var22{},var23{};
    bool empty() const noexcept {
        return !loaded.ammo && !loaded.count && !scope && !silencer && !belt &&
               !grip && !launcher_loaded && !var22 && !var23;
    }
    std::uint8_t value(std::uint8_t variable) const noexcept {
        switch(variable){
        case 17:return scope;case 18:return silencer;case 19:return belt;
        case 20:return grip;case 22:return var22;case 23:return var23;
        default:return 0;}
    }
    bool set(std::uint8_t variable,std::uint8_t v) noexcept {
        switch(variable){
        case 17:scope=v;break;case 18:silencer=v;break;case 19:belt=v;break;
        case 20:grip=v;break;case 22:var22=v;break;case 23:var23=v;break;
        default:return false;}
        return true;
    }
    bool operator==(const WeaponItemState& b) const noexcept {
        return loaded.ammo==b.loaded.ammo && loaded.count==b.loaded.count &&
            scope==b.scope && silencer==b.silencer && belt==b.belt &&
            grip==b.grip && launcher_loaded==b.launcher_loaded &&
            var22==b.var22 && var23==b.var23;
    }
    bool operator!=(const WeaponItemState& b) const noexcept{return !(*this==b);}
};
constexpr bool source_bayonet_attached(std::uint8_t silencer) noexcept {
    return silencer==9 || silencer==10;
}
constexpr std::uint16_t source_bayonet_melee_item(
    std::uint8_t silencer) noexcept {
    return silencer==9 ? 1406 : (silencer==10 ? 1407 : 0);
}
// Source melee event 155934377034684: each bayonet swing initializes var23
// 0 -> 100, then decrements it by one unless perk_wxnj (Immortal) is active.
// At zero the blade clears var18 and var23 and drops back to the firearm.
enum class SourceBayonetSwing : std::uint8_t { none, used, broke };
inline SourceBayonetSwing source_swing_bayonet(WeaponItemState& s,
    bool immortal) noexcept {
    if(!source_bayonet_attached(s.silencer))return SourceBayonetSwing::none;
    if(s.var23==0)s.var23=100;
    if(!immortal && s.var23>0)--s.var23;
    if(s.var23==0){s.silencer=0;return SourceBayonetSwing::broke;}
    return SourceBayonetSwing::used;
}
constexpr std::uint16_t source_apply_weapon_capacity(
    std::uint16_t weapon,const WeaponItemState& s,
    std::uint16_t capacity) noexcept {
    return weapon==248 && s.var22==1 ? 50u : capacity;
}
inline bool valid_weapon_item_state(const WeaponItemState& s,std::uint16_t weapon,
    std::uint16_t count,bool quick) noexcept {
    if(s.empty())return true;
    if(count!=1 || !valid_loaded_ammo(s.loaded,weapon) || s.launcher_loaded>1)return false;
    if(s.var22>1)return false;
    for(std::uint8_t v : {std::uint8_t{17},std::uint8_t{18},
                          std::uint8_t{19},std::uint8_t{20}})
        if(s.value(v) && !source_attached_item(weapon,quick,v,s.value(v)))return false;
    if(s.var22 && !source_attached_item(weapon,quick,22,s.var22))return false;
    if(weapon==249){
        if(s.var23>1)return false;
        if(s.var23 && !source_attached_item(weapon,quick,23,s.var23))return false;
    }else if(source_bayonet_attached(s.silencer)){
        const auto bayonet=source_attached_item(weapon,quick,18,s.silencer);
        if(bayonet!=1406 && bayonet!=1407)return false;
        if(s.var23>100)return false;
    }else if(s.var23)return false;
    if(s.launcher_loaded && s.grip!=1 && s.grip!=2)return false;
    return true;
}
inline bool valid_stored_weapon_state(const WeaponItemState& s,std::uint16_t id,
    std::uint16_t count) noexcept {
    return valid_weapon_item_state(s,id,count,false) || valid_weapon_item_state(s,id,count,true);
}
} // namespace minidayz::items
