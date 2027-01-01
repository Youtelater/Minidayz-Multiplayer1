#pragma once

#include "minidayz/source_combat.hpp"
#include "minidayz/generated/item_equipment_catalog.hpp"
#include "minidayz/unity_302_equipment.hpp"
#include "minidayz/player.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace minidayz::items {

// Step 5 extra combat rules decoded from the original Construct data:
//  - grenade launcher object 947 (events 846198092367991, 231895891849463,
//    162037744694251, 374139560228209, 780678725173507);
//  - item 244 alternate fire 5x object 227 (event 875054325568454);
//  - flamethrower item 243, fuel pack 462 / object 1390, flame bullet 1389
//    (event 135587282793853 and Molotov_damage events such as 366874236958038);
//  - fire mode toggles perk_zidong1/2/3 and burst branches 663588958587363 /
//    970279700239217 / 608318684929814;
//  - melee swing object 204 (10x21), unarmed Fist and quick 3g path
//    (spawns 2144307765286239 / 2098275646157213 / 170372186759389; torch
//    216 event 791741637642872 spawns flame bullet 1389);
//  - Player_get_hit (5825591609025338) armor and block percent rules.

// ---------------------------------------------------------------- GL / 947
struct SourceGrenadeLauncher {
    static constexpr std::uint16_t kObject = 947;
    static constexpr std::uint16_t kPoxObject = 1445;
    static constexpr std::uint16_t kPoxVisualObject = 1446;
    static constexpr std::uint16_t kPoxAmmo = 794;
    static constexpr std::uint16_t kFragmentObject = 273;
    static constexpr float kSpeed = 350.0f;
    static constexpr int kFragments = 12;
    static constexpr float kFragmentDamage = 45.0f;
    static constexpr int kFragmentSpread = 4;
    static constexpr float kFragmentArcDegrees = 90.0f;
    static constexpr float kMaxRangePx = 440.0f;
};
constexpr bool source_gl_launcher(std::uint16_t item) noexcept {
    return item == 230 || item == 234;
}
constexpr bool source_gl_alt_weapon(std::uint16_t item) noexcept {
    // 184 OTs-14 Groza alternate fire 162037744694251; 244 Romero alternate
    // fire is the 5x227 path (875054325568454), not object 947.
    return item == 184;
}
constexpr bool source_romero_alt_weapon(std::uint16_t item) noexcept {
    return item == 244 || item == 785;
}
struct SourceRomeroAlt {
    static constexpr std::uint16_t kPelletObject = 227;
    static constexpr int kPellets = 5;
    static constexpr std::uint16_t kPelletDamage = 30;
    static constexpr std::uint16_t kPelletSpeed = 700;
    static constexpr std::uint8_t kPelletHsClass = 3;
    // Verified item description: Spread 25-12, Aim Speed 3, Recoil 10,
    // Run Penalty 2. Event 875054325568454 adds dispersion_pershot once
    // after spawning the five pellets and subtracts 0.25 wear unless
    // perk_wxnj==1.
    static constexpr float kSpreadMax = 25.0f;
    static constexpr float kSpreadMin = 12.0f;
    static constexpr float kAimSpeed = 3.0f;
    static constexpr float kRecoilPerShot = 10.0f;
    static constexpr float kRunPenalty = 2.0f;
    static constexpr float kWearHundredths = 25.0f;
};
constexpr std::uint16_t source_gl_ammo(std::uint16_t item) noexcept {
    // Reload table: 230/234 use item 105 (40mm Grenade Shot) and also accept
    // Pox 794. Groza 184 launches from VOG-25 inventory (item 106,
    // Check_gl_avalible) while its magazine uses 9x39 item 101.
    return (item == 230 || item == 234) ? 105 : 0;
}
constexpr bool source_gl_pox_round(std::uint16_t loaded_ammo) noexcept {
    return loaded_ammo == SourceGrenadeLauncher::kPoxAmmo;
}
// Alternate-fire arming calls Check_ammo_inventory(item) -> item_activate.
// Item 106 branch 272857519327106 (weapon 1030.v16==184) and item 17
// branch 630066337543509 consume one round from the inventory stack, set
// G21=1, call Mag_reload(2,2) and Check_gl_avalible. A G21==1 re-arm is
// rejected as Mismatch (131065476074953).
constexpr std::uint16_t source_alt_arm_ammo(std::uint16_t item) noexcept {
    if (source_gl_alt_weapon(item)) return 106;
    if (source_romero_alt_weapon(item)) return 17;
    return 0;
}

