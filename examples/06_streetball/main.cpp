#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/team.hpp"
#include <cmath>
#include <algorithm>

struct SoccerMatchState {
    static constexpr float PITCH_HALF_W = 540.0f;
    static constexpr float PITCH_HALF_H = 310.0f;
    static constexpr float GOAL_HALF_H  = 82.0f;

    EngineContext* ctx = nullptr;
    entt::entity ball = entt::null;
    int score_home = 0;
    int score_away = 0;
    bool p2_active = false;
    float goal_banner_timer = 0.0f;
    std::string last_scorer;

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(ball)) return;
        if (ev.a == ball || ev.b == ball) {
            const auto& btr = ctx->registry.get<Transform>(ball);
            ctx->cam.add_trauma(std::clamp(ev.impact_force / 950.0f, 0.05f, 0.28f));
            particles::spawn_burst(ctx->registry, btr.x, btr.y, { .count = 6, .lifetime = 0.25f, .gravity_scale = 0.0f });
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
};

int main() {
    SoccerMatchState match;

    auto spawn_wall = [](entt::registry& reg, float x, float y, float hw, float hh) {
        auto w = reg.create();
        reg.emplace<Transform>(w, x, y, 0.0f);
        reg.emplace<Collider>(w, ShapeKind::Box, 0.0f, hw, hh, 0.0f, 0.0f, false, true);
        reg.emplace<ShapeRender>(w, VisualKind::Box, FillStyle::Inverted, 0.0f, hw, hh, 0.0f, 0.0f, 3, 2.0f, false);
    };

    auto spawn_athlete = [](entt::registry& reg, TeamId team, float x, float y) {
        auto e = reg.create();
        reg.emplace<Transform>(e, x, y, 0.0f);
        reg.emplace<RigidBody>(e, 0.0f, 0.0f, 1.2f, 0.5f, 0.08f, 0.88f, 0.0f, false);
        reg.emplace<Collider>(e, ShapeKind::Circle, 15.0f);
        reg.emplace<ShapeRender>(e, VisualKind::Circle,
            (team == TeamId::Home) ? FillStyle::Paper : FillStyle::Wireframe, 15.0f, 15.0f, 15.0f, 0.0f, 0.0f, 3, 2.5f, true);
        reg.emplace<TeamMember>(e, team, ControlDriver::AiBot, x, y, 310.0f, 740.0f, 0.0f);
        reg.emplace<SteerIntent>(e);
        reg.emplace<Animator>(e);
    };

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            match.ctx = &ctx;
            constexpr float W = SoccerMatchState::PITCH_HALF_W;
            constexpr float H = SoccerMatchState::PITCH_HALF_H;
            constexpr float G = SoccerMatchState::GOAL_HALF_H;

            spawn_wall(ctx.registry, 0.0f, -H - 12.0f, W + 24.0f, 12.0f);
            spawn_wall(ctx.registry, 0.0f,  H + 12.0f, W + 24.0f, 12.0f);

            float post_seg_h = (H - G) * 0.5f;
            float post_seg_y = G + post_seg_h;
            spawn_wall(ctx.registry, -W - 12.0f, -post_seg_y, 12.0f, post_seg_h);
            spawn_wall(ctx.registry, -W - 12.0f,  post_seg_y, 12.0f, post_seg_h);
            spawn_wall(ctx.registry,  W + 12.0f, -post_seg_y, 12.0f, post_seg_h);
            spawn_wall(ctx.registry,  W + 12.0f,  post_seg_y, 12.0f, post_seg_h);

            match.ball = ctx.registry.create();
            ctx.registry.emplace<ObjectiveBallTag>(match.ball);
            ctx.registry.emplace<Transform>(match.ball, 0.0f, 0.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(match.ball, 0.0f, 0.0f, 0.45f, 0.92f, 0.02f, 0.96f, 0.0f, false);
            ctx.registry.emplace<Collider>(match.ball, ShapeKind::Circle, 10.0f);
            ctx.registry.emplace<ShapeRender>(match.ball, VisualKind::Circle, FillStyle::Paper, 10.0f);
            ctx.registry.emplace<AudioPulse>(match.ball, 0.25f, 0.0f, true);

            spawn_athlete(ctx.registry, TeamId::Home, -420.0f,    0.0f);
            spawn_athlete(ctx.registry, TeamId::Home, -210.0f, -140.0f);
            spawn_athlete(ctx.registry, TeamId::Home, -210.0f,  140.0f);
            spawn_athlete(ctx.registry, TeamId::Away,  420.0f,    0.0f);
            spawn_athlete(ctx.registry, TeamId::Away,  210.0f, -140.0f);
            spawn_athlete(ctx.registry, TeamId::Away,  210.0f,  140.0f);

            ctx.dispatcher.sink<CollisionEvent>().connect<&SoccerMatchState::on_collision>(match);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            if (match.goal_banner_timer > 0.0f) {
                match.goal_banner_timer = std::max(0.0f, match.goal_banner_timer - dt);
            }

            world_team::update_focus(ctx.registry, ctx.input, match.p2_active);
            world_team::update_intents(ctx.registry, ctx.input);
            world_team::apply_movement_and_kicks(ctx.registry, dt);

            world_behaviors::update(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt, { .gravity_y = 0.0f, .substeps = 2 });
            anim::update(ctx.registry, ctx.dispatcher, dt);

            const auto& btr = ctx.registry.get<Transform>(match.ball);
            ctx.cam.set_target(btr.x * 0.35f, btr.y * 0.25f);

            auto trigger_goal = [&](bool home_scored) {
                if (home_scored) { ++match.score_home; match.last_scorer = "HOME SCORES!"; }
                else             { ++match.score_away; match.last_scorer = "AWAY SCORES!"; }
                match.goal_banner_timer = 1.8f;
                ctx.cam.add_trauma(0.45f);
                particles::spawn_burst(ctx.registry, btr.x, btr.y, { .count = 24, .lifetime = 0.6f, .gravity_scale = 0.0f });
                render_fx::set_param(ctx.pipeline, "glitch", "uIntensity", 0.7f);
                render_fx::set_param(ctx.pipeline, "glitch", "uGlitch", 0.7f);
                match.reset_positions(ctx.registry);
            };

            if (btr.x < -SoccerMatchState::PITCH_HALF_W - 14.0f) trigger_goal(false);
            else if (btr.x > SoccerMatchState::PITCH_HALF_W + 14.0f) trigger_goal(true);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;
            constexpr float W = SoccerMatchState::PITCH_HALF_W;
            constexpr float H = SoccerMatchState::PITCH_HALF_H;
            constexpr float G = SoccerMatchState::GOAL_HALF_H;

            al_draw_line(0.0f, -H, 0.0f, H, t.bg, 2.0f);
            al_draw_circle(0.0f, 0.0f, 75.0f + ctx.audio.smooth_bass * 12.0f, t.bg, 2.0f);
            al_draw_rectangle(-W, -G - 35.0f, -W + 110.0f, G + 35.0f, t.bg, 2.0f);
            al_draw_rectangle( W - 110.0f, -G - 35.0f, W, G + 35.0f, t.bg, 2.0f);
            al_draw_rectangle(-W - 36.0f, -G, -W, G, t.bg, 2.0f);
            al_draw_rectangle( W, -G, W + 36.0f, G, t.bg, 2.0f);

            world_gfx::render_all(ctx.registry, t);

            for (auto [ent, tr, member] : ctx.registry.view<Transform, TeamMember>().each()) {
                if (member.driver == ControlDriver::ManualP1) {
                    al_draw_circle(tr.x, tr.y, 21.0f + std::sin(ctx.total_time * 8.0f) * 2.0f, t.bg, 2.0f);
                }
            }
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 205.0f;
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 290, panel_h});

            if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] ARCADE SOCCER" : "[-] ARCADE SOCCER", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                ctx.ui.button(str_fmt("HOME %02d  :  %02d AWAY", match.score_home, match.score_away), 32.0f, FontRole::Mono);
                if (ctx.ui.button(match.p2_active ? "MODE: 2P CO-OP / VS" : "MODE: 1P + TEAM AI", 30.0f)) {
                    match.p2_active = !match.p2_active;
                }
                if (ctx.ui.button("KICKOFF RESET", 30.0f)) {
                    match.reset_positions(ctx.registry);
                }
            }
            ctx.ui.end_box();

            if (match.goal_banner_timer > 0.0f) {
                float bw = 280.0f, bh = 54.0f;
                ctx.ui.begin_box(LayoutDir::VBox, {(ctx.cam.view_w - bw) * 0.5f, 24.0f, bw, bh});
                ctx.ui.button(match.last_scorer, 36.0f, FontRole::Display);
                ctx.ui.end_box();
            }
        }
    });
    return 0;
}
