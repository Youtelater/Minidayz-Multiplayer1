#pragma once

#include "minidayz/source_farming_items.hpp"
#include "minidayz/source_fishing_items.hpp"
#include "minidayz/source_battery_items.hpp"
#include "minidayz/source_flare_lights_items.hpp"
#include "minidayz/source_rope_sling.hpp"
#include "minidayz/source_knife_skinning.hpp"
#include "minidayz/source_dog_sack_items.hpp"
#include "minidayz/source_weapon_case_items.hpp"
#include "minidayz/source_map_reveal_items.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>

namespace minidayz::items {

// Runtime sidecar for Step 4B source objects that native world generation
// does not place dynamically. All rule math stays in the source_* headers.
inline constexpr std::size_t kStep4bMaxFarms = 32;
inline constexpr std::size_t kStep4bMaxBerries = 32;
inline constexpr std::size_t kStep4bMaxFish = 16;
inline constexpr std::size_t kStep4bMaxGenerators = 8;
inline constexpr std::size_t kStep4bMaxAirdrops = 4;
inline constexpr std::size_t kStep4bMaxLights = 16;
inline constexpr std::size_t kStep4bMaxAnimals = 16;
inline constexpr std::size_t kStep4bMaxCorpses = 16;
inline constexpr std::size_t kStep4bMaxGroundItems = 24;
inline constexpr std::size_t kStep4bMaxCasePayloads = 32;
inline constexpr std::size_t kStep4bMaxDogGround = 16;

struct Step4bFarmSlot {
    bool active{};
    float x{}, y{};
    std::uint32_t runtime_uid{};
    SourceFarmPlot plot{};
    float grow_timer_remaining{};
    float field_tick_remaining{};
    float fade_seconds{};
};

struct Step4bBerrySlot {
    bool active{};
    float x{}, y{};
    std::uint32_t runtime_uid{};
    SourceBerryBush bush{};
    float fade_seconds{};
};

struct Step4bFishSlot {
    bool active{};
    float x{}, y{};
    std::uint16_t source_location_id{};
    std::uint8_t kind{}; // 1 pond var0, 2 ocean var1
};

struct Step4bGeneratorSlot {
    bool active{};
    float x{}, y{};
    std::int32_t state_var5{kSourceGeneratorStateInitial};
};

struct Step4bLightSlot {
    bool active{};
    float x{}, y{};
    std::uint64_t tent_uid{};
    std::uint8_t frame{};
};

struct Step4bAirdropSlot {
    bool active{};
    source_airdrop::SourceAirdropCall::Snapshot call{};
    float crate_x{}, crate_y{};
    bool crate_spawned{};
    float fall_y{};
    float fall_landing_y{};
    float fall_remaining{};
    bool falling_active{};
};

struct Step4bCorpseSlot {
    bool active{};
    float x{}, y{};
    std::uint16_t corpse_object{};
    std::uint8_t rule_index{}; // index into kSourceKnifeCorpseRules
};

struct Step4bAnimalSlot {
    bool active{};
    float x{}, y{};
    std::uint8_t species{}; // 0 chicken, 1 pig
    std::uint64_t spawn_marker_uid{};
    bool visual_linked{true};
    bool captured{};
};

struct Step4bGroundItemSlot {
    bool active{};
    float x{}, y{};
    std::uint16_t object{};
    std::uint64_t packed_payload{};
    std::uint16_t item_id{};
    std::uint8_t condition{};
    std::uint8_t fractional_loss{};
    std::uint32_t loaded_ammo{};
    std::uint8_t scope{}, silencer{}, belt{}, grip{}, launcher_loaded{};
    bool is_firearm{};
};

struct Step4bCasePayloadSlot {
    bool active{};
    std::uint64_t slot{};
    std::uint16_t item_id{};
    std::uint64_t packed_condition{};
};

struct Step4bDogGroundSlot {
    bool active{};
    std::uint64_t spawn_marker_uid{};
    SourceDogGroundItem item{};
};

struct Step4bPendingRetrieve {
    bool active{};
    float remaining{};
    float x{}, y{};
    SourceFirearmState firearm{};
    bool is_holster{};
};

struct Step4bRuntimeSnapshot {
    Step4bFarmSlot farms[kStep4bMaxFarms]{};
    Step4bBerrySlot berries[kStep4bMaxBerries]{};
    Step4bFishSlot fish[kStep4bMaxFish]{};
    Step4bGeneratorSlot generators[kStep4bMaxGenerators]{};
    Step4bAirdropSlot airdrops[kStep4bMaxAirdrops]{};
    Step4bLightSlot lights[kStep4bMaxLights]{};
    Step4bCorpseSlot corpses[kStep4bMaxCorpses]{};
    Step4bAnimalSlot animals[kStep4bMaxAnimals]{};
    Step4bGroundItemSlot ground_items[kStep4bMaxGroundItems]{};
    Step4bCasePayloadSlot case_payloads[kStep4bMaxCasePayloads]{};
    Step4bDogGroundSlot dog_ground[kStep4bMaxDogGround]{};
    Step4bPendingRetrieve pending_retrieve{};
    SourceMeleeSlingState sling{};
    SourceDogState dog{};
    SourcePistolHolsterState holster{};
    SourceHeadgearBatteryState headgear_battery{};
    std::uint16_t headgear_item_id{};
    SourceWeaponDeviceState weapon_device{};
    float battery_recharge_remaining{};
    bool battery_recharge_active{};
    bool battery_recharge_weapon{};
    float dog_x{}, dog_y{};
    MapRevealState map_reveal{};
    float map_pin_x{}, map_pin_y{};
    bool map_pin_set{};
    SourceFishingTimeline::Snapshot fishing_timeline{};
    source_christmas_lights::SourceChristmasLightsState::Snapshot lights_state{};
    float ocean_fish_timer{};
    float berry_fade_timer{};
    std::uint32_t next_runtime_uid{1};
    bool initialized{};
};

// Reset without constructing a full snapshot on the 3DS main stack.
inline bool reset_step4b_runtime(Step4bRuntimeSnapshot& target) noexcept {
    auto fresh = std::unique_ptr<Step4bRuntimeSnapshot>(
        new (std::nothrow) Step4bRuntimeSnapshot{});
    if (!fresh) return false;
    target = *fresh;
    return true;
}

inline bool valid_step4b_snapshot(const Step4bRuntimeSnapshot& s) noexcept {
    if (s.next_runtime_uid == 0) return false;
    if (s.holster.quick_pistol_class > 18) return false;
    if (s.headgear_battery.battery_charge_var3 > 100 ||
        s.headgear_battery.condition_var6 > 100 ||
        s.headgear_battery.nvg_condition_var21 > 100)
        return false;
    if (s.weapon_device.selector_var20 > 8 ||
        s.weapon_device.charge_var11 > 100)
        return false;
    for (const auto& f : s.farms) {
        if (!f.active) continue;
        if (f.plot.growth < 0 || f.plot.growth > 100000) return false;
    }
    for (const auto& a : s.animals)
        if (a.active && a.species > 1) return false;
    for (const auto& l : s.lights)
        if (l.active && l.frame > 1) return false;
    return true;
}

// Local helpers for bounded sidecar insertion. They return nullptr when full.
inline Step4bFarmSlot* add_step4b_farm(Step4bRuntimeSnapshot& s,
                                       float x, float y,
                                       std::uint8_t crop_type) noexcept;
inline Step4bBerrySlot* add_step4b_berry(Step4bRuntimeSnapshot& s,
                                         float x, float y,
                                         SourceBerryColor color) noexcept;
inline Step4bFishSlot* add_step4b_fish(Step4bRuntimeSnapshot& s,
                                       float x, float y,
                                       std::uint8_t kind,
                                       std::uint16_t location_id) noexcept;
inline Step4bGeneratorSlot* add_step4b_generator(Step4bRuntimeSnapshot& s,
                                                 float x, float y) noexcept;
inline Step4bAirdropSlot* add_step4b_airdrop(Step4bRuntimeSnapshot& s,
                                             float x, float y) noexcept;
inline Step4bLightSlot* add_step4b_light(Step4bRuntimeSnapshot& s,
                                         float x, float y,
                                         std::uint64_t tent_uid) noexcept;
inline Step4bCorpseSlot* add_step4b_corpse(Step4bRuntimeSnapshot& s,
                                           float x, float y,
                                           std::uint16_t corpse_object,
                                           std::uint8_t rule_index) noexcept;
inline Step4bAnimalSlot* add_step4b_animal(Step4bRuntimeSnapshot& s,
                                           float x, float y,
                                           std::uint8_t species,
                                           std::uint64_t spawn_marker_uid) noexcept;
inline Step4bGroundItemSlot* add_step4b_ground_item(
    Step4bRuntimeSnapshot& s, float x, float y,
    std::uint16_t object) noexcept;
inline Step4bCasePayloadSlot* find_step4b_case_payload(
    Step4bRuntimeSnapshot& s, std::uint64_t slot,
    std::uint16_t item_id) noexcept;
inline Step4bDogGroundSlot* add_step4b_dog_ground(
    Step4bRuntimeSnapshot& s, float x, float y,
    std::uint64_t spawn_marker_uid) noexcept;

inline Step4bFarmSlot* add_step4b_farm(Step4bRuntimeSnapshot& s,
                                       float x, float y,
                                       std::uint8_t crop_type) noexcept {
    for (auto& slot : s.farms) {
        if (slot.active) continue;
        slot = Step4bFarmSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.runtime_uid = s.next_runtime_uid++;
        slot.plot = {};
        slot.plot.crop_type = crop_type;
        slot.plot.grow_timer_running = true;
        slot.grow_timer_remaining = 20.0f;
        slot.field_tick_remaining = 2.0f;
        return &slot;
    }
    return nullptr;
}

inline Step4bBerrySlot* add_step4b_berry(Step4bRuntimeSnapshot& s,
                                         float x, float y,
                                         SourceBerryColor color) noexcept {
    for (auto& slot : s.berries) {
        if (slot.active) continue;
        slot = Step4bBerrySlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.runtime_uid = s.next_runtime_uid++;
        slot.bush = {color, kSourceBerryFrameEmpty};
        return &slot;
    }
    return nullptr;
}

inline Step4bFishSlot* add_step4b_fish(Step4bRuntimeSnapshot& s,
                                       float x, float y,
                                       std::uint8_t kind,
                                       std::uint16_t location_id) noexcept {
    for (auto& slot : s.fish) {
        if (slot.active) continue;
        slot = Step4bFishSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.kind = kind;
        slot.source_location_id = location_id;
        return &slot;
    }
    return nullptr;
}

inline Step4bGeneratorSlot* add_step4b_generator(Step4bRuntimeSnapshot& s,
                                                 float x, float y) noexcept {
    for (auto& slot : s.generators) {
        if (slot.active) continue;
        slot = Step4bGeneratorSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.state_var5 = kSourceGeneratorStateInitial;
        return &slot;
    }
    return nullptr;
}

inline Step4bAirdropSlot* add_step4b_airdrop(Step4bRuntimeSnapshot& s,
                                             float x, float y) noexcept {
    for (auto& slot : s.airdrops) {
        if (slot.active) continue;
        slot = Step4bAirdropSlot{};
        slot.active = true;
        slot.call = {};
        (void)x;
        (void)y;
        return &slot;
    }
    return nullptr;
}

inline Step4bLightSlot* add_step4b_light(Step4bRuntimeSnapshot& s,
                                         float x, float y,
                                         std::uint64_t tent_uid) noexcept {
    for (auto& slot : s.lights) {
        if (slot.active) continue;
        slot = Step4bLightSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.tent_uid = tent_uid;
        slot.frame = 0;
        return &slot;
    }
    return nullptr;
}

inline Step4bCorpseSlot* add_step4b_corpse(Step4bRuntimeSnapshot& s,
                                           float x, float y,
                                           std::uint16_t corpse_object,
                                           std::uint8_t rule_index) noexcept {
    for (auto& slot : s.corpses) {
        if (slot.active) continue;
        slot = Step4bCorpseSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.corpse_object = corpse_object;
        slot.rule_index = rule_index;
        return &slot;
    }
    return nullptr;
}

inline Step4bAnimalSlot* add_step4b_animal(Step4bRuntimeSnapshot& s,
                                           float x, float y,
                                           std::uint8_t species,
                                           std::uint64_t spawn_marker_uid) noexcept {
    for (auto& slot : s.animals) {
        if (slot.active) continue;
        slot = Step4bAnimalSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.species = species;
        slot.spawn_marker_uid = spawn_marker_uid;
        slot.visual_linked = true;
        return &slot;
    }
    return nullptr;
}

inline Step4bGroundItemSlot* add_step4b_ground_item(
    Step4bRuntimeSnapshot& s, float x, float y,
    std::uint16_t object) noexcept {
    for (auto& slot : s.ground_items) {
        if (slot.active) continue;
        slot = Step4bGroundItemSlot{};
        slot.active = true;
        slot.x = x;
        slot.y = y;
        slot.object = object;
        return &slot;
    }
    return nullptr;
}

inline Step4bCasePayloadSlot* find_step4b_case_payload(
    Step4bRuntimeSnapshot& s, std::uint64_t slot,
    std::uint16_t item_id) noexcept {
    Step4bCasePayloadSlot* free_slot = nullptr;
    for (auto& entry : s.case_payloads) {
        if (entry.active && entry.slot == slot && entry.item_id == item_id)
            return &entry;
        if (!entry.active && !free_slot) free_slot = &entry;
    }
    if (free_slot) {
        free_slot->active = true;
        free_slot->slot = slot;
        free_slot->item_id = item_id;
    }
    return free_slot;
}

inline Step4bDogGroundSlot* add_step4b_dog_ground(
    Step4bRuntimeSnapshot& s, float x, float y,
    std::uint64_t spawn_marker_uid) noexcept {
    for (auto& slot : s.dog_ground) {
        if (slot.active) continue;
        slot = Step4bDogGroundSlot{};
        slot.active = true;
        slot.spawn_marker_uid = spawn_marker_uid;
        slot.item = {};
        slot.item.x = x;
        slot.item.y = y;
        slot.item.state = kSourceDogItemVisibleState;
        slot.item.opacity = kSourceDogItemVisibleOpacity;
        slot.item.visible = true;
        return &slot;
    }
    return nullptr;
}

} // namespace minidayz::items