// ------------------------------------------------------------- flamethrower
struct SourceFlamethrower {
    static constexpr std::uint16_t kWeaponItem = 243;
    static constexpr std::uint16_t kFuelPackItem = 462;
    static constexpr std::uint16_t kFuelPackObject = 1390;
    static constexpr std::uint16_t kFlameBulletObject = 1389;
    static constexpr std::uint16_t kVisualObject = 904;
    static constexpr std::uint16_t kGasolineItem = 53;
    static constexpr std::uint16_t kDamage = 10;
    static constexpr float kSpeed = 400.0f;
    static constexpr float kSpawnInterval = 0.01f;
    static constexpr float kFuelPerTick = 0.1f;
    static constexpr float kStartFuel = 100.0f;
    static constexpr float kMaxFuel = 200.0f;
    static constexpr float kRefuelChunk = 25.0f;
    static constexpr float kFireDamage = 15.0f;
    static constexpr float kFireInterval = 0.1f;
    static constexpr float kMaxRangePx = 440.0f;
    static constexpr std::uint16_t kFuelChoices[6] = {25, 25, 50, 50, 75, 100};
};
constexpr bool source_weapon_needs_fuel_pack(std::uint16_t item) noexcept {
    return item == SourceFlamethrower::kWeaponItem;
}
// Events 1390 var6 writes (135587282793853) and 499789423323479 clamp.
inline float source_fuel_after_tick(float fuel) noexcept {
    return std::max(0.0f, fuel - SourceFlamethrower::kFuelPerTick);
}
// Events 238884169841604 / 900690604972645 / 596410466651477 /
// 295537143132021: Gasoline Can use pours its param1 fuel into object 1390
// var6 in 25-unit steps, capped at 200. The can keeps the rest: item 53
// condition 100 is 4 uses of 25 (l_eng_items "Uses: 4").
struct SourceRefuelResult {
    float fuel{};
    float can_fuel{};
    float poured{};
};
inline SourceRefuelResult source_fuel_refuel_once(
        float fuel, float can_fuel) noexcept {
    fuel = std::max(0.0f, std::min(SourceFlamethrower::kMaxFuel, fuel));
    can_fuel = std::max(0.0f, can_fuel);
    const float room = SourceFlamethrower::kMaxFuel - fuel;
    const float poured = std::max(0.0f,
        std::min(SourceFlamethrower::kRefuelChunk, std::min(can_fuel, room)));
    return {fuel + poured, can_fuel - poured, poured};
}
inline float source_fuel_refuel(float fuel, float can_fuel) noexcept {
    return source_fuel_refuel_once(fuel, can_fuel).fuel;
}

// --------------------------------------------------------------- fire modes
enum class SourceFireModeGroup : std::uint8_t { none, an94, m16, famas };
// Original toggle parents: P181.v1 categories 31 (item 188), 33/40 (M16
// items 191 and 198) and 44 (FAMAS item 232).
constexpr SourceFireModeGroup source_fire_mode_group(std::uint16_t item) noexcept {
    switch (item) {
    case 188: return SourceFireModeGroup::an94;
    case 191: case 198: return SourceFireModeGroup::m16;
    case 232: return SourceFireModeGroup::famas;
    default: return SourceFireModeGroup::none;
    }
}
// Source l_eng_ui.xml text 510 "Full-auto mode" / 511 "Semi / burst mode"
// used by the old weapon submenu action (Call_sub_menu 384527002489662 /
// 708499472355497). Unity 3.0.2 removes the "moshi" row from both
// Call_sub_menu events, so the submenu no longer offers this action.
// source_fire_mode_action_label remains for combat feedback and old callers;
// source_fire_mode_submenu_label is the Unity 3.0.2 submenu result.
// Wiring note: source/main.cpp still adds the submenu row from
// source_fire_mode_action_label and must switch to the submenu helper.
inline const char* source_fire_mode_action_label(std::uint16_t item,
        bool is_auto) noexcept {
    if (source_fire_mode_group(item) == SourceFireModeGroup::none)
        return nullptr;
    return is_auto ? "Semi / burst mode" : "Full-auto mode";
}
inline const char* source_fire_mode_submenu_label(std::uint16_t item,
        bool is_auto) noexcept {
    (void)item;
    (void)is_auto;
    return nullptr;
}
class SourceFireModeState {
public:
    static constexpr float kBurstSpacingSeconds = 0.05f; // Wait loopindex*0.05
    void clear() noexcept { an94_ = m16_ = famas_ = false; }
    bool toggle(std::uint16_t item) noexcept {
        switch (source_fire_mode_group(item)) {
        case SourceFireModeGroup::an94: an94_ = !an94_; return true;
        case SourceFireModeGroup::m16: m16_ = !m16_; return true;
        case SourceFireModeGroup::famas: famas_ = !famas_; return true;
        default: return false;
        }
    }
    bool is_auto(std::uint16_t item) const noexcept {
        switch (source_fire_mode_group(item)) {
        case SourceFireModeGroup::an94: return an94_;
        case SourceFireModeGroup::m16: return m16_;
        case SourceFireModeGroup::famas: return famas_;
        default: return false;
        }
    }
    // Burst branches set Ammoleft = 2 if G3 > 1 else 1 (AN-94), and
    // 3/2/1 by remaining G3 (M16, FAMAS), then Repeat Ammoleft.
    std::uint8_t burst_size(std::uint16_t item, std::uint8_t loaded) const noexcept {
        if (!loaded || !is_auto(item)) return 1;
        switch (source_fire_mode_group(item)) {
        case SourceFireModeGroup::an94: return std::min<std::uint8_t>(2, loaded);
        case SourceFireModeGroup::m16:
        case SourceFireModeGroup::famas: return std::min<std::uint8_t>(3, loaded);
        default: return 1;
        }
    }
private:
    bool an94_{}, m16_{}, famas_{};
};

