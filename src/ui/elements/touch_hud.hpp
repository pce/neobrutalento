// @tag: UI ELEMENT // TOUCH HUD
// @title: ui::draw_touch_overlay
// @desc: Automatic monochrome brutalist virtual thumbstick and action pads rendered when touch input is active.
#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include "ui/types.hpp"
#include "core/input.hpp"

namespace ui {

/// Renders a floating virtual analog thumbstick (left side) and brutalist action pads (`JUMP` / `ACT`, right side)
/// whenever `input.active_device == input::Device::PenTouch` and `s.show_touch_controls` is true.
inline void draw_touch_overlay(const State& s, const input::State& input, float view_w, float view_h) {
    if (!s.show_touch_controls || input.active_device != input::Device::PenTouch) return;

    const auto& t = s.theme;
    constexpr float outer_r = 56.0f;
    constexpr float knob_r  = 20.0f;

    bool dragging = (input.stick_touch_id != -1);
    float cx = dragging ? input.stick_origin_x : 96.0f;
    float cy = dragging ? input.stick_origin_y : (view_h - 110.0f);

    ALLEGRO_COLOR ring_col = al_map_rgba_f(t.bg.r, t.bg.g, t.bg.b, dragging ? 0.85f : 0.35f);
    ALLEGRO_COLOR fill_col = al_map_rgba_f(t.bg.r, t.bg.g, t.bg.b, dragging ? 0.20f : 0.08f);

    al_draw_filled_circle(cx, cy, outer_r, fill_col);
    al_draw_circle(cx, cy, outer_r, ring_col, t.border_width);
    al_draw_line(cx - 8.0f, cy, cx + 8.0f, cy, ring_col, 1.5f);
    al_draw_line(cx, cy - 8.0f, cx, cy + 8.0f, ring_col, 1.5f);

    float kx = cx + input.touch_move_x * (outer_r - knob_r * 0.5f);
    float ky = cy + input.touch_move_y * (outer_r - knob_r * 0.5f);

    if (dragging) {
        al_draw_line(cx, cy, kx, ky, ring_col, 2.0f);
    }
    al_draw_filled_circle(kx + t.shadow_offset, ky + t.shadow_offset, knob_r, t.ink);
    al_draw_filled_circle(kx, ky, knob_r, dragging ? t.bg : ring_col);
    al_draw_circle(kx, ky, knob_r, t.ink, t.border_width);

    auto draw_pad = [&](float px, float py, float pw, float ph, const char* label, bool pressed) {
        ALLEGRO_COLOR bg = pressed ? t.bg : al_map_rgba_f(t.ink.r, t.ink.g, t.ink.b, 0.45f);
        ALLEGRO_COLOR fg = pressed ? t.ink : t.bg;

        al_draw_filled_rectangle(px + t.shadow_offset, py + t.shadow_offset,
                                 px + pw + t.shadow_offset, py + ph + t.shadow_offset, t.ink);
        al_draw_filled_rectangle(px, py, px + pw, py + ph, bg);
        al_draw_rectangle(px, py, px + pw, py + ph, t.bg, t.border_width);

        if (ALLEGRO_FONT* f = t.font(FontRole::Mono)) {
            int tw = al_get_text_width(f, label);
            float tx = px + (pw - tw) * 0.5f;
            float ty = py + (ph - al_get_font_line_height(f)) * 0.5f;
            al_draw_text(f, fg, tx, ty, 0, label);
        }
    };

    const float pad_w   = 78.0f;
    const float pad_h   = 46.0f;
    const float right_x = view_w - pad_w - 24.0f;

    draw_pad(right_x, view_h * 0.55f - pad_h - 10.0f, pad_w, pad_h, "JUMP", input.touch_jump);
    draw_pad(right_x, view_h * 0.55f + 10.0f,         pad_w, pad_h, "ACT",  input.touch_primary);
}

} // namespace ui
