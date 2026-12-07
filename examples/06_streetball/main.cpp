// @tag: MULTI-ACTOR // AI & PIXEL EDITOR
// @title: 06. STREETBALL
// @desc: 3v3 team auto-focus switching, formation AI, live 16x16 pixel-art actor editor & halftime tactics.

#include "core/app.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/team.hpp"
#include "ui/elements/toggle_matrix.hpp"

#include "game.hpp"
#include "ui_hud_stats.hpp"
#include "ui_overlaytabs.hpp"
#include <cmath>
#include <algorithm>

struct StreetballApp {
    EngineContext* ctx = nullptr;
    StreetballGameState game;
    OverlayTabsState tabs;
    entt::entity ball = entt::null;

    // Syncs edited speed & kick power from Halftime Team Editor onto live TeamMember entities
    void apply_team_profiles(entt::registry& reg) {
        for (auto [ent, member] : reg.view<TeamMember>().each()) {
            size_t idx = (member.team == TeamId::Home) ? 0 : 1;
            member.max_speed = game.teams[idx].move_speed;
            member.kick_force = game.teams[idx].kick_power;
        }
    }

    void reset_positions(entt::registry& reg) {
        if (reg.valid(ball)) {
            auto& btr = reg.get<Transform>(ball);
            auto& brb = reg.get<RigidBody>(ball);
            btr.x = btr.y = brb.vx = brb.vy = 0.0f;
        }
        for (auto [ent, tr, rb, member] : reg.view<Transform, RigidBody, TeamMember>().each()) {
            tr.x = member.anchor_x;
            tr.y = member.anchor_y;
            rb.vx = rb.vy = 0.0f;
        }
    }

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(ball)) return;
        if (ev.a == ball || ev.b == ball) {
            const auto& btr = ctx->registry.get<Transform>(ball);
            ctx->cam.add_trauma(std::clamp(ev.impact_force / 950.0f, 0.05f, 0.28f));
            particles::spawn_burst(ctx->registry, btr.x, btr.y, {
                .count = 6, .lifetime = 0.25f, .gravity_scale = 0.0f
            });
            if (ev.impact_force > 550.0f) {
                ctx->fx.impulse_impact(0.45f);
            }
        }
    }
};