// ------------------------------------------------------------------- melee
struct SourceMeleeSwing {
    static constexpr std::uint16_t kObject = 204;
    static constexpr float kWidth = 10.0f;   // Object 204 size 10x21
    static constexpr float kHeight = 21.0f;
    static constexpr float kCenterDistance = 34.0f;
    static constexpr float kTargetRadius = 12.0f;
    static constexpr float kVisualSeconds = 0.2f;
    static constexpr std::uint16_t kFistBaseDamage = 10;
    // Unity 3.0.2 update: object 204 var0 is 40 (event 6326427994993125)
    // and Wpn_cooldown is 0.8s (event 6297524523477955); old values were 50 and 1.5s.
    static constexpr std::uint16_t kQuick3gBaseDamage = 40;
    static constexpr float kQuick3gCooldownMs = 800.0f;
};
// Rotated 10x21 rectangle placed along the facing direction. The original
// 204 sprite is spawned at crosshair 507; the native port uses the player's
// decoded facing ray as the aim point.
inline bool source_melee_arc_contains(float dx, float dy, float facing_angle,
                                      float target_radius =
                                          SourceMeleeSwing::kTargetRadius) noexcept {
    const float c = std::cos(facing_angle), s = std::sin(facing_angle);
    const float along = dx * c + dy * s;
    const float side = -dx * s + dy * c;
    return std::fabs(along - SourceMeleeSwing::kCenterDistance) <=
               SourceMeleeSwing::kHeight * 0.5f + target_radius &&
           std::fabs(side) <=
               SourceMeleeSwing::kWidth * 0.5f + target_radius;
}
// Quick-pistol 3g (item 244/785) uses P4 category 18 var0 40 in Unity 3.0.2;
// unarmed Fist has no category branch and keeps object 204 template var0 10.
constexpr std::uint16_t source_melee_base_override(std::uint16_t item) noexcept {
    if (item == 244 || item == 785) return SourceMeleeSwing::kQuick3gBaseDamage;
    if (item == 0) return SourceMeleeSwing::kFistBaseDamage;
    return 0;
}
// Unity 3.0.2 Melee_2_auto children 8638551322453103 and 692888748279660:
// Puncher (perk_meleeatk >= 1) SETs global Crit_bonus=10; gloves with
// perk_shoutao in {3,5} (Padded Gloves 1416 / Combat Gloves 137) run next
// and SET Crit_bonus=5, replacing that Puncher value for the swing.
constexpr unsigned source_melee_crit_bonus(std::uint8_t glove_perk,
        std::uint8_t puncher_level) noexcept {
    if (glove_perk == 3u || glove_perk == 5u) return 5u;
    return puncher_level >= 1u ? 10u : 0u;
}
inline SourceMeleeHit source_melee_hit_with_override(
        std::uint16_t item, const SourceMeleeStats* stats,
        float damage_unit, float crit_unit, std::uint8_t puncher_level,
        int crit_bonus = -1) noexcept {
    const std::uint16_t override_damage = source_melee_base_override(item);
    if (override_damage && item != 0) {
        SourceMeleeHit hit{};
        const float base = static_cast<float>(override_damage);
        const float clamped = std::max(0.0f, std::min(1.0f, damage_unit));
        const float quarter = base * 0.25f;
        hit.damage = std::max(0.0f,
            std::floor(base + (-quarter + 2.0f * quarter * clamped)));
        unsigned chance = stats ? stats->crit_percent : 25u;
        chance += crit_bonus >= 0
            ? static_cast<unsigned>(crit_bonus)
            : (puncher_level >= 1u ? 10u : 0u);
        if (chance > 100u) chance = 100u;
        const float crit_clamped =
            std::max(0.0f, std::min(0.999999f, crit_unit));
        hit.critical =
            static_cast<unsigned>(std::floor(crit_clamped * 100.0f)) < chance;
        if (hit.critical) {
            hit.damage += hit.damage;
            if (puncher_level >= 2u)
                hit.damage += std::floor((hit.damage / 100.0f) * 30.0f);
        }
        return hit;
    }
    if (item == 0) {
        SourceMeleeHit hit{};
        const float base = static_cast<float>(SourceMeleeSwing::kFistBaseDamage);
        const float clamped = std::max(0.0f, std::min(1.0f, damage_unit));
        const float quarter = base * 0.25f;
        hit.damage = std::max(0.0f,
            std::floor(base + (-quarter + 2.0f * quarter * clamped)));
        hit.critical = false;
        return hit;
    }
    if (stats) return source_melee_hit(item, *stats, damage_unit, crit_unit,
                                       puncher_level, crit_bonus);
    return {};
}

