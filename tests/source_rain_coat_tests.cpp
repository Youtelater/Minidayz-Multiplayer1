// Regression for root Update_Stats 8838836092073945 rain cold.
//
// The rain write needs player var17 > 0, a per-coat category written by 23
// source events. Without a category the source writes no rain temperature.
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
    // Non-coat objects must not qualify, including the raincoat 353 test.
    assert(!source_rain_cold_coat_object(0));
    assert(!source_rain_cold_coat_object(353));
    assert(!source_rain_cold_coat_object(181));

    assert(source_rain_cold_branch(false, false) == SourceRainColdBranch::none);
    assert(source_rain_cold_branch(false, true) == SourceRainColdBranch::none);
    assert(source_rain_cold_branch(true, false) == SourceRainColdBranch::full);
    assert(source_rain_cold_branch(true, true) == SourceRainColdBranch::half);

    float temperature = 0.0f;
    // No coat: no rain write, so the caller keeps the previous value.
    assert(!source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::rain, 0.0f, SourceRainColdBranch::none, temperature));
    // Coat and no snowborn: full Rain_cold.
    assert(source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::rain, 0.0f, SourceRainColdBranch::full, temperature));
    const float full = temperature;
    // Coat and snowborn: half Rain_cold.
    assert(source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::rain, 0.0f, SourceRainColdBranch::half, temperature));
    assert(temperature * 2.0f == full);
    // Day still subtracts clothing warmth.
    assert(source_weather_temperature(SurvivalDifficulty::regular,
        SourceColdPhase::day, 7.0f, SourceRainColdBranch::none, temperature));
    return 0;
}
