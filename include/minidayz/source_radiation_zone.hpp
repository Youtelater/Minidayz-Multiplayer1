#pragma once
#include <cstdint>

namespace minidayz::world_source {

// Root Game_events function "wuranqu" UID316200290612230,
// Sprite514.SpawnAnotherObject(1126) on original Map layer44 "Rain",
// followed by Sprite1126.SetPosition(X+500,Y+500). Frame 0 of original
// "duqu-sheet0.png" is 2000x2000 at centered hotspot (0.5,0.5).
inline constexpr std::uint64_t kOriginalRadioactiveFunctionUid=
    316200290612230ULL;
inline constexpr std::uint16_t kOriginalRadioactiveSprite=1126;
inline constexpr std::uint32_t kOriginalRadioactiveFrame=0;
inline constexpr float kOriginalRadioactiveWidth=2000.0f;
inline constexpr float kOriginalRadioactiveHeight=2000.0f;
inline constexpr float kOriginalRadioactiveOriginX=0.5f;
inline constexpr float kOriginalRadioactiveOriginY=0.5f;
inline constexpr float kOriginalRadioactiveOffsetX=500.0f;
inline constexpr float kOriginalRadioactiveOffsetY=500.0f;
// First branch: all Mapgen514 type70 source military sites.
inline constexpr std::uint64_t kOriginalRadioactiveMilitarySpawnAction=
    513805253688873ULL;
// Root repeated category branch: selected markers receive var0*1000
// and are restored by child event130235402370103.
inline constexpr std::uint64_t kOriginalRadioactivePickedSpawnAction=
    680790671133170ULL;
// Root Game_events 737222181568007: CurrentLevel >= 4 spawns Sprite1113
// "fushequ" on items_on_ground at t621.x + 50 and random(1000,16500).
// t621 is the source b_exit placed at x=17241 on the Map layout.
// Unity 3.0.2 changes the guard to isle_split == 1 && map_three == 0
// and the upper Y bound to 16500 + map_dy (classic map_dy is 0).
inline constexpr std::uint64_t kOriginalRadiationTerminalSpawnAction=
    737222181568007ULL;
inline constexpr std::uint16_t kOriginalRadiationTerminalSprite=1113;
inline constexpr std::uint32_t kOriginalRadiationTerminalFrame=0;
inline constexpr float kOriginalRadiationTerminalWidth=174.0f;
inline constexpr float kOriginalRadiationTerminalHeight=82.0f;
inline constexpr float kOriginalRadiationTerminalX=17291.0f;
inline constexpr int kOriginalRadiationTerminalMinY=1000;
inline constexpr int kOriginalRadiationTerminalMaxY=16500;
inline constexpr bool source_radiation_terminal_spawn_allowed(
    std::int32_t isle_split,std::int32_t map_three) noexcept {
    return isle_split==1 && map_three==0;
}
inline constexpr int source_radiation_terminal_max_y(std::int32_t map_dy) noexcept {
    return kOriginalRadiationTerminalMaxY+static_cast<int>(map_dy);
}

// Sprite1126 has the full 2000px default rectangle. The source
// centre-distance filter (<=800px) lies fully within that rectangle.
inline bool source_contamination_contact(float dx,float dy) noexcept {
    return dx*dx+dy*dy<=800.0f*800.0f;
}

// Game_events 1027235222418626 clears exposure only when Sprite181 no
// longer overlaps Sprite1126. Both original frames have rectangular
// collision geometry and centered hotspots: 30x30 and 2000x2000.
// A separate source parent 708791611740826 and child 683836144144955
// also clear exposure when overlapping but distance is >800. Together
// with 1027235222418626, these cover every position outside the radius.
// Unity 3.0.2 adds pox_in == 0 to both clear branches.
constexpr bool source_contamination_overlap(float dx,float dy) noexcept {
    constexpr float reach=kOriginalRadioactiveWidth*0.5f+15.0f;
    return dx>=-reach && dx<=reach && dy>=-reach && dy<=reach;
}

// Original item_activate 8215025199251442 / 6611161850005466
// equip the underlayer IDs 133/135. MDZItemVariants links their dropped
// objects t1081/t1090 to regular mask objects t61/t1088 (250/271).
// Filter resistance is stored on the activated inner layer.
constexpr bool source_contamination_mask(std::uint16_t item,
                                         int condition_hundredths) noexcept {
    return (item==133 || item==135) && condition_hundredths>=10;
}
// Unity 3.0.2 item_activate branches 6611161850005466 /
// 8215025199251442 add player var7 != 63 to these mask equip branches.
constexpr bool source_contamination_mask_equip_allowed(
    int player_var7) noexcept {
    return player_var7!=63;
}
constexpr bool source_contamination_clear_allowed(bool pox_in) noexcept {
    return !pox_in;
}

constexpr bool original_radioactive_site_type(std::uint16_t type) noexcept {
    switch(type) {
    case 5: case 22: case 102: case 15: case 103:
    case 11: case 6: case 9: case 104: case 106: case 32:
        return true;
    default: return false;
    }
}
constexpr int original_radioactive_site_quota(std::uint8_t level,
                                                bool perk_dao_seven=false) noexcept {
    if(level==3)return 2;
    if(level>=4)return perk_dao_seven?6:3;
    return 0; // Root CurrentLevel==3, or >=4; not levels 0..2.
}
} // namespace minidayz::world_source
