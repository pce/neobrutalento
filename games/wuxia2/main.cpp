// @tag: PHASE 20 // ACTION & PARKOUR
// @title: WUXIA 2: REALMS
// @desc: Vertical & horizontal biome conqueror across Urban Rooftops, Bamboo Forest & Death Valley Peaks.

#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "physics/solver.hpp"
#include "gfx/animation.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/particles.hpp"
#include "world/gameplay.hpp"
#include "levels.hpp"
#include <vector>
#include <cmath>
#include <algorithm>

struct SlashArc {
    float x = 0.0f, y = 0.0f;
    float dir = 1.0f;
    float radius = 56.0f;
    float life = 0.14f;
    int combo_step = 1;
};

struct WuxiaRealmState {
    EngineContext* ctx = nullptr;
    entt::entity player = entt::null;

    WuxiaBiome current_biome = WuxiaBiome::UrbanRooftops;
    int stage_cycle = 0;

    // Player Progression & Active Powerups
    int player_hp = 100;
    int score = 0;
    int combo_hits = 0;
    bool has_double_jump = false;
    bool used_double_jump = false;
    bool has_iron_palm = false;
    bool has_wind_step = false;

    // Combat & Movement Timers
    float facing = 1.0f;
    int combo_step = 0;
    float combo_reset_timer = 0.0f;
    float attack_cooldown = 0.0f;
    float parry_timer = 0.0f;
    float parry_cooldown = 0.0f;
    float hitstop_timer = 0.0f;
    bool on_climbable = false;

    std::vector<SlashArc> slashes;

    void load_biome(WuxiaBiome next_biome) {
        if (!ctx) return;
        current_biome = next_biome;
        slashes.clear();

        // Destroy all non-player world entities
        for (auto [ent] : ctx->registry.view<Transform>().each()) {
            if (ent != player) ctx->registry.destroy(ent);
        }

        // Reset player to start of stage
        auto& ptr = ctx->registry.get<Transform>(player);
        auto& prb = ctx->registry.get<RigidBody>(player);
        ptr.x = 0.0f;
        ptr.y = 150.0f;
        prb.vx = prb.vy = 0.0f;

        wuxia_levels::build_biome_parallax(ctx->parallax, ctx->display, current_biome);
        wuxia_levels::generate_level(ctx->registry, current_biome, stage_cycle);
        ctx->audio_collections.activate(wuxia_levels::biome_audio_collection(current_biome), ctx->audio, true);
        ctx->cam.set_target(120.0f, 80.0f, true);

        // Trigger brutalist triangle wipe reveal
        if (auto* tri = render_fx::find_pass(ctx->pipeline, "pp_triangulate")) {
            tri->enabled = true;
            ctx->shader_panel.transition.start_in(0.45f);
        }
    }

