#pragma once
#include "minidayz/source_spawn_item.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

// Original Construct source facts for Flare Gun 103 and Christmas Lights 788.
// This header models source state and timing only. Rendering, sound playback,
// NPC noise reactions and world-object storage belong to the caller.
namespace minidayz::items {

namespace source_airdrop {
inline constexpr std::uint16_t kFlareGunItemId = 103;
inline constexpr std::uint64_t kFlareGunBranchUid = 470285977186907ULL;
inline constexpr std::uint64_t kFlareGunSuccessEventUid = 450032332193200ULL;
inline constexpr std::uint64_t kFlareGunNearFireEventUid = 911408526262387ULL;
inline constexpr std::uint64_t kAirdropGroupUid = 906276471810627ULL;
inline constexpr std::uint64_t kAirdropTimerEventUid = 855294688592935ULL;
inline constexpr std::uint64_t kAirdropNoiseEventUid = 191164363828124ULL;
inline constexpr std::uint64_t kFallingStopEventUid = 820586596909002ULL;
inline constexpr std::uint64_t kAirdropLootTableEventUid = 483637851273824ULL;
inline constexpr std::uint64_t kAirdropSaveEventUid = 432922065105325ULL;

inline constexpr std::uint16_t kRocketObject = 928;
inline constexpr std::uint16_t kSmokeObject = 929;
inline constexpr std::uint16_t kFlareLightObject = 261;
inline constexpr std::uint16_t kColorEffectObject = 670;
inline constexpr std::uint16_t kLandingMarkerObject = 987;
inline constexpr std::uint16_t kFallingDropObject = 711;
inline constexpr std::uint16_t kParachuteObject = 725;
inline constexpr std::uint16_t kLootCrateObject = 796;
inline constexpr std::uint16_t kHouseWallZoneObject = 346;
inline constexpr std::uint16_t kAirdropCrateType = 53;

inline constexpr float kLandingDelaySeconds = 15.0f;
inline constexpr float kNoiseDelaySeconds = 2.0f;
inline constexpr float kFlareSoundDelaySeconds = 2.0f;
inline constexpr float kNoiseRadius = 1500.0f;
inline constexpr float kRocketAngleDegrees = 270.0f;
inline constexpr float kFallingDropAngleDegrees = 90.0f;
inline constexpr float kFallingDropMarkerOffsetY = -175.0f;
inline constexpr float kHouseLandingCenterScale = 0.5f;
inline constexpr float kHouseLandingCenterOffsetY = -110.0f;

inline constexpr char kFlareGunSound[] = "flaregun_shot";
inline constexpr char kFlareThrowSound[] = "flare_throw";
inline constexpr std::uint8_t kRejectNearFireLog = 90;
inline constexpr std::uint8_t kRejectInRaidOrHouseLog = 201;

// choose(1..9, 11..16): the source list has 15 entries. Values 10 and 17 do
// not exist in the authored choose action and have no tier branch.
inline constexpr std::uint8_t kAirdropTierChoices[] =
    {1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 11u, 12u, 13u, 14u, 15u, 16u};
inline constexpr std::size_t kAirdropTierChoiceCount =
    sizeof(kAirdropTierChoices) / sizeof(kAirdropTierChoices[0]);

struct AirdropTierDrop {
    std::uint8_t tier;
    std::uint16_t item;
    std::int8_t dx;
    std::int8_t dy;
};

// Source event 483637851273824 (loot crate object 796 variable 0 == 53).
// Every Spawn_drop call passes variable1 = -1, so source_new_loot_item supplies
// the original condition/count random draws in source row order.
inline constexpr AirdropTierDrop kAirdropTierDrops[] = {
    {1u, 80u, 0, 5},
    {1u, 15u, 10, 5},
    {2u, 81u, 0, 5},
    {2u, 11u, 10, 5},
    {3u, 75u, 0, 5},
    {4u, 98u, 0, 5},
    {5u, 404u, 0, 5},
    {6u, 452u, 0, 5},
    {7u, 303u, 10, 5},
    {7u, 355u, -10, 5},
    {8u, 175u, 10, 5},
    {8u, 138u, -10, 5},
    {8u, 138u, -10, 5},
    {9u, 174u, 10, 5},
    {9u, 14u, -10, 5},
    {9u, 14u, -10, 5},
    {11u, 89u, 0, 5},
    {12u, 90u, 0, 5},
    {13u, 85u, 0, 5},
    {13u, 85u, 0, -5},
    {13u, 85u, 0, -5},
    {14u, 103u, 0, 5},
    {15u, 113u, 0, 5},
    {16u, 761u, 0, 5},
    {16u, 36u, 0, 5},
};
inline constexpr std::size_t kAirdropTierDropCount =
    sizeof(kAirdropTierDrops) / sizeof(kAirdropTierDrops[0]);

struct AirdropTierRange {
    const AirdropTierDrop* first{};
    std::size_t count{};
};

inline constexpr std::uint8_t source_airdrop_tier_choice(
    std::uint32_t draw) noexcept {
    const auto index = static_cast<std::size_t>(
        (static_cast<std::uint64_t>(draw) * kAirdropTierChoiceCount) >> 32);
    return kAirdropTierChoices[index];
}

inline constexpr AirdropTierRange source_airdrop_tier_drops(
    std::uint8_t tier) noexcept {
    std::size_t first = 0;
    while (first < kAirdropTierDropCount &&
           kAirdropTierDrops[first].tier < tier) ++first;
    std::size_t count = 0;
    while (first + count < kAirdropTierDropCount &&
           kAirdropTierDrops[first + count].tier == tier) ++count;
    return count ? AirdropTierRange{&kAirdropTierDrops[first], count}
                 : AirdropTierRange{};
}

template<class Random>
inline GroundItem source_airdrop_tier_item(const AirdropTierDrop& row,
                                           Random& random,
                                           std::uint8_t farmer_level = 0) noexcept {
    return source_new_loot_item(row.item, random, farmer_level);
}

enum class RequestReject : std::uint8_t {
    none, near_fire, in_raid, inside_house_zone346, busy
};

struct RequestContext {
    bool player_near_fire{};
    bool in_raid{};
    bool player_overlaps_house_zone346{};
};

struct RequestResult {
    bool accepted{};
    RequestReject reject{RequestReject::none};
    std::uint8_t source_log_code{};
    bool consumes_flare_gun{};
    bool spawns_rocket_928{};
    bool spawns_smoke_929_pinned_to_rocket{};
    bool spawns_light_261_pinned_to_rocket{};
    bool spawns_player_light_261{};
    bool spawns_color_effect_670{};
    bool spawns_landing_marker_987{};
    bool closes_inventory{};
    bool plays_flaregun_shot{};
    float noise_delay_seconds{};
    float landing_delay_seconds{};
    float flare_throw_sound_delay_seconds{};
};

enum class Phase : std::uint8_t { idle, landing_wait, falling, crate_present };

struct HouseLandingZone {
    float x{}, y{}, width{}, height{};
};

struct AirdropUpdate {
    bool noise_called{};
    float noise_x{}, noise_y{}, noise_radius{};
    bool plays_flare_throw_sound{};
    bool spawns_falling_drop{};
    std::uint16_t falling_object{};
    float falling_x{}, falling_y{}, falling_bullet_angle_degrees{};
};

struct CrateDrop {
    bool spawned{};
    std::uint16_t crate_object{};
    std::uint16_t crate_type{};
    float x{}, y{};
    bool spawns_parachute_725{};
    bool destroys_falling_711{};
};

struct CrateState {
    bool present{};
    bool opened{};
    std::uint16_t object{};
    std::uint16_t type{};
    float x{}, y{};
};

struct OpenResult {
    bool opened{};
    std::uint8_t tier{};
    AirdropTierDrop const* first{};
    std::size_t count{};
    bool calls_save_run_progress{};
};

// One fired flare gun. Source item 103 has no player cooldown or var21 lock;
// separate calls can exist at the same time, so the runtime owns one object
// per active flare.
class SourceAirdropCall {
public:
    struct Snapshot {
        Phase phase{Phase::idle};
        float elapsed{};
        float marker_x{}, marker_y{};
        float falling_x{}, falling_y{};
        std::uint8_t falling_var0{};
        bool noise_emitted{};
        bool throw_sound_emitted{};
        CrateState crate{};
    };
    Snapshot snapshot() const noexcept {
        return {phase_, elapsed_, marker_x_, marker_y_, falling_x_, falling_y_,
                falling_var0_, noise_emitted_, throw_sound_emitted_, crate_};
    }
    void restore(const Snapshot& s) noexcept {
        phase_ = s.phase;
        elapsed_ = s.elapsed;
        marker_x_ = s.marker_x;
        marker_y_ = s.marker_y;
        falling_x_ = s.falling_x;
        falling_y_ = s.falling_y;
        falling_var0_ = s.falling_var0;
        noise_emitted_ = s.noise_emitted;
        throw_sound_emitted_ = s.throw_sound_emitted;
        crate_ = s.crate;
    }

