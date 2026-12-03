#pragma once
#include <entt/entt.hpp>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <vector>
#include <string>
#include <random>
#include <cmath>
#include <algorithm>

#include "world/components.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"
#include "world/gameplay.hpp"
#include "gfx/parallax.hpp"
#include "gfx/animation.hpp"

enum class WuxiaBiome : uint8_t {
    UrbanRooftops = 0, // Parkour roofs, ladders, rooftop trees, neon sign platforms
    BambooForest,      // Tall swaying bamboo ladders, elastic canopy branches, pagoda platforms
    DesertMountain     // Death Valley mesas, climbable rock faces, high-altitude giant birds & riders
};

enum class PowerupKind : uint8_t {
    ChiOrb = 0,        // Score + heals +10 HP
    QinggongDoubleJump,// Grants mid-air double jump + higher leap
    IronPalmSlash,     // Doubles slash reach & +1 damage
    WindStepSpeed      // +35% movement speed & longer air dash
};

struct Climbable {
    float half_w = 14.0f;
    float half_h = 90.0f;
    float climb_speed = 260.0f;
};

struct CollectibleItem {
    PowerupKind kind = PowerupKind::ChiOrb;
    float radius = 12.0f;
    int value = 250;
};

struct BiomeGoalGate {
    float half_w = 28.0f;
    float half_h = 46.0f;
};

struct EnemyArchetype {
    int hp = 3;
    int max_hp = 3;
    float ai_timer = 0.8f;
    float telegraph_timer = 0.0f;
    float hurt_cooldown = 0.0f;
    bool attacking = false;
    bool is_flying = false; // Giant Mountain Birds / Flying Assassins patrol & swoop!
    float home_y = 0.0f;
};

namespace wuxia_levels {

inline const char* biome_name(WuxiaBiome b) {
    switch (b) {
        case WuxiaBiome::UrbanRooftops:  return "LVL 01 // URBAN PARKOUR";
        case WuxiaBiome::BambooForest:   return "LVL 02 // BAMBOO FOREST";
        case WuxiaBiome::DesertMountain: return "LVL 03 // DEATH VALLEY PEAKS";
    }
    return "WUXIA REALM";
}

inline const char* biome_audio_collection(WuxiaBiome b) {
    switch (b) {
        case WuxiaBiome::UrbanRooftops:  return "urban";
        case WuxiaBiome::BambooForest:   return "forestjump";
        case WuxiaBiome::DesertMountain: return "spacewalk";
    }
    return "default";
}

inline void build_biome_parallax(ParallaxSystem& parallax, ALLEGRO_DISPLAY* display, WuxiaBiome biome) {
    parallax.layers.clear();
    auto make_tex = [&](int w, int h, auto draw_fn) {
        ALLEGRO_BITMAP* bmp = al_create_bitmap(w, h);
        al_set_target_bitmap(bmp);
        al_clear_to_color(al_map_rgba(0, 0, 0, 0));
        draw_fn(w, h);
        al_set_target_backbuffer(display);
        return bmp;
    };

    if (biome == WuxiaBiome::UrbanRooftops) {
        parallax.add_layer({ "skyline_far", make_tex(512, 512, [](int w, int h) {
            ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 28);
            for (int x = 16; x < w; x += 128) al_draw_rectangle(x, 120 + (x % 90), x + 84, h, c, 1.5f);
        }), 0.18f, 0.12f, 0.0f, 0.0f, 0.0f, true, false });
        parallax.add_layer({ "rooftop_wires", make_tex(512, 512, [](int w, int h) {
            ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 50);
            for (int y = 80; y < h; y += 160) al_draw_line(0, y, w, y + 24, c, 1.0f);
        }), 0.45f, 0.35f, 1.0f, 0.0f, 0.0f, true, true });
    } else if (biome == WuxiaBiome::BambooForest) {
        parallax.add_layer({ "bamboo_far", make_tex(512, 512, [](int w, int h) {
            ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 26);
            for (int x = 24; x < w; x += 96) al_draw_filled_rectangle(x, 0, x + 8, h, c);
        }), 0.22f, 0.10f, 0.0f, 0.0f, 0.0f, true, true });
        parallax.add_layer({ "bamboo_near", make_tex(512, 512, [](int w, int h) {
            ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 52);
            for (int x = 64; x < w; x += 192) al_draw_rectangle(x, 0, x + 16, h, c, 1.5f);
        }), 0.55f, 0.25f, 1.0f, 0.0f, 0.0f, true, true });
    } else {
        // DesertMountain (Death Valley mesas & high-altitude clouds)
        parallax.add_layer({ "mesas", make_tex(512, 512, [](int w, int h) {
            ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 35);
            al_draw_line(0, 420, 90, 260, c, 2.0f);
            al_draw_line(90, 260, 220, 260, c, 2.0f);
            al_draw_line(220, 260, 310, 420, c, 2.0f);
            al_draw_line(310, 420, 512, 420, c, 2.0f);
        }), 0.16f, 0.15f, 0.0f, 0.0f, 0.0f, true, false });
        parallax.add_layer({ "wind_dust", make_tex(512, 512, [](int w, int h) {
            ALLEGRO_COLOR c = al_map_rgba(244, 244, 240, 45);
            for (int y = 60; y < h; y += 140) al_draw_filled_rectangle(40, y, 160, y + 3, c);
        }), 0.50f, 0.40f, 1.0f, 24.0f, 0.0f, true, true });
    }
}

