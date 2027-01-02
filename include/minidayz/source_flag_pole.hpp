#pragma once
#include <cmath>
#include <cstdint>

namespace minidayz::world_source {

// Unity 3.0.2 item_activate branches 7438328442608170 (primary) and
// 3926908651590308 (secondary) call Building_mode(22), then return -1 so
// one Flag Pole Kit 796 is consumed. The cancel child 7330696568217781
// checks ghost 573 frame22 and Check_space_inventory(-1,796) refunds it.
inline constexpr std::uint16_t kSourceFlagPoleKitItem=796;
inline constexpr std::uint16_t kSourceFlagPoleObject=1539;
inline constexpr std::uint16_t kSourceFlagClothObject=1540;
inline constexpr std::uint16_t kSourceFlagRagItem=26;
inline constexpr std::uint16_t kSourceFlagRagsRequired=3;
inline constexpr std::uint16_t kSourceFlagDyeItem=705;
inline constexpr std::uint16_t kSourceFlagDismantleShovel=201;
inline constexpr std::uint16_t kSourceFlagDismantlePickaxe=206;
inline constexpr std::uint8_t kSourceFlagBuildMode=22;
inline constexpr std::uint8_t kSourceFlagBuildVariant=4;
inline constexpr std::uint16_t kSourceFlagGhostObject=573;
inline constexpr std::uint32_t kSourceFlagGhostFrame=22;
inline constexpr float kSourceFlagGhostWidth=15.0f;
inline constexpr float kSourceFlagGhostHeight=8.0f;
inline constexpr float kSourceFlagGhostOriginX=0.3f;
inline constexpr float kSourceFlagGhostOriginY=0.7f;
inline constexpr float kSourceFlagPlaceRadius=100.0f;
inline constexpr float kSourceFlagBuildDelay=1.0f;
inline constexpr float kSourceFlagPoleWidth=32.0f;
inline constexpr float kSourceFlagPoleHeight=43.0f;
inline constexpr float kSourceFlagPoleOriginX=0.046875f;
inline constexpr float kSourceFlagPoleOriginY=0.9767441860465116f;
inline constexpr float kSourceFlagClothOffsetX=1.5f;
inline constexpr float kSourceFlagClothOffsetY=41.0f;
inline constexpr const char* kSourceFlagPoleLayer="Buildings";
inline constexpr const char* kSourceFlagPoleAnimation="pole";
inline constexpr const char* kSourceFlagRaisedAnimation="flag";
inline constexpr std::uint16_t kSourceFlagPoleAnimationIndex=0u;
inline constexpr std::uint16_t kSourceFlagRaisedAnimationIndex=1u;
inline constexpr const char* kSourceFlagClothAnimation="wave";
inline constexpr std::uint32_t kSourceFlagClothFrames=3;
inline constexpr std::uint16_t kSourceFlagClothWidth=14;
inline constexpr std::uint16_t kSourceFlagClothHeight=13;
inline constexpr float kSourceFlagClothFps=4.0f;
// Derived texture atlas: 14 dye states x 3 wave frames, built from the
// original flag_cloth.png with the decoded Adjust HSL shader.
inline constexpr const char* kSourceFlagClothAtlasSheet="source_flag_cloth_dye";
inline constexpr float kSourceFlagHangRange=60.0f;
inline constexpr float kSourceFlagToolRange=80.0f;
inline constexpr std::uint8_t kSourceFlagMaxDye=13;
inline constexpr float kSourceFlagHangDelay=3.0f;
inline constexpr float kSourceFlagTakeDelay=2.0f;
inline constexpr float kSourceFlagDismantleDelay=5.0f;
inline constexpr const char* kSourceFlagHangHintMessage=
    "Hang a flag: use 3 rags at the pole. Take the pole down with a shovel or a pickaxe.";
inline constexpr const char* kSourceFlagTakeHintMessage=
    "Long press the button to take the flag down.";
inline constexpr const char* kSourceFlagToolHintMessage=
    "Long press the button to take the pole down.";
inline constexpr const char* kSourceFlagDyeHintMessage=
    "Stand at a flag pole with a flag to dye it.";
inline constexpr const char* kSourceFlagTakenMessage="Flag taken down.";
inline constexpr const char* kSourceFlagPoleTakenMessage="Flag pole taken down.";

inline constexpr std::uint64_t kSourceFlagUseBranchPrimary=7438328442608170ULL;
inline constexpr std::uint64_t kSourceFlagUseBranchSecondary=3926908651590308ULL;
inline constexpr std::uint64_t kSourceFlagPlacementEvent=2900014501960360ULL;
inline constexpr std::uint64_t kSourceFlagCancelRefundEvent=7330696568217781ULL;
inline constexpr std::uint64_t kSourceFlagGhostFrameEvent=893727135653084ULL;
inline constexpr std::uint64_t kSourceFlagHangEvent=654586559838247ULL;
inline constexpr std::uint64_t kSourceFlagDyeEvent=2859617619992372ULL;
inline constexpr std::uint64_t kSourceFlagTakeEvent=5553213093360323ULL;
inline constexpr std::uint64_t kSourceFlagDismantleEvent=1177142582731047ULL;
inline constexpr std::uint64_t kSourceFlagGiveRagsEvent=4156562149836691ULL;
inline constexpr std::uint64_t kSourceFlagClothSyncEvent=7013934960280697ULL;
inline constexpr std::uint64_t kSourceFlagToolCheckEvent=4075344300850402ULL;
inline constexpr std::uint64_t kSourceFlagDyeSubmenuEvent=502757236571405ULL;
inline constexpr std::uint64_t kSourceFlagHangSubmenuEvent=3107532927280261ULL;
inline constexpr std::uint64_t kSourceFlagTakeFlowEvent=2512317779226554ULL;
inline constexpr std::uint64_t kSourceFlagLongEvent=7859796480357922ULL;
inline constexpr std::uint64_t kSourceFlagShortEvent=2794309938204872ULL;
inline constexpr std::uint64_t kSourceFlagDismantleFlowEvent=487422144529602ULL;

// Original validity event 1309041319413742 uses distance <=100 from ghost
// 573 to player 181; common invalid overlays use ghost collision masks.
inline bool source_flag_pole_site_within_range(
    float player_x,float player_y,
    float ghost_x,float ghost_y) noexcept {
    if(!std::isfinite(player_x)||!std::isfinite(player_y)||
       !std::isfinite(ghost_x)||!std::isfinite(ghost_y))return false;
    return std::hypot(player_x-ghost_x,player_y-ghost_y)<=
           kSourceFlagPlaceRadius;
}

// flag_tool_check 4075344300850402: held tool for long-press dismantle.
inline bool source_flag_dismantle_tool_ok(std::uint16_t item_id) noexcept {
    return item_id==kSourceFlagDismantleShovel ||
           item_id==kSourceFlagDismantlePickaxe;
}

// Hang/dye events 3107532927280261 / 502757236571405 use distance <=60;
// short/long flag interactions 2794309938204872 / 7859796480357922 use <=80.
inline bool source_flag_range_ok(float player_x,float player_y,
    float pole_x,float pole_y,float range) noexcept {
    if(!std::isfinite(player_x)||!std::isfinite(player_y)||
       !std::isfinite(pole_x)||!std::isfinite(pole_y)||
       !std::isfinite(range)||range<0.0f)return false;
    return std::hypot(player_x-pole_x,player_y-pole_y)<=range;
}

// flag_dye 2859617619992372: (var4 < 13) ? var4 + 1 : 0.
inline std::uint8_t source_flag_dye_next(std::uint8_t current) noexcept {
    return current<kSourceFlagMaxDye
        ? static_cast<std::uint8_t>(current+1u):0u;
}

// Construct Colors effect is Adjust HSL: parameter 0 hue rotate 0..100
// (0..360 degrees), parameter 1 saturation 0..100 (100 = original), and
// parameter 2 luminosity 0..200 (100 = original).
// Object 1540 sync event 7013934960280697 formulas from pole var4 0..13:
//   hue = (var4>0 && var4<13) ? (var4-1)*100/12 : 0
//   saturation = (var4>0 && var4<13) ? 100 : 0
//   luminosity = var4==0 ? 160 : (var4==13 ? 45 : 100)
struct SourceFlagClothColor {
    float hue_rotate{};
    float saturation{};
    float luminosity{};
};
inline SourceFlagClothColor source_flag_cloth_color(
        std::uint8_t dye) noexcept {
    if(dye>kSourceFlagMaxDye)dye=0;
    const bool hue=dye>0 && dye<kSourceFlagMaxDye;
    SourceFlagClothColor result{};
    result.hue_rotate=hue
        ? static_cast<float>(dye-1u)*100.0f/12.0f:0.0f;
    result.saturation=hue?100.0f:0.0f;
    result.luminosity=dye==0?160.0f:(dye==kSourceFlagMaxDye?45.0f:100.0f);
    return result;
}

// Original wave animation loops 3 frames at 4 fps.
inline std::uint32_t source_flag_cloth_frame(float seconds) noexcept {
    if(!std::isfinite(seconds)||seconds<=0.0f)return 0u;
    return static_cast<std::uint32_t>(seconds*kSourceFlagClothFps)%
           kSourceFlagClothFrames;
}

// Select the dyed wave frame from the generated flag cloth atlas.
inline std::uint32_t source_flag_cloth_atlas_frame(
        std::uint8_t dye,std::uint32_t wave) noexcept {
    if(dye>kSourceFlagMaxDye)dye=0u;
    return static_cast<std::uint32_t>(dye)*kSourceFlagClothFrames+
           wave%kSourceFlagClothFrames;
}

} // namespace minidayz::world_source
