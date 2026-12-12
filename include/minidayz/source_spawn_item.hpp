#pragma once
#include "minidayz/inventory.hpp"
#include "minidayz/source_spawn_condition.hpp"
#include <cstdint>

namespace minidayz::items {
// Original Spawn_drop 5418835019314848. Variable 1 is count for
// stackable items and charge/condition for the single-instance items.
// c2runtime.js wc() references 80=round, 82=choose, 95=random,
// 247=ceil. Round endpoints have half the interior probability.
constexpr std::uint16_t source_spawn_round(std::uint32_t draw,
    unsigned lo,unsigned hi) noexcept {
    return static_cast<std::uint16_t>(lo+((std::uint64_t(draw)*(hi-lo)+0x80000000ULL)>>32));
}
constexpr std::uint16_t source_spawn_ceil(std::uint32_t draw,unsigned hi) noexcept {
    return static_cast<std::uint16_t>((std::uint64_t(draw)*hi+0xffffffffULL)>>32);
}
struct SourceSpawnValueRule {
    std::uint16_t id;
    std::uint8_t kind,lo,hi;
    bool charge,farmer_bonus;
};
// kind 1=round(random(lo,hi)); 2=choose contiguous inclusive integers;
// 3=choose 5-unit increments; 4=choose 25-unit increments;
// 5=literal (no random call). Fuel/water are in source_spawn_condition.
inline constexpr SourceSpawnValueRule kSourceSpawnValues[]{
    {11,1,15,25,false,true},{12,1,10,20,false,true},
    {13,1,5,15,false,true},{14,1,15,25,false,true},
    {15,1,15,25,false,true},{16,1,10,15,false,true},
    {17,1,5,10,false,true},{20,2,1,3,false,false},
    {22,1,10,100,true,false},{24,1,1,5,false,false},
    {29,2,1,1,false,false},{38,2,1,5,false,false},
    {42,4,25,100,true,false},{43,4,25,100,true,false},{44,4,25,100,true,false},
    {45,2,1,1,false,false},{46,2,1,1,false,false},
    {51,2,1,5,false,false},{52,2,2,5,false,false},
    {58,3,10,25,false,true},{69,1,10,25,false,true},
    {75,5,50,50,true,false},{85,5,100,100,true,false},
    {86,4,50,100,true,false},{87,4,50,100,true,false},
    {100,3,10,20,false,true},{101,3,15,25,false,true},
    {104,5,50,50,false,true},{105,2,1,2,false,false},{106,2,1,2,false,false},
    {120,2,1,3,false,false},{123,4,75,100,true,false},
    {138,1,5,15,false,true},{143,5,1,1,false,false},
    {702,4,25,75,true,false},{710,5,1,1,false,false},
    {711,4,25,75,true,false},{713,4,25,75,true,false},
    {728,5,1,1,false,false},{758,1,5,15,false,true},{777,5,1,1,false,false}
};
constexpr const SourceSpawnValueRule* source_spawn_value_rule(std::uint16_t id) noexcept {
    for(const auto& row:kSourceSpawnValues)if(row.id==id)return &row;
    return nullptr;
}
constexpr unsigned source_spawn_value(const SourceSpawnValueRule& row,
    std::uint32_t draw,std::uint8_t farmer_level) noexcept {
    unsigned value=row.lo;
    if(row.kind==1)value=source_spawn_round(draw,row.lo,row.hi);
    else if(row.kind>=2 && row.kind<=4){
        const unsigned step=row.kind==2?1:row.kind==3?5:25;
        const auto choices=(row.hi-row.lo)/step+1;
        value+=static_cast<unsigned>((std::uint64_t(draw)*choices)>>32)*step;
    }
    // Original ammo child compares perk_farmer > 1, then adds 10.
    if(row.farmer_bonus && farmer_level>1)value+=10;
    return value;
}
struct SourceSpawnMagazineRule { std::uint16_t id, normal_max, farmer_max; };
inline constexpr SourceSpawnMagazineRule kSourceSpawnMagazines[]{
    {151,15,10},{152,7,7},{153,6,6},{154,2,2},{155,6,6},{156,5,5},
    {157,10,10},{158,30,15},{159,30,15},{160,30,15},{161,30,15},{162,30,15},
    {165,10,10},{166,30,15},{167,7,7},{168,10,5},{169,30,15},{170,15,15},
    {171,2,2},{172,5,5},{173,30,15},{174,40,15},{175,20,15},{176,7,7},
    {177,15,15},{178,8,5},{179,20,20},{180,7,7},{181,8,8},{182,8,8},
    {183,30,30},{184,30,30},{185,20,10},{186,10,10},{187,20,10},{188,30,15},
    {189,9,5},{190,6,6},{191,20,20},{192,20,20},{193,30,15},{194,30,15},
    {195,5,5},{196,8,5},{197,40,15},{198,20,20},{199,20,20},{230,3,6},
    {231,2,2},{232,20,15},{233,20,15},{234,1,1},{235,2,2},{236,1,1},
    {237,30,15},{238,30,15},{239,22,22},{240,20,10},{241,50,10},
    {242,5,5},{244,1,2},{245,200,200},{246,50,50}
};
constexpr const SourceSpawnMagazineRule* source_spawn_magazine_rule(std::uint16_t id) noexcept {
    for(const auto& row:kSourceSpawnMagazines)if(row.id==id)return &row;
    return nullptr;
}
constexpr bool source_new_loot_needs_rng(std::uint16_t id) noexcept {
    const auto* rule=source_spawn_value_rule(id);
    return source_spawn_condition_needs_rng(id) || (rule && rule->kind!=5) ||
        source_spawn_magazine_rule(id)!=nullptr || id==164;
}
// Source Spawn_drop branch 661617938346202 (item 243, object 1388) sets only
// var6 = choose(25,25,50,50,75,100), var5 = -1 and the literal var3 = 1.
// It draws no extra random value, and no event in this export reads an
// instance variable of object 1388, so the condition draw is the whole state.
template<class Random>
inline GroundItem source_new_loot_item(std::uint16_t id,Random& random,
    std::uint8_t farmer_level=0) noexcept {
    GroundItem item{id,1,kUseSourceItemCondition};
    // Crossbow source 3277788410778989 sets var11=2, chooses loaded
    // 0/1 BEFORE condition. Arrow activations 7098478481155194/7683417953466007
    // identify var11=2 as original composite-arrow ID 52.
    if(id==164 && std::uint32_t(random())>=0x80000000u)item.weapon.loaded={52,1};
    item.condition=source_new_loot_condition(id,random);
    if(const auto* rule=source_spawn_value_rule(id)){
        const auto value=source_spawn_value(*rule,rule->kind==5?0u:std::uint32_t(random()),farmer_level);
        if(rule->charge)item.condition=static_cast<std::uint8_t>(value);
        else item.count=static_cast<std::uint16_t>(value);
    }
    // Source Spawn_drop branch 474096681487678 (item 245, object 1425)
    // writes var6 and var11 from the same choose(25,25,50,50,75,100) list,
    // then var5 = -1. Children 451362154700196 and 937072207683970 write the
    // magazine var3. No original event reads instance variable 11 of object
    // 1425 ([21,1425,false,null,11] does not occur), so the sampled value has
    // no proven native meaning. Keep the draw for the original RNG sequence
    // and do not map it onto native weapon state.
    if(id==245)(void)random();
    if(const auto* rule=source_spawn_magazine_rule(id)){
        unsigned count=0;
        if(std::uint32_t(random())<0x80000000u)
            count=source_spawn_round(random(),0,rule->normal_max);
        // Independent source farmer > 0 branch overrides the first amount.
        if(farmer_level>0)count=source_spawn_ceil(random(),rule->farmer_max);
        if(count)for(const auto& reload:kSourceReloadRules)
            if(reload.weapon==id && count<=reload.capacity){
                item.weapon.loaded={reload.ammo,static_cast<std::uint16_t>(count)};
                break;
            }
    }
    return item;
}
} // namespace minidayz::items
