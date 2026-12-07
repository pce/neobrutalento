#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <array>
#include <cstdint>
#include <string_view>
#include "ui/layout.hpp"

namespace ui {

/// Compact 16x16 (32-byte) bitmask representing a pixel-art actor or shape
struct SpriteMatrix16 {
    std::array<uint16_t, 16> rows{};

    constexpr bool get(int x, int y) const {
        if (x < 0 || x >= 16 || y < 0 || y >= 16) return false;
        return (rows[y] & (uint16_t(1u) << x)) != 0;
    }

    constexpr void set(int x, int y, bool on) {
        if (x < 0 || x >= 16 || y < 0 || y >= 16) return;
        if (on) rows[y] |=  (uint16_t(1u) << x);
        else    rows[y] &= ~(uint16_t(1u) << x);
    }

    constexpr void toggle(int x, int y) { set(x, y, !get(x, y)); }
    constexpr void clear() { rows.fill(0); }

    constexpr void mirror_horizontal() {
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 8; ++x) set(15 - x, y, get(x, y));
        }
    }

    // Built-in Streetball Athlete Silhouette Preset
    static constexpr SpriteMatrix16 make_athlete() {
        SpriteMatrix16 m{};
        constexpr uint16_t preset[16] = {
            0b0000011111100000,
            0b0000111111110000,
            0b0000110110110000,
            0b0000111111110000,
            0b0000001111000000,
            0b0001111111111000,
            0b0011111111111100,
            0b0011011111101100,
            0b0011011111101100,
            0b0000011111100000,
            0b0000011001100000,
            0b0000111001110000,
            0b0000110000110000,
            0b0000110000110000,
            0b0001110000111000,
            0b0001110000111000
        };
        for (int y = 0; y < 16; ++y) m.rows[y] = preset[y];
        return m;
    }
};

/// Interactive 16x16 Toggle Matrix Editor (supports click-to-toggle + drag-painting)
inline bool toggle_matrix(State& s, std::string_view id_label, SpriteMatrix16& mat,
                          float box_size = 224.0f, bool* paint_value_cache = nullptr) {
    const auto& t = s.theme;
    Rect r = next_slot(s, box_size);
    uint32_t id = hash_id(id_label, 0x16161616u);

    float side = std::min(r.w, box_size);
    Rect grid = { r.x + (r.w - side) * 0.5f, r.y, side, side };
    draw_brutal_card(t, grid, t.bg, true);

    float cell = side / 16.0f;
    bool changed = false;

    if (grid.contains(s.mouse_x, s.mouse_y)) {
        int gx = static_cast<int>((s.mouse_x - grid.x) / cell);
        int gy = static_cast<int>((s.mouse_y - grid.y) / cell);

        if (s.mouse_clicked) {
            s.active_id = id;
            bool next_val = !mat.get(gx, gy);
            if (paint_value_cache) *paint_value_cache = next_val;
            mat.set(gx, gy, next_val);
            changed = true;
        } else if (s.active_id == id && s.mouse_down && paint_value_cache) {
            if (mat.get(gx, gy) != *paint_value_cache) {
                mat.set(gx, gy, *paint_value_cache);
                changed = true;
            }
        }
    }

    // Draw 16x16 Toggle Cells
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            float cx = grid.x + x * cell;
            float cy = grid.y + y * cell;
            bool on = mat.get(x, y);
            al_draw_filled_rectangle(cx + 1.0f, cy + 1.0f, cx + cell - 1.0f, cy + cell - 1.0f,
                                     on ? t.ink : t.bg);
            al_draw_rectangle(cx, cy, cx + cell, cy + cell, t.accent, 1.0f);
        }
    }
    al_draw_rectangle(grid.x, grid.y, grid.x + grid.w, grid.y + grid.h, t.ink, t.border_width);
    return changed;
}

/// Renders a SpriteMatrix16 directly in the 2D game world centered at (cx, cy)
inline void render_matrix_actor(const SpriteMatrix16& mat, float cx, float cy,
                                float pixel_size, const NeoTheme& t, bool inverted = false) {
    float total = pixel_size * 16.0f;
    float x0 = cx - total * 0.5f;
    float y0 = cy - total * 0.5f;
    ALLEGRO_COLOR fill = inverted ? t.ink : t.bg;
    ALLEGRO_COLOR rim  = inverted ? t.bg  : t.ink;

    for (int y = 0; y < 16; ++y) {
        uint16_t row = mat.rows[y];
        if (row == 0) continue;
        for (int x = 0; x < 16; ++x) {
            if (row & (uint16_t(1u) << x)) {
                float px = x0 + x * pixel_size;
                float py = y0 + y * pixel_size;
                al_draw_filled_rectangle(px + t.shadow_offset * 0.5f, py + t.shadow_offset * 0.5f,
                                         px + pixel_size + t.shadow_offset * 0.5f, py + pixel_size + t.shadow_offset * 0.5f, t.ink);
                al_draw_filled_rectangle(px, py, px + pixel_size, py + pixel_size, fill);
                al_draw_rectangle(px, py, px + pixel_size, py + pixel_size, rim, 1.0f);
            }
        }
    }
}

} // namespace ui
