#pragma once
#include <cmath>
#include <cstdint>

namespace minidayz::world_source {

// Unity 3.0.2 item_activate branch 4012124506376063 (item 795 Lockpick),
// gate child 7637695833833194, house-door child 7323522734354263 and
// hint branch 6096372261280272. Item use returns -1 and removes one pick
// before lp_start 8462929625682342 / lpd_start 2397259392866911 run.
inline constexpr std::uint16_t kSourceLockpickItem=795;
inline constexpr std::uint16_t kSourceLockpickGate=1527;
inline constexpr std::uint16_t kSourceLockpickHouseDoor=349;
inline constexpr float kSourceLockpickGateRange=70.0f;
inline constexpr float kSourceLockpickHouseDoorRange=80.0f;
inline constexpr float kSourceLockpickMoveSeconds=3.0f;
inline constexpr float kSourceLockpickTotalSeconds=6.0f;
inline constexpr std::uint32_t kSourceLockpickSuccessMax=30;
inline constexpr std::uint32_t kSourceLockpickHeldMax=65;

inline constexpr std::uint64_t kSourceLockpickUseBranch=4012124506376063ULL;
inline constexpr std::uint64_t kSourceLockpickGateBranch=7637695833833194ULL;
inline constexpr std::uint64_t kSourceLockpickHouseDoorBranch=7323522734354263ULL;
inline constexpr std::uint64_t kSourceLockpickHintBranch=6096372261280272ULL;
inline constexpr std::uint64_t kSourceLockpickGateStart=8462929625682342ULL;
inline constexpr std::uint64_t kSourceLockpickHouseDoorStart=2397259392866911ULL;
inline constexpr std::uint64_t kSourceLockpickRollFunction=163239068755214ULL;
inline constexpr std::uint64_t kSourceLockpickDigitalLog=873414931228784ULL;
inline constexpr std::uint64_t kSourceLockpickGateOpen=2420586229751696ULL;
inline constexpr std::uint64_t kSourceLockpickGateRemoveLock=6500187344757719ULL;

inline constexpr const char* kSourceLockpickDigitalMessage=
    "A digital codelock can't be picked.";
inline constexpr const char* kSourceLockpickSuccessMessage=
    "Lock picked! The codelock broke off.";
inline constexpr const char* kSourceLockpickHeldMessage="The lock held.";
inline constexpr const char* kSourceLockpickBrokeMessage="The lockpick broke.";
inline constexpr const char* kSourceLockpickHintMessage=
    "Stand at a locked gate, a tent door or a shut house door to use the lockpick.";

enum class SourceLockpickRoll : std::uint8_t { success, held, broke };
enum class SourceHouseDoorLockAction : std::uint8_t { none, pick, lock };

// lp_roll 163239068755214: random(0,100) <=30 removes codelock and
// opens; <=65 holds; otherwise the lockpick breaks with no refund.
inline SourceLockpickRoll source_lockpick_roll(
    std::uint32_t roll) noexcept {
    return roll<=kSourceLockpickSuccessMax
        ? SourceLockpickRoll::success
        : roll<=kSourceLockpickHeldMax
            ? SourceLockpickRoll::held
            : SourceLockpickRoll::broke;
}

// Gate branch requires the gate at closed frame 0 with codelock var1==1.
inline bool source_lockpick_gate_target(
    std::uint32_t frame,std::uint64_t variable1) noexcept {
    return frame==0u && variable1==1u;
}

// lp_start child 873414931228784: codelock var1==1 and digital var3==1
// refuses the pick and Check_space_inventory returns the held item.
inline bool source_lockpick_gate_digital_refusal(
    std::uint64_t variable1,std::uint64_t variable3) noexcept {
    return variable1==1u && variable3==1u;
}

// House-door branch requires shut door 349 frame 0.
inline bool source_lockpick_door_target(std::uint32_t frame) noexcept {
    return frame==0u;
}

inline bool source_lockpick_target_in_range(
    bool gate,float distance) noexcept {
    if(!std::isfinite(distance) || distance<0.0f)return false;
    return distance<=(gate?kSourceLockpickGateRange:
                              kSourceLockpickHouseDoorRange);
}

// lpd_start 2397259392866911: plugin 1451/691 tests locked state.
// Method 691==1 calls pick (unlock); otherwise it calls lock.
inline SourceHouseDoorLockAction source_lockpick_door_action(
    bool locked) noexcept {
    return locked?SourceHouseDoorLockAction::pick:
                  SourceHouseDoorLockAction::lock;
}

} // namespace minidayz::world_source
