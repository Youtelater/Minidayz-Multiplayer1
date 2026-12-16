#include "minidayz/source_knife_skinning.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minidayz::items;

namespace {
struct Recorder {
    std::array<SourceKnifeDrop, 6> drops{};
    std::uint8_t count{};
    bool accept{true};
};

bool record_drop(void* context, const SourceKnifeDrop& drop) noexcept {
    auto& recorder = *static_cast<Recorder*>(context);
    if (recorder.count < recorder.drops.size())
        recorder.drops[recorder.count] = drop;
    ++recorder.count;
    return recorder.accept;
}

SourceKnifeSkinResult skin(SourceKnifeSkinInput input,
                           Recorder* recorder = nullptr) {
    return source_skin_corpse(input, recorder ? record_drop : nullptr, recorder);
}

const SourceKnifeCorpseRule* rule(SourceKnifeCorpseKind kind) {
    for (const auto& entry : kSourceKnifeCorpseRules)
        if (entry.kind == kind) return &entry;
    assert(false);
    return nullptr;
}
} // namespace

int main() {
    // Item branch: 42/43/44 are an OR selector block. "lol" is returned before
    // baopi, so the caller does not remove the knife. perk_bishou is separate.
    for (std::uint16_t id : kSourceKnifeItemIds) {
        const auto activation = source_knife_activate(id);
        assert(activation.starts_baopi);
        assert(activation.preserves_knife);
        assert(activation.return_value != nullptr);
        assert(std::strcmp(activation.return_value, "lol") == 0);
        assert(!activation.writes_perk_bishou);
    }
    const auto non_knife = source_knife_activate(41);
    assert(!non_knife.starts_baopi && !non_knife.preserves_knife);
    assert(non_knife.return_value == nullptr);
    assert(kSourceKnifeItemBranchUid == kSourceBaopiFunctionUid);
    assert(kSourceKnifeItemBranchUid == 559040119760527ULL);
    assert(kSourceBaopiVehicleLogCode == 90);
    assert(kSourceBaopiNoCorpseLogCode == 61);
    assert(kSourceBaopiSuccessLogCode == 60);
    assert(kSourceBaopiCooldownSeconds == 3.0f);
    assert(kSourceBaopiWaitSeconds == 3.0f);

    // Vehicle guard: logs 90, no lock, no drops, knife still kept by caller.
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.in_vehicle = true;
        input.has_corpse = true;
        input.corpse_object = 480;
        const auto result = skin(input, &recorder);
        assert(result.outcome == SourceKnifeSkinOutcome::refused_in_vehicle);
        assert(result.log_code == 90);
        assert(result.knife_preserved);
        assert(!result.player_var21_locked && !result.player_var21_cleared);
        assert(result.cooldown_seconds == 0.0f && result.wait_seconds == 0.0f);
        assert(result.drop_count == 0 && recorder.count == 0);
        assert(!result.corpse_destroyed && result.leftover_object == 0);
    }

    // No corpse / unknown animation: logs 61 and changes nothing.
    for (int variant = 0; variant < 3; ++variant) {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.in_vehicle = false;
        input.has_corpse = variant != 0;
        input.corpse_object = variant == 1 ? 999 : 1223;
        input.corpse_animation = variant == 2 ? "unknown" : "";
        const auto result = skin(input, &recorder);
        assert(result.outcome == SourceKnifeSkinOutcome::no_corpse);
        assert(result.log_code == 61);
        assert(result.knife_preserved);
        assert(result.drop_count == 0 && recorder.count == 0);
        assert(!result.player_var21_locked);
    }

    // Exact leftover objects and animation names.
    assert(rule(SourceKnifeCorpseKind::deer_480)->leftover_object == 481);
    assert(rule(SourceKnifeCorpseKind::rare_deer_1000)->leftover_object == 481);
    assert(rule(SourceKnifeCorpseKind::rabbit_617)->leftover_object == 618);
    assert(rule(SourceKnifeCorpseKind::chicken_1223)->leftover_object == 1224);
    assert(rule(SourceKnifeCorpseKind::chicken_1223)->leftover_animation == nullptr);
    assert(std::strcmp(rule(SourceKnifeCorpseKind::pig_1223)
                           ->leftover_animation, "pig") == 0);
    assert(rule(SourceKnifeCorpseKind::wolf_477)->leftover_object == 1387);
    assert(rule(SourceKnifeCorpseKind::bear_477)->leftover_animation != nullptr);
    assert(std::strcmp(rule(SourceKnifeCorpseKind::bear_477)
                           ->leftover_animation, "bear") == 0);
    assert(rule(SourceKnifeCorpseKind::human_813)->leftover_object == 0);
    assert(rule(SourceKnifeCorpseKind::human_833)->leftover_object == 0);

    // Deer 480: two Raw Meat then Deerskin; achievement child before hunter.
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 480;
        input.seed_run_is_zero = true;
        input.perk_hunter = 1; // only level 2 (hunter > 1) gets the roll
        input.bonus_random_draw = 0;
        const auto result = skin(input, &recorder);
        assert(result.outcome == SourceKnifeSkinOutcome::skinned);
        assert(result.log_code == 60);
        assert(result.knife_preserved);
        assert(result.player_var21_locked && result.player_var21_cleared);
        assert(result.cooldown_seconds == 3.0f && result.wait_seconds == 3.0f);
        assert(result.corpse_destroyed && result.leftover_object == 481);
        assert(result.leftover_animation == nullptr);
        assert(!result.leftover_frame_one_after_log);
        assert(result.drop_count == 3 && result.drops_added == 3);
        assert(result.drops[0].item_id == 60 && !result.drops[0].has_third_argument);
        assert(result.drops[1].item_id == 60 && !result.drops[1].has_third_argument);
        assert(result.drops[2].item_id == 714 && !result.drops[2].has_third_argument);
        assert(recorder.count == 3);
        assert(result.achievement_before_bonus);
        assert(result.achievement_unlock_called && result.object176_var2_set_one);
        assert(!result.bonus_roll_evaluated && !result.bonus_drop_attempted);
    }

    // Rare deer 1000: same base drops, frame1 set after log, hunter before seed.
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 1000;
        input.seed_run_is_zero = false; // SEED_RUN != 0
        input.perk_hunter = 2;
        input.bonus_random_draw = 0xffffffffu; // choose(1,2) -> 2, no bonus
        const auto result = skin(input, &recorder);
        assert(result.outcome == SourceKnifeSkinOutcome::skinned);
        assert(result.leftover_frame_one_after_log);
        assert(!result.achievement_before_bonus);
        assert(!result.achievement_unlock_called && !result.object176_var2_set_one);
        assert(result.bonus_roll_evaluated);
        assert(!result.bonus_drop_attempted && !result.bonus_drop_added);
        assert(result.drop_count == 3);
    }

    // Rabbit 617: Raw Rabbit, hunter bonus uses same item and an extra call.
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 617;
        input.seed_run_is_zero = true;
        input.perk_hunter = 2;
        input.bonus_random_draw = 0; // choose(1,2) -> 1, bonus
        const auto result = skin(input, &recorder);
        assert(result.leftover_object == 618);
        assert(result.drop_count == 2 && result.drops_added == 2);
        assert(result.drops[0].item_id == 71 && !result.drops[0].has_third_argument);
        assert(result.drops[1].item_id == 71 && !result.drops[1].has_third_argument);
        assert(recorder.count == 2);
        assert(result.bonus_roll_evaluated && result.bonus_drop_attempted);
        assert(result.bonus_drop_added);
        assert(result.achievement_unlock_called);
        assert(!result.achievement_before_bonus);
    }

    // Chicken 1223 die1: Raw Chicken + Egg with third argument 1.
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 1223;
        input.corpse_animation = "die1";
        const auto result = skin(input, &recorder);
        assert(result.kind == SourceKnifeCorpseKind::chicken_1223);
        assert(result.leftover_object == 1224);
        assert(result.leftover_animation == nullptr);
        assert(result.drop_count == 2);
        assert(result.drops[0].item_id == 719 && !result.drops[0].has_third_argument);
        assert(result.drops[1].item_id == 718 && result.drops[1].has_third_argument);
        assert(result.drops[1].third_argument == 1);
        assert(result.drops_added == 2);
    }

    // Pig 1223 pig_die1: Raw Meat, leftover 1224 animation "pig".
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 1223;
        input.corpse_animation = "pig_die1";
        input.perk_hunter = 2;
        input.bonus_random_draw = 0u;
        const auto result = skin(input, &recorder);
        assert(result.kind == SourceKnifeCorpseKind::pig_1223);
        assert(result.leftover_object == 1224);
        assert(std::strcmp(result.leftover_animation, "pig") == 0);
        assert(result.drops[0].item_id == 60);
        assert(result.drops[1].item_id == 60);
        assert(result.drop_count == 2);
    }

    // Wolf 477 die1 vs Bear 477 bear_die1: animation selects rule.
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 477;
        input.corpse_animation = "die1";
        const auto wolf = skin(input, &recorder);
        assert(wolf.kind == SourceKnifeCorpseKind::wolf_477);
        assert(wolf.leftover_object == 1387);
        assert(wolf.leftover_animation == nullptr);
        assert(wolf.drop_count == 1 && wolf.drops[0].item_id == 780);
    }
    {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 477;
        input.corpse_animation = "bear_die1";
        input.perk_hunter = 2;
        input.bonus_random_draw = 0u;
        const auto bear = skin(input, &recorder);
        assert(bear.kind == SourceKnifeCorpseKind::bear_477);
        assert(bear.leftover_object == 1387);
        assert(bear.leftover_animation != nullptr);
        assert(std::strcmp(bear.leftover_animation, "bear") == 0);
        assert(bear.drop_count == 3);
        assert(bear.drops[0].item_id == 782);
        assert(bear.drops[1].item_id == 784);
        assert(bear.drops[2].item_id == 782); // hunter bonus extra Raw Bear Meat
        assert(bear.bonus_drop_added);
    }

    // Human corpses 813 and 833: Human Meat without leftover, hunter eligible,
    // no SEED_RUN achievement child.
    for (std::uint16_t object : {std::uint16_t(813), std::uint16_t(833)}) {
        Recorder recorder;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = object;
        input.seed_run_is_zero = true;
        input.perk_hunter = 2;
        input.bonus_random_draw = 0u;
        const auto result = skin(input, &recorder);
        assert(result.outcome == SourceKnifeSkinOutcome::skinned);
        assert(result.leftover_object == 0);
        assert(result.corpse_destroyed);
        assert(result.drop_count == 2);
        assert(result.drops[0].item_id == 750);
        assert(result.drops[1].item_id == 750);
        assert(result.bonus_drop_attempted && result.bonus_drop_added);
        assert(!result.achievement_unlock_called);
        assert(!result.object176_var2_set_one);
    }

    // Full bag: every Check_space_inventory failure is ignored. Base drops and
    // hunter bonus are lost independently; the corpse is still destroyed.
    {
        Recorder recorder;
        recorder.accept = false;
        SourceKnifeSkinInput input{};
        input.has_corpse = true;
        input.corpse_object = 480;
        input.seed_run_is_zero = true;
        input.perk_hunter = 2;
        input.bonus_random_draw = 0u;
        const auto result = skin(input, &recorder);
        assert(result.outcome == SourceKnifeSkinOutcome::skinned);
        assert(result.drop_count == 4 && recorder.count == 4);
        assert(result.drops_added == 0 && result.drops_lost == 4);
        assert(!result.bonus_drop_added);
        assert(result.corpse_destroyed);
        assert(result.achievement_unlock_called);
    }

    // Draw boundary mapping for choose(1,2): lower half -> 1, upper half -> 2.
    assert(source_knife_choose_1of2(0u));
    assert(source_knife_choose_1of2(0x7fffffffu));
    assert(!source_knife_choose_1of2(0x80000000u));
    assert(!source_knife_choose_1of2(0xffffffffu));
    assert(kSourceBaopiHunterBonusMinimumExclusive == 1);
    assert(kSourceBaopiSeedRunRequired == 0);

    return 0;
}
