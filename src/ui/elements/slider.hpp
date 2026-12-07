#pragma once
#include <string_view>
#include <algorithm>
#include "ui/layout.hpp"
#include "core/str_fmt.hpp"

namespace ui {

inline bool slider(State& s, std::string_view label, float& value, float min_v, float max_v) {
    const auto& t = s.theme;
    Rect r = next_slot(s, t.slider_height + 16.0f);
    uint32_t id = hash_id(label, 0x9E3779B9u);

    if (ALLEGRO_FONT* f = t.font(FontRole::Mono)) {
        std::string txt = str_fmt("%.*s: %.2f", static_cast<int>(label.size()), label.data(), value);
        al_draw_text(f, t.ink, r.x, r.y, 0, txt.c_str());
    }

    Rect track = { r.x, r.y + 15.0f, r.w, t.slider_height };
    draw_brutal_card(t, track, t.bg, true);

    float norm = std::clamp((value - min_v) / std::max(0.0001f, max_v - min_v), 0.0f, 1.0f);
    if (norm > 0.0f) {
        al_draw_filled_rectangle(track.x, track.y, track.x + norm * track.w, track.y + track.h, t.ink);
    }
    al_draw_rectangle(track.x, track.y, track.x + track.w, track.y + track.h, t.ink, t.border_width);

    Rect hit = { track.x, track.y - 4.0f, track.w, track.h + 8.0f };
    if (hit.contains(s.mouse_x, s.mouse_y) && s.mouse_clicked) {
        s.active_id = id;
    }

    if (s.active_id == id && s.mouse_down) {
        float new_norm = std::clamp((s.mouse_x - track.x) / track.w, 0.0f, 1.0f);
        value = min_v + new_norm * (max_v - min_v);
        return true;
    }
    return false;
}

} // namespace ui
