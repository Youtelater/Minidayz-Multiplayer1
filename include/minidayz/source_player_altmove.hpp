#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>

namespace minidayz::stage1 {
// Root Game_events -> Animations, Set AltMove MaxSpeed action
// UID 156884066447061 on source PlayerBase object 193:
// 100 - instance_variable6 - instance_variable7
//     + instance_variable4 + instance_variable3
//     + instance_variable5 + instance_variable8.
// A game-input "run" toggle only selects the run_* animated poses. Source
// speed modifiers are event-driven, not an invented run/walk multiplier.
struct SourcePlayerAltMoveModifiers {
    float damage_slowdown{};  // PlayerBase var6: tank hit, wire contact
    float terrain_slowdown{}; // PlayerBase var7: original tile checks
    float energy_boost{};     // PlayerBase var4: Edrink +0 in 3.0.2 (uses sprint stamina now)
    float runner_bonus{};     // PlayerBase var3: runner perk +5/+15
    float regen_bonus{};      // PlayerBase var5: source perk_regen +10
    float equipment_bonus{};  // PlayerBase var8: source equipment events
    float adrenaline_boost{}; // PlayerBase var3: item45 perk_mf +0 (3.0.2)
    float stimulant_boost{};  // PlayerBase var3: item710 perk_ssxs +0 (3.0.2)
    float fatigue_penalty{};  // PlayerBase var3: perk_pilao==2 subtracts 10
};
// Game_events 9428524688494565 starts the named Barbwire timer on
// collision entry. Continuing overlap does not restart it.
class SourceWireSlowdown {
public:
    void update(float dt) noexcept {
        if(std::isfinite(dt) && dt>0.0f)
            remaining_=std::max(0.0f,remaining_-dt);
    }
    void contact(bool touching,bool& previously_touching) noexcept {
        if(touching && !previously_touching){remaining_=1.0f;penalty_=45.0f;}
        previously_touching=touching;
    }
    // Original tank hit starts the same named Barbwire timer.
    void tank_hit() noexcept {remaining_=2.0f;penalty_=50.0f;}
    float penalty() const noexcept {return remaining_>0.0f?penalty_:0.0f;}
private:
    float remaining_{};
    float penalty_{};
};

// Root Game_events / Player stats UID 189013257553857:
 // System Compare perk_regen > 1 (Construct comparator 4) sets
 // PlayerBase193 instance variable5 to +10. At level 1 this speed
 // boost MUST remain zero even though other regeneration effects may run.
inline float source_player_regen_speed_bonus(
    std::uint8_t source_regen_perk_level) noexcept {
    return source_regen_perk_level > 1 ? 10.0f : 0.0f;
}
// Animations: 107245267580010 / 879119688475516 / 7986168693619669
// select ground-family tile 13 OR 14, outside Tilemap418 and Sprite346.
// The sibling Else / tile6 branches reset var7; raid also resets var7.
// The caller supplies actual source overlap and tile index, not a guessed
// biome or a map section's label.
constexpr float source_player_terrain_slowdown(int ground_frame,
    bool sand_overlap,bool house_overlap,bool in_raid=false) noexcept {
    return !sand_overlap && !house_overlap && !in_raid &&
        (ground_frame==13 || ground_frame==14)?45.0f:0.0f;
}
inline float source_player_altmove_max_speed(
    const SourcePlayerAltMoveModifiers& m) noexcept {
    const float base=100.0f-m.damage_slowdown-m.terrain_slowdown+
                    m.energy_boost+m.runner_bonus+m.regen_bonus+
                    m.equipment_bonus+m.adrenaline_boost+m.stimulant_boost;
    return std::max(0.0f,base-m.fatigue_penalty);
}
} // namespace minidayz::stage1