    RequestResult request(const RequestContext& context) noexcept {
        RequestResult result{};
        if (phase_ != Phase::idle) {
            result.reject = RequestReject::busy;
            return result;
        }
        if (context.player_near_fire) {
            result.reject = RequestReject::near_fire;
            result.source_log_code = kRejectNearFireLog;
            return result;
        }
        if (context.in_raid) {
            result.reject = RequestReject::in_raid;
            result.source_log_code = kRejectInRaidOrHouseLog;
            return result;
        }
        if (context.player_overlaps_house_zone346) {
            result.reject = RequestReject::inside_house_zone346;
            result.source_log_code = kRejectInRaidOrHouseLog;
            return result;
        }
        phase_ = Phase::landing_wait;
        elapsed_ = 0.0f;
        noise_emitted_ = false;
        throw_sound_emitted_ = false;
        result.accepted = true;
        result.consumes_flare_gun = true;
        result.spawns_rocket_928 = true;
        result.spawns_smoke_929_pinned_to_rocket = true;
        result.spawns_light_261_pinned_to_rocket = true;
        result.spawns_player_light_261 = true;
        result.spawns_color_effect_670 = true;
        result.spawns_landing_marker_987 = true;
        result.closes_inventory = true;
        result.plays_flaregun_shot = true;
        result.noise_delay_seconds = kNoiseDelaySeconds;
        result.landing_delay_seconds = kLandingDelaySeconds;
        result.flare_throw_sound_delay_seconds = kFlareSoundDelaySeconds;
        return result;
    }

