// @tag: UI ELEMENT // STEPPER
// @title: ui::number_stepper
// @desc: Leaf-isolated numeric drag-scrubber and snap-increment widget (no cross-element includes).
#pragma once

#include <allegro5/allegro_font.h>
#include <string>
#include <string_view>
#include <cmath>
#include <algorithm>
#include "ui/layout.hpp"
#include "core/str_fmt.hpp"

namespace ui {

/// Renders a single square snap trigger (`-` or `+`) using core layout primitives.
/// Uses `consume_click` so rapid clicks remain responsive while preventing double-bounce.
inline bool snap_trigger(State& s, Rect r, uint32_t id, const char* glyph) {
    const auto& t = s.theme;
    bool throttled = s.is_throttled(id);
    bool hovered   = !throttled && r.contains(s.mouse_x, s.mouse_y);
    bool pressed   = hovered && s.mouse_down;

    ALLEGRO_COLOR fill     = throttled ? t.accent : get_color(t, hovered, pressed);
    ALLEGRO_COLOR text_col = pressed ? t.bg : t.ink;

    draw_brutal_card(t, r, fill, !throttled);

    if (ALLEGRO_FONT* f = t.font(FontRole::Mono)) {
        int tw = al_get_text_width(f, glyph);
        int th = al_get_font_line_height(f);
        al_draw_text(f, text_col, r.x + (r.w - tw) * 0.5f, r.y + (r.h - th) * 0.5f, 0, glyph);
    }

    return hovered && s.consume_click(id, 0.08f);
}

/// Interactive numeric control combining `[ - ]` / `[ + ]` snap buttons with a center drag-scrubber.
/// Snaps scrubbed values to `step` multiples and locks pointer focus via `State::active_id`.
/// @param s Active UI frame state.
/// @param label Display prefix rendered inside the scrub track.
/// @param value Mutable target scalar clamped to `[min_v, max_v]`.
/// @param min_v Lower inclusive bound.
/// @param max_v Upper inclusive bound.
/// @param step Discrete snap increment (`0.0f` for continuous scrubbing).
/// @param row_h Total row height in pixels.
inline bool number_stepper(State& s, std::string_view label, float& value,
                           float min_v, float max_v, float step = 1.0f, float row_h = 30.0f) {
    const auto& t = s.theme;
    Rect row = next_slot(s, row_h);
    uint32_t base_id = hash_id(label, static_cast<uint32_t>(row.y) ^ 0x51ED270Bu);

    float btn_w = row_h;
    float mid_w = std::max(40.0f, row.w - (btn_w + t.gap) * 2.0f);
    bool changed = false;

    begin_box(s, LayoutDir::HBox, row, false);

    // 1. Left [-] Snap Decrement
    Rect dec_rect = next_slot(s, btn_w);
    if (snap_trigger(s, dec_rect, base_id ^ 0x01u, "-")) {
        value = std::clamp(value - step, min_v, max_v);
        changed = true;
    }

    // 2. Center Drag-Scrub Track
    Rect scrub = next_slot(s, mid_w);
    uint32_t scrub_id = base_id ^ 0x02u;
    if (scrub.contains(s.mouse_x, s.mouse_y) && s.mouse_clicked) {
        s.active_id = scrub_id;
    }

    bool scrubbing = (s.active_id == scrub_id && s.mouse_down);
    draw_brutal_card(t, scrub, scrubbing ? t.accent : t.bg, true);

    if (scrubbing) {
        float norm    = std::clamp((s.mouse_x - scrub.x) / std::max(1.0f, scrub.w), 0.0f, 1.0f);
        float raw     = min_v + norm * (max_v - min_v);
        float snapped = (step > 0.0f) ? (std::round(raw / step) * step) : raw;
        float clamped = std::clamp(snapped, min_v, max_v);
        if (std::abs(clamped - value) > 0.0001f) {
            value = clamped;
            changed = true;
        }
    }

    if (ALLEGRO_FONT* f = t.font(FontRole::Mono)) {
        std::string txt = (step >= 1.0f)
            ? str_fmt("%.*s: %.0f", static_cast<int>(label.size()), label.data(), value)
            : str_fmt("%.*s: %.2f", static_cast<int>(label.size()), label.data(), value);
        int tw = al_get_text_width(f, txt.c_str());
        int th = al_get_font_line_height(f);
        al_draw_text(f, t.ink, scrub.x + (scrub.w - tw) * 0.5f, scrub.y + (scrub.h - th) * 0.5f, 0, txt.c_str());
    }

    // 3. Right [+] Snap Increment
    Rect inc_rect = next_slot(s, btn_w);
    if (snap_trigger(s, inc_rect, base_id ^ 0x03u, "+")) {
        value = std::clamp(value + step, min_v, max_v);
        changed = true;
    }

    end_box(s);
    return changed;
}

} // namespace ui
