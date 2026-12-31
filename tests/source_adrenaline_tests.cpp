// Root item 45 Adrenaline: 20-second Timer mf, Unity 3.0.2 perk_mf speed
// +0 (old +20), Player stats health +100, expiry health 10. No invented effect.
#include "minidayz/source_adrenaline.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using minidayz::stage1::SourceAdrenaline;

int main() {
    SourceAdrenaline adrenaline{};
    assert(!adrenaline.active());
    assert(adrenaline.remaining() == 0.0f);
    assert(adrenaline.speed_bonus() == 0.0f);
    assert(adrenaline.stats_health_bonus() == 0.0f);

    adrenaline.start();
    assert(adrenaline.active());
    assert(adrenaline.remaining() == 20.0f);
    assert(adrenaline.speed_bonus() == 0.0f);
    assert(adrenaline.stats_health_bonus() == 100.0f);

    // Partial ticks keep the effect and do not round the timer.
    assert(!adrenaline.update(7.25f));
    assert(std::fabs(adrenaline.remaining() - 12.75f) < 0.0001f);
    assert(adrenaline.active());

    // The update that reaches zero reports expiry exactly once.
    assert(adrenaline.update(12.75f));
    assert(!adrenaline.active());
    assert(adrenaline.remaining() == 0.0f);
    assert(adrenaline.speed_bonus() == 0.0f);
    assert(adrenaline.stats_health_bonus() == 0.0f);
    assert(!adrenaline.update(1.0f));

    // Overshoot clamps to zero, expiry health is the source value.
    adrenaline.start();
    assert(adrenaline.update(100.0f));
    assert(adrenaline.remaining() == 0.0f);
    assert(SourceAdrenaline::kSourceExpiryHealth == 10.0f);

    // A second use restarts the full source duration.
    adrenaline.start();
    assert(adrenaline.remaining() == 20.0f);

    // Save validation accepts the exact source range only.
    assert(SourceAdrenaline::valid(0.0f));
    assert(SourceAdrenaline::valid(20.0f));
    assert(SourceAdrenaline::valid(6.5f));
    assert(!SourceAdrenaline::valid(-0.01f));
    assert(!SourceAdrenaline::valid(20.01f));
    assert(!SourceAdrenaline::valid(std::numeric_limits<float>::quiet_NaN()));
    assert(!SourceAdrenaline::valid(std::numeric_limits<float>::infinity()));

    SourceAdrenaline restored{};
    assert(restored.restore(6.5f));
    assert(restored.remaining() == 6.5f);
    assert(restored.speed_bonus() == 0.0f);
    // A rejected restore must leave the existing timer untouched.
    assert(!restored.restore(21.0f));
    assert(restored.remaining() == 6.5f);

    // Non-finite or non-positive frame deltas do nothing.
    assert(!restored.update(0.0f));
    assert(!restored.update(-1.0f));
    assert(!restored.update(std::numeric_limits<float>::quiet_NaN()));
    assert(restored.remaining() == 6.5f);

    restored.clear();
    assert(!restored.active());
    assert(restored.remaining() == 0.0f);

    return 0;
}
