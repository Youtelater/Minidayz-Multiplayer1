#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace minidayz::source_compass {

// Decoded Unity 3.0.2 Compass HUD (item 1091, MDZ_COMPASS config):
// {"type":1837,"item":1091,"panel":1589,"stamina":1590,"bar":2,"vital":27}.
// The compass object 1837 has animation "Default" (32x32 compass icon from
// tk_items_B.png) and animation "panel" (64x20 compass panel from
// gui_compass_panel.png). Both art files are absent from the extracted
// assets, so the 3DS HUD uses a text/rect fallback without invented art.
inline constexpr std::uint16_t kItemId = 1091;
inline constexpr std::uint16_t kHudObject = 1837;
inline constexpr std::uint16_t kPanelObject = 1589;
inline constexpr std::uint16_t kStaminaObject = 1590;
inline constexpr std::uint16_t kBarObject = 2;
inline constexpr std::uint16_t kVitalObject = 27;
inline constexpr std::uint16_t kDarkTextObject = 1617;
inline constexpr std::uint16_t kLightTextObject = 1618;

// Compass.Tick throttle: nextAt = Clock.Now() + 0.06.
inline constexpr float kTickSeconds = 0.06f;
inline constexpr float kIconSize = 26.0f;
inline constexpr float kPanelHeight = 20.0f;
inline constexpr float kPanelPadding = 16.0f;
inline constexpr float kPanelOpacity = 0.85f;

// Decoded event UIDs.
inline constexpr std::uint64_t kUseBranch = 4107279245895499ULL;
inline constexpr std::uint64_t kUseActiveCheck = 1829291860921065ULL;
inline constexpr std::uint64_t kUseStartBranch = 975985796492800ULL;
inline constexpr std::uint64_t kHudTapBranch = 2888800131272595ULL;
inline constexpr std::uint64_t kRemoveRowBranch = 3131414190307015ULL;

// Decoded HUD colours from layout text objects 1617 (dark) and 1618 (light):
// dark rgb(34,30,24), light rgb(236,226,200), bold 9pt Arial.
inline constexpr std::uint8_t kDarkRed = 34;
inline constexpr std::uint8_t kDarkGreen = 30;
inline constexpr std::uint8_t kDarkBlue = 24;
inline constexpr std::uint8_t kLightRed = 236;
inline constexpr std::uint8_t kLightGreen = 226;
inline constexpr std::uint8_t kLightBlue = 200;

// Decoded direction names in source order.
inline constexpr const char* kDirectionNames[8] = {
    "N", "NE", "E", "SE", "S", "SW", "W", "NW"
};

inline constexpr char kAlreadyUseMessage[] = "You already use a compass.";
inline constexpr char kUseMessage[] =
    "Compass in use: your heading shows under the stamina bar. "
    "Tap its icon to take it off.";
inline constexpr char kRemoveRowMessage[] = "Remove compass";
inline constexpr char kTakenOffMessage[] = "Compass taken off.";

// Source audio action 187:81: cue pick_rifle at -8 dB.
inline constexpr float kPickRifleGain = 0.39810717f; // 10^(-8/20)

// Compass.Tick heading formula:
//   heading = fmod(player.angle * 180 / PI + 90, 360)
//   if heading < 0: heading += 360
// Player facing angles in Construct: up=-90 deg, right=0, down=90, left=180.
inline double source_compass_heading_degrees(double angle_radians) noexcept {
    if (!std::isfinite(angle_radians)) return 0.0;
    constexpr double kPi = 3.14159265358979323846;
    double heading = std::fmod(angle_radians * 180.0 / kPi + 90.0, 360.0);
    if (heading < 0.0) heading += 360.0;
    return heading;
}

// JavaScript Math.round for positive finite values used by Js.Round.
inline int source_compass_round(double value) noexcept {
    if (!std::isfinite(value)) return 0;
    const int rounded = static_cast<int>(std::floor(value + 0.5));
    return rounded;
}

// dir = round(heading / 45) mod 8.
inline int source_compass_direction(double heading) noexcept {
    int direction = source_compass_round(heading / 45.0) % 8;
    if (direction < 0) direction += 8;
    return direction;
}

// degrees = round(heading) mod 360.
inline int source_compass_rounded_degrees(double heading) noexcept {
    int degrees = source_compass_round(heading) % 360;
    if (degrees < 0) degrees += 360;
    return degrees;
}

// Source text: names[(dir+7)&7] + "  ·  " + names[dir] + " " +
//              int(degrees).ToString("000") + "°  ·  " + names[(dir+1)&7]
inline void source_compass_text(double heading, char* out,
                                std::size_t size) noexcept {
    if (!out || !size) return;
    const int direction = source_compass_direction(heading);
    const int degrees = source_compass_rounded_degrees(heading);
    const int previous = (direction + 7) & 7;
    const int next = (direction + 1) & 7;
    std::snprintf(out, size, "%s  \xC2\xB7  %s %03d\xC2\xB0  \xC2\xB7  %s",
                  kDirectionNames[previous], kDirectionNames[direction],
                  degrees, kDirectionNames[next]);
}

// Compass.Tick visible geometry from Seen(27) or Seen(2) vital bar and
// Seen(1590) or Seen(1589) or Seen(2) panel anchor.
inline float source_compass_icon_center_x(float vital_right) noexcept {
    return std::floor(vital_right + 18.0f);
}
inline float source_compass_icon_center_y(float vital_top,
                                          float vital_bottom) noexcept {
    return std::floor((vital_top + vital_bottom) * 0.5f);
}
inline float source_compass_panel_center_y(float anchor_bottom) noexcept {
    return std::floor(anchor_bottom + 5.0f) + 8.0f;
}
inline float source_compass_panel_text_y(float anchor_bottom) noexcept {
    return std::floor(anchor_bottom + 5.0f);
}
inline float source_compass_panel_width(float text_width) noexcept {
    return std::ceil(text_width) + kPanelPadding;
}

// Decoded item_activate branch returns parameter 1 - 1 through 189:272.
// The item_activate caller stores a return > 0 as the selected slot value
// and removes one item when the return is <= 0.
inline constexpr int source_compass_activation_value(
    std::uint8_t slot_value) noexcept {
    return static_cast<int>(slot_value) - 1;
}

} // namespace minidayz::source_compass
