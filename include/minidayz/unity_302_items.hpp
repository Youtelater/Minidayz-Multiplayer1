#pragma once
#include <cstdint>
#include "minidayz/generated/unity_302_item_catalog.hpp"

namespace minidayz::items {

// Unity 3.0.2 decoded item additions for old-base items absent from the
// original 405-row l_eng_items.xml. Names and descriptions come from decoded
// Unity textassets; sprite objects/frames come from Unity drop events.
// Regenerate the table with tools/stage2/build_unity_302_item_catalog.py.
constexpr const Unity302ItemAddition* unity_302_item(std::uint16_t item_id) noexcept {
    for (const auto& row : kUnity302ItemAdditions)
        if (row.item_id == item_id) return &row;
    return nullptr;
}
} // namespace minidayz::items
