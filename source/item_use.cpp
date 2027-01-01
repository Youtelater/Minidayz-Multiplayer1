#include "minidayz/item_use.hpp"
#include "minidayz/generated/item_use_effect_catalog.hpp"
#include "minidayz/generated/item_medical_catalog.hpp"
#include "minidayz/generated/item_secondary_crafting_catalog.hpp"
#include "minidayz/source_ammo_box_items.hpp"
#include "minidayz/unity_302_consumables.hpp"
#include "minidayz/unity_302_ammo_boxes.hpp"

#include <algorithm>
#include <iterator>

namespace minidayz::items {
namespace {

constexpr std::uint16_t kEmptyAmmoBox = 761;
constexpr std::uint16_t kFirstLoadedAmmoBox = kEmptyAmmoBox + 1;
// Each box ID represents one ammo type in the item table. A box holds ten
// loose stacks. Use releases up to one loose stack at a time.
constexpr std::uint16_t kBoxAmmoTypes[]{
    11, 12, 13, 14, 15, 16, 17, 58, 69, 100, 101, 138, 758, 105, 106
};

bool is_loaded_ammo_box(std::uint16_t item_id) noexcept {
    return item_id >= kFirstLoadedAmmoBox &&
        item_id < kFirstLoadedAmmoBox + std::size(kBoxAmmoTypes);
}

bool add_loaded_box(InventorySystem& inventory, std::size_t slot,
                    std::uint16_t item_id, std::uint16_t rounds) noexcept {
    // The existing two-byte item state survives transfers and saves.
    // For loaded boxes it stores round count in place of durability.
    const auto whole = static_cast<std::uint8_t>((rounds + 99u) / 100u);
    const auto fraction = static_cast<std::uint8_t>(whole * 100u - rounds);
    return inventory.add_to_slot(slot, item_id, 1, 0, whole, fraction);
}

} // namespace

bool is_ammo_box(std::uint16_t item_id) noexcept {
    return item_id == kEmptyAmmoBox || is_loaded_ammo_box(item_id) ||
           unity_302_is_ammo_box(item_id);
}

std::uint16_t ammo_box_rounds(const InventorySlot& box) noexcept {
    if ((!is_loaded_ammo_box(box.item_id) &&
         !unity_302_is_ammo_box(box.item_id)) || box.count != 1) return 0;
    const auto rounds = box.condition * 100u - box.fractional_loss;
    const auto* unity_row = unity_302_ammo_box_row(box.item_id);
    const auto ammo_id = unity_row
        ? unity_row->ammo_id
        : kBoxAmmoTypes[box.item_id - kFirstLoadedAmmoBox];
    const auto max_stack = unity_row
        ? unity_row->ammo_max : source_max_stack(ammo_id);
    // Older saves could contain a box item without any encoded rounds.
    return rounds <= max_stack * 10u
        ? static_cast<std::uint16_t>(rounds) : 0;
}

bool can_pack_ammo_type(std::uint16_t ammo_id, std::uint16_t box_id) noexcept {
    if (!is_ammo_box(box_id)) return false;
    if (const auto* row = unity_302_ammo_box_row(box_id))
        return ammo_id == row->ammo_id;
    if (box_id != kEmptyAmmoBox)
        return ammo_id == kBoxAmmoTypes[box_id - kFirstLoadedAmmoBox];
    return std::find(std::begin(kBoxAmmoTypes), std::end(kBoxAmmoTypes), ammo_id)
        != std::end(kBoxAmmoTypes) || unity_302_ammo_box_type_allowed(ammo_id);
}

bool pack_ammo_into_box(InventorySystem& inventory, std::size_t ammo_slot,
                        std::size_t box_slot) noexcept {
    const auto* ammo = inventory.slot(ammo_slot);
    const auto* box = inventory.slot(box_slot);
    if (!ammo || ammo->empty() || !box || box->count != 1 ||
        !can_pack_ammo_type(ammo->item_id, box->item_id)) return false;
    const auto rounds = ammo_box_rounds(*box);
    if (box->item_id != kEmptyAmmoBox && rounds == 0) return false;
    const auto capacity = static_cast<std::uint16_t>(source_max_stack(ammo->item_id) * 10u);
    const auto moving = std::min(ammo->count, static_cast<std::uint16_t>(capacity - rounds));
    if (moving == 0) return false;
    std::uint16_t loaded_id = unity_302_loaded_ammo_box_id(ammo->item_id);
    if (!loaded_id) {
        const auto* kind = std::find(std::begin(kBoxAmmoTypes), std::end(kBoxAmmoTypes),
                                     ammo->item_id);
        if (kind == std::end(kBoxAmmoTypes)) return false;
        loaded_id = static_cast<std::uint16_t>(
            kFirstLoadedAmmoBox + (kind - std::begin(kBoxAmmoTypes)));
    }
    auto candidate = inventory;
    if (!candidate.remove(ammo_slot, moving) || !candidate.remove(box_slot, 1) ||
        !add_loaded_box(candidate, box_slot, loaded_id, rounds + moving))
        return false;
    inventory = candidate;
    return true;
}

bool source_item_use_effect(std::uint16_t item_id, bool secondary,
                            ItemUseEffect& effect) noexcept {
    return source_item_use_effect(item_id, secondary, ItemUsePerks{}, effect);
}

bool source_item_use_effect_rolled(std::uint16_t item_id, bool secondary,
                                   const ItemUsePerks& perks,
                                   std::uint32_t hunger_draw,
                                   std::uint32_t thirst_draw,
                                   std::uint32_t resistance_draw,
                                   ItemUseEffect& effect) noexcept {
    effect = {};
    if (const auto* row = unity_302_consumable(item_id)) {
        if (secondary != row->secondary) return false;
        effect.hunger = row->hunger + static_cast<float>(
            unity_302_random_floor(hunger_draw, row->random_hunger_max));
        effect.thirst = row->thirst + static_cast<float>(
            unity_302_random_floor(thirst_draw, row->random_thirst_max));
        effect.resistance = -static_cast<float>(
            unity_302_random_floor(resistance_draw, row->random_resistance_max));
        if (perks.hamster_active) effect.hunger += row->hamster_hunger_bonus;
        return true;
    }
    return source_item_use_effect(item_id, secondary, perks, effect);
}

bool source_item_use_effect(std::uint16_t item_id, bool secondary,
                            const ItemUsePerks& perks,
                            ItemUseEffect& effect) noexcept {
    // A failed lookup must never leak the previous item's effect through an
    // output parameter. Callers can safely reuse one effect object per frame.
    effect = {};
    if (unity_302_consumable(item_id))
        return source_item_use_effect_rolled(item_id, secondary, perks,
                                              0u, 0u, 0u, effect);
    // Vitamins have no direct hunger/thirst/health/temp delta; their
    // source variable50 and regeneration Wait are dispatched separately.
    if(item_id==29 && !secondary)return true;
    std::size_t first = 0;
    std::size_t last = kItemUseEffectDefinitionCount;
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        const auto& row = kItemUseEffectDefinitions[middle];
        if (row.item_id < item_id ||
            (row.item_id == item_id && row.secondary < secondary))
            first = middle + 1;
        else
            last = middle;
    }
    if (first >= kItemUseEffectDefinitionCount) return false;
    const auto& row = kItemUseEffectDefinitions[first];
    if (row.item_id != item_id || row.secondary != secondary) return false;
    effect = {row.hunger, row.thirst, row.health, row.temperature};
    if (perks.hamster_active) effect.hunger += row.hamster_hunger_bonus;
    if (perks.camel_active) effect.thirst += row.camel_thirst_bonus;
    return true;
}

