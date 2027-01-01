#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include "minidayz/source_pox.hpp"

namespace minidayz::stage1 {

// Root Game_events / Interaction / Throwing. The original does not have a
// generic "throw" button: item_activate sets player variable 27 to a throw
// mode and starts a 10 second player Timer, then the drag release in the
// Throwing group spawns the body object towards the release point.
//
// Item activation (exact source branches):
//   Flare 20            branch 4034558874246005  var27 = 1, Timer "lei3" 10
//   F1 grenade 21       branch 2175922693531284  var27 = 2, Timer "lei1" 10
//   Molotov 102         branch 741469125435954   var27 = 3, Timer "lei4" 10
//   M18 smoke 119       branch 330071806134744   var27 = 4, Timer "lei2" 10
//   VOG-25 729          branch 610331637953213   var27 = 5, Timer "lei5" 10
//   C-4 747 secondary   branch 450927945875991   var27 = 6, Timer "lei6" 10
//   Pox Vial 793        branch 4211828781715799  var27 = 7, Timer "lei7" 10
//
// C-4 primary use is NOT a throw and has no fuse: item_activate 747
// branch 392360777349598 waits 2 s and places object 1337, then the player
// detonates it with the interact button on 1337. That path lives in
// source_c4.hpp. The secondary branch below throws body t267 with visual
// t919 frame 2 ("c4-sheet1"); its created body starts Timer "zapal" 2 s
// (event 3589983059947956) and expiry event 352900676842058 creates 1338,
// plays c4_boom at -5 dB and destroys 267.
//
// Release (event 6777822916047746 and its children 5814827842991628,
// 5829906809895234, 452610694306869, 475158449871966, 254615976203294,
// 681784354428702):
//   * pick the body object on layer "Buildings_base_top"
//   * Bullet 126: set angle from the player to the release point
//   * Bullet 88:  set speed = distance(player, release) * 1.5
//   * Bullet 173: set gravity = distance(player, release) * 0.75
//   * Rotate 194: random angle 180..360 for the visual
//   * player var27 = 0 and the mode Timer is set to 0 seconds
// The 1.5 and 0.75 multipliers are the source values; the port must not
// replace them with a fixed tile distance.
//
// Body objects and their source behaviour lists:
//   t265 flare    Bullet, Fade, DestroyOutsideLayout, Timer
//   t267 grenade  Bullet, Timer
//   t899 molotov  Bullet
//   t1023 smoke   Bullet, Timer
// The grenade and smoke bodies start Timer "zapal" for 2 seconds when they
// are created (events 3589983059947956 and 525066324407176). On expiry the
// explosion or smoke effect runs (events 3262469455501187 and 182093767999487).
//
// Molotov impact (event 687836433584877, condition 899:256, on collision with
// "Buildings"): sound "bottle_break_0", light t261 Fade 5, and two t900 plus
// three t901 flames with Fade 5 pinned around the impact. Event 366874236958038
// calls NPC_get_damage 15 while an NPC overlaps t900/t901/t1389. Its parent
// event 954764562717655 is the system "Every 0.1 seconds" trigger, so the
// source repeats the damage check every 0.1 s.
//
// The explosion damage value is NOT a single constant in the source: the
// damage zone instance variable 0 carries the base and the call subtracts a
// random 0..4 before NPC_get_damage (event 611.../336949464704267 sets local
// "dmg" from instance variable 0). Callers must pass that base value, so
// explosion_damage() below is explicit input, not an invented number.
//
// The smoke area t1024 (250 px frame, "grenade_smoke_area") has Fade but the
// export never sets its fade time, so smoke_seconds is also caller input.
class SourceThrowable {
public:
    enum class Kind : std::uint8_t {
        none,
        flare,
        frag_grenade,
        molotov,
        smoke_grenade,
        vog25,
        c4,
        pox_vial
    };

    struct Spec {
        std::uint16_t item_id;
        Kind kind;
        std::uint16_t body_object;
        std::uint16_t visual_object;
        std::uint8_t source_mode;
        float fuse_seconds;
        float light_seconds;
        float fire_seconds;
        float fire_radius;
        float smoke_radius;
        const char* arm_sound;
        const char* throw_sound;
        const char* effect_sound;
    };

