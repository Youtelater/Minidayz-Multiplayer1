#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
struct OriginalTimedLootSourcePool { std::uint8_t seed_pubg; std::uint64_t event_uid, action_uid; std::uint16_t first, count; };
struct OriginalMapLootMarker { std::uint64_t source_uid; std::uint16_t category; };
inline constexpr std::size_t kOriginalTimedLootPoolCount = 2;
inline constexpr std::size_t kOriginalTimedLootChoiceCount = 100;
inline constexpr std::uint16_t kOriginalTimedLootChoices[] = {
    20, 21, 11, 12, 151, 3, 20, 21, 11, 12, 151, 158, 162, 303, 355, 400, 402, 403, 451, 452, 263, 36, 43, 265, 457, 56, 55, 169, 69, 83, 76, 173, 177, 179, 89, 85, 105, 106, 107, 108, 111, 112, 159, 160, 15, 14, 101, 191, 192, 119, 124, 232, 250, 251, 255, 257, 260, 3, 20, 21, 11, 12, 151, 250, 251, 255, 257, 260, 3, 20, 21, 11, 12, 151, 158, 162, 303, 355, 400, 402, 403, 451, 452, 263, 36, 43, 265, 457, 56, 55, 169, 69, 83, 76, 173, 177, 179, 89, 85, 9,
};
inline constexpr OriginalTimedLootSourcePool kOriginalTimedLootPools[] = {
    {0, 188452154360603ULL, 122939757885274ULL, 0, 52},
    {1, 504478525621226ULL, 116719862454247ULL, 52, 48},
};
inline constexpr OriginalMapLootMarker kOriginalMapLootMarkers[] = {
    {1062ULL, 1},
    {1065ULL, 2},
    {1066ULL, 3},
    {1067ULL, 4},
    {1068ULL, 5},
    {1069ULL, 6},
    {1070ULL, 7},
    {1071ULL, 8},
    {1072ULL, 9},
    {1073ULL, 10},
    {1074ULL, 11},
    {1075ULL, 12},
    {1076ULL, 13},
    {1077ULL, 14},
    {1080ULL, 15},
};
inline constexpr std::size_t kOriginalMapLootMarkerCount = 15;
} // namespace minidayz::items