// ------------------------------------------------------------ player damage
// Player_get_hit armor category variables P181.v7 (helmet), v17 (outerwear),
// v19 (pants), v11 (vest). Categories are decoded from the original pickup
// equip events (object -> item map in item_behavior_trace.json).
struct SourceEquipCategoryRow {
    std::uint16_t item;
    std::uint8_t category;
};
inline constexpr SourceEquipCategoryRow kSourceHelmetCategories[] = {
    {250,11},{251,2},{252,1},{253,1},{254,5},{255,7},{256,4},{257,8},
    {258,6},{259,3},{260,12},{261,13},{262,14},{263,15},{264,16},{265,17},
    {266,18},{267,19},{268,20},{269,21},{270,22},{271,23},{272,24},{273,25},
    {274,26},{275,27},{276,28},{277,29}
};
inline constexpr SourceEquipCategoryRow kSourceOuterwearCategories[] = {
    {350,11},{352,2},{353,7},{354,8},{355,10},{356,4},{357,5},{358,9},
    {359,13},{360,12},{361,14},{362,15},{363,16},{364,17},{365,18},{366,19},
    {367,20},{368,21}
};
inline constexpr SourceEquipCategoryRow kSourcePantsCategories[] = {
    {300,1},{301,2},{302,3},{303,4},{304,6},{305,5},{306,7},{307,8}
};
// Vest names from Player_get_hit equip events: bulletproof vest 1, assault
// vest 2, press vest 3, high capacity vest 4, soviet_vest 6, m vest 9.
inline constexpr SourceEquipCategoryRow kSourceVestCategories[] = {
    {404,1},{402,2},{401,3},{403,4},{405,6},{408,9}
};
constexpr std::uint8_t source_equip_category(
        const SourceEquipCategoryRow* rows, std::size_t count,
        std::uint16_t item) noexcept {
    for (std::size_t i = 0; i < count; ++i)
        if (rows[i].item == item) return rows[i].category;
    return 0;
}
constexpr std::uint8_t source_helmet_category(std::uint16_t item) noexcept {
    const auto category = source_equip_category(kSourceHelmetCategories,
        sizeof(kSourceHelmetCategories)/sizeof(kSourceHelmetCategories[0]), item);
    if (category) return category;
    const auto* row = unity_302_equipment_row(item);
    return row && row->slot == kUnity302EquipSlotHead ? row->player_var : 0;
}
constexpr std::uint8_t source_outerwear_category(std::uint16_t item) noexcept {
    return source_equip_category(kSourceOuterwearCategories,
        sizeof(kSourceOuterwearCategories)/sizeof(kSourceOuterwearCategories[0]), item);
}
constexpr std::uint8_t source_pants_category(std::uint16_t item) noexcept {
    return source_equip_category(kSourcePantsCategories,
        sizeof(kSourcePantsCategories)/sizeof(kSourcePantsCategories[0]), item);
}
constexpr std::uint8_t source_vest_category(std::uint16_t item) noexcept {
    const auto category = source_equip_category(kSourceVestCategories,
        sizeof(kSourceVestCategories)/sizeof(kSourceVestCategories[0]), item);
    if (category) return category;
    const auto* row = unity_302_equipment_row(item);
    return row && row->slot == kUnity302EquipSlotVest ? row->player_var : 0;
}

