#include "minidayz/loot_source.hpp"
#include "minidayz/inventory.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
using namespace minidayz::items;

int main() {
    assert(kSourceLootPoolCount > 0);
    assert(kSourceLootChoiceCount >= kSourceLootPoolCount);
    std::uint64_t previous = 0;
    std::size_t marker_guarded_count = 0;
    std::size_t seed_guarded_count = 0;
    for (std::size_t i = 0; i < kSourceLootPoolCount; ++i) {
        const auto& pool = kSourceLootPools[i];
        assert(pool.action_uid >= previous && pool.choices > 0);
        previous = pool.action_uid;
        assert(pool.first + pool.choices <= kSourceLootChoiceCount);
        assert(source_loot_pool(i) == &pool);
        SourceLootGuardContext guards{};
        guards.marker = pool.marker;
        guards.seed_pubg = pool.seed_pubg;
        assert(!source_loot_dispatch_guarded(i, guards));
        guards.original_respawn_event_fired = true;
        assert(!source_loot_dispatch_guarded(i, guards));
        guards.all_remaining_original_guards_satisfied = true;
        assert(source_loot_dispatch_guarded(i, guards));
        if (pool.marker >= 0) {
            ++marker_guarded_count;
            guards.marker = static_cast<std::int16_t>(pool.marker+1);
            assert(!source_loot_dispatch_guarded(i, guards));
            guards.marker = pool.marker;
        }
        if (pool.seed_pubg >= 0) {
            ++seed_guarded_count;
            guards.seed_pubg = static_cast<std::int8_t>(pool.seed_pubg == 0 ? 1 : 0);
            assert(!source_loot_dispatch_guarded(i, guards));
            guards.seed_pubg = pool.seed_pubg;
        }
        for (std::size_t choice = 0; choice < pool.choices; ++choice) {
            const auto result = source_loot_choice(i, choice);
            assert(source_item_exists(result));
            assert(result == kSourceLootChoices[pool.first + choice]);
        }
        assert(source_loot_choice(i, pool.choices) == 0);
        std::uint16_t selected = 0;
        assert(source_loot_choose_from_draw(i, 0, selected));
        assert(selected == source_loot_choice(i, 0));
        assert(source_loot_choose_from_draw(i, UINT32_MAX, selected));
        assert(selected == source_loot_choice(i, pool.choices - 1));
        // Every possible choice bucket is reachable from the 32-bit domain.
        for (std::size_t choice = 0; choice < pool.choices; ++choice) {
            const auto draw = static_cast<std::uint32_t>(
                (static_cast<std::uint64_t>(choice) << 32) / pool.choices + 1);
            assert(source_loot_choose_from_draw(i, draw, selected));
            assert(selected == source_loot_choice(i, choice));
        }
    }
    assert(marker_guarded_count >= 50);
    assert(seed_guarded_count >= 20);
    // Unity 3.0.2 changed/new LOOT Respawn pools contain ported outfits,
    // foods, medical items and gear with source weights preserved.
    const std::uint16_t new_ids[] = {84, 149, 150, 217, 247, 278, 279,
        291, 416, 789, 793, 816, 854, 861, 1395, 1398, 1400, 1401, 1402,
        1403, 1404, 1405, 1410, 1411, 1412, 1413, 1414, 1415, 1416, 1417,
        1418, 1419, 1420, 1421, 1428, 1432};
    bool seen_new[sizeof(new_ids) / sizeof(new_ids[0])]{};
    for (std::size_t i = 0; i < kSourceLootChoiceCount; ++i)
        for (std::size_t j = 0; j < sizeof(new_ids) / sizeof(new_ids[0]); ++j)
            if (kSourceLootChoices[i] == new_ids[j]) seen_new[j] = true;
    for (bool seen : seen_new) assert(seen);
    assert(kSourceLootPoolCount >= 151);
    assert(!source_loot_dispatch_guarded(
        kSourceLootPoolCount, SourceLootGuardContext{}));
    assert(source_loot_pool(kSourceLootPoolCount) == nullptr);
    assert(source_loot_choice(kSourceLootPoolCount, 0) == 0);
    std::uint16_t untouched = 65535;
    assert(!source_loot_choose_from_draw(kSourceLootPoolCount, 0, untouched));
    assert(untouched == 65535);
    return 0;
}
