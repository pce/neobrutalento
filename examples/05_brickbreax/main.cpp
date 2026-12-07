#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "ui/elements/button.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/gameplay.hpp"
#include <cmath>
#include <algorithm>

struct BreakoutState {
    EngineContext* ctx = nullptr;
    entt::entity paddle = entt::null;
    entt::entity ball = entt::null;

    int score = 0;
    int high_score = 0;
    int lives = 3;
    int level = 1;
    int combo = 0;
    bool ball_launched = false;

    static void update_brick_visual(ShapeRender& vis, int hp) {
        if (hp >= 3)      { vis.style = FillStyle::Inverted;  vis.cast_shadow = true; }
        else if (hp == 2) { vis.style = FillStyle::Paper;     vis.cast_shadow = true; }
        else              { vis.style = FillStyle::Wireframe; vis.cast_shadow = false; }
    }

    void spawn_wall(entt::registry& reg, float view_w) {
        for (auto [ent, brk] : reg.view<Breakable>().each()) reg.destroy(ent);

        constexpr int cols = 10, rows = 5;
        constexpr float gap = 10.0f, brick_hh = 13.0f;
        float total_w = view_w - 160.0f;
        float brick_hw = ((total_w - gap * (cols - 1)) / static_cast<float>(cols)) * 0.5f;
        float start_x = 80.0f + brick_hw;

        for (int r = 0; r < rows; ++r) {
            int hp = std::clamp(3 - (r / 2) + (level - 1) / 2, 1, 4);
            for (int c = 0; c < cols; ++c) {
                float bx = start_x + c * (brick_hw * 2.0f + gap);
                float by = 110.0f + r * (brick_hh * 2.0f + gap);

                auto b = reg.create();
                reg.emplace<Transform>(b, bx, by, 0.0f);
                reg.emplace<Collider>(b, ShapeKind::Box, 0.0f, brick_hw, brick_hh, 0.0f, 0.0f, false, true);
                auto& vis = reg.emplace<ShapeRender>(b, VisualKind::Box, FillStyle::Paper, 0.0f, brick_hw, brick_hh);
                update_brick_visual(vis, hp);

                reg.emplace<Breakable>(b, hp, hp, hp * 100, true);
                reg.emplace<AudioPulse>(b, 0.08f, 0.0f, false);
                reg.emplace<Animator>(b);
            }
        }
    }

    void reset_ball(entt::registry& reg) {
        ball_launched = false;
        combo = 0;
        if (!reg.valid(ball) || !reg.valid(paddle)) return;
        const auto& ptr = reg.get<Transform>(paddle);
        auto& btr = reg.get<Transform>(ball);
        auto& brb = reg.get<RigidBody>(ball);
        btr.x = ptr.x;
        btr.y = ptr.y - 24.0f;
        brb.vx = brb.vy = 0.0f;
    }