// Player_get_hit base def_percent from the active melee / quick 18 item.
constexpr int source_player_parry_percent(std::uint8_t category,
                                          bool perk_dianju) noexcept {
    switch (category) {
    case 7: case 8: case 9: return 5;
    case 3: case 4: case 6: case 12: return 15;
    case 1: case 5: case 15: case 17: return 25;
    case 2: case 10: case 11: case 16: return 35;
    case 18: return 20;
    case 19: return perk_dianju ? 40 : 0;
    default: return 0;
    }
}
struct SourcePlayerHitInput {
    bool bullet{};
    std::uint8_t helmet_category{};
    std::uint8_t outerwear_category{};
    std::uint8_t vest_category{};
    std::uint8_t pants_category{};
    std::uint8_t active_melee_category{};
    bool quick_category_18{};
    bool perk_dianju{};
    bool perk_pilao_2{};
    bool has_item_1024{};
    bool perk_ssxs_1{};
    bool perk_shoutao_2{};
    // Unity 3.0.2 Work Boots item 1413 / perk_xie==3 adds block +5.
    bool perk_xie_3{};
    bool bayonet_attached{};
    std::uint8_t perk_meleedef{};
};
inline int source_player_def_percent(const SourcePlayerHitInput& in) noexcept {
    // Incoming bullet branch 466569700463853 resets def_percent to zero.
    if (in.bullet) return 0;
    int def = 0;
    def += source_player_parry_percent(in.active_melee_category,
                                       in.perk_dianju);
    if (in.quick_category_18) def += 20;
    switch (in.helmet_category) {
    case 3: case 20: case 2: case 25: case 26: case 27: case 28:
    case 31: case 32: case 38: case 39: case 40: case 41: case 42:
    case 43: case 44: case 45: case 46: case 47: case 49: case 50:
    case 51: case 52: case 53: case 54: case 55: case 56: case 57:
    case 58:
        def += 5; break;
    case 61: def += 8; break;
    case 62: def += 9; break;
    case 1: case 15: case 21: case 22: case 29: case 48: case 63:
        def += 10; break;
    case 59: case 60: def += 12; break;
    case 19: def += 15; break;
    default: break;
    }
    switch (in.outerwear_category) {
    case 8: case 17: case 20: def += 5; break;
    case 10: def += 10; break;
    case 21: def += 15; break;
    default: break;
    }
    switch (in.pants_category) {
    case 7: case 8: def += 5; break;
    case 4: def += 10; break;
    default: break;
    }
    switch (in.vest_category) {
    case 2: case 3: case 4: def += 5; break;
    case 1: case 5: case 6: case 11: case 17: def += 10; break;
    case 9: case 12: def += 15; break;
    default: break;
    }
    if (in.perk_pilao_2) def -= 20;
    if (in.has_item_1024) def += 20;
    if (in.perk_ssxs_1) def += 20;
    // Unity 3.0.2 event 317509797733106: glove perk_shoutao in {2,5,6}
    // adds block +5. Event 978003234628706: Work Boots perk_xie==3 adds +5.
    if (in.perk_shoutao_2) def += 5;
    if (in.perk_xie_3) def += 5;
    // Unity 3.0.2 event 360934851139562: equipped bayonet adds +10 block.
    if (in.bayonet_attached) def += 10;
    if (in.perk_meleedef == 1) def += 5;
    else if (in.perk_meleedef >= 2) def += 15;
    return def;
}
// Dealt_damage = param1 - v24 - v23 - v26 - v25, then event 560999510356077
// raises any value below 1 to 2.
inline float source_player_hit_damage(float incoming,
                                      const PlayerArmorProtection& armor) noexcept {
    if (!(incoming > 0.0f)) return 0.0f;
    const float flat = std::max(0.0f, armor.helmet) +
                       std::max(0.0f, armor.outerwear) +
                       std::max(0.0f, armor.vest) +
                       std::max(0.0f, armor.pants);
    const float dealt = incoming - flat;
    return dealt < 1.0f ? 2.0f : dealt;
}
// Event 507277126763612: def_percent < random(0,100) applies damage; else
// the attack is deflected (spark object 802, no health loss).
inline bool source_player_hit_lands(int def_percent, float random_0_100) noexcept {
    return static_cast<float>(def_percent) < random_0_100;
}

// --------------------------------------------------- bipod (perk_gunjiaojia)
// Events 821158120822186 (Every 1 s adds perk_gunjiaojia_time while not
// moving, weapon var3==1 primary firearm, perk_gunjiaojia==0, perk_cn==0),
// 489033732785477 (time>=4 and perk_cn==0: timer=0, perk_gunjiaojia=1),
// 105203357334643 (moving and active: active=0) and 918617200427244 (active
// and weapon aim code not one of 22/39/30/44/49/50/53: timer=0, active=0).
// Unity 3.0.2 adds aim codes 64 and 65 to the allowed list (event 918617200427244).
// set_wpn_dispersion_f 413031251531079 multiplies dispersion_pershot by 0.2
// while perk_gunjiaojia==1 (event 811521373369041).
constexpr bool source_bipod_aim_code(std::uint8_t code) noexcept {
    return code == 22 || code == 39 || code == 30 || code == 44 ||
           code == 49 || code == 50 || code == 53 ||
           code == 64 || code == 65;
}
class SourceBipodState {
public:
    static constexpr std::uint8_t kStandTicks = 4;
    void reset() noexcept { timer_=0; second_=0.0f; active_=false; }
    bool active() const noexcept { return active_; }
    std::uint8_t timer() const noexcept { return timer_; }
    void update(float dt,bool primary_firearm,bool moving,bool in_vehicle,
                std::uint8_t aim_code) noexcept {
        if (active_ && moving) active_=false;
        if (active_ && !source_bipod_aim_code(aim_code)) {
            active_=false;
            timer_=0;
        }
        if (!std::isfinite(dt) || !(dt>0.0f)) return;
        second_+=dt;
        while (second_>=1.0f) {
            second_-=1.0f;
            if (primary_firearm && !moving && !active_ && !in_vehicle &&
                timer_<255) ++timer_;
            if (timer_>=kStandTicks && !in_vehicle) {
                timer_=0;
                active_=source_bipod_aim_code(aim_code);
            }
        }
    }
private:
    std::uint8_t timer_{};
    float second_{};
    bool active_{};
};

