#pragma once
#include <cstddef>
#include <cstdint>

namespace minidayz::items::ui {

// Original perk menu art from the root Construct project (GUI_layout,
// layer GUI_drag / player). One 90x90 icon per perk, a three-frame level
// pip, the 95x95 selection ring and the 92x42 panel card. The native perks
// screen used plain coloured rectangles; it now draws these source frames.
inline constexpr std::uint16_t kPerkIconObject=551;   // gui_perk_icon
inline constexpr std::uint16_t kPerkLevelObject=970;  // gui_perk_icon_lvl
inline constexpr std::uint16_t kPerkSelectObject=654; // gui_perk_icon_select
inline constexpr std::uint16_t kPerkPanelObject=632;  // gui_perk_panel
inline constexpr std::uint16_t kPerkBuyObject=605;    // gui_perk_icon_buy
inline constexpr std::uint32_t kPerkIconFrames=16;
inline constexpr std::uint32_t kPerkLevelFrames=3;
inline constexpr std::uint32_t kPerkBuyFrames=2;

// Original HUD perks button t602 (gui_btn_perks-sheet0, 29x32). Source
// events switch its animation to the chosen survivor skin through
// Player_skin_type: 1 White, 2 Yellow, 3 Black, 4 Boxer, 5 Biker,
// 6 Veteran, 7 Redneck, 8 Doc, 9 Hanzo, 10 Survivalist, 11 Maniac,
// 12 Bandit, 13 Kate, 14 Jasmine, 15 Aika, 17 Pilot, 18 Jager,
// 19 Scientist, 20 Guard, 21 Mike, 22 Bandit_Black. Animation 0
// "Tutorial" is tutorial-only and 16 "Zed" is not a playable skin.
// The table order is kOriginalPlayerSkins in player_skin_source.hpp:
// the three default skins are def_1=White, def_2=Yellow, def_3=Black
// and ganzo is Hanzo.
inline constexpr std::uint16_t kPerkButtonObject=602;
inline constexpr std::size_t kPerkButtonSkinCount=21;
inline constexpr std::uint16_t kPerkButtonAnimationForSkin[kPerkButtonSkinCount]={
    2,  // def_2 -> Yellow
    15, // aika -> Aika
    12, // bandit -> Bandit
    22, // bandit_black -> Bandit_Black
    4,  // boxer -> Boxer
    1,  // def_1 -> White
    3,  // def_3 -> Black
    8,  // doc -> Doc
    9,  // ganzo -> Hanzo
    20, // guard -> Guard
    18, // jager -> Jager
    14, // jasmine -> Jasmine
    13, // kate -> Kate
    11, // maniac -> Maniac
    21, // mike -> Mike
    17, // pilot -> Pilot
    7,  // redneck -> Redneck
    19, // scientist -> Scientist
    10, // survivalist -> Survivalist
    6,  // veteran -> Veteran
    5,  // biker -> Biker
};
constexpr std::uint16_t perk_button_animation(std::size_t skin_index) noexcept {
    return skin_index<kPerkButtonSkinCount
        ? kPerkButtonAnimationForSkin[skin_index] : 1u;
}

// The source authors one icon frame per perk, in the same order as the
// perk menu. Never wrap an unknown index onto a different perk's art.
constexpr std::uint32_t perk_icon_frame(std::size_t menu_index) noexcept {
    return menu_index<kPerkIconFrames ? static_cast<std::uint32_t>(menu_index)
                                      : kPerkIconFrames;
}
// Level frames are 0, 1 and 2 pips. A higher native level clamps to the
// full frame because the source never authors a fourth.
constexpr std::uint32_t perk_level_frame(unsigned level) noexcept {
    return level<kPerkLevelFrames ? level : kPerkLevelFrames-1u;
}

} // namespace minidayz::items::ui
