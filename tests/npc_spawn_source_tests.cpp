#include "minidayz/generated/npc_spawn_call_source.hpp"
#include "minidayz/generated/npc_spawn_function_source.hpp"
#include "minidayz/generated/game_events_callsite_source.hpp"
#include "minidayz/npc_system.hpp"
#include "minidayz/source_equipment_animation.hpp"
#include "minidayz/source_npc_roster.hpp"

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

int main() {
    using namespace minidayz::stage1;
    static_assert(kNpcSpawnCallSourceCount == 162);
    static_assert(kGameEventSourceCount > 0);
    static_assert(kGameEventActionSourceCount > 0);
    static_assert(kNpcFunctionDefinitionEventUid == 180375540292947ULL);
    static_assert(kNpcFunctionEventSourceCount == 399);
    static_assert(kNpcFunctionConditionSourceCount > 0);
    static_assert(kNpcFunctionActionSourceCount > 0);
    static_assert(kNpcFunctionParameterSourceCount > 0);

    bool has_nested_function_call = false;
    for (const auto& action : kNpcFunctionActionSource) {
        if (action.object_index == 189 && action.command_id == 69)
            has_nested_function_call = true;
        assert(action.raw_call != nullptr);
    }
    assert(has_nested_function_call);
    for (const auto& event : kNpcFunctionEventSource) {
        assert(event.event_uid != 0);
        assert(event.depth < 64);
        assert(event.parent_index == 0xffffffffu || event.parent_index < kNpcFunctionEventSourceCount);
    }

    std::size_t three_argument_calls = 0;
    std::size_t four_argument_calls = 0;
    for (const auto& call : kNpcSpawnCallSource) {
        assert(call.event_sheet != nullptr);
        assert(std::strcmp(call.event_sheet, "Game_events") == 0);
        assert(call.event_uid != 0);
        assert(call.action_uid != 0);
        assert(call.argument_count == 3 || call.argument_count == 4);
        for (std::size_t i = 0; i < call.argument_count; ++i) {
            assert(call.arguments[i] != nullptr);
            assert(call.arguments[i][0] != '\0');
        }
        for (std::size_t i = call.argument_count; i < 4; ++i)
            assert(call.arguments[i] == nullptr);
        if (call.argument_count == 3) ++three_argument_calls;
        else ++four_argument_calls;
    }
    assert(three_argument_calls + four_argument_calls == 162);
    for (const auto& call : kNpcSpawnCallSource) {
        bool found_event = false;
        bool found_action = false;
        for (std::size_t i = 0; i < kGameEventSourceCount; ++i) {
            const auto& event = kGameEventSource[i];
            if (event.event_uid != call.event_uid) continue;
            found_event = true;
            for (std::size_t j = 0; j < event.action_count; ++j) {
                const auto& action = kGameEventActionSource[event.first_action + j];
                if (action.action_uid == call.action_uid &&
                    action.object_index == 189 && action.command_id == 69) {
                    found_action = true;
                    break;
                }
            }
        }
        assert(found_event && found_action);
    }

    constexpr std::uint16_t expected_bodies[] = {600, 206, 582, 583, 586, 587};
    // The original source NPC body objects all define walk_down/up/left/
    // right at five frames per second.
    // Check the actual root-generated animation catalog for every skin,
    // rather than only checking a hardcoded list of body object IDs.
    for (const auto body:expected_bodies) {
        std::uint16_t animation_index=0;
        bool saw_down=false,saw_up=false,saw_left=false,saw_right=false;
        for (const auto& a:kAnimations) {
            if (a.object!=body)continue;
            if(animation_index==12) {
                assert(std::strcmp(a.name,"walk_down")==0);
                assert(a.frames==3 && a.speed==5.0f && a.loop);
                saw_down=true;
            }
            if(animation_index==13) {
                assert(std::strcmp(a.name,"walk_up")==0);
                assert(a.frames==3 && a.speed==5.0f && a.loop);
                saw_up=true;
            }
            if(animation_index==14) {
                assert(std::strcmp(a.name,"walk_left")==0);
                assert(a.frames==4 && a.speed==5.0f && a.loop);
                saw_left=true;
            }
            if(animation_index==15) {
                assert(std::strcmp(a.name,"walk_right")==0);
                assert(a.frames==4 && a.speed==5.0f && a.loop);
                saw_right=true;
            }
            ++animation_index;
        }
        assert(saw_down && saw_up && saw_left && saw_right);
        assert(source_object_animation_frame(body,12,0.15f)==0);
        assert(source_object_animation_frame(body,12,0.25f)==1);
        assert(source_object_animation_frame(body,12,0.65f)==0);
        assert(source_object_animation_frame(body,15,0.25f)==1);
        assert(source_object_animation_frame(body,15,0.85f)==0);
    }
    minidayz::NpcSystem moving_animation;
    assert(moving_animation.spawn_at(0.0f,0.0f,0.0f,1,0xAE01u));
    for(int tick=1;tick<=16;++tick){
        moving_animation.update(0.25f,170.0f,0.0f);
        const auto* animated=moving_animation.actor(0);
        assert(animated && animated->animation_index==15);
        assert(animated->animation_frame==
            static_cast<std::uint32_t>(tick * 5 / 4) % 4u);
    }
    minidayz::NpcSystem npcs;
    for (std::uint8_t skin = 1; skin <= 6; ++skin) {
        assert(npcs.spawn_at(100.0f, 200.0f, 0.0f, skin, skin));
        const auto* actor = npcs.actor(npcs.count() - 1);
        assert(actor && actor->alive);
        assert(actor->skin_id == skin);
        assert(actor->source_object == expected_bodies[skin - 1]);
        assert(actor->eyes_object == 256);
        assert(actor->x == 100.0f && actor->y == 200.0f);
    }
    assert(!npcs.spawn_at(0.0f, 0.0f, -1.0f, 1));
    assert(!npcs.spawn_at(0.0f, 0.0f, 1.0f, 7));
    assert(!npcs.spawn_at(NAN, 0.0f, 1.0f, 1));

    assert(npcs.spawn_at(500.0f, 600.0f, 25.0f, 0, 99));
    const auto* random_skin = npcs.actor(npcs.count() - 1);
    assert(random_skin && random_skin->skin_id >= 1 && random_skin->skin_id <= 6);
    assert(std::fabs(random_skin->x - 500.0f) <= 25.0f);
    assert(std::fabs(random_skin->y - 600.0f) <= 25.0f);

    // Source NPCs retain their authored spawn while distant on the 3DS.
    // Once the player comes into range, the same actor updates normally.
    minidayz::NpcSystem scheduled;
    assert(scheduled.spawn_at(3000.0f, 3000.0f, 0.0f, 1, 0x1234u));
    const auto distant_before = *scheduled.actor(0);
    scheduled.update(0.05f, 100.0f, 100.0f);
    const auto* dormant = scheduled.actor(0);
    assert(dormant && dormant->x == distant_before.x);
    assert(dormant->y == distant_before.y);
    assert(dormant->random_state == distant_before.random_state);
    scheduled.update(0.05f, 3020.0f, 3000.0f);
    const auto* active = scheduled.actor(0);
    assert(active && active->x > distant_before.x);

    // Spawn_NPC Param3 roster beyond the six walkers (Step 3).
    static_assert(minidayz::kSourceNpcRosterCount == 31);
    const auto* wolf_def = minidayz::source_npc_roster(13);
    assert(wolf_def && wolf_def->controller == 475 &&
           wolf_def->body_count == 1 && wolf_def->bodies[0] == 476 &&
           wolf_def->health == 50.0f &&
           wolf_def->kind == minidayz::SourceNpcKind::animal);
    assert(minidayz::source_npc_roster(29)->controller == 829 &&
           minidayz::source_npc_roster(29)->kind == minidayz::SourceNpcKind::survivor);
    assert(minidayz::source_npc_roster(1)->body_count == 6);
    assert(minidayz::source_npc_roster(2)->body_count == 0);
    assert(minidayz::source_npc_roster(0) == nullptr);
    minidayz::NpcSystem roster_npcs;
    assert(roster_npcs.spawn_type_at(10.0f, 20.0f, 5.0f, 13, 0x77u));
    const auto* wolf = roster_npcs.actor(0);
    assert(wolf && wolf->spawn_type == 13 && wolf->controller_object == 475 &&
           wolf->source_object == 476 && wolf->animal && !wolf->survivor &&
           wolf->health == 50.0f);
    assert(!roster_npcs.spawn_type_at(0.0f, 0.0f, 0.0f, 2, 0x78u));
    assert(minidayz::source_npc_pose_animation(982,
        minidayz::SourceNpcPose::dodge, minidayz::SourceNpcDirection::right, 0.0f).found);
    return 0;
}
