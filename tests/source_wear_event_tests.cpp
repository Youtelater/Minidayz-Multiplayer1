#include "minidayz/source_wear.hpp"

#include <cassert>
#include <cstddef>

using namespace minidayz::items;

int main() {
    // All action identifiers and exact hundredths are from root Construct
    // group/event/action UIDs, not inferred from a weapon name.
    static_assert(kSourceWearActionCount == 127);
    static_assert(kSourceWearUntranslatedCount == 0);
    const auto* firearm = source_wear_action(
        6904772320561696ULL, 875054325568454ULL, 744011060201717ULL);
    assert(firearm && firearm->loss_hundredths == 25);
    assert(firearm->cancel_when_wxnj_active);
    const auto* melee = source_wear_action(
        3528035038609865ULL,2098275646157213ULL,622291358919957ULL);
    assert(melee && melee->loss_hundredths == 25);
    const auto* damage = source_wear_action(
        811368909310732ULL,251602875520018ULL,228602990115248ULL);
    assert(damage && damage->loss_hundredths == 100);

    SourceFractionalWear held;
    assert(held.initialize(100));
    assert(!apply_verified_source_wear(
        6904772320561696ULL,875054325568454ULL,744011060201717ULL,
        false,false,held));
    assert(held.snapshot().condition_hundredths==10000);
    assert(!apply_verified_source_wear(
        6904772320561696ULL,875054325568454ULL,744011060201717ULL,
        true,true,held));
    assert(held.snapshot().condition_hundredths==10000);
    for(unsigned i=0;i<4;++i)
        assert(apply_verified_source_wear(
            6904772320561696ULL,875054325568454ULL,744011060201717ULL,
            true,false,held));
    assert(held.snapshot().condition_hundredths==9900);

    // Same action under a wrong group or wrong action UID must never fire.
    assert(!apply_verified_source_wear(
        5836740205504893ULL,875054325568454ULL,744011060201717ULL,
        true,false,held));
    assert(!apply_verified_source_wear(
        6904772320561696ULL,875054325568454ULL,744011060201718ULL,
        true,false,held));
    assert(held.snapshot().condition_hundredths==9900);

    assert(apply_verified_source_wear(
        811368909310732ULL,251602875520018ULL,228602990115248ULL,
        true,false,held));
    assert(held.snapshot().condition_hundredths==9800);
    const auto saved=held.snapshot();
    SourceFractionalWear restored;
    assert(restored.restore(saved));
    assert(restored.snapshot().condition_hundredths==9800);
    // Cloned source branches reuse one event/action UID. When every clone
    // writes the same delta, the key is unambiguous and must dispatch.
    const auto* cloned = source_wear_action(
        6904772320561696ULL,2986592486057366ULL,3977513025387071ULL);
    assert(cloned && cloned->loss_hundredths == 40);
    const auto* cloned_damage = source_wear_action(
        811368909310732ULL,261560944341408ULL,850356270882492ULL);
    assert(cloned_damage && cloned_damage->loss_hundredths == 100);
    // A genuine conflict (clones writing 15, 10 and 15) stays unbranched so
    // no arbitrary amount is applied; each proven source branch resolves.
    assert(source_wear_action(
        6904772320561696ULL,447737361891129ULL,548177356902014ULL)==nullptr);
    const auto* weapon23 = source_wear_action_in_branch(
        6904772320561696ULL,447737361891129ULL,548177356902014ULL,
        843578462994982ULL);
    const auto* weapon52 = source_wear_action_in_branch(
        6904772320561696ULL,447737361891129ULL,548177356902014ULL,
        101235116756663ULL);
    const auto* weapon53 = source_wear_action_in_branch(
        6904772320561696ULL,447737361891129ULL,548177356902014ULL,
        249035807403710ULL);
    assert(weapon23 && weapon23->loss_hundredths == 15);
    assert(weapon52 && weapon52->loss_hundredths == 10);
    assert(weapon53 && weapon53->loss_hundredths == 15);

    // Literal zero writes (action 88) become explicit set_to_zero results.
    const auto* zero = source_wear_action(
        811368909310732ULL,220722297226302ULL,268880470614769ULL);
    assert(zero && zero->kind == SourceWearKind::set_to_zero);
    const auto zero_eval = evaluate_source_wear(*zero,false,123u);
    assert(zero_eval.kind == SourceWearResultKind::set_zero);
    assert(!apply_verified_source_wear(
        811368909310732ULL,220722297226302ULL,268880470614769ULL,
        true,false,held));

    // floor(random(4,8)) -> 400..799 hundredths from one draw.
    const auto* random = source_wear_action(
        9520121190252054ULL,220807869717183ULL,389376091275817ULL);
    assert(random && random->kind == SourceWearKind::random_floor);
    assert(random->loss_hundredths == 400 && random->max_hundredths == 800);
    assert(evaluate_source_wear(*random,false,0u).loss_hundredths == 400);
    assert(evaluate_source_wear(*random,false,0xffffffffu).loss_hundredths==799);
    assert(evaluate_source_wear(*random,false,0x80000000u).loss_hundredths==600);
    // perk_wxnj==0 ? floor(random(2,4)) : 0
    const auto* random_perk = source_wear_action(
        9520121190252054ULL,682686209618980ULL,449456536338930ULL);
    assert(random_perk && random_perk->cancel_when_wxnj_active);
    assert(random_perk->loss_hundredths == 200 &&
           random_perk->max_hundredths == 400);
    assert(evaluate_source_wear(*random_perk,true,0u).kind ==
           SourceWearResultKind::none);
    assert(evaluate_source_wear(*random_perk,false,0u).loss_hundredths == 200);
    assert(apply_verified_source_wear_draw(
        9520121190252054ULL,220807869717183ULL,389376091275817ULL,
        true,false,0u,held));
    assert(held.snapshot().condition_hundredths==9400);
    // Unknown nonliteral/dynamic original actions stay unsupported.
    assert(source_wear_action(0,0,0)==nullptr);
    return 0;
}
