#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <array>
#include "world/components.hpp"
#include "world/behaviors.hpp"
#include "gfx/animation.hpp"
#include "gfx/material_surface.hpp"
#include "ui/theme.hpp"
#include "core/easing.hpp"


namespace world_gfx {

inline void update_audio_pulses(entt::registry& reg, float bass, float peak, float dt) {
    for (auto [ent, tr, vis, pulse] : reg.view<Transform, ShapeRender, AudioPulse>().each()) {
        float energy = pulse.use_peak ? peak : bass;
        float s = 1.0f + energy * pulse.scale_amount;
        vis.scale_x = s;
        vis.scale_y = s;
        tr.rotation += pulse.spin_speed * energy * dt;
    }
}

inline void render_all(entt::registry& reg, const NeoTheme& t) {
    for (auto [ent, tr, vis] : reg.view<Transform, ShapeRender>().each()) {
        float sx = vis.scale_x;
        float sy = vis.scale_y;

        // 1. Apply optional Animator squash-and-stretch automatically
        if (const auto* an = reg.try_get<Animator>(ent); an && an->current == AnimState::Bounce) {
            float squash = (1.0f - an->eased_value) * 0.35f;
            sx += squash;
            sy -= squash * 0.5f;
        }

        // 2. Apply optional Lifetime shrink-on-expire (using slow-start, fast-ending EaseInCubic)
        if (const auto* life = reg.try_get<Lifetime>(ent); life && life->shrink_on_expire && life->total > 0.0001f) {
            float progress = 1.0f - std::clamp(life->remaining / life->total, 0.0f, 1.0f);
            float shrink = 1.0f - easing::apply(progress, life->ease);
            sx *= shrink;
            sy *= shrink;
        }

        ALLEGRO_COLOR fill   = (vis.style == FillStyle::Inverted) ? t.ink : t.bg;
        ALLEGRO_COLOR border = (vis.style == FillStyle::Inverted) ? t.bg  : t.ink;
        bool filled = (vis.style != FillStyle::Wireframe);

        if (vis.kind == VisualKind::Circle || vis.kind == VisualKind::Ring) {
            float rx = vis.radius * sx;
            float ry = vis.radius * sy;
            if (vis.cast_shadow && filled) {
                al_draw_filled_ellipse(tr.x + t.shadow_offset, tr.y + t.shadow_offset, rx, ry, t.ink);
            }
            if (filled && vis.kind == VisualKind::Circle) {
                al_draw_filled_ellipse(tr.x, tr.y, rx, ry, fill);
            }
            al_draw_ellipse(tr.x, tr.y, rx, ry, border, vis.stroke_width);

        } else if (vis.kind == VisualKind::Box) {
            float hw = vis.half_w * sx;
            float hh = vis.half_h * sy;
            if (vis.cast_shadow && filled) {
                al_draw_filled_rectangle(tr.x - hw + t.shadow_offset, tr.y - hh + t.shadow_offset,
                                         tr.x + hw + t.shadow_offset, tr.y + hh + t.shadow_offset, t.ink);
            }
            if (filled) al_draw_filled_rectangle(tr.x - hw, tr.y - hh, tr.x + hw, tr.y + hh, fill);
            al_draw_rectangle(tr.x - hw, tr.y - hh, tr.x + hw, tr.y + hh, border, vis.stroke_width);

        } else if (vis.kind == VisualKind::Polygon) {
            int n = std::clamp(vis.sides, 3, 16);
            std::array<float, 32> pts{};
            std::array<float, 32> shadow_pts{};
            float step = 6.2831853f / static_cast<float>(n);

            for (uint8_t i = 0; i < n; ++i) {
                float a = tr.rotation + i * step;
                float px = tr.x + std::cos(a) * vis.radius * sx;
                float py = tr.y + std::sin(a) * vis.radius * sy;
                pts[i * 2] = px;
                pts[i * 2 + 1] = py;
                shadow_pts[i * 2] = px + t.shadow_offset;
                shadow_pts[i * 2 + 1] = py + t.shadow_offset;
            }
            if (vis.cast_shadow && filled) {
                al_draw_filled_polygon(shadow_pts.data(), n, t.ink);
            }
            if (filled) al_draw_filled_polygon(pts.data(), n, fill);
            al_draw_polygon(pts.data(), n, ALLEGRO_LINE_JOIN_MITER, border, vis.stroke_width, 4.0f);

        } else if (vis.kind == VisualKind::Line) {
            al_draw_line(tr.x, tr.y, tr.x + vis.x2 * sx, tr.y + vis.y2 * sy, border, vis.stroke_width);
        }
    }
}

} // namespace world_gfx
