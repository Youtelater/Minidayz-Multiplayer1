#pragma once
#include <algorithm>
#include <cmath>

namespace minidayz::persistence {
// Native 3DS autosave scheduling, not an original game mechanic.
// Synchronous SD writes must not interrupt active controls. A due save
// stays pending until half a second of idle time; explicit checkpoints
// (pause save, travel, death, exit, original Save_run_progress) bypass it.
class IdleAutosave {
public:
    static constexpr float kInterval=15.0f;
    static constexpr float kIdleSeconds=0.5f;
    bool update(float dt,bool active) noexcept {
        if(!std::isfinite(dt) || dt<0.0f)dt=0.0f;
        elapsed_=std::min(kInterval,elapsed_+dt);
        idle_=active?0.0f:std::min(kIdleSeconds,idle_+dt);
        return elapsed_>=kInterval && idle_>=kIdleSeconds;
    }
    void reset() noexcept {elapsed_=0.0f;idle_=0.0f;}
    void request_retry() noexcept {elapsed_=kInterval;idle_=0.0f;}
private:
    float elapsed_{};
    float idle_{};
};
} // namespace minidayz::persistence
