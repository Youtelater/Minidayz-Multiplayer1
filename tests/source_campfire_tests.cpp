#include "minidayz/source_campfire.hpp"
#include "minidayz/item_use_runtime.hpp"

#include <cassert>

using namespace minidayz::items;

int main() {
    {
        CampfireSystem fires;
        assert(fires.deploy(100.0f, 200.0f));            // var1 = 3 uses, var0 = 0
        assert(fires.count() == 1);
        const auto* fire = fires.at(0);
        assert(fire && !fire->lit && fire->uses == 3);
        assert(fires.source_frame(*fire) == 0);
        // Player far away cannot light it.
        assert(fires.find_unlit_overlapping(300.0f, 200.0f) == -1);
        // Player overlapping object 262 can light it.
        assert(fires.find_unlit_overlapping(100.0f, 200.0f) == 0);
        assert(fires.light(0));
        fire = fires.at(0);
        assert(fire->lit && fire->burn_remaining == SourceCampfire::kBurnSeconds);
        assert(!fires.light(0));                          // already burning
        assert(fires.find_unlit_overlapping(100.0f, 200.0f) == -1);
        // Source animation "on" is 15 fps over four frames.
        assert(fires.source_frame(*fire) == 0);
        fires.update(1.0f);
        fire = fires.at(0);
        assert(fire->lit && fires.source_frame(*fire) == 3);
        fires.update(1.0f);                               // 2.0 s * 15 = 30 -> 2
        fire = fires.at(0);
        assert(fires.source_frame(*fire) == 2);
        fires.update(0.1f);                               // 2.1 s * 15 = 31 -> 3
        fire = fires.at(0);
        assert(fires.source_frame(*fire) == 3);
        // Timer "Burn" 180: goes off and loses one use.
        fires.update(180.0f);
        fire = fires.at(0);
        assert(fire && !fire->lit && fire->uses == 2);
        // Light again and let two more burns finish: object 262 is destroyed.
        assert(fires.light(0));
        fires.update(180.0f);
        fire = fires.at(0);
        assert(fire && !fire->lit && fire->uses == 1);
        assert(fires.light(0));
        assert(fires.any_lit());
        fires.update(180.0f);
        assert(fires.count() == 0);
        assert(!fires.any_lit());
    }
    {
        CampfireSystem fires;
        assert(fires.deploy(100.0f, 200.0f));
        assert(!fires.any_lit());
        auto snapshot = fires.snapshot();
        assert(CampfireSystem::valid_snapshot(snapshot));
        assert(snapshot.count == 1);
        CampfireSystem restored;
        assert(restored.restore(snapshot));
        assert(restored.count() == 1);
        assert(restored.find_unlit_overlapping(100.0f, 200.0f) == 0);
        assert(restored.light(0));
        restored.update(10.0f);
        auto lit_snapshot = restored.snapshot();
        assert(lit_snapshot.fires[0].lit);
        assert(lit_snapshot.fires[0].burn_remaining == 170.0f);
        CampfireSystem lit_restored;
        assert(lit_restored.restore(lit_snapshot));
        assert(lit_restored.any_lit());
        assert(lit_restored.at(0)->burn_remaining == 170.0f);
        auto bad = lit_snapshot;
        bad.fires[0].burn_remaining = 0.0f;
        assert(!CampfireSystem::valid_snapshot(bad));
        bad = lit_snapshot;
        bad.count = CampfireSystem::kMaxCampfires + 1;
        assert(!CampfireSystem::valid_snapshot(bad));
    }
    {
        // Root items 24/125: 3 s Wait lights the overlapped fire.
        ItemUseRuntime action;
        assert(action.begin_campfire_light(ItemUseRuntime::kCampfireMatchItemId));
        assert(action.remaining() == 3.0f);
        assert(action.using_item_animation());
        ItemUseRuntime restored;
        assert(restored.restore(action.snapshot()));
        assert(restored.busy());
        assert(restored.remaining() == 3.0f);
        ItemUseRuntime lighter;
        assert(lighter.begin_campfire_light(ItemUseRuntime::kCampfireLighterItemId));
        assert(lighter.remaining() == 3.0f);
        assert(!lighter.begin_campfire_light(99));
    }
    {
        // Root item 23 subevent 309928188204689: Wait 3 then deploy.
        ItemUseRuntime action;
        assert(action.begin_campfire_deploy());
        assert(action.remaining() == 3.0f && !action.using_item_animation());
        ItemUseRuntime restored;
        assert(restored.restore(action.snapshot()));
        assert(restored.busy());
    }
    return 0;
}
