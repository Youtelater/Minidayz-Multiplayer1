#include "minidayz/source_terminal_visuals.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

using namespace minidayz::stage1;

void test_frame_guards() {
    check(terminal_frame_guard(TerminalDirection::enter) == 0u, "enter reads frame 0");
    check(terminal_frame_guard(TerminalDirection::leave) == 1u, "leave reads frame 1");
    check(terminal_frame_after(TerminalDirection::enter) == 1u, "enter writes frame 1");
    check(terminal_frame_after(TerminalDirection::leave) == 0u, "leave writes frame 0");
    check(terminal_map_fs_after(TerminalDirection::enter), "enter sets map_fs");
    check(!terminal_map_fs_after(TerminalDirection::leave), "leave clears map_fs");
    check(terminal_x_delta(TerminalDirection::enter) == 610, "enter moves terminal +610");
    check(terminal_x_delta(TerminalDirection::leave) == -610, "leave moves terminal -610");
    check(std::strcmp(terminal_message(TerminalDirection::enter), "fs_byt_2") == 0,
          "enter message");
    check(std::strcmp(terminal_message(TerminalDirection::leave), "fs_byt_1") == 0,
          "leave message");
    check(std::fabs(terminal_visual_duration_seconds() - 3.0f) < 1e-6f,
          "transition lasts 2 s + 1 s");
}

void test_restore_tables() {
    check(kTerminalAnimationRestores.size() == 6, "six animation restores");
    const std::uint16_t expected[6] = {336, 340, 199, 308, 608, 609};
    for (std::size_t i = 0; i < kTerminalAnimationRestores.size(); ++i) {
        const auto& row = kTerminalAnimationRestores[i];
        check(row.object == expected[i], "animation restore object order");
        check(std::strcmp(row.animation, "Default") == 0, "animation name Default");
        check(row.from_beginning, "source sets from-beginning 1");
    }
    check(kTerminalAnimationRestores[2].animation_exists == false,
          "t199 has no Default animation");
    check(kTerminalAnimationRestores[3].animation_exists == false,
          "t308 has no Default animation");
    check(kTerminalAnimationRestores[0].animation_exists, "t336 has Default");
    check(kTerminalAnimationRestores[1].animation_exists, "t340 has Default");
    check(kTerminalAnimationRestores[4].animation_exists, "t608 has Default");
    check(kTerminalAnimationRestores[5].animation_exists, "t609 has Default");

    check(kTerminalScaleRestores.size() == 4, "four scale restores");
    const std::uint16_t scale_expected[4] = {1062, 716, 934, 849};
    for (std::size_t i = 0; i < kTerminalScaleRestores.size(); ++i) {
        check(kTerminalScaleRestores[i].object == scale_expected[i], "scale object order");
        check(std::fabs(kTerminalScaleRestores[i].scale - 1.0f) < 1e-6f,
              "scale restore value 1");
    }
    check(kTerminalReturnDestroyedObject == 1341, "radiation buff icon destroyed");
    check(TerminalFrameSixExtras::minimap_overlap_object == 1098,
          "minimap hide branch overlap object");
    check(TerminalFrameSixExtras::minimap_hide_destroyed_object == 797,
          "minimap hide branch destroyed object");
    check(std::fabs(TerminalFrameSixExtras::radiation_actor_scale - 1.2f) < 1e-6f,
          "radiation actor scale 1.2");
    check(TerminalFrameSixExtras::radiation_actor_value == 22,
          "radiation buff spawn variable value 22");
    check(std::strcmp(TerminalFrameSixExtras::radiation_building_animation, "fushe") == 0,
          "radiation building animation");
    check(std::strcmp(TerminalFrameSixExtras::radiation_buff_animation, "fs_buff") == 0,
          "radiation buff bar animation");
}

void test_enter_steps() {
    std::size_t count = 0;
    const auto* steps = terminal_visual_steps(TerminalDirection::enter, count);
    check(count == 13, "enter step count");
    check(steps[0].action == TerminalVisualAction::set_busy && steps[0].value == 1,
          "enter sets busy first");
    check(steps[1].action == TerminalVisualAction::engine_start &&
          std::strcmp(steps[1].text, "car_engine_start_uaz") == 0 &&
          steps[1].object == 181, "enter engine start cue on player 181");
    check(steps[2].action == TerminalVisualAction::wait, "enter first wait");
    check(steps[3].action == TerminalVisualAction::minimap_opacity &&
          steps[3].object == 519 && steps[3].value == 100, "enter minimap opacity 100");
    check(steps[4].action == TerminalVisualAction::subtract_fuel && steps[4].value == 5,
          "enter subtracts 5 fuel");
    check(steps[5].action == TerminalVisualAction::set_map_fs && steps[5].value == 1,
          "enter sets map_fs");
    check(steps[6].action == TerminalVisualAction::log_message &&
          std::strcmp(steps[6].text, "fs_byt_2") == 0, "enter log fs_byt_2");
    check(steps[7].action == TerminalVisualAction::shift_terminal_x && steps[7].value == 610,
          "enter terminal +610");
    check(steps[8].action == TerminalVisualAction::set_terminal_frame && steps[8].value == 1,
          "enter frame 1 after the move");
    check(steps[9].action == TerminalVisualAction::wait, "enter second wait");
    check(steps[10].action == TerminalVisualAction::place_player_at_terminal &&
          steps[10].value == 50, "enter player at terminal + 50");
    check(steps[11].action == TerminalVisualAction::engine_stop &&
          std::strcmp(steps[11].text, "car_engine_stop_uaz") == 0 &&
          steps[11].object == 1113, "enter engine stop cue on terminal");
    check(steps[12].action == TerminalVisualAction::set_busy && steps[12].value == 0,
          "enter clears busy last");
    for (std::size_t i = 0; i < count; ++i) check(steps[i].at_seconds >= 0.0f, "enter times");
    check(steps[0].at_seconds == 0.0f && steps[3].at_seconds == 2.0f &&
          steps[10].at_seconds == 3.0f, "enter source wait boundaries");
}

