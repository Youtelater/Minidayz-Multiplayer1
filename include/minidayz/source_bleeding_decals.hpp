#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace minidayz::world_source {

struct SourceBloodDecal {
    float x{};
    float y{};
    float angle{};
    float remaining{};
    std::uint8_t frame{};

    float opacity() const noexcept {
        return std::clamp(remaining,0.0f,1.0f);
    }
};

// Sprite251 Fade properties are 0s fade-in, 50s wait and 1s fade-out,
// then destroy. The one-second bleed event can sustain 51 instances.
class SourceBleedingDecals {
public:
    void clear() noexcept {decals_={};next_=0;}

    void update(float dt) noexcept {
        if(!std::isfinite(dt) || dt<=0.0f)return;
        for(auto& decal:decals_)
            decal.remaining=std::max(0.0f,decal.remaining-dt);
    }
    void spawn(float x,float y,std::uint32_t frame_draw,
               std::uint32_t angle_draw,float age) noexcept {
        constexpr std::uint8_t frames[]{1,2,0};
        const auto choice=(static_cast<std::uint64_t>(frame_draw)*3)>>32;
        constexpr double full_turn=6.28318530717958647692;
        // Spawn from the Sprite181 head image point, then add 15 to Y.
        const float angle=static_cast<float>(angle_draw*(full_turn/4294967296.0));
        decals_[next_]={x,y+17.0f,angle,std::max(0.0f,51.0f-age),frames[choice]};
        next_=(next_+1)%decals_.size();
    }
    auto size() const noexcept {return decals_.size();}
    const SourceBloodDecal& at_in_creation_order(std::size_t index) const noexcept {
        return decals_[(next_+index)%decals_.size()];
    }
private:
    std::array<SourceBloodDecal,51> decals_{};
    std::size_t next_{};
};

} // namespace minidayz::world_source
