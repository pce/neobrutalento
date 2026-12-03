#pragma once
#include <string_view>
#include <algorithm>
#include "render/pipeline.hpp"
#include "core/assets.hpp"
#include "core/easing.hpp"

struct ScreenTransition {
    bool active = false;
    bool fading_out = true;
    float elapsed = 0.0f;
    float duration = 0.45f;
    float progress = 0.0f;
    EaseKind ease = EaseKind::EaseInCubic;

    void start_out(float dur = 0.45f) {
        active = true; fading_out = true; elapsed = 0.0f; duration = dur; progress = 0.0f;
    }
    void start_in(float dur = 0.45f) {
        active = true; fading_out = false; elapsed = 0.0f; duration = dur; progress = 1.0f;
    }
    void update(float dt) {
        if (!active) return;
        elapsed += dt;
        float t = std::clamp(elapsed / std::max(0.001f, duration), 0.0f, 1.0f);
        float e = easing::apply(t, ease);
        progress = fading_out ? e : (1.0f - e);
        if (t >= 1.0f) active = false;
    }
};

namespace render_fx {

inline ALLEGRO_SHADER* load_fx_shader(AssetManager& assets, std::string_view filename) {
    std::string p1 = std::string("shader/") + std::string(filename);
    if (auto* s = assets.get_shader(p1, "shader/default_vert.glsl")) return s;
    std::string p2 = std::string("shaders/") + std::string(filename);
    return assets.get_shader(p2, "shaders/default_vert.glsl");
}

inline void register_phase7_passes(RenderPipeline& pipeline, AssetManager& assets) {
    auto add = [&](std::string_view id, std::string_view file, std::vector<ShaderParam> params, bool enabled = false) {
        if (auto* sh = load_fx_shader(assets, file)) {
            pipeline.add_pass(id, sh, std::move(params));
            pipeline.post_passes.back().enabled = enabled;
        }
    };

    // Core & Impact FX
    add("glitch",               "glitch.glsl",               { {"uIntensity", 0.0f}, {"uGlitch", 0.0f} }, true);
    add("flash",                "flash.glsl",                { {"uIntensity", 0.0f} }, true);
    add("rgb_shift",            "rgb_shift.glsl",            { {"uOffset", 0.003f}, {"uIntensity", 0.0f} });
    add("chromatic_aberration", "chromatic_aberration.glsl", { {"uOffset", 0.004f}, {"uIntensity", 0.5f} });

    // Motion & Optical FX
    add("motion_blur",          "pp_motion_blur.glsl",       { {"uBlurAmount", 0.0f} }, true);
    add("depth_of_field",       "depth_of_field.glsl",       { {"uFocalDepth", 0.5f}, {"uBlurRadius", 2.0f} });
    add("kaleidoscope",         "pp_kaleidoscope.glsl",      { {"uSegments", 6.0f}, {"uSpin", 0.25f} });
    add("pp_triangulate",       "pp_triangulate.glsl",       { {"uCellSize", 24.0f}, {"uFadeProgress", 0.0f} });

    // Brutalist Print & CRT Finish
    add("dither",               "dither.glsl",               { {"uDitherMix", 0.25f}, {"uScale", 2.0f} });
    add("contrast",             "contrast.glsl",             { {"uContrast", 1.15f}, {"uBrightness", 1.0f} });
    add("scanlines",            "scanlines.glsl",            { {"uIntensity", 0.25f} });
    add("film_grain",           "film_grain.glsl",           { {"uIntensity", 0.08f} });
    add("vignette",             "vignette.glsl",             { {"uIntensity", 0.45f} });
}

inline PostPass* find_pass(RenderPipeline& pipeline, std::string_view id) {
    for (auto& p : pipeline.post_passes) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

inline void set_param(RenderPipeline& pipeline, std::string_view pass_id, std::string_view param_name, float val) {
    if (auto* p = find_pass(pipeline, pass_id)) {
        for (auto& param : p->params) {
            if (param.name == param_name) {
                param.value = val;
                return;
            }
        }
    }
}

} // namespace render_fx