    // house_zone is non-null only when landing marker 987 overlaps object 346.
    // The source branch then uses the object346 centre minus 110 on Y; the Else
    // The source Else branch uses marker X and marker Y - 175, so the drop
    // starts above the landing marker and falls down at bullet angle 90.
    AirdropUpdate advance(float delta_seconds,
                          const HouseLandingZone* overlapping_house_zone = nullptr,
                          std::uint8_t falling_var0 = 0u) noexcept {
        AirdropUpdate update{};
        if (phase_ != Phase::landing_wait || !(delta_seconds > 0.0f))
            return update;
        elapsed_ += delta_seconds;
        if (!noise_emitted_ && elapsed_ >= kNoiseDelaySeconds) {
            noise_emitted_ = true;
            update.noise_called = true;
            update.noise_x = marker_x_;
            update.noise_y = marker_y_;
            update.noise_radius = kNoiseRadius;
        }
        if (!throw_sound_emitted_ &&
            elapsed_ >= kFlareSoundDelaySeconds) {
            throw_sound_emitted_ = true;
            update.plays_flare_throw_sound = true;
        }
        if (elapsed_ >= kLandingDelaySeconds) {
            if (overlapping_house_zone) {
                falling_x_ = overlapping_house_zone->x +
                    overlapping_house_zone->width * kHouseLandingCenterScale;
                falling_y_ = overlapping_house_zone->y +
                    overlapping_house_zone->height * kHouseLandingCenterScale +
                    kHouseLandingCenterOffsetY;
            } else {
                falling_x_ = marker_x_;
                falling_y_ = marker_y_ + kFallingDropMarkerOffsetY;
            }
            falling_var0_ = falling_var0;
            phase_ = Phase::falling;
            update.spawns_falling_drop = true;
            update.falling_object = kFallingDropObject;
            update.falling_x = falling_x_;
            update.falling_y = falling_y_;
            update.falling_bullet_angle_degrees = kFallingDropAngleDegrees;
        }
        return update;
    }

    CrateDrop drop_crate_on_impact(float x, float y,
                                   bool sav_checked_equals_minus_two = false,
                                   std::uint8_t saved_falling_var0 = 0u) noexcept {
        CrateDrop drop{};
        if (phase_ != Phase::falling) return drop;
        // Event 820586 has two sav_checked branches. The normal path uses
        // crate type 53; only the source -2 branch copies object711 var0.
        crate_.present = true;
        crate_.opened = false;
        crate_.object = kLootCrateObject;
        crate_.type = sav_checked_equals_minus_two
            ? static_cast<std::uint16_t>(saved_falling_var0)
            : kAirdropCrateType;
        crate_.x = x;
        crate_.y = y;
        phase_ = Phase::crate_present;
        drop.spawned = true;
        drop.crate_object = kLootCrateObject;
        drop.crate_type = crate_.type;
        drop.x = x;
        drop.y = y;
        drop.spawns_parachute_725 = true;
        drop.destroys_falling_711 = true;
        return drop;
    }

