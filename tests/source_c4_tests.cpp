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
