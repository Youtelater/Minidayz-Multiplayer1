#pragma once

#include "minidayz/source_protective_case.hpp"
#include "minidayz/source_vehicle_repair.hpp"

#include <cstdint>

namespace minidayz::items {

// Optional Step 4B progress trailer (save prefix 0x36). Kept separate from
// Step4bRuntimeSnapshot so older saves with the 0x34 trailer stay readable.
struct Step4bProgressSnapshot {
    std::int32_t karma_points{}; // global Karma() accumulator
    std::int32_t q_status{};     // global Q_status, set to 2 by task 3 case
    source_vehicle_repair::VehicleRepairStore vehicles{};
};

inline constexpr bool valid_step4b_progress(
    const Step4bProgressSnapshot& progress) noexcept {
    if (progress.karma_points < -1000000 ||
        progress.karma_points > 1000000)
        return false;
    if (progress.q_status < 0 || progress.q_status > 3) return false;
    return source_vehicle_repair::valid_store(progress.vehicles);
}

inline constexpr SourceProtectiveCaseKarma apply_protective_case_karma(
    Step4bProgressSnapshot& progress, std::int32_t q_task_id,
    std::uint16_t underlayer_item_id) noexcept {
    const auto outcome = source_protective_case_karma(
        q_task_id, source_protective_case_mask_code(underlayer_item_id));
    if (!outcome.applies) return {};
    progress.karma_points += outcome.delta;
    if (outcome.sets_q_status) progress.q_status = outcome.q_status;
    return outcome;
}

inline constexpr bool progress_has_state(
    const Step4bProgressSnapshot& progress) noexcept {
    return progress.karma_points != 0 || progress.q_status != 0 ||
           progress.vehicles.count != 0;
}

} // namespace minidayz::items
