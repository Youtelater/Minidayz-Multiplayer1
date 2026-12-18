#include "minidayz/source_c4.hpp"
#include "minidayz/item_use_runtime.hpp"

#include <cassert>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    // Object 1337 is 12 x 19; PlayerBase 181 is 30 x 30.
    assert(SourceC4::overlaps_player(100.0f, 100.0f, 100.0f, 100.0f));
    assert(SourceC4::overlaps_player(100.0f, 100.0f, 120.0f, 100.0f));
    assert(!SourceC4::overlaps_player(100.0f, 100.0f, 122.0f, 100.0f));
    assert(SourceC4::overlaps_player(100.0f, 100.0f, 100.0f, 123.0f));
    assert(!SourceC4::overlaps_player(100.0f, 100.0f, 100.0f, 125.0f));
    assert(!SourceC4::overlaps_player(0.0f, 0.0f, 22.0f, 25.0f));

    // Full-frame placement rectangle overlap for the 1338 family checks.
    WorldPlacement wall{};
    wall.x = 110.0f; wall.y = 100.0f;
    wall.width = 20.0f; wall.height = 20.0f;
    wall.origin_x = 0.5f; wall.origin_y = 0.5f;
    assert(SourceC4::overlaps_placement(100.0f, 100.0f, wall));
    wall.x = 130.0f;
    assert(!SourceC4::overlaps_placement(100.0f, 100.0f, wall));

    // 803724165956294: one extra c4_boom call for 1048/1051, one for 1057.
    assert(SourceC4::extra_bursts(false, false) == 0);
    assert(SourceC4::extra_bursts(true, false) == 1);
    assert(SourceC4::extra_bursts(false, true) == 1);
    assert(SourceC4::extra_bursts(true, true) == 2);

    // Source constants: Wait 2 / 15 fragments per call / three baseline
    // calls at 0.05 s spacing / c4_boom -5 dB and f1_explode +10 dB.
    assert(SourceC4::kPlaceSeconds == 2.0f);
    assert(SourceC4::kFragmentsPerBurst == 15);
    assert(SourceC4::kBaselineBursts == 3);
    assert(SourceC4::kBurstIntervalSeconds == 0.05f);
    assert(SourceC4::kGroundObject == 1337);
    assert(SourceC4::kExplosionObject == 1338);
    assert(SourceC4::kFragmentObject == 273);

    // 858279677552508 visual objects and their source Fade/animations.
    assert(SourceC4::kMuzzleFlashObject == 263);
    assert(SourceC4::kHoleObject == 268);
    assert(SourceC4::kParticleObject == 271);
    assert(SourceC4::kGroundBurstObject == 269);
    assert(SourceC4::kCarBurstObject == 821);
    // noice() only affects these NPC/animal objects, none modeled natively.
    assert(SourceC4::kNoiceAffectedObjectCount == 11);
    assert(SourceC4::kNoiceAffectedObjects[0] == 478);
    assert(SourceC4::kNoiceAffectedObjects[10] == 723);
    assert(SourceC4::kNoiceRadius == 500.0f);
    assert(SourceC4::kUnreachableNoiceRadius == 800.0f);
    assert(SourceC4::kUnreachableNoiceWaitSeconds == 1.0f);
    assert(SourceC4::kSelfDestroySeconds == 0.10f);
    assert(SourceC4::kMuzzleFlashFadeSeconds == 0.2f);
    assert(SourceC4::kHoleFadeSeconds == 1.0f);
    assert(SourceC4::kGroundBurstWaitSeconds == 10.0f);
    assert(SourceC4::kGroundBurstFadeSeconds == 2.0f);
    assert(SourceC4::kCarBurstWaitSeconds == 1.0f);
    assert(SourceC4::kCarBurstFadeSeconds == 0.1f);
    assert(SourceC4::kVisualLifetimeSeconds == 12.0f);
    assert(SourceC4::visual_opacity(0.0f, 0.0f, 0.2f) == 1.0f);
    assert(std::fabs(SourceC4::visual_opacity(0.1f, 0.0f, 0.2f) - 0.5f) < 1e-6f);
    assert(SourceC4::visual_opacity(0.2f, 0.0f, 0.2f) == 0.0f);
    assert(SourceC4::visual_opacity(9.9f, 10.0f, 2.0f) == 1.0f);
    assert(std::fabs(SourceC4::visual_opacity(11.0f, 10.0f, 2.0f) - 0.5f) < 1e-6f);
    assert(SourceC4::visual_opacity(12.0f, 10.0f, 2.0f) == 0.0f);
    assert(SourceC4::visual_frame(0.0f, 10.0f, 11) == 0);
    assert(SourceC4::visual_frame(0.95f, 10.0f, 11) == 9);
    assert(SourceC4::visual_frame(2.0f, 10.0f, 11) == 10);
    assert(SourceC4::visual_frame(0.05f, 20.0f, 11) == 1);
    assert(SourceC4::visual_frame(5.0f, 20.0f, 11) == 10);

    ItemUseRuntime runtime;
    assert(runtime.begin_c4_place());
    assert(runtime.remaining() == 2.0f);
    assert(runtime.using_item_animation());
    assert(runtime.consume_elapsed() == 0.0f);
    ItemUseRuntime restored;
    assert(restored.restore(runtime.snapshot()));
    assert(restored.busy());
    assert(restored.remaining() == 2.0f);
    return 0;
}
