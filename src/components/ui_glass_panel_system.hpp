// @tag: UI SYSTEM // GLASS AURORA
// @title: ui_glass::update_and_render
// @desc: Zero-copy EnTT system updating FocusNode rim boost and rendering glass aurora panels with live scene backdrop refraction.
#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <algorithm>
#include "component/ui_glass.hpp"
#include "ui/types.hpp"

namespace ui_glass {

/// Updates time, smooth focus rim interpolation, and pointer hover across all glass UI entities.
inline void update(entt::registry& reg, const ui::State& ui_state, float total_time, float dt) {
    // 1. Update FocusNode hover & smooth blend
    for (auto [ent, rect, focus] : reg.view<ui::Rect, FocusNode>().each()) {
        focus.hovered = rect.contains(ui_state.mouse_x, ui_state.mouse_y);
        if (focus.hovered && ui_state.mouse_clicked) {
            // Clear focus on siblings, set on clicked node
            for (auto [other_ent, other_focus] : reg.view<FocusNode>().each()) {
                other_focus.focused = (other_ent == ent);
            }
        }
        float target = (focus.focused || focus.hovered) ? 1.0f : 0.0f;
        focus.focus_blend += (target - focus.focus_blend) * std::min(1.0f, dt * 14.0f);
    }

    // 2. Sync FocusNode -> UiGlassAuroraParams in-place (zero allocation)
    for (auto [ent, glass] : reg.view<UiGlassAuroraParams>().each()) {
        glass.time_sec = total_time;
        if (const auto* focus = reg.try_get<FocusNode>(ent)) {
            glass.focused_boost = (focus->focused || focus->hovered) ? 1u : 0u;
        }
    }
}

/// Binds a `UiGlassAuroraParams` block to an active Allegro 5 shader (GLSL / Metal).
inline void bind_allegro_uniforms(ALLEGRO_SHADER* shader, const UiGlassAuroraParams& p,
                                  ALLEGRO_BITMAP* backdrop_fbo, ALLEGRO_BITMAP* panel_tex = nullptr) {
    al_use_shader(shader);
    al_set_shader_float_vector("glass_tint",          4, p.glass_tint.data(), 1);
    al_set_shader_float_vector("aurora_top_color",    4, p.aurora_top_color.data(), 1);
    al_set_shader_float_vector("aurora_bottom_color", 4, p.aurora_bottom_color.data(), 1);

    al_set_shader_float("time_sec",         p.time_sec);
    al_set_shader_float("curvature",        p.curvature);
    al_set_shader_float("refraction_uv",    p.refraction_uv);
    al_set_shader_float("fresnel_power",    p.fresnel_power);
    al_set_shader_float("fresnel_strength", p.fresnel_strength);
    al_set_shader_float("aurora_intensity", p.aurora_intensity);
    al_set_shader_float("aurora_speed",     p.aurora_speed);
    al_set_shader_float("panel_alpha",      p.panel_alpha);

    al_set_shader_int("band_count",       static_cast<int>(p.band_count));
    al_set_shader_int("has_panel_tex",    panel_tex ? 1 : 0);
    al_set_shader_int("has_backdrop_tex", backdrop_fbo ? 1 : 0);
    al_set_shader_int("focused_boost",    static_cast<int>(p.focused_boost));

    if (backdrop_fbo) al_set_shader_sampler("gSceneBackdrop", backdrop_fbo, 1);
    if (panel_tex)    al_set_shader_sampler("gPanelTex",      panel_tex, 2);
}

/// Renders all `ui::Rect + UiGlassAuroraParams` panels using `fbo_scene` for real-time backdrop refraction.
inline void render_panels(entt::registry& reg, ALLEGRO_SHADER* glass_shader,
                          ALLEGRO_BITMAP* scene_backdrop, const NeoTheme& theme) {
    if (!glass_shader) return;

    for (auto [ent, rect, glass] : reg.view<ui::Rect, UiGlassAuroraParams>().each()) {
        // Hard brutalist offset shadow underneath the translucent glass card
        al_draw_filled_rectangle(rect.x + theme.shadow_offset, rect.y + theme.shadow_offset,
                                 rect.x + rect.w + theme.shadow_offset, rect.y + rect.h + theme.shadow_offset,
                                 theme.ink);

        bind_allegro_uniforms(glass_shader, glass, scene_backdrop);

        ALLEGRO_COLOR white = al_map_rgba_f(1.0f, 1.0f, 1.0f, 1.0f);
        ALLEGRO_VERTEX quad[4] = {
            { rect.x,          rect.y,          0.0f, 0.0f, 0.0f, white },
            { rect.x + rect.w, rect.y,          0.0f, 1.0f, 0.0f, white },
            { rect.x,          rect.y + rect.h, 0.0f, 0.0f, 1.0f, white },
            { rect.x + rect.w, rect.y + rect.h, 0.0f, 1.0f, 1.0f, white }
        };
        al_draw_prim(quad, nullptr, nullptr, 0, 4, ALLEGRO_PRIM_TRIANGLE_STRIP);
        al_use_shader(nullptr);

        // Crisp 2px brutalist border frame
        al_draw_rectangle(rect.x, rect.y, rect.x + rect.w, rect.y + rect.h, theme.ink, theme.border_width);
    }
}

} // namespace ui_glass
