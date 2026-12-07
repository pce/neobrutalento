// Phase 13: Forest Jumper - Rhythmic Auto-Jumper
// Composed entirely from reusable DoD building blocks in src/

#include "core/app.hpp"
#include "ui/elements/button.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include <random>
#include <cmath>
#include <algorithm>

struct ForestJumperState {
    EngineContext* ctx = nullptr;
    entt::entity player = entt::null;

    float score = 0.0f;
    float high_score = 0.0f;
    float rightmost_x = 0.0f;
    float jump_force = 560.0f;
    float auto_move_speed = 240.0f;
    std::mt19937 rng{1337};

    // EnTT listener method (non-const CollisionEvent& matches entt::sigh)
    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(player)) return;

        if (ev.a == player || ev.b == player) {
            const auto& ptr = ctx->registry.get<Transform>(player);
            ctx->cam.add_trauma(std::clamp(ev.impact_force / 850.0f, 0.08f, 0.35f));
            anim::play(ctx->registry.get<Animator>(player), AnimState::Bounce, 0.28f);
            particles::spawn_burst(ctx->registry, ptr.x, ptr.y, { .count = 8, .lifetime = 0.35f });
        }

        if (!ev.sound_id.empty()) {
            if (auto* smp = ctx->assets.get_sample(ev.sound_id)) {
                al_play_sample(smp, 0.75f, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, nullptr);
            }
        }
    }

    // Spawns one vertical forest column (Trunk + Ping-Pong Branches + Elastic Platform)
    void spawn_column(entt::registry& reg, float x) {
        std::uniform_real_distribution<float> y_dist(140.0f, 520.0f);
        std::uniform_int_distribution<int> branch_count_dist(2, 3);

        // 1. Background Tree Trunk (Wireframe visual, non-colliding)
        auto trunk = reg.create();
        reg.emplace<Transform>(trunk, x, 360.0f, -1.0f);
        reg.emplace<ShapeRender>(trunk, VisualKind::Box, FillStyle::Wireframe, 0.0f, 12.0f, 360.0f, 0.0f, 0.0f, 3, 2.0f, false);

        // 2. Ping-Pong Branches (Line Colliders + Swaying Oscillator + AudioPulse)
        int branches = branch_count_dist(rng);
        for (int b = 0; b < branches; ++b) {
            float by = y_dist(rng);
            float dir = ((b + static_cast<int>(x)) % 2 == 0) ? 1.0f : -1.0f;
            float bx2 = dir * 65.0f;
            float by2 = -18.0f;

            auto branch = reg.create();
            reg.emplace<Transform>(branch, x, by, 0.0f);
            reg.emplace<Collider>(branch, ShapeKind::Line, 0.0f, 0.0f, 0.0f, bx2, by2, false, true);
            reg.emplace<ShapeRender>(branch, VisualKind::Line, FillStyle::Paper, 0.0f, 0.0f, 0.0f, bx2, by2, 3, 4.0f, false);
            reg.emplace<Oscillator>(branch, x, by, 0.0f, 8.0f, 0.0f, 2.2f, 0.0f, by * 0.02f);
            reg.emplace<AudioPulse>(branch, 0.25f, 0.0f, false);
            reg.emplace<AudioReactive>(branch, 1.0f, "audio/branch_hit.ogg", 25.0f);
        }

        // 3. Elastic Floor / Flipper Platform below the tree
        auto plat = reg.create();
        bool is_flipper = (static_cast<int>(x / 220.0f) % 3 == 0);
        reg.emplace<Transform>(plat, x, 620.0f, 0.0f);
        reg.emplace<Collider>(plat, ShapeKind::Box, 0.0f, 68.0f, 10.0f, 0.0f, 0.0f, false, true);
        reg.emplace<ShapeRender>(plat, VisualKind::Box, is_flipper ? FillStyle::Inverted : FillStyle::Paper, 0.0f, 68.0f, 10.0f);
        reg.emplace<PlatformBehavior>(plat, is_flipper ? 860.0f : 600.0f, 0.0f, is_flipper, true);
        reg.emplace<AudioPulse>(plat, 0.15f, 0.0f, false);
        reg.emplace<AudioReactive>(plat, 1.0f, "audio/bounce.ogg", 40.0f);
    }
};

