#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/gameplay.hpp"
#include <random>
#include <algorithm>

struct FallingTowerState {
    EngineContext* ctx = nullptr;
    entt::entity player = entt::null;

    float score = 0.0f;
    float high_score = 0.0f;
    float highest_y = 580.0f;
    float auto_fall_timer = 0.0f;
    int lives = 3;
    std::mt19937 rng{2026};

    void spawn_platform(entt::registry& reg, float y, float view_w, bool safe_wide = false) {
        std::uniform_real_distribution<float> x_dist(110.0f, view_w - 110.0f);
        std::uniform_real_distribution<float> delay_dist(0.28f, 0.65f);

        float x = safe_wide ? (view_w * 0.5f) : x_dist(rng);
        float hw = safe_wide ? 180.0f : 56.0f;
        float fall_delay = safe_wide ? 1.4f : delay_dist(rng);

        auto p = reg.create();
        reg.emplace<Transform>(p, x, y, 0.0f);
        reg.emplace<Collider>(p, ShapeKind::Box, 0.0f, hw, 9.0f, 0.0f, 0.0f, false, true);
        reg.emplace<ShapeRender>(p, VisualKind::Box, FillStyle::Paper, 0.0f, hw, 9.0f);
        reg.emplace<TimedFall>(p, fall_delay, 0.0f, 780.0f, false, false);
        reg.emplace<TelegraphShake>(p, 4.0f, 52.0f, 0.0f, false);
        reg.emplace<AudioPulse>(p, 0.12f, 0.0f, false);
    }

    void reset_player() {
        if (!ctx) return;
        auto& tr = ctx->registry.get<Transform>(player);
        auto& rb = ctx->registry.get<RigidBody>(player);
        tr.x = ctx->cam.view_w * 0.5f;
        tr.y = ctx->cam.pos_y - 120.0f;
        rb.vx = 0.0f;
        rb.vy = 0.0f;
        spawn_platform(ctx->registry, tr.y + 90.0f, ctx->cam.view_w, true);
    }

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(player)) return;
        entt::entity other = (ev.a == player) ? ev.b : ((ev.b == player) ? ev.a : entt::null);
        if (other == entt::null) return;

        if (auto* tf = ctx->registry.try_get<TimedFall>(other); tf && !tf->triggered) {
            tf->triggered = true;
            if (auto* vis = ctx->registry.try_get<ShapeRender>(other)) vis->style = FillStyle::Inverted;
            const auto& ptr = ctx->registry.get<Transform>(player);
            particles::spawn_burst(ctx->registry, ptr.x, ptr.y + 12.0f, { .count = 6, .lifetime = 0.3f });
            ctx->cam.add_trauma(0.14f);
        }
    }

    void on_bottom_out(OutOfBoundsBottomEvent& ev) {
        if (!ctx || ev.entity != player) return;
        ctx->cam.add_trauma(0.4f);
        render_fx::set_param(ctx->pipeline, "flash", "uIntensity", 0.65f);
        lives = std::max(0, lives - 1);
        if (lives == 0) { score = 0.0f; lives = 3; }
        reset_player();
    }
};

