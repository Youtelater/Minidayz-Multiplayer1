#include "minidayz/source_map_reveal_items.hpp"

#include <cassert>
#include <cstdint>

using namespace minidayz::items;

namespace {

struct QueryState {
    bool near_344{};
    bool near_434{};
    bool near_785{};
    int calls{};
    bool saw_344{};
    bool saw_434{};
    bool saw_785{};
    float last_range{};
};

bool query_callback(const void* context, std::uint16_t object_id,
                    float range) noexcept {
    auto& state = *static_cast<QueryState*>(const_cast<void*>(context));
    ++state.calls;
    state.last_range = range;
    if (object_id == kSourceCrashMarker344Object) {
        state.saw_344 = true;
        return state.near_344;
    }
    if (object_id == kSourceCrashMarker434Object) {
        state.saw_434 = true;
        return state.near_434;
    }
    if (object_id == kSourceBunker785Object) {
        state.saw_785 = true;
        return state.near_785;
    }
    return false;
}

RadioMarkerQuery make_query(const QueryState& state) {
    return {&state, query_callback};
}

} // namespace

int main() {
    // Map Notes 113: exact source object flags, pin frame and UI globals.
    {
        MapRevealState state{};
        state.new_game_minimap_tip = 1;
        const auto outcome = apply_source_map_notes(state, 3);
        assert(outcome.consumed);
        assert(outcome.pin_spawned);
        assert(outcome.pin_frame == 4);
        assert(!outcome.set_terminal_1113);
        assert(state.marker_1067_var6);
        assert(state.marker_621_var0);
        assert(state.marker_785_var0);
        assert(state.marker_344_var2);
        assert(state.marker_434_var3);
        assert(state.secret_location_revealed);
        assert(state.pin_689_spawned && state.pin_689_frame == 4);
        assert(state.new_game_minimap_tip == 0);
        assert(state.pad_last_tab == 4);
        assert(state.minimap_tile_519_var0);
        assert(!state.terminal_1113_var0);
    }
    // CurrentLevel >= 4 child sets object 1113 variable 0 true.
    {
        MapRevealState state{};
        const auto level4 = apply_source_map_notes(state, 4);
        assert(level4.set_terminal_1113 && state.terminal_1113_var0);
        MapRevealState higher{};
        const auto level5 = apply_source_map_notes(higher, 5);
        assert(level5.set_terminal_1113 && higher.terminal_1113_var0);
    }
    // Persistent reveal event 136733379912713 restores flags only when
    // map_dao != 0, sets 1113.var0, and leaves pin/tip/pad-tab untouched.
    {
        MapRevealState state{};
        state.new_game_minimap_tip = 1;
        state.pad_last_tab = 2;
        state.pin_689_spawned = false;
        assert(!apply_source_map_generation_reveal(state, false));
        assert(!state.secret_location_revealed);
        assert(!state.terminal_1113_var0);
        assert(apply_source_map_generation_reveal(state, true));
        assert(state.marker_1067_var6 && state.marker_621_var0 &&
               state.marker_785_var0 && state.marker_344_var2 &&
               state.marker_434_var3);
        assert(state.secret_location_revealed);
        assert(state.minimap_tile_519_var0);
        assert(state.terminal_1113_var0);
        assert(!state.pin_689_spawned && state.pin_689_frame == 0);
        assert(state.new_game_minimap_tip == 1);
        assert(state.pad_last_tab == 2);
    }

    // Radio_scan with no markers in range: log84, one noise, no pin, tip held.
    {
        MapRevealState state{};
        state.new_game_minimap_tip = 1;
        QueryState query{};
        const auto out = source_radio_scan(state, make_query(query));
        assert(!out.found && out.log_84 && !out.log_85);
        assert(!out.marker_344_var2 && !out.marker_434_var3 &&
               !out.marker_785_var0);
        assert(out.pins_spawned == 0 && out.pin_frame == 0);
        assert(!out.new_game_minimap_tip_cleared &&
               state.new_game_minimap_tip == 1);
        assert(out.radio_noise_plays == 1);
        assert(out.smth_found == 0 && state.smth_found == 0);
        assert(query.calls == 3 && query.saw_344 && query.saw_434 &&
               query.saw_785);
        assert(query.last_range == 5000.0f);
        assert(!state.pin_689_spawned);
    }
    // Only object 344 near: one pin, 344 revealed, two noises (branch+final).
    {
        MapRevealState state{};
        QueryState query{};
        query.near_344 = true;
        const auto out = source_radio_scan(state, make_query(query));
        assert(out.found && out.log_85 && !out.log_84);
        assert(out.marker_344_var2 && !out.marker_434_var3 &&
               !out.marker_785_var0);
        assert(out.pins_spawned == 1 && out.pin_frame == 4);
        assert(state.pin_689_spawned && state.pin_689_frame == 4);
        assert(out.new_game_minimap_tip_cleared &&
               state.new_game_minimap_tip == 0);
        assert(out.radio_noise_plays == 2);
        assert(out.smth_found == 1 && state.smth_found == 1);
        assert(query.calls == 3 && query.saw_344 && query.saw_434 &&
               query.saw_785);
    }
    // Unity 3.0.2: only object 434 near runs only the 434 branch. One pin,
    // two noises (branch+final), and marker 785 stays false.
    {
        MapRevealState state{};
        QueryState query{};
        query.near_434 = true;
        const auto out = source_radio_scan(state, make_query(query));
        assert(out.found && out.log_85 && !out.log_84);
        assert(!out.marker_344_var2 && out.marker_434_var3 &&
               !out.marker_785_var0);
        assert(out.pins_spawned == 1 && out.pin_frame == 4);
        assert(out.new_game_minimap_tip_cleared &&
               state.new_game_minimap_tip == 0);
        assert(out.radio_noise_plays == 2);
        assert(out.smth_found == 1);
        assert(query.calls == 3 && query.saw_785);
    }
    // Unity 3.0.2: only object 785 near reveals 785 with no pin and two noises.
    {
        MapRevealState state{};
        QueryState query{};
        query.near_785 = true;
        const auto out = source_radio_scan(state, make_query(query));
        assert(out.found && out.log_85 && !out.log_84);
        assert(!out.marker_344_var2 && !out.marker_434_var3 &&
               out.marker_785_var0);
        assert(out.pins_spawned == 0 && out.pin_frame == 0);
        assert(out.new_game_minimap_tip_cleared &&
               state.new_game_minimap_tip == 0);
        assert(out.radio_noise_plays == 2);
        assert(out.smth_found == 1 && state.marker_785_var0);
        assert(query.calls == 3 && query.saw_785);
    }
    // 344 and 434 near, 785 far: two pins, two reveal flags, three noises.
    {
        MapRevealState state{};
        QueryState query{};
        query.near_344 = true;
        query.near_434 = true;
        const auto out = source_radio_scan(state, make_query(query));
        assert(out.found && out.log_85 && !out.log_84);
        assert(out.marker_344_var2 && out.marker_434_var3 &&
               !out.marker_785_var0);
        assert(out.pins_spawned == 2 && out.pin_frame == 4);
        assert(out.radio_noise_plays == 3);
        assert(state.marker_344_var2 && state.marker_434_var3 &&
               !state.marker_785_var0);
    }
    // All three near: two pins, all reveal flags, four noises.
    {
        MapRevealState state{};
        QueryState query{};
        query.near_344 = true;
        query.near_434 = true;
        query.near_785 = true;
        const auto out = source_radio_scan(state, make_query(query));
        assert(out.found && out.log_85 && !out.log_84);
        assert(out.marker_344_var2 && out.marker_434_var3 &&
               out.marker_785_var0);
        assert(out.pins_spawned == 2 && out.pin_frame == 4);
        assert(out.radio_noise_plays == 4);
        assert(state.marker_344_var2 && state.marker_434_var3 &&
               state.marker_785_var0);
    }

    // Radio 75 charge > 10: scan, return charge-10, never add battery.
    {
        MapRevealState reveal{};
        QueryState query{};
        InventorySystem inventory;
        const auto out = source_radio_use(100, reveal, make_query(query),
                                          &inventory);
        assert(out.scanned && out.scan.found == false);
        assert(out.scan.radio_noise_plays == 1);
        assert(out.radio_noise_plays == 1);
        assert(out.returned_value_numeric &&
               out.returned_value == 90 && !out.returned_string_zero);
        assert(!out.battery_add_attempted && !out.battery_added);
        assert(!out.no_charge_log_83);
        assert(inventory.count(kSourceBatteryItemId) == 0);
    }
    {
        MapRevealState reveal{};
        QueryState query{};
        InventorySystem inventory;
        const auto out = source_radio_use(20, reveal, make_query(query),
                                          &inventory);
        assert(out.scanned);
        assert(out.returned_value_numeric && out.returned_value == 10);
        assert(!out.battery_add_attempted && !out.battery_added);
    }
    // Charge 1..10: scan, return source string "zero", then add battery 22
    // with the native source default condition (100). Failure is ignored.
    {
        MapRevealState reveal{};
        QueryState query{};
        query.near_344 = true;
        InventorySystem inventory;
        const auto out = source_radio_use(10, reveal, make_query(query),
                                          &inventory);
        assert(out.scanned && out.scan.found && out.scan.log_85);
        assert(out.returned_string_zero && !out.returned_value_numeric &&
               out.returned_value == 0);
        assert(out.battery_add_attempted && out.battery_added);
        assert(inventory.count(kSourceBatteryItemId) == 1);
        const auto* slot = inventory.slot(0);
        assert(slot && slot->item_id == kSourceBatteryItemId &&
               slot->condition == 100);
        assert(!out.no_charge_log_83);
    }
    {
        MapRevealState reveal{};
        QueryState query{};
        InventorySystem inventory;
        const auto out = source_radio_use(1, reveal, make_query(query),
                                          &inventory);
        assert(out.scanned && out.returned_string_zero);
        assert(out.battery_add_attempted && out.battery_added);
        assert(inventory.count(kSourceBatteryItemId) == 1);
    }
    // Full inventory: source Check_space_inventory warning fails silently;
    // scan, return zero and battery_add_attempted stay true, added false.
    {
        MapRevealState reveal{};
        QueryState query{};
        InventorySystem inventory;
        for (std::uint16_t id = 1;
             inventory.occupied_slots() < inventory.capacity() && id < 1000;
             ++id) {
            if (id == kSourceBatteryItemId || !source_item_exists(id)) continue;
            (void)inventory.add(id, 1);
        }
        assert(inventory.occupied_slots() == inventory.capacity());
        const auto out = source_radio_use(10, reveal, make_query(query),
                                          &inventory);
        assert(out.scanned && out.returned_string_zero);
        assert(out.battery_add_attempted && !out.battery_added);
        assert(inventory.count(kSourceBatteryItemId) == 0);
    }
    // Charge 0: log83, return "zero", no scan, no sound, no battery call.
    {
        MapRevealState reveal{};
        QueryState query{};
        InventorySystem inventory;
        const auto out = source_radio_use(0, reveal, make_query(query),
                                          &inventory);
        assert(!out.scanned && out.scan.radio_noise_plays == 0);
        assert(out.no_charge_log_83);
        assert(out.returned_string_zero && out.returned_value == 0);
        assert(!out.battery_add_attempted && !out.battery_added);
        assert(query.calls == 0);
        assert(inventory.count(kSourceBatteryItemId) == 0);
    }
    // Negative charge: add battery then log83 and return "zero", no scan.
    {
        MapRevealState reveal{};
        QueryState query{};
        InventorySystem inventory;
        const auto out = source_radio_use(-1, reveal, make_query(query),
                                          &inventory);
        assert(!out.scanned && out.radio_noise_plays == 0);
        assert(out.no_charge_log_83);
        assert(out.returned_string_zero && out.returned_value == 0);
        assert(out.battery_add_attempted && out.battery_added);
        assert(inventory.count(kSourceBatteryItemId) == 1);
        assert(query.calls == 0);
    }
    // Pure state path (null inventory) still reports the add attempt.
    {
        MapRevealState reveal{};
        QueryState query{};
        const auto out = source_radio_use(10, reveal, make_query(query),
                                          nullptr);
        assert(out.scanned && out.battery_add_attempted &&
               !out.battery_added);
    }

    return 0;
}
