#pragma once

#include "minidayz/inventory.hpp"

#include <cstdint>

namespace minidayz::items {

// Original Map Notes 113 branch UID 845025823057917 (actions UID
// 371672079964962) and Radio 75 branch UID 313155155494256 with function
// Radio_scan UID 366744068234562.
//
// Source evidence:
// - Map Notes sets boolean variables 1067.var6, 621.var0, 785.var0,
//   344.var2, 434.var3 and 519.var0 to true; sets secret_location_revealed=1;
//   spawns object 689 on object 629's layer at imagepoint 1 and sets frame 4;
//   sets New_game_minimap_tip=0 and Pad_last_tab=4. Its child condition
//   CurrentLevel >= 4 (opcode 5 is >=) sets 1113.var0=1. The branch has no
//   189:272 return action, so the item_activate caller uses default return 0.
// - Radio 75 uses its item activation value as charge. Positive charge above
//   10 scans and returns charge-10. Charge 1..10 scans, returns the source
//   string "zero", then calls Check_space_inventory(-1,22,-1) to add a 9V
//   Battery with its default condition. Charge 0 logs code 83 and returns
//   "zero" without scanning. Negative charge also attempts to add a 9V
//   Battery, logs code 83 and returns "zero".
// - Radio_scan resets local smth_found=0. It checks distance from player to
//   object 344 <= 5000, then object 434 <= 5000, then checks object 434 again
//   for the object-785 reveal (original source copy error: it never queries
//   object 785). Object-344/434 hits spawn marker 689 on object 629's layer at
//   imagepoint 1 with frame 4, set New_game_minimap_tip=0, play radio_noise
//   and set smth_found=1. The 785 reveal branch does the same except it does
//   not spawn a marker. A final smth_found==1 branch logs code 85 and plays
//   radio_noise; its Else branch logs code 84 and plays radio_noise.
// - Map generation event UID 136733379912713 runs when global map_dao != 0,
//   restores the same reveal flags, secret_location_revealed=1 and 519.var0=1,
//   sets 1113.var0=1, then clears map_dao=0. It does not spawn a pin or write
//   New_game_minimap_tip or Pad_last_tab.

inline constexpr std::uint16_t kSourceMapNotesItemId = 113;
inline constexpr std::uint16_t kSourceRadioItemId = 75;
inline constexpr std::uint16_t kSourceBatteryItemId = 22;
inline constexpr std::uint64_t kSourceMapNotesBranchUid = 845025823057917ULL;
inline constexpr std::uint64_t kSourceMapNotesActionsUid = 371672079964962ULL;
inline constexpr std::uint64_t kSourceMapNotesLevelChildUid = 891016014652532ULL;
inline constexpr std::uint64_t kSourceRadioBranchUid = 313155155494256ULL;
inline constexpr std::uint64_t kSourceRadioScanFunctionUid = 366744068234562ULL;
inline constexpr std::uint64_t kSourceMapRevealGenerationUid = 136733379912713ULL;
inline constexpr float kSourceRadioScanRange = 5000.0f;
inline constexpr std::uint8_t kSourceRadioScanCost = 10;
inline constexpr std::uint8_t kSourceMapNotesPadTab = 4;
inline constexpr std::uint8_t kSourceMapNotesPinFrame = 4;
inline constexpr std::uint8_t kSourceMapNotesLevelThreshold = 4;
inline constexpr std::uint16_t kSourceMapPinHolderObject = 629;
inline constexpr std::uint16_t kSourceMapPinObject = 689;
inline constexpr std::uint8_t kSourceMapPinImagePoint = 1;

inline constexpr std::uint16_t kSourceCrashMarker344Object = 344;
inline constexpr std::uint16_t kSourceCrashMarker434Object = 434;
inline constexpr std::uint16_t kSourceBunker785Object = 785;

struct MapRevealState {
    bool marker_1067_var6{};
    bool marker_621_var0{};
    bool marker_785_var0{};
    bool marker_344_var2{};
    bool marker_434_var3{};
    bool secret_location_revealed{};
    bool minimap_tile_519_var0{};
    bool terminal_1113_var0{};
    bool pin_689_spawned{};
    std::uint8_t pin_689_frame{};
    std::uint8_t new_game_minimap_tip{1};
    std::uint8_t pad_last_tab{};
    std::uint8_t smth_found{};
};

struct MapNotesOutcome {
    bool consumed{true};       // item_activate caller removes selected item 113
    bool pin_spawned{true};    // spawn object 689 at source imagepoint 1
    std::uint8_t pin_frame{kSourceMapNotesPinFrame};
    bool set_terminal_1113{};
};

constexpr MapNotesOutcome apply_source_map_notes(
    MapRevealState& state, int current_level) noexcept {
    state.marker_1067_var6 = true;
    state.marker_621_var0 = true;
    state.marker_785_var0 = true;
    state.marker_344_var2 = true;
    state.marker_434_var3 = true;
    state.secret_location_revealed = true;
    state.pin_689_spawned = true;
    state.pin_689_frame = kSourceMapNotesPinFrame;
    state.new_game_minimap_tip = 0;
    state.pad_last_tab = kSourceMapNotesPadTab;
    state.minimap_tile_519_var0 = true;
    MapNotesOutcome outcome{};
    if (current_level >= static_cast<int>(kSourceMapNotesLevelThreshold)) {
        state.terminal_1113_var0 = true;
        outcome.set_terminal_1113 = true;
    }
    return outcome;
}

// Original Map generation event 136733379912713: condition map_dao != 0.
// Returns true when the event ran and cleared map_dao. The caller owns the
// map_dao global and must clear it when this returns true.
constexpr bool apply_source_map_generation_reveal(
    MapRevealState& state, bool map_dao_nonzero) noexcept {
    if (!map_dao_nonzero) return false;
    state.marker_1067_var6 = true;
    state.marker_621_var0 = true;
    state.marker_785_var0 = true;
    state.marker_344_var2 = true;
    state.marker_434_var3 = true;
    state.secret_location_revealed = true;
    state.minimap_tile_519_var0 = true;
    state.terminal_1113_var0 = true;
    return true;
}

// Query callback into the existing active world markers/POIs. The callback
// receives an original object ID and the source 5000-pixel range. Do not use
// fabricated marker coordinates; return whether an active instance of that
// object is within the player distance guard.
struct RadioMarkerQuery {
    const void* context{};
    bool (*in_range)(const void*, std::uint16_t object_id,
                     float range) noexcept {};
    constexpr bool has(std::uint16_t object_id, float range) const noexcept {
        return in_range && in_range(context, object_id, range);
    }
};

struct RadioScanOutcome {
    bool found{};
    bool log_85{};
    bool log_84{};
    bool marker_344_var2{};
    bool marker_434_var3{};
    bool marker_785_var0{};
    bool new_game_minimap_tip_cleared{};
    std::uint8_t pins_spawned{};
    std::uint8_t pin_frame{};
    std::uint8_t radio_noise_plays{};
    std::uint8_t smth_found{};
};

inline RadioScanOutcome source_radio_scan(
    MapRevealState& state, const RadioMarkerQuery& query) {
    RadioScanOutcome outcome{};
    state.smth_found = 0;

    const bool near_344 = query.has(
        kSourceCrashMarker344Object, kSourceRadioScanRange);
    if (near_344) {
        ++outcome.pins_spawned;
        outcome.pin_frame = kSourceMapNotesPinFrame;
        state.pin_689_spawned = true;
        state.pin_689_frame = kSourceMapNotesPinFrame;
        state.new_game_minimap_tip = 0;
        outcome.new_game_minimap_tip_cleared = true;
        ++outcome.radio_noise_plays;
        state.smth_found = 1;
        state.marker_344_var2 = true;
        outcome.marker_344_var2 = true;
    }

    const bool near_434 = query.has(
        kSourceCrashMarker434Object, kSourceRadioScanRange);
    if (near_434) {
        ++outcome.pins_spawned;
        outcome.pin_frame = kSourceMapNotesPinFrame;
        state.pin_689_spawned = true;
        state.pin_689_frame = kSourceMapNotesPinFrame;
        state.new_game_minimap_tip = 0;
        outcome.new_game_minimap_tip_cleared = true;
        ++outcome.radio_noise_plays;
        state.smth_found = 1;
        state.marker_434_var3 = true;
        outcome.marker_434_var3 = true;
    }

    // Original source third branch repeats the object 434 distance check and
    // writes marker 785.var0, but never checks object 785 itself.
    if (near_434) {
        state.marker_785_var0 = true;
        outcome.marker_785_var0 = true;
        state.new_game_minimap_tip = 0;
        outcome.new_game_minimap_tip_cleared = true;
        ++outcome.radio_noise_plays;
        state.smth_found = 1;
    }

    outcome.found = state.smth_found == 1;
    if (outcome.found) {
        outcome.log_85 = true;
    } else {
        outcome.log_84 = true;
    }
    state.smth_found = outcome.found ? 1 : 0;
    outcome.smth_found = state.smth_found;
    ++outcome.radio_noise_plays;
    return outcome;
}

struct RadioUseOutcome {
    bool scanned{};
    RadioScanOutcome scan{};
    bool returned_value_numeric{};
    std::uint16_t returned_value{};
    bool returned_string_zero{};
    bool battery_add_attempted{};
    bool battery_added{};
    bool no_charge_log_83{};
    std::uint8_t radio_noise_plays{};
};

// Exact branch UID 313155155494256 behavior. The activation value is the
// Radio charge (original box creates a Radio with value 100). The source
// return value controls the caller's slot update; numeric 0 and "zero" both
// cause removal there. inventory may be null for pure state tests; when it is
// supplied, the source Check_space_inventory(-1,22,-1) warning is modeled as
// adding one item 22 with the native source default condition (100). A full
// inventory failure is ignored, matching the source.
inline RadioUseOutcome source_radio_use(
    int activation_value, MapRevealState& reveal,
    const RadioMarkerQuery& query, InventorySystem* inventory = nullptr) {
    RadioUseOutcome outcome{};
    if (activation_value > 0) {
        outcome.scanned = true;
        outcome.scan = source_radio_scan(reveal, query);
        outcome.radio_noise_plays = outcome.scan.radio_noise_plays;
        if (activation_value <= kSourceRadioScanCost) {
            outcome.returned_string_zero = true;
            outcome.returned_value = 0;
            outcome.battery_add_attempted = true;
            outcome.battery_added = inventory &&
                inventory->add(kSourceBatteryItemId, 1);
        } else {
            const int remaining = activation_value - kSourceRadioScanCost;
            outcome.returned_value_numeric = true;
            if (remaining > 0) {
                outcome.returned_value =
                    static_cast<std::uint16_t>(remaining);
            } else {
                outcome.returned_string_zero = true;
            }
        }
        return outcome;
    }
    if (activation_value == 0) {
        outcome.no_charge_log_83 = true;
        outcome.returned_string_zero = true;
        return outcome;
    }
    // activation_value < 0
    outcome.battery_add_attempted = true;
    outcome.battery_added = inventory &&
        inventory->add(kSourceBatteryItemId, 1);
    outcome.no_charge_log_83 = true;
    outcome.returned_string_zero = true;
    return outcome;
}

} // namespace minidayz::items
