#pragma once

#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Original root item_activate branch 4214737741752576:
//   Select item 144 (Blowtorch) or item 59 (Car Tool Kit).
//   If player var45 (in vehicle) is true: 189:272 return "lol", log 90.
//   Else if PlayerBase 181 overlaps family 1067 at the player point:
//     If vehicle var1 == var2: 189:272 return "lol", log 91.
//     Else Else child 381399096581527:
//       play action_repair_0 at -5 dB;
//       189:272 return -1 (caller removes one selected tool);
//       vehicle var1 += floor(var2 / 4);
//       vehicle var1 = (var1 > var2) ? var2 : var1;
//       vehicle var5 = 0;
//       child 212875497759598: player var21 = 1, Wpn_cooldown(5),
//       Wait(5), player var21 = 0.
//   Else (no overlapped vehicle): 189:272 return "lol", log 89.
//
// Original root item_activate2 branch 3890676334551161 (Blowtorch 144):
//   If player var45: return "lol", log 90.
//   Else if PlayerBase 181 overlaps family 1067 and 1067 at the player point:
//     vehicle var7 == 1 -> return "lol", log 203.
//     vehicle var7 == 0 && player var4 != 21 -> return "lol", log 206.
//     vehicle var7 == 0 && ground object 1199 var0 == 1:
//       play action_repair_0 at -5 dB;
//       player var4 = 0; player var5 = -1;
//       destroy metal sheet ground object 1199;
//       vehicle var7 = 1; player var21 = 1;
//       Wpn_cooldown(5); Wait(5); player var21 = 0.
//       Blowtorch is not consumed. Only the destroyed 1199 object is lost.
// Native never writes 1199 var0 = 1 (source only creates 1199 at 0), so the
// reinforce branch stays unreachable in the original single-player events.
namespace source_vehicle_repair {

inline constexpr std::uint16_t kBlowtorchItemId = 144;
inline constexpr std::uint16_t kCarToolKitItemId = 59;
inline constexpr std::uint64_t kVehicleFamilyUid = 1067ULL;
inline constexpr std::uint16_t kVehicleObjects[] = {809, 815, 920, 1343, 1365};
inline constexpr std::size_t kVehicleObjectCount =
    sizeof(kVehicleObjects) / sizeof(kVehicleObjects[0]);
inline constexpr std::uint16_t kMetalSheetItemId = 215;
inline constexpr std::uint16_t kMetalSheetGroundObject = 1199;
inline constexpr std::uint16_t kRepairFractionDivisor = 4;
inline constexpr float kRepairLockSeconds = 5.0f;
inline constexpr int kRepairInVehicleLog = 90;
inline constexpr int kRepairNoVehicleLog = 89;
inline constexpr int kRepairFullHealthLog = 91;
inline constexpr int kReinforceAlreadyLog = 203;
inline constexpr int kReinforceBusyLog = 206;
inline constexpr std::uint16_t kVehicleDefaultHealth809 = 800;
inline constexpr std::uint16_t kVehicleDefaultHealth815 = 550;
inline constexpr std::uint16_t kVehicleDefaultHealth920 = 800;
inline constexpr std::uint16_t kVehicleDefaultHealth1343 = 800;
inline constexpr std::uint16_t kVehicleDefaultHealth1365 = 800;

inline constexpr bool is_repair_tool(std::uint16_t item_id) noexcept {
    return item_id == kBlowtorchItemId || item_id == kCarToolKitItemId;
}

inline constexpr bool is_vehicle_object(std::uint16_t object) noexcept {
    for (std::size_t i = 0; i < kVehicleObjectCount; ++i)
        if (kVehicleObjects[i] == object) return true;
    return false;
}

inline constexpr std::uint16_t default_vehicle_max_health(
    std::uint16_t object) noexcept {
    switch (object) {
        case 809: return kVehicleDefaultHealth809;
        case 815: return kVehicleDefaultHealth815;
        case 920: return kVehicleDefaultHealth920;
        case 1343: return kVehicleDefaultHealth1343;
        case 1365: return kVehicleDefaultHealth1365;
        default: return 0;
    }
}

struct VehicleRepairState {
    std::uint16_t health{};     // Construct vehicle var1
    std::uint16_t max_health{}; // Construct vehicle var2
    bool reinforced{};          // Construct vehicle var7
};

inline VehicleRepairState default_vehicle_state(std::uint16_t object) noexcept {
    const auto max = default_vehicle_max_health(object);
    return VehicleRepairState{max, max, false};
}

enum class RepairResult : std::uint8_t {
    none,
    in_vehicle,
    no_vehicle,
    full_health,
    repaired
};

struct RepairOutcome {
    RepairResult result{RepairResult::none};
    bool consume_tool{};
    int source_log{};
};

inline constexpr RepairOutcome source_repair_vehicle(
    VehicleRepairState& vehicle, std::uint16_t item_id,
    bool player_in_vehicle) noexcept {
    if (!is_repair_tool(item_id)) return {};
    if (player_in_vehicle)
        return {RepairResult::in_vehicle, false, kRepairInVehicleLog};
    if (vehicle.max_health == 0) return {};
    if (vehicle.health == vehicle.max_health)
        return {RepairResult::full_health, false, kRepairFullHealthLog};
    const std::uint32_t gained =
        static_cast<std::uint32_t>(vehicle.max_health) /
        kRepairFractionDivisor;
    const std::uint32_t next =
        static_cast<std::uint32_t>(vehicle.health) + gained;
    vehicle.health = static_cast<std::uint16_t>(
        next > vehicle.max_health ? vehicle.max_health : next);
    return {RepairResult::repaired, true, 0};
}

inline constexpr RepairOutcome source_vehicle_repair_no_vehicle(
    bool player_in_vehicle) noexcept {
    if (player_in_vehicle)
        return {RepairResult::in_vehicle, false, kRepairInVehicleLog};
    return {RepairResult::no_vehicle, false, kRepairNoVehicleLog};
}

struct ReinforceOutcome {
    bool applied{};
    bool already_reinforced{};
    bool player_busy{};
    bool consumes_sheet{};
    bool consumes_blowtorch{};
    int source_log{};
    float lock_seconds{};
};

inline constexpr ReinforceOutcome source_reinforce_vehicle(
    VehicleRepairState& vehicle, std::uint16_t item_id,
    bool player_in_vehicle, bool player_var4_is_21,
    bool metal_sheet_var0_is_1) noexcept {
    if (item_id != kBlowtorchItemId) return {};
    if (player_in_vehicle)
        return {false, false, false, false, false, kRepairInVehicleLog, 0.0f};
    if (vehicle.reinforced)
        return {false, true, false, false, false, kReinforceAlreadyLog, 0.0f};
    if (!player_var4_is_21)
        return {false, false, true, false, false, kReinforceBusyLog, 0.0f};
    if (!metal_sheet_var0_is_1) return {};
    vehicle.reinforced = true;
    return {true, false, false, true, false, 0, kRepairLockSeconds};
}

// Optional persisted vehicle state keyed by stable native placement runtime_uid.
inline constexpr std::size_t kMaxPersistedVehicles = 8;

struct VehicleRepairSlot {
    std::uint64_t runtime_uid{};
    VehicleRepairState state{};
    bool active{};
};

struct VehicleRepairStore {
    std::uint32_t count{};
    VehicleRepairSlot slots[kMaxPersistedVehicles]{};
};

inline constexpr bool valid_store(const VehicleRepairStore& store) noexcept {
    if (store.count > kMaxPersistedVehicles) return false;
    for (std::uint32_t i = 0; i < store.count; ++i) {
        const auto& slot = store.slots[i];
        if (!slot.active || slot.runtime_uid == 0) return false;
        if (slot.state.max_health == 0 ||
            slot.state.health > slot.state.max_health ||
            slot.state.max_health > 10000)
            return false;
    }
    return true;
}

inline VehicleRepairSlot* find_vehicle_slot(VehicleRepairStore& store,
                                            std::uint64_t runtime_uid) noexcept {
    if (runtime_uid == 0) return nullptr;
    for (std::uint32_t i = 0; i < store.count; ++i)
        if (store.slots[i].active && store.slots[i].runtime_uid == runtime_uid)
            return &store.slots[i];
    return nullptr;
}

inline const VehicleRepairSlot* find_vehicle_slot(
    const VehicleRepairStore& store, std::uint64_t runtime_uid) noexcept {
    if (runtime_uid == 0) return nullptr;
    for (std::uint32_t i = 0; i < store.count; ++i)
        if (store.slots[i].active && store.slots[i].runtime_uid == runtime_uid)
            return &store.slots[i];
    return nullptr;
}

inline VehicleRepairSlot* add_vehicle_slot(VehicleRepairStore& store,
                                           std::uint64_t runtime_uid,
                                           VehicleRepairState state) noexcept {
    if (runtime_uid == 0 || store.count >= kMaxPersistedVehicles) return nullptr;
    auto& slot = store.slots[store.count++];
    slot = {runtime_uid, state, true};
    return &slot;
}

inline VehicleRepairSlot* find_or_add_vehicle_slot(
    VehicleRepairStore& store, std::uint64_t runtime_uid,
    std::uint16_t object) noexcept {
    if (auto* existing = find_vehicle_slot(store, runtime_uid))
        return existing;
    const auto state = default_vehicle_state(object);
    if (state.max_health == 0) return nullptr;
    return add_vehicle_slot(store, runtime_uid, state);
}

} // namespace source_vehicle_repair
} // namespace minidayz::items