    void trigger_slash(entt::registry& reg) {
        if (!reg.valid(player) || attack_cooldown > 0.0f) return;

        auto& ptr = reg.get<Transform>(player);
        auto& prb = reg.get<RigidBody>(player);

        combo_step = (combo_step % 3) + 1;
        combo_reset_timer = 0.85f;
        attack_cooldown = (combo_step == 3) ? 0.32f : 0.17f;

        float lunge = (combo_step == 3) ? 450.0f : 270.0f;
        prb.vx = facing * lunge;
        if (!prb.grounded && combo_step == 2) prb.vy = -140.0f;

        float reach = ((combo_step == 3) ? 68.0f : 52.0f) * (has_iron_palm ? 1.45f : 1.0f);
        float sx = ptr.x + facing * 34.0f;
        float sy = ptr.y - 4.0f;

        slashes.push_back(SlashArc{ sx, sy, facing, reach, 0.14f, combo_step });
        anim::play(reg.get<Animator>(player), AnimState::Attack, 0.18f);

        particles::spawn_burst(reg, sx, sy, {
            .count = (combo_step == 3) ? 14 : 6,
            .min_speed = 110.0f, .max_speed = 320.0f,
            .lifetime = 0.26f, .gravity_scale = 0.1f,
            .shape = VisualKind::Polygon, .sides = 3
        });

        int damage = ((combo_step == 3) ? 2 : 1) + (has_iron_palm ? 1 : 0);
        bool landed = false;

        for (auto [ent, etr, erb, enemy] : reg.view<Transform, RigidBody, EnemyArchetype>().each()) {
            if (enemy.hurt_cooldown > 0.0f) continue;
            float dx = etr.x - ptr.x;
            float dy = std::abs(etr.y - ptr.y);

            if (dx * facing >= -14.0f && std::abs(dx) <= (reach + 26.0f) && dy <= 48.0f) {
                enemy.hp -= damage;
                enemy.hurt_cooldown = 0.14f;
                enemy.telegraph_timer = 0.0f;
                enemy.attacking = false;

                erb.vx = facing * ((combo_step == 3) ? 540.0f : 250.0f);
                erb.vy = (combo_step == 3) ? -250.0f : -110.0f;
                erb.grounded = false;

                ++combo_hits;
                score += 120 * combo_step * std::max(1, combo_hits);
                landed = true;

                anim::play(reg.get<Animator>(ent), AnimState::Hit, 0.22f);
                particles::spawn_burst(reg, etr.x, etr.y, { .count = 10, .lifetime = 0.30f });
            }
        }

        if (landed && ctx) {
            hitstop_timer = (combo_step == 3) ? 0.042f : 0.020f;
            ctx->cam.add_trauma((combo_step == 3) ? 0.28f : 0.12f);
            if (combo_step == 3) {
                render_fx::set_param(ctx->pipeline, "glitch", "uIntensity", 0.38f);
                render_fx::set_param(ctx->pipeline, "glitch", "uGlitch", 0.38f);
            }
        }
    }

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(player)) return;
        entt::entity other = (ev.a == player) ? ev.b : ((ev.b == player) ? ev.a : entt::null);
        if (other == entt::null) return;

        if (auto* enemy = ctx->registry.try_get<EnemyArchetype>(other); enemy && enemy->attacking) {
            auto& ptr = ctx->registry.get<Transform>(player);
            auto& prb = ctx->registry.get<RigidBody>(player);
            auto& etr = ctx->registry.get<Transform>(other);
            auto& erb = ctx->registry.get<RigidBody>(other);
            float push_dir = (etr.x >= ptr.x) ? 1.0f : -1.0f;

            if (parry_timer > 0.0f) {
                enemy->attacking = false;
                enemy->hp -= 2;
                enemy->hurt_cooldown = 0.25f;
                erb.vx = push_dir * 640.0f;
                erb.vy = -260.0f;
                parry_cooldown = 0.0f;
                hitstop_timer = 0.05f;
                score += 400;
                ctx->cam.add_trauma(0.35f);
                render_fx::set_param(ctx->pipeline, "flash", "uIntensity", 0.75f);
            } else {
                enemy->attacking = false;
                player_hp = std::max(0, player_hp - 12);
                combo_hits = 0;
                prb.vx = -push_dir * 320.0f;
                prb.vy = -170.0f;
                ctx->cam.add_trauma(0.26f);
                anim::play(ctx->registry.get<Animator>(player), AnimState::Hit, 0.25f);
            }
        }
    }
};

