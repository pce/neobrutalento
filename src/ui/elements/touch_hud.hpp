#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <string_view>
#include "ui/layout.hpp"

namespace ui {

/// Touch HUD overlay for mobile/touch devices.
/// Shows touch zones, current touch count, and touch positions.
inline void draw_touch_overlay(State& s, int touch_count, const std::vector<ALLEGRO_TOUCH_EVENT>& touches) {
    const auto& t = s.theme;

    // Semi-transparent overlay
    ALLEGRO_COLOR overlay = al_map_rgba(0, 0, 0, 40);
    al_draw_filled_rectangle(0, 0, al_get_display_width(al_get_current_display()),
                             al_get_display_height(al_get_current_display()), overlay);

    // Draw touch count
    Rect r = next_slot(s, 24.0f);
    al_draw_filled_rectangle(r.x, r.y, r.x + r.w, r.y + r.h, t.bg);
    al_draw_filled_rectangle(r.x + 2, r.y + 2, r.x + r.w - 2, r.y + r.h - 2, t.ink);
    al_draw_text(t.font(FontRole::Body), t.ink, r.x + 8, r.y + 10, 0, str_fmt("TOUCHES: %d", touch_count).c_str());

    // Draw touch positions
    for (const auto& ev : touches) {
        if (ev.id == -1) continue; // Ignore cancelled touches

        float scale = s.scale;
        float tx = ev.x * scale;
        float ty = ev.y * scale;

        // Touch circle
        float radius = 12.0f * scale;
        al_draw_filled_circle(tx, ty, radius, t.accent);

        // Touch ID
        Rect id_rect = next_slot(s, 16.0f);
        id_rect.x = tx - id_rect.w / 2.0f;
        id_rect.y = ty - id_rect.h / 2.0f;
        al_draw_filled_rectangle(id_rect.x, id_rect.y, id_rect.x + id_rect.w, id_rect.y + id_rect.h, t.bg);
        al_draw_text(t.font(FontRole::Body), t.ink, id_rect.x + 4, id_rect.y + 6, 0, str_fmt("%d", ev.id).c_str());
    }
}

} // namespace ui
