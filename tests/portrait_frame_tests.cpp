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
    // Jacket layer rows (source compares "tshirt", "down jacket", "suolian").
    assert(source_portrait_frame(350, kSourcePortraitJacketLayer, frame) && frame == 11);
    assert(source_portrait_frame(363, kSourcePortraitJacketLayer, frame) && frame == 0);
    assert(source_portrait_frame(368, kSourcePortraitJacketLayer, frame) && frame == 18);
    // Backpack layer rows ("taloon backpack", "improvised bag", "barsetka").
    assert(source_portrait_frame(450, kSourcePortraitBackpackLayer, frame) && frame == 1);
    assert(source_portrait_frame(454, kSourcePortraitBackpackLayer, frame) && frame == 0);
    assert(source_portrait_frame(458, kSourcePortraitBackpackLayer, frame) && frame == 9);
    // A jacket row is not a vest row.
    assert(!source_portrait_frame(401, kSourcePortraitJacketLayer, frame));
    // Helmet rows live on object 623, the same object as the bare head.
    assert(source_portrait_frame(250, kSourcePortraitHelmetLayer, frame) && frame == 17);
    assert(source_portrait_frame(272, kSourcePortraitHelmetLayer, frame) && frame == 24);
    assert(source_portrait_frame(277, kSourcePortraitHelmetLayer, frame) && frame == 32);
    // Helmet frames must never collide with the bare head frames 29 to 31.
    for (std::size_t i = 0; i < kSourcePortraitFrameCount; ++i)
        if (kSourcePortraitFrames[i].layer == kSourcePortraitHelmetLayer)
            assert(kSourcePortraitFrames[i].frame < 29 ||
                   kSourcePortraitFrames[i].frame > 31);
    // These rows come from the later template/name resolution and stay pinned.
    assert(source_portrait_frame(361, kSourcePortraitJacketLayer, frame) && frame == 10);
    assert(source_portrait_frame(367, kSourcePortraitJacketLayer, frame) && frame == 17);
    assert(source_portrait_frame(400, kSourcePortraitVestLayer, frame) && frame == 0);
    assert(source_portrait_frame(459, kSourcePortraitBackpackLayer, frame) && frame == 10);
    assert(source_portrait_frame(253, kSourcePortraitHelmetLayer, frame) && frame == 13);
    // Mask 992 has no native cheat system, so mask layer stays empty.
    assert(!source_portrait_frame(250, kSourcePortraitMaskLayer, frame));
    // Items the original never sets must stay empty.
    assert(!source_portrait_frame(0, kSourcePortraitVestLayer, frame));
    // The bare head frames stay as decoded.
    assert(kSourcePortraitSkinFrames[1] == 29);
    assert(kSourcePortraitFrameCount > 0);
    return 0;
}