int main() {
    WuxiaRealmState game;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            game.ctx = &ctx;
            ctx.ui.theme.load_font_pack(ctx.assets, FontPack::BrutalistPixel);
            ctx.ui.font = ctx.ui.theme.font(FontRole::Body);

            game.player = ctx.registry.create();
            ctx.registry.emplace<PlayerTag>(game.player);
            ctx.registry.emplace<Transform>(game.player, 0.0f, 150.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(game.player, 0.0f, 0.0f, 1.0f, 0.05f, 0.10f, 0.90f, 1.15f, false);
            ctx.registry.emplace<Collider>(game.player, ShapeKind::Box, 0.0f, 14.0f, 22.0f, 0.0f, 0.0f, false, false);
            ctx.registry.emplace<ShapeRender>(game.player, VisualKind::Box, FillStyle::Paper, 0.0f, 14.0f, 22.0f, 0.0f, 0.0f, 3, 2.5f, true);
            ctx.registry.emplace<Animator>(game.player);

            game.load_biome(WuxiaBiome::UrbanRooftops);
            ctx.dispatcher.sink<CollisionEvent>().connect<&WuxiaRealmState::on_collision>(game);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            if (auto* fl = render_fx::find_pass(ctx.pipeline, "flash"); fl && !fl->params.empty()) {
                fl->params[0].value = std::max(0.0f, fl->params[0].value - dt * 2.8f);
            }

            if (game.hitstop_timer > 0.0f) {
                game.hitstop_timer = std::max(0.0f, game.hitstop_timer - dt);
                return;
            }

            auto& ptr  = ctx.registry.get<Transform>(game.player);
            auto& prb  = ctx.registry.get<RigidBody>(game.player);
            auto& pvis = ctx.registry.get<ShapeRender>(game.player);

            // Respawn if fallen off abyss or HP depleted
            if (ptr.y > 540.0f || game.player_hp <= 0) {
                game.player_hp = 100;
                game.combo_hits = 0;
                game.load_biome(game.current_biome);
                return;
            }

            game.attack_cooldown   = std::max(0.0f, game.attack_cooldown - dt);
            game.parry_timer       = std::max(0.0f, game.parry_timer - dt);
            game.parry_cooldown    = std::max(0.0f, game.parry_cooldown - dt);
            game.combo_reset_timer = std::max(0.0f, game.combo_reset_timer - dt);
            if (game.combo_reset_timer <= 0.0f) game.combo_step = 0;

            if (prb.grounded) game.used_double_jump = false;

            // 1. Check Ladder / Bamboo / Rock-Face Climbing Overlap
            game.on_climbable = false;
            float active_climb_speed = 260.0f;
            for (auto [ent, ctr, cl] : ctx.registry.view<Transform, Climbable>().each()) {
                if (std::abs(ptr.x - ctr.x) <= (cl.half_w + 14.0f) &&
                    std::abs(ptr.y - ctr.y) <= (cl.half_h + 18.0f)) {
                    game.on_climbable = true;
                    active_climb_speed = cl.climb_speed;
                    break;
                }
            }

            if (game.on_climbable && std::abs(ctx.input.move_y) > 0.1f) {
                prb.gravity_scale = 0.0f;
                prb.vy = ctx.input.move_y * active_climb_speed;
                game.used_double_jump = false;
            } else {
                prb.gravity_scale = 1.15f;
            }

            // 2. Horizontal Running & Parkour Jump / Double-Jump
            float run_speed = game.has_wind_step ? 490.0f : 370.0f;
            if (std::abs(ctx.input.move_x) > 0.1f && game.attack_cooldown <= 0.05f) {
                game.facing = (ctx.input.move_x > 0.0f) ? 1.0f : -1.0f;
            }
            if (game.attack_cooldown <= 0.04f) {
                prb.vx += (ctx.input.move_x * run_speed - prb.vx) * std::clamp(15.0f * dt, 0.0f, 1.0f);
            }

            if (ctx.input.is_pressed(GameAction::Jump)) {
                if (prb.grounded || game.on_climbable) {
                    prb.vy = -575.0f;
                    prb.grounded = false;
                    prb.gravity_scale = 1.15f;
                    anim::play(ctx.registry.get<Animator>(game.player), AnimState::JumpUp, 0.30f);
                } else if (game.has_double_jump && !game.used_double_jump) {
                    game.used_double_jump = true;
                    prb.vy = -540.0f;
                    particles::spawn_burst(ctx.registry, ptr.x, ptr.y + 18.0f, { .count = 10, .lifetime = 0.28f });
                    anim::play(ctx.registry.get<Animator>(game.player), AnimState::JumpUp, 0.28f);
                }
            }

            // 3. Parry & 3-Hit Combo Slash
            if (ctx.input.is_pressed(GameAction::ActionSecondary) && game.parry_cooldown <= 0.0f) {
                game.parry_timer = 0.22f;
                game.parry_cooldown = 0.55f;
                prb.vx *= 0.25f;
            }
            pvis.style = (game.parry_timer > 0.0f) ? FillStyle::Inverted : FillStyle::Paper;

            bool click_attack = ctx.input.pointer_clicked && (ctx.input.pointer_x > 340.0f || ctx.input.pointer_y > 280.0f);
            if (ctx.input.is_pressed(GameAction::ActionPrimary) || click_attack) {
                game.trigger_slash(ctx.registry);
            }

            // 4. Collectables & Power-ups Pickup
            for (auto [ent, itr, item] : ctx.registry.view<Transform, CollectibleItem>().each()) {
                if (std::hypot(ptr.x - itr.x, ptr.y - itr.y) <= (item.radius + 22.0f)) {
                    game.score += item.value;
                    if (item.kind == PowerupKind::ChiOrb)                   game.player_hp = std::min(100, game.player_hp + 12);
                    else if (item.kind == PowerupKind::QinggongDoubleJump)  game.has_double_jump = true;
                    else if (item.kind == PowerupKind::IronPalmSlash)       game.has_iron_palm = true;
                    else if (item.kind == PowerupKind::WindStepSpeed)       game.has_wind_step = true;

                    particles::spawn_burst(ctx.registry, itr.x, itr.y, { .count = 12, .lifetime = 0.35f });
                    ctx.registry.destroy(ent);
                }
            }

            // 5. Biome Conquest Shrine Gate Check -> Advance to Next Biome!
            for (auto [ent, gtr, gate] : ctx.registry.view<Transform, BiomeGoalGate>().each()) {
                if (std::abs(ptr.x - gtr.x) <= (gate.half_w + 18.0f) &&
                    std::abs(ptr.y - gtr.y) <= (gate.half_h + 24.0f)) {
                    game.score += 1500;
                    int next = (static_cast<int>(game.current_biome) + 1) % 3;
                    if (next == 0) ++game.stage_cycle;
                    game.load_biome(static_cast<WuxiaBiome>(next));
                    return;
                }
            }

            // 6. Monster AI (Ground Fighters + High-Altitude Swooping Mountain Birds)
            for (auto [ent, etr, erb, shake, vis, enemy] :
                 ctx.registry.view<Transform, RigidBody, TelegraphShake, ShapeRender, EnemyArchetype>().each()) {
                enemy.hurt_cooldown = std::max(0.0f, enemy.hurt_cooldown - dt);
                if (enemy.hp <= 0) {
                    particles::spawn_burst(ctx.registry, etr.x, etr.y, { .count = 16, .lifetime = 0.42f });
                    ctx.registry.destroy(ent);
                    continue;
                }

                float dx = ptr.x - etr.x;
                float dy = ptr.y - etr.y;
                float dir = (dx >= 0.0f) ? 1.0f : -1.0f;

                if (enemy.telegraph_timer > 0.0f) {
                    enemy.telegraph_timer -= dt;
                    shake.active = true;
                    vis.style = FillStyle::Inverted;
                    if (enemy.telegraph_timer <= 0.0f) {
                        shake.active = false;
                        enemy.attacking = true;
                        enemy.ai_timer = 0.42f;
                        if (enemy.is_flying) {
                            float dist = std::max(1.0f, std::hypot(dx, dy));
                            erb.vx = (dx / dist) * 520.0f;
                            erb.vy = (dy / dist) * 520.0f;
                        } else {
                            erb.vx = dir * 500.0f;
                            erb.vy = -120.0f;
                            erb.grounded = false;
                        }
                    }
                } else {
                    shake.active = false;
                    vis.style = (enemy.is_flying || enemy.attacking) ? FillStyle::Inverted : FillStyle::Wireframe;
                    enemy.ai_timer -= dt;

                    if (enemy.attacking) {
                        if (enemy.ai_timer <= 0.0f) enemy.attacking = false;
                    } else if (std::hypot(dx, dy) < 220.0f && enemy.ai_timer <= 0.0f) {
                        enemy.telegraph_timer = 0.34f;
                        enemy.ai_timer = 1.35f;
                    } else if (enemy.is_flying) {
                        // Soar & hover near home altitude
                        erb.vx += (std::sin(ctx.total_time * 1.8f + enemy.home_y) * 180.0f - erb.vx) * 4.0f * dt;
                        erb.vy += ((enemy.home_y - etr.y) * 3.0f - erb.vy) * 4.0f * dt;
                    } else if (std::abs(dx) < 420.0f) {
                        erb.vx += (dir * 200.0f - erb.vx) * std::clamp(8.0f * dt, 0.0f, 1.0f);
                    }
                }
            }

            // Update Slash Arcs & Shared Engine Systems
            for (size_t i = 0; i < game.slashes.size(); ) {
                game.slashes[i].life -= dt;
                if (game.slashes[i].life <= 0.0f) game.slashes.erase(game.slashes.begin() + i);
                else ++i;
            }

            world_behaviors::update(ctx.registry, dt);
            world_gameplay::update_telegraphs(ctx.registry, dt);
            world_gfx::update_audio_pulses(ctx.registry, ctx.audio.smooth_bass, ctx.audio.smooth_peak, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt);
            anim::update(ctx.registry, ctx.dispatcher, dt);

            // 2D Side-and-Up Camera Tracking
            ctx.cam.set_target(ptr.x + game.facing * 90.0f, ptr.y - 45.0f);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;

            // Draw Ladder Rungs / Rock Handholds on Climbables
            for (auto [ent, ctr, cl] : ctx.registry.view<Transform, Climbable>().each()) {
                for (float y = ctr.y - cl.half_h + 12.0f; y < ctr.y + cl.half_h; y += 22.0f) {
                    al_draw_line(ctr.x - cl.half_w, y, ctr.x + cl.half_w, y, t.bg, 2.0f);
                }
            }

            world_gfx::render_all(ctx.registry, t);

            // Player Scarf, Parry Aura & Slash Arcs
            const auto& ptr = ctx.registry.get<Transform>(game.player);
            al_draw_line(ptr.x, ptr.y - 10.0f, ptr.x - game.facing * 24.0f, ptr.y - 4.0f + std::sin(ctx.total_time * 12.0f) * 4.0f, t.bg, 3.0f);
            if (game.parry_timer > 0.0f) al_draw_circle(ptr.x, ptr.y, 34.0f, t.bg, 2.5f);

            for (const auto& s : game.slashes) {
                float start_a = (s.dir > 0.0f) ? -1.1f : (3.14159f - 1.1f);
                al_draw_arc(s.x - s.dir * 18.0f, s.y, s.radius, start_a, 2.2f, t.bg, (s.combo_step == 3) ? 6.0f : 3.5f);
            }
        },

        .on_draw_ui = [&](EngineContext& ctx) {
            float panel_h = ctx.ui.panel_collapsed ? 56.0f : 235.0f;
            ctx.ui.begin_box(LayoutDir::VBox, {16, 16, 320, panel_h});

            if (ctx.ui.button(ctx.ui.panel_collapsed ? "[+] WUXIA REALMS" : "[-] WUXIA REALMS", 40.0f, FontRole::Title)) {
                ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
            }
            if (!ctx.ui.panel_collapsed) {
                if (ctx.ui.button(wuxia_levels::biome_name(game.current_biome), 30.0f, FontRole::Mono)) {
                    int next = (static_cast<int>(game.current_biome) + 1) % 3;
                    game.load_biome(static_cast<WuxiaBiome>(next));
                }
                ctx.ui.button(str_fmt("HP:%03d%% | ALT:%03.0fm | %05d",
                              game.player_hp, std::max(0.0f, (200.0f - ctx.registry.get<Transform>(game.player).y) * 0.1f), game.score), 30.0f, FontRole::Mono);
                ctx.ui.button(str_fmt("SKILLS: %s %s %s",
                              game.has_double_jump ? "[2xJUMP]" : "[--]",
                              game.has_iron_palm   ? "[PALM]"   : "[--]",
                              game.has_wind_step   ? "[WIND]"   : "[--]"), 28.0f, FontRole::Mono);
            }
            ctx.ui.end_box();
        }
    });
    return 0;
}