// ------------------------------------------------------ fatigue (perk_pilao)
// Timer_ALL tick 3025805513527444: 853359980490513 sets perk_pilao=1 when
// perk_xgzz (World Rule: Blood Bath) is active and Timer_ALL>=1140 (19:00);
// 938478289326891 sets perk_pilao=2 during 360<=Timer_ALL<420 (06:00-06:59).
// 944079452724415 subtracts 10 from PlayerBase var3 (speed) and sets the
// Grayscale effect to 20 (source_fatigue_grayscale). Resets: bed button
// 422434553865245 at sleep start (only while perk_xieyue==0), GotoSleep
// 927813765637396, energy drink 435941792839578 and Restart_game
// 3763965325798157. There is no Resolve item in l_eng_items; the earlier
// tracker label for 3763965325798157 was wrong.
class SourceFatigueState {
public:
    static constexpr std::uint16_t kEveningStart = 1140;
    static constexpr std::uint16_t kMorningStart = 360;
    static constexpr std::uint16_t kMorningEnd = 420;
    void reset() noexcept { level_=0; }
    std::uint8_t level() const noexcept { return level_; }
    bool fatigued() const noexcept { return level_==2; }
    void tick(bool blood_bath_rule,unsigned timer_all) noexcept {
        if (blood_bath_rule && timer_all>=kEveningStart && level_==0)
            level_=1;
        if (level_==1 && timer_all>=kMorningStart && timer_all<kMorningEnd)
            level_=2;
    }
private:
    std::uint8_t level_{};
};
constexpr float source_fatigue_speed_penalty(std::uint8_t level) noexcept {
    return level==2 ? 10.0f : 0.0f;
}

// ------------------------------------------------------- shot particles
// Objects 523 (shell casing), 524 (12 cal shell), 526 (muzzle dust), 527
// (muzzle flash) and 591 (ground hit). 523/524 Default animation has 7 frames
// at 10 fps non-looping; 527 Default has 3 frames at 24 fps (firing events
// 8640466895600329 / 9289823164139154 / 141155770583269, destroyed on
// animation finished by 6160644876156223); 591 a1 has 6 frames
// at 10 fps (Range_destroy children 4409896220240209 / 422269110892851 /
// 3748289937195899). 526 is a particle plugin object (one frame of
// images/muzzle_dust.png) with no exported lifetime.
struct SourceShotParticleSpec {
    std::uint16_t object;
    std::uint8_t frames;
    float frames_per_second;
    bool shell;
};
inline constexpr SourceShotParticleSpec kSourceShotParticles[] = {
    {523,7,10.0f,true},
    {524,7,10.0f,true},
    {526,1,0.0f,false},
    {527,3,24.0f,false},
    {591,6,10.0f,false},
};
// Shotgun firing events spawn object 524 instead of 523; item 17 is the
// original 12 Cal Ammo used by those weapons.
constexpr std::uint16_t source_shell_object(std::uint16_t ammo) noexcept {
    return ammo == 17u ? 524u : 523u;
}
inline const SourceShotParticleSpec* source_shot_particle_spec(
        std::uint16_t object) noexcept {
    for(const auto& spec:kSourceShotParticles)
        if(spec.object==object)return &spec;
    return nullptr;
}
// 523/524/527/591 animation length from the decoded frames and fps.
inline float source_shot_particle_lifetime(std::uint16_t object) noexcept {
    const auto* spec=source_shot_particle_spec(object);
    if(!spec || !(spec->frames_per_second>0.0f))return 0.0f;
    return static_cast<float>(spec->frames)/spec->frames_per_second;
}
inline std::uint32_t source_shot_particle_frame(std::uint16_t object,
        float age) noexcept {
    const auto* spec=source_shot_particle_spec(object);
    if(!spec || spec->frames<=1u || !(spec->frames_per_second>0.0f))return 0u;
    if(!(age>0.0f))return 0u;
    const std::uint32_t frame=static_cast<std::uint32_t>(
        age*spec->frames_per_second);
    return frame<spec->frames?frame:
        static_cast<std::uint32_t>(spec->frames-1u);
}

