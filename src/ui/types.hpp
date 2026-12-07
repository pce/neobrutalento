#pragma once
#include <allegro5/allegro.h>
#include <cstdint>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include "ui/theme.hpp"
#include "core/input.hpp"

namespace ui {

enum class LayoutDir : uint8_t { VBox, HBox };

struct Rect {
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;

    constexpr bool contains(float px, float py) const {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }
};

// Fast FNV-1a compile-time / runtime hash for automatic widget IDs
constexpr uint32_t hash_id(std::string_view sv, uint32_t seed = 2166136261u) {
    for (char c : sv) {
        seed ^= static_cast<uint8_t>(c);
        seed *= 16777619u;
    }
    return seed;
}

struct Container {
    LayoutDir dir = LayoutDir::VBox;
    Rect bounds{};
    float cursor = 0.0f;
};

struct State {
    NeoTheme theme;
    ALLEGRO_FONT* font = nullptr;

    // Frame pointer & keyboard snapshot
    float mouse_x = 0.0f, mouse_y = 0.0f;
    bool mouse_down = false;
    bool mouse_clicked = false;
    bool show_touch_controls = true;

    // Active interaction & debounce/throttle state
    uint32_t active_id = 0;      // Widget currently being dragged (e.g., slider)
    uint32_t disabled_id = 0;    // Widget temporarily locked after click
    float lockout_timer = 0.0f;  // Cooldown remaining (prevents double-toggle bounce)
    float default_debounce = 0.16f;

    // Layout container stack
    std::vector<Container> stack;

    // Legacy compatibility flag for simple demos
    bool panel_collapsed = false;

    void begin_frame(const input::State& in, float dt) {
        mouse_x = in.pointer_x;
        mouse_y = in.pointer_y;
        mouse_down = in.pointer_down;
        mouse_clicked = in.pointer_clicked;
        stack.clear();

        if (!mouse_down) active_id = 0;
        if (lockout_timer > 0.0f) {
            lockout_timer = std::max(0.0f, lockout_timer - dt);
            if (lockout_timer <= 0.0f) disabled_id = 0;
        }
    }

    bool is_throttled(uint32_t id) const {
        return (disabled_id == id && lockout_timer > 0.0f);
    }

    // Consumes the click for this frame and throttles this widget ID briefly
    bool consume_click(uint32_t id, float cooldown = -1.0f) {
        if (!mouse_clicked || is_throttled(id)) return false;
        mouse_clicked = false; // Prevent click-through to widgets underneath
        disabled_id = id;
        lockout_timer = (cooldown >= 0.0f) ? cooldown : default_debounce;
        return true;
    }
};

} // namespace ui
