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

} // namespace minidayz::world_source
