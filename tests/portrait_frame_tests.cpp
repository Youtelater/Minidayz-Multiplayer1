// Pins the portrait gear frames that the original portrait layer events set.
// Values come from tools/stage2/build_source_portrait_frames.py.
#include "minidayz/source_portrait_layout.hpp"

#include <cassert>
#include <cstdint>

int main() {
    using namespace minidayz::hud;
    std::uint32_t frame = 99;
    // Vest layer rows read from the original compares.
    assert(source_portrait_frame(401, kSourcePortraitVestLayer, frame) && frame == 2);
    assert(source_portrait_frame(402, kSourcePortraitVestLayer, frame) && frame == 3);
    assert(source_portrait_frame(403, kSourcePortraitVestLayer, frame) && frame == 1);
    assert(source_portrait_frame(406, kSourcePortraitVestLayer, frame) && frame == 6);
    assert(source_portrait_frame(409, kSourcePortraitVestLayer, frame) && frame == 9);
    assert(source_portrait_frame(415, kSourcePortraitVestLayer, frame) && frame == 9);
    // A jacket row is not a vest row.
    assert(!source_portrait_frame(401, kSourcePortraitJacketLayer, frame));
    // Items the original never sets must stay empty.
    assert(!source_portrait_frame(400, kSourcePortraitVestLayer, frame));
    assert(!source_portrait_frame(354, kSourcePortraitJacketLayer, frame));
    assert(!source_portrait_frame(0, kSourcePortraitVestLayer, frame));
    // The bare head frames stay as decoded.
    assert(kSourcePortraitSkinFrames[1] == 29);
    assert(kSourcePortraitFrameCount > 0);
    return 0;
}
