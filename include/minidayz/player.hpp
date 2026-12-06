#pragma once

#include <cstdint>

namespace minidayz {

enum class PlayerFacing : std::uint8_t { down, up, left, right };
enum class PlayerAnimation : std::uint8_t { idle, walk, run, dead };
enum class PlayerDeathReason : std::uint8_t { none, hunger, thirst, cold, other };
enum class SurvivalDifficulty : std::uint8_t { novice, regular, veteran };

// Object 679 is the default player skin (player_skin_def_2) in the extracted inventory.
inline constexpr std::uint16_t kSourcePlayerObject = 679;

struct PlayerState {
    float x{};
    float y{};
    float health{};
    float hunger{};
    float thirst{};
    float temperature{};
    float bleeding{};
    float infection{};
    PlayerFacing facing{PlayerFacing::down};
    PlayerAnimation animation{PlayerAnimation::idle};
    std::uint32_t animation_frame{};
    float animation_elapsed{};
    bool alive{true};
    PlayerDeathReason death_reason{PlayerDeathReason::none};
};

// Numeric movement/survival tuning is injected from source-equivalent rules.
// Movement remains preview-tuned; survival drain rates use the extracted
// original difficulty values and five-second source cadence.
struct PlayerArmorProtection {
    float helmet{};
    float outerwear{};
    float vest{};
    float pants{};
};

struct PlayerRules {
    float walk_speed{};
    float run_speed{};
    float collision_half_width{};
    float collision_half_height{};
    // Offset of the collision rectangle's centre from the sprite hotspot.
    // Original PlayerBase object193 has a 2x2 sprite at hotspot(1,1),
    // unlike its 30x30 graphical skin; defaults preserve host tests.
    float collision_offset_x{};
    float collision_offset_y{};
    float max_health{};
    float max_hunger{};
    float max_thirst{};
    float max_bleeding{};
    float max_infection{};
    float hunger_drain_per_second{};
    float thirst_drain_per_second{};
    float starvation_damage_per_second{};
    float dehydration_damage_per_second{};
    float bleeding_damage_per_severity_second{};
    float infection_damage_per_severity_second{};
    float regeneration_per_second{};
    float temperature_change_per_second{};
    float min_temperature{};
    float max_temperature{};
};

// Source rates are expressed per second after converting the original
// five-second hunger/thirst cadence into the native frame-time update.
PlayerRules source_survival_rules(SurvivalDifficulty difficulty) noexcept;

struct PlayerInput {
    float move_x{};
    float move_y{};
    bool run{};
};

// The 3DS Circle Pad reports positive Y upward.
PlayerInput player_input_from_circle_pad(std::int16_t x,std::int16_t y) noexcept;

using PlayerCollisionQuery = bool (*)(void* context, float x, float y) noexcept;

struct PlayerMoveResult {
    float dx{};
    float dy{};
    bool blocked_x{};
    bool blocked_y{};
};

struct PlayerSurvivalResult {
    float health_lost{};
    float hunger_lost{};
    float thirst_lost{};
    bool died{};
};

class PlayerSystem {
public:
    explicit PlayerSystem(const PlayerState& initial) noexcept;

    const PlayerState& state() const noexcept { return state_; }
    PlayerState& state_for_setup() noexcept { return state_; }

    // PlayerState is the portable save payload. Restore rejects malformed
    // values instead of allowing NaNs or invalid enum values into runtime.
    PlayerState snapshot() const noexcept { return state_; }
    bool restore(const PlayerState& saved) noexcept;

    PlayerMoveResult update_movement(
        const PlayerInput& input,
        float delta_seconds,
        const PlayerRules& rules,
        PlayerCollisionQuery is_blocked = nullptr,
        void* collision_context = nullptr) noexcept;

    PlayerSurvivalResult update_survival(
        float delta_seconds, const PlayerRules& rules) noexcept;

    // Original Player stats and sleep both consume needs once per five
    // seconds. The sleep-only Sweethome gain precedes the <0 damage checks.
    void apply_source_needs_tick(const PlayerRules& rules, bool camel,
                                 bool hamster, float sleep_gain=0.0f) noexcept;

    // Original States UID 682069609915818: one-second active bleeding
    // damage, with Metabolism >=1 reducing 0.5 to 0.25.
    void apply_source_bleeding_tick(std::uint8_t metabolism_level) noexcept;
    // Original States UID 4922311396419063: var35 == 1 loses one
    // health at the normal five-second live event (not the sleep repeat).
    void apply_source_infection_tick() noexcept;

    // Maps the state/facing to the original player object's animation order:
    // idle_* = 0..3 and run_* = 4..7 for the default skin.
    // Source-derived skin object controls frame count/timing. A character
    // can change appearance without resetting health, warmth or equipment.
    void set_source_skin(std::uint16_t object) noexcept;
    std::uint16_t source_skin() const noexcept { return source_skin_object_; }
    std::uint16_t source_animation_index() const noexcept;
    std::uint32_t source_animation_frame() const noexcept {
        return state_.animation_frame;
    }

    void apply_damage(float amount) noexcept;
    void apply_damage(float amount, const PlayerArmorProtection& protection) noexcept;
    void apply_damage(float amount, PlayerDeathReason cause) noexcept;
    void kill(PlayerDeathReason reason) noexcept;
    void heal(float amount, float max_health) noexcept;
    void adjust_hunger(float amount, float max_hunger) noexcept;
    void adjust_thirst(float amount, float max_thirst) noexcept;
    void adjust_temperature(float amount, float min_temperature,
                            float max_temperature) noexcept;
    // Original Player Stats event 4824763499434787 assigns a literal
    // Day_cold minus clothing warmth. Preserve negative cold exposure
    // without the preview meter's artificial -10..10 limits.
    void set_source_temperature(float source_value) noexcept;
    // Exact original Player stats -> States five-second tick:
    // actor var16 += global Player_temperature / 2
    //   (Construct UID 471091765829229).
    // If actor var16 < 0, set actor var16=0 and subtract 0.25 health
    //   (UID 8552060907536112).
    // The global weather exposure is deliberately NOT the player body
    // temperature. The latter is persisted in PlayerState.temperature.
    bool apply_source_body_temperature_tick(float weather_exposure) noexcept;
    void set_bleeding(float severity, float max_severity) noexcept;
    void set_infection(float severity, float max_severity) noexcept;

private:
    static float clamp(float value, float low, float high) noexcept;
    void update_life_state() noexcept;
    void advance_animation(float delta_seconds) noexcept;
    PlayerState state_{};
    std::uint16_t source_skin_object_{kSourcePlayerObject};
};

} // namespace minidayz
