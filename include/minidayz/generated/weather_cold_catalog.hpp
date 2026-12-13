#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
struct SourceWeatherCold { float day, night, rain; std::uint64_t event_uid; };
inline constexpr std::size_t kSourceWeatherColdCount = 4;
inline constexpr SourceWeatherCold kSourceWeatherCold[] = {
    {6.0f, 1.0f, 1.0f, 5179335140440188ULL}, // Novice
    {7.0f, 2.0f, 2.0f, 931046879689234ULL}, // Regular
    {8.0f, 3.0f, 3.0f, 4240905673640528ULL}, // Veteran
    {9.0f, 3.0f, 3.0f, 471027401658400ULL}, // Legend
};
} // namespace minidayz::items
