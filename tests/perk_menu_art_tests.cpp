// Source perk menu art constants (objects 551, 970, 654, 632, 605).
// These values come from the decoded root Construct project; a wrong object
// ID or frame rule would silently draw another perk's icon.
#include "minidayz/source_perk_menu_art.hpp"

#include <cassert>
#include <cstddef>

int main() {
    using namespace minidayz::items::ui;
    static_assert(kPerkIconObject == 551);
    static_assert(kPerkLevelObject == 970);
    static_assert(kPerkSelectObject == 654);
    static_assert(kPerkPanelObject == 632);
    static_assert(kPerkBuyObject == 605);
    static_assert(kPerkIconFrames == 16);
    static_assert(kPerkLevelFrames == 3);
    static_assert(kPerkBuyFrames == 2);

    // One authored icon frame per perk, in menu order.
    for (std::size_t i = 0; i < kPerkIconFrames; ++i)
        assert(perk_icon_frame(i) == i);
    // An index past the authored grid must not wrap onto perk 0.
    assert(perk_icon_frame(kPerkIconFrames) == kPerkIconFrames);
    assert(perk_icon_frame(99) == kPerkIconFrames);

    // Level pips are 0, 1 and 2; the source authors no third pip.
    assert(perk_level_frame(0) == 0);
    assert(perk_level_frame(1) == 1);
    assert(perk_level_frame(2) == 2);
    assert(perk_level_frame(3) == 2);
    assert(perk_level_frame(255) == 2);
    return 0;
}