    OpenResult open_crate(std::uint32_t draw) noexcept {
        OpenResult result{};
        if (phase_ != Phase::crate_present || !crate_.present ||
            crate_.opened || crate_.type != kAirdropCrateType)
            return result;
        crate_.opened = true;
        result.opened = true;
        result.tier = source_airdrop_tier_choice(draw);
        const auto range = source_airdrop_tier_drops(result.tier);
        result.first = range.first;
        result.count = range.count;
        result.calls_save_run_progress = true;
        return result;
    }

    // Marker 987 is created at player X/Y. The API records that point for the
    // landing offset and noise callback.
    void set_marker_position(float x, float y) noexcept {
        marker_x_ = x;
        marker_y_ = y;
    }
    float marker_x() const noexcept { return marker_x_; }
    float marker_y() const noexcept { return marker_y_; }
    Phase phase() const noexcept { return phase_; }
    float elapsed_seconds() const noexcept { return elapsed_; }
    const CrateState& crate() const noexcept { return crate_; }

private:
    Phase phase_{Phase::idle};
    float elapsed_{};
    float marker_x_{}, marker_y_{};
    float falling_x_{}, falling_y_{};
    std::uint8_t falling_var0_{};
    bool noise_emitted_{};
    bool throw_sound_emitted_{};
    CrateState crate_{};
};

} // namespace source_airdrop

namespace source_christmas_lights {
inline constexpr std::uint16_t kChristmasLightsItemId = 788;
inline constexpr std::uint64_t kChristmasLightsBranchUid = 971316749482923ULL;
inline constexpr std::uint64_t kNearFireGuardUid = 686291554227071ULL;
inline constexpr std::uint64_t kInstallEventUid = 660259700079906ULL;
inline constexpr std::uint64_t kNoTentElseUid = 143364583151780ULL;
inline constexpr std::uint64_t kDianliFunctionUid = 584694209715570ULL;
inline constexpr std::uint64_t kBunkerBranchUid = 489716579568778ULL;
inline constexpr std::uint64_t kGasLightBranchUid = 381990676814169ULL;
inline constexpr std::uint64_t kTentLightBranchUid = 715612297483444ULL;
inline constexpr std::uint64_t kGasPumpBranchUid = 781917371104148ULL;

inline constexpr std::uint16_t kTentObject = 397;
inline constexpr std::uint16_t kInstalledLightsObject = 1424;
inline constexpr std::uint16_t kGeneratorObject = 1179;
inline constexpr std::uint16_t kGasStationLightObject = 1239;
inline constexpr std::uint16_t kGasStationPumpObject = 779;
inline constexpr std::uint16_t kGasPumpGlowObject = 1181;
inline constexpr std::uint16_t kNightHaloObject = 1240;
inline constexpr std::uint16_t kBunkerEntranceObject = 785;
inline constexpr std::int16_t kGeneratorPoweredVar5 = 888;
inline constexpr std::int16_t kGeneratorUnpoweredVar5 = 404;
inline constexpr std::uint8_t kLightsOffFrame = 0u;
inline constexpr std::uint8_t kLightsOnFrame = 1u;
inline constexpr std::uint8_t kPoweredBunkerVariantFrame = 2u;
inline constexpr float kInstallWaitSeconds = 2.0f;
inline constexpr float kWpnCooldownSeconds = 2.0f;
inline constexpr float kChristmasHaloOffsetX = 5.0f;
inline constexpr float kChristmasHaloScale = 4.0f;
inline constexpr float kDefaultHaloScale = 1.0f;
inline constexpr float kDianliBunkerYThreshold = 17350.0f;
inline constexpr char kInstalledLightsLayer[] = "Buildings";
inline constexpr char kNightLayer[] = "night";
inline constexpr char kChristmasSound[] = "shengdan";
inline constexpr std::uint8_t kRejectNearFireLog = 90;
inline constexpr std::uint8_t kRejectNoTentLog = 253;

enum class InstallReject : std::uint8_t {
    none, near_fire, no_overlapping_tent397, busy
};

struct InstallRequestResult {
    bool accepted{};
    InstallReject reject{InstallReject::none};
    std::uint8_t source_log_code{};
    bool consumes_christmas_lights{};
    bool sets_player_var21{};
    bool calls_wpn_cooldown{};
    float cooldown_seconds{};
    bool waits{};
    float wait_seconds{};
    bool clears_player_var21_after_wait{};
    std::uint16_t spawn_object{};
    const char* spawn_layer{};
    bool sets_object_var0_to_tent_uid{};
    bool calls_dianli{};
};

struct InstallCompletion {
    bool spawned{};
    std::uint16_t object{};
    const char* layer{};
    float x{}, y{};
    std::uint64_t tent_uid{};
    bool clears_player_var21{};
    bool sets_object_var0_to_tent_uid{};
    bool calls_dianli{};
};

// Source item 788 requires no fire, an overlapping tent397, locks player var21,
// calls Wpn_cooldown(2), waits 2 s, clears var21, spawns 1424 on Buildings at
// the tent, stores the tent UID in 1424.var0, then calls dianli. The item has
// no 189:272 return action, so the item_activate caller removes one item 788.
class SourceChristmasLightsState {
public:
    struct Snapshot {
        bool installing{};
        bool player_var21{};
        float elapsed{};
        float cooldown_remaining{};
        std::uint64_t tent_uid{};
        float tent_x{}, tent_y{};
    };
    Snapshot snapshot() const noexcept {
        return {installing_, player_var21_, elapsed_, cooldown_remaining_,
                tent_uid_, tent_x_, tent_y_};
    }
    void restore(const Snapshot& s) noexcept {
        installing_ = s.installing;
        player_var21_ = s.player_var21;
        elapsed_ = s.elapsed;
        cooldown_remaining_ = s.cooldown_remaining;
        tent_uid_ = s.tent_uid;
        tent_x_ = s.tent_x;
        tent_y_ = s.tent_y;
    }