    struct Impact {
        enum class Type : std::uint8_t {
            none,
            flare_light,
            fire,
            explosion,
            smoke,
            pox_cloud
        };
        Type type{};
        Kind kind{};
        float x{};
        float y{};
        float radius{};
        float seconds{};
        explicit operator bool() const noexcept { return type != Type::none; }
    };

    // Player variable 27 values from the six item_activate branches.
    static constexpr std::uint16_t kSourceThrowModeVariable = 27;
    static constexpr std::uint8_t kSourceFlareMode = 1;
    static constexpr std::uint8_t kSourceFragMode = 2;
    static constexpr std::uint8_t kSourceMolotovMode = 3;
    static constexpr std::uint8_t kSourceSmokeMode = 4;
    static constexpr std::uint8_t kSourceVog25Mode = 5;
    static constexpr std::uint8_t kSourceC4Mode = 6;
    static constexpr std::uint8_t kSourcePoxMode = 7;

    // 181:106 "Timer" with 10 seconds on every throw-mode branch.
    static constexpr float kSourceArmSeconds = 10.0f;
    // 265:88 / 267:88 / 899:88 / 1023:88 speed = distance * 1.5.
    static constexpr float kSourceSpeedFactor = 1.5f;
    // 265:173 / 267:173 / 899:173 / 1023:173 gravity = distance * 0.75.
    static constexpr float kSourceGravityFactor = 0.75f;
    // 267:106 / 1023:106 Timer "zapal" 2 seconds.
    static constexpr float kSourceFuseSeconds = 2.0f;
    // 265:106 Timer "fuel" 100 seconds (the lit flare duration).
    static constexpr float kSourceFlareFuelSeconds = 100.0f;
    // 261:121 Fade 5 for the molotov light and 900:121 / 901:121 Fade 5.
    static constexpr float kSourceFireSeconds = 5.0f;
    // 900:97 / 901:97 random angle 0..360 and random distance 0..100.
    static constexpr float kSourceFireRadius = 100.0f;
    // Event 366874236958038 calls NPC_get_damage 15 while an NPC overlaps
    // t900/t901/t1389. Its parent event 954764562717655 runs the system
    // "Every 0.1 seconds" trigger (condition -1:77, parameter 0.1), so the
    // source repeats the damage check every 0.1 s.
    static constexpr float kSourceFireDamage = 15.0f;
    static constexpr float kSourceFireDamageInterval = 0.1f;
    // 1024 frame "grenade_smoke_area" is 250 px wide.
    static constexpr float kSourceSmokeRadius = 250.0f;
    // 265:106 Timer "Noise" 3 seconds on a thrown flare.
    static constexpr float kSourceFlareNoiseSeconds = 3.0f;
    // Rotate 194 random 180..360 on the thrown visual only.
    static constexpr float kSourceSpinMinDegrees = 180.0f;
    static constexpr float kSourceSpinMaxDegrees = 360.0f;

    static constexpr std::size_t kSpecCount = 8;
    static const Spec& spec_at(std::size_t index) noexcept {
        return specs()[index < kSpecCount ? index : 0];
    }
    static const Spec* spec_for_item(std::uint16_t item_id) noexcept {
        if (item_id == 0) return nullptr;
        for (std::size_t i = 0; i < kSpecCount; ++i)
            if (spec_at(i).item_id == item_id) return &spec_at(i);
        return nullptr;
    }
    static const Spec* spec_for_kind(Kind kind) noexcept {
        if (kind == Kind::none) return nullptr;
        for (std::size_t i = 0; i < kSpecCount; ++i)
            if (spec_at(i).kind == kind) return &spec_at(i);
        return nullptr;
    }
    static bool throwable_item(std::uint16_t item_id) noexcept {
        return spec_for_item(item_id) != nullptr;
    }

