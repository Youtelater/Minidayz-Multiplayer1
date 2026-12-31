#pragma once
#include <cstdint>

namespace minidayz::items {

// Unity 3.0.2 Game_events / Start events. Existing skins 1..21 keep the old
// Start kit data; new skin type 22 (King, branch 7614984114559856) has two
// diff_yh kit branches. No Start event branch spawns or grants any of the
// nine new glove/boot item IDs. Skin 22 diff_yh 0 sets the new resulting
// glove/boot perks (perk_shoutao=5, perk_xie=5) directly, and drops item 876
// Yellow King Helmet (unported Unity item) plus old items.
struct Unity302StartGrant {
    std::uint16_t item_id;
    std::uint8_t third_argument;
};

struct Unity302StartKit {
    std::uint8_t skin_type;
    std::uint8_t diff_yh;
    std::uint64_t event_uid;
    std::uint16_t skin_object;
    std::uint16_t hands_object;
    std::uint16_t ground_item_ids[5];
    std::uint8_t ground_item_conditions[5];
    std::uint8_t ground_item_count;
    Unity302StartGrant inventory_grants[6];
    std::uint8_t inventory_grant_count;
    std::uint8_t perk_neiceng1;
    std::uint8_t perk_shoutao;
    std::uint8_t perk_xie;
    std::uint8_t perk_metabolism;
    std::uint8_t perk_regen;
    std::uint8_t perk_spotter;
    std::uint8_t perk_eye;
    std::uint8_t player_bandit;
    std::uint8_t yk_buddies;
    std::uint16_t karma;
};

inline constexpr Unity302StartKit kUnity302StartKits[] = {
    // 4198795231977783: diff_yh==0 && Player_skin_type==22.
    {22, 0, 4198795231977783ULL, 2112, 85,
     {876, 358, 404, 301, 158}, {100, 100, 100, 100, 100}, 5,
     {{142, 100}, {11, 50}, {11, 50}, {11, 30}, {18, 3}, {42, 100}}, 6,
     134, 5, 5, 2, 2, 2, 2, 1, 0, 100},
    // 4799198195455563: diff_yh==1 && Player_skin_type==22.
    {22, 1, 4799198195455563ULL, 2112, 85,
     {}, {}, 0, {}, 0,
     0, 0, 0, 0, 0, 0, 0, 1, 0, 100},
};

constexpr const Unity302StartKit* unity_302_start_kit(
        std::uint8_t skin_type, std::uint8_t diff_yh) noexcept {
    for (const auto& kit : kUnity302StartKits)
        if (kit.skin_type == skin_type && kit.diff_yh == diff_yh)
            return &kit;
    return nullptr;
}

// None of the ported new glove/boot IDs appear in any Start kit.
constexpr bool unity_302_start_kit_grants_new_item(
        const Unity302StartKit& kit, std::uint16_t item_id) noexcept {
    for (std::uint8_t i = 0; i < kit.ground_item_count; ++i)
        if (kit.ground_item_ids[i] == item_id) return true;
    for (std::uint8_t i = 0; i < kit.inventory_grant_count; ++i)
        if (kit.inventory_grants[i].item_id == item_id) return true;
    return false;
}

} // namespace minidayz::items
