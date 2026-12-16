#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace minidayz::items {

// Original Game_events for the campfire object 262. This is the minimum
// behaviour that items 23, 24 and 125 need. The full light system
// (objects 261 night glow and 670 Color_effect) stays in Step 7.
//
//  - Root item 23 branch 4117726987708386, subevent 309928188204689: after
//    locking the player and Wait 3 it creates object 262 on layer
//    "items_on_ground", sets var0=0 (off) and var1=3 (uses).
//  - Root items 24 and 125, subevents 3911002517680915 and
//    275024665338449: the player must overlap object 262 with var0=0. The
//    branch consumes one match or lighter, sets var0=1, starts Timer
//    "Burn" 180, creates 261 and 670 for that 262, and plays
//    "fireplace_loop" on 262.
//  - Timer "Burn" event 2242683480655313: sets var0=0 (off), subtracts 1
//    from var1, switches 262 to animation "off" and stops the loop.
//    Subevent 23219075287337 destroys 262 when var1 <= 0.
struct SourceCampfire {
    static constexpr std::uint16_t kObject = 262;
    static constexpr int kInitialUses = 3;
    static constexpr float kBurnSeconds = 180.0f;
    // Object 262 frame size is 22 x 26, hotspot 0.4545 / 0.769; the source
    // overlap test uses the sprite box around the player's 0.5 x 0.5 box.
    static constexpr float kHalfWidth = 11.0f;
    static constexpr float kHalfHeight = 13.0f;
    static constexpr float kAnimationFps = 15.0f;
    static constexpr int kAnimationFrames = 4;
    static constexpr float kInteractionReach = 16.0f;
};

class CampfireSystem {
public:
    struct Campfire {
        float x{};
        float y{};
        int uses{};
        bool lit{};
        float burn_remaining{};
    };

    static constexpr int kMaxCampfires = 8;

    // Root item 23 Wait 3 then object 262 var1=3, var0=0.
    bool deploy(float x, float y) noexcept {
        if (count_ >= kMaxCampfires) return false;
        fires_[static_cast<std::size_t>(count_++)] = {x, y, SourceCampfire::kInitialUses, false, 0.0f};
        return true;
    }

    // Returns the index of an unlit campfire the player overlaps, or -1.
    int find_unlit_overlapping(float x, float y) const noexcept {
        for (int i = 0; i < count_; ++i) {
            const auto& fire = fires_[static_cast<std::size_t>(i)];
            if (fire.lit || fire.uses <= 0) continue;
            if (std::fabs(fire.x - x) <= SourceCampfire::kHalfWidth &&
                std::fabs(fire.y - y) <= SourceCampfire::kHalfHeight)
                return i;
        }
        return -1;
    }

    // True when the survivor is near a burning campfire (source player
    // variable45), which blocks deploying another kit or starting a fire.
    bool near_lit(float x, float y) const noexcept {
        for (int i = 0; i < count_; ++i) {
            const auto& fire = fires_[static_cast<std::size_t>(i)];
            if (!fire.lit) continue;
            if (std::fabs(fire.x - x) <= SourceCampfire::kHalfWidth + SourceCampfire::kInteractionReach &&
                std::fabs(fire.y - y) <= SourceCampfire::kHalfHeight + SourceCampfire::kInteractionReach)
                return true;
        }
        return false;
    }

    // Subevent sets var0=1 and starts Timer "Burn" 180.
    bool light(int index) noexcept {
        if (index < 0 || index >= count_) return false;
        auto& fire = fires_[static_cast<std::size_t>(index)];
        if (fire.lit || fire.uses <= 0) return false;
        fire.lit = true;
        fire.burn_remaining = SourceCampfire::kBurnSeconds;
        return true;
    }

    // Timer "Burn": burn 180 s, then var0=0 and var1-1; at var1<=0 destroy.
    void update(float dt) noexcept {
        if (!(dt > 0.0f)) return;
        for (int i = 0; i < count_;) {
            auto& fire = fires_[static_cast<std::size_t>(i)];
            if (!fire.lit) {
                ++i;
                continue;
            }
            fire.burn_remaining -= dt;
            if (fire.burn_remaining > 0.0f) {
                ++i;
                continue;
            }
            fire.lit = false;
            fire.burn_remaining = 0.0f;
            --fire.uses;
            if (fire.uses <= 0) {
                for (int j = i + 1; j < count_; ++j)
                    fires_[static_cast<std::size_t>(j - 1)] = fires_[static_cast<std::size_t>(j)];
                --count_;
                fires_[static_cast<std::size_t>(count_)] = {};
            } else {
                ++i;
            }
        }
    }

    int count() const noexcept { return count_; }

    const Campfire* at(int index) const noexcept {
        if (index < 0 || index >= count_) return nullptr;
        return &fires_[static_cast<std::size_t>(index)];
    }

    // Source animation "on" is 15 fps and loops over four frames.
    std::uint32_t source_frame(const Campfire& fire) const noexcept {
        if (!fire.lit) return 0;
        const float elapsed = SourceCampfire::kBurnSeconds - fire.burn_remaining;
        if (elapsed <= 0.0f) return 0;
        const auto frame = static_cast<std::uint32_t>(
            elapsed * SourceCampfire::kAnimationFps);
        return frame % static_cast<std::uint32_t>(SourceCampfire::kAnimationFrames);
    }

    void clear() noexcept {
        fires_ = {};
        count_ = 0;
    }

private:
    std::array<Campfire, kMaxCampfires> fires_{};
    int count_{};
};

} // namespace minidayz::items
