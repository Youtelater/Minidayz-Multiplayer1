#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::hud {
// layer: 0 jacket (object 625), 1 vest (626), 2 backpack (627).
struct SourcePortraitFrame { std::uint16_t item; std::uint8_t layer; std::uint32_t frame; };
inline constexpr std::size_t kSourcePortraitFrameCount=15;
inline constexpr SourcePortraitFrame kSourcePortraitFrames[]={
{401,1,2},
{402,1,3},
{403,1,1},
{404,1,5},
{405,1,5},
{406,1,6},
{407,1,7},
{408,1,8},
{409,1,9},
{410,1,10},
{411,1,11},
{412,1,12},
{413,1,9},
{414,1,9},
{415,1,9},
};
} // namespace minidayz::hud