// Helper spawners for platforms, ladders, trees-on-platforms, collectables & monsters
inline void spawn_platform(entt::registry& reg, float x, float y, float hw, float hh,
                           FillStyle style = FillStyle::Paper, bool bouncy = false) {
    auto e = reg.create();
    reg.emplace<Transform>(e, x, y, 0.0f);
    reg.emplace<Collider>(e, ShapeKind::Box, 0.0f, hw, hh, 0.0f, 0.0f, false, true);
    reg.emplace<ShapeRender>(e, VisualKind::Box, style, 0.0f, hw, hh, 0.0f, 0.0f, 3, 2.0f, true);
    if (bouncy) reg.emplace<PlatformBehavior>(e, 760.0f, 0.0f, true, false);
}

inline void spawn_ladder_or_rock_climb(entt::registry& reg, float x, float bottom_y, float height) {
    float hh = height * 0.5f;
    float cy = bottom_y - hh;
    auto e = reg.create();
    reg.emplace<Transform>(e, x, cy, -0.5f);
    reg.emplace<Climbable>(e, 14.0f, hh, 270.0f);
    reg.emplace<ShapeRender>(e, VisualKind::Box, FillStyle::Wireframe, 0.0f, 12.0f, hh, 0.0f, 0.0f, 3, 2.0f, false);
}

inline void spawn_platform_tree(entt::registry& reg, float x, float base_y) {
    // Decorative & audio-reactive tree atop urban rooftops or forest ledges
    auto trunk = reg.create();
    reg.emplace<Transform>(trunk, x, base_y - 36.0f, -0.4f);
    reg.emplace<ShapeRender>(trunk, VisualKind::Box, FillStyle::Inverted, 0.0f, 4.0f, 36.0f, 0.0f, 0.0f, 3, 2.0f, false);

    auto crown = reg.create();
    reg.emplace<Transform>(crown, x, base_y - 84.0f, -0.3f, 0.52f);
    reg.emplace<ShapeRender>(crown, VisualKind::Polygon, FillStyle::Paper, 28.0f, 28.0f, 28.0f, 0.0f, 0.0f, 3, 2.0f, true);
    reg.emplace<AudioPulse>(crown, 0.18f, 0.8f, false);
}

