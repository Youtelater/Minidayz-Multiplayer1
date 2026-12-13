#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::world_source {
// Exact root Construct family 1048 Sprite.SetAnimation(out) mappings.
struct SourceRoofFoundationAnimations {std::uint16_t object,out_animation,in_animation;};
inline constexpr SourceRoofFoundationAnimations kSourceRoofFoundationAnimations[]={
 {574,0,65535},
};
inline constexpr std::size_t kSourceRoofFoundationAnimationCount=1;
inline const SourceRoofFoundationAnimations* source_roof_foundation_animations(std::uint16_t object) noexcept {
 for(const auto& row:kSourceRoofFoundationAnimations)if(row.object==object)return &row;
 return nullptr;
}
} // namespace minidayz::world_source
