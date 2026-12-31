#pragma once
#include "minidayz/generated/weather_cold_catalog.hpp"
#include "minidayz/player.hpp"
#include <cmath>

namespace minidayz::items {

inline const SourceWeatherCold& source_weather_cold(
    minidayz::SurvivalDifficulty difficulty) noexcept {
    switch (difficulty) {
    case minidayz::SurvivalDifficulty::novice: return kSourceWeatherCold[0];
    case minidayz::SurvivalDifficulty::regular: return kSourceWeatherCold[1];
    case minidayz::SurvivalDifficulty::veteran: return kSourceWeatherCold[2];
    }
    return kSourceWeatherCold[1];
}
// These are the exact original difficulty constants, not a weather timer.
// A translated Construct event must decide when each weather state begins.
enum class SourceColdPhase : std::uint8_t { day, night, rain };

inline float source_weather_cold_for_phase(
    minidayz::SurvivalDifficulty difficulty,
    SourceColdPhase phase) noexcept {
    const auto& source = source_weather_cold(difficulty);
    switch (phase) {
    case SourceColdPhase::day: return source.day;
    case SourceColdPhase::night: return source.night;
    case SourceColdPhase::rain: return source.rain;
    }
    return source.day;
}

// The repository-root Update_Stats event has distinct mutually guarded
// Player_temperature writes. For Day_mode it subtracts clothing warmth
// (UID 4824763499434787). Night (UID 1386894733047937) assigns Night_cold
// directly. Rain branches (UIDs 110661674372728, 551577037849239,
// 927448526676784, 629017975270922) assign Rain_cold / 2 or Rain_cold.
// This function deliberately does NOT decide when those guards are true.
// Root Update_Stats 8838836092073945: Rain == 1 and PlayerBase193 does not
// overlap wall346. Its event tree is:
//   snowborn == 0:
//     outerwear reference exists:
//       raincoat 353 with condition > 0: no write
//       Else: Rain_cold / 2
//     Else of outerwear reference: Rain_cold / 2
//   Else (snowborn > 0):
//     outerwear reference exists:
//       raincoat 353 with condition > 0: no write
//       Else: Rain_cold
//     Else of outerwear reference: Rain_cold
// The Else UID 551577037849239 belongs to var17, not to the snowborn event.
// The raincoat check is the original immunity rule, not a coat category.
enum class SourceRainColdBranch : std::uint8_t { none = 0, full, half };

// Coat object ids that receive a var17 category in the root source.
constexpr bool source_rain_cold_coat_object(std::uint16_t object) noexcept {
    switch (object) {
    case 48: case 49: case 63: case 66: case 67: case 77: case 78:
    case 84: case 91: case 100: case 121: case 147:
    case 458: case 459: case 460: case 461: case 1362: case 1373:
        return true;
    default: return false;
    }
}

// Root 234310739316688 / 586957702978422: the equipped outerwear object
// stores item 353 in var16 and its condition in var6. The raincoat only
// blocks the rain write while its condition is above zero.
constexpr bool source_raincoat_condition(
    std::uint16_t item_id, int condition_hundredths) noexcept {
    return item_id == 353 && condition_hundredths > 0;
}

// Source order: the raincoat condition is checked before the Else write.
// Snowborn zero uses the half write; any positive level uses the full write.
constexpr SourceRainColdBranch source_rain_cold_branch(
    bool raincoat_condition, bool snowborn_positive) noexcept {
    if (raincoat_condition) return SourceRainColdBranch::none;
    return snowborn_positive ? SourceRainColdBranch::full
                             : SourceRainColdBranch::half;
}

inline bool source_weather_temperature(
    minidayz::SurvivalDifficulty difficulty, SourceColdPhase phase,
    float clothing_warmth, SourceRainColdBranch rain_branch,
    float& temperature) noexcept {
    if (!std::isfinite(clothing_warmth)) return false;
    const auto& source = source_weather_cold(difficulty);
    switch (phase) {
    case SourceColdPhase::day:
        temperature = source.day - clothing_warmth;
        return true;
    case SourceColdPhase::night:
        temperature = source.night;
        return true;
    case SourceColdPhase::rain:
        // The raincoat condition skips the source write.
        if (rain_branch == SourceRainColdBranch::none) return false;
        temperature = rain_branch == SourceRainColdBranch::half
            ? source.rain / 2.0f : source.rain;
        return true;
    }
    return false;
}

// Original Update_Stats event UID 4443176652070612:
// IF perk_snowborn > 1 THEN Add 2 to Player_temperature.
// This operates on the source weather calculation, not a guessed penalty
// or a per-frame heat accumulation.
inline bool source_weather_temperature_with_snowborn(
    minidayz::SurvivalDifficulty difficulty, SourceColdPhase phase,
    float clothing_warmth, SourceRainColdBranch rain_branch,
    std::uint8_t snowborn_perk_level, float& temperature) noexcept {
    if (!source_weather_temperature(
            difficulty, phase, clothing_warmth, rain_branch, temperature))
        return false;
    if (snowborn_perk_level >= 2) temperature += 2.0f;
    return true;
}

// Root Update_Stats 5813304876873385: PlayerBase overlaps object 284 and
// object 284 is active. The source writes Player_temperature = 15.
inline constexpr float source_fire_temperature() noexcept { return 15.0f; }
constexpr bool source_fire_warmth(bool overlaps_active_fire) noexcept {
    return overlaps_active_fire;
}

// Root Update_Stats 8838836092073945: rain override only outside wall346.
constexpr SourceColdPhase source_live_cold_phase(bool day,bool rain,bool indoors) noexcept {
    return rain && !indoors ? SourceColdPhase::rain :
        day ? SourceColdPhase::day : SourceColdPhase::night;
}
// Root 3449190629116631 / 3489233405002075: picked wall warmth
// plus half that value when sweethome is positive.
constexpr float source_shelter_temperature_bonus(float warmth,unsigned sweethome) noexcept {
    return warmth + (sweethome>0 ? warmth/2.0f : 0.0f);
}
// Root Update_Stats UIDs 2733185322651209/748502656904477,
// 880531393558396/230362215199103 and 416162527171141/104659260240281,
// plus Unity 3.0.2 events 570782459473900, 655310989972850,
// 1160354893365305, 906325381332236, 5006414741276442,
// 8863043706050649 and 1568124111989009.
// Unity 3.0.2 temperature branches:
//   gloves perk 2 (1415) -> +1, perk 3 (1416) and perk 5 (137) -> +2,
//   perk 4 (1398) and perk 7 (757) -> +3, perk 6 (701) -> +1;
//   boots perk 2 (140/1412) and perk 9 (700) -> +1,
//   perks 3 (141/1413), 5 (1400), 6 (1401), 7 and 8 -> +2,
//   perk 4 (1414) -> +3; perk 1 (139) -> 0.
// Old gloves 137/701/757 add +2/+1/+3. Old boots 139/140/141/700
// add 0/+1/+2/+1. New item IDs are listed for completeness; the old
// base does not define them.
constexpr float source_accessory_temperature_bonus(std::uint16_t inner,
    std::uint16_t gloves,std::uint16_t boots) noexcept {
    return (inner==134?2.0f:inner==135?1.0f:0.0f)
        + ((gloves==137 || gloves==1416)?2.0f:
           (gloves==701 || gloves==1415)?1.0f:
           (gloves==757 || gloves==1398)?3.0f:0.0f)
        + (boots==140 || boots==1412 || boots==700?1.0f:
           (boots==141 || boots==1413 || boots==1400 || boots==1401)?2.0f:
           boots==1414?3.0f:0.0f);
}

} // namespace minidayz::items