void test_leave_steps() {
    std::size_t count = 0;
    const auto* steps = terminal_visual_steps(TerminalDirection::leave, count);
    check(count == 24, "leave step count");
    check(steps[0].action == TerminalVisualAction::set_busy && steps[0].value == 1,
          "leave sets busy first");
    check(steps[3].action == TerminalVisualAction::minimap_opacity && steps[3].value == 100,
          "leave minimap opacity 100");
    check(steps[4].action == TerminalVisualAction::subtract_fuel && steps[4].value == 5,
          "leave subtracts 5 fuel");
    check(steps[5].action == TerminalVisualAction::set_map_fs && steps[5].value == 0,
          "leave clears map_fs");
    for (std::size_t i = 6; i < 12; ++i) {
        check(steps[i].action == TerminalVisualAction::restore_animation,
              "leave animation restore block");
        check(steps[i].object == kTerminalAnimationRestores[i - 6].object,
              "leave animation order");
        check(std::strcmp(steps[i].text, "Default") == 0, "leave animation name");
    }
    for (std::size_t i = 12; i < 16; ++i) {
        check(steps[i].action == TerminalVisualAction::restore_scale,
              "leave scale restore block");
        check(steps[i].object == kTerminalScaleRestores[i - 12].object,
              "leave scale order");
        check(steps[i].value == 1, "leave scale value 1");
    }
    check(steps[16].action == TerminalVisualAction::log_message &&
          std::strcmp(steps[16].text, "fs_byt_1") == 0, "leave log fs_byt_1");
    check(steps[17].action == TerminalVisualAction::destroy_object &&
          steps[17].object == 1341, "leave destroys 1341");
    check(steps[18].action == TerminalVisualAction::shift_terminal_x &&
          steps[18].value == -610, "leave terminal -610");
    check(steps[19].action == TerminalVisualAction::set_terminal_frame &&
          steps[19].value == 0, "leave frame 0 after the move");
    check(steps[20].action == TerminalVisualAction::wait, "leave second wait");
    check(steps[21].action == TerminalVisualAction::place_player_at_terminal &&
          steps[21].value == 50, "leave player at terminal + 50");
    check(steps[22].action == TerminalVisualAction::engine_stop &&
          steps[22].object == 1113, "leave engine stop on terminal");
    check(steps[23].action == TerminalVisualAction::set_busy && steps[23].value == 0,
          "leave clears busy last");
    check(steps[3].at_seconds == 2.0f && steps[21].at_seconds == 3.0f,
          "leave source wait boundaries");
}

void test_button_and_player_math() {
    const TerminalButtonArtwork button{};
    check(TerminalButtonArtwork::object == 736, "button object 736");
    check(TerminalButtonArtwork::frame == 6u, "button frame 6");
    check(std::strcmp(TerminalButtonArtwork::animation, "Default") == 0, "button animation");
    check(std::strcmp(TerminalButtonArtwork::layer, "GUI_controls") == 0, "button layer");
    check(std::strcmp(TerminalButtonArtwork::image, "gui_btn_talk-sheet0.png") == 0,
          "button atlas page");
    check(TerminalButtonArtwork::atlas_x == 53 && TerminalButtonArtwork::atlas_y == 1 &&
          TerminalButtonArtwork::width == 50 && TerminalButtonArtwork::height == 50,
          "button atlas rectangle (frame 6 equals frame 1)");
    check(TerminalButtonArtwork::anchor_object == 512 &&
          TerminalButtonArtwork::anchor_offset_x == -100 &&
          TerminalButtonArtwork::anchor_offset_y == 0, "button creation offset");
    check(std::fabs(button.x() - 924.0f) < 1e-6f && std::fabs(button.y() - 374.0f) < 1e-6f,
          "button source position");
    check(std::fabs(button.left() - 874.0f) < 1e-6f &&
          std::fabs(button.top() - 344.0f) < 1e-6f, "button drawing origin");

    check(std::fabs(terminal_player_x(1113.0f) - 1163.0f) < 1e-6f,
          "player x = terminal x + 50");
    check(std::fabs(terminal_player_x(-352.0f) - (-302.0f)) < 1e-6f,
          "player x uses terminal position, not player delta");
    check(TerminalVisualValues::fuel_cost == 5, "fuel cost 5");
    check(TerminalVisualValues::minimap_opacity == 100, "minimap opacity 100");
}

} // namespace

int main() {
    test_frame_guards();
    test_restore_tables();
    test_enter_steps();
    test_leave_steps();
    test_button_and_player_math();
    if (failures) {
        std::printf("%d terminal visual check(s) failed\n", failures);
        return 1;
    }
    std::printf("PASS original radiation terminal visuals\n");
    return 0;
}
