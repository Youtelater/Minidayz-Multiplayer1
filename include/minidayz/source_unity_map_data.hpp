#pragma once

// Read-only access to the decoded Unity 3.0.2 map catalog. The generated
// header holds the chernarus64 cells, place names, 3200 mapgen places,
// 63319 map elements and 77794 tiles from unity_apk/maps_decoded.json.
// WorldSystem does not yet generate the baked 64x64 island layout; this API
// exposes the decoded data without changing the classic map.

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "minidayz/generated/unity_302_map_catalog.hpp"

namespace minidayz {

using Unity302MapWorldInfo = unity302_map::Unity302MapWorldInfo;
using Unity302MapName = unity302_map::Unity302MapName;
using Unity302MapPlace = unity302_map::Unity302MapPlace;
using Unity302MapElement = unity302_map::Unity302MapElement;
using Unity302MapTile = unity302_map::Unity302MapTile;

inline constexpr const Unity302MapWorldInfo* unity_302_map_worlds() noexcept {
    return unity302_map::kUnity302MapWorlds;
}

inline constexpr std::size_t unity_302_map_world_count() noexcept {
    return unity302_map::kUnity302MapWorldCount;
}

inline const Unity302MapWorldInfo* unity_302_map_find_world(
    const char* id) noexcept {
    if (!id) return nullptr;
    for (std::size_t i = 0; i < unity_302_map_world_count(); ++i) {
        const auto& world = unity302_map::kUnity302MapWorlds[i];
        if (world.id && std::strcmp(world.id, id) == 0) return &world;
    }
    return nullptr;
}

inline const Unity302MapWorldInfo* unity_302_map_chernarus64() noexcept {
    return unity_302_map_find_world("chernarus64");
}

inline std::uint16_t unity_302_map_cell(const Unity302MapWorldInfo& world,
                                        int col, int row) noexcept {
    if (!world.cells || col < 0 || row < 0 ||
        col >= world.size || row >= world.size) return world.sea;
    return world.cells[static_cast<std::size_t>(row) * world.size + col];
}

inline const Unity302MapName* unity_302_map_names(
    const Unity302MapWorldInfo& world) noexcept {
    return world.names;
}

inline std::size_t unity_302_map_name_count(
    const Unity302MapWorldInfo& world) noexcept {
    return world.name_count;
}

inline const Unity302MapName* unity_302_map_find_name(
    const Unity302MapWorldInfo& world, const char* id) noexcept {
    if (!id) return nullptr;
    for (std::size_t i = 0; i < world.name_count; ++i) {
        if (world.names[i].id && std::strcmp(world.names[i].id, id) == 0)
            return &world.names[i];
    }
    return nullptr;
}

inline const Unity302MapPlace* unity_302_map_places(
    const Unity302MapWorldInfo& world) noexcept {
    return world.places;
}

inline std::size_t unity_302_map_place_count(
    const Unity302MapWorldInfo& world) noexcept {
    return world.place_count;
}

inline const Unity302MapPlace* unity_302_map_find_place(
    const Unity302MapWorldInfo& world, int col, int row) noexcept {
    if (col < 0 || row < 0 || col > 0xff || row > 0xff) return nullptr;
    std::size_t lo = 0;
    std::size_t hi = world.place_count;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        const auto& place = world.places[mid];
        if (place.col < col || (place.col == col && place.row < row))
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo >= world.place_count) return nullptr;
    const auto& place = world.places[lo];
    return place.col == col && place.row == row ? &place : nullptr;
}

inline const Unity302MapElement* unity_302_map_elements(
    const Unity302MapWorldInfo& world) noexcept {
    return world.elements;
}

inline std::size_t unity_302_map_element_count(
    const Unity302MapWorldInfo& world) noexcept {
    return world.element_count;
}

inline const Unity302MapElement* unity_302_map_place_elements(
    const Unity302MapWorldInfo& world,
    const Unity302MapPlace& place) noexcept {
    if (!world.elements ||
        place.element_offset > world.element_count ||
        place.element_count > world.element_count - place.element_offset)
        return nullptr;
    return world.elements + place.element_offset;
}

inline const Unity302MapTile* unity_302_map_tiles(
    const Unity302MapWorldInfo& world) noexcept {
    return world.tiles;
}

inline std::size_t unity_302_map_tile_count(
    const Unity302MapWorldInfo& world) noexcept {
    return world.tile_count;
}

inline const Unity302MapTile* unity_302_map_place_tiles(
    const Unity302MapWorldInfo& world,
    const Unity302MapPlace& place) noexcept {
    if (!world.tiles ||
        place.tile_offset > world.tile_count ||
        place.tile_count > world.tile_count - place.tile_offset)
        return nullptr;
    return world.tiles + place.tile_offset;
}

inline const char* unity_302_map_place_design_name(
    const Unity302MapPlace& place) noexcept {
    return place.design == 1 ? "r47" : nullptr;
}

inline const char* unity_302_map_place_tpl_name(
    const Unity302MapPlace& place) noexcept {
    return place.tpl == 1 ? "airfield" : nullptr;
}

} // namespace minidayz
