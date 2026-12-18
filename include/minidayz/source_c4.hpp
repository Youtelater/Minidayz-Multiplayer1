#pragma once

#include "minidayz/world.hpp"
#include "minidayz/generated/source_family_members.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Original Game_events for C-4 item 747.
//
// Primary item_activate branch 392360777349598:
//   player var45 (in vehicle) -> 189:272 return with log 90.
//   Otherwise placement child 730408513847531: player var21 = 1,
//   Wpn_cooldown(2), Wait(2), player var21 = 0, create object 1337 on
//   "items_on_ground" at the player. The branch has no 189:272 return
//   action, so the item_activate caller consumes one C-4.
//
// Detonation (not a timer):
//   Event 403403437085613 sets global avalible_interaction = 14 while
//   PlayerBase 181 overlaps object 1337.
//   Event 548433580906377: interact button 512 var0 == 14 and player
//   overlaps 1337 -> create object 1338 on "items_on_ground" at 1337,
//   play "c4_boom" at -5 dB on 1338, destroy 1337.
//
// Object 1338 creation event 803724165956294:
//   set var0 = -1.
//   If 1338 overlaps family 1048 or 1051: call c4_boom.
//   If 1338 overlaps family 1057: call c4_boom.
//   Event 858279677552508: create visual objects 263, 268, 271, 269,
//   821 at 1338; play "f1_explode" at +10 dB; call noice(x, y, 500);
//   call c4_boom; Wait 0.05; call c4_boom; Wait 0.05; call c4_boom;
//   destroy 1338.
//
// c4_boom function 891620771582973 -> 642117158215346:
//   while 1338 var0 == -1, create 15 objects 273 ("mosin_bullet") on the
//   player layer at 1338, set each var1 = player UID, random angle 0..360.
struct SourceC4 {
    static constexpr std::uint16_t kItemId = 747;
    static constexpr std::uint16_t kGroundObject = 1337;
    static constexpr std::uint16_t kExplosionObject = 1338;
    static constexpr std::uint16_t kFragmentObject = 273;
    // 858279677552508 creates these five visual objects at 1338.
    static constexpr std::uint16_t kMuzzleFlashObject = 263;
    static constexpr std::uint16_t kHoleObject = 268;
    // Object 271 is a Construct particle plugin instance (plugin type 10),
    // config [images/grenadeparticles.png,110,0]. It has no behaviors, events
    // or recoverable particle runtime parameters in the source export, so
    // native draws no invented particle substitute.
    static constexpr std::uint16_t kParticleObject = 271;
    static constexpr std::uint16_t kGroundBurstObject = 269;
    static constexpr std::uint16_t kCarBurstObject = 821;
    static constexpr std::uint16_t kMuzzleFlashLayer = 46;
    static constexpr std::uint16_t kHoleLayer = 1;
    static constexpr std::uint16_t kParticleLayer = 43;
    static constexpr std::uint16_t kGroundBurstLayer = 32;
    static constexpr std::uint16_t kCarBurstLayer = 32;
    // Fade behavior values from the source instances: [active at start,
    // fade in, wait, fade out, destroy]. 269/821 use the 10 s wait + 2 s
    // fade and 1 s wait + 0.1 s fade that sit beside their animations.
    static constexpr float kMuzzleFlashFadeSeconds = 0.2f;
    static constexpr float kHoleFadeSeconds = 1.0f;
    static constexpr float kGroundBurstWaitSeconds = 10.0f;
    static constexpr float kGroundBurstFadeSeconds = 2.0f;
    static constexpr float kGroundBurstFps = 10.0f;
    static constexpr std::uint32_t kGroundBurstFrames = 11;
    static constexpr float kCarBurstWaitSeconds = 1.0f;
    static constexpr float kCarBurstFadeSeconds = 0.1f;
    static constexpr float kCarBurstFps = 20.0f;
    static constexpr std::uint32_t kCarBurstFrames = 11;
    static constexpr float kVisualLifetimeSeconds = 12.0f;
    static constexpr std::uint16_t kPlayerObject = 181;
    static constexpr std::uint16_t kInteractButtonObject = 512;
    static constexpr std::uint16_t kInteractionId = 14;

    // Branch 730408513847531: player var21 lock and Wait(2).
    static constexpr float kPlaceSeconds = 2.0f;

    // Object 1337 frame c4-sheet1 is 12 x 19 with hotspot 0.5 / 0.5.
    static constexpr float kFrameWidth = 12.0f;
    static constexpr float kFrameHeight = 19.0f;
    // PlayerBase 181 collision frame is 30 x 30, hotspot 0.5 / 0.5.
    static constexpr float kPlayerHalfWidth = 15.0f;
    static constexpr float kPlayerHalfHeight = 15.0f;

    // c4_boom: 15 fragments per call, baseline three calls in 858279.
    static constexpr int kFragmentsPerBurst = 15;
    static constexpr int kBaselineBursts = 3;
    static constexpr float kBurstIntervalSeconds = 0.05f;