int main() {
    ForestJumperState game;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            game.ctx = &ctx;

            // Optional: activate forest audio collection if present in assets/audio/collections/forestjump
            ctx.audio_collections.activate("forestjump", ctx.audio, true);

            // 1. Setup Endless Horizontal Forest Parallax Layers
            auto make_forest_silhouette = [](int w, int h, int spacing, float trunk_w, ALLEGRO_COLOR col) {
                ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
                al_set_target_bitmap(bmp);
                al_clear_to_color(al_map_rgba(0, 0, 0, 0));
                for (int x = 0; x < w; x += spacing) {
                    al_draw_filled_rectangle(x, 0, x + trunk_w, h, col);
                }
                al_set_target_backbuffer(al_get_current_display());
                return bmp;
            };
            ctx.parallax.add_layer({ "far_trees", make_forest_silhouette(512, 720, 128, 10.0f, al_map_rgba(244, 244, 240, 28)), 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, true, false });
            ctx.parallax.add_layer({ "mid_trees", make_forest_silhouette(512, 720, 256, 22.0f, al_map_rgba(244, 244, 240, 55)), 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, true, false });

            // 2. Spawn Rhythmic Auto-Jumper Player
            game.player = ctx.registry.create();
            ctx.registry.emplace<PlayerTag>(game.player);
            ctx.registry.emplace<Transform>(game.player, 120.0f, 300.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(game.player, game.auto_move_speed, 0.0f, 1.0f, 0.9f, 0.02f, 0.995f, 1.0f, false);
            ctx.registry.emplace<Collider>(game.player, ShapeKind::Circle, 14.0f);
            ctx.registry.emplace<ShapeRender>(game.player, VisualKind::Circle, FillStyle::Paper, 14.0f);
            ctx.registry.emplace<AudioPulse>(game.player, 0.22f, 0.0f, false);
            ctx.registry.emplace<Animator>(game.player);

            // 3. Seed Initial Forest Columns
            for (int i = 0; i < 10; ++i) {
                game.rightmost_x = i * 220.0f;
                game.spawn_column(ctx.registry, game.rightmost_x);
            }

            // 4. Connect CollisionEvent Listener
            ctx.dispatcher.sink<CollisionEvent>().connect<&ForestJumperState::on_collision>(game);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            auto& ptr = ctx.registry.get<Transform>(game.player);
            auto& prb = ctx.registry.get<RigidBody>(game.player);

            // Forward rhythmic momentum + player steering override
            float target_vx = game.auto_move_speed + ctx.input.move_x * 180.0f;
            prb.vx += (target_vx - prb.vx) * std::clamp(8.0f * dt, 0.0f, 1.0f);

            // Rhythmic auto-jump on ground OR manual beat-boosted jump
            if (prb.grounded || ctx.input.is_pressed(GameAction::Jump)) {
                float beat_boost = 1.0f + ctx.audio.smooth_bass * 0.3f;
                prb.vy = -game.jump_force * beat_boost;
                prb.grounded = false;
                anim::play(ctx.registry.get<Animator>(game.player), AnimState::JumpUp, 0.32f);
            }

            // Safety floor bounce if player falls below screen
            if (ptr.y > 680.0f) {
                ptr.y = 680.0f;
                prb.vy = -game.jump_force * 1.15f;
                ctx.cam.add_trauma(0.25f);
            }

            // Run modular engine systems
            world_behaviors::update(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt);
            anim::update(ctx.registry, ctx.dispatcher, dt);

            // Camera tracks ahead of player
            ctx.cam.set_target(ptr.x + 260.0f, 360.0f);
            game.score = std::max(game.score, ptr.x * 0.05f);
            game.high_score = std::max(game.high_score, game.score);

            // Endless Forest Streaming & Cleanup
            while (game.rightmost_x < ctx.cam.pos_x + ctx.cam.view_w) {
                game.rightmost_x += 220.0f;
                game.spawn_column(ctx.registry, game.rightmost_x);
            }
            for (auto [ent, tr] : ctx.registry.view<Transform>().each()) {
                if (ent != game.player && tr.x < ctx.cam.pos_x - ctx.cam.view_w * 0.8f) {
                    ctx.registry.destroy(ent);
                }
            }
        },

        .on_draw_world = [&](EngineContext& ctx) {
            world_gfx::render_all(ctx.registry, ctx.ui.theme);
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 165.0f;
            ui::begin_box(ctx.ui, ui::LayoutDir::VBox, { 16, 16, 290, panel_h });

            if (ui::button(ctx.ui, ctx.ui.panel_collapsed ? "[+] FOREST JUMPER" : "[-] FOREST JUMPER", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                ui::button(ctx.ui, str_fmt("SCORE: %05.0f | BEST: %05.0f", game.score, game.high_score), 30.0f, FontRole::Mono, false);
                ui::button(ctx.ui, str_fmt("BEAT BOOST: %d%%", static_cast<int>(ctx.audio.smooth_bass * 100.0f)), 30.0f, FontRole::Mono, false);
            }
            ui::end_box(ctx.ui);
        }


    });
    return 0;
}