inline void spawn_collectible(entt::registry& reg, float x, float y, PowerupKind kind) {
    auto e = reg.create();
    bool is_powerup = (kind != PowerupKind::ChiOrb);
    reg.emplace<Transform>(e, x, y, 0.0f);
    reg.emplace<CollectibleItem>(e, kind, is_powerup ? 15.0f : 10.0f, is_powerup ? 500 : 200);
    reg.emplace<ShapeRender>(e, VisualKind::Polygon,
        is_powerup ? FillStyle::Inverted : FillStyle::Paper,
        is_powerup ? 15.0f : 10.0f, 15.0f, 15.0f, 0.0f, 0.0f,
        is_powerup ? static_cast<uint8_t>(6) : static_cast<uint8_t>(4), 2.0f, true);
    reg.emplace<Oscillator>(e, x, y, 0.0f, 6.0f, 0.0f, 3.0f, 0.0f, x * 0.05f);
    reg.emplace<AudioPulse>(e, 0.25f, 2.5f, false);
}

inline void spawn_monster(entt::registry& reg, float x, float y, int hp, bool flying) {
    auto e = reg.create();
    reg.emplace<Transform>(e, x, y, 0.0f);
    reg.emplace<RigidBody>(e, 0.0f, 0.0f, 1.0f, 0.1f, 0.10f, 0.90f, flying ? 0.0f : 1.0f, false);
    if (flying) {
        // High-altitude Mountain Giant Bird / Flying Assassin
        reg.emplace<Collider>(e, ShapeKind::Circle, 18.0f);
        reg.emplace<ShapeRender>(e, VisualKind::Polygon, FillStyle::Inverted, 20.0f, 20.0f, 20.0f, 0.0f, 0.0f, 3, 2.5f, true);
    } else {
        // Ground Martial Artist / Canyon Rider
        reg.emplace<Collider>(e, ShapeKind::Box, 0.0f, 15.0f, 22.0f, 0.0f, 0.0f, false, false);
        reg.emplace<ShapeRender>(e, VisualKind::Box, FillStyle::Wireframe, 0.0f, 15.0f, 22.0f, 0.0f, 0.0f, 3, 2.5f, true);
    }
    reg.emplace<TelegraphShake>(e, 4.0f, 55.0f, 0.0f, false);
    reg.emplace<EnemyArchetype>(e, hp, hp, 0.9f, 0.0f, 0.0f, false, flying, y);
    reg.emplace<Animator>(e);
}

