#include "minidayz/item_use.hpp"
#include "minidayz/source_survival_state.hpp"
#include "minidayz/unity_302_consumables.hpp"
#include "minidayz/source_spawn_item.hpp"
#include "minidayz/source_combat_aim.hpp"
#include <cmath>
#include "minidayz/generated/item_secondary_crafting_catalog.hpp"

#include <cassert>

using namespace minidayz;
using namespace minidayz::items;

int main() {
    {
        // Root item 109 branch 388133992845847: no infection, no bleeding
        // and health at or below 50, then six seconds and a 50 heal.
        PlayerState survivor{};
        survivor.health = 100.0f;
        PlayerSystem player(survivor);
        const PlayerRules rules{};
        const ItemUsePerks perks{};
        InventorySystem inventory;
        ItemUseRuntime action;
        assert(inventory.add(109, 1, 0, 100));
        std::size_t slot = 0;
        bool found = false;
        for (std::size_t i = 0; i < inventory.capacity(); ++i) {
            const auto* entry = inventory.slot(i);
            if (entry && !entry->empty() && entry->item_id == 109) {
                slot = i;
                found = true;
                break;
            }
        }
        assert(found);
        // Full health: the source only logs and consumes nothing.
        assert(!use_item_from_inventory(inventory, slot, player, rules, false,
                                        perks, &action));
        assert(inventory.count(109) == 1 && !action.busy());
        // Bleeding blocks it as well.
        player.state_for_setup().health = 40.0f;
        player.state_for_setup().bleeding = 1.0f;
        assert(!use_item_from_inventory(inventory, slot, player, rules, false,
                                        perks, &action));
        assert(inventory.count(109) == 1 && !action.busy());
        // Healthy survivor at 40 health: the kit is used for six seconds.
        player.state_for_setup().bleeding = 0.0f;
        player.state_for_setup().infection = 0.0f;
        assert(use_item_from_inventory(inventory, slot, player, rules, false,
                                       perks, &action));
        assert(inventory.count(109) == 0);
        assert(action.busy() && action.using_item_animation());
        assert(action.remaining() == ItemUseRuntime::kIVKitSeconds);
        std::uint16_t completed = 0;
        action.update(ItemUseRuntime::kIVKitSeconds, player, nullptr, nullptr,
            [](void* context, std::uint16_t id, bool secondary) noexcept {
                assert(!secondary);
                *static_cast<std::uint16_t*>(context) = id;
                return true;
            }, &completed);
        assert(completed == 109 && !action.busy());
    }
    {
        ItemUseRuntime action;
        assert(action.begin_smoking());
        assert(action.using_item_animation() && !action.begin_smoking());
        PlayerSystem player(PlayerState{});
        action.update(1.0f,player);
        ItemUseRuntime restored;
        assert(restored.restore(action.snapshot()));
        assert(restored.remaining()==1.0f);
        bool finished=false;
        restored.update(1.0f,player,nullptr,nullptr,
            [](void* context,std::uint16_t id,bool secondary) noexcept {
                assert(id==120 && !secondary);
                *static_cast<bool*>(context)=true;
                return true;
            }, &finished);
        assert(finished && !restored.busy());
    }
    {
        ItemUseRuntime action;
        assert(!action.recharging_mask());
        assert(!action.begin_charcoal(-1) && !action.begin_charcoal(10000));
        assert(action.begin_charcoal(4990));
        assert(action.using_item_animation() && action.remaining()==2.0f);
        assert(action.snapshot().pending_medical_item_id==ItemUseRuntime::kCharcoalAddHalf);
        ItemUseRuntime resumed;
        assert(resumed.restore(action.snapshot()));
        assert(resumed.recharging_mask());
        PlayerSystem player(PlayerState{});
        int charge=4970;
        auto complete=[](void* user,std::uint16_t id,bool secondary) noexcept {
            assert(!secondary);
            auto* value=static_cast<int*>(user);
            *value=ItemUseRuntime::charcoal_result(id,*value);
            return true;
        };
        resumed.update(1.0f,player,nullptr,nullptr,complete,&charge);
        assert(resumed.busy() && charge==4970 && resumed.consume_elapsed()==1.0f);
        resumed.update(1.0f,player,nullptr,nullptr,complete,&charge);
        assert(!resumed.busy() && charge==9970);
        assert(!resumed.recharging_mask());
        assert(resumed.begin_charcoal(5000));
        assert(resumed.snapshot().pending_medical_item_id==ItemUseRuntime::kCharcoalSetFull);
        charge=4980;
        resumed.update(2.0f,player,nullptr,nullptr,complete,&charge);
        assert(!resumed.busy() && charge==10000);
    }
    // Exact c2runtime round(random()) and ceil(random()) endpoints.
    static_assert(source_spawn_round(0,15,25)==15);
    static_assert(source_spawn_round(0xffffffffu,15,25)==25);
    static_assert(source_spawn_round(0x80000000u,15,25)==20);
    static_assert(source_spawn_ceil(0x80000000u,7)==4);
    static_assert(source_spawn_value(*source_spawn_value_rule(11),0x80000000u,2)==30);
    static_assert(source_spawn_value(*source_spawn_value_rule(11),0x80000000u,1)==20);
    {
        struct SequenceRandom {
            std::uint32_t draws[5]{};
            unsigned index{};
            std::uint32_t operator()() noexcept {assert(index<5);return draws[index++];}
        };
        SequenceRandom ammo{{0x80000000u}};
        auto stack=source_new_loot_item(11,ammo,2);
        assert(stack.item_id==11 && stack.count==30 && ammo.index==1);
        SequenceRandom battery{{0x80000000u}};
        auto charged=source_new_loot_item(22,battery);
        assert(charged.count==1 && charged.condition==55 && battery.index==1);
        SequenceRandom firearm{{0x80000000u,0u,0x80000000u}};
        auto gun=source_new_loot_item(151,firearm);
        assert(gun.condition==50 && gun.weapon.loaded.count==8 &&
               gun.weapon.loaded.ammo==12 && firearm.index==3);
        assert(valid_stored_weapon_state(gun.weapon,gun.item_id,gun.count));
        SequenceRandom bow{{0xffffffffu,0u}};
        auto crossbow=source_new_loot_item(164,bow);
        assert(crossbow.condition==25 && crossbow.weapon.loaded.ammo==52 &&
               crossbow.weapon.loaded.count==1 && bow.index==2);
        SequenceRandom farmer{{0u,0xffffffffu,0x80000000u}};
        auto bonus=source_new_loot_item(152,farmer,1);
        assert(bonus.weapon.loaded.count==4 && farmer.index==3);
    }
    // Source Spawn_drop 661617938346202 (item 243) writes only var6 and the
    // literal var3 = 1; 474096681487678 (item 245) also writes var11 from the
    // same choose list. Neither object's var11 is read by any original event,
    // so only the draws and the magazine var3 may become native item state.
    {
        struct SequenceRandom {
            std::uint32_t draws[6]{};
            unsigned index{};
            std::uint32_t operator()() noexcept {assert(index<6);return draws[index++];}
        };
        SequenceRandom flamethrower{{0xc0000000u}};
        auto flame=source_new_loot_item(243,flamethrower);
        assert(flame.item_id==243 && flame.condition==75);
        assert(flame.weapon.loaded.count==0 && flamethrower.index==1);
        SequenceRandom minigun{{0x80000000u,0u,0u,0xffffffffu}};
        auto minigun_item=source_new_loot_item(245,minigun);
        assert(minigun_item.condition==50);
        assert(minigun_item.weapon.loaded.ammo==138);
        assert(minigun_item.weapon.loaded.count==200);
        assert(minigun.index==4);
        assert(valid_stored_weapon_state(minigun_item.weapon,245,1));
        SequenceRandom farmer_minigun{{0u,0u,0u,0x80000000u,0xffffffffu}};
        auto farmer_minigun_item=source_new_loot_item(245,farmer_minigun,1);
        assert(farmer_minigun_item.weapon.loaded.ammo==138);
        assert(farmer_minigun_item.weapon.loaded.count==200);
        assert(farmer_minigun.index==5);
    }

    // Source Spawn_drop default condition pools, including duplicate weights.
    static_assert(source_initial_container_charge(53,0u)==0);
    static_assert(source_initial_container_charge(53,0x40000000u)==25);
    static_assert(source_initial_container_charge(53,0x80000000u)==50);
    static_assert(source_initial_container_charge(53,0xc0000000u)==100);
    static_assert(source_initial_container_charge(54,0xc0000000u)==75);
    static_assert(source_spawn_condition(151,0)==25);
    static_assert(source_spawn_condition(151,0x40000000u)==25);
    static_assert(source_spawn_condition(151,0x80000000u)==50);
    static_assert(source_spawn_condition(151,0xc0000000u)==75);
    static_assert(source_spawn_condition(151,0xffffffffu)==100);
    static_assert(source_spawn_condition(176,0)==50);
    static_assert(source_spawn_condition(179,0x80000000u)==75);
    static_assert(source_spawn_condition(187,0)==100);
    static_assert(source_spawn_condition(214,0xffffffffu)==0);
    static_assert(source_spawn_condition(196,0)==100);
    static_assert(source_spawn_condition(1,0)==kUseSourceItemCondition);
    {
        struct CountingRandom {
            unsigned calls{};
            std::uint32_t operator()() noexcept { ++calls;return 0x80000000u; }
        } random;
        assert(source_new_loot_condition(1,random)==kUseSourceItemCondition && random.calls==0);
        assert(source_new_loot_condition(187,random)==100 && random.calls==0);
        assert(source_new_loot_condition(196,random)==100 && random.calls==1);
        assert(source_new_loot_condition(53,random)==50 && random.calls==2);
        assert(source_new_loot_condition(151,random)==50 && random.calls==3);
    }

    // Original set_wpn_dispersion_f/p: independent primary/quick modes,
    // conditional rest value for code 28/48, and sequential modifiers.
    {
        SourceAimParameters a{};
        assert(source_aim_parameters(false,28,{},a) && a.resting==2);
        assert(source_aim_parameters(false,48,{},a) && a.resting==3);
        assert(source_aim_parameters(false,42,{},a) && a.moving==2.5f);
        assert(source_aim_parameters(false,52,{},a) && a.per_shot==.5f);
        assert(source_aim_parameters(false,24,{5,3,9,true},a));
        assert(a.maximum==22 && a.resting==6);
        assert(std::abs(a.per_shot-19*.7f*.2f)<.0001f);
        assert(std::abs(a.recovery-1.3f)<.0001f);
        assert(source_aim_parameters(true,1,{5,1,9,true},a));
        assert(a.maximum==20 && a.resting==4 && a.recovery==4 && a.per_shot==9);
        assert(!source_aim_parameters(false,0,{},a));
        assert(!source_aim_parameters(true,19,{},a));
    }

    ItemUseEffect effect{};
    assert(source_item_use_effect(1, false, effect));
    assert(effect.hunger == 30.0f && effect.thirst == 5.0f);
    assert(source_item_use_effect(8, false, effect));
    assert(effect.thirst == 30.0f);
    assert(source_item_use_effect(19, false, effect));
    assert(effect.health == 50.0f);
    assert(source_item_use_effect(60, true, effect));
    assert(effect.hunger == 25.0f && effect.thirst == 10.0f);
    // Unsupported IDs clear a reused output object rather than leaking the
    // last successful item's values into a caller's next action.
    effect = {99.0f, 98.0f, 97.0f, 96.0f};
    assert(!source_item_use_effect(456, false, effect));
    assert(effect.hunger == 0.0f && effect.thirst == 0.0f &&
           effect.health == 0.0f && effect.temperature == 0.0f);

    // Original item_activate expressions add +10 hunger for perk_hamster
    // and +10 thirst for perk_camel when their source conditions evaluate true.
    ItemUsePerks hamster{};
    hamster.hamster_active = true;
    assert(source_item_use_effect(1, false, hamster, effect));
    assert(effect.hunger == 40.0f && effect.thirst == 5.0f);
    assert(source_item_use_effect(2, false, hamster, effect));
    assert(effect.hunger == 30.0f);
    ItemUsePerks camel{};
    camel.camel_active = true;
    assert(source_item_use_effect(8, false, camel, effect));
    assert(effect.thirst == 40.0f);
    assert(source_item_use_effect(8, false, effect));
    assert(effect.thirst == 30.0f);

    PlayerState initial{};
    initial.health = 50.0f;
    initial.hunger = 10.0f;
    initial.thirst = 20.0f;
    initial.temperature = 0.0f;
    initial.alive = true;
    PlayerSystem player(initial);
    PlayerRules rules{};
    rules.max_health = 100.0f;
    rules.max_hunger = 100.0f;
    rules.max_thirst = 100.0f;
    rules.min_temperature = -10.0f;
    rules.max_temperature = 10.0f;

    // Source child events: all eleven previously omitted consumables.
    {
        constexpr struct {unsigned id;float food,water,blood;} rows[]{
            {61,50,10,15},{62,0,100,0},{63,0,20,0},{72,35,10,30},
            {95,20,10,5},{96,30,10,10},{97,0,0,0},
            {718,10,10,0},{720,35,10,20},{724,20,5,5},
            {725,60,15,30},{726,35,20,10}
        };
        for(const auto& row:rows){
            ItemUseEffect extracted{};
            assert(source_item_use_effect(row.id,false,extracted));
            assert(extracted.hunger==row.food && extracted.thirst==row.water &&
                   extracted.health==row.blood);
            InventorySystem inv;
            PlayerState before=initial;
            before.hunger=0;before.thirst=0;before.health=10;
            PlayerSystem actor(before);
            ItemUseRuntime pending;
            assert(inv.add_to_slot(0,row.id,1));
            assert(use_item_from_inventory(inv,0,actor,rules,false,{},&pending));
            assert(inv.count(row.id)==0 && pending.busy());
            if(row.id==724 || row.id==725 || row.id==726)assert(inv.count(132)==1);
            struct Context {PlayerSystem* actor;const PlayerRules* rules;};
            Context ctx{&actor,&rules};
            const auto complete=[](void* context,std::uint16_t id,bool secondary) noexcept {
                auto& c=*static_cast<Context*>(context);
                return apply_source_item_use_effect(id,secondary,*c.actor,*c.rules,{});
            };
            if(row.id==62){
                pending.update(1,actor,nullptr,nullptr,complete,&ctx);
                assert(pending.busy() && actor.state().thirst==0);
                pending.update(1,actor,nullptr,nullptr,complete,&ctx);
            }else{
                pending.update(10,actor,nullptr,nullptr,complete,&ctx);
            }
            assert(!pending.busy());
            assert(actor.state().hunger==row.food && actor.state().thirst==row.water &&
                   actor.state().health==10+row.blood);
        }
        PlayerState wounded=initial;wounded.health=10;wounded.bleeding=1;
        PlayerSystem actor(wounded);
        assert(apply_source_item_use_effect(708,false,actor,rules,{}));
        assert(actor.state().bleeding==0 && actor.state().health==60);
        assert(source_consume_rule(25,false)->sound==SourceConsumeSound::whiskey);
        assert(source_consume_rule(28,false)->seconds==6.0f);
        assert(source_consume_rule(34,false)->sound==SourceConsumeSound::silent);
    }

    {
        PlayerSystem thirsty(initial);
        InventorySystem drinks;
        ItemUseRuntime wait;
        assert(drinks.add_to_slot(0,54,1,0,40));
        assert(use_item_from_inventory(drinks,0,thirsty,rules,false,{},&wait));
        assert(drinks.slot(0)->condition==15 && thirsty.state().thirst==20);
        const auto done = [](void* context,std::uint16_t id,bool secondary) noexcept {
            auto& player=*static_cast<PlayerSystem*>(context);
            PlayerRules settings{};
            settings.max_thirst=100.0f;
            return apply_source_item_use_effect(id,secondary,player,settings,{});
        };
        ItemUseRuntime resumed;
        assert(resumed.restore(wait.snapshot()));
        resumed.update(1,thirsty,nullptr,nullptr,done,&thirsty);
        assert(resumed.busy() && thirsty.state().thirst==20);
        resumed.update(1,thirsty,nullptr,nullptr,done,&thirsty);
        assert(!resumed.busy() && thirsty.state().thirst==32.5f);
        assert(use_item_from_inventory(drinks,0,thirsty,rules,false,{},&resumed));
        assert(drinks.count(54)==1 && drinks.slot(0)->condition==0);
        assert(thirsty.state().thirst==40.0f);
        ItemUseRuntime last_sip;
        assert(last_sip.restore(resumed.snapshot()));
        last_sip.update(2,thirsty,nullptr,nullptr,done,&thirsty);
        assert(!last_sip.busy() && thirsty.state().thirst==40.0f);
        assert(!use_item_from_inventory(drinks,0,thirsty,rules,false,{},&last_sip));
        assert(drinks.add_to_slot(1,55,1,0,75));
        assert(use_item_from_inventory(drinks,1,thirsty,rules));
        assert(drinks.slot(1)->condition==50 && thirsty.state().thirst==65.0f);

        constexpr auto exact=source_water_refill_scaled(54,7500,4000);
        static_assert(exact.pump_used==2500 && exact.new_charge==10000);
        constexpr auto half=source_water_refill_scaled(55,7500,1500);
        static_assert(half.pump_used==1500 && half.new_charge==8250);
        InventorySystem fractional;
        PlayerState fraction_state=initial;fraction_state.thirst=10.0f;
        PlayerSystem fraction_drinker(fraction_state);
        assert(fractional.add_to_slot(0,55,1,0,1,50));
        assert(use_item_from_inventory(fractional,0,fraction_drinker,rules));
        assert(fractional.slot(0)->condition==0 && fraction_drinker.state().thirst==10.5f);
        constexpr auto bottle=source_water_refill(54,75,20);
        static_assert(bottle.pump_used==13 && bottle.new_charge==100);
        constexpr auto partial=source_water_refill(54,10,11);
        static_assert(partial.pump_used==11 && partial.new_charge==32);
        constexpr auto canteen=source_water_refill(55,75,20);
        static_assert(canteen.pump_used==20 && canteen.new_charge==95);
        static_assert(source_water_refill(55,100,50).pump_used==0);
        // Source item_activate 2935021370517704 and item_activate2
        // 2695635266670719 include both filter IDs in the bottle branch.
        for (const auto id : {std::uint16_t{759}, std::uint16_t{760}}) {
            PlayerState filter_state=initial;
            filter_state.thirst=10.0f;
            PlayerSystem drinker(filter_state);
            InventorySystem filter;
            ItemUseRuntime pending_filter;
            assert(filter.add_to_slot(0,id,1,0,30));
            assert(use_item_from_inventory(filter,0,drinker,rules,false,{},&pending_filter));
            assert(filter.slot(0)->item_id==id && filter.slot(0)->condition==5);
            assert(drinker.state().thirst==10.0f);
            ItemUseRuntime saved_filter;
            assert(saved_filter.restore(pending_filter.snapshot()));
            saved_filter.update(2,drinker,nullptr,nullptr,done,&drinker);
            assert(!saved_filter.busy() && drinker.state().thirst==22.5f);
            assert(use_item_from_inventory(filter,0,drinker,rules,false,{},&saved_filter));
            assert(filter.slot(0)->condition==0 && drinker.state().thirst==25.0f);
        }
        static_assert(source_water_refill(759,75,20).new_charge==100);
        static_assert(source_water_refill(760,10,11).new_charge==32);
        static_assert(source_has_random_water_charge(54));
        static_assert(source_has_random_water_charge(55));
        static_assert(!source_has_random_water_charge(759));
        static_assert(source_initial_water_charge(0)==0);
        static_assert(source_initial_water_charge(0x40000000u)==25);
        static_assert(source_initial_water_charge(0x80000000u)==50);
        static_assert(source_initial_water_charge(0xc0000000u)==75);
        static_assert(source_initial_water_charge(0xffffffffu)==100);
    }

    // Verify the source MRE's two uses and the source medkit's Wait(6).
    {
        PlayerState hungry=initial;
        hungry.hunger=0;hungry.thirst=0;hungry.health=10;
        PlayerSystem survivor(hungry);
        InventorySystem provisions;
        ItemUseRuntime delayed;
        assert(provisions.add_to_slot(0,85,1,0,100));
        assert(use_item_from_inventory(provisions,0,survivor,rules,false,{},&delayed));
        assert(provisions.slot(0)->condition==50 && delayed.remaining()==3);
        assert(survivor.state().hunger==0);
        struct Context {PlayerSystem* player; const PlayerRules* rules;};
        Context ctx{&survivor,&rules};
        auto complete=[](void* ptr,std::uint16_t id,bool secondary) noexcept {
            auto& c=*static_cast<Context*>(ptr);
            return apply_source_item_use_effect(id,secondary,*c.player,*c.rules,{});
        };
        delayed.update(3,survivor,nullptr,nullptr,complete,&ctx);
        assert(survivor.state().hunger==40 && survivor.state().thirst==40);
        assert(use_item_from_inventory(provisions,0,survivor,rules,false,{},&delayed));
        assert(provisions.count(85)==0);
        delayed.update(3,survivor,nullptr,nullptr,complete,&ctx);
        assert(survivor.state().hunger==80 && survivor.state().thirst==80);
        assert(provisions.add_to_slot(0,19,1));
        assert(use_item_from_inventory(provisions,0,survivor,rules,false,{},&delayed));
        assert(provisions.count(19)==0 && survivor.state().health==10);
        assert(delayed.using_item_animation() && delayed.remaining()==6);
        delayed.update(2,survivor,nullptr,nullptr,complete,&ctx);
        assert(delayed.consume_elapsed()==2 && survivor.state().health==10);
        ItemUseRuntime resumed;
        assert(resumed.restore(delayed.snapshot()));
        resumed.update(4,survivor,nullptr,nullptr,complete,&ctx);
        assert(!resumed.busy() && survivor.state().health==60);
        assert(resumed.begin(18) && resumed.using_item_animation());
        assert(resumed.consume_elapsed()==0);
    }

    InventorySystem inventory;
    assert(inventory.add(1, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(inventory.count(1) == 0);
    assert(player.state().hunger == 40.0f);
    assert(player.state().thirst == 25.0f);

    assert(inventory.add(19, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(player.state().health == 100.0f);

    assert(inventory.add(60, 1));
    assert(!use_item_from_inventory(inventory, 0, player, rules, false));
    assert(inventory.count(60) == 1);
    assert(use_item_from_inventory(inventory, 0, player, rules, true));
    assert(player.state().hunger == 65.0f);
    assert(player.state().thirst == 35.0f);
    assert(inventory.count(60) == 0);

    // A source effect with temperature change is clamped by the configured
    // PlayerRules bounds rather than allowing invalid player state.
    assert(inventory.add(25, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(player.state().temperature == 10.0f);

    // The perk bonus is applied before the same source stat clamp and item consumption.
    PlayerState perk_state{};
    perk_state.health = 100.0f;
    perk_state.hunger = 10.0f;
    perk_state.thirst = 0.0f;
    perk_state.alive = true;
    PlayerSystem perk_player(perk_state);
    InventorySystem perk_inventory;
    assert(perk_inventory.add(1, 1));
    assert(use_item_from_inventory(perk_inventory, 0, perk_player, rules,
                                   false, hamster));
    assert(perk_player.state().hunger == 50.0f);
    assert(perk_player.state().thirst == 5.0f);
    assert(perk_inventory.count(1) == 0);

    // Source item_activate UIDs 9313426168084632/8412413328012037
    // require bleeding status == 1 and reset the actual player field.
    player.set_bleeding(3.0f, 10.0f);
    assert(inventory.add(18, 1, 0, 77));
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(player.state().bleeding == 0.0f && inventory.count(18) == 0);
    assert(inventory.add(18, 1));
    assert(!use_item_from_inventory(inventory, 0, player, rules));
    assert(inventory.count(18) == 1);
    assert(inventory.remove(0, 1));
    player.set_bleeding(1.0f, 10.0f);
    assert(inventory.add(26, 1));
    assert(!use_item_from_inventory(inventory, 0, player, rules, true));
    assert(inventory.count(26) == 1);
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(player.state().bleeding == 0.0f && inventory.count(26) == 0);

    // Original Tetracycline source action resets player instance var 35.
    player.set_infection(4.0f, 10.0f);
    assert(inventory.add(46, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(inventory.count(46) == 0 && player.state().infection == 0.0f);
    assert(inventory.add(46, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules));
    assert(inventory.count(46) == 0);

    // 3DS runtime preserves the original Wait(2/5/3) ordering. Consuming a
    // bandage first does not instantly clear bleeding.
    ItemUseRuntime delayed{};
    player.set_bleeding(3.0f, 10.0f);
    assert(inventory.add(18, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules,
                                   false, {}, &delayed));
    assert(inventory.count(18) == 0 && delayed.busy());
    assert(delayed.remaining() == 2.0f && player.state().bleeding == 3.0f);
    assert(inventory.add(26, 1));
    assert(!use_item_from_inventory(inventory, 0, player, rules,
                                    false, {}, &delayed));
    assert(inventory.count(26) == 1);
    delayed.update(1.5f, player);
    assert(delayed.busy() && player.state().bleeding == 3.0f);
    auto snap = delayed.snapshot();
    ItemUseRuntime resumed{};
    assert(resumed.restore(snap));
    resumed.update(0.5f, player);
    assert(!resumed.busy() && player.state().bleeding == 0.0f);
    assert(!resumed.restore({18, 30.0f}));
    assert(!resumed.restore({46, -1.0f}));
    assert(!resumed.restore({999, 1.0f}));
    player.set_bleeding(1.0f, 10.0f);
    assert(use_item_from_inventory(inventory, 0, player, rules,
                                   false, {}, &resumed));
    assert(resumed.remaining() == 5.0f);
    resumed.update(4.0f, player);
    assert(player.state().bleeding == 1.0f);
    resumed.update(1.0f, player);
    assert(player.state().bleeding == 0.0f);
    player.set_infection(2.0f, 10.0f);
    assert(inventory.add(46, 1));
    assert(use_item_from_inventory(inventory, 0, player, rules,
                                   false, {}, &resumed));
    assert(resumed.remaining() == 3.0f);
    resumed.update(3.0f, player);
    assert(player.state().infection == 0.0f);

    // Original item_activate 778263560963772 child 714293324370001:
    // Adhesive Plaster (118) is usable only with bleeding var22 == 1,
    // consumes one item, plays Plast at -5 dB, waits 0.1 seconds, then
    // clears var22 and the named Bleed timer. No other branch exists.
    {
        InventorySystem plaster_inventory;
        ItemUseRuntime plaster{};
        player.set_bleeding(2.0f, 10.0f);
        assert(plaster_inventory.add(118, 1, 0, 55));
        assert(use_item_from_inventory(plaster_inventory, 0, player, rules,
                                       false, {}, &plaster));
        assert(plaster_inventory.count(118) == 0 && plaster.busy());
        assert(plaster.remaining() == 0.1f && player.state().bleeding == 2.0f);
        assert(plaster.using_item_animation());
        plaster.update(0.1f, player);
        assert(!plaster.busy() && player.state().bleeding == 0.0f);
        assert(plaster_inventory.add(118, 1));
        assert(!use_item_from_inventory(plaster_inventory, 0, player, rules,
                                        false, {}, &plaster));
        assert(plaster_inventory.count(118) == 1);
        assert(!plaster.restore({118, 1.0f}));
        assert(plaster.restore({118, 0.05f}));
    }

    // Exact original Rags x3 -> Rope via item_activate2 and
    // Check_space_inventory. This uses one selected stack, not a guessed
    // inventory-wide total or an invented ground spawn.
    assert(kSourceRagsToRopeInputId == 26);
    assert(kSourceRagsToRopeRequiredCount == 3);
    assert(kSourceRagsToRopeOutputId == 41);
    InventorySystem rope_inventory;
    assert(rope_inventory.add_to_slot(4, 26, 2, 0, 82));
    assert(!use_item_from_inventory(rope_inventory, 4, player, rules, true));
    assert(rope_inventory.count(26) == 2);
    assert(rope_inventory.add_to_slot(4, 26, 1, 0, 82));
    assert(use_item_from_inventory(rope_inventory, 4, player, rules, true));
    assert(rope_inventory.count(26) == 0 && rope_inventory.count(41) == 1);
    assert(!use_item_from_inventory(rope_inventory, 4, player, rules, true));

    // Source event 422420671955084: Newspapers consume one item, wait 5
    // seconds, then award 50 XP. The effect survives a saved pending action.
    InventorySystem papers;
    ItemUseRuntime reading;
    assert(papers.add(49, 2));
    assert(!use_item_from_inventory(papers, 0, player, rules));
    assert(papers.count(49) == 2);
    assert(use_item_from_inventory(papers, 0, player, rules, false, {}, &reading));
    assert(reading.busy() && papers.count(49) == 1);
    assert(reading.remaining() == 5.0f);
    assert(reading.using_item_animation() && reading.consume_elapsed()==0.0f);
    ItemUseRuntime reading_pose;
    assert(reading_pose.restore({49,3.0f}));
    assert(reading_pose.using_item_animation() && reading_pose.consume_elapsed()==2.0f);
    assert(reading_pose.restore({116,4.0f}));
    assert(reading_pose.using_item_animation() && reading_pose.consume_elapsed()==6.0f);
    reading_pose.clear();
    assert(!reading_pose.using_item_animation() && reading_pose.consume_elapsed()==0.0f);
    assert(!use_item_from_inventory(papers, 0, player, rules, false, {}, &reading));
    auto pending_read = reading.snapshot();
    ItemUseRuntime resumed_read{};
    assert(resumed_read.restore(pending_read));
    std::uint32_t earned = 0;
    const auto grant = [](void* context, std::uint32_t amount) noexcept -> bool {
        if (!context) return false;
        *static_cast<std::uint32_t*>(context) += amount;
        return true;
    };
    resumed_read.update(3.0f, player, grant, &earned);
    assert(earned == 0 && resumed_read.busy());
    resumed_read.update(2.0f, player, grant, &earned);
    assert(earned == 50 && !resumed_read.busy());
    assert(!resumed_read.restore({49, 6.0f}));
    assert(!resumed_read.restore({49, 0.0f}));
    assert(reading.restore(pending_read));
    reading.update(5.0f, player);
    assert(reading.busy()); // no XP destination: never drop a source award
    reading.update(1.0f, player, grant, &earned);
    assert(earned == 100 && !reading.busy());

    InventorySystem book;
    ItemUseRuntime guide_runtime;
    assert(book.add(116, 1, 0, 62));
    assert(!use_item_from_inventory(book, 0, player, rules));
    assert(use_item_from_inventory(book, 0, player, rules,
                                   false, {}, &guide_runtime));
    assert(book.count(116) == 0 && guide_runtime.remaining() == 10.0f);
    auto guide_snapshot = guide_runtime.snapshot();
    ItemUseRuntime guide_restore;
    assert(guide_restore.restore(guide_snapshot));
    guide_restore.update(9.0f, player, grant, &earned);
    assert(earned == 100 && guide_restore.remaining() == 1.0f);
    guide_restore.update(1.0f, player, grant, &earned);
    assert(earned == 300 && !guide_restore.busy());
    assert(!guide_restore.restore({116, 11.0f}));

    InventorySystem packed;
    assert(packed.add_to_slot(0, 761, 1));
    assert(packed.add_to_slot(1, 58, 80));
    assert(pack_ammo_into_box(packed, 1, 0));
    assert(packed.slot(0)->item_id == 769 && packed.slot(1)->empty());
    for (unsigned i = 1; i < 10; ++i) {
        assert(packed.add_to_slot(1, 58, 80));
        assert(pack_ammo_into_box(packed, 1, 0));
    }
    assert(ammo_box_rounds(*packed.slot(0)) == 800);
    assert(packed.add_to_slot(1, 58, 1));
    assert(!pack_ammo_into_box(packed, 1, 0));
    assert(packed.slot(1)->count == 1);
    assert(packed.add_to_slot(2, 11, 1));
    assert(!pack_ammo_into_box(packed, 2, 0));

    GroundItem boxed_ground{};
    assert(packed.drop(0, 1, boxed_ground));
    assert(packed.pickup(boxed_ground));
    InventorySystem loaded_box;
    assert(loaded_box.restore(packed.snapshot()));
    assert(ammo_box_rounds(*loaded_box.slot(0)) == 800);
    PlayerSystem healthy(initial);
    assert(!use_item_from_inventory(loaded_box, 0, healthy, rules, true));
    for (unsigned i = 1; i <= 10; ++i) {
        assert(use_item_from_inventory(loaded_box, 0, healthy, rules));
        assert(loaded_box.count(58) == 1 + 80 * i);
        assert(ammo_box_rounds(*loaded_box.slot(0)) == 800 - 80 * i);
    }
    assert(loaded_box.count(761) == 1);
    assert(loaded_box.count(769) == 0);

    // Unity 3.0.2 ammo boxes 1433/1434 use the new 854/855 ammo types.
    {
        InventorySystem new_box;
        assert(new_box.add_to_slot(0, 761, 1));
        assert(new_box.add_to_slot(1, 854, 50));
        assert(is_ammo_box(1433) && is_ammo_box(1434));
        assert(pack_ammo_into_box(new_box, 1, 0));
        assert(new_box.slot(0)->item_id == 1433 &&
               ammo_box_rounds(*new_box.slot(0)) == 50 &&
               new_box.slot(1)->empty());
        assert(new_box.add_to_slot(1, 854, 50));
        assert(pack_ammo_into_box(new_box, 1, 0));
        assert(ammo_box_rounds(*new_box.slot(0)) == 100 &&
               new_box.slot(1)->empty());
        assert(new_box.add_to_slot(3, 855, 1));
        assert(!pack_ammo_into_box(new_box, 3, 0));
        assert(!use_item_from_inventory(new_box, 0, healthy, rules, true));
        assert(use_item_from_inventory(new_box, 0, healthy, rules));
        assert(new_box.count(854) == 50 && new_box.count(855) == 1);
        assert(new_box.count(1433) == 1 &&
               ammo_box_rounds(*new_box.slot(0)) == 50);
        assert(use_item_from_inventory(new_box, 0, healthy, rules));
        assert(new_box.count(854) == 100 && new_box.count(761) == 1 &&
               new_box.count(1433) == 0);
        InventorySystem new_box2;
        assert(new_box2.add_to_slot(0, 1434, 1, 0, 1, 0));
        assert(ammo_box_rounds(*new_box2.slot(0)) == 100);
        assert(use_item_from_inventory(new_box2, 0, healthy, rules));
        assert(new_box2.count(855) == 50 &&
               ammo_box_rounds(*new_box2.slot(0)) == 50);
    }

    InventorySystem full_box_inventory;
    assert(full_box_inventory.add_to_slot(0, 761, 1));
    assert(full_box_inventory.add_to_slot(1, 11, 50));
    assert(pack_ammo_into_box(full_box_inventory, 1, 0));
    for (std::size_t i = 1; i < full_box_inventory.capacity(); ++i)
        assert(full_box_inventory.add_to_slot(i, 1, 1));
    assert(use_item_from_inventory(full_box_inventory, 0, healthy, rules));
    assert(full_box_inventory.count(761) == 0);
    assert(full_box_inventory.count(762) == 0);
    assert(full_box_inventory.count(11) == 0);
    // Food and drink keep original Wait ordering and save the in-flight action.
    {
        InventorySystem food;
        PlayerState hungry=initial;
        hungry.hunger=10.0f;
        PlayerSystem eater(hungry);
        ItemUseRuntime eating;
        assert(food.add_to_slot(0,1,1));
        assert(use_item_from_inventory(food,0,eater,rules,false,{},&eating));
        assert(food.count(1)==0 && eating.consuming());
        assert(eating.remaining()==2.0f && eater.state().hunger==10.0f);
        auto snap=eating.snapshot();
        ItemUseRuntime resumed;
        assert(resumed.restore(snap));
        struct Context {PlayerSystem* player; const PlayerRules* rules;};
        Context ctx{&eater,&rules};
        auto complete=[](void* ptr,std::uint16_t id,bool secondary) noexcept {
            auto& c=*static_cast<Context*>(ptr);
            return apply_source_item_use_effect(id,secondary,*c.player,*c.rules,{});
        };
        resumed.update(1.0f,eater,nullptr,nullptr,complete,&ctx);
        assert(resumed.busy() && eater.state().hunger==10.0f);
        resumed.update(1.0f,eater,nullptr,nullptr,complete,&ctx);
        ItemUseEffect e{};
        assert(source_item_use_effect(1,false,e));
        assert(!resumed.busy() && eater.state().hunger==10.0f+e.hunger);
        assert(source_consume_rule(4,false)->sound==SourceConsumeSound::crunchy);
        assert(source_consume_rule(8,false)->sound==SourceConsumeSound::drink);
        assert(source_consume_rule(725,false)->seconds==4.0f);
        assert(source_consume_rule(60,true) && !source_consume_rule(60,false));
    }
    // Unity 3.0.2 bulk foods 821/822/880/881 and canned foods 1402-1405.
    {
        ItemUseEffect e{};
        ItemUsePerks none{};
        ItemUsePerks hamster{};
        hamster.hamster_active = true;
        assert(source_item_use_effect(821,false,none,e));
        assert(e.hunger==20.0f && e.thirst==0.0f && e.resistance==0.0f);
        assert(source_item_use_effect(821,false,hamster,e));
        assert(e.hunger==20.0f && e.thirst==0.0f);
        assert(source_item_use_effect(822,false,none,e));
        assert(e.hunger==20.0f && e.thirst==5.0f);
        assert(source_item_use_effect(822,false,hamster,e));
        assert(e.hunger==30.0f && e.thirst==5.0f);
        assert(source_item_use_effect(880,false,none,e));
        assert(e.hunger==15.0f && e.thirst==5.0f);
        assert(source_item_use_effect(880,false,hamster,e));
        assert(e.hunger==15.0f && e.thirst==5.0f);
        assert(source_item_use_effect(881,false,none,e));
        assert(e.hunger==15.0f && e.thirst==5.0f);
        assert(source_item_use_effect(881,false,hamster,e));
        assert(e.hunger==15.0f && e.thirst==5.0f);
        assert(!source_item_use_effect(821,true,none,e));
        assert(source_item_use_effect(1402,false,none,e));
        assert(e.hunger==15.0f && e.thirst==20.0f && e.health==0.0f &&
               e.resistance==0.0f);
        assert(source_item_use_effect(1402,false,hamster,e));
        assert(e.hunger==25.0f && e.thirst==20.0f);
        assert(!source_item_use_effect(1402,true,hamster,e));
        assert(source_item_use_effect(1403,false,none,e));
        assert(e.hunger==25.0f && e.thirst==10.0f);
        assert(source_item_use_effect(1405,false,none,e));
        assert(e.hunger==15.0f && e.thirst==10.0f);
        // Unknown Can 1404 actions: floor(random(0,40)) hunger,
        // floor(random(0,20)) thirst, resistance -floor(random(0,20)),
        // plus perk_hamster +10 hunger.
        assert(source_item_use_effect_rolled(1404,false,hamster,
            0x80000000u,0x40000000u,0xffffffffu,e));
        assert(e.hunger==30.0f && e.thirst==5.0f && e.resistance==-19.0f);
        assert(source_item_use_effect_rolled(1404,false,none,
            0u,0xffffffffu,0x80000000u,e));
        assert(e.hunger==0.0f && e.thirst==19.0f && e.resistance==-10.0f);
        assert(unity_302_random_floor(0u,40)==0);
        assert(unity_302_random_floor(0xffffffffu,40)==39);
        assert(unity_302_random_floor(0x80000000u,40)==20);
        static_assert(kUnity302ConsumableCount == 8);
        for (std::uint16_t id : {821, 822, 880, 881, 1402, 1403, 1404, 1405}) {
            const auto* rule=source_consume_rule(id,false);
            assert(rule && rule->sound==SourceConsumeSound::soft &&
                   rule->seconds==2.0f);
            assert(!source_consume_rule(id,true));
        }
        assert(!source_consume_rule(823,false));
        assert(!source_consume_rule(880,true));
        // Delayed eating consumes first, then applies hunger and thirst after 2 s.
        InventorySystem canned;
        PlayerSystem eater2(initial);
        ItemUseRuntime eating2;
        assert(canned.add_to_slot(0,1402,1));
        assert(use_item_from_inventory(canned,0,eater2,rules,false,hamster,&eating2));
        assert(canned.count(1402)==0 && eating2.consuming() &&
               eating2.remaining()==2.0f);
        assert(eater2.state().hunger==10.0f && eater2.state().thirst==20.0f);
        struct CannedContext {PlayerSystem* player; const PlayerRules* rules;};
        CannedContext canned_ctx{&eater2,&rules};
        auto complete_canned=[](void* ptr,std::uint16_t id,bool secondary) noexcept {
            auto& c=*static_cast<CannedContext*>(ptr);
            return apply_source_item_use_effect(id,secondary,*c.player,*c.rules,
                ItemUsePerks{true,false});
        };
        eating2.update(1.0f,eater2,nullptr,nullptr,complete_canned,&canned_ctx);
        assert(eating2.busy() && eater2.state().hunger==10.0f &&
               eater2.state().thirst==20.0f);
        eating2.update(1.0f,eater2,nullptr,nullptr,complete_canned,&canned_ctx);
        assert(!eating2.busy() && eater2.state().hunger==35.0f &&
               eater2.state().thirst==40.0f);
        // Unknown Can resistance reduction clamps in SourceSurvivalState.
        SourceSurvivalState survival;
        survival.apply_resistance_delta(-10);
        assert(survival.resistance()==90.0f);
        survival.apply_resistance_delta(-500);
        assert(survival.resistance()==0.0f);
    }
    return 0;
}
