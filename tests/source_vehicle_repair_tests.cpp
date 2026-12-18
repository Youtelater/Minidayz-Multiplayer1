#include "minidayz/source_vehicle_repair.hpp"
#include "minidayz/step4b_progress.hpp"

#include <cassert>
#include <cstdint>

using namespace minidayz::items;
using namespace minidayz::items::source_vehicle_repair;

int main() {
    static_assert(kBlowtorchItemId == 144);
    static_assert(kCarToolKitItemId == 59);
    static_assert(kVehicleFamilyUid == 1067ULL);
    static_assert(kVehicleObjectCount == 5);
    static_assert(kRepairLockSeconds == 5.0f);
    static_assert(is_vehicle_object(809) && is_vehicle_object(815) &&
                  is_vehicle_object(920) && is_vehicle_object(1343) &&
                  is_vehicle_object(1365));
    static_assert(!is_vehicle_object(0) && !is_vehicle_object(1067));
    static_assert(default_vehicle_max_health(809) == 800);
    static_assert(default_vehicle_max_health(815) == 550);
    static_assert(default_vehicle_max_health(920) == 800);
    static_assert(default_vehicle_max_health(1343) == 800);
    static_assert(default_vehicle_max_health(1365) == 800);
    static_assert(default_vehicle_max_health(999) == 0);

    // item_activate branch 4214737741752576: 1/4 max health per tool,
    // clamped to max, returns -1 and consumes one tool only on success.
    {
        VehicleRepairState vehicle{400, 800, false};
        const auto outcome = source_repair_vehicle(vehicle, 144, false);
        assert(outcome.result == RepairResult::repaired);
        assert(outcome.consume_tool);
        assert(vehicle.health == 600);
        const auto second = source_repair_vehicle(vehicle, 59, false);
        assert(second.result == RepairResult::repaired && second.consume_tool);
        assert(vehicle.health == 800);
        const auto full = source_repair_vehicle(vehicle, 144, false);
        assert(full.result == RepairResult::full_health);
        assert(!full.consume_tool && full.source_log == 91);
        assert(vehicle.health == 800);
    }
    {
        // Object 815 max 550: floor(550/4)=137, clamp.
        VehicleRepairState vehicle{500, 550, false};
        const auto outcome = source_repair_vehicle(vehicle, 144, false);
        assert(outcome.result == RepairResult::repaired && outcome.consume_tool);
        assert(vehicle.health == 550);
        VehicleRepairState low{1, 550, false};
        const auto from_one = source_repair_vehicle(low, 144, false);
        assert(from_one.result == RepairResult::repaired);
        assert(low.health == 1 + 137);
    }
    {
        VehicleRepairState vehicle{100, 800, false};
        const auto outcome = source_repair_vehicle(vehicle, 144, true);
        assert(outcome.result == RepairResult::in_vehicle);
        assert(!outcome.consume_tool && outcome.source_log == 90);
        assert(vehicle.health == 100);
        const auto no_vehicle = source_vehicle_repair_no_vehicle(true);
        assert(no_vehicle.result == RepairResult::in_vehicle &&
               no_vehicle.source_log == 90);
        const auto none = source_vehicle_repair_no_vehicle(false);
        assert(none.result == RepairResult::no_vehicle &&
               none.source_log == 89 && !none.consume_tool);
        const auto wrong = source_repair_vehicle(vehicle, 999, false);
        assert(wrong.result == RepairResult::none &&
               !wrong.consume_tool);
    }

    // item_activate2 branch 3890676334551161: reinforcement consumes the
    // sheet 1199, not the Blowtorch, and locks 5 seconds. Native never
    // creates 1199 var0=1, so the branch stays a verified dead helper.
    {
        VehicleRepairState vehicle{300, 800, false};
        const auto no_sheet = source_reinforce_vehicle(
            vehicle, 144, false, true, false);
        assert(!no_sheet.applied && !no_sheet.consumes_sheet);
        assert(vehicle.reinforced == false);
        const auto busy = source_reinforce_vehicle(
            vehicle, 144, false, false, true);
        assert(!busy.applied && busy.player_busy &&
               busy.source_log == 206);
        const auto applied = source_reinforce_vehicle(
            vehicle, 144, false, true, true);
        assert(applied.applied && applied.consumes_sheet);
        assert(!applied.consumes_blowtorch);
        assert(applied.lock_seconds == 5.0f);
        assert(vehicle.reinforced);
        const auto again = source_reinforce_vehicle(
            vehicle, 144, false, true, true);
        assert(!again.applied && again.already_reinforced &&
               again.source_log == 203);
        VehicleRepairState kit{100, 800, false};
        const auto wrong_tool = source_reinforce_vehicle(
            kit, 59, false, true, true);
        assert(!wrong_tool.applied && !kit.reinforced);
    }

    // Bounded persisted vehicle store keyed by placement runtime_uid.
    {
        VehicleRepairStore store{};
        assert(valid_store(store));
        auto* first = find_or_add_vehicle_slot(store, 77, 809);
        assert(first && first->runtime_uid == 77 &&
               first->state.health == 800 &&
               first->state.max_health == 800);
        first->state.health = 400;
        const auto outcome = source_repair_vehicle(first->state, 144, false);
        assert(outcome.result == RepairResult::repaired &&
               first->state.health == 600);
        auto* second = find_or_add_vehicle_slot(store, 78, 815);
        assert(second && second->state.max_health == 550);
        assert(find_or_add_vehicle_slot(store, 77, 809) == first);
        assert(find_vehicle_slot(store, 77)->state.health == 600);
        assert(find_vehicle_slot(store, 999) == nullptr);
        assert(find_or_add_vehicle_slot(store, 79, 1234) == nullptr);
        for (std::uint64_t uid = 100; uid < 106; ++uid)
            assert(find_or_add_vehicle_slot(
                       store, uid, 809) != nullptr);
        assert(store.count == 8);
        assert(find_or_add_vehicle_slot(store, 200, 809) == nullptr);
        assert(valid_store(store));
        store.slots[0].state.health = 900;
        assert(!valid_store(store));
    }

    // Step 4B progress sidecar: Questbox_crack karma and mask 133..136.
    {
        static_assert(source_protective_case_mask_code(132) == 0);
        static_assert(source_protective_case_mask_code(133) == 133);
        static_assert(source_protective_case_mask_code(136) == 136);
        static_assert(source_protective_case_mask_code(137) == 0);
        Step4bProgressSnapshot progress{};
        assert(valid_step4b_progress(progress));
        assert(!progress_has_state(progress));
        auto outcome = apply_protective_case_karma(progress, 0, 133);
        assert(outcome.applies && outcome.delta == -10);
        assert(progress.karma_points == -10 && progress.q_status == 0);
        outcome = apply_protective_case_karma(progress, 0, 136);
        assert(outcome.applies && outcome.delta == 0);
        assert(progress.karma_points == -10);
        outcome = apply_protective_case_karma(progress, 0, 0);
        assert(outcome.applies && outcome.delta == -10);
        assert(progress.karma_points == -20);
        outcome = apply_protective_case_karma(progress, 3, 136);
        assert(outcome.applies && outcome.sets_q_status &&
               outcome.q_status == 2 && outcome.delta == 0);
        assert(progress.q_status == 2);
        outcome = apply_protective_case_karma(progress, 3, 134);
        assert(outcome.applies && outcome.delta == -20);
        assert(progress.karma_points == -40 && progress.q_status == 2);
        outcome = apply_protective_case_karma(progress, 1, 133);
        assert(!outcome.applies);
        assert(progress.karma_points == -40 && progress.q_status == 2);
        assert(progress_has_state(progress));
        assert(valid_step4b_progress(progress));
        progress.karma_points = 2000000;
        assert(!valid_step4b_progress(progress));
        progress.karma_points = 0;
        progress.q_status = 4;
        assert(!valid_step4b_progress(progress));
    }
    return 0;
}
