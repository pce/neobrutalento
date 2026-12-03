#pragma once
#include <algorithm>
#include <cmath>
#include "render/pipeline.hpp"
#include "render/fx_presets.hpp"
#include "gfx/cam.hpp"

enum class FxProfile : uint8_t {
    BrutalistPrint, // Crisp dither + subtle paper grain + light vignette
    OverdriveCRT,   // Heavy contrast + scanlines + chromatic aberration
    InkNoir,        // High contrast + deep vignette + film grain, zero dither
    DreamHaze       // Depth of field + soft vignette + subtle kaleidoscope
};

struct FxDirector {
    // Transient impulse envelopes (auto-decay every frame)
    float impact_env = 0.0f;   // Drives glitch + rgb_shift + flash
    float speed_env  = 0.0f;   // Drives radial motion_blur + chromatic_aberration
    float focus_u    = 0.5f;   // Normalized screen-space focal point X (0..1)
    float focus_v    = 0.5f;   // Normalized screen-space focal point Y (0..1)

    void impulse_impact(float strength = 0.65f) {
        impact_env = std::clamp(std::max(impact_env, strength), 0.0f, 1.0f);
    }

    void impulse_speed(float strength = 0.8f) {
        speed_env = std::clamp(std::max(speed_env, strength), 0.0f, 1.0f);
    }

    // Track a world-space entity (e.g. player) so radial blur & DoF center on them
    void set_world_focus(float world_x, float world_y, const Camera& cam) {
        float sx = (world_x - cam.pos_x) * cam.zoom + cam.view_w * 0.5f;
        float sy = (world_y - cam.pos_y) * cam.zoom + cam.view_h * 0.5f;
        focus_u = std::clamp(sx / std::max(1.0f, cam.view_w), 0.05f, 0.95f);
        focus_v = std::clamp(sy / std::max(1.0f, cam.view_h), 0.05f, 0.95f);
    }

    void apply_profile(RenderPipeline& pipeline, FxProfile profile) {
        auto enable = [&](std::string_view id, bool on) {
            if (auto* p = render_fx::find_pass(pipeline, id)) p->enabled = on;
        };

        enable("dither",               profile == FxProfile::BrutalistPrint);
        enable("scanlines",            profile == FxProfile::OverdriveCRT);
        enable("chromatic_aberration", profile == FxProfile::OverdriveCRT);
        enable("depth_of_field",       profile == FxProfile::DreamHaze);
        enable("film_grain",           true);
        enable("vignette",             true);
        enable("contrast",             true);

        if (profile == FxProfile::InkNoir) {
            render_fx::set_param(pipeline, "contrast",   "uContrast", 1.45f);
            render_fx::set_param(pipeline, "vignette",   "uIntensity", 0.75f);
            render_fx::set_param(pipeline, "film_grain", "uIntensity", 0.14f);
        } else if (profile == FxProfile::OverdriveCRT) {
            render_fx::set_param(pipeline, "contrast",   "uContrast", 1.25f);
            render_fx::set_param(pipeline, "scanlines",  "uIntensity", 0.40f);
        } else {
            render_fx::set_param(pipeline, "contrast",   "uContrast", 1.15f);
            render_fx::set_param(pipeline, "vignette",   "uIntensity", 0.40f);
            render_fx::set_param(pipeline, "film_grain", "uIntensity", 0.07f);
        }
    }

    void update(RenderPipeline& pipeline, float audio_bass, float dt) {
        impact_env = std::max(0.0f, impact_env - dt * 3.2f);
        speed_env  = std::max(0.0f, speed_env  - dt * 2.4f);

        // 1. Impact Stack (Glitch + RGB Shift + Flash)
        if (auto* g = render_fx::find_pass(pipeline, "glitch")) {
            g->enabled = (impact_env > 0.01f);
            render_fx::set_param(pipeline, "glitch", "uIntensity", impact_env * 0.8f);
            render_fx::set_param(pipeline, "glitch", "uGlitch",    impact_env * 0.8f);
        }
        if (auto* rgb = render_fx::find_pass(pipeline, "rgb_shift")) {
            float shift = impact_env * 0.015f + audio_bass * 0.002f;
            rgb->enabled = (shift > 0.0005f);
            render_fx::set_param(pipeline, "rgb_shift", "uOffset",    shift);
            render_fx::set_param(pipeline, "rgb_shift", "uIntensity", std::min(1.0f, impact_env + audio_bass * 0.25f));
        }
        if (auto* fl = render_fx::find_pass(pipeline, "flash")) {
            fl->enabled = (impact_env > 0.05f);
            render_fx::set_param(pipeline, "flash", "uIntensity", std::pow(impact_env, 2.0f) * 0.65f);
        }

        // 2. Speed & Focal Stack (Motion Blur centered on tracked world entity)
        if (auto* mb = render_fx::find_pass(pipeline, "motion_blur")) {
            mb->enabled = (speed_env > 0.01f);
            render_fx::set_param(pipeline, "motion_blur", "uBlurAmount", speed_env * 0.09f);
            render_fx::set_param(pipeline, "motion_blur", "uFocalPointX", focus_u);
            render_fx::set_param(pipeline, "motion_blur", "uFocalPointY", focus_v);
        }
    }
};