bool use_item_from_inventory(InventorySystem& inventory,
                             std::size_t inventory_slot,
                             PlayerSystem& player,
                             const PlayerRules& rules,
                             bool secondary, const ItemUsePerks& perks,
                             ItemUseRuntime* delayed) noexcept {
    const auto* item = inventory.slot(inventory_slot);
    if (!item || item->empty() || !player.state().alive) return false;

    if (delayed && delayed->busy()) return false;
    if (const auto factor = source_water_charge_per_unit(item->item_id)) {
        if (secondary || item->count != 1) return false;
        const auto charge = item->condition*100u-item->fractional_loss;
        if (charge <= 0) return false;
        const auto id = item->item_id;
        const auto used = std::min<unsigned>(charge, kWaterSipCharge*100u);
        const auto remaining=charge-used;
        auto next = inventory;
        if (!next.remove(inventory_slot, 1) ||
            !next.add_to_slot(inventory_slot, id, 1, 0,
                              static_cast<std::uint8_t>((remaining+99u)/100u),
                              static_cast<std::uint8_t>((100u-remaining%100u)%100u))) return false;
        const bool full_sip = used == kWaterSipCharge*100u;
        if (delayed && !delayed->begin_water_use(id, full_sip)) return false;
        inventory = next;
        if (!delayed || !full_sip)
            player.adjust_thirst(static_cast<float>(used) / (100u*factor), rules.max_thirst);
        return true;
    }
    // Original item_activate 240443286380760 subtracts 50 from the
    // MRE's instance value, retaining the half-full ration after first use.
    // The second use removes it; each use supplies the same source stats.
    if(!secondary && item->item_id==85){
        if(item->count!=1 || item->condition<50 || item->fractional_loss)return false;
        const auto remaining=static_cast<std::uint8_t>(item->condition-50);
        ItemUseEffect effect{};
        if(!source_item_use_effect(85,false,perks,effect))return false;
        auto next=inventory;
        if(!next.remove(inventory_slot,1) ||
           (remaining && !next.add_to_slot(inventory_slot,85,1,0,remaining)))return false;
        if(delayed && !delayed->begin_consuming(85,false))return false;
        inventory=next;
        return delayed || apply_source_item_use_effect(85,false,player,rules,perks);
    }
    // Root item 109 branch 388133992845847 nests three checks before it does
    // anything: no infection (var35), no bleeding (var22) and health (var15)
    // at or below 50. A failed check only writes a log line, so nothing is
    // consumed. On success it consumes the kit, waits six seconds, heals 50
    // and then calls Check_space_inventory(-1, 19).
    if(!secondary && item->item_id==ItemUseRuntime::kIVKitItemId && delayed){
        const auto& survivor=player.state();
        if(survivor.infection>0.0f || survivor.bleeding>0.0f ||
           survivor.health>ItemUseRuntime::kIVKitMaxHealth) return false;
        auto next=inventory;
        if(!next.remove(inventory_slot,1) || !delayed->begin_iv_kit()) return false;
        inventory=next;
        return true;
    }
    // Medkit 3636204879010892 uses six seconds of the source using_item
    // animation before healing; it contains no Audio.Play action.
    if(!secondary && item->item_id==ItemUseRuntime::kOriginalMedkitItemId && delayed){
        auto next=inventory;
        if(!next.remove(inventory_slot,1) || !delayed->begin_medkit())return false;
        inventory=next;
        return true;
    }
    if (is_loaded_ammo_box(item->item_id))
        return !secondary && apply_source_ammo_box_use(inventory, inventory_slot);
    if (unity_302_is_ammo_box(item->item_id))
        return !secondary && apply_unity_302_ammo_box_use(inventory, inventory_slot);
    // Original Newspapers and Scout Handbook item-activate events consume
    // one item, wait 5/10 seconds respectively and award 50/200 XP.
    // Without a scheduler, don't consume an item and discard its source XP.
    if (!secondary && (item->item_id == ItemUseRuntime::kOriginalNewspaperItemId ||
                       item->item_id == ItemUseRuntime::kOriginalScoutHandbookItemId)) {
        if (!delayed) return false;
        const auto item_id = item->item_id;
        const auto before = inventory.snapshot();
        if (!inventory.remove(inventory_slot, 1)) return false;
        if (!delayed->begin_reading(item_id)) {
            (void)inventory.restore(before);
            return false;
        }
        return true;
    }
    // Original item_activate2 explicitly reduces the selected Rags stack
    // by three then calls Check_space_inventory(-1, Rope). The 3DS native
    // inventory transaction is atomic; source capacity/condition rules apply.
    if (secondary && item->item_id == kSourceRagsToRopeInputId) {
        if (item->count < kSourceRagsToRopeRequiredCount) return false;
        const auto before = inventory.snapshot();
        if (!inventory.remove(inventory_slot, kSourceRagsToRopeRequiredCount))
            return false;
        if (!inventory.add(kSourceRagsToRopeOutputId, 1)) {
            (void)inventory.restore(before);
            return false;
        }
        return true;
    }

    ItemUseEffect effect{};
    if (!source_item_use_effect(item->item_id, secondary, perks, effect)) {
        // These cases are not stat deltas. The original item_activate nodes
        // directly reset the player's bleeding (var 22) or infection (var 35).
        // A bandage or rags can only be used when the source bleeding flag is
        // active; tetracycline's source branch has no such prerequisite.
        if (secondary) return false;
        for (const auto& rule : kSourceMedicalRules) {
            if (rule.item_id != item->item_id) continue;
            if (rule.action == SourceMedicalAction::stop_bleeding &&
                player.state().bleeding <= 0.0f) return false;
            if (delayed) {
                // Source consumes the material before its timed Wait action.
                if (!delayed->can_begin(rule.item_id)) return false;
                const auto previous = inventory.snapshot();
                if (!inventory.remove(inventory_slot, 1)) return false;
                if (!delayed->begin(rule.item_id)) {
                    (void)inventory.restore(previous);
                    return false;
                }
            } else {
                // Compatibility helper for callers without a native event
                // scheduler; the 3DS game always supplies one.
                if (!inventory.remove(inventory_slot, 1)) return false;
                if (rule.action == SourceMedicalAction::stop_bleeding)
                    player.set_bleeding(0.0f, rules.max_bleeding);
                else if (rule.action == SourceMedicalAction::stop_infection)
                    player.set_infection(0.0f, rules.max_infection);
            }
            return true;
        }
        return false;
    }
    const auto item_id=item->item_id;
    // Source item724/725/726 Check_space_inventory(-1,132,value)
    // replaces the prepared meal with its empty container in the same
    // selected inventory cell before the animation.
    if(!secondary && (item_id==724 || item_id==725 || item_id==726)){
        const auto old=*item;
        auto next=inventory;
        if(!next.remove(inventory_slot,old.count) ||
           !next.add_to_slot(inventory_slot,132,old.count,0,old.condition,old.fractional_loss))
            return false;
        if(delayed && !delayed->begin_consuming(item_id,false))return false;
        inventory=next;
        return delayed || apply_source_item_use_effect(item_id,false,player,rules,perks);
    }
    // Construct consumes the selected stack before its Wait and updates
    // stats afterwards. Persist the pending action using the existing save
    // item-use snapshot; each mapped ID has exactly one activation variant.
    if(delayed && source_consume_rule(item_id,secondary)){
        if(!inventory.remove(inventory_slot,1))return false;
        return delayed->begin_consuming(item_id,secondary);
    }
    if (!inventory.remove(inventory_slot, 1)) return false;
    return apply_source_item_use_effect(item_id,secondary,player,rules,perks);
}

