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

// Root fanghuafu_check 281509386225623 and Pox child 630513371178290 /
// 978245588111848 / 270662960127139. Ordinary vests 409/413/414/415 need
// armor >= 5000 hundredths. Reinforced 410/411/412 need liner >= 5000.
// Ordinary 409/414/415 set fangyu/fanghua/fangfushe; 413 sets
// fangyu/fanghua but not fangfushe. Reinforced sets all three.
struct SourcePoxProtection {
    bool fangyu{}, fanghua{}, fangfushe{};
};
constexpr SourcePoxProtection source_pox_protection(
    std::uint16_t vest, int armor_hundredths,
    int liner_hundredths) noexcept {
    const bool reinforced = vest>=410 && vest<=412;
    const bool ordinary = vest==409 || (vest>=413 && vest<=415);
    if (reinforced && liner_hundredths>=5000)
        return {true,true,true};
    if (ordinary && armor_hundredths>=5000)
        return {true,true,vest!=413};
    return {};
}

// Root 797144812481933: the terminal tank holds at most 50 units and one
// refuel transfers 25. The parent child 394018570394975 refuses a fuel
// source at or below 25 (log string 146), child 165763134045579 refuses a
// tank at or above 50 (log string 218), child 584941161199006 fills a tank
// at 25..50 to 50, and child 737398725858576 adds 25 to a lower tank.
// Sources: inventory item 462 Fuel Pack and world object 1390 var6.
// Root 146542476182690 creates GUI button 736 frame6 while PlayerBase181
// overlaps terminal 1113. Click group 622335141267763 guards the pick with
// player var21 == 0, inventory_reloader == 0, Building_mode == 0, player
// var27 == 0 and Tutor_hint_moveblock == 0.
struct SourceTerminalGuards {
    bool item_lock{};
    bool inventory_reloader{};
    bool building_mode{};
    bool player_var27{};
    bool tutor_hint_moveblock{};
    constexpr bool clear() const noexcept {
        return !item_lock && !inventory_reloader && !building_mode &&
               !player_var27 && !tutor_hint_moveblock;
    }
};
constexpr bool source_terminal_button_ready(
    unsigned marker_frame, SourceTerminalGuards guards) noexcept {
    return marker_frame==6u && guards.clear();
}

// Root 746188677236855/770067287012560: marker736 frame6,
// positive fuel and no busy flag. The two Wait continuations are
// explicit for the future Map event dispatcher.
class SourceRadiationTerminal {
public:
    enum class Phase : std::uint8_t { idle, engine_start, engine_stop };
    enum class Refuel : std::uint8_t {
        source_too_low, tank_full, filled_to_capacity, added
    };
    struct RefuelResult {
        Refuel result{Refuel::source_too_low};
        int source_debit{};
        constexpr bool accepted() const noexcept {
            return result==Refuel::filled_to_capacity || result==Refuel::added;
        }
    };
    // Change-only trailing save section. Every value is validated before
    // restore, so a corrupt file cannot move the terminal off the map.
    struct Snapshot {
        int fuel{};
        bool active{};
        bool map_fs{};
        float x{};
        Phase phase{Phase::idle};
    };
    static constexpr float start_wait_seconds=2.0f,stop_wait_seconds=1.0f;
    static constexpr int fuel_cost=5,terminal_displacement=610,marker_displacement=50;
    static constexpr int fuel_capacity=50,refuel_transfer=25;
    // Child 394018570394975 rejects source var6 < 25 before any transfer;
    // child 584941161199006 requires source var6 >= 25.
    static constexpr int minimum_refuel_source=refuel_transfer;
    static constexpr std::uint16_t object=1113,marker=736,hud=1136;
    static constexpr bool valid(const Snapshot& s) noexcept {
        return s.fuel>=0 && s.fuel<=fuel_capacity &&
               (s.phase==Phase::idle || s.phase==Phase::engine_start ||
                s.phase==Phase::engine_stop) &&
               s.x>=0.0f && s.x<=36850.0f && s.x==s.x;
    }
    constexpr bool begin(unsigned marker_frame) noexcept {
        if(marker_frame!=6 || fuel_<=0 || phase_!=Phase::idle)return false;
        phase_=Phase::engine_start;
        return true;
    }
    // Exact source refuel arithmetic. A refused action debits nothing.
    constexpr RefuelResult refuel(int source_fuel) noexcept {
        RefuelResult out{};
        if(source_fuel<refuel_transfer)return out;
        if(fuel_>=fuel_capacity){out.result=Refuel::tank_full;return out;}
        // Tank 25..<50 fills to capacity; a lower tank adds 25.
        if(fuel_>=refuel_transfer){fuel_=fuel_capacity;out.result=Refuel::filled_to_capacity;}
        else{fuel_+=refuel_transfer;out.result=Refuel::added;}
        out.source_debit=refuel_transfer;
        return out;
    }
    constexpr Snapshot snapshot(bool map_fs) const noexcept {
        return {fuel_,active_,map_fs,0.0f,phase_};
    }
    constexpr Snapshot snapshot(bool map_fs,float x) const noexcept {
        return {fuel_,active_,map_fs,x,phase_};
    }
    constexpr bool restore(const Snapshot& s) noexcept {
        if(!valid(s))return false;
        fuel_=s.fuel;active_=s.active;phase_=s.phase;
        return true;
    }
    constexpr void set_fuel(int fuel) noexcept {
        fuel_=fuel<0?0:(fuel>fuel_capacity?fuel_capacity:fuel);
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
    constexpr bool busy() const noexcept {return phase_!=Phase::idle;}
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