int main() {
    StreetballApp app;

    auto spawn_wall = [](entt::registry& reg, float x, float y, float hw, float hh) {
        auto w = reg.create();
        reg.emplace<Transform>(w, x, y, 0.0f);
        reg.emplace<Collider>(w, ShapeKind::Box, 0.0f, hw, hh, 0.0f, 0.0f, false, true);
        reg.emplace<ShapeRender>(w, VisualKind::Box, FillStyle::Inverted, 0.0f, hw, hh, 0.0f, 0.0f, 3, 2.0f, false);
    };

    auto spawn_athlete = [&](entt::registry& reg, TeamId team, float x, float y) {
        size_t idx = (team == TeamId::Home) ? 0 : 1;
        auto e = reg.create();
        reg.emplace<Transform>(e, x, y, 0.0f);
        reg.emplace<RigidBody>(e, 0.0f, 0.0f, 1.2f, 0.5f, 0.08f, 0.88f, 0.0f, false);
        reg.emplace<Collider>(e, ShapeKind::Circle, 16.0f);
        // No ShapeRender needed on athletes: rendered directly from TeamProfile::sprite 16x16 matrix!
        reg.emplace<TeamMember>(e, team, ControlDriver::AiBot, x, y,
                                app.game.teams[idx].move_speed,
                                app.game.teams[idx].kick_power, 0.0f);
        reg.emplace<SteerIntent>(e);
        reg.emplace<Animator>(e);
    };

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            app.ctx = &ctx;
            constexpr float W = StreetballGameState::PITCH_HALF_W;
            constexpr float H = StreetballGameState::PITCH_HALF_H;
            constexpr float G = StreetballGameState::GOAL_HALF_H;

            // Pitch Perimeter & Goal Posts
            spawn_wall(ctx.registry, 0.0f, -H - 12.0f, W + 24.0f, 12.0f);
            spawn_wall(ctx.registry, 0.0f,  H + 12.0f, W + 24.0f, 12.0f);

            float post_seg_h = (H - G) * 0.5f;
            float post_seg_y = G + post_seg_h;
            spawn_wall(ctx.registry, -W - 12.0f, -post_seg_y, 12.0f, post_seg_h);
            spawn_wall(ctx.registry, -W - 12.0f,  post_seg_y, 12.0f, post_seg_h);
            spawn_wall(ctx.registry,  W + 12.0f, -post_seg_y, 12.0f, post_seg_h);
            spawn_wall(ctx.registry,  W + 12.0f,  post_seg_y, 12.0f, post_seg_h);

            // Objective Ball
            app.ball = ctx.registry.create();
            ctx.registry.emplace<ObjectiveBallTag>(app.ball);
            ctx.registry.emplace<Transform>(app.ball, 0.0f, 0.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(app.ball, 0.0f, 0.0f, 0.45f, 0.92f, 0.02f, 0.96f, 0.0f, false);
            ctx.registry.emplace<Collider>(app.ball, ShapeKind::Circle, 10.0f);
            ctx.registry.emplace<ShapeRender>(app.ball, VisualKind::Circle, FillStyle::Paper, 10.0f);
            ctx.registry.emplace<AudioPulse>(app.ball, 0.25f, 0.0f, true);

            // 3v3 Rosters
            spawn_athlete(ctx.registry, TeamId::Home, -420.0f,    0.0f);
            spawn_athlete(ctx.registry, TeamId::Home, -210.0f, -140.0f);
            spawn_athlete(ctx.registry, TeamId::Home, -210.0f,  140.0f);
            spawn_athlete(ctx.registry, TeamId::Away,  420.0f,    0.0f);
            spawn_athlete(ctx.registry, TeamId::Away,  210.0f, -140.0f);
            spawn_athlete(ctx.registry, TeamId::Away,  210.0f,  140.0f);

            ctx.dispatcher.sink<CollisionEvent>().connect<&StreetballApp::on_collision>(app);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            app.game.update_clock(dt);

            // Pause simulation while Halftime Tactics & 16x16 Pixel Editor overlay is open
            if (app.game.is_paused_for_overlay()) {
                return;
            }

            // Allow manual Halftime / Tactics break via Pause action
            if (ctx.input.is_pressed(GameAction::Pause)) {
                app.game.banner_text = "TIMEOUT // TACTICS & SPRITE LAB";
                app.game.phase = MatchPhase::Halftime;
                return;
            }

            world_team::update_focus(ctx.registry, ctx.input, app.game.p2_active);
            world_team::update_intents(ctx.registry, ctx.input);
            world_team::apply_movement_and_kicks(ctx.registry, dt);

            world_behaviors::update(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt, { .gravity_y = 0.0f, .substeps = 2 });
            anim::update(ctx.registry, ctx.dispatcher, dt);

            const auto& btr = ctx.registry.get<Transform>(app.ball);
            ctx.cam.set_target(btr.x * 0.35f, btr.y * 0.25f);

            auto handle_goal = [&](int scoring_team) {
                app.game.record_goal(scoring_team);
                ctx.cam.add_trauma(0.45f);
                ctx.fx.impulse_impact(0.90f);
                particles::spawn_burst(ctx.registry, btr.x, btr.y, {
                    .count = 24, .lifetime = 0.6f, .gravity_scale = 0.0f
                });
                app.reset_positions(ctx.registry);
            };

            if (btr.x < -StreetballGameState::PITCH_HALF_W - 14.0f) {
                handle_goal(1); // Away scores
            } else if (btr.x > StreetballGameState::PITCH_HALF_W + 14.0f) {
                handle_goal(0); // Home scores
            }
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;
            constexpr float W = StreetballGameState::PITCH_HALF_W;
            constexpr float H = StreetballGameState::PITCH_HALF_H;
            constexpr float G = StreetballGameState::GOAL_HALF_H;

            // Pitch Markings
            al_draw_line(0.0f, -H, 0.0f, H, t.bg, 2.0f);
            al_draw_circle(0.0f, 0.0f, 75.0f + ctx.audio.smooth_bass * 12.0f, t.bg, 2.0f);
            al_draw_rectangle(-W, -G - 35.0f, -W + 110.0f, G + 35.0f, t.bg, 2.0f);
            al_draw_rectangle( W - 110.0f, -G - 35.0f, W, G + 35.0f, t.bg, 2.0f);
            al_draw_rectangle(-W - 36.0f, -G, -W, G, t.bg, 2.0f);
            al_draw_rectangle( W, -G, W + 36.0f, G, t.bg, 2.0f);

            // Render Walls, Ball & Particles
            world_gfx::render_all(ctx.registry, t);

            // Render 16x16 Pixel-Art Athletes from TeamProfile::sprite
            for (auto [ent, tr, member] : ctx.registry.view<Transform, TeamMember>().each()) {
                size_t idx = (member.team == TeamId::Home) ? 0 : 1;
                bool is_away = (idx == 1);
                ui::render_matrix_actor(app.game.teams[idx].sprite, tr.x, tr.y, 2.2f, t, is_away);

                // Active human-controlled player ring
                if (member.driver == ControlDriver::ManualP1 || member.driver == ControlDriver::ManualP2) {
                    al_draw_circle(tr.x, tr.y, 24.0f + std::sin(ctx.total_time * 8.0f) * 2.0f, t.bg, 2.0f);
                }
            }
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            // 1. Top-Center Live Scoreboard & Period Clock
            streetball_ui::draw_live_hud(ctx.ui, app.game, ctx.cam.view_w);

            // 2. Goal Banner / Halftime Tabbed Match Stats & 16x16 Pixel-Art Team Editor
            if (streetball_ui::draw_break_overlay(ctx.ui, app.tabs, app.game, ctx.cam.view_w, ctx.cam.view_h)) {
                app.apply_team_profiles(ctx.registry);
            }
        }
    });
    return 0;
}
