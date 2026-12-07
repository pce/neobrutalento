// @tag: PHASE 20 // ACTION
// @title: WUSLASH
// @desc: Fast-paced kung-fu combat with combo system, parry mechanics and particle FX.

#include "core/app.hpp"
#include "core/str_fmt.hpp"
#include "ui/elements/button.hpp"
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

struct EnemyFighter {
    int hp = 3;
    int max_hp = 3;
    float ai_timer = 0.8f;
    float telegraph_timer = 0.0f;
    float hurt_cooldown = 0.0f;
    bool attacking = false;
};

struct SlashArc {
    float x = 0.0f, y = 0.0f;
    float dir = 1.0f;
    float radius = 56.0f;
    float life = 0.14f;
    int combo_step = 1;
};

struct WuxiaCombatState {
    static constexpr float ARENA_HALF_W = 560.0f;
    static constexpr float FLOOR_Y      = 190.0f;

    EngineContext* ctx = nullptr;
    entt::entity player = entt::null;

    // Player Combat State
    float facing = 1.0f;
    int combo_step = 0;          // 0 = ready, 1..3 = active chain
    float combo_reset_timer = 0.0f;
    float attack_cooldown = 0.0f;
    float parry_timer = 0.0f;    // > 0 means active deflect stance
    float parry_cooldown = 0.0f;
    float hitstop_timer = 0.0f;  // Crisp impact freeze frames
    int player_hp = 100;
    int score = 0;
    int wave = 1;
    int combo_hits = 0;

    std::vector<SlashArc> slashes;
    std::mt19937 rng{902};

    void spawn_enemy(entt::registry& reg, float x, int hp_val) {
        auto e = reg.create();
        reg.emplace<Transform>(e, x, FLOOR_Y - 22.0f, 0.0f);
        reg.emplace<RigidBody>(e, 0.0f, 0.0f, 1.0f, 0.1f, 0.12f, 0.90f, 1.0f, false);
        reg.emplace<Collider>(e, ShapeKind::Box, 0.0f, 15.0f, 22.0f, 0.0f, 0.0f, false, false);
        reg.emplace<ShapeRender>(e, VisualKind::Box, FillStyle::Wireframe, 0.0f, 15.0f, 22.0f, 0.0f, 0.0f, 3, 2.5f, true);
        reg.emplace<TelegraphShake>(e, 4.0f, 55.0f, 0.0f, false);
        reg.emplace<EnemyFighter>(e, hp_val, hp_val, 0.9f, 0.0f, 0.0f, false);
        reg.emplace<Animator>(e);
    }

    void spawn_wave(entt::registry& reg) {
        int count = std::min(6, 1 + wave);
        int hp_val = 2 + (wave / 2);
        std::uniform_real_distribution<float> side_dist(240.0f, ARENA_HALF_W - 60.0f);
        for (int i = 0; i < count; ++i) {
            float sign = (i % 2 == 0) ? 1.0f : -1.0f;
            spawn_enemy(reg, sign * side_dist(rng), hp_val);
        }
    }

