#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include <unordered_set>
#include <random>
#include <cmath>

struct ChunkOwner { int32_t cx = 0, cy = 0; };

struct InfiniteWorldState {
    static constexpr float CHUNK_SIZE = 512.0f;
    static constexpr int LOAD_RADIUS = 1;
    static constexpr int UNLOAD_RADIUS = 2;

    EngineContext* ctx = nullptr;
    entt::entity player = entt::null;
    std::unordered_set<uint64_t> loaded_chunks;
    float max_distance = 0.0f;
    float dash_blur = 0.0f;

    static uint64_t pack(int32_t cx, int32_t cy) {
        return (static_cast<uint64_t>(static_cast<uint32_t>(cx)) << 32) |
                static_cast<uint64_t>(static_cast<uint32_t>(cy));
    }

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(player)) return;
        if (ev.a == player || ev.b == player) {
            const auto& ptr = ctx->registry.get<Transform>(player);
            ctx->cam.add_trauma(std::clamp(ev.impact_force / 850.0f, 0.08f, 0.35f));
            anim::play(ctx->registry.get<Animator>(player), AnimState::Bounce, 0.28f);
            particles::spawn_burst(ctx->registry, ptr.x, ptr.y, { .count = 8, .lifetime = 0.32f, .gravity_scale = 0.0f });

            if (ev.impact_force > 450.0f) {
                render_fx::set_param(ctx->pipeline, "glitch", "uIntensity", 0.55f);
                render_fx::set_param(ctx->pipeline, "glitch", "uGlitch", 0.55f);
            }
        }
    }

    void generate_chunk(entt::registry& reg, int32_t cx, int32_t cy) {
        uint64_t key = pack(cx, cy);
        if (loaded_chunks.contains(key)) return;
        loaded_chunks.insert(key);

        if (cx == 0 && cy == 0) {
            auto pad = reg.create();
            reg.emplace<ChunkOwner>(pad, cx, cy);
            reg.emplace<Transform>(pad, 0.0f, 120.0f, 0.0f);
            reg.emplace<Collider>(pad, ShapeKind::Box, 0.0f, 110.0f, 10.0f, 0.0f, 0.0f, false, true);
            reg.emplace<ShapeRender>(pad, VisualKind::Box, FillStyle::Paper, 0.0f, 110.0f, 10.0f);
            reg.emplace<PlatformBehavior>(pad, 650.0f, 0.0f, true, false);
            return;
        }

        uint32_t seed = static_cast<uint32_t>(cx * 73856093) ^ static_cast<uint32_t>(cy * 19349663);
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> off_dist(60.0f, CHUNK_SIZE - 60.0f);
        std::uniform_real_distribution<float> size_dist(36.0f, 78.0f);

        float bx = static_cast<float>(cx) * CHUNK_SIZE;
        float by = static_cast<float>(cy) * CHUNK_SIZE;

        for (int i = 0; i < 3; ++i) {
            float px = bx + off_dist(rng);
            float py = by + off_dist(rng);
            float hw = size_dist(rng);
            bool flipper = (i == 0);

            auto p = reg.create();
            reg.emplace<ChunkOwner>(p, cx, cy);
            reg.emplace<Transform>(p, px, py, 0.0f);
            reg.emplace<Collider>(p, ShapeKind::Box, 0.0f, hw, 8.0f, 0.0f, 0.0f, false, true);
            reg.emplace<ShapeRender>(p, VisualKind::Box, flipper ? FillStyle::Inverted : FillStyle::Paper, 0.0f, hw, 8.0f);
            reg.emplace<PlatformBehavior>(p, flipper ? 820.0f : 560.0f, 0.0f, flipper, false);
            reg.emplace<AudioPulse>(p, 0.12f, 0.0f, false);
        }

        // Orbiting audio-reactive polygon monolith
        float hx = bx + off_dist(rng);
        float hy = by + off_dist(rng);
        auto haz = reg.create();
        reg.emplace<ChunkOwner>(haz, cx, cy);
        reg.emplace<Transform>(haz, hx, hy, 0.0f);
        reg.emplace<Collider>(haz, ShapeKind::Circle, 18.0f, 0.0f, 0.0f, 0.0f, 0.0f, false, true);
        reg.emplace<ShapeRender>(haz, VisualKind::Polygon, FillStyle::Inverted, 18.0f, 18.0f, 18.0f, 0.0f, 0.0f, static_cast<uint8_t>(3 + std::abs(cx + cy) % 4));
        reg.emplace<Oscillator>(haz, hx, hy, 45.0f, 45.0f, (cx % 2 == 0 ? 1.5f : -1.5f), 1.5f, 0.0f, 1.570796f);
        reg.emplace<AudioPulse>(haz, 0.35f, 2.5f, true);
    }

    void update_chunks(entt::registry& reg, float cam_x, float cam_y) {
        int32_t ccx = static_cast<int32_t>(std::floor(cam_x / CHUNK_SIZE));
        int32_t ccy = static_cast<int32_t>(std::floor(cam_y / CHUNK_SIZE));

        for (int32_t dy = -LOAD_RADIUS; dy <= LOAD_RADIUS; ++dy) {
            for (int32_t dx = -LOAD_RADIUS; dx <= LOAD_RADIUS; ++dx) {
                generate_chunk(reg, ccx + dx, ccy + dy);
            }
        }
        for (auto [ent, owner] : reg.view<ChunkOwner>().each()) {
            if (std::abs(owner.cx - ccx) > UNLOAD_RADIUS || std::abs(owner.cy - ccy) > UNLOAD_RADIUS) {
                loaded_chunks.erase(pack(owner.cx, owner.cy));
                reg.destroy(ent);
            }
        }
    }
};

