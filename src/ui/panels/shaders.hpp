#pragma once
#include <allegro5/allegro.h>
#include <string>
#include <string_view>
#include <vector>
// #include <format> // Disabled for cross-platform compatibility - use str_fmt instead
#include <algorithm>
#include <cmath>

#include "ui/theme.hpp"
#include "ui/ui.hpp"
#include "ui/panels/settings.hpp"
#include "render/pipeline.hpp"
#include "render/fx_presets.hpp"

struct ShaderPanelState {
    bool open = false;
    int selected_pass_idx = 0;
    ScreenTransition transition;

    // Infer sensible slider ranges from uniform name conventions
    static std::pair<float, float> param_range(std::string_view name) {
        if (name == "uSegments")     return { 0.0f, 16.0f };
        if (name == "uSpin")         return { -2.0f, 2.0f };
        if (name == "uCellSize")     return { 4.0f, 96.0f };
        if (name == "uFadeProgress") return { 0.0f, 1.0f };
        if (name == "uBlurAmount")   return { 0.0f, 0.15f };
        if (name == "uGrain")        return { 0.0f, 0.35f };
        if (name == "uScanlines")    return { 0.0f, 1.0f };
        if (name == "uVignette")     return { 0.0f, 1.2f };
        if (name == "uContrast")     return { 0.5f, 2.2f };
        return { 0.0f, 1.0f }; // Default for uGlitch, uDitherMix, uIntensity, etc.
    }
};

namespace ui_panels {

// Collapsible Shader Lab Panel (docked bottom-right by default)
inline void draw_shader_panel(UiContext& ui, ShaderPanelState& state,
                              RenderPipeline& pipeline, ALLEGRO_DISPLAY* display) {
    const auto& t = ui.theme;
    const float panel_w = 320.0f;
    const float screen_w = static_cast<float>(al_get_display_width(display));
    const float screen_h = static_cast<float>(al_get_display_height(display));

    int pass_count = static_cast<int>(pipeline.post_passes.size());
    if (pass_count > 0) {
        state.selected_pass_idx = std::clamp(state.selected_pass_idx, 0, pass_count - 1);
    }

    size_t param_rows = (pass_count > 0)
        ? pipeline.post_passes[state.selected_pass_idx].params.size()
        : 0;

    // Deterministic height calculation from NeoTheme constants
    const float expanded_h = t.panel_header_height
                           + (pass_count > 0
                              ? (t.button_height + t.padding) * 3.0f // Pass selector, Enable toggle, Wipe trigger
                                + (t.slider_height + 16.0f + t.padding) * static_cast<float>(param_rows)
                              : (t.input_height + t.padding))
                           + t.padding * 2.0f;

    float panel_h = state.open ? expanded_h : (t.panel_header_height + t.padding * 2.0f);
    float x = screen_w - panel_w - 16.0f;
    float y = screen_h - panel_h - 16.0f;

    ui.begin_box(LayoutDir::VBox, { x, y, panel_w, panel_h });

    // 1. Header Toggle
    int active_count = 0;
    for (const auto& p : pipeline.post_passes) if (p.enabled) ++active_count;

    std::string header = state.open
        ? str_fmt("[-] SHADER LAB ({}/{})", active_count, pass_count)
        : str_fmt("[+] SHADER LAB ({}/{})", active_count, pass_count);

    if (ui.button(header, t.panel_header_height, FontRole::Title)) {
        state.open = !state.open;
    }

    if (state.open) {
        if (pass_count == 0) {
            ui.button("NO POST-FX PASSES LOADED", t.input_height);
        } else {
            auto& pass = pipeline.post_passes[state.selected_pass_idx];

            // 2. Cycle Selected PostPass
            std::string sel_lbl = str_fmt("PASS [{}/{}]: {}",
                                              state.selected_pass_idx + 1, pass_count, pass.id);
            if (ui.button(sel_lbl, t.button_height, FontRole::Mono)) {
                state.selected_pass_idx = (state.selected_pass_idx + 1) % pass_count;
            }

            // 3. Enable / Bypass Toggle
            if (ui.button(pass.enabled ? "STATUS: ENABLED [ON]" : "STATUS: BYPASSED [OFF]", t.button_height)) {
                pass.enabled = !pass.enabled;
            }

            // 4. Dynamic Sliders for Every ShaderParam in the Selected Pass
            for (auto& param : pass.params) {
                auto [min_v, max_v] = ShaderPanelState::param_range(param.name);
                // Strip leading 'u' for clean brutalist label (e.g. "uSegments" -> "SEGMENTS")
                std::string_view clean_name = (param.name.size() > 1 && param.name[0] == 'u')
                    ? param.name.substr(1)
                    : param.name;

                themed_slider(ui, clean_name, param.value, min_v, max_v);

                if (param.name == "uSegments") {
                    param.value = std::round(param.value); // Snap kaleidoscope slices to integer
                }
            }

            // 5. Eased Triangulate Wipe Transition Test Button
            if (ui.button(state.transition.active ? "WIPING..." : "TEST TRIANGLE WIPE", t.button_height)) {
                if (auto* tri = render_fx::find_pass(pipeline, "pp_triangulate")) {
                    tri->enabled = true;
                    // Toggle between wipe-out (0->1) and wipe-in (1->0)
                    if (state.transition.progress < 0.5f) {
                        state.transition.start_out(0.55f);
                    } else {
                        state.transition.start_in(0.55f);
                    }
                }
            }
        }
    }

    ui.end_box();
}

} // namespace ui_panels
