
E. examples/06_triangulate_demo/main.cpp (Triangulate Mesh + Kaleidoscope/Triangulate Shader Toggle)

cpp
#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/gameplay.hpp"
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>

struct TriNodeTag {};

struct TriangulateDemoState {
    EngineContext* ctx = nullptr;
    uint8_t active_sides = 3;
    float connect_radius = 210.0f;
    bool fill_triangles = false;
    bool audio_spin = true;
    int node_count = 0;
    std::mt19937 rng{777};

    void on_collision(CollisionEvent& ev) {
        if (!ctx || ev.impact_force <= 140.0f || !ctx->registry.valid(ev.a)) return;
        const auto& tr = ctx->registry.get<Transform>(ev.a);
        particles::spawn_burst(ctx->registry, tr.x, tr.y, {
            .count = 5, .min_speed = 60.0f, .max_speed = 180.0f,
            .lifetime = 0.3f, .gravity_scale = 0.0f,
            .shape = VisualKind::Polygon, .sides = active_sides
        });
        if (auto* an = ctx->registry.try_get<Animator>(ev.a)) {
            anim::play(*an, AnimState::Bounce, 0.25f);
        }
    }

    entt::entity spawn_poly_node(entt::registry& reg, float x, float y, float view_w, float view_h, bool inverted = false) {
        std::uniform_real_distribution<float> vel_dist(-190.0f, 190.0f);
        std::uniform_real_distribution<float> rad_dist(16.0f, 30.0f);
        float r = rad_dist(rng);

        auto e = reg.create();
        reg.emplace<TriNodeTag>(e);
        reg.emplace<Transform>(e, x, y, 0.0f, r * 0.2f);
        
Verwende Code mit Vorsicht.
reg.emplace(e, vel_dist(rng), vel_dist(rng), r * 0.1f, 0.96f, 0.0f, 1.0f, 0.0f, false);
reg.emplace(e, ShapeKind::Circle, r);
reg.emplace(e, VisualKind::Polygon, inverted ? FillStyle::Inverted : FillStyle::Paper, r, r, r, 0.0f, 0.0f, active_sides, 2.0f, true);
reg.emplace(e, BoundsMode::BounceWalls, 20.0f, view_w - 20.0f, 20.0f, view_h - 20.0f, r);
reg.emplace(e, 0.30f, audio_spin ? 3.5f : 0.0f, false);
reg.emplace(e);
++node_count;
return e;
}
void rebuild_seed(entt::registry& reg, float view_w, float view_h, int count = 14) {
for (auto [ent] : reg.view<TriNodeTag>().each()) reg.destroy(ent);
node_count = 0;
std::uniform_real_distribution<float> x_dist(80.0f, view_w - 80.0f);
std::uniform_real_distribution<float> y_dist(80.0f, view_h - 80.0f);
for (int i = 0; i < count; ++i) {
    spawn_poly_node(reg, x_dist(rng), y_dist(rng), view_w, view_h, (i % 3 == 0));
}
}
};
int main() {
TriangulateDemoState demo;
std::vector node_cache;
run_game_app({
.on_init = [&](EngineContext& ctx) {
demo.ctx = &ctx;
float w = ctx.cam.view_w, h = ctx.cam.view_h;
ctx.cam.set_target(w * 0.5f, h * 0.5f, true);
demo.rebuild_seed(ctx.registry, w, h, 14);
ctx.dispatcher.sink<CollisionEvent>().connect<&TriangulateDemoState::on_collision>(demo);
},
.on_update = [&](EngineContext& ctx, float dt) {
    float w = ctx.cam.view_w, h = ctx.cam.view_h;
    ctx.cam.set_target(w * 0.5f, h * 0.5f);

    for (auto [ent, bounds] : ctx.registry.view<ScreenBounds>().each()) {
        bounds.max_x = w - 20.0f;
        bounds.max_y = h - 20.0f;
    }

    bool pointer_in_ui = (ctx.input.pointer_x < 330.0f && ctx.input.pointer_y < 320.0f) ||
                         (ctx.input.pointer_x > w - 340.0f) ||
                         (ctx.input.pointer_y > h - 260.0f);

    if ((ctx.input.is_pressed(GameAction::ActionPrimary) ||
        (ctx.input.pointer_clicked && !pointer_in_ui)) && demo.node_count < 36) {
        float sx = ctx.input.pointer_clicked ? ctx.input.pointer_x : (w * 0.5f);
        float sy = ctx.input.pointer_clicked ? ctx.input.pointer_y : (h * 0.5f);
        demo.spawn_poly_node(ctx.registry, sx, sy, w, h, (demo.node_count % 2 == 0));
        ctx.cam.add_trauma(0.12f);
    }

    if (ctx.input.is_down(GameAction::Jump)) {
        for (auto [ent, tr, rb] : ctx.registry.view<TriNodeTag, Transform, RigidBody>().each()) {
            float dx = ctx.input.pointer_x - tr.x;
            float dy = ctx.input.pointer_y - tr.y;
            float dist = std::max(40.0f, std::hypot(dx, dy));
            rb.vx += (dx / dist) * 520.0f * dt;
            rb.vy += (dy / dist) * 520.0f * dt;
        }
    }

    world_behaviors::update(ctx.registry, dt);
    world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
    physics::step(ctx.registry, ctx.dispatcher, dt, { .gravity_y = 0.0f, .substeps = 2 });
    world_gameplay::update_bounds(ctx.registry, ctx.dispatcher);
    anim::update(ctx.registry, ctx.dispatcher, dt);
},

.on_draw_world = [&](EngineContext& ctx) {
    const auto& t = ctx.ui.theme;
    float w = ctx.cam.view_w, h = ctx.cam.view_h;
    al_draw_rectangle(20.0f, 20.0f, w - 20.0f, h - 20.0f, t.bg, 2.0f);

    node_cache.clear();
    for (auto [ent, tr] : ctx.registry.view<TriNodeTag, Transform>().each()) node_cache.push_back(tr);

    float max_r = demo.connect_radius * (1.0f + ctx.audio.smooth_bass * 0.25f);
    float max_r_sq = max_r * max_r;
    const size_t n = node_cache.size();

    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            float dx_ij = node_cache[j].x - node_cache[i].x;
            float dy_ij = node_cache[j].y - node_cache[i].y;
            float d_ij_sq = dx_ij * dx_ij + dy_ij * dy_ij;
            if (d_ij_sq > max_r_sq) continue;

            float alpha = 1.0f - (std::sqrt(d_ij_sq) / max_r);
            ALLEGRO_COLOR line_col = al_map_rgba_f(t.bg.r, t.bg.g, t.bg.b, alpha * 0.75f);
            al_draw_line(node_cache[i].x, node_cache[i].y, node_cache[j].x, node_cache[j].y, line_col, 1.0f + ctx.audio.smooth_bass * 2.0f);

            if (demo.fill_triangles) {
                for (size_t k = j + 1; k < n; ++k) {
                    float dx_ik = node_cache[k].x - node_cache[i].x;
                    float dy_ik = node_cache[k].y - node_cache[i].y;
                    float dx_jk = node_cache[k].x - node_cache[j].x;
                    float dy_jk = node_cache[k].y - node_cache[j].y;

                    if ((dx_ik * dx_ik + dy_ik * dy_ik) <= max_r_sq &&
                        (dx_jk * dx_jk + dy_jk * dy_jk) <= max_r_sq) {
                        ALLEGRO_COLOR tri_fill = al_map_rgba_f(t.bg.r, t.bg.g, t.bg.b, alpha * 0.14f);
                        al_draw_filled_triangle(node_cache[i].x, node_cache[i].y,
                                                node_cache[j].x, node_cache[j].y,
                                                node_cache[k].x, node_cache[k].y, tri_fill);
                    }
                }
            }
        }
    }
    world_gfx::render_all(ctx.registry, t);
},

.on_draw_ui = [&](EngineContext& ctx) {
    float panel_h = ctx.ui.panel_collapsed ? 56.0f : 305.0f;
    ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 305, panel_h});

    if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] TRIANGULATE DEMO" : "[-] TRIANGULATE DEMO", 40.0f, FontRole::Title)) {
        ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
    }
    if (!ctx.ui.panel_collapsed) {
        if (ctx.ui.button(str_fmt("SHAPE SIDES: %d (MORPH)", demo.active_sides), 30.0f, FontRole::Mono)) {
            demo.active_sides = (demo.active_sides >= 8) ? 3 : (demo.active_sides + 1);
            for (auto [ent, vis] : ctx.registry.view<TriNodeTag, ShapeRender>().each()) vis.sides = demo.active_sides;
        }
        ui_panels::themed_slider(ctx.ui, "MESH RADIUS", demo.connect_radius, 80.0f, 380.0f);
        if (ctx.ui.button(demo.fill_triangles ? "TRIANGLE FILL: ON" : "TRIANGLE FILL: OFF", 30.0f)) {
            demo.fill_triangles = !demo.fill_triangles;
        }
        if (auto* kal = render_fx::find_pass(ctx.pipeline, "kaleidoscope")) {
            if (ctx.ui.button(kal->enabled ? "KALEIDOSCOPE FX: ON" : "KALEIDOSCOPE FX: OFF", 30.0f)) {
                kal->enabled = !kal->enabled;
            }
        }
        if (ctx.ui.button(str_fmt("RESEED NODES (%d)", demo.node_count), 30.0f, FontRole::Mono)) {
            demo.rebuild_seed(ctx.registry, ctx.cam.view_w, ctx.cam.view_h, 14);
        }
    }
    ctx.ui.end_box();
}
});
return 0;
}