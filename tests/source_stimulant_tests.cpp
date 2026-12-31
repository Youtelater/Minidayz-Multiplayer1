// Root item 710 Stimulants: Timer ssxs 120 s, Unity 3.0.2 perk_ssxs speed +0,
// headshot power +20, damage reduction +20, activation health +10.
// No invented effect: values come from the pinned source events.
#include "minidayz/source_stimulant.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using minidayz::stage1::SourceStimulant;

int main() {
    // Every constant is the exact source value.
    static_assert(SourceStimulant::kSourceItemId == 710, "item id");
    static_assert(SourceStimulant::kSourceDurationSeconds == 120.0f, "timer");
    static_assert(SourceStimulant::kSourceUseLockSeconds == 1.0f, "wait");
    static_assert(SourceStimulant::kSourceHealthGain == 10.0f, "health");
    static_assert(SourceStimulant::kSourceSpeedBonus == 0.0f, "speed");
    static_assert(SourceStimulant::kSourceHeadshotPowerBonus == 20.0f,
                  "headshot");
    static_assert(SourceStimulant::kSourceDamageReductionPercent == 20.0f,
                  "reduction");
    static_assert(SourceStimulant::kSourceIconObject == 1189, "icon object");
    static_assert(SourceStimulant::kSourceIconFrame == 1, "icon frame");
    static_assert(SourceStimulant::kSourceIconExpiryFrame == 0,
                  "icon expiry frame");
    static_assert(SourceStimulant::kSourceIconOffsetX == -292.0f, "icon x");
    static_assert(SourceStimulant::kSourceIconOffsetY == 70.0f, "icon y");
    static_assert(SourceStimulant::kSourceIconWidth == 40.0f, "icon width");

    SourceStimulant stimulant{};
    assert(!stimulant.active());
    assert(stimulant.remaining() == 0.0f);
    assert(stimulant.speed_bonus() == 0.0f);
    assert(stimulant.headshot_power_bonus() == 0.0f);
    assert(stimulant.damage_reduction_percent() == 0.0f);

    stimulant.start();
    assert(stimulant.active());
    assert(stimulant.remaining() == 120.0f);
    assert(stimulant.speed_bonus() == 0.0f);
    assert(stimulant.headshot_power_bonus() == 20.0f);
    assert(stimulant.damage_reduction_percent() == 20.0f);

    // Partial ticks keep the effect and do not round the timer.
    assert(!stimulant.update(60.5f));
    assert(std::fabs(stimulant.remaining() - 59.5f) < 0.0001f);
    assert(stimulant.active());

    // The update that reaches zero reports expiry exactly once.
    assert(stimulant.update(59.5f));
    assert(!stimulant.active());
    assert(stimulant.remaining() == 0.0f);
    assert(stimulant.speed_bonus() == 0.0f);
    assert(stimulant.headshot_power_bonus() == 0.0f);
    assert(stimulant.damage_reduction_percent() == 0.0f);
    assert(!stimulant.update(1.0f));

    // Overshoot clamps to zero.
    stimulant.start();
    assert(stimulant.update(1000.0f));
    assert(stimulant.remaining() == 0.0f);

    // A second use restarts the full source duration.
    stimulant.start();
    assert(stimulant.remaining() == 120.0f);

    // Save validation accepts the exact source range only.
    assert(SourceStimulant::valid(0.0f));
    assert(SourceStimulant::valid(120.0f));
    assert(SourceStimulant::valid(60.0f));
    assert(!SourceStimulant::valid(-0.01f));
    assert(!SourceStimulant::valid(120.01f));
    assert(!SourceStimulant::valid(
        std::numeric_limits<float>::quiet_NaN()));
    assert(!SourceStimulant::valid(
        std::numeric_limits<float>::infinity()));

    SourceStimulant restored{};
    assert(restored.restore(90.0f));
    assert(restored.remaining() == 90.0f);
    assert(restored.speed_bonus() == 0.0f);
    // A rejected restore must leave the existing timer untouched.
    assert(!restored.restore(121.0f));
    assert(restored.remaining() == 90.0f);

    // Non-finite or non-positive frame deltas do nothing.
    assert(!restored.update(0.0f));
    assert(!restored.update(-1.0f));
    assert(!restored.update(std::numeric_limits<float>::quiet_NaN()));
    assert(restored.remaining() == 90.0f);

    restored.clear();
    assert(!restored.active());
    assert(restored.remaining() == 0.0f);
    assert(restored.speed_bonus() == 0.0f);

    return 0;
}