// Builds a full side-and-up vertical/horizontal stage for the chosen biome
inline void generate_level(entt::registry& reg, WuxiaBiome biome, int stage_cycle) {
    int bonus_hp = stage_cycle * 1;

    // Starting safety ground
    spawn_platform(reg, 0.0f, 200.0f, 240.0f, 14.0f, FillStyle::Paper);

    if (biome == WuxiaBiome::UrbanRooftops) {
        // Building 1 -> Ladder -> Building 2 (with Rooftop Tree) -> Parkour Canopy -> High Penthouse Goal
        spawn_ladder_or_rock_climb(reg, 190.0f, 186.0f, 180.0f);
        spawn_platform(reg, 380.0f, 20.0f, 190.0f, 14.0f, FillStyle::Paper);
        spawn_platform_tree(reg, 340.0f, 6.0f);
        spawn_monster(reg, 430.0f, -18.0f, 3 + bonus_hp, false);
        spawn_collectible(reg, 340.0f, -120.0f, PowerupKind::QinggongDoubleJump);

        // Mid-air parkour AC units / ledges
        spawn_platform(reg, 690.0f, -70.0f, 70.0f, 10.0f, FillStyle::Inverted, true); // Bouncy awning!
        spawn_collectible(reg, 690.0f, -130.0f, PowerupKind::ChiOrb);

        // Tall Skyscraper Tower with side ladder
        spawn_platform(reg, 980.0f, -240.0f, 210.0f, 14.0f, FillStyle::Paper);
        spawn_ladder_or_rock_climb(reg, 800.0f, -70.0f, 170.0f);
        spawn_platform_tree(reg, 1040.0f, -254.0f);
        spawn_monster(reg, 960.0f, -278.0f, 4 + bonus_hp, false);
        spawn_collectible(reg, 920.0f, -280.0f, PowerupKind::IronPalmSlash);

        // Summit Rooftop Shrine Gate
        spawn_platform(reg, 1380.0f, -380.0f, 180.0f, 14.0f, FillStyle::Paper);
        auto gate = reg.create();
        reg.emplace<Transform>(gate, 1460.0f, -440.0f, 0.0f);
        reg.emplace<BiomeGoalGate>(gate, 28.0f, 46.0f);
        reg.emplace<ShapeRender>(gate, VisualKind::Box, FillStyle::Inverted, 0.0f, 28.0f, 46.0f, 0.0f, 0.0f, 3, 3.0f, true);

    } else if (biome == WuxiaBiome::BambooForest) {
        // Multi-tiered Bamboo Canopy with vertical bamboo stalks & elastic branches
        spawn_ladder_or_rock_climb(reg, 160.0f, 186.0f, 240.0f);
        spawn_collectible(reg, 160.0f, -30.0f, PowerupKind::WindStepSpeed);

        spawn_platform(reg, 360.0f, -40.0f, 140.0f, 10.0f, FillStyle::Paper, true);
        spawn_platform_tree(reg, 360.0f, -50.0f);
        spawn_monster(reg, 390.0f, -76.0f, 3 + bonus_hp, false);

        spawn_ladder_or_rock_climb(reg, 560.0f, -40.0f, 260.0f);
        spawn_platform(reg, 780.0f, -280.0f, 170.0f, 12.0f, FillStyle::Paper);
        spawn_monster(reg, 760.0f, -360.0f, 3 + bonus_hp, true); // Canopy Ambush Bird
        spawn_collectible(reg, 820.0f, -320.0f, PowerupKind::ChiOrb);

        spawn_platform(reg, 1140.0f, -440.0f, 200.0f, 14.0f, FillStyle::Paper, true);
        spawn_platform_tree(reg, 1100.0f, -454.0f);
        auto gate = reg.create();
        reg.emplace<Transform>(gate, 1240.0f, -500.0f, 0.0f);
        reg.emplace<BiomeGoalGate>(gate, 28.0f, 46.0f);
        reg.emplace<ShapeRender>(gate, VisualKind::Box, FillStyle::Inverted, 0.0f, 28.0f, 46.0f, 0.0f, 0.0f, 3, 3.0f, true);

    } else {
        // DesertMountain (Death Valley Rocks, Climbable Cliffs, Canyon Riders & High-Altitude Giant Birds)
        spawn_platform(reg, 320.0f, 140.0f, 160.0f, 18.0f, FillStyle::Paper);
        spawn_monster(reg, 350.0f, 98.0f, 4 + bonus_hp, false); // Fast Canyon Mustang Rider

        // Steep Death Valley Rock Climb Wall
        spawn_ladder_or_rock_climb(reg, 460.0f, 122.0f, 280.0f);
        spawn_collectible(reg, 460.0f, -80.0f, PowerupKind::QinggongDoubleJump);

        // Mid-Mesa Ledge + Giant Mountain Birds patrolling high altitude
        spawn_platform(reg, 720.0f, -150.0f, 190.0f, 16.0f, FillStyle::Paper);
        spawn_monster(reg, 740.0f, -260.0f, 3 + bonus_hp, true);  // Giant Mountain Bird 1
        spawn_collectible(reg, 720.0f, -190.0f, PowerupKind::IronPalmSlash);

        // Upper Spire Rock Climb -> Summit Eagle Peak
        spawn_ladder_or_rock_climb(reg, 900.0f, -166.0f, 260.0f);
        spawn_platform(reg, 1160.0f, -410.0f, 220.0f, 16.0f, FillStyle::Paper);
        spawn_monster(reg, 1120.0f, -510.0f, 4 + bonus_hp, true); // Giant Mountain Bird 2
        spawn_monster(reg, 1200.0f, -450.0f, 4 + bonus_hp, false);

        auto gate = reg.create();
        reg.emplace<Transform>(gate, 1300.0f, -472.0f, 0.0f);
        reg.emplace<BiomeGoalGate>(gate, 28.0f, 46.0f);
        reg.emplace<ShapeRender>(gate, VisualKind::Box, FillStyle::Inverted, 0.0f, 28.0f, 46.0f, 0.0f, 0.0f, 3, 3.0f, true);
    }
}

} // namespace wuxia_levels