int main() {
    InfiniteWorldState world;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            world.ctx = &ctx;
            ctx.ui.theme.load_font_pack(ctx.assets, FontPack::CyberSciFi);
            ctx.ui.font = ctx.ui.theme.font(FontRole::Body);
            ctx.audio_collections.activate("spacewalk", ctx.audio, true);

            auto make_grid = [](int w, int h, int step, int cross, ALLEGRO_COLOR col) {
                ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
                al_set_target_bitmap(bmp);
                al_clear_to_color(al_map_rgba(0, 0, 0, 0));
                for (int y = 0; y < h; y += step) {
                    for (int x = 0; x < w; x += step) {
                        al_draw_line(x - cross, y, x + cross, y, col, 1.0f);
                        al_draw_line(x, y - cross, x, y + cross, col, 1.0f);
                    }
                }
                al_set_target_backbuffer(al_get_current_display());
                return bmp;
            };
            ctx.parallax.add_layer({ "deep", make_grid(512, 512, 128, 4,  al_map_rgba(244, 244, 240, 35)), 0.15f, 0.15f, 0.0f, 6.0f, 0.0f, true, true });
            ctx.parallax.add_layer({ "mid",  make_grid(512, 512, 128, 8,  al_map_rgba(244, 244, 240, 65)), 0.40f, 0.40f, 1.0f, 0.0f, 0.0f, true, true });
            ctx.parallax.add_layer({ "near", make_grid(512, 512, 256, 14, al_map_rgba(244, 244, 240, 95)), 0.75f, 0.75f, 2.0f, 0.0f, 0.0f, true, true });

            world.player = ctx.registry.create();
            ctx.registry.emplace<PlayerTag>(world.player);
            ctx.registry.emplace<Transform>(world.player, 0.0f, 0.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(world.player, 0.0f, 0.0f, 1.0f, 0.85f, 0.05f, 0.96f, 0.40f, false);
            ctx.registry.emplace<Collider>(world.player, ShapeKind::Circle, 14.0f);
            ctx.registry.emplace<ShapeRender>(world.player, VisualKind::Circle, FillStyle::Paper, 14.0f);
            ctx.registry.emplace<Animator>(world.player);

            ctx.dispatcher.sink<CollisionEvent>().connect<&InfiniteWorldState::on_collision>(world);
            world.update_chunks(ctx.registry, 0.0f, 0.0f);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            auto& ptr = ctx.registry.get<Transform>(world.player);
            auto& prb = ctx.registry.get<RigidBody>(world.player);

            const float thrust = 780.0f;
            prb.vx += ctx.input.move_x * thrust * dt;
            prb.vy += ctx.input.move_y * thrust * dt;
            if (ctx.input.is_down(GameAction::Jump)) prb.vy -= (thrust * 1.35f) * dt;

            // Dash triggers radial motion blur shader!
            if (ctx.input.is_pressed(GameAction::ActionPrimary)) {
                float len = std::hypot(ctx.input.move_x, ctx.input.move_y);
                if (len > 0.1f) {
                    prb.vx += (ctx.input.move_x / len) * 480.0f;
                    prb.vy += (ctx.input.move_y / len) * 480.0f;
                    world.dash_blur = 0.08f;
                    anim::play(ctx.registry.get<Animator>(world.player), AnimState::JumpUp, 0.25f);
                }
            }

            world.dash_blur = std::max(0.0f, world.dash_blur - dt * 0.22f);
            render_fx::set_param(ctx.pipeline, "motion_blur", "uBlurAmount", world.dash_blur);

            world_behaviors::update(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt);
            anim::update(ctx.registry, ctx.dispatcher, dt);

            ctx.cam.set_target(ptr.x, ptr.y);
            world.update_chunks(ctx.registry, ctx.cam.pos_x, ctx.cam.pos_y);
            world.max_distance = std::max(world.max_distance, std::hypot(ptr.x, ptr.y) * 0.1f);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            world_gfx::render_all(ctx.registry, ctx.ui.theme);
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 195.0f;
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 290, panel_h});
            if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] 360 SECTOR HUD" : "[-] 360 SECTOR HUD", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                const auto& ptr = ctx.registry.get<Transform>(world.player);
                int cx = static_cast<int>(std::floor(ptr.x / InfiniteWorldState::CHUNK_SIZE));
                int cy = static_cast<int>(std::floor(ptr.y / InfiniteWorldState::CHUNK_SIZE));
                ctx.ui.button(str_fmt("SECTOR: (%+d, %+d)", cx, cy), 30.0f, FontRole::Mono);
                ctx.ui.button(str_fmt("DIST: %04.0fm | MAX: %04.0fm", std::hypot(ptr.x, ptr.y) * 0.1f, world.max_distance), 30.0f, FontRole::Mono);
                ctx.ui.button(str_fmt("ENTITIES: %zu", ctx.registry.storage<entt::entity>().in_use()), 30.0f, FontRole::Mono);
            }
            ctx.ui.end_box();
        }
    });
    return 0;
}
