#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace minidayz::stage1 {

// Root Game_events / Interaction / Using inventory items / item_activate,
// primary item 710 "Stimulants" (branch 606595127523305). Its child
// 325165108442283 runs, in source order:
//   Inventory subtract one item (189:272);
//   Audio "adrenaline_use" at -10 dB (187:111);
//   Timer "ssxs" start 120 (181:106);
//   Set global perk_ssxs = 1 (-1:41);
//   Player instance variable 15 += 10, i.e. +10 health (181:83);
//   Player instance variable 21 = 1, the using-item lock (181:88);
//   Icon t1189 frame 1 (1189:75), animation "ssxs" frame 1 (1189:160),
//   visible (1189:264);
//   Call function Wpn_cooldown(1) (189:69);
//   Wait 1 second (-1:54);
//   Player instance variable 21 = 0 (181:88);
//   Call function Update_Stats (189:69).
//
// While global perk_ssxs == 1 the source applies three combat outputs:
//   Player stats 478728625906973: Unity 3.0.2 adds 0 to PlayerBase193 var3
//     AltMove speed (the old source added 20).
//     The same group resets var3 to 0 first (897626102888819), so the bonus
//     is a per-tick value of 20, not an accumulator.
//   NPCs / Damage dealing / Bullets_dmg_deal 9820426092173208:
//     HS_power += 20 (headshot power).
//   Player damaging / Player_get_hit 2533145733928659:
//     def_percent += 20 (damage reduction percent).
// The GUI event 409537720994992 places the icon at user_device_X_mid - 292
// and the GUI layer height + 70, with ui_wz1 = 40.
//
// Timer expiry 2931530628810677 sets the icon frame 0, destroys t1189 and
// sets perk_ssxs = 0. It does not restore health or reset any other state.
class SourceStimulant {
public:
    static constexpr std::uint16_t kSourceItemId = 710;
    // Timer "ssxs" duration parameter [0,[0,120]].
    static constexpr float kSourceDurationSeconds = 120.0f;
    // Source Wait after Wpn_cooldown; player var21 stays 1 for this wait.
    static constexpr float kSourceUseLockSeconds = 1.0f;
    // Player instance variable 15 += 10 at activation.
    static constexpr float kSourceHealthGain = 10.0f;
    // PlayerBase193 variable 3 += 0 under perk_ssxs in Unity 3.0.2
    // (event 478728625906973; the old source added 20).
    static constexpr float kSourceSpeedBonus = 0.0f;
    // HS_power += 20 under perk_ssxs.
    static constexpr float kSourceHeadshotPowerBonus = 20.0f;
    // def_percent += 20 under perk_ssxs.
    static constexpr float kSourceDamageReductionPercent = 20.0f;
    // Icon object, animation and frames from t1189 and its actions.
    static constexpr std::uint16_t kSourceIconObject = 1189;
    static constexpr std::uint16_t kSourceIconFrame = 1;
    static constexpr std::uint16_t kSourceIconExpiryFrame = 0;
    static constexpr float kSourceIconOffsetX = -292.0f;
    static constexpr float kSourceIconOffsetY = 70.0f;
    static constexpr float kSourceIconWidth = 40.0f;

    void start() noexcept { seconds_remaining_ = kSourceDurationSeconds; }
    // Returns true exactly once, on the update that reaches Timer expiry.
    bool update(float seconds) noexcept {
        if (!std::isfinite(seconds) || seconds <= 0.0f) return false;
        if (seconds_remaining_ <= 0.0f) return false;
        seconds_remaining_ = std::max(0.0f, seconds_remaining_ - seconds);
        return seconds_remaining_ == 0.0f;
    }
    bool active() const noexcept { return seconds_remaining_ > 0.0f; }
    float speed_bonus() const noexcept {
        return active() ? kSourceSpeedBonus : 0.0f;
    }
    float headshot_power_bonus() const noexcept {
        return active() ? kSourceHeadshotPowerBonus : 0.0f;
    }
    float damage_reduction_percent() const noexcept {
        return active() ? kSourceDamageReductionPercent : 0.0f;
    }
    float remaining() const noexcept { return seconds_remaining_; }
    static bool valid(float seconds) noexcept {
        return std::isfinite(seconds) && seconds >= 0.0f &&
               seconds <= kSourceDurationSeconds;
    }
    bool restore(float seconds) noexcept {
        if (!valid(seconds)) return false;
        seconds_remaining_ = seconds;
        return true;
    }
    void clear() noexcept { seconds_remaining_ = 0.0f; }

private:
    float seconds_remaining_{};
};

} // namespace minidayz::stage1
