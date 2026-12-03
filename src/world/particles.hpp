#pragma once
#include <entt/entt.hpp>
#include <random>
#include <cmath>
#include <cstdint>
#include "world/components.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"

struct BurstConfig {
    int count = 10;
    float min_speed = 80.0f;
    float max_speed = 260.0f;
    float min_size = 3.0f;
    float max_size = 7.0f;
    float lifetime = 0.45f;
    float gravity_scale = 0.4f;
    VisualKind shape = VisualKind::Polygon; // Default: brutalist triangles
    int sides = 3;
};

namespace particles {

inline void spawn_burst(entt::registry& reg, float x, float y, const BurstConfig& cfg = {}) {
    static std::mt19937 rng{1337};
    std::uniform_real_distribution<float> angle_dist(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> speed_dist(cfg.min_speed, cfg.max_speed);
    std::uniform_real_distribution<float> size_dist(cfg.min_size, cfg.max_size);

    for (int i = 0; i < cfg.count; ++i) {
        float a = angle_dist(rng);
        float spd = speed_dist(rng);
        float sz = size_dist(rng);

        auto p = reg.create();
        reg.emplace<Transform>(p, x, y, 0.0f, a);
        reg.emplace<RigidBody>(p, std::cos(a) * spd, std::sin(a) * spd, 0.2f, 0.6f, 0.0f, 0.95f, cfg.gravity_scale, false);
        reg.emplace<ShapeRender>(p, cfg.shape, FillStyle::Paper, sz, sz, sz, 0.0f, 0.0f, cfg.sides, 1.5f, false);
        reg.emplace<Lifetime>(p, cfg.lifetime, cfg.lifetime, true);
    }
}

} // namespace particles
