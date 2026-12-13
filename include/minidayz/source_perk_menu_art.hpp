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
