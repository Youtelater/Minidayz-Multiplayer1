#pragma once

#include <cstdint>

namespace minidayz {

struct InputState;
class Renderer;
namespace items { class GroundLootSystem; }

class ItemTestConsole {
public:
    bool update(const InputState& input, items::GroundLootSystem& ground,
                float x, float y) noexcept;
    void render(Renderer& renderer) const noexcept;
    bool is_open() const noexcept { return open_; }

private:
    std::uint16_t item_id_{};
    std::uint16_t quantity_{1};
    bool open_{};
    bool editing_quantity_{};
    bool replace_on_digit_{};
    bool touching_{};
    const char* feedback_{};
};

} // namespace minidayz