    void on_collision(CollisionEvent& ev) {
        if (!ctx || (ev.a != ball && ev.b != ball)) return;
        entt::entity other = (ev.a == ball) ? ev.b : ev.a;

        auto& btr = ctx->registry.get<Transform>(ball);
        auto& brb = ctx->registry.get<RigidBody>(ball);

        if (other == paddle && ball_launched) {
            const auto& ptr  = ctx->registry.get<Transform>(paddle);
            const auto& prb  = ctx->registry.get<RigidBody>(paddle);
            const auto& pcol = ctx->registry.get<Collider>(paddle);

            float hit_offset = std::clamp((btr.x - ptr.x) / pcol.half_w, -1.0f, 1.0f);
            float speed = std::clamp(std::hypot(brb.vx, brb.vy) * 1.02f, 460.0f, 760.0f);
            float angle = hit_offset * 1.12f;

            brb.vx = std::sin(angle) * speed + prb.vx * 0.16f;
            brb.vy = -std::abs(std::cos(angle) * speed);
            combo = 0;

            anim::play(ctx->registry.get<Animator>(paddle), AnimState::Bounce, 0.22f);
            anim::play(ctx->registry.get<Animator>(ball), AnimState::Bounce, 0.20f);
            ctx->cam.add_trauma(0.10f);
            return;
        }

        if (auto* brk = ctx->registry.try_get<Breakable>(other)) {
            --brk->hp;
            ++combo;
            score += brk->score_value * std::max(1, combo);
            high_score = std::max(high_score, score);

            const auto& brick_tr = ctx->registry.get<Transform>(other);
            particles::spawn_burst(ctx->registry, brick_tr.x, brick_tr.y, {
                .count = (brk->hp <= 0) ? 14 : 6, .lifetime = 0.35f, .gravity_scale = 0.25f
            });
            ctx->cam.add_trauma(brk->hp <= 0 ? 0.20f : 0.08f);

            if (brk->hp <= 0 && brk->destroy_on_zero) {
                ctx->registry.destroy(other);
                render_fx::set_param(ctx->pipeline, "glitch", "uIntensity", 0.30f);
                render_fx::set_param(ctx->pipeline, "glitch", "uGlitch", 0.30f);
            } else if (auto* vis = ctx->registry.try_get<ShapeRender>(other)) {
                update_brick_visual(*vis, brk->hp);
                anim::play(ctx->registry.get<Animator>(other), AnimState::Bounce, 0.22f);
            }
        }
    }

    void on_bottom_out(OutOfBoundsBottomEvent& ev) {
        if (!ctx || ev.entity != ball) return;
        ctx->cam.add_trauma(0.38f);
        --lives;
        if (lives <= 0) {
            lives = 3; score = 0; level = 1;
            spawn_wall(ctx->registry, ctx->cam.view_w);
        }
        reset_ball(ctx->registry);
    }
};

