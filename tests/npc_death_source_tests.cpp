#include "minidayz/source_npc_death.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

int main() {
    using namespace minidayz::stage1;

    static_assert(kSourceNpcDeathEventUid == 5981886151615424ULL);
    static_assert(kSourceNpcSpawnDropFunctionUid == 5418835019314848ULL);
    static_assert(kSourceNpcDeathActorObject == 1062);
    static_assert(kSourceNpcDeathMarkerObject == 216);
    static_assert(kSourceNpcDeathControllerCount == 5);
    static_assert(kSourceNpcDeathCorpseCount == 30);
    static_assert(kSourceNpcDeathDirectDropCount == 14);
    static_assert(kSourceNpcDeath719DropCount == 11);
    static_assert(kSourceNpcDeathChooseRuleCount == 5);

    // Controller cleanup and marker lookup.
    const auto* c256 = source_npc_death_controller(256);
    const auto* c720 = source_npc_death_controller(720);
    const auto* c279 = source_npc_death_controller(279);
    const auto* c400 = source_npc_death_controller(400);
    const auto* c719 = source_npc_death_controller(719);
    assert(c256 && c720 && c279 && c400 && c719);
    assert(!source_npc_death_controller(1062));
    assert(c256->marker_lookup_index == 1);
    assert(c720->marker_lookup_index == 1);
    assert(c279->marker_lookup_index == 1);
    assert(c400->marker_lookup_index == 1);
    assert(c719->marker_lookup_index == 2);
    for (const auto& controller : kSourceNpcDeathControllers) {
        assert(controller.disables_turret);
        assert(controller.destroys_controller);
        assert(controller.destroys_actor_1062);
        assert(controller.calls_player_check_targets);
        assert(controller.clears_linked_hp_bar_608);
        assert(controller.destroys_linked_1414 ==
               (controller.controller_object == 400));
    }

    // Decoded old-source corpse rows, including old rows that exist only
    // under a specific controller/type pair.
    struct CorpseCase {
        std::uint16_t controller;
        std::uint8_t type;
        std::uint16_t object;
        const char* animation;
        float scale;
    };
    const CorpseCase old_cases[] = {
        {256, 1, 219, "die", 0.0f},
        {256, 2, 598, "die", 0.0f},
        {256, 3, 599, "die", 0.0f},
        {256, 4, 594, "die", 0.0f},
        {256, 5, 596, "die", 0.0f},
        {256, 6, 601, "die", 0.0f},
        {256, 12, 717, "die", 0.0f},
        {256, 18, 933, "die", 0.0f},
        {256, 19, 957, "die", 0.0f},
        {256, 20, 983, "die", 0.0f},
        {720, 13, 721, "die", 0.0f},
        {279, 6, 222, "die", 0.0f},
        {279, 7, 595, nullptr, 0.0f},
        {279, 8, 592, "die", 0.0f},
        {279, 9, 1251, "die", 1.1f},
        {400, 9, 403, "die", 0.0f},
        {400, 10, 606, "die", 0.0f},
        {400, 11, 607, "die", 0.0f},
        {400, 16, 782, "die", 0.0f},
        {400, 21, 1317, "die", 1.1f},
        {400, 22, 1332, "die", 1.1f},
        {400, 24, 1415, "die", 0.0f},
        {719, 14, 731, "die", 0.0f},
        {719, 15, 733, "die", 0.0f},
        {719, 17, 887, "die", 0.0f},
        {719, 20, 965, "die", 0.0f},
        {719, 23, 1378, "die", 0.0f},
    };
    for (const auto& item : old_cases) {
        const auto* row = source_npc_death_corpse(item.controller, item.type);
        assert(row);
        assert(row->corpse_object == item.object);
        assert(std::strcmp(row->layer, "items_on_ground") == 0);
        if (item.animation == nullptr) {
            assert(row->animation == nullptr);
        } else {
            assert(row->animation && std::strcmp(row->animation, item.animation) == 0);
        }
        assert(row->scale == item.scale);
    }
    // Wrong controller for an otherwise known type does not resolve.
    assert(!source_npc_death_corpse(256, 7));
    assert(!source_npc_death_corpse(720, 1));
    assert(!source_npc_death_corpse(400, 1));

    // Unity 3.0.2 additions: 279/26 -> 1888, 400/25 -> 1883, 400/30..31 -> 1863.
    const auto* t26 = source_npc_death_corpse(279, 26);
    const auto* t25 = source_npc_death_corpse(400, 25);
    const auto* t30 = source_npc_death_corpse(400, 30);
    const auto* t31 = source_npc_death_corpse(400, 31);
    assert(t26 && t26->corpse_object == 1888 && t26->animation == nullptr);
    assert(t25 && t25->corpse_object == 1883 && t25->animation == nullptr);
    assert(t30 && t31 && t30 == t31);
    assert(t30->corpse_object == 1863);
    assert(t30->zed_type_min == 30 && t30->zed_type_max == 31);
    assert(t30->scale == 1.1f);
    assert(std::strcmp(source_npc_death_corpse_animation(*t30, 30), "die1") == 0);
    assert(std::strcmp(source_npc_death_corpse_animation(*t30, 31), "die") == 0);
    assert(!source_npc_death_corpse(400, 32));

    // Start-frame expression and marker-state reset details.
    const auto* walker1 = source_npc_death_corpse(256, 1);
    assert(walker1 && walker1->start_frame_expression &&
           std::strcmp(walker1->start_frame_expression,
                       "[19,295,[[19,82,[[0,1],[0,2]]]]]") == 0);
    const auto* t1251 = source_npc_death_corpse(279, 9);
    assert(t1251 && t1251->start_frame_expression &&
           std::strcmp(t1251->start_frame_expression,
                       "[19,295,[[0,1]]]") == 0);
    assert(source_npc_death_corpse(400, 21)->resets_marker_state);
    assert(!source_npc_death_corpse(400, 22)->resets_marker_state);
    assert(source_npc_death_resets_marker_state(400, 21));
    assert(!source_npc_death_resets_marker_state(400, 22));
    assert(!source_npc_death_resets_marker_state(279, 21));

    // Marker 216 release and Unity type24 "ws_" extra corpse.
    assert(kSourceNpcDeathMarkerCounterDelta == -1);
    assert(source_npc_death_marker_delta(false) == 0);
    assert(source_npc_death_marker_delta(true) == -1);
    assert(source_npc_death_ws_extra_corpse(400, 24, true) == 1421);
    assert(source_npc_death_ws_extra_corpse(400, 24, false) == 0);
    assert(source_npc_death_ws_extra_corpse(400, 25, true) == 0);
    assert(source_npc_death_ws_extra_corpse(279, 24, true) == 0);
    // Unity 3.0.2 controller 400 type 16 extra ground object 772 scale.
    static_assert(kSourceNpcDeath400Type16ExtraObject == 772);
    static_assert(kSourceNpcDeath400Type16ExtraScale == 0.75f);

    // Kill credit and progression.
    assert(source_npc_death_xp(21) == 150);
    assert(source_npc_death_xp(50) == 8);
    assert(source_npc_death_xp(1) == 8);
    assert(kSourceNpcDeathXpType21 == 150);
    assert(kSourceNpcDeathXpOther == 8);
    assert(kSourceNpcDeathXpUnreachableBranch == 50);
    assert(source_npc_death_xp(30) == 8);
    const auto none = source_npc_death_kill_reward(1, false, false, false, true);
    assert(none.zed_kill_increment == 0 && none.experience_increment == 0);
    assert(!none.seed_run_char_unlock_progress && !none.saiga12_unlock_progress);
    const auto primary = source_npc_death_kill_reward(21, true, false, false, true);
    assert(primary.zed_kill_increment == 1);
    assert(primary.experience_increment == 150);
    assert(primary.seed_run_char_unlock_progress);
    assert(primary.saiga12_unlock_progress);
    const auto seed_run = source_npc_death_kill_reward(50, true, false, true, false);
    assert(seed_run.zed_kill_increment == 1);
    assert(seed_run.experience_increment == 8);
    assert(!seed_run.seed_run_char_unlock_progress);
    assert(!seed_run.saiga12_unlock_progress);
    const auto both = source_npc_death_kill_reward(1, true, true, false, false);
    assert(both.zed_kill_increment == 2);
    assert(both.experience_increment == 16);
    assert(both.seed_run_char_unlock_progress);
    assert(!both.saiga12_unlock_progress);
    assert(kSourceNpcDeathCharUnlockGoal == 5);
    assert(!source_npc_death_unlocks_char4(4));
    assert(source_npc_death_unlocks_char4(5));
    assert(!source_npc_death_unlocks_char4(6));
    assert(kSourceNpcDeathSaiga12UnlockGoal == 155);
    assert(!source_npc_death_unlocks_saiga12(154));
    assert(source_npc_death_unlocks_saiga12(155));
    assert(source_npc_death_unlocks_saiga12(156));
    assert(kSourceNpcDeathSaigaDifficultyCount == 3);
    assert(std::strcmp(kSourceNpcDeathSaigaDifficulties[0], "Veteran") == 0);
    assert(std::strcmp(kSourceNpcDeathSaigaDifficulties[1], "Regular") == 0);
    assert(std::strcmp(kSourceNpcDeathSaigaDifficulties[2], "Legend") == 0);

    // Spawn_drop pool wrapping: old passes the pool, Unity fr_on==1 disables.
    assert(source_npc_death_drop_pool(100, false) == 100);
    assert(source_npc_death_drop_pool(100, true) == -1);
    assert(source_npc_death_drop_pool(-1, false) == -1);

    // Direct death drops.
    const auto direct_has = [](std::uint16_t controller, std::uint8_t type,
                               std::uint16_t pool) {
        for (const auto& row : kSourceNpcDeathDirectDrops)
            if (row.controller_object == controller &&
                type >= row.zed_type_min && type <= row.zed_type_max &&
                row.pool == pool)
                return true;
        return false;
    };
    assert(direct_has(256, 18, 100));
    assert(direct_has(279, 26, 21));
    assert(direct_has(400, 21, 710));
    assert(direct_has(400, 21, 758));
    assert(direct_has(400, 22, 29));
    assert(direct_has(400, 22, 138));
    assert(direct_has(400, 30, 138));
    assert(direct_has(400, 30, 855));
    assert(direct_has(400, 31, 855));
    assert(direct_has(400, 31, 758));
    assert(direct_has(400, 30, 870));
    assert(direct_has(400, 24, 6));
    assert(direct_has(400, 24, 216));
    assert(!direct_has(400, 25, 6));
    assert(!direct_has(256, 18, 101));
    int pool21_count = 0;
    for (const auto& row : kSourceNpcDeathDirectDrops)
        if (row.controller_object == 279 && row.zed_type_min == 26 &&
            row.pool == 21)
            ++pool21_count;
    assert(pool21_count == 2);
    int pool855_count = 0;
    for (const auto& row : kSourceNpcDeathDirectDrops)
        if (row.controller_object == 400 && row.pool == 855) {
            ++pool855_count;
            assert(row.x_offset == -12 || row.x_offset == 12);
        }
    assert(pool855_count == 2);

    // Pool-list fallback rules.
    assert(kSourceNpcDeathPools256Count == 20);
    assert(kSourceNpcDeathPools720Count == 21);
    assert(kSourceNpcDeathPools279Count == 12);
    assert(kSourceNpcDeathPools400Count == 21);
    assert(kSourceNpcDeathPools400Type25Count == 9);
    assert(kSourceNpcDeathPools256[0] == 2);
    assert(kSourceNpcDeathPools256[19] == 138);
    assert(kSourceNpcDeathPools720[6] == 18);
    assert(kSourceNpcDeathPools279[11] == 100);
    assert(kSourceNpcDeathPools400[16] == 13);
    assert(kSourceNpcDeathPools400[20] == 138);
    assert(kSourceNpcDeathPools400Type25[0] == 11);
    assert(kSourceNpcDeathPools400Type25[8] == 106);
    const auto* r256 = source_npc_death_choose_rule(256, 9);
    const auto* r720 = source_npc_death_choose_rule(720, 9);
    const auto* r279 = source_npc_death_choose_rule(279, 9);
    const auto* r400 = source_npc_death_choose_rule(400, 9);
    const auto* r400t25 = source_npc_death_choose_rule(400, 25);
    assert(r256 && r720 && r279 && r400 && r400t25);
    assert(r256->probability_divisor == 7 && r256->requires_near_player &&
           r256->requires_seed_td0);
    assert(r720->probability_divisor == 7 && r720->requires_near_player &&
           r720->requires_seed_td0);
    assert(r279->probability_divisor == 7);
    assert(r400->probability_divisor == 7);
    assert(!source_npc_death_choose_rule_applies(*r400, 21));
    assert(!source_npc_death_choose_rule_applies(*r400, 22));
    assert(!source_npc_death_choose_rule_applies(*r400, 24));
    assert(!source_npc_death_choose_rule_applies(*r400, 25));
    assert(source_npc_death_choose_rule_applies(*r400, 16));
    assert(source_npc_death_choose_rule_applies(*r400, 9));
    assert(!source_npc_death_choose_rule(400, 21));
    assert(r400t25->pools == kSourceNpcDeathPools400Type25);
    assert(r400t25->pool_count == 9);
    assert(r400t25->probability_divisor == 1);
    assert(!r400t25->requires_near_player && !r400t25->requires_seed_td0);
    assert(!source_npc_death_choose_rule(720, 13) ||
           source_npc_death_choose_rule(720, 13) == r720);

    // Controller 719 var8 keyed drops.
    struct Drop719Case {
        std::uint8_t var8;
        std::uint16_t object;
        std::uint16_t one_in_three;
        std::uint16_t one_in_ten;
    };
    const Drop719Case drop719[] = {
        {1, 39, 12, 126}, {2, 71, 12, 126}, {3, 113, 69, 126},
        {4, 52, 15, 0}, {5, 54, 15, 0}, {6, 53, 14, 0},
        {7, 45, 11, 0}, {8, 112, 69, 0}, {9, 117, 12, 0},
        {10, 70, 17, 0}, {11, 140, 100, 0},
    };
    for (const auto& item : drop719) {
        const auto* row = source_npc_death_719_drop(item.var8);
        assert(row);
        assert(row->ground_object == item.object);
        assert(row->pool_one_in_three == item.one_in_three);
        assert(row->pool_one_in_ten == item.one_in_ten);
    }
    assert(!source_npc_death_719_drop(0));
    assert(!source_npc_death_719_drop(12));
    assert(kSourceNpcDeathGround719CountVariable == 6);
    assert(kSourceNpcDeathGround719StateVariable == 5);
    assert(kSourceNpcDeathGround719StateValue == -1);
    assert(kSourceNpcDeathGround719CountMin == 10);
    assert(kSourceNpcDeathGround719CountMax == 30);
    assert(kSourceNpcDeathNearPlayerDistance == 500.0f);
    assert(kSourceNpcDeathDropYOffset == 15.0f);
    return 0;
}