    InstallRequestResult request(bool player_near_fire,
                                 bool player_overlaps_tent397,
                                 std::uint64_t tent_uid,
                                 float tent_x, float tent_y) noexcept {
        InstallRequestResult result{};
        if (installing_ || cooldown_remaining_ > 0.0f) {
            result.reject = InstallReject::busy;
            return result;
        }
        if (player_near_fire) {
            result.reject = InstallReject::near_fire;
            result.source_log_code = kRejectNearFireLog;
            return result;
        }
        if (!player_overlaps_tent397) {
            result.reject = InstallReject::no_overlapping_tent397;
            result.source_log_code = kRejectNoTentLog;
            return result;
        }
        installing_ = true;
        elapsed_ = 0.0f;
        tent_uid_ = tent_uid;
        tent_x_ = tent_x;
        tent_y_ = tent_y;
        player_var21_ = true;
        cooldown_remaining_ = kWpnCooldownSeconds;
        result.accepted = true;
        result.consumes_christmas_lights = true;
        result.sets_player_var21 = true;
        result.calls_wpn_cooldown = true;
        result.cooldown_seconds = kWpnCooldownSeconds;
        result.waits = true;
        result.wait_seconds = kInstallWaitSeconds;
        result.clears_player_var21_after_wait = true;
        result.spawn_object = kInstalledLightsObject;
        result.spawn_layer = kInstalledLightsLayer;
        result.sets_object_var0_to_tent_uid = true;
        result.calls_dianli = true;
        return result;
    }

    InstallCompletion advance(float delta_seconds) noexcept {
        InstallCompletion completion{};
        if (!(delta_seconds > 0.0f)) return completion;
        if (cooldown_remaining_ > 0.0f) {
            cooldown_remaining_ -= delta_seconds;
            if (cooldown_remaining_ < 0.0f) cooldown_remaining_ = 0.0f;
        }
        if (!installing_) return completion;
        elapsed_ += delta_seconds;
        if (elapsed_ < kInstallWaitSeconds) return completion;
        installing_ = false;
        player_var21_ = false;
        completion.spawned = true;
        completion.object = kInstalledLightsObject;
        completion.layer = kInstalledLightsLayer;
        completion.x = tent_x_;
        completion.y = tent_y_;
        completion.tent_uid = tent_uid_;
        completion.clears_player_var21 = true;
        completion.sets_object_var0_to_tent_uid = true;
        completion.calls_dianli = true;
        return completion;
    }

