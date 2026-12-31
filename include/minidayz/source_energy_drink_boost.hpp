#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace minidayz::stage1 {

// Root Game_events / Interaction / Using inventory items:
// UID 435941792839578, item_activate=63 starts PlayerCollision181's
// Timer "Edrink" at 60 seconds. The old source also set PlayerBase193
// variable 4 to +15. Unity 3.0.2 removes that speed write and sets the
// new globals spr_edrink=1 and spr_stam=100 instead. The old base has no
// sprint or stamina model, so the timer remains and the speed bonus is 0.
// Player stats UID 197231340522492 still resets variable 4 and now also
// clears spr_edrink when the timer expires.
class SourceEnergyDrinkBoost {
public:
    static constexpr std::uint16_t kSourceItemId=63;
    static constexpr float kSourceDurationSeconds=60.0f;
    static constexpr float kSourceSpeedBonus=0.0f;

    bool on_successful_item_use(std::uint16_t item_id,
                                bool secondary,bool consumed) noexcept {
        if(!consumed || secondary || item_id!=kSourceItemId)return false;
        seconds_remaining_=kSourceDurationSeconds; // Timer.Start restarts it.
        return true;
    }
    void update(float seconds) noexcept {
        if(!std::isfinite(seconds)||seconds<=0.0f)return;
        seconds_remaining_=std::max(0.0f,seconds_remaining_-seconds);
    }
    float bonus() const noexcept {
        return seconds_remaining_>0.0f?kSourceSpeedBonus:0.0f;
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
