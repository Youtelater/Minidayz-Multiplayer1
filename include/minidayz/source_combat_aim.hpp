#pragma once
#include <algorithm>
#include <cstdint>
#include "minidayz/generated/unity_302_weapon_catalog.hpp"

namespace minidayz::items {
// Original Game_events set_wpn_dispersion_f (413031251531079),
// set_wpn_dispersion_p (474158843142732). Keys are Construct player
// instance variables 1 and 44, NOT inventory item IDs.
struct SourceAimParameters {
    float maximum, resting, recovery, per_shot, moving;
};
struct SourceAimRow { std::uint8_t code; SourceAimParameters aim; };
inline constexpr SourceAimRow kPrimaryAim[] = {
    {2,{25,3,1,20,5}}, {37,{25,3,1,20,5}},
    {42,{25,5,1.5,4,2.5}}, {43,{25,5,1.5,6,3}},
    {22,{25,5,1.5,6,2}}, {39,{25,5,1.5,6,2}},
    {30,{25,6,1.5,6,2}}, {44,{25,4,1.5,3,2}},
    {49,{25,5,1.5,4,3}}, {51,{6,5,1.5,1,1}},
    {45,{25,4,1.5,3,2}}, {3,{25,4,1.5,3,2}},
    {35,{25,4,1.5,3,2}}, {4,{30,13,1,20,2}},
    {5,{25,5,1.5,4,2}}, {46,{25,5,1.5,4,2}},
    {6,{25,5,1.5,5,2}}, {36,{25,5,1.5,5,2}},
    {7,{25,8,2,4,1}}, {47,{25,8,2,4,1}},
    {8,{25,4,1.5,10,4}}, {50,{25,3,1.5,20,5}},
    {10,{25,3,1.5,3,3}}, {11,{30,15,1,20,2}},
    {13,{25,6,2,20,3}}, {14,{25,3,2,20,3}},
    {16,{25,4,2,8,3}}, {17,{25,5,2,10,3}},
    {18,{25,3,1.5,13,5}}, {53,{25,5,1.5,6,2}},
    {19,{20,10,2,1,0}}, {21,{20,9,2,2,0}},
    {23,{20,4,1.5,6,2}}, {52,{11,10,1.5,.5,.5}},
    {24,{30,17,1,19,2}}, {38,{30,17,1,19,2}},
    {25,{25,3,1.5,1.5,2.5}}, {41,{25,3,1.5,1.5,2.5}},
    {26,{20,8,2,3,0}}, {27,{25,5,1.5,3,3}},
    {28,{25,2,1.5,4,2}}, {48,{25,3,1.5,4,2}},
    {29,{25,3,1.5,9,5}}, {31,{25,4,1.5,3,2}},
    {32,{30,15,1.5,20,2}}, {33,{25,4,1.5,3,3}},
    {40,{25,4,1.5,3,3}}, {34,{25,10,2,2,0}},
};
inline constexpr SourceAimRow kQuickAim[] = {
    {1,{20,6,4,9,2}}, {2,{20,6,4,10,2}},
    {3,{25,6,2,15,3}}, {4,{20,5,4,10,2}},
    {5,{20,4,4,9,3}}, {6,{30,13,3,20,2}},
    {7,{25,12,3,25,1}}, {8,{20,5,4,10,2}},
    {9,{20,10,3,2,0}}, {17,{20,10,3,2,0}},
    {10,{25,11,3,17,2}}, {11,{20,8,4,10,2}},
    {12,{20,9,4,8,2}}, {13,{20,6,3,13,2}},
    {14,{20,8,3,6,2}}, {15,{25,12,3,10,2}},
    {18,{25,12,3,10,2}}, {16,{20,1,2,25,2}},
};
struct SourceAimModifiers {
    std::uint8_t var17{}, var18{}, var20{};
    bool perk_gunjiaojia{};
    // Unity 3.0.2 Harris bipod item 820 on weapon 249: aim event child
    // 3176656517030151 applies these four changes after all other modifiers.
    bool harris_bipod{};
};
// Unity 3.0.2 aim modifier set (events 413031251531079 / 474158843142732):
// var17 reductions add codes 9..14 (9->2, 10->2, 11->1 plus cooldown *1.1,
// 12->4, 13->4, 14->3); var20 grips add 11..26 with the decoded per_shot,
// recovery, angle_max and run_penalty branches. Old codes 1..8 and 3/4/5/6/9/10
// keep their original values.
constexpr void source_apply_aim_modifiers(bool quick, SourceAimModifiers m,
        SourceAimParameters& out) noexcept {
    if(quick) {
        if(m.var18==1)out.resting-=2;
        return;
    }
    if(m.var18==3) {out.resting-=8;out.maximum-=8;}
    constexpr float reductions[]={0,1,2,2,2,3,2,2,1,2,2,1,4,4,3};
    if(m.var17<15)out.resting-=reductions[m.var17];
    if(m.var17==11)out.recovery*=1.1f;
    const bool per_shot_reduce=m.var20==3||m.var20==4||
        (m.var20>=9&&m.var20<=26);
    if(per_shot_reduce)out.per_shot*=.7f;
    if(m.perk_gunjiaojia)out.per_shot*=.2f;
    const bool recovery_step=m.var20==5||m.var20==6||
        (m.var20>=9&&m.var20<=18);
    if(recovery_step)out.recovery*=1.3f;
    if(m.var20==17||m.var20==18||m.var20==22||m.var20==23)
        out.per_shot*=.93f;
    if(m.var20==15||m.var20==16||m.var20==21||m.var20==26)
        out.maximum*=.9f;
    if(m.var20==13||m.var20==14||m.var20==20||m.var20==24)
        out.recovery*=1.15f;
    if(m.var20==11||m.var20==12||m.var20==19||m.var20==25)
        out.moving*=.8f;
    if(m.harris_bipod){
        out.per_shot*=.45f;
        out.recovery*=1.3f;
        out.maximum*=.85f;
        out.resting=std::max(out.resting-2.0f,0.0f);
    }
}
// The caller must supply modifiers from the source weapon instance selected
// by the corresponding function's UID guard. Unknown codes fail closed.
// Modifier order is preserved; clamping belongs to Player_check_targets.
constexpr bool source_aim_parameters(bool quick, std::uint8_t code,
    SourceAimModifiers m, SourceAimParameters& out) noexcept {
    if(quick) {
        for(const auto& r:kQuickAim) if(r.code==code) {
            out=r.aim;
            source_apply_aim_modifiers(true,m,out);
            return true;
        }
        if(const auto* row=unity_302_aim_row(code)) {
            out={row->maximum,row->resting,row->recovery,row->per_shot,row->moving};
            source_apply_aim_modifiers(true,m,out);
            return true;
        }
        return false;
    }
    for(const auto& r:kPrimaryAim) if(r.code==code) {
        out=r.aim;
        source_apply_aim_modifiers(false,m,out);
        return true;
    }
    if(const auto* row=unity_302_aim_row(code)) {
        out={row->maximum,row->resting,row->recovery,row->per_shot,row->moving};
        source_apply_aim_modifiers(false,m,out);
        return true;
    }
    return false;
}
} // namespace minidayz::items
