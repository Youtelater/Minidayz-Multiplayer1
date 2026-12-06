#include "minidayz/terrain_collision.hpp"
#include "minidayz/source_tilemap_solid_collision.hpp"
#include "minidayz/terrain_source_tile_flags.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>

using namespace minidayz::terrain;

int main() {
    // Root Tilemap208 frame0 Solid triangle contains bottom/right area,
    // NOT its upper-left transparent half. Full-tile collision was wrong.
    const auto water=pack_source_tile(0,0,0);
    assert(source_solid_tile_contains(208,water,0.8f,0.8f));
    assert(!source_solid_tile_contains(208,water,0.2f,0.2f));
    assert(source_solid_tile_contains(208,water,0.5f,0.5f));
    assert(!source_solid_tile_contains(208,kTileEmpty,0.8f,0.8f));
    assert(!source_solid_tile_contains(418,water,0.8f,0.8f));


    // The three original tile transforms must rotate the COLLISION mask
    // with the same flags that rotate original water/forest artwork.
    assert(source_solid_tile_contains(208,
        pack_source_tile(kTileFlipH,0,0),0.2f,0.8f));
    assert(!source_solid_tile_contains(208,
        pack_source_tile(kTileFlipH,0,0),0.8f,0.2f));
    assert(source_solid_tile_contains(208,
        pack_source_tile(kTileFlipV,0,0),0.8f,0.2f));
    assert(source_solid_tile_contains(208,
        pack_source_tile(kTileFlipD,0,0),0.2f,0.2f));
    assert(!source_solid_tile_contains(208,
        pack_source_tile(kTileFlipD,0,0),0.8f,0.8f));

    // Cover ALL eight source texture transforms, not merely the
    // individual flags: collision must use the same diagonal-first,
    // H/V-after order as the original 3DS tile renderer.
    for(std::uint32_t combination=0;combination<8u;++combination){
        const std::uint32_t flags=
            ((combination&1u)?kTileFlipH:0u) |
            ((combination&2u)?kTileFlipV:0u) |
            ((combination&4u)?kTileFlipD:0u);
        const auto forward=[&](float x,float y) {
            if(flags & kTileFlipD){
                const float former=x;
                x=1.0f-y;
                y=1.0f-former;
            }
            if(flags & kTileFlipH)x=1.0f-x;
            if(flags & kTileFlipV)y=1.0f-y;
            return std::pair<float,float>{x,y};
        };
        const auto inside=forward(0.8f,0.8f);
        const auto outside=forward(0.2f,0.2f);
        const auto descriptor=pack_source_tile(flags,0,0);
        assert(source_solid_tile_contains(
            208,descriptor,inside.first,inside.second));
        assert(!source_solid_tile_contains(
            208,descriptor,outside.first,outside.second));
    }

    // Water tile1 has no custom object[13] polygon; retain its source
    // Solid fallback instead of inventing a walkable hole.
    assert(source_solid_tile_contains(208,
        pack_source_tile(0,0,1),0.1f,0.1f));

    // Original forest Tilemap211 frame0 has a lower trapezoid only.
    assert(!source_solid_tile_contains(211,
        pack_source_tile(0,0,0),0.5f,0.1f));
    assert(source_solid_tile_contains(211,
        pack_source_tile(0,0,0),0.6f,0.85f));

    // Test actual indexed ROMFS map-cell coordinates, not just normalized
    // polygon math. The adjacent cell has its own independent frame.
    SolidTerrainMap map{};
    map.object=208;map.tile_size=60;
    map.columns=2;map.rows=1;
    map.cells={water,pack_source_tile(kTileFlipH,0,0)};
    assert(map.occupied(5.0f,5.0f)); // painted does not mean fully solid
    assert(!map.blocks(5.0f,5.0f));
    assert(map.blocks(54.0f,54.0f));
    assert(map.blocks(66.0f,54.0f));
    assert(!map.blocks(114.0f,6.0f));
    assert(!map.blocks(120.0f,30.0f));
    assert(!map.blocks(-1.0f,30.0f));

    // Sand tile0 has a bottom-right authored triangle. It participates
    // in overlap conditions but is NEVER a solid movement blocker.
    assert(!source_interaction_tile_overlaps_rect(418,water,0.0f,0.0f,0.2f,0.2f));
    assert(source_interaction_tile_overlaps_rect(418,water,0.8f,0.8f,1.0f,1.0f));
    assert(source_interaction_tile_overlaps_rect(418,
        pack_source_tile(kTileFlipH,0,0),0.0f,0.8f,0.2f,1.0f));
    assert(!source_solid_tile_contains(418,water,0.9f,0.9f));
    // Every source polygon is a bounded, source-generated 208/211/418
    // collision shape with no guessed object or duplicate tile IDs.
    std::uint16_t prior_object=0,prior_tile=0;
    for(std::size_t i=0;i<kOriginalSolidTilePolygonCount;++i){
        const auto& p=kOriginalSolidTilePolygons[i];
        assert(p.object==208 || p.object==211 || p.object==418);
        assert(!i || p.object>prior_object ||
               (p.object==prior_object && p.tile>prior_tile));
        assert(p.first+p.count<=kOriginalSolidTileVertexCount);
        prior_object=p.object;prior_tile=p.tile;
    }
    std::puts("PASS root source Tilemap Solid polygons, flips, gaps and map indexing");
}