// NPC_get_damage body (event 865556630856137) dispatches param0 by the
// overlapped NPC object and writes param2 (damage) to its variable. All six
// walker bodies belong to damage family 1062; the switch branches are:
// 491742047374310 (fs_buff NOT active): damage * byt_hp;
// 392876742857508 (fs_buff active): damage * 0.5 * byt_hp.
// Unity 3.0.2 also multiplies both branches by 0.75 when the 1062 actor
// instance variable 3 equals 31 (condition 1062.var3 == 31).
// Only 1062 (param0 3), 716 (4), 849 (5) and 934 (12) scale damage.
constexpr std::uint16_t source_npc_damage_family(
        std::uint16_t npc_object) noexcept {
    switch(npc_object) {
    case 600: case 206: case 582: case 583: case 586: case 587:
        return 1062;
    default:
        return npc_object;
    }
}
constexpr float source_npc_type_damage_factor(std::uint16_t npc_type) noexcept {
    return npc_type == 31 ? 0.75f : 1.0f;
}
struct SourceNpcDamageMul { std::uint16_t object; float multiplier; };
constexpr SourceNpcDamageMul source_npc_damage_multiplier(
        std::uint16_t npc_object,bool fs_buff,float byt_hp,
        std::uint16_t npc_type = 0) noexcept {
    const auto family = source_npc_damage_family(npc_object);
    switch(family) {
    case 1062:
        return {family, byt_hp*(fs_buff?0.5f:1.0f)*
                       source_npc_type_damage_factor(npc_type)};
    case 716: case 849: case 934:
        return {family, byt_hp*(fs_buff?0.5f:1.0f)};
    default:
        return {family, 1.0f};
    }
}

// ------------------------------------- screen effects (Grayscale / Hit_effect)
// Every original layer carries two grayscale effects:
// ["grayscale","Grayscale",[0]] and ["grayscale","Hit_effect",[0]].
// Writes decoded from the original Player stats / Player_get_hit events:
//  - 944079452724415: Grayscale 20 while perk_pilao==2 (fatigue);
//  - 6090484104052963 Update_Stats child 7751202014703412: while
//    0 < Player base var15 (health) < 50, Grayscale = 50 - health
//    ([5,[0,50],[21,181,false,null,15]]); its Else 1040284189867764 writes 0;
//  - Player_get_hit branches 908305907388678, 682686209618980,
//    786774070765635 and 455693047057376 call Update_Stats, write Grayscale
//    50 and call function Hit_effect 3858777444767401 (Hit_effect = 100,
//    Wait 0.2 s, Hit_effect = 0);
//  - Death 892927892695847 / 614361148276564 (difficulty branches) and
//    985744813862478 (The_End) write Grayscale 0; Start events
//    8520771380755414 sets Hit_effect 0.
inline constexpr float kSourceFatigueGrayscale = 20.0f;
inline constexpr float kSourceLowHealthHealth = 50.0f;
inline constexpr float kSourceHitGrayscale = 50.0f;
inline constexpr float kSourceHitEffectValue = 100.0f;
inline constexpr float kSourceHitEffectSeconds = 0.2f;
constexpr float source_fatigue_grayscale(std::uint8_t level) noexcept {
    return level==2 ? kSourceFatigueGrayscale : 0.0f;
}
// Update_Stats 7751202014703412 / Else 1040284189867764.
inline float source_low_health_grayscale(float health) noexcept {
    if(!(health>0.0f) || !(health<kSourceLowHealthHealth))return 0.0f;
    return kSourceLowHealthHealth-health;
}
// Construct Grayscale mixes the layer toward gray at intensity/100. The
// native renderer draws a fixed 50% grey rectangle at that alpha instead.
inline float source_grayscale_opacity(float value) noexcept {
    return std::max(0.0f,std::min(1.0f,value/100.0f));
}
// Both grayscale effects are applied one after another by the original
// shader, so the fixed-function rectangle uses their combined mix opacity.
inline float source_screen_grayscale_opacity(float grayscale,
                                             float hit_effect) noexcept {
    const float g=source_grayscale_opacity(grayscale);
    const float h=source_grayscale_opacity(hit_effect);
    return 1.0f-(1.0f-g)*(1.0f-h);
}
class SourceScreenEffectState {
public:
    void reset() noexcept { hit_grayscale_=false; hit_effect_seconds_=0.0f; }
    // Player_get_hit hit branches set Grayscale 50 and call Hit_effect.
    void on_player_hit() noexcept {
        hit_grayscale_=true;
        hit_effect_seconds_=kSourceHitEffectSeconds;
    }
    // Update_Stats 6090484104052963 overwrites Grayscale with the low-health
    // value; the hit 50 survives only until the next Update_Stats call.
    void update_stats() noexcept { hit_grayscale_=false; }
    // Death branches 892927892695847/614361148276564/985744813862478 write 0.
    void on_player_dead() noexcept { hit_grayscale_=false; }
    void tick(float dt) noexcept {
        hit_effect_seconds_=std::max(0.0f,
            hit_effect_seconds_-std::max(0.0f,dt));
    }
    float grayscale_value(bool alive,float health,
                          std::uint8_t fatigue_level) const noexcept {
        if(!alive)return 0.0f;
        if(hit_grayscale_)return kSourceHitGrayscale;
        const float low=source_low_health_grayscale(health);
        if(low>0.0f)return low;
        return source_fatigue_grayscale(fatigue_level);
    }
    float hit_effect_value() const noexcept {
        return hit_effect_seconds_>0.0f ? kSourceHitEffectValue : 0.0f;
    }
    bool hit_grayscale() const noexcept { return hit_grayscale_; }
    float hit_effect_remaining() const noexcept { return hit_effect_seconds_; }
private:
    bool hit_grayscale_{};
    float hit_effect_seconds_{};
};