    void trigger_slash(entt::registry& reg) {
        if (!reg.valid(player) || attack_cooldown > 0.0f) return;

        auto& ptr = reg.get<Transform>(player);
        auto& prb = reg.get<RigidBody>(player);

        combo_step = (combo_step % 3) + 1;
        combo_reset_timer = 0.85f;
        attack_cooldown = (combo_step == 3) ? 0.34f : 0.18f;

        // Forward martial-arts lunge
        float lunge = (combo_step == 3) ? 460.0f : 280.0f;
        prb.vx = facing * lunge;
        if (!prb.grounded && combo_step == 2) prb.vy = -140.0f; // Mid-air juggle float

        float reach = (combo_step == 3) ? 68.0f : 52.0f;
        float sx = ptr.x + facing * 34.0f;
        float sy = ptr.y - 4.0f;

        slashes.push_back(SlashArc{ sx, sy, facing, reach, 0.14f, combo_step });
        anim::play(reg.get<Animator>(player), AnimState::Attack, 0.18f);

        particles::spawn_burst(reg, sx, sy, {
            .count = (combo_step == 3) ? 14 : 6,
            .min_speed = 110.0f,
            .max_speed = 320.0f,
            .lifetime = 0.26f,
            .gravity_scale = 0.1f,
            .shape = VisualKind::Polygon,
            .sides = 3
        });

        // Hit-check against all EnemyFighters in slash arc
        int damage = (combo_step == 3) ? 2 : 1;
        bool landed_hit = false;

        for (auto [ent, etr, erb, enemy] : reg.view<Transform, RigidBody, EnemyFighter>().each()) {
            if (enemy.hurt_cooldown > 0.0f) continue;
            float dx = etr.x - ptr.x;
            float dy = std::abs(etr.y - ptr.y);

            if (dx * facing >= -12.0f && std::abs(dx) <= (reach + 24.0f) && dy <= 44.0f) {
                enemy.hp -= damage;
                enemy.hurt_cooldown = 0.14f;
                enemy.telegraph_timer = 0.0f;
                enemy.attacking = false;

                erb.vx = facing * ((combo_step == 3) ? 560.0f : 260.0f);
                erb.vy = (combo_step == 3) ? -260.0f : -120.0f;
                erb.grounded = false;

                ++combo_hits;
                score += 100 * combo_step * std::max(1, combo_hits);
                landed_hit = true;

                anim::play(reg.get<Animator>(ent), AnimState::Hit, 0.22f);
                particles::spawn_burst(reg, etr.x, etr.y, {
                    .count = (combo_step == 3) ? 16 : 8,
                    .lifetime = 0.32f,
                    .gravity_scale = 0.25f
                });
            }
        }

        if (landed_hit && ctx) {
            hitstop_timer = (combo_step == 3) ? 0.045f : 0.022f;
            ctx->cam.add_trauma((combo_step == 3) ? 0.30f : 0.12f);
            if (combo_step == 3) {
                render_fx::set_param(ctx->pipeline, "glitch", "uIntensity", 0.40f);
                render_fx::set_param(ctx->pipeline, "glitch", "uGlitch", 0.40f);
            }
        }
    }

    void on_collision(CollisionEvent& ev) {
        if (!ctx || !ctx->registry.valid(player)) return;
        entt::entity other = (ev.a == player) ? ev.b : ((ev.b == player) ? ev.a : entt::null);
        if (other == entt::null) return;

        if (auto* enemy = ctx->registry.try_get<EnemyFighter>(other); enemy && enemy->attacking) {
            auto& ptr = ctx->registry.get<Transform>(player);
            auto& prb = ctx->registry.get<RigidBody>(player);
            auto& etr = ctx->registry.get<Transform>(other);
            auto& erb = ctx->registry.get<RigidBody>(other);
            float push_dir = (etr.x >= ptr.x) ? 1.0f : -1.0f;

            if (parry_timer > 0.0f) {
                // Successful Kung-Fu Parry! Reflect knockback + stun + flash
                enemy->attacking = false;
                enemy->hp -= 1;
                enemy->hurt_cooldown = 0.25f;
                erb.vx = push_dir * 640.0f;
                erb.vy = -280.0f;
                erb.grounded = false;

                parry_cooldown = 0.0f; // Instant parry reset on deflect!
                hitstop_timer = 0.055f;
                score += 350;
                ctx->cam.add_trauma(0.36f);
                render_fx::set_param(ctx->pipeline, "flash", "uIntensity", 0.75f);
                particles::spawn_burst(ctx->registry, (ptr.x + etr.x) * 0.5f, ptr.y, {
                    .count = 20, .min_speed = 160.0f, .max_speed = 420.0f,
                    .lifetime = 0.38f, .gravity_scale = 0.0f, .shape = VisualKind::Polygon, .sides = 4
                });
            } else {
                // Player takes hit
                enemy->attacking = false;
                player_hp = std::max(0, player_hp - 12);
                combo_hits = 0;
                prb.vx = -push_dir * 340.0f;
                prb.vy = -180.0f;
                ctx->cam.add_trauma(0.28f);
                anim::play(ctx->registry.get<Animator>(player), AnimState::Hit, 0.25f);
            }
        }
    }
};

