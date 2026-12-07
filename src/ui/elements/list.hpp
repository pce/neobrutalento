#pragma once
#include <allegro5/allegro_font.h>
#include <string_view>
#include <vector>
#include <memory>
#include "ui/layout.hpp"

namespace ui {

/// A simple selectable list component for displaying and selecting items.
/// @param s UI state
/// @param items Vector of items to display
/// @param selected_idx Index of the currently selected item
/// @param scroll_offset Vertical scroll offset
/// @param item_height Height of each item
/// @return Pointer to the selected item, or nullptr if no item was selected
inline std::string* selectable_list(State& s, const std::vector<std::string>& items,
                                    int selected_idx, int scroll_offset, float item_height) {
    const auto& t = s.theme;
    float list_h = item_height * std::min(static_cast<int>(items.size()), 5);
    float list_y = scroll_offset * item_height;

    Rect r = next_slot(s, item_height);
    r.y = list_y;
    r.h = list_h;

    uint32_t id = hash_id("list", static_cast<uint32_t>(r.x) ^ (static_cast<uint32_t>(r.y) << 16));

    bool throttled = s.is_throttled(id);
    bool interactive = !throttled;

    // Draw background
    ALLEGRO_COLOR fill = !interactive ? t.accent : t.bg;
    draw_brutal_card(t, r, fill, interactive);

    // Draw items
    int visible_count = std::min(static_cast<int>(items.size()), 5);
    float item_h = item_height;
    float item_w = r.w - t.padding * 2.0f;

    for (int i = 0; i < visible_count; ++i) {
        float iy = list_y + i * item_h;
        float ix = r.x + t.padding;

        std::string& item = items[scroll_offset + i];
        ALLEGRO_COLOR item_fill = (scroll_offset + i == selected_idx) ? t.accent : t.bg;
        ALLEGRO_COLOR item_text = (scroll_offset + i == selected_idx) ? t.ink : t.accent;

        draw_brutal_card(t, {ix, iy, item_w, item_h}, item_fill, true);

        if (ALLEGRO_FONT* f = t.font(FontRole::Body)) {
            int tw = al_get_text_width(f, item.c_str());
            int th = al_get_font_line_height(f);
            float tx = ix + (item_w - tw) * 0.5f;
            float ty = iy + (item_h - th) * 0.5f;
            al_draw_text(f, item_text, tx, ty, 0, item.c_str());
        }
    }

    // Handle mouse clicks
    if (interactive && s.mouse_down && s.mouse_x >= r.x && s.mouse_x <= r.x + r.w &&
        s.mouse_y >= r.y && s.mouse_y <= r.y + r.h) {
        int clicked_idx = -1;
        for (int i = 0; i < visible_count; ++i) {
            float iy = list_y + i * item_h;
            if (s.mouse_y >= iy && s.mouse_y <= iy + item_h) {
                clicked_idx = scroll_offset + i;
                break;
            }
        }
        if (clicked_idx >= 0 && clicked_idx < static_cast<int>(items.size())) {
            selected_idx = clicked_idx;
            s.consume_click(id);
        }
    }

    return &items[selected_idx];
}

} // namespace ui
