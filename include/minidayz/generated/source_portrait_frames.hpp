#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::hud {
// layer: 0 jacket (object 625), 1 vest (626), 2 backpack (627).
struct SourcePortraitFrame { std::uint16_t item; std::uint8_t layer; std::uint32_t frame; };
inline constexpr std::size_t kSourcePortraitFrameCount=38;
inline constexpr SourcePortraitFrame kSourcePortraitFrames[]={
{350,0,11},
{351,0,9},
{354,0,8},
{355,0,4},
{356,0,2},
{357,0,14},
{359,0,5},
{360,0,6},
{362,0,1},
{363,0,0},
{364,0,3},
{365,0,15},
{366,0,16},
{368,0,18},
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
{450,2,1},
{451,2,2},
{452,2,3},
{453,2,4},
{454,2,0},
{455,2,5},
{456,2,8},
{457,2,6},
{458,2,9},
};
} // namespace minidayz::hud
