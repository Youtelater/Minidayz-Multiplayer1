#pragma once

#include "minidayz/player.hpp"
#include "minidayz/generated/item_medical_catalog.hpp"
#include "minidayz/source_consume_rules.hpp"
#include "minidayz/source_water_container.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

struct ItemUseRuntimeSnapshot {
    std::uint16_t pending_medical_item_id{};
    float seconds_remaining{};
};

// The original item_activate bandage/rags/tetracycline actions consume their
// item, call Wpn_cooldown, wait 2/5/3 seconds, then clear the respective
// player instance variable. Keep that waiting action in saved game state.
class ItemUseRuntime {
public:
    // Original item_activate event 422420671955084:
    // Newspapers (49) are consumed, wait(5), then award 50 XP.
    static constexpr std::uint16_t kOriginalNewspaperItemId = 49;
    static constexpr std::uint32_t kOriginalNewspaperExperience = 50;
    static constexpr std::uint16_t kOriginalScoutHandbookItemId = 116;
    static constexpr std::uint32_t kOriginalScoutHandbookExperience = 200;
    static constexpr float kOriginalScoutHandbookSeconds = 10.0f;
    static constexpr float kOriginalNewspaperSeconds = 5.0f;
    using ExperienceGrant = bool (*)(void* user, std::uint32_t amount) noexcept;
    using ConsumeComplete = bool (*)(void* user, std::uint16_t id,
                                      bool secondary) noexcept;