bool apply_source_item_use_effect_values(const ItemUseEffect& effect,
                                         PlayerSystem& player,
                                         const PlayerRules& rules) noexcept {
    if (effect.hunger != 0.0f && rules.max_hunger > 0.0f)
        player.adjust_hunger(effect.hunger, rules.max_hunger);
    if (effect.thirst != 0.0f && rules.max_thirst > 0.0f)
        player.adjust_thirst(effect.thirst, rules.max_thirst);
    if (effect.health > 0.0f && rules.max_health > 0.0f)
        player.heal(effect.health, rules.max_health);
    else if (effect.health < 0.0f)
        player.apply_damage(-effect.health);
    if (effect.temperature != 0.0f &&
        rules.max_temperature > rules.min_temperature)
        player.adjust_temperature(effect.temperature, rules.min_temperature,
                                  rules.max_temperature);
    return true;
}

bool apply_source_item_use_effect(std::uint16_t item_id,bool secondary,
                                  PlayerSystem& player,const PlayerRules& rules,
                                  const ItemUsePerks& perks) noexcept {
    ItemUseEffect effect{};
    if (!source_item_use_effect(item_id,secondary,perks,effect)) {
        const auto factor = source_water_charge_per_unit(item_id);
        if (!factor || secondary) return false;
        effect.thirst = static_cast<float>(kWaterSipCharge) / factor;
    }
    // Original item708 event clears bleeding after its two-second wait.
    if(item_id==708 && !secondary)player.set_bleeding(0.0f,rules.max_bleeding);
    return apply_source_item_use_effect_values(effect, player, rules);
}
} // namespace minidayz::items