// Weekly Blood Bath night event perk_xieyue. Player stats timer ticker
// 744639604461086 sets perk_xieyue=1 when perk_xgzz==1, Timer_ALL>=1140
// and Day_survived==perk_xieyuejs. 485413767876191 clears perk_xieyue and
// sets perk_xieyuejs=Day_survived+7 while 360<=Timer_ALL<1080.
// Restart_game 3763965325798157 resets both. Timer_ALL rolls 1440->0 and
// increments Day_survived in 2114731591979627/436554923290527.
class SourceBloodBathEvent {
public:
    static constexpr unsigned kEveningStart=1140;
    static constexpr unsigned kMorningStart=360;
    static constexpr unsigned kMorningEnd=1080;
    static constexpr unsigned kPeriodDays=7;
    void reset() noexcept { active_=false; vow_day_=0; }
    bool active() const noexcept { return active_; }
    unsigned vow_day() const noexcept { return vow_day_; }
    void tick(bool blood_bath_rule,unsigned timer_all,
              unsigned day_survived) noexcept {
        if(blood_bath_rule && timer_all>=kEveningStart &&
           day_survived==vow_day_)
            active_=true;
        if(active_ && timer_all>=kMorningStart && timer_all<kMorningEnd){
            active_=false;
            vow_day_=day_survived+kPeriodDays;
        }
    }
private:
    bool active_{};
    unsigned vow_day_{};
};

// --------------------------------------------------- NPC mutation state
// perk_byt (shop perk) writes byt_hp in events 524026527516036 (CurrentLevel
// 2 -> 0.666) and 666354997251866 (CurrentLevel 4 -> 0.5); Restart_game
// 3763965325798157 resets byt_hp=1.
constexpr float source_byt_hp_for_level(bool perk_byt,int current_level) noexcept {
    if(!perk_byt) return 1.0f;
    if(current_level==2) return 0.666f;
    if(current_level==4) return 0.5f;
    return 1.0f;
}
// Player stats every-0.5s group 481937425817726 (map_fs==1) -> second record
// of 710373637744358 sets the NPC hp bar animation fs_buff and spawns 1341
// pinned to objects 1062 (var3==22), 716, 934, 849, 476, 616, 479 and 1222.
// Leave transition 368947078411327 restores "Default", so fs_buff is true
// only while map_fs is active.
constexpr bool source_npc_radiation_buff(std::uint16_t npc_object) noexcept {
    switch(npc_object){
    case 1062: case 716: case 934: case 849:
    case 476: case 616: case 479: case 1222: return true;
    default: return false;
    }
}

// ------------------------------------------------- portable vehicle perk_cn
// Event 174413933392514 (button 736, frame 6): when vehicle 1067 overlaps
// the player and the distance is below 30 px, sets Player var45=1,
// var46=1067.var151 and perk_cn=1. Exit events 115496673766182 (var0==4),
// 228888708525498 (var0==2) and 374779095558327 (var0==5) play the vehicle
// engine sound and clear perk_cn. Engine sound prefixes decoded from events
// 896781049771290/798942095431828: 1/4 uaz, 2 volga, 3/5 hammer.
inline constexpr std::uint16_t kSourceVehicleObject = 1067;
inline constexpr float kSourceVehicleEnterDistance = 30.0f;
constexpr const char* source_vehicle_engine_prefix(std::uint16_t vehicle_type) noexcept {
    switch(vehicle_type){
    case 1: case 4: return "uaz_engine_";
    case 2: return "volga_engine_";
    case 3: case 5: return "hammer_engine_";
    default: return nullptr;
    }
}
constexpr bool source_drivable_vehicle(std::uint16_t vehicle_type) noexcept {
    return source_vehicle_engine_prefix(vehicle_type)!=nullptr;
}
constexpr bool source_vehicle_enter_distance(float distance) noexcept {
    return distance<kSourceVehicleEnterDistance;
}
// perk_cn is the in-vehicle flag read by bipod events 821158120822186,
// 489033732785477 and the wall-trigger-346 sleep shelter check. Driving is
// not ported yet, so the native flag stays false.
constexpr bool source_perk_cn(bool in_drivable_vehicle) noexcept {
    return in_drivable_vehicle;
}

} // namespace minidayz::items
