#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
inline constexpr std::size_t kSourceBackpackStorageSlotCount = 11;
inline constexpr std::uint16_t kSourceImprovisedSlingBagItemId = 454;
inline constexpr std::size_t kSourceImprovisedSlingBagSlots = 3;
inline constexpr std::uint16_t kSourceImprovisedBackpackItemId = 455;
inline constexpr std::size_t kSourceImprovisedBackpackSlots = 5;
struct SourceBackpackCapacityRow { std::uint16_t item_id; std::uint8_t extra_slots; std::uint8_t exclusive_slots; };
inline constexpr std::size_t kSourceBackpackCapacityRowCount = 14;
inline constexpr SourceBackpackCapacityRow kSourceBackpackCapacityRows[] = {
    {450, 5, 0},
    {451, 7, 0},
    {452, 11, 0},
    {453, 3, 0},
    {454, 3, 0},
    {455, 5, 0},
    {457, 9, 0},
    {458, 2, 0},
    {459, 1, 3},
    {460, 1, 3},
    {462, 0, 0},
    {752, 2, 0},
    {753, 1, 3},
    {754, 1, 3},
};
} // namespace minidayz::items
