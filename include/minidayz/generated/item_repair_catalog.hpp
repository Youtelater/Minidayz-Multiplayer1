#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
struct SourceItemRepair { std::uint16_t item_id; std::uint8_t target; std::uint8_t condition_gain; };
inline constexpr std::size_t kSourceItemRepairCount = 12;
inline constexpr SourceItemRepair kSourceItemRepairs[] = {
    {35, 0, 50},
    {35, 1, 25},
    {35, 2, 50},
    {35, 4, 50},
    {39, 2, 15},
    {39, 3, 15},
    {39, 4, 15},
    {39, 5, 15},
    {122, 2, 25},
    {122, 3, 25},
    {122, 4, 25},
    {122, 5, 25},
};
} // namespace minidayz::items