int main() {
    BreakoutState game;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            game.ctx = &ctx;
            float w = ctx.cam.view_w, h = ctx.cam.view_h;
            ctx.cam.set_target(w * 0.5f, h * 0.5f, true);

            game.paddle = ctx.registry.create();
            ctx.registry.emplace<PlayerTag>(game.paddle);
            ctx.registry.emplace<Transform>(game.paddle, w * 0.5f, h - 54.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(game.paddle, 0.0f, 0.0f, 100.0f, 1.0f, 0.0f, 1.0f, 0.0f, false);
            ctx.registry.emplace<Collider>(game.paddle, ShapeKind::Box, 0.0f, 64.0f, 9.0f, 0.0f, 0.0f, false, true);
            ctx.registry.emplace<ShapeRender>(game.paddle, VisualKind::Box, FillStyle::Paper, 0.0f, 64.0f, 9.0f);
            ctx.registry.emplace<ScreenBounds>(game.paddle, BoundsMode::ClampX, 24.0f, w - 24.0f, 0.0f, h, 64.0f);
            ctx.registry.emplace<AudioPulse>(game.paddle, 0.12f, 0.0f, false);
            ctx.registry.emplace<Animator>(game.paddle);

            game.ball = ctx.registry.create();
            ctx.registry.emplace<Transform>(game.ball, w * 0.5f, h - 78.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(game.ball, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, false);
            ctx.registry.emplace<Collider>(game.ball, ShapeKind::Circle, 9.0f);
            ctx.registry.emplace<ShapeRender>(game.ball, VisualKind::Circle, FillStyle::Inverted, 9.0f);
            ctx.registry.emplace<ScreenBounds>(game.ball, BoundsMode::BounceWalls, 16.0f, w - 16.0f, 16.0f, h, 9.0f);
            ctx.registry.emplace<AudioPulse>(game.ball, 0.25f, 0.0f, true);
            ctx.registry.emplace<Animator>(game.ball);

            game.spawn_wall(ctx.registry, w);
            ctx.dispatcher.sink<CollisionEvent>().connect<&BreakoutState::on_collision>(game);
            ctx.dispatcher.sink<OutOfBoundsBottomEvent>().connect<&BreakoutState::on_bottom_out>(game);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            float w = ctx.cam.view_w, h = ctx.cam.view_h;
            ctx.cam.set_target(w * 0.5f, h * 0.5f);

            ctx.registry.get<ScreenBounds>(game.paddle).max_x = w - 24.0f;
            ctx.registry.get<ScreenBounds>(game.paddle).max_y = h;
            ctx.registry.get<ScreenBounds>(game.ball).max_x = w - 16.0f;
            ctx.registry.get<ScreenBounds>(game.ball).max_y = h;

            auto& ptr = ctx.registry.get<Transform>(game.paddle);
            auto& prb = ctx.registry.get<RigidBody>(game.paddle);
            ptr.y = h - 54.0f;

            if (ctx.input.active_device == InputDevice::PenTouch && ctx.input.pointer_down) {
                float target_x = std::clamp(ctx.input.pointer_x, 88.0f, w - 88.0f);
                prb.vx = (target_x - ptr.x) / std::max(0.001f, dt);
            } else {
                prb.vx = ctx.input.move_x * 680.0f;
            }

            auto& btr = ctx.registry.get<Transform>(game.ball);
            auto& brb = ctx.registry.get<RigidBody>(game.ball);
            if (!game.ball_launched) {
                btr.x = ptr.x;
                btr.y = ptr.y - 24.0f;
                brb.vx = brb.vy = 0.0f;

                if (ctx.input.is_pressed(GameAction::Jump) || ctx.input.is_pressed(GameAction::ActionPrimary)) {
                    game.ball_launched = true;
                    float launch_dir = (std::abs(ctx.input.move_x) > 0.1f) ? ctx.input.move_x : 0.35f;
                    brb.vx = launch_dir * 320.0f;
                    brb.vy = -480.0f;
                }
            }

            if (ctx.registry.view<Breakable>().empty()) {
                ++game.level;
                game.spawn_wall(ctx.registry, w);
                game.reset_ball(ctx.registry);
            }

            world_behaviors::update(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt, { .gravity_y = 0.0f, .substeps = 3 });
            world_gameplay::update_bounds(ctx.registry, ctx.dispatcher);
            anim::update(ctx.registry, ctx.dispatcher, dt);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;
            float w = ctx.cam.view_w, h = ctx.cam.view_h;
            al_draw_line(16.0f, 16.0f, w - 16.0f, 16.0f, t.bg, 3.0f);
            al_draw_line(16.0f, 16.0f, 16.0f, h, t.bg, 3.0f);
            al_draw_line(w - 16.0f, 16.0f, w - 16.0f, h, t.bg, 3.0f);
            world_gfx::render_all(ctx.registry, t);
        },

	
        .on_draw_ui = [&](EngineContext& ctx) {
	    float panel_h = ctx.ui.panel_collapsed ? 56.0f : 195.0f;
	    ui::begin_box(ctx.ui, ui::LayoutDir::VBox, { 24, 24, 280, panel_h });

	    if (ui::button(ctx.ui, ctx.ui.panel_collapsed ? "[+] BRICKBREAX" : "[-] BRICKBREAX", 40.0f, FontRole::Title)) {
		ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
	    }
	    if (!ctx.ui.panel_collapsed) {
		ui::button(ctx.ui, str_fmt("SCORE: %06d | LVL: %02d", game.score, game.level), 30.0f, FontRole::Mono, false);
		ui::button(ctx.ui, str_fmt("LIVES: %d  |  COMBO: x%d", game.lives, std::max(1, game.combo)), 30.0f, FontRole::Mono, false);
		if (!game.ball_launched) {
		    ui::button(ctx.ui, "[SPACE / A / TAP TO LAUNCH]", 28.0f, FontRole::Body, false);
		}
	    }
	    ui::end_box(ctx.ui);
	}

    });
    return 0;
}
