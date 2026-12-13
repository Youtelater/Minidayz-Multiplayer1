// Pins the item actions that are already wired to source data, so a catalog
// regeneration or a table edit cannot silently drop them. Amounts and delays
// are the decoded root Construct values; nothing here is inferred from a name.
#include "minidayz/generated/item_medical_catalog.hpp"
#include "minidayz/generated/item_repair_catalog.hpp"
#include "minidayz/generated/item_use_effect_catalog.hpp"
#include "minidayz/item_repair.hpp"
#include "minidayz/source_consume_rules.hpp"

#include <cassert>
#include <cstddef>

using namespace minidayz::items;

namespace {
bool has_effect(std::uint16_t id, float health) {
    for (std::size_t i = 0; i < kItemUseEffectDefinitionCount; ++i) {
        const auto& row = kItemUseEffectDefinitions[i];
        if (row.item_id == id && !row.secondary) return row.health == health;
    }
    return false;
}
bool has_consume(std::uint16_t id, float seconds, SourceConsumeSound sound) {
    for (const auto& row : kSourceConsumeRules)
        if (row.item_id == id && !row.secondary)
            return row.seconds == seconds && row.sound == sound;
    return false;
}
bool has_medical(std::uint16_t id, SourceMedicalAction action, float seconds) {
    for (std::size_t i = 0; i < kSourceMedicalRuleCount; ++i) {
        const auto& row = kSourceMedicalRules[i];
        if (row.item_id == id) return row.action == action && row.seconds == seconds;
    }
    return false;
}
} // namespace

int main() {
    // Food and drink stay mapped with their source values.
    assert(has_effect(1, 0.0f));    // Canned Beans
    assert(has_effect(8, 0.0f));    // Pipsi
    assert(has_consume(1, 2.0f, SourceConsumeSound::soft));
    assert(has_consume(4, 2.0f, SourceConsumeSound::crunchy));

    // Medical items keep their source action, delay and target flag.
    assert(has_medical(18, SourceMedicalAction::stop_bleeding, 2.0f));
    assert(has_medical(26, SourceMedicalAction::stop_bleeding, 5.0f));
    assert(has_medical(46, SourceMedicalAction::stop_infection, 3.0f));
    assert(has_medical(118, SourceMedicalAction::stop_bleeding, 0.1f));

    // IV bags: source event 284692480162693 waits six seconds, then heals.
    assert(has_consume(28, 6.0f, SourceConsumeSound::silent));
    assert(has_effect(28, 25.0f));
    assert(has_effect(19, 50.0f));
    // AI-2 Medkit 708 heals 50 after its source two-second action.
    assert(has_effect(708, 50.0f));
    assert(has_consume(708, 2.0f, SourceConsumeSound::vitamins));

    // Clothing repair materials keep their exact source gains.
    std::uint8_t gain = 0;
    assert(source_item_repair_gain(35, SourceRepairTarget::helmet, gain) && gain == 50);
    assert(source_item_repair_gain(39, SourceRepairTarget::vest, gain) && gain == 15);
    assert(source_item_repair_gain(122, SourceRepairTarget::pants, gain) && gain == 25);
    // Weapon repair materials decoded this pass.
    assert(source_weapon_repair_gain(36, SourceRepairTarget::firearm, gain) && gain == 25);
    assert(source_weapon_repair_gain(110, SourceRepairTarget::melee, gain) && gain == 25);
    assert(!source_weapon_repair_gain(36, SourceRepairTarget::melee, gain));
    assert(!source_weapon_repair_gain(110, SourceRepairTarget::firearm, gain));
    return 0;
}
