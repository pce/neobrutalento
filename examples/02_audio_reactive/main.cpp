// Phase 18: Audio-Reactive Playground & Real-Time DSP Manipulator
// Demonstrates PlaylistEngine::dsp_hook, beat-triggered particles & shader pulses

#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/gameplay.hpp"
#include <array>
#include <cmath>
#include <algorithm>

struct AudioReactiveDemoState {
    // Real-time DSP Manipulation Parameters (read by audio thread)
    float bitcrush_mix = 0.0f;       // 0.0 = clean, 1.0 = heavy 4-bit quantization
    int downsample_factor = 1;       // 1 = 44.1kHz, 8 = gritty lo-fi decimation
    float ring_mod_hz = 0.0f;        // 0.0 = off, > 0 = metallic ring modulation
    double ring_phase = 0.0;

    // Beat Detection & Visual Reactivity
    float beat_threshold = 0.58f;
    float beat_cooldown = 0.0f;
    bool auto_glitch_on_beat = true;
    int ring_count = 5;

    // Ring buffer of bass history for waveform trail
    static constexpr size_t HISTORY_LEN = 64;
    std::array<float, HISTORY_LEN> bass_history{};
    size_t history_cursor = 0;

    void push_history(float val) {
        bass_history[history_cursor] = val;
        history_cursor = (history_cursor + 1) % HISTORY_LEN;
    }
};

