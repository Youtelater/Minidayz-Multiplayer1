#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 Pox Vial 793 and 40mm Pox Grenade 794.
// Pox vial item_activate 4211828781715799 sets player var27=7 and Timer
// "lei7" 10 s. Release 8146007192820003 spawns body 1442 on
// "Buildings_base_top" with visual 1443. Impact 174012314913754 creates
// cloud 1444 on "Buildings", plays bottle_break_0 at -10 dB and calls
// noice with radius 200.
// Pox_boom 6780004319177202 creates cloud 1444 on "Buildings" and calls
// noice with radius 300.
// Cloud 1444 has Fade [1 fade-in, 55 wait, 7 fade-out, destroy]:
// 63 s total. Its active overlay is 2000x2000 (imagepoint/hotspot 0.5,0.5).
// Player hazard 6954302895239200 runs every 1 s, uses radius 115 and
// increments perk_wuran/perk_fushe. NPC hazard 181560650749432 runs every
// 1 s, damages animals and survivors inside radius 115 by 4, and leaves
// zombies/infected immune. The two source loop WAVs are missing from romfs.
struct SourcePoxCloud {
    static constexpr std::uint16_t kCloudObject = 1444;
    static constexpr std::uint16_t kVialBody = 1442;
    static constexpr std::uint16_t kVialVisual = 1443;
    static constexpr std::uint16_t kGrenadeBody = 1445;
    static constexpr std::uint16_t kGrenadeVisual = 1446;
    static constexpr std::uint16_t kVialItem = 793;
    static constexpr std::uint16_t kGrenadeItem = 794;
    static constexpr float kRadius = 115.0f;
    static constexpr float kDamage = 4.0f;
    static constexpr float kTickSeconds = 1.0f;
    static constexpr float kFadeInSeconds = 1.0f;
    static constexpr float kWaitSeconds = 55.0f;
    static constexpr float kFadeOutSeconds = 7.0f;
    static constexpr float kLifetimeSeconds =
        kFadeInSeconds + kWaitSeconds + kFadeOutSeconds;
    static constexpr float kVialNoiseRadius = 200.0f;
    static constexpr float kGrenadeNoiseRadius = 300.0f;
    static constexpr const char* kActiveLoop =
        "pox/pox_smokegrenade_rdg2_active_loop";
    static constexpr const char* kEndLoop =
        "pox/pox_smokegrenade_rdg2_end_loop";

    float x{}, y{}, elapsed{};
    bool active{};

    bool start(float px, float py) noexcept {
        if (!std::isfinite(px) || !std::isfinite(py)) return false;
        x = px;
        y = py;
        elapsed = 0.0f;
        active = true;
        return true;
    }

    void update(float dt) noexcept {
        if (!active || !std::isfinite(dt) || dt <= 0.0f) return;
        elapsed += dt;
        if (elapsed >= kLifetimeSeconds) {
            elapsed = kLifetimeSeconds;
            active = false;
        }
    }

    float opacity() const noexcept {
        if (!active || !std::isfinite(elapsed) || elapsed < 0.0f) return 0.0f;
        if (elapsed < kFadeInSeconds)
            return std::clamp(elapsed / kFadeInSeconds, 0.0f, 1.0f);
        if (elapsed < kFadeInSeconds + kWaitSeconds) return 1.0f;
        if (elapsed < kLifetimeSeconds)
            return std::clamp((kLifetimeSeconds - elapsed) / kFadeOutSeconds,
                              0.0f, 1.0f);
        return 0.0f;
    }

    bool contains(float px, float py) const noexcept {
        if (!active || !std::isfinite(px) || !std::isfinite(py)) return false;
        const float dx = px - x;
        const float dy = py - y;
        return dx * dx + dy * dy <= kRadius * kRadius;
    }

    static constexpr bool damages_actor(bool animal, bool survivor) noexcept {
        return animal || survivor;
    }
};

class SourcePoxCloudField {
public:
    static constexpr std::size_t kCapacity = 8;

    bool spawn(float x, float y) noexcept {
        for (auto& cloud : clouds_)
            if (!cloud.active) return cloud.start(x, y);
        return clouds_[cursor_++ % kCapacity].start(x, y);
    }

    void update(float dt) noexcept {
        for (auto& cloud : clouds_) cloud.update(dt);
    }

    void clear() noexcept {
        clouds_.fill(SourcePoxCloud{});
        cursor_ = 0;
    }

    bool contains(float x, float y) const noexcept {
        for (const auto& cloud : clouds_)
            if (cloud.contains(x, y)) return true;
        return false;
    }

    bool any_active() const noexcept {
        for (const auto& cloud : clouds_)
            if (cloud.active) return true;
        return false;
    }

    std::size_t active_count() const noexcept {
        std::size_t count = 0;
        for (const auto& cloud : clouds_) count += cloud.active ? 1u : 0u;
        return count;
    }

    static constexpr std::size_t size() noexcept { return kCapacity; }
    const SourcePoxCloud& at(std::size_t index) const noexcept {
        return clouds_[index < kCapacity ? index : 0];
    }

private:
    std::array<SourcePoxCloud, kCapacity> clouds_{};
    std::size_t cursor_{};
};

} // namespace minidayz::items
