#pragma once
#include <allegro5/allegro_font.h>
#include <string_view>
#include "ui/layout.hpp"

namespace ui {

inline bool button(State& s, std::string_view label, float size = 36.0f,
                   FontRole role = FontRole::Body, bool enabled = true) {
    const auto& t = s.theme;
    Rect r = next_slot(s, size);
    uint32_t id = hash_id(label, static_cast<uint32_t>(r.x) ^ (static_cast<uint32_t>(r.y) << 16));

    bool throttled = s.is_throttled(id);
    bool interactive = enabled && !throttled;
    bool hovered = interactive && r.contains(s.mouse_x, s.mouse_y);
    bool pressed = hovered && s.mouse_down;

    ALLEGRO_COLOR fill = !interactive ? t.accent : get_color(t, hovered, pressed);
    ALLEGRO_COLOR text_col = (pressed) ? t.bg : t.ink;

    draw_brutal_card(t, r, fill, interactive);

    if (ALLEGRO_FONT* f = t.font(role)) {
        std::string tmp(label);
        int tw = al_get_text_width(f, tmp.c_str());
        int th = al_get_font_line_height(f);
        float tx = r.x + (r.w - tw) * 0.5f;
        float ty = r.y + (r.h - th) * 0.5f;
        al_draw_text(f, text_col, tx, ty, 0, tmp.c_str());
    }

    return interactive && hovered && s.consume_click(id);
}

} // namespace ui