int main() {
    WuxiaCombatState game;

    run_game_app({
        .on_init = [&](EngineContext& ctx) {
            game.ctx = &ctx;
            ctx.ui.theme.load_font_pack(ctx.assets, FontPack::BrutalistPixel);
            ctx.ui.font = ctx.ui.theme.font(FontRole::Body);

            // 1. Minimalist Ink-Wash Dojo Parallax
            auto make_dojo_layer = [](int w, int h, int spacing, float pillar_w, ALLEGRO_COLOR col) {
                ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
                al_set_target_bitmap(bmp);
                al_clear_to_color(al_map_rgba(0, 0, 0, 0));
                for (int x = 0; x < w; x += spacing) {
                    al_draw_filled_rectangle(x, 0, x + pillar_w, h, col);
                }
                al_draw_line(0, h * 0.35f, w, h * 0.35f, col, 2.0f);
                al_set_target_backbuffer(al_get_current_display());
                return bmp;
            };
            ctx.parallax.add_layer({ "dojo_far",  make_dojo_layer(512, 512, 256, 12.0f, al_map_rgba(244, 244, 240, 28)), 0.20f, 0.0f, 0.0f, 0.0f, 0.0f, true, false });
            ctx.parallax.add_layer({ "dojo_near", make_dojo_layer(512, 512, 512, 24.0f, al_map_rgba(244, 244, 240, 55)), 0.55f, 0.0f, 1.0f, 0.0f, 0.0f, true, false });

            // 2. Dojo Floor & Arena Walls
            auto spawn_static = [&](float x, float y, float hw, float hh) {
                auto e = ctx.registry.create();
                ctx.registry.emplace<Transform>(e, x, y, 0.0f);
                ctx.registry.emplace<Collider>(e, ShapeKind::Box, 0.0f, hw, hh, 0.0f, 0.0f, false, true);
                ctx.registry.emplace<ShapeRender>(e, VisualKind::Box, FillStyle::Paper, 0.0f, hw, hh, 0.0f, 0.0f, 3, 2.0f, true);
            };
            spawn_static(0.0f, WuxiaCombatState::FLOOR_Y + 14.0f, WuxiaCombatState::ARENA_HALF_W + 40.0f, 14.0f);
            spawn_static(-WuxiaCombatState::ARENA_HALF_W - 14.0f, 0.0f, 14.0f, 260.0f);
            spawn_static( WuxiaCombatState::ARENA_HALF_W + 14.0f, 0.0f, 14.0f, 260.0f);

            // 3. Spawn Martial Artist Player
            game.player = ctx.registry.create();
            ctx.registry.emplace<PlayerTag>(game.player);
            ctx.registry.emplace<Transform>(game.player, 0.0f, WuxiaCombatState::FLOOR_Y - 24.0f, 0.0f);
            ctx.registry.emplace<RigidBody>(game.player, 0.0f, 0.0f, 1.0f, 0.05f, 0.10f, 0.90f, 1.15f, false);
            ctx.registry.emplace<Collider>(game.player, ShapeKind::Box, 0.0f, 14.0f, 22.0f, 0.0f, 0.0f, false, false);
            ctx.registry.emplace<ShapeRender>(game.player, VisualKind::Box, FillStyle::Paper, 0.0f, 14.0f, 22.0f, 0.0f, 0.0f, 3, 2.5f, true);
            ctx.registry.emplace<Animator>(game.player);

            game.spawn_wave(ctx.registry);
            ctx.dispatcher.sink<CollisionEvent>().connect<&WuxiaCombatState::on_collision>(game);
        },

        .on_update = [&](EngineContext& ctx, float dt) {
            // Decay post-FX flash
            if (auto* fl = render_fx::find_pass(ctx.pipeline, "flash"); fl && !fl->params.empty()) {
                fl->params[0].value = std::max(0.0f, fl->params[0].value - dt * 2.8f);
            }

            // Hitstop freeze frames for crisp martial-arts impact feel
            if (game.hitstop_timer > 0.0f) {
                game.hitstop_timer = std::max(0.0f, game.hitstop_timer - dt);
                return;
            }

            // Reset player if defeated
            if (game.player_hp <= 0) {
                game.player_hp = 100;
                game.score = 0;
                game.wave = 1;
                game.combo_hits = 0;
                for (auto [ent, ef] : ctx.registry.view<EnemyFighter>().each()) ctx.registry.destroy(ent);
                game.spawn_wave(ctx.registry);
            }

            auto& ptr = ctx.registry.get<Transform>(game.player);
            auto& prb = ctx.registry.get<RigidBody>(game.player);
            auto& pvis = ctx.registry.get<ShapeRender>(game.player);

            game.attack_cooldown   = std::max(0.0f, game.attack_cooldown - dt);
            game.parry_timer       = std::max(0.0f, game.parry_timer - dt);
            game.parry_cooldown    = std::max(0.0f, game.parry_cooldown - dt);
            game.combo_reset_timer = std::max(0.0f, game.combo_reset_timer - dt);
            if (game.combo_reset_timer <= 0.0f) game.combo_step = 0;

            // Player Movement & Facing
            if (std::abs(ctx.input.move_x) > 0.1f && game.attack_cooldown <= 0.05f) {
                game.facing = (ctx.input.move_x > 0.0f) ? 1.0f : -1.0f;
            }
            if (game.attack_cooldown <= 0.04f) {
                float target_vx = ctx.input.move_x * 380.0f;
                prb.vx += (target_vx - prb.vx) * std::clamp(16.0f * dt, 0.0f, 1.0f);
            }

            // Jump & Wuxia Light-Foot Dash
            if (ctx.input.is_pressed(GameAction::Jump) && prb.grounded) {
                prb.vy = -560.0f;
                prb.grounded = false;
                anim::play(ctx.registry.get<Animator>(game.player), AnimState::JumpUp, 0.30f);
            }

            // Parry Stance (ActionSecondary: K / Right-Shift / Gamepad X)
            if (ctx.input.is_pressed(GameAction::ActionSecondary) && game.parry_cooldown <= 0.0f) {
                game.parry_timer = 0.22f;
                game.parry_cooldown = 0.55f;
                prb.vx *= 0.25f;
            }
            pvis.style = (game.parry_timer > 0.0f) ? FillStyle::Inverted : FillStyle::Paper;

            // 3-Hit Kung-Fu Combo Slash (ActionPrimary: J / Enter / Pointer Click)
            bool click_attack = ctx.input.pointer_clicked && (ctx.input.pointer_x > 330.0f || ctx.input.pointer_y > 260.0f);
            if (ctx.input.is_pressed(GameAction::ActionPrimary) || click_attack) {
                game.trigger_slash(ctx.registry);
            }

            // Update Slash Arcs
            for (size_t i = 0; i < game.slashes.size(); ) {
                game.slashes[i].life -= dt;
                if (game.slashes[i].life <= 0.0f) game.slashes.erase(game.slashes.begin() + i);
                else ++i;
            }

            // Update Enemy AI Fighters & Telegraph Attacks
            for (auto [ent, etr, erb, shake, vis, enemy] :
                 ctx.registry.view<Transform, RigidBody, TelegraphShake, ShapeRender, EnemyFighter>().each()) {
                enemy.hurt_cooldown = std::max(0.0f, enemy.hurt_cooldown - dt);

                if (enemy.hp <= 0) {
                    particles::spawn_burst(ctx.registry, etr.x, etr.y, { .count = 18, .lifetime = 0.45f });
                    ctx.registry.destroy(ent);
                    continue;
                }

                float dx = ptr.x - etr.x;
                float dir = (dx >= 0.0f) ? 1.0f : -1.0f;

                if (enemy.telegraph_timer > 0.0f) {
                    enemy.telegraph_timer -= dt;
                    shake.active = true;
                    vis.style = FillStyle::Inverted;
                    if (enemy.telegraph_timer <= 0.0f) {
                        shake.active = false;
                        enemy.attacking = true;
                        enemy.ai_timer = 0.35f;
                        erb.vx = dir * 520.0f;
                        erb.vy = -120.0f;
                        erb.grounded = false;
                    }
                } else {
                    shake.active = false;
                    vis.style = enemy.attacking ? FillStyle::Inverted : FillStyle::Wireframe;
                    enemy.ai_timer -= dt;

                    if (enemy.attacking) {
                        if (enemy.ai_timer <= 0.0f) enemy.attacking = false;
                    } else if (std::abs(dx) < 155.0f && enemy.ai_timer <= 0.0f) {
                        enemy.telegraph_timer = 0.32f; // Telegraph lunge so player can parry!
                        enemy.ai_timer = 1.25f;
                    } else {
                        erb.vx += (dir * 210.0f - erb.vx) * std::clamp(8.0f * dt, 0.0f, 1.0f);
                    }
                }
            }

            // Next Wave when all EnemyFighters are defeated
            if (ctx.registry.view<EnemyFighter>().empty()) {
                ++game.wave;
                game.player_hp = std::min(100, game.player_hp + 20);
                game.spawn_wave(ctx.registry);
            }

            world_behaviors::update(ctx.registry, dt);
            world_gameplay::update_telegraphs(ctx.registry, dt);
            physics::step(ctx.registry, ctx.dispatcher, dt);
            anim::update(ctx.registry, ctx.dispatcher, dt);

            ctx.cam.set_target(ptr.x * 0.45f, 20.0f);
        },

        .on_draw_world = [&](EngineContext& ctx) {
            const auto& t = ctx.ui.theme;
            world_gfx::render_all(ctx.registry, t);

            // Render Player Scarf / Facing Indicator & Parry Aura
            const auto& ptr = ctx.registry.get<Transform>(game.player);
            al_draw_line(ptr.x, ptr.y - 10.0f, ptr.x - game.facing * 24.0f, ptr.y - 4.0f + std::sin(ctx.total_time * 12.0f) * 4.0f, t.bg, 3.0f);

            if (game.parry_timer > 0.0f) {
                al_draw_circle(ptr.x, ptr.y, 34.0f, t.bg, 2.5f);
            }

            // Render Crescent Kung-Fu Slash Arcs
            for (const auto& s : game.slashes) {
                float start_a = (s.dir > 0.0f) ? -1.1f : (3.14159f - 1.1f);
                float sweep_a = 2.2f;
                float thick = (s.combo_step == 3) ? 6.0f : 3.5f;
                al_draw_arc(s.x - s.dir * 18.0f, s.y, s.radius, start_a, sweep_a, t.bg, thick);
            }
        },

	.on_draw_ui = [&](EngineContext& ctx) {
	    float panel_h = ctx.ui.panel_collapsed ? 56.0f : 235.0f;
	    ui::begin_box(ctx.ui, ui::LayoutDir::VBox, { 16, 16, 320, panel_h });

	    if (ui::button(ctx.ui, ctx.ui.panel_collapsed ? "[+] WUXIA REALMS" : "[-] WUXIA REALMS", 40.0f, FontRole::Title)) {
		ctx.ui.panel_collapsed = !ctx.ui.panel_collapsed;
	    }
	    if (!ctx.ui.panel_collapsed) {
		if (ui::button(ctx.ui, wuxia_levels::biome_name(game.current_biome), 30.0f, FontRole::Mono)) {
		    int next = (static_cast<int>(game.current_biome) + 1) % 3;
		    game.load_biome(static_cast<WuxiaBiome>(next));
		}
		ui::button(ctx.ui, str_fmt("HP:%03d%% | ALT:%03.0fm | %05d",
			      game.player_hp, std::max(0.0f, (200.0f - ctx.registry.get<Transform>(game.player).y) * 0.1f), game.score), 30.0f, FontRole::Mono, false);
		ui::button(ctx.ui, str_fmt("SKILLS: %s %s %s",
			      game.has_double_jump ? "[2xJUMP]" : "[--]",
			      game.has_iron_palm   ? "[PALM]"   : "[--]",
			      game.has_wind_step   ? "[WIND]"   : "[--]"), 28.0f, FontRole::Mono, false);
	    }
	    ui::end_box(ctx.ui);
	}

       
    });
    return 0;
}



