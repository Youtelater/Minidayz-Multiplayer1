// Regression for root Update_Stats 8838836092073945 rain cold.
//
// Source tree:
//   snowborn == 0:
//     var17 > 0:
//       outerwear exists:
//         item 353 and var6 > 0: no write
//         Else: Rain_cold / 2
//       Else of var17: Rain_cold / 2
//   Else of snowborn:
//     var17 > 0:
//       outerwear exists:
//         item 353 and var6 > 0: no write
//         Else: Rain_cold
//       Else of var17: Rain_cold
//
// The raincoat condition is the original immunity rule. Missing outerwear
// is the Else of var17, so it still writes a rain temperature.
#include "minidayz/weather_source.hpp"
#include <cassert>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    // All 18 coat objects that receive a var17 category.
    const std::uint16_t coats[] = {48, 49, 63, 66, 67, 77, 78, 84,
                                   91, 100, 121, 147, 458, 459, 460,
                                   461, 1362, 1373};
    for (std::uint16_t object : coats)
        assert(source_rain_cold_coat_object(object));
    assert(!source_rain_cold_coat_object(0));
    assert(!source_rain_cold_coat_object(353));
    assert(!source_rain_cold_coat_object(181));

    // Raincoat 353 at condition 1 or more skips the write.
    assert(source_raincoat_condition(353, 1));
    assert(source_raincoat_condition(353, 10000));
    assert(!source_raincoat_condition(353, 0));
    assert(!source_raincoat_condition(353, -1));
    assert(!source_raincoat_condition(66, 10000));

    // The raincoat condition wins over the snowborn branch.
    assert(source_rain_cold_branch(true, false) == SourceRainColdBranch::none);
    assert(source_rain_cold_branch(true, true) == SourceRainColdBranch::none);
    // Snowborn zero uses the half write; positive snowborn uses full.
    assert(source_rain_cold_branch(false, false) == SourceRainColdBranch::half);
    assert(source_rain_cold_branch(false, true) == SourceRainColdBranch::full);

    float temperature = 0.0f;
    // Raincoat: source writes nothing, so the caller keeps the previous value.
    assert(!source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::rain, 0.0f, SourceRainColdBranch::none, temperature));
    // No raincoat, no snowborn: half Rain_cold.
    assert(source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::rain, 0.0f, SourceRainColdBranch::half, temperature));
    const float half = temperature;
    // No raincoat, snowborn: full Rain_cold.
    assert(source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::rain, 0.0f, SourceRainColdBranch::full, temperature));
    assert(temperature == half * 2.0f);
    // Day still subtracts clothing warmth.
    assert(source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::day, 7.0f, SourceRainColdBranch::none, temperature));
    assert(temperature == 0.0f);
    // Root 5813304876873385 writes a fixed 15 at an active fire.
    static_assert(source_fire_temperature() == 15.0f);
    static_assert(source_fire_warmth(true));
    static_assert(!source_fire_warmth(false));
    return 0;
}
