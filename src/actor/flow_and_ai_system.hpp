// @tag: ACTOR SYSTEM // FLOW, RAYCAST LOS & EMITTERS
// @title: actor_systems
// @desc: 2D raycast line-of-sight NPC sensor, spline flow solver, and event-driven particle/audio emitter system.
#pragma once

#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <cmath>
#include <algorithm>

#include "world/components.hpp"
#include "world/particles.hpp"
#include "physics/solver.hpp"
#include "components/gameplay_actors.hpp"
#include "components/state_machine.hpp"

namespace actor_systems {

/// Ray-vs-AABB and Ray-vs-Circle intersection test returning closest `t` in `[0.0, 1.0]`.
inline float intersect_ray_collider(glm::vec2 orig, glm::vec2 dir,
                                    const Transform& tr, const Collider& col) {
    if (col.kind == ShapeKind::Circle) {
        glm::vec2 oc = orig - glm::vec2(tr.x, tr.y);
        float a = glm::dot(dir, dir);
        float b = 2.0f * glm::dot(oc, dir);
        float c = glm::dot(oc, oc) - col.radius * col.radius;
        float disc = b * b - 4.0f * a * c;
        if (disc < 0.0f || a <= 0.0001f) return 1.0f;
        float t = (-b - std::sqrt(disc)) / (2.0f * a);
        return (t >= 0.0f && t <= 1.0f) ? t : 1.0f;
    }

    // Box slab intersection
    float min_x = tr.x - col.half_w, max_x = tr.x + col.half_w;
    float min_y = tr.y - col.half_h, max_y = tr.y + col.half_h;
    float tmin = 0.0f, tmax = 1.0f;

    auto slab = [&](float o, float d, float bmin, float bmax) -> bool {
        if (std::abs(d) < 1e-6f) return (o >= bmin && o <= bmax);
        float inv = 1.0f / d;
        float t1 = (bmin - o) * inv;
        float t2 = (bmax - o) * inv;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        return tmin <= tmax;
    };

    if (!slab(orig.x, dir.x, min_x, max_x)) return 1.0f;
    if (!slab(orig.y, dir.y, min_y, max_y)) return 1.0f;
    return tmin;
}

/// Casts a line-of-sight ray from `origin` to `target_pos` across all static `Collider` entities.
/// Returns `true` if unobstructed (`hit_fraction == 1.0f`).
inline bool raycast_los(entt::registry& reg, entt::entity self, glm::vec2 origin,
                        glm::vec2 target_pos, float& out_hit_fraction) {
    glm::vec2 delta = target_pos - origin;
    out_hit_fraction = 1.0f;

    for (auto [ent, tr, col] : reg.view<Transform, Collider>().each()) {
        if (ent == self || col.is_trigger || !col.is_static) continue;
        float t = intersect_ray_collider(origin, delta, tr, col);
        if (t < out_hit_fraction) out_hit_fraction = t;
    }
    return out_hit_fraction >= 0.999f;
}

/// Evaluates all `NpcVisionSensor` entities against `PlayerTag` and transitions `FsmState` (0=Idle, 1=Alert/InSight).
inline void update_npc_vision(entt::registry& reg, float dt) {
    entt::entity player = entt::null;
    glm::vec2 player_pos{0.0f};
    for (auto [ent, tr, tag] : reg.view<Transform, PlayerTag>().each()) {
        player = ent;
        player_pos = { tr.x, tr.y };
        break;
    }
    if (!reg.valid(player)) return;

    for (auto [ent, tr, sensor] : reg.view<Transform, NpcVisionSensor>().each()) {
        glm::vec2 origin{ tr.x, tr.y };
        glm::vec2 to_player = player_pos - origin;
        float dist = glm::length(to_player);

        bool seen = false;
        if (dist <= sensor.view_range && dist > 0.001f) {
            float angle_to = std::atan2(to_player.y, to_player.x);
            float diff = std::remainder(angle_to - sensor.facing_angle, 6.2831853f);
            if (std::abs(diff) <= sensor.half_fov_rad) {
                seen = raycast_los(reg, ent, origin, player_pos, sensor.ray_hit_fraction);
            } else {
                sensor.ray_hit_fraction = 1.0f;
            }
        } else {
            sensor.ray_hit_fraction = 1.0f;
        }

        glm::vec2 dir_unit = (dist > 0.001f) ? (to_player / dist) : glm::vec2(std::cos(sensor.facing_angle), std::sin(sensor.facing_angle));
        float clamped_dist = std::min(dist, sensor.view_range) * sensor.ray_hit_fraction;
        sensor.last_ray_end = origin + dir_unit * clamped_dist;

        if (seen) {
            sensor.target_in_sight = true;
            sensor.sight_memory_sec = sensor.memory_duration;
            sensor.facing_angle = std::atan2(to_player.y, to_player.x);
        } else {
            sensor.sight_memory_sec = std::max(0.0f, sensor.sight_memory_sec - dt);
            if (sensor.sight_memory_sec <= 0.0f) sensor.target_in_sight = false;
        }

        // Drive FsmState automatically (0 = Idle/Patrol, 1 = TargetInSight)
        if (auto* fsm = reg.try_get<FsmState>(ent)) {
            uint32_t desired = sensor.target_in_sight ? 1u : 0u;
            if (fsm->current_state != desired) {
                fsm->previous_state = fsm->current_state;
                fsm->current_state  = desired;
                fsm->state_time     = 0.0f;
            }
        }
    }
}

/// Advances `FlowSplineChain` joint constraints + harmonic wave motion for fluid ribbons, dragons & flora.
inline void update_flow_splines(entt::registry& reg, float dt) {
    for (auto [ent, tr, chain] : reg.view<Transform, FlowSplineChain>().each()) {
        size_t count = std::clamp<size_t>(chain.node_count, 2, FlowSplineChain::kMaxNodes);
        if (!chain.initialized) {
            for (size_t i = 0; i < count; ++i) {
                chain.nodes[i] = { tr.x - static_cast<float>(i) * chain.segment_length, tr.y };
            }
            chain.initialized = true;
        }

        chain.phase += chain.wave_freq * dt;
        chain.nodes[0] = { tr.x, tr.y };

        for (size_t i = 1; i < count; ++i) {
            glm::vec2 prev = chain.nodes[i - 1];
            glm::vec2 curr = chain.nodes[i];
            glm::vec2 delta = curr - prev;
            float dist = glm::length(delta);
            glm::vec2 dir = (dist > 0.001f) ? (delta / dist) : glm::vec2(-1.0f, 0.0f);
            glm::vec2 perp{ -dir.y, dir.x };

            // Distance constraint + harmonic sinusoidal flow wave
            float wave = std::sin(chain.phase - static_cast<float>(i) * 0.65f) * chain.wave_amp * dt * 8.0f;
            glm::vec2 target = prev + dir * chain.segment_length + perp * wave;
            chain.nodes[i] = glm::mix(curr, target, std::clamp(chain.stiffness * 60.0f * dt, 0.05f, 1.0f));
        }
    }
}

/// Processes `Continuous` and `OnFsmTransition` particle emitters each frame.
inline void update_emitters(entt::registry& reg, float dt) {
    for (auto [ent, tr, em] : reg.view<Transform, ParticleEmitter>().each()) {
        if (!em.active) continue;

        if (em.trigger == EmitterTrigger::Continuous && em.rate_hz > 0.0f) {
            em.accum_sec += dt;
            float interval = 1.0f / em.rate_hz;
            while (em.accum_sec >= interval) {
                em.accum_sec -= interval;
                particles::spawn_burst(reg, tr.x, tr.y, {
                    .count = 1, .min_speed = em.min_speed, .max_speed = em.max_speed,
                    .lifetime = em.lifetime, .gravity_scale = em.gravity_scale
                });
            }
        } else if (em.trigger == EmitterTrigger::OnFsmTransition) {
            if (const auto* fsm = reg.try_get<FsmState>(ent); fsm && fsm->current_state != em.last_fsm_state) {
                em.last_fsm_state = fsm->current_state;
                particles::spawn_burst(reg, tr.x, tr.y, {
                    .count = em.burst_count, .min_speed = em.min_speed, .max_speed = em.max_speed,
                    .lifetime = em.lifetime, .gravity_scale = em.gravity_scale
                });
            }
        }
    }
}

/// Collision sink helper: triggers any `EmitterTrigger::OnCollision` attached to colliding entities.
inline void on_collision_emit(entt::registry& reg, const CollisionEvent& ev) {
    for (entt::entity e : { ev.a, ev.b }) {
        if (!reg.valid(e)) continue;
        if (auto* em = reg.try_get<ParticleEmitter>(e); em && em->active && em->trigger == EmitterTrigger::OnCollision) {
            const auto& tr = reg.get<Transform>(e);
            particles::spawn_burst(reg, tr.x, tr.y, {
                .count = em->burst_count, .min_speed = em->min_speed, .max_speed = em->max_speed,
                .lifetime = em->lifetime, .gravity_scale = em->gravity_scale
            });
        }
    }
}

} // namespace actor_systems
