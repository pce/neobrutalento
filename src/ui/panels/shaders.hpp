// @tag: UI PANEL // SHADERS
// @title: ui_panels::draw_shader_panel
// @desc: Collapsible Post-FX Shader Lab with FxProfile mood presets & live uniform sliders.
#pragma once

#include <allegro5/allegro.h>
#include <string>
#include <string_view>
#include <utility>
#include <algorithm>

#include "ui/ui.hpp"
#include "ui/elements/button.hpp"
#include "ui/elements/slider.hpp"
#include "render/pipeline.hpp"
#include "render/fx_presets.hpp"
#include "render/fx_director.hpp"
#include "core/str_fmt.hpp"

/// Persistent UI state for the bottom-right Post-FX Shader Lab panel.
struct ShaderPanelState {
    bool open = false;
    int selected_pass_idx = 0;
    int active_profile_idx = 0;
    ScreenTransition transition;

    static constexpr const char* profile_label(int idx) {
        switch (idx) {
            case 0: return "PROFILE: BRUTALIST PRINT";
            case 1: return "PROFILE: OVERDRIVE CRT";
            case 2: return "PROFILE: INK NOIR";
            case 3: return "PROFILE: DREAM HAZE";
            default: return "PROFILE: CUSTOM";
        }
    }

    static std::pair<float, float> param_range(std::string_view name) {
        if (name == "uContrast")      return { 0.5f, 2.5f };
        if (name == "uBrightness")    return { 0.2f, 2.0f };
        if (name == "uCellSize")      return { 4.0f, 64.0f };
        if (name == "uSegments")      return { 2.0f, 16.0f };
        if (name == "uBlurRadius")    return { 0.0f, 10.0f };
        if (name == "uBlurAmount")    return { 0.0f, 0.15f };
        if (name == "uOffset")        return { 0.0f, 0.025f };
        if (name == "uScale")         return { 1.0f, 6.0f };
        return { 0.0f, 1.0f };
    }
};

namespace ui_panels {

/// Draws the collapsible bottom-right Shader Lab panel with FxProfile presets & uniform sliders.
inline void draw_shader_panel(ui::State& ui, ShaderPanelState& state,
                              RenderPipeline& pipeline, FxDirector& fx,
                              ALLEGRO_DISPLAY* display) {
    const auto& t = ui.theme;
    const float panel_w  = 320.0f;
    const float screen_w = static_cast<float>(al_get_display_width(display));
    const float screen_h = static_cast<float>(al_get_display_height(display));

    int pass_count = static_cast<int>(pipeline.post_passes.size());
    if (pass_count > 0) {
        state.selected_pass_idx = std::clamp(state.selected_pass_idx, 0, pass_count - 1);
    }

    PostPass* active_pass = (pass_count > 0) ? &pipeline.post_passes[state.selected_pass_idx] : nullptr;
    int param_count = active_pass ? static_cast<int>(active_pass->params.size()) : 0;

    const float expanded_h = t.panel_header_height
                           + (t.button_height + t.padding) * 3.0f
                           + (t.slider_height + 16.0f + t.padding) * std::max(1, param_count)
                           + t.padding * 2.0f;

    float panel_h = state.open ? expanded_h : (t.panel_header_height + t.padding * 2.0f);
    ui::begin_box(ui, ui::LayoutDir::VBox, { screen_w - panel_w - 16.0f, screen_h - panel_h - 16.0f, panel_w, panel_h });

    std::string header = state.open ? "[-] SHADER LAB (POST-FX)" : "[+] SHADER LAB (POST-FX)";
    if (ui::button(ui, header, t.panel_header_height, FontRole::Title)) {
        state.open = !state.open;
    }

    if (state.open) {
        // 1. One-Click FxProfile Mood Preset Switcher
        if (ui::button(ui, ShaderPanelState::profile_label(state.active_profile_idx), t.button_height, FontRole::Mono)) {
            state.active_profile_idx = (state.active_profile_idx + 1) % 4;
            fx.apply_profile(pipeline, static_cast<FxProfile>(state.active_profile_idx));
        }

        if (active_pass) {
            // 2. Pass Selector + Enable/Disable Toggle Row
            ui::Rect nav_row = ui::next_slot(ui, t.button_height);
            float sel_w = (nav_row.w - t.gap) * 0.68f;
            float tog_w = (nav_row.w - t.gap) * 0.32f;

            ui::begin_box(ui, ui::LayoutDir::HBox, nav_row, false);
            std::string pass_lbl = str_fmt("FX: %.*s [%d/%d]",
                static_cast<int>(active_pass->id.size()), active_pass->id.data(),
                state.selected_pass_idx + 1, pass_count);
            if (ui::button(ui, pass_lbl, sel_w, FontRole::Mono)) {
                state.selected_pass_idx = (state.selected_pass_idx + 1) % pass_count;
            }
            if (ui::button(ui, active_pass->enabled ? "ON" : "OFF", tog_w, FontRole::Mono)) {
                active_pass->enabled = !active_pass->enabled;
            }
            ui::end_box(ui);

            // 3. Live Uniform Sliders for Selected Pass
            for (auto& param : active_pass->params) {
                auto [min_v, max_v] = ShaderPanelState::param_range(param.name);
                ui::slider(ui, param.name, param.value, min_v, max_v);
            }
        } else {
            ui::button(ui, "(NO POST-FX PASSES)", t.button_height, FontRole::Mono, false);
        }

        // 4. Screen Transition Wipe Test Trigger
        if (ui::button(ui, state.transition.active ? "WIPING..." : "TEST TRIANGLE WIPE", t.button_height)) {
            if (auto* tri = render_fx::find_pass(pipeline, "pp_triangulate")) {
                tri->enabled = true;
            }
            if (state.transition.progress > 0.5f) state.transition.start_in(0.55f);
            else state.transition.start_out(0.55f);
        }
    }

    ui::end_box(ui);
}

} // namespace ui_panels
