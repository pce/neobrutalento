// Phase 19: 5-Layer Endless Parallax & 2.5D Depth Inspector
// Demonstrates ParallaxSystem sorting, tiling, auto-drift, camera zoom & live layer controls

#include "core/app.hpp"
#include "gfx/cam.hpp"
#include "gfx/parallax.hpp"
#include "world/visuals.hpp"
#include <array>
#include <cmath>
// #include <format> // Disabled for cross-platform compatibility - use str_fmt instead
#include <algorithm>

struct ParallaxInspectorState {
    int selected_layer = 1;
    bool auto_cruise = true;
    bool audio_zoom = true;
    float cruise_speed = 180.0f;
    float cruise_time = 0.0f;

    std::array<ALLEGRO_BITMAP*, 5> owned_textures{};

    void build_procedural_layers(ParallaxSystem& parallax, ALLEGRO_DISPLAY* display) {
        auto make_tex = [&](int idx, int w, int h, auto draw_fn) {
            ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
            al_set_target_bitmap(bmp);
            al_clear_to_color(al_map_rgba(0, 0, 0, 0));
            draw_fn(w, h);
            al_set_target_backbuffer(display);
            owned_textures[idx] = bmp;
            return bmp;
        };

        // Layer 0: Deep Micro-Grid & Crosshairs (scroll 0.08)
        parallax.add_layer({
            .name = "L0_DEEP_DOTS",
            .texture = make_tex(0, 512, 512, [](int w, int h) {
                ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 40);
                for (int y = 32; y < h; y += 64) {
                    for (int x = 32; x < w; x += 64) {
                        al_draw_filled_rectangle(x - 1, y - 1, x + 1, y + 1, c);
                    }
                }
            }),
            .scroll_x = 0.08f, .scroll_y = 0.08f, .z_depth = 0.0f,
            .auto_drift_x = 6.0f, .tile_x = true, .tile_y = true
        });

        // Layer 1: Distant Brutalist Skyline Blocks (scroll 0.22)
        parallax.add_layer({
            .name = "L1_MONOLITHS",
            .texture = make_tex(1, 512, 512, [](int w, int h) {
                ALLEGRO_COLOR fill = al_map_rgba(244, 244, 240, 28);
                ALLEGRO_COLOR edge = al_map_rgba(244, 244, 240, 75);
                const int towers[4][3] = { {20, 90, 260}, {140, 120, 340}, {290, 70, 210}, {390, 100, 300} };
                for (const auto& tw : towers) {
                    float x0 = static_cast<float>(tw[0]);
                    float x1 = x0 + static_cast<float>(tw[1]);
                    float y0 = static_cast<float>(h - tw[2]);
                    al_draw_filled_rectangle(x0, y0, x1, static_cast<float>(h), fill);
                    al_draw_rectangle(x0, y0, x1, static_cast<float>(h), edge, 1.5f);
                }
            }),
            .scroll_x = 0.22f, .scroll_y = 0.15f, .z_depth = 1.0f,
            .auto_drift_x = 0.0f, .tile_x = true, .tile_y = false
        });

        // Layer 2: Midground Diagonal Truss Lattice (scroll 0.45)
        parallax.add_layer({
            .name = "L2_TRUSS_WEB",
            .texture = make_tex(2, 512, 512, [](int w, int h) {
                ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 55);
                for (int x = 0; x < w; x += 256) {
                    al_draw_line(x, 0, x + 256, h, c, 1.5f);
                    al_draw_line(x + 256, 0, x, h, c, 1.5f);
                    al_draw_line(x, 0, x, h, c, 2.0f);
                }
            }),
            .scroll_x = 0.45f, .scroll_y = 0.45f, .z_depth = 2.0f,
            .auto_drift_x = 0.0f, .tile_x = true, .tile_y = true
        });

        // Layer 3: Near Drifting Atmospheric Beams (scroll 0.72 + wind drift)
        parallax.add_layer({
            .name = "L3_WIND_BEAMS",
            .texture = make_tex(3, 512, 512, [](int w, int h) {
                ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 85);
                for (int y = 40; y < h; y += 128) {
                    al_draw_filled_rectangle(40, y, 220, y + 6, c);
                    al_draw_rectangle(300, y + 48, 460, y + 58, c, 1.5f);
                }
            }),
            .scroll_x = 0.72f, .scroll_y = 0.72f, .z_depth = 3.0f,
            .auto_drift_x = 32.0f, .tile_x = true, .tile_y = true
        });

        // Layer 4: Foreground Over-Speed Framing Pillars (scroll 1.18 > 1.0 for 2.5D pop!)
        parallax.add_layer({
            .name = "L4_FORE_PILLARS",
            .texture = make_tex(4, 1024, 512, [](int w, int h) {
                ALLEGRO_COLOR fill = al_map_rgba(17, 17, 17, 210);
                ALLEGRO_COLOR border = al_map_rgba(244, 244, 240, 150);
                al_draw_filled_rectangle(0, 0, 36, h, fill);
                al_draw_rectangle(0, 0, 36, h, border, 2.0f);
                al_draw_filled_rectangle(512, 0, 540, h, fill);
                al_draw_rectangle(512, 0, 540, h, border, 2.0f);
            }),
            .scroll_x = 1.18f, .scroll_y = 0.90f, .z_depth = 4.0f,
            .auto_drift_x = 0.0f, .tile_x = true, .tile_y = true
        });
    }

    void destroy_textures() {
        for (auto*& bmp : owned_textures) {
            if (bmp) { al_destroy_bitmap(bmp); bmp = nullptr; }
        }
    }
};

