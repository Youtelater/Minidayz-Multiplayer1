#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
// Generated from root Game_events, car Sprite241, not invented loot.
struct OriginalCarTrunkPool {std::uint64_t event_uid;
 std::uint32_t first;std::uint16_t count;
 std::uint8_t frame_first;std::uint8_t frame_mask;};
inline constexpr std::uint8_t kOriginalCarTrunkBaseChance=50;
inline constexpr std::uint8_t kOriginalCarTrunkBonusOnTrunkster=10;
inline constexpr std::uint8_t kOriginalCarTrunkExtraChance=10;
inline constexpr std::uint8_t kOriginalCarTrunkRollMax=100;
inline constexpr float kOriginalCarTrunkInteractionRange=100.0f;
inline constexpr std::uint16_t kOriginalCarTrunkDropImagepoint=3;
inline constexpr std::uint16_t kOriginalCarTrunkItems[]={
 1,2,3,5,6,7,8,9,8,9,8,9,24,20,254,256,300,302,350,352,
 200,203,39,49,44,252,253,254,256,259,300,301,302,350,352,353,354,356,357,4,
 25,16,17,24,20,22,24,153,154,155,450,200,201,202,203,205,164,166,52,39,
 40,41,50,58,58,752,256,257,300,304,12,16,17,352,354,256,257,300,12,16,
 17,352,354,181,183,200,264,41,100,100,155,20,360,
};
inline constexpr OriginalCarTrunkPool kOriginalCarTrunkPools[]={
 {226004896143721ULL,0,25,0,41},
 {880252604545313ULL,25,41,1,2},
 {961432369386549ULL,66,27,2,20},
};
} // namespace minidayz::items
