#include "minidayz/weather_source.hpp"
#include <cassert>
#include <limits>
using namespace minidayz;
using namespace minidayz::items;
int main() {
    // Original Game_events difficulty constants: Day/Night/Rain.
    assert(source_weather_cold_for_phase(SurvivalDifficulty::novice, SourceColdPhase::day) == 6.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::novice, SourceColdPhase::night) == 1.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::novice, SourceColdPhase::rain) == 1.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::regular, SourceColdPhase::day) == 7.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::regular, SourceColdPhase::night) == 2.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::regular, SourceColdPhase::rain) == 2.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::veteran, SourceColdPhase::day) == 8.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::veteran, SourceColdPhase::night) == 3.0f);
    assert(source_weather_cold_for_phase(SurvivalDifficulty::veteran, SourceColdPhase::rain) == 3.0f);
    // The exact original Update_Stats event writes differ from the raw
    // difficulty constants. These are event results, not weather timers.
    float temperature = 0.0f;
    assert(source_weather_temperature(
        SurvivalDifficulty::regular, SourceColdPhase::day, 5.0f,
        SourceRainColdBranch::full, temperature));
    assert(temperature == 2.0f); // Day_cold 7 - clothing warmth 5
    assert(source_weather_temperature(
        SurvivalDifficulty::regular, SourceColdPhase::night, 5.0f,
        SourceRainColdBranch::full, temperature));
    assert(temperature == 2.0f); // Night_cold direct, no warmth subtraction
    assert(source_weather_temperature(
        SurvivalDifficulty::novice, SourceColdPhase::rain, 5.0f,
        SourceRainColdBranch::full, temperature));
    assert(temperature == 1.0f);
    assert(source_weather_temperature(
        SurvivalDifficulty::novice, SourceColdPhase::rain, 5.0f,
        SourceRainColdBranch::half, temperature));
    assert(temperature == 0.5f);
    assert(!source_weather_temperature(
        SurvivalDifficulty::novice, SourceColdPhase::day,
        std::numeric_limits<float>::quiet_NaN(),
        SourceRainColdBranch::half, temperature));
    assert(temperature == 0.5f);
    // Original Update_Stats Snowborn only adds +2 when level > 1.
    assert(source_weather_temperature_with_snowborn(
        SurvivalDifficulty::regular, SourceColdPhase::day, 4.0f,
        SourceRainColdBranch::full, 0, temperature));
    assert(temperature == 3.0f);
    assert(source_weather_temperature_with_snowborn(
        SurvivalDifficulty::regular, SourceColdPhase::day, 4.0f,
        SourceRainColdBranch::full, 1, temperature));
    assert(temperature == 3.0f);
    assert(source_weather_temperature_with_snowborn(
        SurvivalDifficulty::regular, SourceColdPhase::day, 4.0f,
        SourceRainColdBranch::full, 2, temperature));
    assert(temperature == 5.0f);
    assert(source_weather_temperature_with_snowborn(
        SurvivalDifficulty::regular, SourceColdPhase::rain, 4.0f,
        SourceRainColdBranch::half, 2, temperature));
    assert(temperature == 3.0f);
    static_assert(source_accessory_temperature_bonus(0,0,0)==0.0f);
    // Unity 3.0.2 accessory perk and warmth remap.
    static_assert(source_accessory_temperature_bonus(134,757,140)==6.0f);
    static_assert(source_accessory_temperature_bonus(135,701,700)==3.0f);
    static_assert(source_accessory_temperature_bonus(133,137,139)==2.0f);
    static_assert(source_accessory_temperature_bonus(136,0,141)==2.0f);
    static_assert(source_accessory_temperature_bonus(134,1398,1400)==7.0f);
    static_assert(source_accessory_temperature_bonus(135,1415,1412)==3.0f);
    static_assert(source_accessory_temperature_bonus(0,137,0)==2.0f);
    static_assert(source_accessory_temperature_bonus(0,701,0)==1.0f);
    static_assert(source_accessory_temperature_bonus(0,757,0)==3.0f);
    static_assert(source_accessory_temperature_bonus(0,0,700)==1.0f);
    static_assert(source_accessory_temperature_bonus(0,1416,0)==2.0f);
    static_assert(source_accessory_temperature_bonus(0,0,1414)==3.0f);
    static_assert(source_live_cold_phase(true,true,false)==SourceColdPhase::rain);
    static_assert(source_live_cold_phase(true,true,true)==SourceColdPhase::day);
    static_assert(source_live_cold_phase(false,true,true)==SourceColdPhase::night);
    static_assert(source_live_cold_phase(false,false,false)==SourceColdPhase::night);
    static_assert(source_shelter_temperature_bonus(4,0)==4);
    static_assert(source_shelter_temperature_bonus(4,1)==6);
    static_assert(source_shelter_temperature_bonus(3,2)==4.5f);
    return 0;
}
