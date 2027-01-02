#pragma once
#include <cmath>
#include <cstdint>

namespace minidayz::world_source {

// Unity 3.0.2 object 1527 gate and codelock items 84 / 150.
// The state layout matches decoded gate instance variables:
// var0 linked Solid 348 UID, var1 lock state (0 none, 1 active lock,
// 2 dead battery), var2 code, var3 digital flag, var4 window flag,
// var5 window side +/-1/2, var6 battery percent, var7 guest code,
// var8 wrong attempts, var9 lockout until seconds, var10 last wrong
// seconds, var11 battery timestamp minutes.
inline constexpr std::uint16_t kSourceGateObject=1527;
inline constexpr std::uint16_t kSourceGateCodelockItem=84;
inline constexpr std::uint16_t kSourceGateDigitalCodelockItem=150;
inline constexpr std::uint16_t kSourceGateSolidObject=348;
inline constexpr const char* kSourceGateLayer="Buildings";
inline constexpr float kSourceGateNearRange=55.0f;
inline constexpr float kSourceGateInteractRange=90.0f;
inline constexpr float kSourceGateItemRange=90.0f;
inline constexpr std::uint32_t kSourceGateBatteryDays=7;
inline constexpr std::uint8_t kSourceGateAnimationCount=22;
inline constexpr std::uint32_t kSourceGateFrameCount=2;

inline constexpr std::uint8_t kSourceGateLockNone=0;
inline constexpr std::uint8_t kSourceGateLockActive=1;
inline constexpr std::uint8_t kSourceGateLockDeadBattery=2;

inline constexpr std::uint64_t kSourceGateOpenEvent=2420586229751696ULL;
inline constexpr std::uint64_t kSourceGateCloseEvent=6896008975457843ULL;
inline constexpr std::uint64_t kSourceGateSetEvent=5762194276290681ULL;
inline constexpr std::uint64_t kSourceGateRemoveLockEvent=6500187344757719ULL;
inline constexpr std::uint64_t kSourceGateInteractEvent=5363547427260422ULL;
inline constexpr std::uint64_t kSourceGateNearEvent=8711826107532275ULL;
inline constexpr std::uint64_t kSourceGateItemClassicBranch=822316552163297ULL;
inline constexpr std::uint64_t kSourceGateItemClassicBranchAlt=5968902456838650ULL;
inline constexpr std::uint64_t kSourceGateItemDigitalBranch=4268248405240099ULL;
inline constexpr std::uint64_t kSourceGateItemDigitalBranchAlt=1057323896701991ULL;
inline constexpr std::uint64_t kSourceGateDigitalSetEvent=440858697381349ULL;
inline constexpr std::uint64_t kSourceGateDigitalGuestEvent=1083366320662222ULL;
inline constexpr std::uint64_t kSourceGateDigitalTryEvent=2247691583859553ULL;

inline constexpr const char* kSourceGateInsideWindowMessage=
    "Open the window from the inside.";
inline constexpr const char* kSourceGateItemHintMessage=
    "Stand at a shut gate without a lock to put the codelock on.";
inline constexpr const char* kSourceGateClassicTitle="4-dial Codelock";
inline constexpr const char* kSourceGateDigitalTitle="Digital Codelock";
inline constexpr const char* kSourceGatePromptSet="Set a 4-digit code";
inline constexpr const char* kSourceGatePromptEnter="Enter the code";
inline constexpr const char* kSourceGatePromptDigitalSet="Enter a new code: 4 to 6 digits";
inline constexpr const char* kSourceGatePromptDigitalGuest="Enter a guest code: 4 to 6 digits";
inline constexpr const char* kSourceGateSetMessage="Codelock set.";
inline constexpr const char* kSourceGateRemovedMessage="Codelock removed.";
inline constexpr const char* kSourceGateUnlockedMessage="Gate unlocked.";
inline constexpr const char* kSourceGateWrongMessage="Wrong code.";
inline constexpr const char* kSourceGateAlreadyLockedMessage="This gate already has a lock.";
inline constexpr const char* kSourceGateTooManyWrongMessage=
    "Too many wrong codes. Try again in a minute.";
inline constexpr const char* kSourceGateLockedMessage="The gate is locked.";
inline constexpr const char* kSourceGateInvalidDigitsMessage="Enter 4 to 6 digits.";
inline constexpr const char* kSourceGateKeypadLockedPrefix="Keypad locked. Try again in ";
inline constexpr const char* kSourceGateGuestSetMessage="Guest code set.";
inline constexpr const char* kSourceGateGuestRemovedMessage="Guest code removed.";
inline constexpr const char* kSourceGateGuestRemoveRefusedMessage=
    "The guest code cannot remove the lock.";
inline constexpr const char* kSourceGateGuestOwnerOnlyMessage=
    "Only the owner's code can set a guest code.";

// Decoded 22 animation order from project_decoded.json object 1527.
inline constexpr const char* kSourceGateAnimations[kSourceGateAnimationCount]={
    "wood","metal","wood_v","metal_v","tent","tent_dmg",
    "wood_win","metal_win","wood_win_v","metal_win_v",
    "wood_o1","wood_o2","wood_o3",
    "metal_o1","metal_o2","metal_o3",
    "wood_o1_v","wood_o2_v","wood_o3_v",
    "metal_o1_v","metal_o2_v","metal_o3_v"
};
inline constexpr std::uint8_t kSourceGateWoodAnimation=0;
inline constexpr std::uint8_t kSourceGateMetalAnimation=1;
inline constexpr std::uint8_t kSourceGateTentAnimation=4;

struct SourceGateFrameGeometry {
    float width{};
    float height{};
    float origin_x{};
    float origin_y{};
};

// Exact object 1527 frame sizes and sprite origins from decoded Unity data.
// Frame 0 is closed and frame 1 is open (or the window open frame).
inline constexpr SourceGateFrameGeometry kSourceGateGeometry[
    kSourceGateAnimationCount*kSourceGateFrameCount]={
    {56.0f,75.0f,0.491071429f,0.593333333f}, // 0 wood closed
    {56.0f,75.0f,0.491071429f,0.313333333f}, // 0 wood open
    {56.0f,75.0f,0.491071429f,0.553333333f}, // 1 metal closed
    {56.0f,75.0f,0.491071429f,0.313333333f}, // 1 metal open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 2 wood_v closed
    {56.0f,75.0f,0.160714286f,0.789333333f}, // 2 wood_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 3 metal_v closed
    {56.0f,75.0f,0.160714286f,0.749333333f}, // 3 metal_v open
    {21.0f,19.0f,0.5f,1.0f},                 // 4 tent closed
    {21.0f,19.0f,0.5f,1.0f},                 // 4 tent open
    {21.0f,21.0f,0.5f,1.0f},                 // 5 tent_dmg closed
    {21.0f,21.0f,0.5f,1.0f},                 // 5 tent_dmg open
    {56.0f,75.0f,0.491071429f,0.593333333f}, // 6 wood_win closed
    {56.0f,75.0f,0.491071429f,0.593333333f}, // 6 wood_win open
    {56.0f,75.0f,0.491071429f,0.553333333f}, // 7 metal_win closed
    {56.0f,75.0f,0.491071429f,0.553333333f}, // 7 metal_win open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 8 wood_win_v closed
    {56.0f,75.0f,0.1875f,0.513333333f},      // 8 wood_win_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 9 metal_win_v closed
    {56.0f,75.0f,0.1875f,0.513333333f},      // 9 metal_win_v open
    {56.0f,75.0f,0.491071429f,0.593333333f}, // 10 wood_o1 closed
    {56.0f,75.0f,0.491071429f,0.78f},        // 10 wood_o1 open
    {56.0f,75.0f,0.491071429f,0.593333333f}, // 11 wood_o2 closed
    {56.0f,75.0f,-0.348214286f,0.313333333f},// 11 wood_o2 open
    {56.0f,75.0f,0.491071429f,0.593333333f}, // 12 wood_o3 closed
    {56.0f,75.0f,-0.348214286f,0.78f},       // 12 wood_o3 open
    {56.0f,75.0f,0.491071429f,0.553333333f}, // 13 metal_o1 closed
    {56.0f,75.0f,0.491071429f,0.78f},        // 13 metal_o1 open
    {56.0f,75.0f,0.491071429f,0.553333333f}, // 14 metal_o2 closed
    {56.0f,75.0f,-0.348214286f,0.313333333f},// 14 metal_o2 open
    {56.0f,75.0f,0.491071429f,0.553333333f}, // 15 metal_o3 closed
    {56.0f,75.0f,-0.348214286f,0.78f},       // 15 metal_o3 open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 16 wood_o1_v closed
    {56.0f,75.0f,1.07142857f,0.789333333f},  // 16 wood_o1_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 17 wood_o2_v closed
    {56.0f,75.0f,0.160714286f,0.324f},       // 17 wood_o2_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 18 wood_o3_v closed
    {56.0f,75.0f,1.07142857f,0.324f},        // 18 wood_o3_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 19 metal_o1_v closed
    {56.0f,75.0f,1.07142857f,0.749333333f},  // 19 metal_o1_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 20 metal_o2_v closed
    {56.0f,75.0f,0.160714286f,0.284f},       // 20 metal_o2_v open
    {56.0f,75.0f,0.1875f,0.513333333f},      // 21 metal_o3_v closed
    {56.0f,75.0f,1.07142857f,0.284f}         // 21 metal_o3_v open
};

inline bool source_gate_animation_frame_valid(
        std::uint16_t animation,std::uint32_t frame) noexcept {
    return animation<kSourceGateAnimationCount &&
           frame<kSourceGateFrameCount;
}

inline SourceGateFrameGeometry source_gate_frame_geometry(
        std::uint16_t animation,std::uint32_t frame) noexcept {
    if(!source_gate_animation_frame_valid(animation,frame))return {};
    return kSourceGateGeometry[animation*kSourceGateFrameCount+frame];
}

inline bool source_gate_window_inside(
        std::uint64_t window,std::int64_t side,
        float gate_x,float gate_y,float player_x,float player_y) noexcept {
    if(window!=1u || side==0 || !std::isfinite(gate_x) ||
       !std::isfinite(gate_y) || !std::isfinite(player_x) ||
       !std::isfinite(player_y))return false;
    if(side<-2 || side>2)return false;
    const bool horizontal=(side*side)%4!=0;
    const float delta=horizontal?player_x-gate_x:player_y-gate_y;
    const float sign=side>0?1.0f:-1.0f;
    return delta*sign<0.0f;
}

// gate_interact 5363547427260422: item 84/150 branches require a shut
// gate with no lock and no window.
inline bool source_gate_lockable(std::uint32_t frame,
        std::uint64_t lock_state,std::uint64_t window) noexcept {
    return frame==0u && lock_state==0u && window==0u;
}

enum class SourceGateCue : std::uint8_t {
    none, doorOpen, doorMetalOpen, doorClose, doorMetalClose,
    zippero, sksClose1, shotgunOpen
};

inline SourceGateCue source_gate_open_cue(std::uint16_t animation) noexcept {
    if(animation>=kSourceGateAnimationCount)return SourceGateCue::none;
    if(animation==4u || animation==5u)return SourceGateCue::zippero;
    const char* name=kSourceGateAnimations[animation];
    return (name[0]=='m' && name[1]=='e') ? SourceGateCue::doorMetalOpen
                                         : SourceGateCue::doorOpen;
}

inline SourceGateCue source_gate_close_cue(std::uint16_t animation) noexcept {
    if(animation>=kSourceGateAnimationCount)return SourceGateCue::none;
    if(animation==4u || animation==5u)return SourceGateCue::zippero;
    const char* name=kSourceGateAnimations[animation];
    return (name[0]=='m' && name[1]=='e') ? SourceGateCue::doorMetalClose
                                         : SourceGateCue::doorClose;
}

// 4-dial decoded value d0*1000 + d1*100 + d2*10 + d3.
inline std::uint32_t source_gate_classic_code(
        const std::uint8_t digits[4]) noexcept {
    if(!digits)return 0u;
    return static_cast<std::uint32_t>(digits[0]%10u)*1000u+
           static_cast<std::uint32_t>(digits[1]%10u)*100u+
           static_cast<std::uint32_t>(digits[2]%10u)*10u+
           static_cast<std::uint32_t>(digits[3]%10u);
}

inline std::uint8_t source_gate_classic_digit_next(std::uint8_t digit) noexcept {
    return static_cast<std::uint8_t>((digit+1u)%10u);
}

// Digital keypad accepts 4..6 digits; decoded gate code stores the numeric
// value plus 10000/100000/1000000 by length.
inline bool source_gate_digital_code(
        const std::uint8_t* digits,std::uint8_t length,
        std::uint32_t& code) noexcept {
    if(!digits || length<4u || length>6u)return false;
    std::uint32_t value=0;
    for(std::uint8_t i=0;i<length;++i){
        if(digits[i]>9u)return false;
        value=value*10u+digits[i];
    }
    const std::uint32_t prefix=length==4u?10000u:
        (length==5u?100000u:1000000u);
    code=value+prefix;
    return true;
}

// dcl_try 2247691583859553 digital lockout state machine.
enum class SourceGateTryStatus : std::uint8_t {ok,guest,wrong,lock};
struct SourceGateDigitalTry {
    SourceGateTryStatus status{SourceGateTryStatus::wrong};
    std::uint32_t retry_seconds{};
    std::uint8_t wrong{};
    std::uint64_t last_wrong{};
    std::uint64_t lockout_until{};
};

inline std::uint32_t source_gate_lockout_penalty(
        std::uint8_t wrong_attempts) noexcept {
    if(wrong_attempts<4u)return 30u;
    if(wrong_attempts==4u)return 60u;
    if(wrong_attempts==5u)return 120u;
    if(wrong_attempts==6u)return 240u;
    if(wrong_attempts==7u)return 480u;
    return 600u;
}

inline SourceGateDigitalTry source_gate_digital_try(
        std::uint32_t code,std::uint32_t guest_code,
        std::uint8_t wrong,std::uint64_t last_wrong,
        std::uint64_t lockout_until,std::uint32_t entry,
        std::uint64_t now_seconds,std::uint8_t lock_state,
        bool digital) noexcept {
    SourceGateDigitalTry result{};
    result.wrong=wrong;
    result.last_wrong=last_wrong;
    result.lockout_until=lockout_until;
    if(!digital || lock_state!=kSourceGateLockActive){
        result.status=SourceGateTryStatus::wrong;
        return result;
    }
    if(result.last_wrong>now_seconds){
        result.wrong=0;
        result.lockout_until=0;
        result.last_wrong=0;
    }
    if(result.lockout_until>now_seconds+700u)
        result.lockout_until=0;
    if(result.last_wrong==0){
        if(now_seconds>3600u)result.wrong=0;
    }else if(now_seconds-result.last_wrong>3600u){
        result.wrong=0;
    }
    if(result.lockout_until>now_seconds){
        result.status=SourceGateTryStatus::lock;
        const std::uint64_t wait=result.lockout_until-now_seconds;
        result.retry_seconds=wait>0xffffffffULL
            ?0xffffffffu:static_cast<std::uint32_t>(wait);
        return result;
    }
    if(code==entry){
        result.wrong=0;
        result.status=SourceGateTryStatus::ok;
        return result;
    }
    if(guest_code>0 && guest_code==entry){
        result.wrong=0;
        result.status=SourceGateTryStatus::guest;
        return result;
    }
    if(result.wrong<255u)++result.wrong;
    result.last_wrong=now_seconds;
    result.status=SourceGateTryStatus::wrong;
    if(result.wrong>=3u){
        const std::uint32_t penalty=source_gate_lockout_penalty(result.wrong);
        result.lockout_until=now_seconds+penalty;
        result.status=SourceGateTryStatus::lock;
        result.retry_seconds=penalty;
    }
    return result;
}

// Periodic battery event: battery timestamp is total minutes. The first
// tick initializes 100%; later elapsed minutes subtract
// elapsed*100/(days*1440). Zero days only refreshes the timestamp.
inline float source_gate_battery_next(
        float battery,std::uint64_t timestamp,
        std::uint64_t now_minutes,std::uint32_t battery_days) noexcept {
    if(!std::isfinite(battery))battery=0.0f;
    if(battery_days==0 || timestamp==0 || now_minutes<=timestamp)
        return battery;
    const std::uint64_t elapsed=now_minutes-timestamp;
    const double used=static_cast<double>(elapsed)*100.0/
        (static_cast<double>(battery_days)*1440.0);
    return static_cast<float>(static_cast<double>(battery)-used);
}

} // namespace minidayz::world_source
