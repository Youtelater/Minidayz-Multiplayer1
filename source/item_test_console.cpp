#include "item_test_console.hpp"

#include "minidayz/engine.hpp"
#include "minidayz/generated/item_catalog.hpp"
#include "minidayz/ground_loot.hpp"

#include <cstdio>
#include <limits>

namespace minidayz {
namespace {

constexpr int kKeyWidth = 46;
constexpr int kKeyHeight = 28;
constexpr int kKeyLeft = 16;
constexpr int kKeyTop = 82;

bool is_item_record(std::uint16_t id) noexcept {
    // These catalog IDs are menu actions: Build Mode and Experience Shop.
    return id != 66 && id != 67;
}

const char* item_name(std::uint16_t id) noexcept {
    return is_item_record(id) ? items::source_item_name(id) : nullptr;
}

std::uint16_t adjacent_item(std::uint16_t id, bool forward) noexcept {
    if (forward) {
        for (const auto& item : items::kItemDefinitions) {
            if (item.id > id && item.name[0] != '\0' && is_item_record(item.id)) return item.id;
        }
    } else {
        for (std::size_t i = items::kItemDefinitionCount; i > 0; --i) {
            const auto& item = items::kItemDefinitions[i - 1];
            if (item.id < id && item.name[0] != '\0' && is_item_record(item.id)) return item.id;
        }
    }
    return id;
}

} // namespace

bool ItemTestConsole::update(const InputState& input, items::GroundLootSystem& ground,
                             float x, float y) noexcept {
    if (input.pressed & KEY_SELECT) {
        if (!(input.held & KEY_L)) {
            open_ = !open_;
            touching_ = input.touching;
            feedback_ = nullptr;
            return true;
        }
    }
    if (!open_) return false;

    const bool tap = input.touching && !touching_;
    touching_ = input.touching;
    const int px = input.touch.px;
    const int py = input.touch.py;
    const auto in = [=](int left, int top, int width, int height) noexcept {
        return tap && px >= left && px < left + width && py >= top && py < top + height;
    };

    if ((input.pressed & KEY_B) || in(171, 156, 132, 30)) {
        open_ = false;
        return true;
    }
    const bool select_id = in(16, 34, 140, 23);
    const bool select_quantity = in(171, 34, 132, 23);
    if (select_id || select_quantity) {
        editing_quantity_ = select_quantity;
        replace_on_digit_ = true;
    }
    if (input.pressed & (KEY_DLEFT | KEY_DRIGHT)) {
        item_id_ = adjacent_item(item_id_, (input.pressed & KEY_DRIGHT) != 0);
        feedback_ = nullptr;
    }

    if (in(kKeyLeft, kKeyTop, kKeyWidth * 3, kKeyHeight * 4)) {
        constexpr int digits[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, -1, 0, -2};
        const int column = (px - kKeyLeft) / kKeyWidth;
        const int row = (py - kKeyTop) / kKeyHeight;
        const int digit = digits[row * 3 + column];
        auto& field = editing_quantity_ ? quantity_ : item_id_;
        if (digit == -1) field = 0;
        else if (digit == -2) field /= 10;
        else {
            const unsigned next = (replace_on_digit_ ? 0u : static_cast<unsigned>(field) * 10u) + digit;
            if (next <= std::numeric_limits<std::uint16_t>::max())
                field = static_cast<std::uint16_t>(next);
        }
        replace_on_digit_ = false;
        feedback_ = nullptr;
    }

    if ((input.pressed & KEY_A) || in(171, 112, 132, 35)) {
        if (!item_name(item_id_))
            feedback_ = "Enter a valid item ID.";
        else if (!quantity_ || quantity_ > items::source_max_stack(item_id_))
            feedback_ = "Use a quantity within the stack range.";
        else if (!ground.add({item_id_, quantity_, items::kUseSourceItemCondition}, x + 14.0f, y + 6.0f))
            feedback_ = "Could not place loot. The ground list may be full.";
        else
            feedback_ = "Spawned beside you.";
    }
    return true;
}

void ItemTestConsole::render(Renderer& renderer) const noexcept {
    renderer.reset_camera();
    renderer.draw_solid_rect(0, 0, 320, 240, C2D_Color32(22, 28, 33, 255), 0.05f);
    renderer.draw_text("Item test console", 16, 9, 0.53f);
    const auto button = [&](int x, int y, int width, int height,
                            const char* label, bool active = false) noexcept {
        const auto color = active ? C2D_Color32(40, 103, 91, 255) : C2D_Color32(47, 57, 65, 255);
        renderer.draw_solid_rect(x, y, width, height, color, 0.3f);
        renderer.draw_text(label, x + 8, y + 4, 0.39f);
    };
    char text[96];
    std::snprintf(text, sizeof(text), "Item ID  %u", static_cast<unsigned>(item_id_));
    button(16, 34, 140, 23, text, !editing_quantity_);
    std::snprintf(text, sizeof(text), "Quantity  %u", static_cast<unsigned>(quantity_));
    button(171, 34, 132, 23, text, editing_quantity_);
    const char* name = item_name(item_id_);
    renderer.draw_text(name ? name : "Enter an item ID or browse with Left / Right", 16, 61, 0.37f);
    if (name) {
        std::snprintf(text, sizeof(text), "Stack range  1-%u",
                      static_cast<unsigned>(items::source_max_stack(item_id_)));
        renderer.draw_text(text, 171, 82, 0.36f);
    }

    constexpr const char* keys[] = {"1", "2", "3", "4", "5", "6",
                                    "7", "8", "9", "CLR", "0", "DEL"};
    for (int i = 0; i < 12; ++i)
        button(kKeyLeft + (i % 3) * kKeyWidth, kKeyTop + (i / 3) * kKeyHeight,
               kKeyWidth - 3, kKeyHeight - 3, keys[i]);

    button(171, 112, 132, 35, "A  Spawn", true);
    button(171, 156, 132, 30, "B  Close");
    renderer.draw_text(feedback_ ? feedback_ : "Spawned loot can be saved.",
                       16, 204, 0.37f);
}

} // namespace minidayz
