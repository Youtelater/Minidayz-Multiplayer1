#include "minidayz/step4b_runtime.hpp"
#include "minidayz/save_game.hpp"
#include <cassert>
#include <cstdio>
using namespace minidayz;
using namespace minidayz::items;
using namespace minidayz::persistence;

int main() {
    Step4bRuntimeSnapshot s{};
    assert(valid_step4b_snapshot(s));
    auto* farm = add_step4b_farm(s, 100.0f, 200.0f, kSourceFarmCropTypeOne);
    assert(farm && farm->active && farm->runtime_uid == 1);
    farm->plot.growth = 540;
    farm->plot.frame = 2;
    auto* berry = add_step4b_berry(s, 110.0f, 210.0f, SourceBerryColor::yellow);
    assert(berry && berry->active);
    berry->bush.frame = kSourceBerryFrameRipe;
    assert(source_berry_harvest(berry->bush).harvested);
    auto* fish = add_step4b_fish(s, 120.0f, 220.0f, 1, 514);
    assert(fish && fish->active && fish->kind == 1);
    auto* gen = add_step4b_generator(s, 130.0f, 230.0f);
    assert(gen && gen->active && gen->state_var5 == kSourceGeneratorStateInitial);
    gen->state_var5 = source_generator_toggle_state(gen->state_var5);
    assert(gen->state_var5 == kSourceGeneratorStateOff);
    gen->state_var5 = source_generator_toggle_state(gen->state_var5);
    assert(source_generator_active(gen->state_var5));
    auto* light = add_step4b_light(s, 140.0f, 240.0f, 9);
    assert(light && light->active && light->frame == 0);
    auto* corpse = add_step4b_corpse(s, 150.0f, 250.0f, 480, 0);
    assert(corpse && corpse->active);
    auto* animal = add_step4b_animal(s, 160.0f, 260.0f, 1, 216);
    assert(animal && animal->active && animal->species == 1);
    auto* ground = add_step4b_ground_item(s, 170.0f, 270.0f,
        kSourceWeaponCaseGroundObject);
    assert(ground && ground->active);
    ground->packed_payload = 0x123456ULL;
    auto* payload = find_step4b_case_payload(s, 3, kSourceWeaponCaseItemId);
    assert(payload && payload->active && payload->slot == 3);
    payload->packed_condition = 1234567890123ULL;
    auto* dog_ground = add_step4b_dog_ground(s, 180.0f, 280.0f, 7);
    assert(dog_ground && dog_ground->active);

    s.sling.rope_equipped = true;
    s.sling.slung_item_id = 201;
    s.sling.slung_condition = 77;
    s.dog.perk_dog = true;
    s.dog.dog_zb1 = true;
    s.holster.equipped = true;
    s.holster.stored.item_id = 151;
    s.headgear_battery.player_var7 = 12;
    s.headgear_battery.battery_present_var20 = true;
    s.headgear_battery.battery_charge_var3 = 64;
    s.weapon_device.selector_var20 = 7;
    s.map_reveal.pin_689_spawned = true;
    s.map_reveal.pin_689_frame = 4;
    s.map_pin_x = 456.0f;
    s.map_pin_y = 789.0f;
    s.map_pin_set = true;
    s.initialized = true;
    assert(valid_step4b_snapshot(s));

    auto bad = s;
    bad.headgear_battery.battery_charge_var3 = 101;
    assert(!valid_step4b_snapshot(bad));

    SavedGame restored{};
    PlayerState player{};
    player.x = 231.5f;
    player.y = 89.0f;
    player.health = 93.0f;
    player.hunger = 74.0f;
    player.thirst = 78.0f;
    player.alive = true;
    InventorySystem inventory{};
    EquipmentSystem equipment{};
    GroundLootSystem loot{};
    TentStorageSystem tents{};
    CampfireSystem fires{};
    assert(fires.deploy(100.0f, 200.0f));
    assert(fires.light(0));
    fires.update(12.5f);
    auto campfire_snapshot = fires.snapshot();
    Step4bProgressSnapshot progress{};
    progress.karma_points = -30;
    progress.q_status = 2;
    auto* vehicle = source_vehicle_repair::find_or_add_vehicle_slot(
        progress.vehicles, 77ULL, 809);
    assert(vehicle != nullptr);
    vehicle->state.health = 600;
    const char* kFile = "/tmp/minidayz_step4b_save_test.bin";
    const char* kTemp = "/tmp/minidayz_step4b_save_test.tmp";
    std::remove(kFile);
    std::remove(kTemp);
    assert(write_saved_game_to_paths(0x1234u, player, inventory, equipment,
        loot, tents, kFile, kTemp, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, 0, nullptr,
        false, false, false, false, false, false, false, false, false,
        false, false, nullptr, false, WorldVisualSlot::legacy, false,
        nullptr, nullptr, nullptr, nullptr, &s, &campfire_snapshot,
        &progress));
    assert(load_saved_game_from_path(restored, kFile));
    assert(restored.campfires.count == 1);
    assert(restored.progress.karma_points == -30);
    assert(restored.progress.q_status == 2);
    assert(restored.progress.vehicles.count == 1);
    assert(restored.progress.vehicles.slots[0].runtime_uid == 77);
    assert(restored.progress.vehicles.slots[0].state.health == 600);
    assert(restored.progress.vehicles.slots[0].state.max_health == 800);
    assert(restored.campfires.fires[0].lit);
    assert(restored.campfires.fires[0].burn_remaining == 167.5f);
    assert(restored.step4b.initialized);
    assert(restored.step4b.farms[0].active);
    assert(restored.step4b.farms[0].plot.growth == 540);
    assert(restored.step4b.berries[0].bush.color == SourceBerryColor::yellow);
    assert(restored.step4b.fish[0].kind == 1);
    assert(restored.step4b.generators[0].state_var5 == kSourceGeneratorStateActive);
    assert(restored.step4b.lights[0].tent_uid == 9);
    assert(restored.step4b.corpses[0].corpse_object == 480);
    assert(restored.step4b.animals[0].species == 1);
    assert(restored.step4b.ground_items[0].packed_payload == 0x123456ULL);
    assert(restored.step4b.case_payloads[0].packed_condition == 1234567890123ULL);
    assert(restored.step4b.dog_ground[0].spawn_marker_uid == 7);
    assert(restored.step4b.sling.slung_item_id == 201);
    assert(restored.step4b.dog.dog_zb1);
    assert(restored.step4b.holster.stored.item_id == 151);
    assert(restored.step4b.headgear_battery.battery_charge_var3 == 64);
    assert(restored.step4b.weapon_device.selector_var20 == 7);
    assert(restored.step4b.map_reveal.pin_689_spawned);
    assert(restored.step4b.map_reveal.pin_689_frame == 4);
    assert(restored.step4b.map_pin_x == 456.0f);
    assert(restored.step4b.map_pin_set);

    // A save without the optional Step 4B trailer stays valid and starts empty.
    assert(write_saved_game_to_paths(0x1234u, player, inventory, equipment,
        loot, tents, kFile, kTemp));
    assert(load_saved_game_from_path(restored, kFile));
    assert(!restored.step4b.initialized);
    assert(!restored.step4b.farms[0].active);
    assert(restored.campfires.count == 0);
    assert(restored.progress.karma_points == 0);
    assert(restored.progress.q_status == 0);
    assert(restored.progress.vehicles.count == 0);

    std::remove(kFile);
    std::remove(kTemp);
    return 0;
}
