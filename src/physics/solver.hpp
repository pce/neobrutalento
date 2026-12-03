#pragma once
#include <entt/entt.hpp>
#include <algorithm>
#include <cmath>
#include "world/components.hpp"
#include "physics/events.hpp"

struct PhysicsConfig {
    float gravity_y = 980.0f;
    int substeps = 2; // Substepping prevents tunneling on fast falls/bounces
};

struct ContactManifold {
    bool hit = false;
    float normal_x = 0.0f; // Points from A to B
    float normal_y = 0.0f;
    float penetration = 0.0f;
};

namespace physics {

// --- Narrow-Phase Primitives ---

inline ContactManifold test_circle_circle(const Transform& ta, const Collider& ca,
                                          const Transform& tb, const Collider& cb) {
    float dx = tb.x - ta.x;
    float dy = tb.y - ta.y;
    float dist_sq = dx * dx + dy * dy;
    float r_sum = ca.radius + cb.radius;

    if (dist_sq >= r_sum * r_sum) return {};

    float dist = std::sqrt(dist_sq);
    if (dist > 0.0001f) {
        return { true, dx / dist, dy / dist, r_sum - dist };
    }
    return { true, 0.0f, -1.0f, r_sum };
}

inline ContactManifold test_circle_box(const Transform& tc, const Collider& cc,
                                       const Transform& tb, const Collider& cb) {
    float min_x = tb.x - cb.half_w;
    float max_x = tb.x + cb.half_w;
    float min_y = tb.y - cb.half_h;
    float max_y = tb.y + cb.half_h;

    float closest_x = std::clamp(tc.x, min_x, max_x);
    float closest_y = std::clamp(tc.y, min_y, max_y);

    float dx = closest_x - tc.x;
    float dy = closest_y - tc.y;
    float dist_sq = dx * dx + dy * dy;

    if (dist_sq >= cc.radius * cc.radius && dist_sq > 0.0f) return {};

    float dist = std::sqrt(dist_sq);
    if (dist > 0.0001f) {
        return { true, dx / dist, dy / dist, cc.radius - dist };
    }

    // Circle center is inside the box: push out along shallowest axis
    float left   = tc.x - min_x;
    float right  = max_x - tc.x;
    float top    = tc.y - min_y;
    float bottom = max_y - tc.y;
    float min_pen = std::min({left, right, top, bottom});

    if (min_pen == top)    return { true,  0.0f,  1.0f, top + cc.radius };
    if (min_pen == bottom) return { true,  0.0f, -1.0f, bottom + cc.radius };
    if (min_pen == left)   return { true,  1.0f,  0.0f, left + cc.radius };
    return                        { true, -1.0f,  0.0f, right + cc.radius };
}

inline ContactManifold test_box_box(const Transform& ta, const Collider& ca,
                                    const Transform& tb, const Collider& cb) {
    float dx = tb.x - ta.x;
    float px = (ca.half_w + cb.half_w) - std::abs(dx);
    if (px <= 0.0f) return {};

    float dy = tb.y - ta.y;
    float py = (ca.half_h + cb.half_h) - std::abs(dy);
    if (py <= 0.0f) return {};

    if (px < py) {
        return { true, (dx < 0.0f) ? -1.0f : 1.0f, 0.0f, px };
    }
    return { true, 0.0f, (dy < 0.0f) ? -1.0f : 1.0f, py };
}

inline ContactManifold test_circle_line(const Transform& tc, const Collider& cc,
                                        const Transform& tl, const Collider& cl) {
    float ax = tl.x, ay = tl.y;
    float bx = tl.x + cl.x2, by = tl.y + cl.y2;

    float abx = bx - ax, aby = by - ay;
    float len_sq = abx * abx + aby * aby;
    float t = (len_sq > 0.0001f)
        ? std::clamp(((tc.x - ax) * abx + (tc.y - ay) * aby) / len_sq, 0.0f, 1.0f)
        : 0.0f;

    float closest_x = ax + t * abx;
    float closest_y = ay + t * aby;
    float dx = closest_x - tc.x;
    float dy = closest_y - tc.y;
    float dist_sq = dx * dx + dy * dy;

    if (dist_sq >= cc.radius * cc.radius) return {};
    float dist = std::sqrt(dist_sq);
    return (dist > 0.0001f)
        ? ContactManifold{ true, dx / dist, dy / dist, cc.radius - dist }
        : ContactManifold{ true, 0.0f, 1.0f, cc.radius };
}

inline ContactManifold collide(const Transform& ta, const Collider& ca,
                               const Transform& tb, const Collider& cb) {
    if (ca.kind == ShapeKind::Circle && cb.kind == ShapeKind::Circle)
        return test_circle_circle(ta, ca, tb, cb);
    if (ca.kind == ShapeKind::Circle && cb.kind == ShapeKind::Box)
        return test_circle_box(ta, ca, tb, cb);
    if (ca.kind == ShapeKind::Box && cb.kind == ShapeKind::Circle) {
        auto m = test_circle_box(tb, cb, ta, ca);
        m.normal_x = -m.normal_x;
        m.normal_y = -m.normal_y;
        return m;
    }
    if (ca.kind == ShapeKind::Box && cb.kind == ShapeKind::Box)
        return test_box_box(ta, ca, tb, cb);
    if (ca.kind == ShapeKind::Circle && cb.kind == ShapeKind::Line)
        return test_circle_line(ta, ca, tb, cb);
    if (ca.kind == ShapeKind::Line && cb.kind == ShapeKind::Circle) {
        auto m = test_circle_line(tb, cb, ta, ca);
        m.normal_x = -m.normal_x;
        m.normal_y = -m.normal_y;
        return m;
    }
    return {};
}

// --- Main Physics & Collision Step ---

inline void step(entt::registry& registry, entt::dispatcher& dispatcher, float dt, const PhysicsConfig& cfg = {}) {
    const float sub_dt = dt / static_cast<float>(cfg.substeps);

    for (int s = 0; s < cfg.substeps; ++s) {
        // 1. Integrate Velocities & Positions (DoD linear iteration)
        auto bodies = registry.view<Transform, RigidBody>();
        for (auto [entity, tr, rb] : bodies.each()) {
            rb.grounded = false;
            rb.vy += cfg.gravity_y * rb.gravity_scale * sub_dt;
            rb.vx *= std::pow(rb.damping, sub_dt * 60.0f);
            rb.vy *= std::pow(rb.damping, sub_dt * 60.0f);
            tr.x += rb.vx * sub_dt;
            tr.y += rb.vy * sub_dt;
        }

        // 2. Pairwise Collision Detection & Impulse Resolution
        auto colliders = registry.view<Transform, Collider>();
        for (auto it_a = colliders.begin(); it_a != colliders.end(); ++it_a) {
            auto ent_a = *it_a;
            auto tr_a = colliders.get<Transform>(ent_a);
            auto col_a = colliders.get<Collider>(ent_a);
            auto* rb_a = registry.try_get<RigidBody>(ent_a);
            bool static_a = col_a.is_static || (rb_a == nullptr);

            for (auto it_b = std::next(it_a); it_b != colliders.end(); ++it_b) {
                auto ent_b = *it_b;
                auto tr_b = colliders.get<Transform>(ent_b);
                auto col_b = colliders.get<Collider>(ent_b);
                auto* rb_b = registry.try_get<RigidBody>(ent_b);
                bool static_b = col_b.is_static || (rb_b == nullptr);

                if (static_a && static_b) continue;

                ContactManifold m = collide(tr_a, col_a, tr_b, col_b);
                if (!m.hit) continue;

                float rvx = (rb_b ? rb_b->vx : 0.0f) - (rb_a ? rb_a->vx : 0.0f);
                float rvy = (rb_b ? rb_b->vy : 0.0f) - (rb_a ? rb_a->vy : 0.0f);
                float vel_along_normal = rvx * m.normal_x + rvy * m.normal_y;
                float impact_force = std::abs(vel_along_normal);

                // Resolve physical separation & impulses if not a pure trigger
                if (!col_a.is_trigger && !col_b.is_trigger) {
                    float inv_mass_a = static_a ? 0.0f : (1.0f / rb_a->mass);
                    float inv_mass_b = static_b ? 0.0f : (1.0f / rb_b->mass);
                    float inv_mass_sum = inv_mass_a + inv_mass_b;

                    // Positional correction (prevents sinking)
                    const float percent = 0.8f;
                    float corr = (m.penetration / inv_mass_sum) * percent;
                    if (!static_a) { tr_a.x -= m.normal_x * corr * inv_mass_a; tr_a.y -= m.normal_y * corr * inv_mass_a; }
                    if (!static_b) { tr_b.x += m.normal_x * corr * inv_mass_b; tr_b.y += m.normal_y * corr * inv_mass_b; }

                    // Impulse resolution (only if objects are moving toward each other)
                    if (vel_along_normal < 0.0f) {
                        float e = std::max(rb_a ? rb_a->restitution : 0.0f,
                                           rb_b ? rb_b->restitution : 0.0f);
                        float j = -(1.0f + e) * vel_along_normal / inv_mass_sum;

                        if (!static_a) { rb_a->vx -= j * inv_mass_a * m.normal_x; rb_a->vy -= j * inv_mass_a * m.normal_y; }
                        if (!static_b) { rb_b->vx += j * inv_mass_b * m.normal_x; rb_b->vy += j * inv_mass_b * m.normal_y; }
                    }

                    // Grounded state & Elastic Platform / Flipper boost
                    if (m.normal_y > 0.6f && rb_a) {
                        rb_a->grounded = true;
                        if (auto* plat = registry.try_get<PlatformBehavior>(ent_b); plat && plat->is_flipper) {
                            rb_a->vy = -plat->bounce_impulse;
                        }
                    } else if (m.normal_y < -0.6f && rb_b) {
                        rb_b->grounded = true;
                        if (auto* plat = registry.try_get<PlatformBehavior>(ent_a); plat && plat->is_flipper) {
                            rb_b->vy = -plat->bounce_impulse;
                        }
                    }
                }

                // Emit Audio/FX event only on the first substep to avoid duplicate triggers
                if (s == 0) {
                    std::string_view snd;
                    float threshold = 20.0f;
                    if (auto* ar_a = registry.try_get<AudioReactive>(ent_a); ar_a && !ar_a->sound_id.empty()) {
                        snd = ar_a->sound_id; threshold = ar_a->min_impact;
                    } else if (auto* ar_b = registry.try_get<AudioReactive>(ent_b); ar_b && !ar_b->sound_id.empty()) {
                        snd = ar_b->sound_id; threshold = ar_b->min_impact;
                    }

                    if (impact_force >= threshold) {
                        dispatcher.trigger(CollisionEvent{
                            ent_a, ent_b, impact_force, m.normal_x, m.normal_y, snd
                        });
                    }
                }
            }
        }
    }
}

} // namespace physics