int main() {
    AudioReactiveDemoState demo;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            float w = ctx.cam.view_w;
            float h = ctx.cam.view_h;
            ctx.cam.set_target(w * 0.5f, h * 0.5f, true);

            // 1. Install Zero-Copy Real-Time DSP Hook into PlaylistEngine
            ctx.audio.dsp_hook = [&](float* stereo_pcm, unsigned int samples) {
                float hold_l = 0.0f, hold_r = 0.0f;
                int step = std::max(1, demo.downsample_factor);
                float crush_levels = std::max(4.0f, 64.0f * (1.0f - demo.bitcrush_mix * 0.92f));
                double phase_inc = (2.0 * 3.14159265359 * static_cast<double>(demo.ring_mod_hz)) / 44100.0;

                for (unsigned int i = 0; i < samples; ++i) {
                    if (i % static_cast<unsigned int>(step) == 0) {
                        hold_l = stereo_pcm[i * 2];
                        hold_r = stereo_pcm[i * 2 + 1];
                    }
                    float l = hold_l;
                    float r = hold_r;

                    if (demo.bitcrush_mix > 0.01f) {
                        l = std::round(l * crush_levels) / crush_levels;
                        r = std::round(r * crush_levels) / crush_levels;
                    }

                    if (demo.ring_mod_hz > 1.0f) {
                        float mod = static_cast<float>(std::sin(demo.ring_phase));
                        demo.ring_phase += phase_inc;
                        l *= mod;
                        r *= mod;
                    }

                    stereo_pcm[i * 2]     = l;
                    stereo_pcm[i * 2 + 1] = r;
                }
            };

            // 2. Spawn Concentric Audio-Reactive Geometric Core
            for (int i = 0; i < demo.ring_count; ++i) {
                auto ring = ctx.registry.create();
                float radius = 45.0f + i * 36.0f;
                uint8_t sides = static_cast<uint8_t>(3 + i);

                ctx.registry.emplace<Transform>(ring, w * 0.5f, h * 0.5f, 0.0f, i * 0.4f);
                ctx.registry.emplace<ShapeRender>(ring, VisualKind::Polygon,
                    (i == 0) ? FillStyle::Inverted : FillStyle::Wireframe,
                    radius, radius, radius, 0.0f, 0.0f, sides, 2.5f, (i == 0));
                ctx.registry.emplace<AudioPulse>(ring,
                    0.35f - i * 0.04f,
                    (i % 2 == 0 ? 1.8f : -1.8f),
                    (i == 0));
            }
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            float w = ctx.cam.view_w;
            float h = ctx.cam.view_h;
            ctx.cam.set_target(w * 0.5f, h * 0.5f);

            for (auto [ent, tr, pulse] : ctx.registry.view<Transform, AudioPulse>().each()) {
                tr.x = w * 0.5f;
                tr.y = h * 0.5f;
            }

            demo.push_history(ctx.audio.smooth_bass);
            demo.beat_cooldown = std::max(0.0f, demo.beat_cooldown - dt);

            if (ctx.audio.smooth_bass >= demo.beat_threshold && demo.beat_cooldown <= 0.0f) {
                demo.beat_cooldown = 0.24f;
                ctx.cam.add_trauma(0.18f);

                particles::spawn_burst(ctx.registry, w * 0.5f, h * 0.5f, {
                    .count = 14,
                    .min_speed = 140.0f,
                    .max_speed = 380.0f,
                    .min_size = 4.0f,
                    .max_size = 9.0f,
                    .lifetime = 0.55f,
                    .gravity_scale = 0.35f,
                    .shape = VisualKind::Polygon,
                    .sides = 3
                });

                if (demo.auto_glitch_on_beat && !ctx.pipeline.post_passes.empty()) {
                    ctx.pipeline.post_passes[0].params[0].value = 0.45f;
                }
            }

            world_behaviors::update(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt, { .gravity_y = 420.0f, .substeps = 1 });
            anim::update(ctx.registry, ctx.dispatcher, dt);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;
            float w = ctx.cam.view_w;
            float h = ctx.cam.view_h;

            float step_x = w / static_cast<float>(AudioReactiveDemoState::HISTORY_LEN - 1);
            for (size_t i = 1; i < AudioReactiveDemoState::HISTORY_LEN; ++i) {
                size_t idx0 = (demo.history_cursor + i - 1) % AudioReactiveDemoState::HISTORY_LEN;
                size_t idx1 = (demo.history_cursor + i) % AudioReactiveDemoState::HISTORY_LEN;

                float x0 = (i - 1) * step_x;
                float x1 = i * step_x;
                float y0 = (h * 0.5f) - demo.bass_history[idx0] * 160.0f;
                float y1 = (h * 0.5f) - demo.bass_history[idx1] * 160.0f;

                al_draw_line(x0, y0, x1, y1, t.bg, 2.0f);
                al_draw_line(x0, h - y0, x1, h - y1, t.bg, 1.5f);
            }

            world_gfx::render_all(ctx.registry, t);

            if (ALLEGRO_FONT* disp = t.font(FontRole::Display)) {
                std::string bass_str = str_fmt("%03d%%", static_cast<int>(ctx.audio.smooth_bass * 100.0f));
                int tw = al_get_text_width(disp, bass_str.c_str());
                al_draw_text(disp, t.ink, (w - tw) * 0.5f + 3.0f, 36.0f + 3.0f, 0, bass_str.c_str());
                al_draw_text(disp, t.bg,  (w - tw) * 0.5f,        36.0f,        0, bass_str.c_str());
            }
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 295.0f;
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 310, panel_h});

            if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] AUDIO DSP LAB" : "[-] AUDIO DSP LAB", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                ui_panels::themed_slider(ctx.ui, "BITCRUSH", demo.bitcrush_mix, 0.0f, 1.0f);
                ui_panels::themed_slider(ctx.ui, "RING MOD HZ", demo.ring_mod_hz, 0.0f, 880.0f);
                ui_panels::themed_slider(ctx.ui, "BEAT THRESH", demo.beat_threshold, 0.25f, 0.90f);

                if (ctx.ui.button(str_fmt("DECIMATE: %dx (%d Hz)",
                                  demo.downsample_factor, 44100 / demo.downsample_factor), 30.0f, FontRole::Mono)) {
                    demo.downsample_factor = (demo.downsample_factor >= 16) ? 1 : (demo.downsample_factor * 2);
                }

                if (ctx.ui.button(demo.auto_glitch_on_beat ? "BEAT GLITCH: ON" : "BEAT GLITCH: OFF", 30.0f)) {
                    demo.auto_glitch_on_beat = !demo.auto_glitch_on_beat;
                }

                if (ctx.ui.button("RESET DSP FX", 30.0f)) {
                    demo.bitcrush_mix = 0.0f;
                    demo.downsample_factor = 1;
                    demo.ring_mod_hz = 0.0f;
                }
            }
            ctx.ui.end_box();
        }
    });
    return 0;
}
