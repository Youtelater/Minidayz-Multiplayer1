#include "minidayz/source_lockpick.hpp"
#include "minidayz/source_flag_pole.hpp"
#include "minidayz/source_gate_codelock.hpp"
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
    assert(std::strcmp(kSourceFlagClothAnimation,"wave")==0);
    assert(kSourceFlagPoleAnimationIndex==0);
    assert(kSourceFlagRaisedAnimationIndex==1);
    assert(kSourceFlagClothFrames==3);
    assert(kSourceFlagClothFps==4.0f);
    assert(kSourceFlagHangRange==60.0f);
    assert(kSourceFlagToolRange==80.0f);
    assert(kSourceFlagMaxDye==13);
    assert(kSourceFlagHangDelay==3.0f);
    assert(kSourceFlagTakeDelay==2.0f);
    assert(kSourceFlagDismantleDelay==5.0f);
    assert(std::strcmp(kSourceFlagHangHintMessage,
        "Hang a flag: use 3 rags at the pole. Take the pole down with a shovel or a pickaxe.")==0);
    assert(std::strcmp(kSourceFlagTakeHintMessage,
        "Long press the button to take the flag down.")==0);
    assert(std::strcmp(kSourceFlagToolHintMessage,
        "Long press the button to take the pole down.")==0);
    assert(std::strcmp(kSourceFlagDyeHintMessage,
        "Stand at a flag pole with a flag to dye it.")==0);
    assert(std::strcmp(kSourceFlagTakenMessage,"Flag taken down.")==0);
    assert(std::strcmp(kSourceFlagPoleTakenMessage,"Flag pole taken down.")==0);
    assert(kSourceFlagClothSyncEvent==7013934960280697ULL);
    assert(kSourceFlagToolCheckEvent==4075344300850402ULL);
    assert(kSourceFlagDyeSubmenuEvent==502757236571405ULL);
    assert(kSourceFlagHangSubmenuEvent==3107532927280261ULL);
    assert(kSourceFlagTakeFlowEvent==2512317779226554ULL);
    assert(kSourceFlagLongEvent==7859796480357922ULL);
    assert(kSourceFlagShortEvent==2794309938204872ULL);
    assert(kSourceFlagDismantleFlowEvent==487422144529602ULL);
    assert(source_flag_range_ok(0,0,60,0,60));
    assert(!source_flag_range_ok(0,0,60.01f,0,60));
    assert(source_flag_range_ok(0,0,80,0,80));
    assert(!source_flag_range_ok(std::numeric_limits<float>::quiet_NaN(),0,0,0,80));
    assert(source_flag_dye_next(0)==1);
    assert(source_flag_dye_next(12)==13);
    assert(source_flag_dye_next(13)==0);
    const auto color0=source_flag_cloth_color(0);
    assert(color0.hue_rotate==0.0f && color0.saturation==0.0f && color0.luminosity==160.0f);
    const auto color1=source_flag_cloth_color(1);
    assert(color1.hue_rotate==0.0f && color1.saturation==100.0f && color1.luminosity==100.0f);
    const auto color7=source_flag_cloth_color(7);
    assert(std::fabs(color7.hue_rotate-50.0f)<0.001f);
    assert(color7.saturation==100.0f && color7.luminosity==100.0f);
    const auto color13=source_flag_cloth_color(13);
    assert(color13.hue_rotate==0.0f && color13.saturation==0.0f && color13.luminosity==45.0f);
    assert(source_flag_cloth_frame(0.0f)==0);
    assert(source_flag_cloth_frame(0.25f)==1);
    assert(source_flag_cloth_frame(0.5f)==2);
    assert(source_flag_cloth_frame(0.75f)==0);
    assert(source_flag_cloth_frame(-1.0f)==0);
    assert(kSourceFlagClothWidth==14);
    assert(kSourceFlagClothHeight==13);
    assert(std::strcmp(kSourceFlagClothAtlasSheet,"source_flag_cloth_dye")==0);
    assert(source_flag_cloth_atlas_frame(0,0)==0);
    assert(source_flag_cloth_atlas_frame(1,2)==5);
    assert(source_flag_cloth_atlas_frame(7,1)==22);
    assert(source_flag_cloth_atlas_frame(13,2)==41);
    assert(source_flag_cloth_atlas_frame(14,2)==2);
    assert(source_flag_cloth_atlas_frame(3,4)==10);

    // Unity 3.0.2 gate 1527 and codelocks 84 / 150.
    assert(kSourceGateObject==1527);
    assert(kSourceGateCodelockItem==84);
    assert(kSourceGateDigitalCodelockItem==150);
    assert(kSourceGateSolidObject==348);
    assert(kSourceGateNearRange==55.0f);
    assert(kSourceGateInteractRange==90.0f);
    assert(kSourceGateItemRange==90.0f);
    assert(kSourceGateBatteryDays==7);
    assert(kSourceGateOpenEvent==2420586229751696ULL);
    assert(kSourceGateCloseEvent==6896008975457843ULL);
    assert(kSourceGateSetEvent==5762194276290681ULL);
    assert(kSourceGateRemoveLockEvent==6500187344757719ULL);
    assert(kSourceGateInteractEvent==5363547427260422ULL);
    assert(kSourceGateNearEvent==8711826107532275ULL);
    assert(kSourceGateDigitalSetEvent==440858697381349ULL);
    assert(kSourceGateDigitalGuestEvent==1083366320662222ULL);
    assert(kSourceGateDigitalTryEvent==2247691583859553ULL);
    assert(std::strcmp(kSourceGateInsideWindowMessage,
        "Open the window from the inside.")==0);
    assert(std::strcmp(kSourceGateItemHintMessage,
        "Stand at a shut gate without a lock to put the codelock on.")==0);
    assert(std::strcmp(kSourceGateClassicTitle,"4-dial Codelock")==0);
    assert(std::strcmp(kSourceGateDigitalTitle,"Digital Codelock")==0);
    assert(std::strcmp(kSourceGatePromptSet,"Set a 4-digit code")==0);
    assert(std::strcmp(kSourceGatePromptEnter,"Enter the code")==0);
    assert(std::strcmp(kSourceGatePromptDigitalSet,
        "Enter a new code: 4 to 6 digits")==0);
    assert(std::strcmp(kSourceGatePromptDigitalGuest,
        "Enter a guest code: 4 to 6 digits")==0);
    assert(std::strcmp(kSourceGateSetMessage,"Codelock set.")==0);
    assert(std::strcmp(kSourceGateRemovedMessage,"Codelock removed.")==0);
    assert(std::strcmp(kSourceGateUnlockedMessage,"Gate unlocked.")==0);
    assert(std::strcmp(kSourceGateWrongMessage,"Wrong code.")==0);
    assert(std::strcmp(kSourceGateAlreadyLockedMessage,
        "This gate already has a lock.")==0);
    assert(std::strcmp(kSourceGateInvalidDigitsMessage,
        "Enter 4 to 6 digits.")==0);
    assert(std::strcmp(kSourceGateGuestSetMessage,"Guest code set.")==0);
    assert(std::strcmp(kSourceGateGuestRemovedMessage,
        "Guest code removed.")==0);
    assert(std::strcmp(kSourceGateGuestRemoveRefusedMessage,
        "The guest code cannot remove the lock.")==0);
    assert(std::strcmp(kSourceGateGuestOwnerOnlyMessage,
        "Only the owner's code can set a guest code.")==0);
    assert(kSourceGateAnimationCount==22u);
    assert(std::strcmp(kSourceGateAnimations[0],"wood")==0);
    assert(std::strcmp(kSourceGateAnimations[4],"tent")==0);
    assert(std::strcmp(kSourceGateAnimations[21],"metal_o3_v")==0);
    assert(source_gate_animation_frame_valid(0,0));
    assert(source_gate_animation_frame_valid(21,1));
    assert(!source_gate_animation_frame_valid(22,0));
    assert(!source_gate_animation_frame_valid(0,2));
    const auto wood_closed=source_gate_frame_geometry(0,0);
    const auto wood_open=source_gate_frame_geometry(0,1);
    assert(wood_closed.width==56.0f && wood_closed.height==75.0f);
    assert(std::fabs(wood_closed.origin_x-0.491071429f)<0.0001f);
    assert(std::fabs(wood_closed.origin_y-0.593333333f)<0.0001f);
    assert(std::fabs(wood_open.origin_y-0.313333333f)<0.0001f);
    const auto tent_closed=source_gate_frame_geometry(4,0);
    assert(tent_closed.width==21.0f && tent_closed.height==19.0f);
    const auto metal_o3_v=source_gate_frame_geometry(21,1);
    assert(std::fabs(metal_o3_v.origin_x-1.07142857f)<0.0001f);
    assert(std::fabs(metal_o3_v.origin_y-0.284f)<0.0001f);
    assert(source_gate_window_inside(1,1,0,0,-1,0));
    assert(!source_gate_window_inside(1,1,0,0,1,0));
    assert(source_gate_window_inside(1,-1,0,0,1,0));
    assert(!source_gate_window_inside(1,-1,0,0,-1,0));
    assert(source_gate_window_inside(1,2,0,0,0,-1));
    assert(!source_gate_window_inside(1,2,0,0,0,1));
    assert(source_gate_window_inside(1,-2,0,0,0,1));
    assert(!source_gate_window_inside(0,1,0,0,-1,0));
    assert(!source_gate_window_inside(1,0,0,0,-1,0));
    assert(source_gate_lockable(0,0,0));
    assert(!source_gate_lockable(1,0,0));
    assert(!source_gate_lockable(0,1,0));
    assert(!source_gate_lockable(0,0,1));
    assert(source_gate_open_cue(0)==SourceGateCue::doorOpen);
    assert(source_gate_open_cue(1)==SourceGateCue::doorMetalOpen);
    assert(source_gate_open_cue(4)==SourceGateCue::zippero);
    assert(source_gate_close_cue(0)==SourceGateCue::doorClose);
    assert(source_gate_close_cue(1)==SourceGateCue::doorMetalClose);
    assert(source_gate_close_cue(5)==SourceGateCue::zippero);
    const std::uint8_t classic[]={1,2,3,4};
    assert(source_gate_classic_code(classic)==1234u);
    assert(source_gate_classic_digit_next(9)==0);
    assert(source_gate_classic_digit_next(3)==4);
    std::uint32_t digital_code{};
    const std::uint8_t d4[]={1,2,3,4};
    const std::uint8_t d5[]={1,2,3,4,5};
    const std::uint8_t d6[]={1,2,3,4,5,6};
    const std::uint8_t d3[]={1,2,3};
    const std::uint8_t d7[]={1,2,3,4,5,6,7};
    const std::uint8_t d_bad[]={1,2,3,10};
    assert(source_gate_digital_code(d4,4,digital_code) && digital_code==11234u);
    assert(source_gate_digital_code(d5,5,digital_code) && digital_code==112345u);
    assert(source_gate_digital_code(d6,6,digital_code) && digital_code==1123456u);
    assert(!source_gate_digital_code(d3,3,digital_code));
    assert(!source_gate_digital_code(d7,7,digital_code));
    assert(!source_gate_digital_code(d_bad,4,digital_code));
    assert(source_gate_lockout_penalty(3)==30);
    assert(source_gate_lockout_penalty(4)==60);
    assert(source_gate_lockout_penalty(5)==120);
    assert(source_gate_lockout_penalty(6)==240);
    assert(source_gate_lockout_penalty(7)==480);
    assert(source_gate_lockout_penalty(8)==600);
    assert(source_gate_lockout_penalty(9)==600);
    auto attempt=source_gate_digital_try(11234,0,0,0,0,11234,100,1,true);
    assert(attempt.status==SourceGateTryStatus::ok && attempt.wrong==0);
    attempt=source_gate_digital_try(11234,0,0,0,0,99999,100,1,true);
    assert(attempt.status==SourceGateTryStatus::wrong);
    assert(attempt.wrong==1 && attempt.last_wrong==100 && attempt.lockout_until==0);
    attempt=source_gate_digital_try(11234,0,attempt.wrong,attempt.last_wrong,
        attempt.lockout_until,99999,101,1,true);
    assert(attempt.wrong==2 && attempt.lockout_until==0);
    attempt=source_gate_digital_try(11234,0,attempt.wrong,attempt.last_wrong,
        attempt.lockout_until,99999,102,1,true);
    assert(attempt.status==SourceGateTryStatus::lock);
    assert(attempt.wrong==3 && attempt.lockout_until==132 &&
           attempt.retry_seconds==30);
    attempt=source_gate_digital_try(11234,0,attempt.wrong,attempt.last_wrong,
        attempt.lockout_until,11234,110,1,true);
    assert(attempt.status==SourceGateTryStatus::lock &&
           attempt.retry_seconds==22);
    attempt=source_gate_digital_try(11234,0,attempt.wrong,attempt.last_wrong,
        attempt.lockout_until,11234,133,1,true);
    assert(attempt.status==SourceGateTryStatus::ok && attempt.wrong==0);
    attempt=source_gate_digital_try(11234,123456,0,0,0,123456,200,1,true);
    assert(attempt.status==SourceGateTryStatus::guest && attempt.wrong==0);
    attempt=source_gate_digital_try(11234,0,2,100,0,99999,3801,1,true);
    assert(attempt.status==SourceGateTryStatus::wrong && attempt.wrong==1);
    attempt=source_gate_digital_try(11234,0,2,100,3901,99999,300,1,true);
    assert(attempt.status==SourceGateTryStatus::lock &&
           attempt.wrong==3 && attempt.lockout_until==330 &&
           attempt.retry_seconds==30);
    attempt=source_gate_digital_try(11234,0,0,0,0,11234,100,0,true);
    assert(attempt.status==SourceGateTryStatus::wrong);
    attempt=source_gate_digital_try(11234,0,0,0,0,11234,100,1,false);
    assert(attempt.status==SourceGateTryStatus::wrong);
    const float battery=source_gate_battery_next(100.0f,100,1100,7);
    assert(std::fabs(battery-90.079365f)<0.001f);
    assert(source_gate_battery_next(100.0f,100,1100,0)==100.0f);
    assert(source_gate_battery_next(100.0f,100,100,7)==100.0f);
    return 0;
}
