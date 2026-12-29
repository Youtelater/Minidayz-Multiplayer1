#pragma once
#include "minidayz/generated/source_portrait_frames.hpp"
#include <cstddef>
#include <cstdint>
namespace minidayz::hud {
// Root Construct layout instances for the player portrait that the original
// game shows in the top-left corner. Every number below comes from
// data/stage1/instances.csv (layouts 0..4, layers 53..56) and
// data/stage1/image_refs.csv. Do not move or resize by eye.
inline constexpr std::uint16_t kSourcePortraitFrameObject = 739;      // frame, 78x106
inline constexpr std::uint16_t kSourcePortraitHelmetObject = 623;     // helmet layer
inline constexpr std::uint16_t kSourcePortraitHelmetAltObject = 1165; // second helmet layer
inline constexpr std::uint16_t kSourcePortraitOuterwearObject = 625;  // jacket layer
inline constexpr std::uint16_t kSourcePortraitVestObject = 626;       // vest layer
inline constexpr std::uint16_t kSourcePortraitBackpackObject = 627;   // backpack layer
inline constexpr std::uint16_t kSourcePortraitDoomEyesObject = 992;   // mask layer

// Frame instance: top-left of the hud layout, 78x106.
inline constexpr float kSourcePortraitFrameX = 0.0f;
inline constexpr float kSourcePortraitFrameY = 0.0f;
inline constexpr float kSourcePortraitFrameWidth = 78.0f;
inline constexpr float kSourcePortraitFrameHeight = 106.0f;

// Face stack: one 66x66 point at (40,38), origin 0.5151515 (centre).
// The source reuses the same point for helmet, outerwear, vest, backpack and
// mask, so the layers draw on top of each other in object order.
inline constexpr float kSourcePortraitX = 40.0f;
inline constexpr float kSourcePortraitY = 38.0f;
inline constexpr float kSourcePortraitWidth = 66.0f;
inline constexpr float kSourcePortraitHeight = 66.0f;
// The backpack layer sits two pixels to the right of the other layers.
inline constexpr float kSourcePortraitBackpackX = 42.0f;
inline constexpr float kSourcePortraitOrigin = 0.5151515007019043f;

// Every portrait layer sheet is cut into 33x33 frames.
inline constexpr float kSourcePortraitFrameSize = 33.0f;

// Object 623 holds headgear and holiday costume heads. The original skin_h
// branches (1..3) select the holiday heads: skin_h 1 -> frame 29 (Santa),
// 2 -> 30 (pumpkin), 3 -> 31 (witch). Frame 0 is the cleared state. These
// are not bare-head art: a survivor without headgear must draw no frame
// instead of the Christmas/pumpkin/witch head.
// Portrait gear layer index used by kSourcePortraitFrames.
inline constexpr std::uint8_t kSourcePortraitJacketLayer = 0;
inline constexpr std::uint8_t kSourcePortraitVestLayer = 1;
inline constexpr std::uint8_t kSourcePortraitBackpackLayer = 2;
// Object 623 holds the helmet and holiday head art, so this row replaces
// any other 623 frame instead of stacking on top of it.
inline constexpr std::uint8_t kSourcePortraitHelmetLayer = 3;
inline constexpr std::uint8_t kSourcePortraitMaskLayer = 4;

// Worn item -> portrait layer frame, from the original compares. Returns
// false when the original never sets a frame for that item, so the layer
// stays empty instead of showing guessed art.
inline bool source_portrait_frame(std::uint16_t item, std::uint8_t layer,
                                  std::uint32_t& frame) noexcept {
    const auto* begin = kSourcePortraitFrames;
    const auto* end = begin + kSourcePortraitFrameCount;
    for (const auto* row = begin; row != end; ++row)
        if (row->item == item) {
            if (row->layer != layer) continue;
            frame = row->frame;
            return true;
        }
    return false;
}

inline constexpr std::uint32_t kSourcePortraitSkinFrames[] = {0, 29, 30, 31};
inline constexpr std::size_t kSourcePortraitSkinFrameCount =
    sizeof(kSourcePortraitSkinFrames) / sizeof(kSourcePortraitSkinFrames[0]);
} // namespace minidayz::hud
