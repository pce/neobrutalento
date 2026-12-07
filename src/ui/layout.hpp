#pragma once
#include <allegro5/allegro_primitives.h>
#include "ui/types.hpp"

namespace ui {

inline void draw_brutal_card(const NeoTheme& t, Rect r, ALLEGRO_COLOR fill, bool shadow = true) {
    if (shadow) {
        al_draw_filled_rectangle(r.x + t.shadow_offset, r.y + t.shadow_offset,
                                 r.x + r.w + t.shadow_offset, r.y + r.h + t.shadow_offset, t.ink);
    }
    al_draw_filled_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, fill);
    al_draw_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, t.ink, t.border_width);
}

inline void begin_box(State& s, LayoutDir dir, Rect r, bool draw_card = true) {
    if (draw_card) {
        draw_brutal_card(s.theme, r, s.theme.bg, true);
    }
    float pad = draw_card ? s.theme.padding : 0.0f;
    Rect inner = { r.x + pad, r.y + pad, r.w - pad * 2.0f, r.h - pad * 2.0f };
    float start_cursor = (dir == LayoutDir::VBox) ? inner.y : inner.x;
    s.stack.push_back(Container{ dir, inner, start_cursor });
}

inline void end_box(State& s) {
    if (!s.stack.empty()) s.stack.pop_back();
}

inline Rect next_slot(State& s, float size) {
    if (s.stack.empty()) return { 0.0f, 0.0f, size, size };
    auto& top = s.stack.back();
    Rect slot{};
    if (top.dir == LayoutDir::VBox) {
        slot = { top.bounds.x, top.cursor, top.bounds.w, size };
        top.cursor += size + s.theme.padding;
    } else {
        slot = { top.cursor, top.bounds.y, size, top.bounds.h };
        top.cursor += size + s.theme.gap;
    }
    return slot;
}

} // namespace ui
