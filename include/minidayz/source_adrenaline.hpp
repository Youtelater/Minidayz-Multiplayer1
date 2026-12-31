#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace minidayz::stage1 {

// Root Game_events / Using inventory items, primary item_activate, item 45
// Adrenaline (branch 674154730188204, enabled). Its child 152074196643812
// consumes one syringe, plays the source cue "adrenaline_use", starts Timer
// "mf" for 20 seconds, sets the global perk_mf to 1 and subtracts 10 from
// player variable 50 (resistance). The timer belongs to the survivor, not the
// inventory icon.
//
// While perk_mf == 1, the original Player stats group applies two outputs:
// event 532637285043609 adds 100 to player variable 15 (health) and event
// 140825177422390 adds 0 to player object 193 variable 3 (AltMove speed).
// Unity 3.0.2 changed that speed add from 20 to 0.
// Timer expiry 447763850172505 sets player variable 15 to 10, clears
// perk_mf and calls Update_Stats.
//
// The native Player stats cadence is the five-second States tick plus the
// Update_Stats call after an item completes. This class only reports the
// source values; the caller applies them on that cadence, never per frame.
class SourceAdrenaline {
public:
    static constexpr std::uint16_t kSourceItemId=45;
    static constexpr float kSourceDurationSeconds=20.0f;
    // Unity 3.0.2 event 140825177422390 adds 0 (old source added 20).
    static constexpr float kSourceSpeedBonus=0.0f;
    static constexpr float kSourceStatsHealthBonus=100.0f;
    static constexpr float kSourceExpiryHealth=10.0f;

    void start() noexcept {seconds_remaining_=kSourceDurationSeconds;}
    // Returns true exactly once, on the update that reaches Timer expiry.
    bool update(float seconds) noexcept {
        if(!std::isfinite(seconds)||seconds<=0.0f)return false;
        if(seconds_remaining_<=0.0f)return false;
        seconds_remaining_=std::max(0.0f,seconds_remaining_-seconds);
        return seconds_remaining_==0.0f;
    }
    bool active() const noexcept {return seconds_remaining_>0.0f;}
    float speed_bonus() const noexcept {
        return active()?kSourceSpeedBonus:0.0f;
    }
    float stats_health_bonus() const noexcept {
        return active()?kSourceStatsHealthBonus:0.0f;
    }
    float remaining() const noexcept {return seconds_remaining_;}
    static bool valid(float seconds) noexcept {
        return std::isfinite(seconds) && seconds>=0.0f &&
               seconds<=kSourceDurationSeconds;
    }
    bool restore(float seconds) noexcept {
        if(!valid(seconds))return false;
        seconds_remaining_=seconds;
        return true;
    }
    void clear() noexcept {seconds_remaining_=0.0f;}
private:
    float seconds_remaining_{};
};

} // namespace minidayz::stage1