    // Event 858279 plays f1_explode at +10 dB; 548433 plays c4_boom at -5 dB.
    static constexpr float kC4BoomGain = 0.56234133f;   // -5 dB
    static constexpr float kF1ExplodeGain = 3.16227766f; // +10 dB

    // [1338,178] family overlap checks in 803724165956294.
    static constexpr std::uint16_t kBuildingFamilyA = 1048;
    static constexpr std::uint16_t kBuildingFamilyB = 1051;
    static constexpr std::uint16_t kBuildingFamilyC = 1057;

    // noice(x, y, radius) function 9136457099326052 only changes NPC/animal
    // objects. Native Step 4B has no NPCs, so this notification has no target.
    static constexpr std::uint16_t kNoiceAffectedObjects[] = {
        478, 615, 1221, 475, 256, 720, 400, 719, 715, 693, 723
    };
    static constexpr std::size_t kNoiceAffectedObjectCount =
        sizeof(kNoiceAffectedObjects) /
        sizeof(kNoiceAffectedObjects[0]);
    static constexpr float kNoiceRadius = 500.0f;
    // Event 774652537358836 requires 1338 var0 <= 0, then Wait 1.0 s before
    // noice(x, y, 800). Event 858279 destroys 1338 after Wait 0.05 + Wait 0.05
    // = 0.10 s, so the Wait never completes in the original source.
    static constexpr float kUnreachableNoiceWaitSeconds = 1.0f;
    static constexpr float kUnreachableNoiceRadius = 800.0f;
    static constexpr float kSelfDestroySeconds = 0.10f;

    // PlayerBase 181 and object 1337 both use full-frame rectangle masks.
    static bool overlaps_player(float x, float y, float player_x,
                                float player_y) noexcept {
        if (!std::isfinite(x) || !std::isfinite(y) ||
            !std::isfinite(player_x) || !std::isfinite(player_y))
            return false;
        return std::fabs(x - player_x) <=
                   kFrameWidth * 0.5f + kPlayerHalfWidth &&
               std::fabs(y - player_y) <=
                   kFrameHeight * 0.5f + kPlayerHalfHeight;
    }

    // Object 1338 full-frame rectangle (12 x 19) against another source
    // placement's full-frame rectangle, including its rotation and mirror.
    static bool overlaps_placement(float x, float y,
                                   const WorldPlacement& p) noexcept {
        if (!std::isfinite(x) || !std::isfinite(y) ||
            !std::isfinite(p.x) || !std::isfinite(p.y) ||
            !std::isfinite(p.angle) || !std::isfinite(p.width) ||
            !std::isfinite(p.height) || !(p.width > 0.0f) ||
            !(p.height > 0.0f))
            return false;
        const float a = p.angle * 0.01745329251994329577f;
        const float sn = std::sin(a), cs = std::cos(a);
        const float dx = x - p.x, dy = y - p.y;
        float local_x = dx * cs + dy * sn;
        const float local_y = -dx * sn + dy * cs;
        const bool mirrored = p.scale_x < 0.0f;
        if (mirrored) local_x = -local_x;
        const float sign = mirrored ? -1.0f : 1.0f;
        const float center_x = (0.5f - p.origin_x) * p.width * sign;
        const float center_y = (0.5f - p.origin_y) * p.height;
        const float half_x = 0.5f * kFrameWidth * std::fabs(cs) +
                             0.5f * kFrameHeight * std::fabs(sn);
        const float half_y = 0.5f * kFrameWidth * std::fabs(sn) +
                             0.5f * kFrameHeight * std::fabs(cs);
        return std::fabs(local_x - center_x) <= 0.5f * p.width + half_x &&
               std::fabs(local_y - center_y) <= 0.5f * p.height + half_y;
    }

    static int extra_bursts(bool overlaps_a, bool overlaps_c) noexcept {
        return (overlaps_a ? 1 : 0) + (overlaps_c ? 1 : 0);
    }

    // Construct Fade behavior: full opacity during the wait, then linear
    // fade out over the fade-out time, then destroy.
    static float visual_opacity(float elapsed, float wait,
                                float fade_out) noexcept {
        if (!std::isfinite(elapsed) || elapsed < 0.0f) return 0.0f;
        if (!std::isfinite(wait) || wait < 0.0f) wait = 0.0f;
        if (elapsed < wait) return 1.0f;
        if (!std::isfinite(fade_out) || fade_out <= 0.0f) return 0.0f;
        const float left = 1.0f - (elapsed - wait) / fade_out;
        return left <= 0.0f ? 0.0f : (left >= 1.0f ? 1.0f : left);
    }

    // Non-looping Construct animation frame, clamped to its last frame.
    static std::uint32_t visual_frame(float elapsed, float fps,
                                      std::uint32_t frames) noexcept {
        if (!std::isfinite(elapsed) || elapsed <= 0.0f ||
            !std::isfinite(fps) || fps <= 0.0f || frames == 0)
            return 0;
        const float frame = std::floor(elapsed * fps);
        if (frame <= 0.0f) return 0;
        const float last = static_cast<float>(frames - 1);
        return frame >= last ? frames - 1 : static_cast<std::uint32_t>(frame);
    }
};

} // namespace minidayz::items
