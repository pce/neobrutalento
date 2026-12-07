#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <entt/entt.hpp>
#include <functional>
#include <algorithm>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "core/assets.hpp"
#include "core/settings.hpp"
#include "core/input.hpp"
#include "render/pipeline.hpp"
#include "render/fx_presets.hpp"
#include "audio/playlist.hpp"
#include "audio/collections.hpp"
#include "audio/layers.hpp"
#include "gfx/cam.hpp"
#include "gfx/parallax.hpp"
#include "ui/ui.hpp"
#include "ui/elements/touch_hud.hpp"
#include "ui/panels/settings.hpp"
#include "ui/panels/audio.hpp"
#include "ui/panels/shaders.hpp"

struct EngineContext {
    ALLEGRO_DISPLAY* display = nullptr;
    ALLEGRO_EVENT_QUEUE* queue = nullptr;
    ALLEGRO_TIMER* timer = nullptr;

    GameSettings settings;
    AssetManager assets;
    InputState input;
    RenderPipeline pipeline;

    PlaylistEngine audio;
    AudioCollectionBank audio_collections;
    LayeredAudioSystem audio_layers;

    Camera cam;
    ParallaxSystem parallax;
    ui::State ui;

    SettingsPanelState settings_panel;
    AudioPanelState audio_panel;
    ShaderPanelState shader_panel;

    entt::registry registry;
    entt::dispatcher dispatcher;

    float total_time = 0.0f;
    float fixed_dt = 1.0f / 60.0f;
    bool running = true;
};

struct GameHooks {
    std::function<void(EngineContext&)> on_init;
    std::function<void(EngineContext&, float dt)> on_update;
    std::function<void(EngineContext&)> on_draw_world;
    std::function<void(EngineContext&)> on_draw_ui;
};