int main() {
    ParallaxInspectorState demo;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            demo.build_procedural_layers(ctx.parallax, ctx.display);
            ctx.cam.set_target(0.0f, 0.0f, true);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            // 1. Camera Navigation: Auto-Cruise Lissajous Curve OR Manual 360° Flight
            if (demo.auto_cruise) {
                demo.cruise_time += dt;
                float tx = demo.cruise_time * demo.cruise_speed;
                float ty = std::sin(demo.cruise_time * 0.65f) * 180.0f;
                ctx.cam.set_target(tx, ty);
            } else {
                float speed = 460.0f;
                ctx.cam.target_x += ctx.input.move_x * speed * dt;
                ctx.cam.target_y += ctx.input.move_y * speed * dt;
            }

            // 2. Optional Audio-Reactive 2.5D Zoom Pulse
            ctx.cam.zoom = demo.audio_zoom ? (1.0f + ctx.audio.smooth_bass * 0.08f) : 1.0f;
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;

            // World-space reference anchor at (0, 0) so you can judge 1.0x camera speed
            al_draw_circle(0.0f, 0.0f, 36.0f + ctx.audio.smooth_bass * 12.0f, t.bg, 2.0f);
            al_draw_line(-50.0f, 0.0f, 50.0f, 0.0f, t.bg, 2.0f);
            al_draw_line(0.0f, -50.0f, 0.0f, 50.0f, t.bg, 2.0f);
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 345.0f;
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 320, panel_h});

            if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] PARALLAX LAB" : "[-] PARALLAX LAB", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }

            if (!ctx.ui.panel_collapsed && !ctx.parallax.layers.empty()) {
                // Camera Mode & Audio Zoom Toggles
                if (ctx.ui.button(demo.auto_cruise ? "CAM: AUTO-CRUISE" : "CAM: MANUAL (WASD)", 30.0f)) {
                    demo.auto_cruise = !demo.auto_cruise;
                }
                if (ctx.ui.button(demo.audio_zoom ? "AUDIO ZOOM: ON" : "AUDIO ZOOM: OFF", 30.0f)) {
                    demo.audio_zoom = !demo.audio_zoom;
                }

                // Layer Selector Cycle (0..4)
                int count = static_cast<int>(ctx.parallax.layers.size());
                demo.selected_layer = std::clamp(demo.selected_layer, 0, count - 1);
                auto& layer = ctx.parallax.layers[demo.selected_layer];

                if (ctx.ui.button(str_fmt("EDIT: %s [{}/{}]", layer.name.data(), demo.selected_layer + 1, count), 32.0f, FontRole::Mono)) {
                    demo.selected_layer = (demo.selected_layer + 1) % count;
                }

                // Live Layer Parameters
                ui_panels::themed_slider(ctx.ui, "SCROLL X", layer.scroll_x, 0.0f, 1.5f);
                ui_panels::themed_slider(ctx.ui, "SCROLL Y", layer.scroll_y, 0.0f, 1.5f);
                ui_panels::themed_slider(ctx.ui, "DRIFT X",  layer.auto_drift_x, -120.0f, 120.0f);

                if (ctx.ui.button(layer.visible ? "LAYER VISIBLE: YES" : "LAYER VISIBLE: NO", 30.0f)) {
                    layer.visible = !layer.visible;
                }
            }
            ctx.ui.end_box();
        }
    });

    demo.destroy_textures();
    return 0;
}