    bool installing() const noexcept { return installing_; }
    bool player_var21_locked() const noexcept { return player_var21_; }
    float cooldown_remaining() const noexcept { return cooldown_remaining_; }
    float elapsed_seconds() const noexcept { return elapsed_; }
    std::uint64_t tent_uid() const noexcept { return tent_uid_; }

private:
    bool installing_{};
    bool player_var21_{};
    float elapsed_{};
    float cooldown_remaining_{};
    std::uint64_t tent_uid_{};
    float tent_x_{}, tent_y_{};
};

struct DianliTarget {
    std::uint64_t uid{};
    float x{}, y{};
    // True when this instance overlaps a generator1179 whose variable5 is 888.
    bool overlaps_powered_generator{};
};

struct DianliBunker {
    std::uint64_t uid{};
    float y{};
    bool overlaps_powered_generator{};
    bool var1{};
};

struct DianliFrame {
    std::uint64_t uid{};
    std::uint16_t object{};
    std::uint8_t frame{};
};

struct DianliHalo {
    std::uint64_t owner_uid{};
    std::uint16_t owner_object{};
    float x{}, y{};
    float scale{};
    bool plays_shengdan{};
};

struct DianliGlow {
    std::uint64_t pump_uid{};
    std::uint16_t object{};
    const char* layer{};
    float x{}, y{};
};

struct DianliBunkerResult {
    std::uint64_t uid{};
    bool touched{};
    int var2{};
    std::uint8_t frame{};
};

struct DianliInput {
    std::vector<DianliTarget> gas_station_lights1239;
    std::vector<DianliTarget> tent_lights1424;
    std::vector<DianliTarget> gas_pumps779;
    std::vector<DianliBunker> bunkers785;
};

struct DianliResult {
    bool resets_all_gas_light_frames{};
    bool resets_all_tent_light_frames{};
    bool destroys_all_gas_pump_glows1181{};
    bool destroys_all_night_halos1240{};
    std::vector<DianliFrame> frames;
    std::vector<DianliHalo> halos;
    std::vector<DianliGlow> pump_glows;
    std::vector<DianliBunkerResult> bunkers;
};

inline bool source_dianli_bunker_guard(float object_y) noexcept {
    return object_y > kDianliBunkerYThreshold;
}

// Original function dianli (UID 584694209715570). It first resets every 1239
// and 1424 to frame 0 and destroys all 1181/1240. Then it powers each matching
// target that overlaps generator 1179 with variable5 == 888.
inline DianliResult source_dianli(const DianliInput& input) {
    DianliResult result{};
    result.resets_all_gas_light_frames = true;
    result.resets_all_tent_light_frames = true;
    result.destroys_all_gas_pump_glows1181 = true;
    result.destroys_all_night_halos1240 = true;

    for (const auto& light : input.gas_station_lights1239) {
        const bool on = light.overlaps_powered_generator;
        result.frames.push_back({light.uid, kGasStationLightObject,
                                 on ? kLightsOnFrame : kLightsOffFrame});
        if (on) {
            result.halos.push_back({light.uid, kGasStationLightObject,
                                    light.x, light.y, kDefaultHaloScale, false});
        }
    }
    for (const auto& light : input.tent_lights1424) {
        const bool on = light.overlaps_powered_generator;
        result.frames.push_back({light.uid, kInstalledLightsObject,
                                 on ? kLightsOnFrame : kLightsOffFrame});
        if (on) {
            result.halos.push_back({light.uid, kInstalledLightsObject,
                                    light.x + kChristmasHaloOffsetX, light.y,
                                    kChristmasHaloScale, true});
        }
    }
    for (const auto& pump : input.gas_pumps779) {
        if (pump.overlaps_powered_generator) {
            result.pump_glows.push_back({pump.uid, kGasPumpGlowObject,
                                         kNightLayer, pump.x, pump.y});
        }
    }
    for (const auto& bunker : input.bunkers785) {
        DianliBunkerResult entry{bunker.uid, false, 0, 0u};
        if (source_dianli_bunker_guard(bunker.y)) {
            entry.touched = true;
            entry.var2 = 1;
            entry.frame = kPoweredBunkerVariantFrame;
            if (bunker.overlaps_powered_generator) {
                entry.var2 = 0;
                entry.frame = bunker.var1 ? 0u : 1u;
            }
        }
        result.bunkers.push_back(entry);
    }
    return result;
}

} // namespace source_christmas_lights

} // namespace minidayz::items