    bool busy() const noexcept { return pending_.pending_medical_item_id != 0; }
    float remaining() const noexcept { return pending_.seconds_remaining; }
    ItemUseRuntimeSnapshot snapshot() const noexcept { return pending_; }
    const SourceConsumeRule* consuming() const noexcept {
        return source_consume_rule(pending_.pending_medical_item_id);
    }
    static constexpr std::uint16_t kOriginalMedkitItemId=19;
    static constexpr float kOriginalMedkitSeconds=6.0f;
    static constexpr std::uint16_t kCigarettes = 120;
    // Root item 45 branch 674154730188204: consume one syringe, then the
    // source Wait(1) keeps the using-item animation and player var21 lock.
    static constexpr std::uint16_t kAdrenaline = 45;
    static constexpr float kAdrenalineSeconds = 1.0f;
    bool begin_adrenaline() noexcept {
        if(busy())return false;
        pending_={kAdrenaline,kAdrenalineSeconds};
        return true;
    }
    // Root item 710 branch 606595127523305: consume one Stimulant, then the
    // source Wait(1) keeps player var21 locked.
    static constexpr std::uint16_t kStimulant = 710;
    static constexpr float kStimulantSeconds = 1.0f;
    bool begin_stimulant() noexcept {
        if(busy())return false;
        pending_={kStimulant,kStimulantSeconds};
        return true;
    }
    bool begin_smoking() noexcept {
        if (busy()) return false;
        pending_ = {kCigarettes, 2.0f};
        return true;
    }
    bool begin_medkit() noexcept {
        if(busy())return false;
        pending_={kOriginalMedkitItemId,kOriginalMedkitSeconds};
        return true;
    }
    // Root item 109 branch 388133992845847: consume one IV Kit, wait six
    // seconds, heal 50 and then add item 19. Only when the survivor has no
    // infection (var35), no bleeding (var22) and health (var15) at or below 50.
    static constexpr std::uint16_t kIVKitItemId=109;
    static constexpr float kIVKitSeconds=6.0f;
    static constexpr float kIVKitMaxHealth=50.0f;
    static constexpr float kIVKitHealthGain=50.0f;
    static constexpr std::uint16_t kIVKitResultItemId=19;
    bool begin_iv_kit() noexcept {
        if(busy())return false;
        pending_={kIVKitItemId,kIVKitSeconds};
        return true;
    }
    // Root item 23 subevent 309928188204689: lock the player, Wait 3, then
    // create object 262 (campfire) on the ground with three uses.
    static constexpr std::uint16_t kCampfireKitItemId=23;
    static constexpr float kCampfireDeploySeconds=3.0f;
    bool begin_campfire_deploy() noexcept {
        if(busy())return false;
        pending_={kCampfireKitItemId,kCampfireDeploySeconds};
        return true;
    }
    // Root items 24 and 125 subevents 3911002517680915 and 275024665338449:
    // consume one match/lighter, set player var21, Wpn_cooldown(3), Wait(3),
    // then light the overlapped campfire and start its Burn timer.
    static constexpr std::uint16_t kCampfireMatchItemId=24;
    static constexpr std::uint16_t kCampfireLighterItemId=125;
    static constexpr float kCampfireLightSeconds=3.0f;
    static constexpr bool campfire_light_action(std::uint16_t id) noexcept {
        return id==kCampfireMatchItemId || id==kCampfireLighterItemId;
    }
    bool begin_campfire_light(std::uint16_t id) noexcept {
        if(busy() || !campfire_light_action(id))return false;
        pending_={id,kCampfireLightSeconds};
        return true;
    }
    // Root item 747 primary branch 392360777349598 -> placement child
    // 730408513847531: player var21=1, Wpn_cooldown(2), Wait(2), create 1337.
    static constexpr std::uint16_t kC4ItemId=747;
    static constexpr float kC4PlaceSeconds=2.0f;
    bool begin_c4_place() noexcept {
        if(busy())return false;
        pending_={kC4ItemId,kC4PlaceSeconds};
        return true;
    }
    // Root item 88 branch 691460972135190: consume one Protective Case,
    // set player var21, Wpn_cooldown(1), Wait(1), then Questbox_crack.
    static constexpr std::uint16_t kProtectiveCaseItemId=88;
    static constexpr float kProtectiveCaseSeconds=1.0f;
    bool begin_protective_case() noexcept {
        if(busy())return false;
        pending_={kProtectiveCaseItemId,kProtectiveCaseSeconds};
        return true;
    }
    // Root item 749 branch 460910954182967: set player var21, Wpn_cooldown(2),
    // Wait(2), call shengdan_box, clear var21. The source branch has no
    // 189:272 return action; the item_activate caller removes the item.
    static constexpr std::uint16_t kChristmasPresentsItemId=749;
    static constexpr float kChristmasPresentsSeconds=2.0f;
    bool begin_christmas_presents() noexcept {
        if(busy())return false;
        pending_={kChristmasPresentsItemId,kChristmasPresentsSeconds};
        return true;
    }
    // Root item 82 branch 829450273651425: the Hacksaw is not consumed.
    // The source sets player var21 = 1, waits 2 seconds, then clears it.
    static constexpr std::uint16_t kHacksawItemId=82;
    static constexpr float kHacksawSeconds=2.0f;
    bool begin_hacksaw() noexcept {
        if(busy())return false;
        pending_={kHacksawItemId,kHacksawSeconds};
        return true;
    }
    // Item143 charcoal: original 484317761333424 sets charge to 100,
    // 464658495689433 adds 50. Preserve the chosen branch across the Wait.
    static constexpr std::uint16_t kCharcoalSetFull=143;
    static constexpr std::uint16_t kCharcoalAddHalf=0xfffc;
    static constexpr bool charcoal_action(std::uint16_t id) noexcept {
        return id==kCharcoalSetFull || id==kCharcoalAddHalf;
    }
    bool recharging_mask() const noexcept {
        return charcoal_action(pending_.pending_medical_item_id);
    }
    static constexpr bool can_use_charcoal(int charge) noexcept {
        return charge>=0 && charge<10000;
    }
    bool begin_charcoal(int charge) noexcept {
        if(busy() || !can_use_charcoal(charge))return false;
        pending_={charge<5000?kCharcoalAddHalf:kCharcoalSetFull,2.0f};
        return true;
    }
    static constexpr int charcoal_result(std::uint16_t id,int charge) noexcept {
        if(id==kCharcoalSetFull)return 10000;
        if(id==kCharcoalAddHalf)return std::min(10000,charge+5000);
        return charge;
    }
    bool using_item_animation() const noexcept {
        // Root item_activate 422420671955084 / 853523169384096 set
        // Sprite181.var21 for the full reading Wait; Animation_using
        // 9116540799440794 stops AltMove and selects using_item.
        return pending_.pending_medical_item_id==kOriginalNewspaperItemId ||
            pending_.pending_medical_item_id==kOriginalScoutHandbookItemId ||
            pending_.pending_medical_item_id==kOriginalMedkitItemId ||
            pending_.pending_medical_item_id==kIVKitItemId ||
            pending_.pending_medical_item_id==kProtectiveCaseItemId ||
            pending_.pending_medical_item_id==kChristmasPresentsItemId ||
            pending_.pending_medical_item_id==kC4ItemId ||
            pending_.pending_medical_item_id==kHacksawItemId ||
            medical_rule(pending_.pending_medical_item_id)!=nullptr || consuming()!=nullptr || pending_.pending_medical_item_id==kWaterCooldownOnly ||
            pending_.pending_medical_item_id==kWaterFilterCollect ||
            pending_.pending_medical_item_id==kCigarettes ||
            pending_.pending_medical_item_id==kAdrenaline ||
            pending_.pending_medical_item_id==kStimulant ||
            campfire_light_action(pending_.pending_medical_item_id) ||
            charcoal_action(pending_.pending_medical_item_id) ||
            source_water_charge_per_unit(pending_.pending_medical_item_id)!=0;
    }
    float consume_elapsed() const noexcept {
        const auto* row=consuming();
        const auto* medical=medical_rule(pending_.pending_medical_item_id);
        float reading_seconds=0.0f;
        std::uint32_t reading_experience=0;
        const bool reading=source_reading_rule(pending_.pending_medical_item_id,
                                              reading_seconds,reading_experience);
        const float duration=reading?reading_seconds:row?row->seconds:
            medical?medical->seconds:
            pending_.pending_medical_item_id==kOriginalMedkitItemId?kOriginalMedkitSeconds:
            pending_.pending_medical_item_id==kIVKitItemId?kIVKitSeconds:
            pending_.pending_medical_item_id==kProtectiveCaseItemId?kProtectiveCaseSeconds:
            pending_.pending_medical_item_id==kChristmasPresentsItemId?kChristmasPresentsSeconds:
            pending_.pending_medical_item_id==kC4ItemId?kC4PlaceSeconds:
            pending_.pending_medical_item_id==kHacksawItemId?kHacksawSeconds:
            pending_.pending_medical_item_id==kAdrenaline?kAdrenalineSeconds:
            pending_.pending_medical_item_id==kStimulant?kStimulantSeconds:
            campfire_light_action(pending_.pending_medical_item_id)?kCampfireLightSeconds:kWaterUseSeconds;
        return using_item_animation()?std::max(0.0f,duration-remaining()):0.0f;
    }
    bool begin_consuming(std::uint16_t id,bool secondary) noexcept {
        const auto* row=source_consume_rule(id,secondary);
        if(busy() || !row)return false;
        pending_={id,row->seconds};
        return true;
    }

