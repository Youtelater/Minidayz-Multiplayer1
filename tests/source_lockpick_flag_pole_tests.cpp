#include "minidayz/source_lockpick.hpp"
#include "minidayz/source_flag_pole.hpp"
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>

int main() {
    using namespace minidayz::world_source;

    // Unity 3.0.2 Lockpick 795 item_activate branch and lp_roll thresholds.
    assert(kSourceLockpickItem==795);
    assert(kSourceLockpickGate==1527);
    assert(kSourceLockpickHouseDoor==349);
    assert(kSourceLockpickUseBranch==4012124506376063ULL);
    assert(kSourceLockpickGateBranch==7637695833833194ULL);
    assert(kSourceLockpickHouseDoorBranch==7323522734354263ULL);
    assert(kSourceLockpickHintBranch==6096372261280272ULL);
    assert(kSourceLockpickGateStart==8462929625682342ULL);
    assert(kSourceLockpickHouseDoorStart==2397259392866911ULL);
    assert(kSourceLockpickRollFunction==163239068755214ULL);
    assert(kSourceLockpickGateOpen==2420586229751696ULL);
    assert(kSourceLockpickGateRemoveLock==6500187344757719ULL);
    assert(kSourceLockpickMoveSeconds==3.0f);
    assert(kSourceLockpickTotalSeconds==6.0f);
    assert(kSourceLockpickGateRange==70.0f);
    assert(kSourceLockpickHouseDoorRange==80.0f);
    assert(kSourceLockpickSuccessMax==30);
    assert(kSourceLockpickHeldMax==65);
    assert(source_lockpick_roll(0)==SourceLockpickRoll::success);
    assert(source_lockpick_roll(30)==SourceLockpickRoll::success);
    assert(source_lockpick_roll(31)==SourceLockpickRoll::held);
    assert(source_lockpick_roll(65)==SourceLockpickRoll::held);
    assert(source_lockpick_roll(66)==SourceLockpickRoll::broke);
    assert(source_lockpick_roll(100)==SourceLockpickRoll::broke);
    assert(source_lockpick_gate_target(0,1));
    assert(!source_lockpick_gate_target(1,1));
    assert(!source_lockpick_gate_target(0,0));
    assert(!source_lockpick_gate_target(0,2));
    assert(source_lockpick_gate_digital_refusal(1,1));
    assert(!source_lockpick_gate_digital_refusal(1,0));
    assert(!source_lockpick_gate_digital_refusal(0,1));
    assert(source_lockpick_door_target(0));
    assert(!source_lockpick_door_target(1));
    assert(source_lockpick_target_in_range(true,70.0f));
    assert(!source_lockpick_target_in_range(true,70.01f));
    assert(source_lockpick_target_in_range(false,80.0f));
    assert(!source_lockpick_target_in_range(false,80.01f));
    assert(!source_lockpick_target_in_range(false,-1.0f));
    assert(!source_lockpick_target_in_range(false,
        std::numeric_limits<float>::quiet_NaN()));
    assert(!source_lockpick_target_in_range(false,
        std::numeric_limits<float>::infinity()));
    assert(source_lockpick_door_action(false)==
           SourceHouseDoorLockAction::lock);
    assert(source_lockpick_door_action(true)==
           SourceHouseDoorLockAction::pick);
    assert(std::strcmp(kSourceLockpickDigitalMessage,
        "A digital codelock can't be picked.")==0);
    assert(std::strcmp(kSourceLockpickSuccessMessage,
        "Lock picked! The codelock broke off.")==0);
    assert(std::strcmp(kSourceLockpickHeldMessage,"The lock held.")==0);
    assert(std::strcmp(kSourceLockpickBrokeMessage,
        "The lockpick broke.")==0);
    assert(std::strcmp(kSourceLockpickHintMessage,
        "Stand at a locked gate, a tent door or a shut house door to use the lockpick.")==0);

    // Unity 3.0.2 Flag Pole Kit 796 Building_mode(22), ghost and object.
    assert(kSourceFlagPoleKitItem==796);
    assert(kSourceFlagPoleObject==1539);
    assert(kSourceFlagClothObject==1540);
    assert(kSourceFlagRagItem==26);
    assert(kSourceFlagRagsRequired==3);
    assert(kSourceFlagDyeItem==705);
    assert(kSourceFlagDismantleShovel==201);
    assert(kSourceFlagDismantlePickaxe==206);
    assert(kSourceFlagBuildMode==22);
    assert(kSourceFlagBuildVariant==4);
    assert(kSourceFlagGhostObject==573);
    assert(kSourceFlagGhostFrame==22);
    assert(kSourceFlagGhostWidth==15.0f);
    assert(kSourceFlagGhostHeight==8.0f);
    assert(kSourceFlagGhostOriginX==0.3f);
    assert(kSourceFlagGhostOriginY==0.7f);
    assert(kSourceFlagPlaceRadius==100.0f);
    assert(kSourceFlagBuildDelay==1.0f);
    assert(kSourceFlagPoleWidth==32.0f);
    assert(kSourceFlagPoleHeight==43.0f);
    assert(kSourceFlagPoleOriginX==0.046875f);
    assert(std::fabs(kSourceFlagPoleOriginY-0.976744186f)<0.0001f);
    assert(kSourceFlagClothOffsetX==1.5f);
    assert(kSourceFlagClothOffsetY==41.0f);
    assert(kSourceFlagUseBranchPrimary==7438328442608170ULL);
    assert(kSourceFlagUseBranchSecondary==3926908651590308ULL);
    assert(kSourceFlagPlacementEvent==2900014501960360ULL);
    assert(kSourceFlagCancelRefundEvent==7330696568217781ULL);
    assert(kSourceFlagGhostFrameEvent==893727135653084ULL);
    assert(std::strcmp(kSourceFlagPoleLayer,"Buildings")==0);
    assert(std::strcmp(kSourceFlagPoleAnimation,"pole")==0);
    assert(std::strcmp(kSourceFlagRaisedAnimation,"flag")==0);
    assert(source_flag_pole_site_within_range(0,0,0,0));
    assert(source_flag_pole_site_within_range(0,0,100,0));
    assert(!source_flag_pole_site_within_range(0,0,100.001f,0));
    assert(!source_flag_pole_site_within_range(
        0,0,std::numeric_limits<float>::quiet_NaN(),0));
    assert(source_flag_dismantle_tool_ok(201));
    assert(source_flag_dismantle_tool_ok(206));
    assert(!source_flag_dismantle_tool_ok(202));
    return 0;
}
