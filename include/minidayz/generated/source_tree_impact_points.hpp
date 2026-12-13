#pragma once
#include <cstdint>
#include <cstddef>
namespace minidayz::world_source {
// Generated from root Game_events/create_map_element tree branches.
// Sprite 345 is created at the tree's Imagepoint 1, then set to frame 10.
struct SourceTreeImpactPoint {
 std::uint16_t object; float width,height,origin_x,origin_y,point_x,point_y; };
inline constexpr SourceTreeImpactPoint kSourceTreeImpactPoints[]={
 {184,47.0f,92.0f,0.510638297f,0.5f,0.53191489f,0.923913062f},
 {207,53.0f,97.0f,0.509433985f,0.50515461f,0.415094346f,0.917525768f},
 {209,57.0f,94.0f,0.456140339f,0.510638297f,0.456140339f,0.914893627f},
 {576,50.0f,119.0f,0.519999981f,0.512605071f,0.540000021f,0.949579835f},
 {577,53.0f,117.0f,0.509433985f,0.504273534f,0.415094346f,0.931623936f},
 {581,64.0f,115.0f,0.515625f,0.513043463f,0.5f,0.921739101f},
};
inline constexpr std::size_t kSourceTreeImpactPointCount=sizeof(kSourceTreeImpactPoints)/sizeof(kSourceTreeImpactPoints[0]);
inline const SourceTreeImpactPoint* source_tree_impact_point(std::uint16_t obj) noexcept {
 for(const auto& point:kSourceTreeImpactPoints)if(point.object==obj)return &point;
 return nullptr;
}
inline constexpr std::uint16_t kOriginalTreeHitboxObject=345;
inline constexpr std::uint32_t kOriginalTreeStandingHitboxFrame=10;
inline constexpr std::uint32_t kOriginalTreeFallenHitboxFrame=8;
inline constexpr float kOriginalTreeHitboxWidth=15.0f;
inline constexpr float kOriginalTreeHitboxHeight=17.0f;
inline constexpr float kOriginalTreeHitboxOriginX=0.466666669f;
inline constexpr float kOriginalTreeHitboxOriginY=0.647058845f;
// Root tree_block Sprite210 variants 7..10 with linked Sprite348 solids.
struct SourceTreeBlockVariant {
 std::uint8_t variant;std::uint32_t tree_frame,solid_frame;
 float width,height,origin_x,origin_y,point_x,point_y;
 float solid_width,solid_height,solid_origin_x,solid_origin_y;};
inline constexpr SourceTreeBlockVariant kSourceTreeBlockVariants[]={
 {7,0,17,146.0f,166.0f,0.506849289f,0.4759036f,0.5f,0.5f,145.0f,172.0f,0.413793117f,0.5f},
 {8,1,21,160.0f,132.0f,0.5f,0.5f,0.5f,0.5f,160.0f,132.0f,0.5f,0.5f},
 {9,2,22,140.0f,167.0f,0.5f,0.502994001f,0.5f,0.502994001f,140.0f,167.0f,0.5f,0.502994001f},
 {10,3,23,149.0f,169.0f,0.503355682f,0.502958596f,0.503355682f,0.502958596f,149.0f,169.0f,0.503355682f,0.502958596f},
};
inline const SourceTreeBlockVariant* source_tree_block_variant(
 std::uint8_t variant) noexcept {
 for(const auto& v:kSourceTreeBlockVariants)if(v.variant==variant)return &v;
 return nullptr;}
inline const SourceTreeBlockVariant* source_tree_block_frame(
 std::uint32_t frame) noexcept {
 for(const auto& v:kSourceTreeBlockVariants)if(v.tree_frame==frame)return &v;
 return nullptr;}
} // namespace minidayz::world_source