    bool begin_water_use(std::uint16_t id, bool grant_thirst_after_wait) noexcept {
        if (busy() || !source_water_charge_per_unit(id)) return false;
        pending_ = {grant_thirst_after_wait ? id : kWaterCooldownOnly, kWaterUseSeconds};
        return true;
    }

    // glwater event 684964905768019 consumes the good filter and waits
    // two seconds before granting item 760 at charge 100.
    static constexpr std::uint16_t kWaterFilterCollect = 0xfffd;
    bool begin_filter_collection() noexcept {
        if(busy())return false;
        pending_={kWaterFilterCollect,kWaterUseSeconds};
        return true;
    }

    static const SourceMedicalRule* medical_rule(std::uint16_t item_id) noexcept {
        for (const auto& rule : kSourceMedicalRules)
            if (rule.item_id == item_id) return &rule;
        return nullptr;
    }

    bool can_begin(std::uint16_t item_id) const noexcept {
        return !busy() && medical_rule(item_id) != nullptr;
    }

    bool begin(std::uint16_t item_id) noexcept {
        const auto* rule = medical_rule(item_id);
        if (!rule || busy() || rule->seconds <= 0.0f) return false;
        pending_ = {item_id, rule->seconds};
        return true;
    }

    static bool source_reading_rule(std::uint16_t item_id, float& seconds,
                                    std::uint32_t& experience) noexcept {
        seconds = 0.0f;
        experience = 0;
        switch (item_id) {
        case kOriginalNewspaperItemId:
            seconds = kOriginalNewspaperSeconds;
            experience = kOriginalNewspaperExperience;
            return true;
        case kOriginalScoutHandbookItemId:
            seconds = kOriginalScoutHandbookSeconds;
            experience = kOriginalScoutHandbookExperience;
            return true;
        default: return false;
        }
    }

    bool begin_reading(std::uint16_t item_id) noexcept {
        float seconds = 0.0f;
        std::uint32_t experience = 0;
        if (busy() || !source_reading_rule(item_id, seconds, experience))
            return false;
        pending_ = {item_id, seconds};
        return true;
    }

    bool begin_newspaper() noexcept {
        return begin_reading(kOriginalNewspaperItemId);
    }

