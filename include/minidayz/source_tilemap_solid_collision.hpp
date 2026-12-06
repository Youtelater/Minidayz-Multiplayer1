#pragma once
#include "minidayz/generated/source_solid_tile_polygons.hpp"
#include "minidayz/terrain_source_tile_flags.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace minidayz::terrain {

// The Construct Tilemap Solid behavior uses the per-TILE polygon of the
// original object[13] data, not a solid rectangle for every painted cell.
// Work in normalized, local source-tile coordinates. The 3DS render
// descriptor preserves Tiled H/V/anti-diagonal flips; collision must undo
// those exact transforms before testing the original authored polygon.
//
// Missing polygon records retain the previous full-tile collision fallback.
// This avoids inventing a non-solid hole for a tile with no custom polygon.
inline bool source_solid_tile_contains(
    std::uint16_t object,std::uint32_t descriptor,
    float unit_x,float unit_y) noexcept {
    // Only original Tilemap208 (water) and 211 (forest) carry the
    // Solid behavior. Tilemap418 (sand) is visible ground, not a wall.
    if(object!=208 && object!=211)return false;
    if(descriptor==kTileEmpty || !std::isfinite(unit_x) ||
       !std::isfinite(unit_y) ||
       unit_x<0.0f || unit_y<0.0f ||
       unit_x>=1.0f || unit_y>=1.0f) return false;

    // Undo the original tile UV transform in reverse order. Flip D is
    // reflection across the anti-diagonal, before source H/V flips.
    if(descriptor & kTileFlipH)unit_x=1.0f-unit_x;
    if(descriptor & kTileFlipV)unit_y=1.0f-unit_y;
    if(descriptor & kTileFlipD){
        const float previous_x=unit_x;
        unit_x=1.0f-unit_y;
        unit_y=1.0f-previous_x;
    }

    const std::uint32_t tile_id=source_tile_frame(descriptor);
    const auto* first=kOriginalSolidTilePolygons;
    const auto* last=first+kOriginalSolidTilePolygonCount;
    const auto* poly=std::lower_bound(first,last,
        std::pair<std::uint16_t,std::uint32_t>{object,tile_id},
        [](const OriginalSolidTilePolygon& candidate,
           const std::pair<std::uint16_t,std::uint32_t>& wanted) {
            return std::pair<std::uint16_t,std::uint32_t>{
                candidate.object,candidate.tile}<wanted;
        });
    if(poly==last || poly->object!=object || poly->tile!=tile_id ||
       poly->count<3)return true; // no custom polygon: full source tile

    // Crossings + boundary hit: the browser's Solid overlaps are inclusive
    // of their collision edges. Keep slope/shoreline gaps walkable.
    bool inside=false;
    constexpr float epsilon=0.00001f;
    for(std::uint16_t i=0,j=poly->count-1;i<poly->count;j=i++){
        const auto& a=kOriginalSolidTileVertices[poly->first+j];
        const auto& b=kOriginalSolidTileVertices[poly->first+i];
        const float cross=(unit_x-a.x)*(b.y-a.y)-
                          (unit_y-a.y)*(b.x-a.x);
        const float dot=(unit_x-a.x)*(unit_x-b.x)+
                        (unit_y-a.y)*(unit_y-b.y);
        if(std::fabs(cross)<=epsilon && dot<=epsilon)return true;
        if((a.y>unit_y)!=(b.y>unit_y)){
            const float intersection=
                a.x+(unit_y-a.y)*(b.x-a.x)/(b.y-a.y);
            if(unit_x<intersection)inside=!inside;
        }
    }
    return inside;
}

// Original water interaction overlaps Sprite181 (30x30), rather than its
// independent 2x2 movement base. The original water polygons are triangles
// or whole tiles; SAT tests rectangle/polygon overlap including the edges.
inline bool source_interaction_tile_overlaps_rect(std::uint16_t object,std::uint32_t descriptor,
    float left,float top,float right,float bottom) noexcept {
    if(descriptor==kTileEmpty || left>right || top>bottom ||
       right<0 || bottom<0 || left>1 || top>1)return false;
    const auto* first=kOriginalSolidTilePolygons;
    const auto* last=first+kOriginalSolidTilePolygonCount;
    const auto id=source_tile_frame(descriptor);
    const auto* poly=std::lower_bound(first,last,
        std::pair<std::uint16_t,std::uint32_t>{object,id},
        [](const OriginalSolidTilePolygon& a,const auto& b){
            return std::pair<std::uint16_t,std::uint32_t>{a.object,a.tile}<b;
        });
    if(poly==last || poly->object!=object || poly->tile!=id || poly->count<3)return true;
    // Undo UV flips on the axis-aligned rectangle; anti-diagonal reflection
    // also preserves axis alignment.
    if(descriptor & kTileFlipH){const float old=left;left=1-right;right=1-old;}
    if(descriptor & kTileFlipV){const float old=top;top=1-bottom;bottom=1-old;}
    if(descriptor & kTileFlipD){
        const float l=left,r=right;left=1-bottom;right=1-top;top=1-r;bottom=1-l;
    }
    const auto separated=[&](float ax,float ay){
        float lo=0,hi=0;
        for(std::uint16_t j=0;j<poly->count;++j){
            const auto& v=kOriginalSolidTileVertices[poly->first+j];
            const float d=ax*v.x+ay*v.y;
            if(!j){lo=hi=d;}else{lo=std::min(lo,d);hi=std::max(hi,d);}
        }
        const float rlo=ax*(ax>=0?left:right)+ay*(ay>=0?top:bottom);
        const float rhi=ax*(ax>=0?right:left)+ay*(ay>=0?bottom:top);
        return hi<rlo || rhi<lo;
    };
    if(separated(1,0)||separated(0,1))return false;
    for(std::uint16_t j=0;j<poly->count;++j){
        const auto& a=kOriginalSolidTileVertices[poly->first+j];
        const auto& b=kOriginalSolidTileVertices[poly->first+(j+1)%poly->count];
        if(separated(b.y-a.y,a.x-b.x))return false;
    }
    return true;
}

inline bool source_water_tile_overlaps_rect(std::uint32_t descriptor,
    float left,float top,float right,float bottom) noexcept {
    return source_interaction_tile_overlaps_rect(208,descriptor,left,top,right,bottom);
}
} // namespace minidayz::terrain
