#pragma once

#include "minidayz/world.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace minidayz {

struct NpcActor {
    // Construct's Spawn_NPC creates a controller/eyes sprite (256) and a
    // skin-specific body sprite. The source spawn marker (216) is not rendered.
    std::uint16_t source_object{206};
    std::uint16_t eyes_object{256};
    std::uint16_t spawn_source_object{216};
    std::uint8_t skin_id{2};
    float x{}, y{};
    float home_x{}, home_y{};
    // Spawn_NPC event 943134110152762 sets body var0 = 60 for all six
    // walker bodies (600/206/582/583/586/587).
    float health{60.0f};
    float animation_elapsed{};
    std::uint32_t animation_frame{};
    std::uint32_t random_state{};
    std::uint8_t animation_index{};
    bool alive{true};
    // Source 608/609 hp bar animation "fs_buff" while map_fs is active
    // (radiation visuals 481937425817726 -> 710373637744358).
    bool fs_buff{};

    // Decoded controller 256 / z_walker state for Step 6 Map AI.
    //  - angle 0 is right and angles grow clockwise (Construct 2).
    //  - attack_distance is Bullet "attack" distance travelled; Puncher
    //    event 1346162646397737 selects run_* above 51 px, else walk_*.
    float angle_deg{};
    float attack_distance{};
    float attack_speed{90.0f};
    float warn_speed{};
    float warn_acceleration{};
    float turret_speed{600.0f};
    float walk_timer{};
    float walk_interval{};
    float wander_seconds{};
    float warn_seconds{};
    float dodge_seconds{};
    // Body var2: 1 zed_normal, 2 zed_army, 3 zed_fast, 6 zed_normal
    // (walkers 600/206/582/583/586/587 are created with var2=1).
    std::uint8_t damage_type{1};
    bool chase{};                 // controller var0
    bool warned{};                // controller var3
    bool attacking{};             // controller var4
    bool walking{};               // controller var5
    bool special{};               // controller var6 (Spawn_NPC Param3==1)
    bool dodging{};               // controller var8
    bool dodge_enabled{};         // controller var9 (special spawns only)
    bool attack_bullet_enabled{}; // Bullet "attack" enabled
    bool warn_bullet_enabled{};   // Bullet "b_warn" enabled
    bool turret_enabled{true};    // Turret enabled
    bool has_target{};            // Turret holds the survivor target
};

using NpcCollisionQuery = bool (*)(void*, float, float) noexcept;
using NpcPlayerHitCallback = void (*)(void* context, float damage) noexcept;

// Inputs from the owning Map scene for decoded controller 256 behavior.
// Defaults hold the decoded Regular difficulty globals (Zed_dmg etc.).
struct NpcAiContext {
    bool map_layout{true};        // Construct layout name is "Map"
    bool day_mode{true};          // global Day_mode == 1
    bool player_in_light{false};  // target 1036 overlaps light family 1050
    bool player_alive{true};
    float zed_damage{9.0f};       // global Zed_dmg
    float zed_army_damage{13.0f}; // global Zed_army_dmg
    float zed_fast_damage{7.0f};  // global Zed_fast_dmg
    NpcPlayerHitCallback on_player_hit{nullptr};
    void* player_hit_context{nullptr};
};

// Native actors are created from the original source Spawn_NPC semantics.
// Skin IDs 1..6 select the same body objects as the Construct function;
// skin ID 0 requests the function's random 1..6 selection.
class NpcSystem {
public:
    bool initialize(const WorldSystem& world) noexcept;
    bool spawn_at(float x, float y, float spawn_offset, std::uint8_t skin_id,
                  std::uint64_t source_uid = 0) noexcept;
    void reset() noexcept;
    void update(float delta_seconds, float player_x, float player_y,
                NpcCollisionQuery blocked = nullptr,
                void* collision_context = nullptr) noexcept;
    // Step 6: original Map walker intelligence (controller 256).
    // update() above remains the simple native passage-encounter walk.
    void update_original_ai(float delta_seconds, float player_x, float player_y,
                            NpcCollisionQuery blocked, void* collision_context,
                            const NpcAiContext& ai) noexcept;
    // Decoded new_noice/warn_zed/Zed_dodge entry point. Returns the number
    // of actors that started a warning or a dodge.
    std::size_t noise(float x, float y, float radius,
                      bool dodge_allowed = false) noexcept;
    // Only special Spawn_NPC paths (controller var9) enable dodging.
    bool set_dodge_enabled(std::size_t index, bool enabled) noexcept;
    std::size_t count() const noexcept { return actors_.size(); }
    const NpcActor* actor(std::size_t index) const noexcept;
    // NPC_get_damage 865556630856137: walkers (family 1062) and mutants
    // 716/849/934 scale by byt_hp (times 0.5 when fs_buff is NOT active);
    // other objects take plain damage.
    void damage(std::size_t index, float amount, float byt_hp = 1.0f) noexcept;
    void set_fs_buff(std::size_t index, bool buff) noexcept;
    void set_all_fs_buff(bool buff) noexcept;
    bool fs_buff_applied() const noexcept { return fs_buff_applied_; }

private:
    std::vector<NpcActor> actors_{};
    bool fs_buff_applied_{};
    float ai_state_tick_{};
    float ai_player_x_{};
    float ai_player_y_{};
    bool ai_has_player_{};
};

} // namespace minidayz