    // Arm a throwable. The original consumes the item on a successful throw,
    // so the caller keeps it until throw_at() succeeds.
    bool arm(std::uint16_t item_id) noexcept {
        const Spec* entry = spec_for_item(item_id);
        if (!entry || flying_) return false;
        spec_ = entry;
        arm_seconds_ = kSourceArmSeconds;
        return true;
    }
    bool armed() const noexcept { return spec_ && arm_seconds_ > 0.0f; }
    float arm_remaining() const noexcept { return arm_seconds_; }
    Kind armed_kind() const noexcept { return spec_ ? spec_->kind : Kind::none; }
    std::uint8_t source_mode() const noexcept {
        return spec_ ? spec_->source_mode : 0;
    }
    void cancel() noexcept {
        spec_ = nullptr;
        arm_seconds_ = 0.0f;
    }

    // The original sets speed and gravity from the distance between the
    // player and the release point, then rotates the visual randomly.
    bool throw_at(float origin_x, float origin_y, float target_x,
                  float target_y) noexcept {
        if (!armed() || flying_) return false;
        if (!finite(origin_x) || !finite(origin_y) || !finite(target_x) ||
            !finite(target_y))
            return false;
        const float dx = target_x - origin_x;
        const float dy = target_y - origin_y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        // Source events divide by the distance through the angle expression,
        // so a zero-length drag has no direction. The original target is the
        // press point of the drag control, which is never the player
        // position; reject that degenerate case instead of inventing one.
        if (!(distance > 0.0f)) return false;
        x_ = origin_x;
        y_ = origin_y;
        vx_ = dx / distance * (distance * kSourceSpeedFactor);
        vy_ = dy / distance * (distance * kSourceSpeedFactor);
        gravity_ = distance * kSourceGravityFactor;
        fuse_ = spec_->fuse_seconds;
        age_ = 0.0f;
        flying_ = true;
        resting_ = false;
        arm_seconds_ = 0.0f;
        return true;
    }

    bool flying() const noexcept { return flying_; }
    bool resting() const noexcept { return resting_; }
    bool active() const noexcept {
        return armed() || flying_ || resting_;
    }
    Kind kind() const noexcept { return spec_ ? spec_->kind : Kind::none; }
    float x() const noexcept { return x_; }
    float y() const noexcept { return y_; }
    float vx() const noexcept { return vx_; }
    float vy() const noexcept { return vy_; }
    float gravity() const noexcept { return gravity_; }
    float fuse_remaining() const noexcept { return fuse_; }
    float age() const noexcept { return age_; }

    // Spin angle the visual uses (Rotate 194, random 180..360). The caller
    // supplies one random unit value, like the other source rolls.
    float visual_spin(float random_unit) const noexcept {
        const float unit = std::min(1.0f, std::max(0.0f, random_unit));
        return kSourceSpinMinDegrees +
               (kSourceSpinMaxDegrees - kSourceSpinMinDegrees) * unit;
    }

    void update(float seconds, bool hit_solid) noexcept {
        if (!finite(seconds) || seconds <= 0.0f) return;
        if (!active()) return;
        age_ += seconds;
        if (flying_) {
            x_ += vx_ * seconds;
            y_ += vy_ * seconds;
            vy_ += gravity_ * seconds;
            if (hit_solid) strike();
        } else if (arm_seconds_ > 0.0f) {
            arm_seconds_ = std::max(0.0f, arm_seconds_ - seconds);
            if (arm_seconds_ == 0.0f) spec_ = nullptr;
            return;
        }
        if (fuse_ > 0.0f) {
            fuse_ = std::max(0.0f, fuse_ - seconds);
            if (fuse_ == 0.0f) detonate();
        }
    }

    // Exactly one pending impact, if any.
    bool take_impact(Impact& out) noexcept {
        if (!pending_) return false;
        out = pending_;
        pending_ = {};
        return true;
    }

