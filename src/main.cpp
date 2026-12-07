#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "ui/elements/button.hpp"
#include <algorithm>

struct DemoState {
    EngineContext* ctx = nullptr;
    entt::entity orb = entt::null;
    float time_accum = 0.0f;

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(orb)) return;
        ctx->cam.add_trauma(std::clamp(ev.impact_force / 800.0f, 0.08f, 0.35f));
        anim::play(ctx->registry.get<Animator>(orb), AnimState::Bounce, 0.32f);
    }
};

int main() {
    DemoState state;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            state.ctx = &ctx;

            auto make_grid_tex = [](int w, int h, int step, ALLEGRO_COLOR col) {
                ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
                al_set_target_bitmap(bmp);
                al_clear_to_color(al_map_rgba(0, 0, 0, 0));
                for (int x = 0; x < w; x += step) al_draw_line(x, 0, x, h, col, 1.0f);
                for (int y = 0; y < h; y += step) al_draw_line(0, y, w, y, col, 1.0f);
                al_set_target_backbuffer(al_get_current_display());
                return bmp;
            };
            ctx.parallax.add_layer({ "far_grid",  make_grid_tex(512, 512, 64,  al_map_rgba(244, 244, 240, 35)), 0.25f, 0.25f, 0.0f, 12.0f, 0.0f, true, true });
            ctx.parallax.add_layer({ "near_grid", make_grid_tex(512, 512, 128, al_map_rgba(244, 244, 240, 70)), 0.65f, 0.65f, 1.0f, 28.0f, 0.0f, true, true });

            state.orb = ctx.registry.create();
            ctx.registry.emplace<Transform>(state.orb, 0.0f, -80.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(state.orb, 0.0f, 0.0f, 1.0f, 0.85f);
            ctx.registry.emplace<Collider>(state.orb, ShapeKind::Circle, 24.0f);
            ctx.registry.emplace<Animator>(state.orb);

            auto floor = ctx.registry.create();
            ctx.registry.emplace<Transform>(floor, 0.0f, 140.0f, 0.0f);
            ctx.registry.emplace<Collider>(floor, ShapeKind::Box, 0.0f, 240.0f, 12.0f, 0.0f, 0.0f, false, true);
            ctx.registry.emplace<PlatformBehavior>(floor, 520.0f, 0.0f, true, false);

            ctx.dispatcher.sink<CollisionEvent>().connect<&DemoState::on_collision>(state);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            state.time_accum += dt;
            auto& tr = ctx.registry.get<Transform>(state.orb);
            auto& rb = ctx.registry.get<RigidBody>(state.orb);

            rb.vx += ctx.input.move_x * 900.0f * dt;
            if (ctx.input.is_pressed(input::Action::Jump)) rb.vy = -480.0f;

            world_behaviors::update(ctx.registry, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt);
            anim::update(ctx.registry, ctx.dispatcher, dt);
            ctx.cam.set_target(tr.x * 0.4f, tr.y * 0.25f);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;
            auto& tr = ctx.registry.get<Transform>(state.orb);
            auto& an = ctx.registry.get<Animator>(state.orb);

            // Render active particles and any ShapeRender entities
            world_gfx::render_all(ctx.registry, t);

            // Render brutalist floor slab
            al_draw_filled_rectangle(-240 + t.shadow_offset, 128 + t.shadow_offset,
                                      240 + t.shadow_offset, 152 + t.shadow_offset, t.ink);
            al_draw_filled_rectangle(-240, 128, 240, 152, t.bg);
            al_draw_rectangle(-240, 128, 240, 152, t.ink, t.border_width);

            // Render squash-and-stretch audio-reactive orb
            float squash = (an.current == AnimState::Bounce) ? (1.0f - an.eased_value) * 8.0f : 0.0f;
            float rx = 24.0f + squash + ctx.audio.smooth_bass * 10.0f;
            float ry = 24.0f - squash * 0.5f + ctx.audio.smooth_bass * 10.0f;
            al_draw_filled_ellipse(tr.x + t.shadow_offset, tr.y + t.shadow_offset, rx, ry, t.ink);
            al_draw_filled_ellipse(tr.x, tr.y, rx, ry, t.bg);
            al_draw_ellipse(tr.x, tr.y, rx, ry, t.ink, t.border_width);
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 230.0f;
            ui::begin_box(ctx.ui, ui::LayoutDir::VBox, { 16, 16, 290, panel_h });

            if (ui::button(ctx.ui, ctx.ui.panel_collapsed ? "[+] FRAMEWORK DEMO" : "[-] FRAMEWORK DEMO", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                if (ui::button(ctx.ui, "SPAWN SHAPE BURST", 34.0f) && ctx.registry.valid(state.orb)) {
                    const auto& ptr = ctx.registry.get<Transform>(state.orb);
                    particles::spawn_burst(ctx.registry, ptr.x, ptr.y, { .count = 16, .lifetime = 0.45f });
                    ctx.fx.impulse_impact(0.65f);
                }
                ui::button(ctx.ui, str_fmt("ENTITIES: %zu", ctx.registry.storage<entt::entity>().size()), 30.0f, FontRole::Mono, false);
                ui::button(ctx.ui, "[ARROWS/WASD] MOVE  [SPACE] JUMP", 28.0f, FontRole::Body, false);
            }
            ui::end_box(ctx.ui);
        }
    });
    return 0;
}
