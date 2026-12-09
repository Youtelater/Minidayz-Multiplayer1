#pragma once
#include <cstdint>

namespace minidayz::items {

// Items 410/411/412 are the reinforced CBRN suits ("M Kevlar", "M Heavy"
// and "M Ghillie" CBRN). Their liner is var20, filled from a CBRN Suit 415.
constexpr bool source_reinforced_chemical_suit(std::uint16_t vest) noexcept {
    return vest>=410 && vest<=412;
}
// Root fanghuafu_check: vest types 10,14,15,16 check var6;
// reinforced types 11,12,13 check independent chemical liner var20.
// A negative liner value means unavailable, not armor durability.
struct SourceChemicalProtection {
    bool rain{}, isolation{}, radiation{};
};
constexpr SourceChemicalProtection source_chemical_protection(
    std::uint16_t vest,int armor_hundredths,int liner_hundredths,
    bool nbc_gloves_and_boots) noexcept {
    const bool reinforced=vest>=410 && vest<=412;
    const bool ordinary=vest==409 || (vest>=413 && vest<=415);
    const bool ready=(ordinary && armor_hundredths>=5000) ||
                     (reinforced && liner_hundredths>=5000);
    return {ready,ready && nbc_gloves_and_boots,
            ready && nbc_gloves_and_boots && vest!=413};
}

// Root 746188677236855/770067287012560: marker736 frame6,
// positive fuel and no busy flag. The two Wait continuations are
// explicit for the future Map event dispatcher.
class SourceRadiationTerminal {
public:
    enum class Phase : std::uint8_t { idle, engine_start, engine_stop };
    static constexpr float start_wait_seconds=2.0f,stop_wait_seconds=1.0f;
    static constexpr int fuel_cost=5,terminal_displacement=610,marker_displacement=50;
    static constexpr std::uint16_t object=1113,marker=736,hud=1136;
    constexpr bool begin(unsigned marker_frame) noexcept {
        if(marker_frame!=6 || fuel_<=0 || phase_!=Phase::idle)return false;
        phase_=Phase::engine_start;
        return true;
    }
    // 912026894127838/368947078411327: after Wait(2), deduct 5,
    // set map_fs, dispatch fs_byt_2/fs_byt_1, move terminal and set frame.
    constexpr bool complete_start_wait() noexcept {
        if(phase_!=Phase::engine_start)return false;
        fuel_-=fuel_cost;
        active_=!active_;
        phase_=Phase::engine_stop;
        return true;
    }
    // After Wait(1) move the player base and play engine stop.
    constexpr bool complete_stop_wait() noexcept {
        if(phase_!=Phase::engine_stop)return false;
        phase_=Phase::idle;
        return true;
    }
    constexpr void reset(int fuel=0) noexcept {
        fuel_=fuel;active_=false;phase_=Phase::idle;
    }
    constexpr bool active() const noexcept {return active_;}
    constexpr unsigned frame() const noexcept {return active_?1u:0u;}
    constexpr int fuel() const noexcept {return fuel_;}
    constexpr Phase phase() const noexcept {return phase_;}
    constexpr int terminal_delta_x() const noexcept {
        return active_?terminal_displacement:-terminal_displacement;
    }
    constexpr int player_delta_x() const noexcept {
        return active_?marker_displacement:-marker_displacement;
    }
private:
    int fuel_{};
    bool active_{};
    Phase phase_{Phase::idle};
};
} // namespace minidayz::items