    void clear() noexcept {
        *this = SourceThrowable{};
    }

private:
    static bool finite(float value) noexcept {
        return std::isfinite(value);
    }
    static const Spec* specs() noexcept {
        static const Spec table[kSpecCount] = {
            // Flare 20: light source, no fuse; the 100 s fuel Timer is set
            // when the flare is lit, and the source plays "flare_burn" as a
            // looping cue. Body t265, visual t924 ("flare_visual").
            {20, Kind::flare, 265, 924, kSourceFlareMode, 0.0f,
             kSourceFlareFuelSeconds, 0.0f, 0.0f, 0.0f, nullptr,
             "flare_throw", "flare_burn"},
            // F1 grenade 21: body t267, visual t919 ("f1_grenade_visual"),
            // Timer "zapal" 2 s, explosion cue "f1_explode".
            {21, Kind::frag_grenade, 267, 919, kSourceFragMode,
             kSourceFuseSeconds, 0.0f, 0.0f, 0.0f, 0.0f, "gren pin",
             nullptr, "f1_explode"},
            // Molotov 102: body t899 (frame f1_grenade_active), visual t925
            // ("molotov_visual"). No fuse: it breaks on a building and
            // creates the 5 s fire. "Match_0" is the arm cue,
            // "bottle_break_0" the impact cue, "punch_swipes_0" the spawn.
            {102, Kind::molotov, 899, 925, kSourceMolotovMode, 0.0f, 0.0f,
             kSourceFireSeconds, kSourceFireRadius, 0.0f, "Match_0",
             "punch_swipes_0", "bottle_break_0"},
            // M18 smoke grenade 119: body t1023, visual t1022, Timer
            // "zapal" 2 s, then t1024 "grenade_smoke_area" 250 px and cue
            // "Smokegrenade".
            {119, Kind::smoke_grenade, 1023, 1022, kSourceSmokeMode,
             kSourceFuseSeconds, 0.0f, 0.0f, 0.0f, kSourceSmokeRadius,
             nullptr, nullptr, "Smokegrenade"},
            // VOG-25 729: same t267 body and 2 s "zapal" fuse as the F1.
            {729, Kind::vog25, 267, 919, kSourceVog25Mode,
             kSourceFuseSeconds, 0.0f, 0.0f, 0.0f, 0.0f, nullptr, nullptr,
             "f1_explode"},
            // C-4 747 secondary throw only: body t267, visual t919 (the
            // release event selects frame 2 "c4-sheet1"), Timer zapal 2 s,
            // expiry creates 1338 and plays "c4_boom" at -5 dB. Primary
            // placement (no fuse, interact detonation) is source_c4.hpp.
            {747, Kind::c4, 267, 919, kSourceC4Mode, kSourceFuseSeconds,
             0.0f, 0.0f, 0.0f, 0.0f, nullptr, nullptr, "c4_boom"},
            // Pox Vial 793: branch 4211828781715799 sets var27=7, Timer
            // "lei7" 10 s and plays "gren pin"; release 8146007192820003
            // spawns body t1442 on Buildings_base_top with speed/gravity
            // distance factors, visual t1443 random spin, and no fuse.
            // Impact 174012314913754 creates cloud t1444 on Buildings, plays
            // "bottle_break_0" at -10 dB and calls noice 200.
            {793, Kind::pox_vial,
             minidayz::items::SourcePoxCloud::kVialBody,
             minidayz::items::SourcePoxCloud::kVialVisual,
             kSourcePoxMode, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, "gren pin",
             nullptr, "bottle_break_0"},
            // Index 0 is the null spec so spec_at(0) is safe.
            {0, Kind::none, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             nullptr, nullptr, nullptr}};
        return table;
    }

    void strike() noexcept {
        flying_ = false;
        resting_ = true;
        vx_ = vy_ = gravity_ = 0.0f;
        if (!spec_) return;
        if (spec_->kind == Kind::molotov) {
            // 899:256 breaks the bottle on "Buildings"; the fuse is empty so
            // the file is destroyed after the fire objects are created.
            pending_ = {Impact::Type::fire, spec_->kind, x_, y_,
                        spec_->fire_radius, spec_->fire_seconds};
            fuse_ = 0.0f;
            spec_ = nullptr;
            resting_ = false;
            return;
        }
        if (spec_->kind == Kind::flare) {
            // The flare is lit for its 100 s fuel Timer; the source also
            // starts a 3 s "Noise" Timer on the thrown body.
            pending_ = {Impact::Type::flare_light, spec_->kind, x_, y_, 0.0f,
                        spec_->light_seconds};
            spec_ = nullptr;
            resting_ = false;
            return;
        }
        if (spec_->kind == Kind::pox_vial) {
            // 174012314913754 creates cloud t1444 on Buildings and destroys
            // the vial. Cloud radius/intervals match the decoded Fade and
            // hazard events.
            pending_ = {Impact::Type::pox_cloud, spec_->kind, x_, y_,
                        minidayz::items::SourcePoxCloud::kRadius,
                        minidayz::items::SourcePoxCloud::kLifetimeSeconds};
            fuse_ = 0.0f;
            spec_ = nullptr;
            resting_ = false;
        }
    }

