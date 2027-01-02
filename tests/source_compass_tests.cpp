#include "minidayz/source_compass.hpp"

#include <cassert>
#include <cmath>
#include <cstring>

using namespace minidayz::source_compass;

int main() {
    static_assert(kItemId == 1091);
    static_assert(kHudObject == 1837);
    static_assert(kPanelObject == 1589);
    static_assert(kStaminaObject == 1590);
    static_assert(kBarObject == 2);
    static_assert(kVitalObject == 27);
    static_assert(kDarkTextObject == 1617);
    static_assert(kLightTextObject == 1618);
    static_assert(kTickSeconds == 0.06f);
    static_assert(source_compass_activation_value(100) == 99);
    static_assert(source_compass_activation_value(2) == 1);
    static_assert(source_compass_activation_value(1) == 0);
    static_assert(source_compass_activation_value(0) == -1);

    constexpr double kPi = 3.14159265358979323846;
    // Native PlayerFacing mapping: up -> 0 N, right -> 90 E,
    // down -> 180 S, left -> 270 W.
    assert(std::fabs(source_compass_heading_degrees(-kPi / 2.0) - 0.0) < 1e-9);
    assert(std::fabs(source_compass_heading_degrees(0.0) - 90.0) < 1e-9);
    assert(std::fabs(source_compass_heading_degrees(kPi / 2.0) - 180.0) < 1e-9);
    assert(std::fabs(source_compass_heading_degrees(kPi) - 270.0) < 1e-9);
    // Negative wrap matches the source branch adding 360.
    assert(std::fabs(source_compass_heading_degrees(-kPi) - 270.0) < 1e-9);
    assert(std::fabs(source_compass_heading_degrees(-3.14159265358979323846) -
                     270.0) < 1e-9);

    assert(source_compass_direction(0.0) == 0);
    assert(source_compass_direction(22.5) == 1);
    assert(source_compass_direction(337.5) == 0);
    assert(source_compass_direction(359.0) == 0);
    assert(source_compass_direction(45.0) == 1);
    assert(source_compass_direction(225.0) == 5);
    assert(source_compass_rounded_degrees(359.6) == 0);
    assert(source_compass_rounded_degrees(44.4) == 44);

    char text[64]{};
    source_compass_text(0.0, text, sizeof(text));
    assert(std::strcmp(text, "NW  \xC2\xB7  N 000\xC2\xB0  \xC2\xB7  NE") == 0);
    source_compass_text(90.0, text, sizeof(text));
    assert(std::strcmp(text, "NE  \xC2\xB7  E 090\xC2\xB0  \xC2\xB7  SE") == 0);
    source_compass_text(225.0, text, sizeof(text));
    assert(std::strcmp(text, "S  \xC2\xB7  SW 225\xC2\xB0  \xC2\xB7  W") == 0);
    source_compass_text(337.5, text, sizeof(text));
    assert(std::strcmp(text, "NW  \xC2\xB7  N 338\xC2\xB0  \xC2\xB7  NE") == 0);

    // Decoded geometry from object 2 health bar (left 304, top 23, bottom 33).
    // At full health width = 100 * 0.72 = 72, right = 376.
    assert(source_compass_icon_center_x(376.0f) == 394.0f);
    assert(source_compass_icon_center_y(23.0f, 33.0f) == 28.0f);
    assert(source_compass_panel_text_y(33.0f) == 38.0f);
    assert(source_compass_panel_center_y(33.0f) == 46.0f);
    assert(source_compass_panel_width(100.2f) == 117.0f);

    return 0;
}
