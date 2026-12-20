#!/usr/bin/env python3
"""Prevent the screenshot-proven error of stretching original icon atlases.

The original MiniDAYZ minimap PNGs include multiple independent frames.
Only actual source sprite frames may represent player/location markers.
"""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
main=(ROOT/"source/main.cpp").read_text(encoding="utf-8")
for file in ("minimap_tile-sheet0.png","minimap_mark-sheet0.png",
             "minimap_player-sheet0.png"):
    assert (ROOT/"assets/gfx"/file).is_file(),file
    assert f'draw_original_image("{file}"' not in main,file
assert '"minimap_mark-sheet0.png"' not in main
assert '"minimap_player-sheet0.png"' not in main
assert "minimap_mark_sheet0_" not in main  # don't repeat first unknown icon per POI
assert 'case 99: return CellKind::gas_station;' in (ROOT/"include/minidayz/source_map_overlay.hpp").read_text()
# Gameplay Y opens the frame-based minimap, without the old custom map.
assert "render_source_map" not in main
assert "WORLD MAP" not in main and "TOUCH A MARKER" not in main
assert "minimap_open_=!minimap_open_" in main
# The map stays open while the survivor moves or runs (source Pad page), so
# B must not close the map and the open-map branch must not freeze update().
assert "if (input.pressed & KEY_B) minimap_open_=false;" not in main
assert "Y / B  CLOSE" not in main
assert '"Y  CLOSE"' in main
map_block=main.split("    void draw_original_minimap(",1)[1].split(
    "    void render_bottom(",1)[0]
assert "original_minimap_frame(grid,*marker)" in map_block
assert "renderer.draw_source_sprite_fitted(kOriginalMinimapSprite," in map_block
assert "renderer.draw_source_sprite_fitted(631,0,0," in map_block
assert "horizontal_road(" not in map_block and "marker_cell_kind(" not in map_block
world_block=main.split("    void render(minidayz::Renderer& renderer) noexcept override",1)[1]
assert "renderer.draw_source_sprite(placement->object" in world_block
# Inspect the actual user-recommended root multiplayer seed shim. It wraps
# the original generator, hashes the generated Array/map and overrides
# Math.random only during its seeded multiplayer generation window.
# That is diagnostics / reproducibility, NOT a replacement UI atlas.
import re
mp=(ROOT/"mp_worldseed.js").read_text(encoding="utf-8")
mp=re.sub(r"\\u([0-9a-fA-F]{4})",
          lambda m:chr(int(m.group(1),16)),mp)
for fn in ("generate_array_locations","generate_array_roads_1",
           "generate_array_roads_2","generate_array_tomap",
           "generate_mapgen_toelements","generate_minimap"):
    assert fn in mp,fn
assert "arrayHash" in mp and "mapHash" in mp and 'Math["random"]' in mp
print("PASS: live minimap draws source tile frames and player marker")