    void detonate() noexcept {
        if (!spec_) return;
        const Kind kind = spec_->kind;
        Impact::Type type = Impact::Type::explosion;
        if (kind == Kind::smoke_grenade) type = Impact::Type::smoke;
        pending_ = {type, kind, x_, y_, spec_->smoke_radius, 0.0f};
        flying_ = resting_ = false;
        spec_ = nullptr;
    }

    const Spec* spec_{};
    float arm_seconds_{};
    float x_{}, y_{}, vx_{}, vy_{}, gravity_{};
    float fuse_{}, age_{};
    bool flying_{}, resting_{};
    Impact pending_{};
};

// Molotov fire area: t900/t901 flames with Fade 5 and the t1390 damage zone
// applying NPC_get_damage 15 on the Every 0.1 seconds event 954764562717655.
class SourceFireField {
public:
    static constexpr float kSourceSeconds = SourceThrowable::kSourceFireSeconds;
    static constexpr float kSourceRadius = SourceThrowable::kSourceFireRadius;
    static constexpr float kSourceDamage = SourceThrowable::kSourceFireDamage;
    static constexpr float kSourceDamageInterval =
        SourceThrowable::kSourceFireDamageInterval;

    void start(float x, float y) noexcept {
        x_ = x;
        y_ = y;
        seconds_ = kSourceSeconds;
        // The source damages as soon as the fire zone exists, so the first
        // tick is already due at start.
        tick_delay_ = kSourceDamageInterval;
    }
    bool active() const noexcept { return seconds_ > 0.0f; }
    float x() const noexcept { return x_; }
    float y() const noexcept { return y_; }
    float radius() const noexcept { return kSourceRadius; }
    float remaining() const noexcept { return seconds_; }
    void clear() noexcept { *this = SourceFireField{}; }

    void update(float seconds) noexcept {
        if (!std::isfinite(seconds) || seconds <= 0.0f) return;
        if (!active()) return;
        seconds_ = std::max(0.0f, seconds_ - seconds);
        tick_delay_ += seconds;
    }
    // True once per 0.1 s while the fire burns. The caller applies
    // kSourceDamage to every target inside kSourceRadius.
    bool take_damage_tick() noexcept {
        if (!active()) return false;
        if (tick_delay_ < kSourceDamageInterval) return false;
        tick_delay_ -= kSourceDamageInterval;
        return true;
    }

private:
    float x_{}, y_{}, seconds_{}, tick_delay_{};
};

// A thrown or placed flare keeps the t261 light pinned for the fuel timer.
class SourceFlareLight {
public:
    static constexpr float kSourceSeconds =
        SourceThrowable::kSourceFlareFuelSeconds;

    void start(float x, float y) noexcept {
        x_ = x;
        y_ = y;
        seconds_ = kSourceSeconds;
    }
    bool active() const noexcept { return seconds_ > 0.0f; }
    float x() const noexcept { return x_; }
    float y() const noexcept { return y_; }
    float remaining() const noexcept { return seconds_; }
    void clear() noexcept { *this = SourceFlareLight{}; }
    void update(float seconds) noexcept {
        if (!std::isfinite(seconds) || seconds <= 0.0f) return;
        if (!active()) return;
        seconds_ = std::max(0.0f, seconds_ - seconds);
    }

private:
    float x_{}, y_{}, seconds_{};
};

} // namespace minidayz::stage1