int main() {
    FallingTowerState game;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            game.ctx = &ctx;

            auto make_grid = [](int w, int h, int step, ALLEGRO_COLOR col) {
                ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
                al_set_target_bitmap(bmp);
                al_clear_to_color(al_map_rgba(0, 0, 0, 0));
                for (int y = 0; y < h; y += step) al_draw_line(0, y, w, y, col, 1.0f);
                for (int x = 0; x < w; x += step * 2) al_draw_line(x, 0, x, h, col, 1.0f);
                al_set_target_backbuffer(al_get_current_display());
                return bmp;
            };
            ctx.parallax.add_layer({ "far_lines",  make_grid(512, 512, 64,  al_map_rgba(244, 244, 240, 30)), 0.0f, 0.25f, 0.0f, 0.0f, 0.0f, true, true });
            ctx.parallax.add_layer({ "near_lines", make_grid(512, 512, 128, al_map_rgba(244, 244, 240, 60)), 0.0f, 0.60f, 1.0f, 0.0f, 0.0f, true, true });

            game.player = ctx.registry.create();
            ctx.registry.emplace<PlayerTag>(game.player);
            ctx.registry.emplace<Transform>(game.player, ctx.cam.view_w * 0.5f, 460.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(game.player, 0.0f, 0.0f, 1.0f, 0.2f, 0.08f, 0.99f, 1.05f, false);
            ctx.registry.emplace<Collider>(game.player, ShapeKind::Circle, 14.0f);
            ctx.registry.emplace<ShapeRender>(game.player, VisualKind::Circle, FillStyle::Inverted, 14.0f);
            ctx.registry.emplace<ScreenBounds>(game.player, BoundsMode::WrapX, 0.0f, ctx.cam.view_w, -100000.0f, 720.0f, 16.0f);
            ctx.registry.emplace<Animator>(game.player);

            game.spawn_platform(ctx.registry, 580.0f, ctx.cam.view_w, true);
            for (int i = 0; i < 12; ++i) {
                game.highest_y -= 92.0f;
                game.spawn_platform(ctx.registry, game.highest_y, ctx.cam.view_w);
            }

            ctx.dispatcher.sink<CollisionEvent>().connect<&FallingTowerState::on_collision>(game);
            ctx.dispatcher.sink<OutOfBoundsBottomEvent>().connect<&FallingTowerState::on_bottom_out>(game);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            auto& ptr = ctx.registry.get<Transform>(game.player);
            auto& prb = ctx.registry.get<RigidBody>(game.player);
            auto& bounds = ctx.registry.get<ScreenBounds>(game.player);

            bounds.max_x = ctx.cam.view_w;
            bounds.max_y = ctx.cam.pos_y + ctx.cam.view_h * 0.5f + 40.0f;

            // Smooth flash decay
            if (auto* fl = render_fx::find_pass(ctx.pipeline, "flash"); fl && !fl->params.empty()) {
                fl->params[0].value = std::max(0.0f, fl->params[0].value - dt * 2.2f);
            }

            prb.vx = ctx.input.move_x * 360.0f;
            if (ctx.input.is_pressed(GameAction::Jump) && prb.grounded) {
                float beat_boost = 1.0f + ctx.audio.smooth_bass * 0.2f;
                prb.vy = -610.0f * beat_boost;
                prb.grounded = false;
                anim::play(ctx.registry.get<Animator>(game.player), AnimState::JumpUp, 0.3f);
            }

            game.auto_fall_timer += dt * (1.0f + ctx.audio.smooth_bass * 1.5f);
            if (game.auto_fall_timer >= 2.2f) {
                game.auto_fall_timer = 0.0f;
                for (auto [ent, tf, vis] : ctx.registry.view<TimedFall, ShapeRender>().each()) {
                    if (!tf.triggered) { tf.triggered = true; vis.style = FillStyle::Inverted; break; }
                }
            }

            world_behaviors::update(ctx.registry, dt);
            world_gameplay::update_telegraphs(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt);
            world_gameplay::update_bounds(ctx.registry, ctx.dispatcher);
            anim::update(ctx.registry, ctx.dispatcher, dt);

            if (ptr.y < ctx.cam.target_y) {
                ctx.cam.set_target(ctx.cam.view_w * 0.5f, ptr.y - 60.0f);
                game.score = std::max(game.score, (580.0f - ptr.y) * 0.1f);
                game.high_score = std::max(game.high_score, game.score);
            }

            while (game.highest_y > ctx.cam.pos_y - ctx.cam.view_h) {
                game.highest_y -= 92.0f;
                game.spawn_platform(ctx.registry, game.highest_y, ctx.cam.view_w);
            }
            for (auto [ent, tr, tf] : ctx.registry.view<Transform, TimedFall>().each()) {
                if (tr.y > bounds.max_y + 120.0f) ctx.registry.destroy(ent);
            }
        },

        .on_draw_world = [&](EngineContext& ctx) {
            world_gfx::render_all(ctx.registry, ctx.ui.theme);
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 165.0f;
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 290, panel_h});
            if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] FALLING TOWERS" : "[-] FALLING TOWERS", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                ctx.ui.button(str_fmt("SCORE: %05.0f | BEST: %05.0f", game.score, game.high_score), 30.0f, FontRole::Mono);
                ctx.ui.button(str_fmt("LIVES: %d  |  BASS: %d%%", game.lives, static_cast<int>(ctx.audio.smooth_bass * 100.0f)), 30.0f, FontRole::Mono);
            }
            ctx.ui.end_box();
        }
    });
    return 0;
}
