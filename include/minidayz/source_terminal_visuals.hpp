#pragma once
#include <array>
#include <cstdint>

namespace minidayz::stage1 {

// Radiation-terminal return/transition visuals, decoded from the root
// Game_events of data.deobfuscated.js.
//
// Two source events are the whole terminal transition. Both are children of
// the frame-6 guard 770067287012560 and both run the same guard, engine cues,
// two Waits and the x moves:
//   912026894127838  terminal 1113 frame 0 -> frame 1  (enter map_fs)
//   368947078411327  terminal 1113 frame 1 -> frame 0  (return)
// Only the return branch 368947078411327 also restores the six building and
// NPC-bar animations, resets four zed scales and destroys the radiation buff
// icon 1341.
//
// Decoded Construct command ids used below:
//   41 SetGlobal, 47 SetPosition, 53 Destroy, 54 Wait, 72 SetFrame,
//   87 SubtractFromInstanceVariable, 88 SetInstanceVariable,
//   99 SetScale, 160 SetAnimation, 163 SetOpacity, 187:114 PlaySound,
//   189:69 LogMessage, -1:94 CreateObject.
//
// Source fact worth keeping: event 368947078411327 names the animation
// "Default" on objects 199 and 308, but those two objects have only the
// animations "in" and "fushe". Construct leaves the current animation
// unchanged when the named animation does not exist, so the table below
// records that case instead of inventing an animation.

enum class TerminalDirection : std::uint8_t { enter, leave };

// Source object identities. The terminal keeps its y on both transitions and
// only x changes.
struct TerminalVisualObjects {
    static constexpr std::uint16_t terminal = 1113;
    static constexpr std::uint16_t player_base = 193;
    static constexpr std::uint16_t engine_sound_target = 181;
    static constexpr std::uint16_t minimap_tile = 519;
    static constexpr std::uint16_t button = 736;
    static constexpr std::uint16_t radiation_buff_icon = 1341;
    static constexpr std::uint16_t button_anchor = 512;
};

// Source action values of events 912026894127838 / 368947078411327.
struct TerminalVisualValues {
    static constexpr float engine_start_wait_seconds = 2.0f;
    static constexpr float engine_stop_wait_seconds = 1.0f;
    static constexpr int fuel_cost = 5;
    static constexpr int terminal_shift = 610;
    // [193,47] sets player x to terminal.x + 50 AFTER the terminal moved, in
    // both directions. It is not player.x +/- 50.
    static constexpr int player_offset_from_terminal = 50;
    static constexpr int minimap_opacity = 100;
    static constexpr const char* engine_start_sound = "car_engine_start_uaz";
    static constexpr const char* engine_stop_sound = "car_engine_stop_uaz";
    static constexpr const char* enter_message = "fs_byt_2";
    static constexpr const char* leave_message = "fs_byt_1";
    static constexpr std::uint16_t busy_variable = 2;
    static constexpr std::uint16_t fuel_variable = 1;
};

// Frame guard and frame written by each branch (condition 1113:64,
// action 1113:72).
constexpr unsigned terminal_frame_guard(TerminalDirection direction) noexcept {
    return direction == TerminalDirection::enter ? 0u : 1u;
}
constexpr unsigned terminal_frame_after(TerminalDirection direction) noexcept {
    return direction == TerminalDirection::enter ? 1u : 0u;
}
constexpr bool terminal_map_fs_after(TerminalDirection direction) noexcept {
    return direction == TerminalDirection::enter;
}
constexpr int terminal_x_delta(TerminalDirection direction) noexcept {
    return direction == TerminalDirection::enter
        ? TerminalVisualValues::terminal_shift
        : -TerminalVisualValues::terminal_shift;
}
constexpr const char* terminal_message(TerminalDirection direction) noexcept {
    return direction == TerminalDirection::enter
        ? TerminalVisualValues::enter_message
        : TerminalVisualValues::leave_message;
}

// Event 368947078411327 Sprite SetAnimation("Default", from beginning = 1).
// 336 and 340 have that animation; 199 and 308 do not, so the source action
// has no effect on them.
struct TerminalAnimationRestore {
    std::uint16_t object;
    const char* animation;
    bool from_beginning;
    bool animation_exists;
};
constexpr std::array<TerminalAnimationRestore, 6> kTerminalAnimationRestores{{
    {336, "Default", true, true},
    {340, "Default", true, true},
    {199, "Default", true, false},
    {308, "Default", true, false},
    {608, "Default", true, true},
    {609, "Default", true, true},
}};

// Event 368947078411327 Sprite SetScale(1) on the four radiated-zone actors.
struct TerminalScaleRestore {
    std::uint16_t object;
    float scale;
};
constexpr std::array<TerminalScaleRestore, 4> kTerminalScaleRestores{{
    {1062, 1.0f},
    {716, 1.0f},
    {934, 1.0f},
    {849, 1.0f},
}};

// Event 368947078411327 Sprite Destroy on the radiation buff icon.
constexpr std::uint16_t kTerminalReturnDestroyedObject =
    TerminalVisualObjects::radiation_buff_icon;

// Button 736 artwork. Root event 146542476182690 creates object 736 on layer
// "GUI_controls" at (object512.x - 100, object512.y) and then sets frame 6 of
// animation "Default". Frame 6 reuses the atlas rectangle of frame 1.
struct TerminalButtonArtwork {
    static constexpr std::uint16_t object = TerminalVisualObjects::button;
    static constexpr const char* animation = "Default";
    static constexpr unsigned frame = 6u;
    static constexpr const char* layer = "GUI_controls";
    static constexpr const char* image = "gui_btn_talk-sheet0.png";
    // Atlas rectangle row/column of frame 6; frame 1 is identical.
    static constexpr int atlas_x = 53;
    static constexpr int atlas_y = 1;
    static constexpr int width = 50;
    static constexpr int height = 50;
    static constexpr float origin_x = 1.0f;
    static constexpr float origin_y = 0.6f;
    static constexpr std::uint16_t anchor_object = TerminalVisualObjects::button_anchor;
    static constexpr int anchor_offset_x = -100;
    static constexpr int anchor_offset_y = 0;
    // Anchor 512 is placed at (1024, 374) in the source GUI layout, so the
    // button centre lands at (924, 374).
    static constexpr float anchor_x = 1024.0f;
    static constexpr float anchor_y = 374.0f;
    constexpr float x() const noexcept { return anchor_x + anchor_offset_x; }
    constexpr float y() const noexcept { return anchor_y + anchor_offset_y; }
    constexpr float left() const noexcept { return x() - origin_x * width; }
    constexpr float top() const noexcept { return y() - origin_y * height; }
};

// Frame-6 group 770067287012560 has four children, not two. Besides the two
// transitions above:
//   325096497311515  terminal frame 0. Child 220459917502029 requires
//                    minimap 519 to overlap 1098, then waits 2 s, sets 435
//                    from object543 expression 119 (240 when map_fs is 0,
//                    460 otherwise), destroys 797 and sets 519 opacity 0.
//   710373637744358  two records. Its frame-1 record repeats that minimap
//                    hide path. Its other record owns 438522417000396: the
//                    same four buildings switch to animation "fushe", the
//                    four actors scale to 1.2, 1341 is destroyed, 608/609
//                    switch to "fs_buff", and 120970525948562 spawns 1341
//                    on layer "Zeds" pinned to 1062 imagepoint 0 when 1062
//                    variable 3 equals 22.
// The return branch 368947078411327 undoes that state. It does not spawn
// 1341; it only destroys it.
struct TerminalFrameSixExtras {
    static constexpr std::uint64_t frame_six_group = 770067287012560ULL;
    static constexpr std::uint64_t minimap_overlap_branch = 325096497311515ULL;
    static constexpr std::uint64_t radiation_visual_group = 710373637744358ULL;
    static constexpr std::uint64_t radiation_visual_branch = 438522417000396ULL;
    static constexpr std::uint64_t buff_spawn_branch = 120970525948562ULL;
    static constexpr std::uint16_t minimap_overlap_object = 1098;
    static constexpr std::uint16_t minimap_hide_destroyed_object = 797;
    static constexpr std::uint16_t value_object = 435;
    static constexpr std::uint16_t value_source_object = 543;
    static constexpr int map_fs_off_value = 240;
    static constexpr int map_fs_on_value = 460;
    static constexpr const char* radiation_building_animation = "fushe";
    static constexpr const char* radiation_buff_animation = "fs_buff";
    static constexpr float radiation_actor_scale = 1.2f;
    static constexpr int radiation_actor_variable = 3;
    static constexpr int radiation_actor_value = 22;
    static constexpr const char* buff_spawn_layer = "Zeds";
};

enum class TerminalVisualAction : std::uint8_t {
    set_busy,
    engine_start,
    engine_stop,
    wait,
    minimap_opacity,
    subtract_fuel,
    set_map_fs,
    restore_animation,
    restore_scale,
    log_message,
    destroy_object,
    shift_terminal_x,
    set_terminal_frame,
    place_player_at_terminal,
};

// One ordered source action. `value` holds the source number, `text` the
// source name where one exists, and `at_seconds` the time the action runs
// after the engine-start cue (source Wait boundaries).
struct TerminalVisualStep {
    TerminalVisualAction action;
    std::uint16_t object;
    int value;
    const char* text;
    float at_seconds;
};

constexpr std::array<TerminalVisualStep, 13> kTerminalEnterSteps{{
    {TerminalVisualAction::set_busy, TerminalVisualObjects::terminal, 1, nullptr, 0.0f},
    {TerminalVisualAction::engine_start, TerminalVisualObjects::engine_sound_target, 0,
     TerminalVisualValues::engine_start_sound, 0.0f},
    {TerminalVisualAction::wait, 0, 0, nullptr, 0.0f},
    {TerminalVisualAction::minimap_opacity, TerminalVisualObjects::minimap_tile,
     TerminalVisualValues::minimap_opacity, nullptr, 2.0f},
    {TerminalVisualAction::subtract_fuel, TerminalVisualObjects::terminal,
     TerminalVisualValues::fuel_cost, nullptr, 2.0f},
    {TerminalVisualAction::set_map_fs, 0, 1, "map_fs", 2.0f},
    {TerminalVisualAction::log_message, 0, 0, TerminalVisualValues::enter_message, 2.0f},
    {TerminalVisualAction::shift_terminal_x, TerminalVisualObjects::terminal,
     TerminalVisualValues::terminal_shift, nullptr, 2.0f},
    {TerminalVisualAction::set_terminal_frame, TerminalVisualObjects::terminal, 1, nullptr, 2.0f},
    {TerminalVisualAction::wait, 0, 0, nullptr, 2.0f},
    {TerminalVisualAction::place_player_at_terminal, TerminalVisualObjects::player_base,
     TerminalVisualValues::player_offset_from_terminal, nullptr, 3.0f},
    {TerminalVisualAction::engine_stop, TerminalVisualObjects::terminal, 0,
     TerminalVisualValues::engine_stop_sound, 3.0f},
    {TerminalVisualAction::set_busy, TerminalVisualObjects::terminal, 0, nullptr, 3.0f},
}};

constexpr std::array<TerminalVisualStep, 24> kTerminalLeaveSteps{{
    {TerminalVisualAction::set_busy, TerminalVisualObjects::terminal, 1, nullptr, 0.0f},
    {TerminalVisualAction::engine_start, TerminalVisualObjects::engine_sound_target, 0,
     TerminalVisualValues::engine_start_sound, 0.0f},
    {TerminalVisualAction::wait, 0, 0, nullptr, 0.0f},
    {TerminalVisualAction::minimap_opacity, TerminalVisualObjects::minimap_tile,
     TerminalVisualValues::minimap_opacity, nullptr, 2.0f},
    {TerminalVisualAction::subtract_fuel, TerminalVisualObjects::terminal,
     TerminalVisualValues::fuel_cost, nullptr, 2.0f},
    {TerminalVisualAction::set_map_fs, 0, 0, "map_fs", 2.0f},
    {TerminalVisualAction::restore_animation, 336, 0, "Default", 2.0f},
    {TerminalVisualAction::restore_animation, 340, 0, "Default", 2.0f},
    {TerminalVisualAction::restore_animation, 199, 0, "Default", 2.0f},
    {TerminalVisualAction::restore_animation, 308, 0, "Default", 2.0f},
    {TerminalVisualAction::restore_animation, 608, 0, "Default", 2.0f},
    {TerminalVisualAction::restore_animation, 609, 0, "Default", 2.0f},
    {TerminalVisualAction::restore_scale, 1062, 1, nullptr, 2.0f},
    {TerminalVisualAction::restore_scale, 716, 1, nullptr, 2.0f},
    {TerminalVisualAction::restore_scale, 934, 1, nullptr, 2.0f},
    {TerminalVisualAction::restore_scale, 849, 1, nullptr, 2.0f},
    {TerminalVisualAction::log_message, 0, 0, TerminalVisualValues::leave_message, 2.0f},
    {TerminalVisualAction::destroy_object, TerminalVisualObjects::radiation_buff_icon,
     0, nullptr, 2.0f},
    {TerminalVisualAction::shift_terminal_x, TerminalVisualObjects::terminal,
     -TerminalVisualValues::terminal_shift, nullptr, 2.0f},
    {TerminalVisualAction::set_terminal_frame, TerminalVisualObjects::terminal, 0, nullptr, 2.0f},
    {TerminalVisualAction::wait, 0, 0, nullptr, 2.0f},
    {TerminalVisualAction::place_player_at_terminal, TerminalVisualObjects::player_base,
     TerminalVisualValues::player_offset_from_terminal, nullptr, 3.0f},
    {TerminalVisualAction::engine_stop, TerminalVisualObjects::terminal, 0,
     TerminalVisualValues::engine_stop_sound, 3.0f},
    {TerminalVisualAction::set_busy, TerminalVisualObjects::terminal, 0, nullptr, 3.0f},
}};

// Total locked time of one transition: the 2 s engine start plus the 1 s
// engine stop wait.
constexpr float terminal_visual_duration_seconds() noexcept {
    return TerminalVisualValues::engine_start_wait_seconds +
           TerminalVisualValues::engine_stop_wait_seconds;
}

constexpr const TerminalVisualStep* terminal_visual_steps(
    TerminalDirection direction, std::size_t& count) noexcept {
    if (direction == TerminalDirection::enter) {
        count = kTerminalEnterSteps.size();
        return kTerminalEnterSteps.data();
    }
    count = kTerminalLeaveSteps.size();
    return kTerminalLeaveSteps.data();
}

constexpr const TerminalVisualStep& terminal_visual_step(
    TerminalDirection direction, std::size_t index) noexcept {
    return direction == TerminalDirection::enter
        ? kTerminalEnterSteps[index]
        : kTerminalLeaveSteps[index];
}

// Player x after the source SetPosition: terminal.x + 50 for both branches.
constexpr float terminal_player_x(float terminal_x_after_shift) noexcept {
    return terminal_x_after_shift +
           static_cast<float>(TerminalVisualValues::player_offset_from_terminal);
}

} // namespace minidayz::stage1