    void update(float seconds, PlayerSystem& player,
                ExperienceGrant award_experience = nullptr,
                void* experience_context = nullptr,
                ConsumeComplete complete_consume=nullptr,
                void* consume_context=nullptr) noexcept {
        if (!busy() || !std::isfinite(seconds) || seconds <= 0.0f)
            return;
        if (seconds < pending_.seconds_remaining) {
            pending_.seconds_remaining -= seconds;
            return;
        }
        if(const auto* row=consuming()){
            if(!complete_consume ||
               !complete_consume(consume_context,row->item_id,row->secondary)){
                pending_.seconds_remaining=0.001f;
                return;
            }
            pending_={};
            return;
        }
        if (pending_.pending_medical_item_id == kWaterCooldownOnly ||
            pending_.pending_medical_item_id == kHacksawItemId) {
            pending_ = {};
            return;
        }
        if (pending_.pending_medical_item_id == kOriginalMedkitItemId ||
            pending_.pending_medical_item_id == kIVKitItemId ||
            pending_.pending_medical_item_id == kCampfireKitItemId ||
            campfire_light_action(pending_.pending_medical_item_id) ||
            pending_.pending_medical_item_id == kProtectiveCaseItemId ||
            pending_.pending_medical_item_id == kChristmasPresentsItemId ||
            pending_.pending_medical_item_id == kC4ItemId ||
            pending_.pending_medical_item_id == kWaterFilterCollect ||
            pending_.pending_medical_item_id == kCigarettes ||
            pending_.pending_medical_item_id == kAdrenaline ||
            pending_.pending_medical_item_id == kStimulant ||
            charcoal_action(pending_.pending_medical_item_id) ||
            source_water_charge_per_unit(pending_.pending_medical_item_id)) {
            if (!complete_consume ||
                !complete_consume(consume_context,pending_.pending_medical_item_id,false)) {
                pending_.seconds_remaining = 0.001f;
                return;
            }
            pending_ = {};
            return;
        }
        float reading_seconds = 0.0f;
        std::uint32_t reading_experience = 0;
        if (source_reading_rule(pending_.pending_medical_item_id,
                                reading_seconds, reading_experience)) {
            // Do not lose a source XP award if its recipient is unavailable.
            if (!award_experience ||
                !award_experience(experience_context, reading_experience)) {
                pending_.seconds_remaining = 0.001f;
                return;
            }
            pending_ = {};
            return;
        }
        const auto* rule = medical_rule(pending_.pending_medical_item_id);
        pending_ = {};
        if (!rule) return;
        if (rule->action == SourceMedicalAction::stop_bleeding)
            player.set_bleeding(0.0f, 0.0f);
        else if (rule->action == SourceMedicalAction::stop_infection)
            player.set_infection(0.0f, 0.0f);
    }

    bool restore(const ItemUseRuntimeSnapshot& saved) noexcept {
        if (!std::isfinite(saved.seconds_remaining)) return false;
        if (saved.pending_medical_item_id == 0) {
            if (saved.seconds_remaining != 0.0f) return false;
        } else {
            float reading_seconds = 0.0f;
            std::uint32_t reading_experience = 0;
            const float max_seconds =
                saved.pending_medical_item_id==kOriginalMedkitItemId?kOriginalMedkitSeconds:
                saved.pending_medical_item_id==kIVKitItemId?kIVKitSeconds:
                saved.pending_medical_item_id==kCampfireKitItemId?kCampfireDeploySeconds:
                campfire_light_action(saved.pending_medical_item_id)?kCampfireLightSeconds:
                saved.pending_medical_item_id==kProtectiveCaseItemId?kProtectiveCaseSeconds:
                saved.pending_medical_item_id==kChristmasPresentsItemId?kChristmasPresentsSeconds:
                saved.pending_medical_item_id==kC4ItemId?kC4PlaceSeconds:
                saved.pending_medical_item_id==kHacksawItemId?kHacksawSeconds:
                saved.pending_medical_item_id==kStimulant?kStimulantSeconds:
                source_reading_rule(saved.pending_medical_item_id,
                                    reading_seconds, reading_experience)
                    ? reading_seconds
                    : medical_rule(saved.pending_medical_item_id)
                        ? medical_rule(saved.pending_medical_item_id)->seconds
                        : source_consume_rule(saved.pending_medical_item_id)
                            ? source_consume_rule(saved.pending_medical_item_id)->seconds
                            : source_water_charge_per_unit(saved.pending_medical_item_id) ||
                              saved.pending_medical_item_id == kWaterCooldownOnly ||
                              saved.pending_medical_item_id == kWaterFilterCollect ||
                              saved.pending_medical_item_id == kCigarettes ||
                              charcoal_action(saved.pending_medical_item_id)
                                ? kWaterUseSeconds : 0.0f;
            if (max_seconds == 0.0f || saved.seconds_remaining <= 0.0f ||
                saved.seconds_remaining > max_seconds)
                return false;
        }
        pending_ = saved;
        return true;
    }

    void clear() noexcept { pending_ = {}; }

private:
    // A sip can grant thirst before the wait, and a full refill has no stat
    // effect. Reuse the saved action ID field to resume that cooldown.
    static constexpr std::uint16_t kWaterCooldownOnly = 0xfffe;
    ItemUseRuntimeSnapshot pending_{};
};

} // namespace minidayz::items