inline void run_game_app(GameHooks hooks) {
    al_init();
    al_init_primitives_addon();
    al_init_font_addon();
#ifdef HAS_ALLEGRO_TTF
    al_init_ttf_addon();
#endif
    al_init_image_addon();
    al_install_keyboard();
    al_install_mouse();
    al_install_joystick();
    al_install_touch_input();

    EngineContext ctx;
    ctx.settings.load();
    ctx.assets.init();

    al_set_new_display_flags(ALLEGRO_OPENGL | ALLEGRO_RESIZABLE |
                             (ctx.settings.fullscreen ? ALLEGRO_FULLSCREEN_WINDOW : 0));
    ctx.display = al_create_display(ctx.settings.width, ctx.settings.height);
    ctx.queue   = al_create_event_queue();
    ctx.timer   = al_create_timer(ctx.fixed_dt);

    al_register_event_source(ctx.queue, al_get_display_event_source(ctx.display));
    al_register_event_source(ctx.queue, al_get_timer_event_source(ctx.timer));
    al_register_event_source(ctx.queue, al_get_keyboard_event_source());
    al_register_event_source(ctx.queue, al_get_mouse_event_source());
    al_register_event_source(ctx.queue, al_get_joystick_event_source());
    if (al_is_touch_input_installed()) {
        al_register_event_source(ctx.queue, al_get_touch_input_event_source());
    }

    ctx.cam.view_w = static_cast<float>(ctx.settings.width);
    ctx.cam.view_h = static_cast<float>(ctx.settings.height);
    ctx.pipeline.init(ctx.settings.width, ctx.settings.height);

    // Audio & Collections Initialization
    ctx.audio.master_gain = ctx.settings.master_volume;
    ctx.audio.init();
    ctx.audio_layers.init(ctx.audio);
    ctx.audio_collections.scan(ctx.assets);
    if (!ctx.audio_collections.collections.empty()) {
        ctx.audio_collections.activate_index(0, ctx.audio, true);
    }

    // Theme & Fonts Initialization
    ctx.ui.theme.load_font_pack(ctx.assets, FontPack::BrutalistPixel);
    ctx.ui.font = ctx.ui.theme.font(FontRole::Body);
    if (!ctx.ui.font) ctx.ui.font = al_create_builtin_font();

    // Load 3D Background + Post-FX Shaders
    ALLEGRO_SHADER* bg_shader = ctx.assets.get_shader("shaders/bg.glsl");
    if (auto* pp_fx = ctx.assets.get_shader("shaders/pp_fx.glsl")) {
        ctx.pipeline.add_pass("pp_fx", pp_fx, {
            {"uGlitch", 0.0f}, {"uDitherMix", 0.25f}, {"uContrast", 1.15f}
        });
    }
    render_fx::register_phase7_passes(ctx.pipeline, ctx.assets);
    ctx.settings.apply_quality_preset(ctx.pipeline);

    if (hooks.on_init) hooks.on_init(ctx);

    al_start_timer(ctx.timer);
    bool redraw = true;

    auto step_frame = [&]() {
        ALLEGRO_EVENT ev;
        ctx.input.begin_frame();

        while (al_get_next_event(ctx.queue, &ev)) {
            if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
                ctx.running = false;
            } else if (ev.type == ALLEGRO_EVENT_DISPLAY_RESIZE) {
                al_acknowledge_resize(ctx.display);
                ctx.cam.view_w = static_cast<float>(ev.display.width);
                ctx.cam.view_h = static_cast<float>(ev.display.height);
                ctx.pipeline.resize(ev.display.width, ev.display.height);
            } else if (ev.type == ALLEGRO_EVENT_TIMER) {
                redraw = true;
                ctx.total_time += ctx.fixed_dt;
                ctx.input.update(ctx.settings.keymap);
                ctx.audio.update(ctx.fixed_dt);
                ctx.audio_layers.update(ctx.fixed_dt);
                ctx.parallax.update(ctx.fixed_dt);
                ctx.cam.update(ctx.fixed_dt);

                // Decay glitch & update screen transitions
                if (!ctx.pipeline.post_passes.empty()) {
                    float& glitch = ctx.pipeline.post_passes[0].params[0].value;
                    glitch = std::max(0.0f, glitch - ctx.fixed_dt * 2.5f);
                }
                ctx.shader_panel.transition.update(ctx.fixed_dt);
                if (ctx.shader_panel.transition.active) {
                    if (auto* tri = render_fx::find_pass(ctx.pipeline, "pp_triangulate")) {
                        tri->params[1].value = ctx.shader_panel.transition.progress;
                    }
                }

                if (hooks.on_update) hooks.on_update(ctx, ctx.fixed_dt);
            } else {
                ctx.input.process_event(ev, ctx.settings.keymap);
                ctx.ui.mouse_x = ctx.input.pointer_x;
                ctx.ui.mouse_y = ctx.input.pointer_y;
                ctx.ui.mouse_down = ctx.input.pointer_down;
                ctx.ui.mouse_clicked = ctx.input.pointer_clicked;
            }
        }

        if (redraw && al_is_event_queue_empty(ctx.queue)) {
            redraw = false;
            ctx.assets.hot_reload_shaders();

            ctx.pipeline.execute(
                [&]() {
                    Camera::reset_screen_space();
                    if (bg_shader) {
                        al_use_shader(bg_shader);
                        float res[2]   = { ctx.cam.view_w, ctx.cam.view_h };
                        float cam_p[2] = { ctx.cam.pos_x, ctx.cam.pos_y };
                        al_set_shader_float("iTime", ctx.total_time);
                        al_set_shader_float_vector("iResolution", 2, res, 1);
                        al_set_shader_float_vector("uCamOffset", 2, cam_p, 1);
                        al_set_shader_float("uAudioBass", ctx.audio.smooth_bass);
                        al_set_shader_float("uShapeDensity", 1.0f);
                        al_draw_filled_rectangle(0, 0, ctx.cam.view_w, ctx.cam.view_h, al_map_rgb(255, 255, 255));
                        al_use_shader(nullptr);
                    }

                    ctx.parallax.render(ctx.cam);

                    ctx.cam.apply_2d();
                    if (hooks.on_draw_world) hooks.on_draw_world(ctx);
                    Camera::reset_screen_space();
                },
                [&]() {
                    if (hooks.on_draw_ui) hooks.on_draw_ui(ctx);
                    ui_panels::draw_settings_panel(ctx.ui, ctx.settings_panel, ctx.settings, ctx.input, ctx.display, ctx.pipeline, ctx.audio, ctx.assets);
                    ui_panels::draw_audio_panel(ctx.ui, ctx.audio_panel, ctx.audio, ctx.audio_collections, ctx.audio_layers, ctx.assets, ctx.display);
                    ui_panels::draw_shader_panel(ctx.ui, ctx.shader_panel, ctx.pipeline, ctx.display);
                }
            );
        }
    };

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg([](void* arg) {
        (*static_cast<decltype(step_frame)*>(arg))();
    }, &step_frame, 0, 1);
#else
    while (ctx.running) step_frame();
#endif

    ctx.settings.save();
    ctx.audio_layers.shutdown();
    ctx.audio.shutdown();
    ctx.assets.destroy_all();
    al_destroy_timer(ctx.timer);
    al_destroy_event_queue(ctx.queue);
    al_destroy_display(ctx.display);
}
