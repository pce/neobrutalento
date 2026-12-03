#pragma once
#include <entt/entt.hpp>
#include <cmath>
#include <algorithm>
#include "world/components.hpp"
#include "core/easing.hpp"

// 1. Parameterizable Oscillator / Orbit / Patrol Motion
struct Oscillator {
    float origin_x = 0.0f, origin_y = 0.0f;
    float amp_x = 0.0f, amp_y = 0.0f;          // amp_x=60, amp_y=0 -> patrol; amp_x=40, amp_y=40 -> orbit
    float freq_x = 1.5f, freq_y = 1.5f;
    float phase_x = 0.0f, phase_y = 1.570796f; // pi/2 phase offset produces circular orbit
};

// 2. Parameterizable Timed Fall / Crumble (for Falling Platforms)
struct TimedFall {
    float delay = 0.45f;           // Seconds after contact before dropping
    float timer = 0.0f;
    float fall_gravity = 720.0f;
    bool triggered = false;
    bool falling = false;
};

// 3. Parameterizable Lifetime & Fade-Out (for Projectiles, Particles, Debris)
struct Lifetime {
    float remaining = 1.0f;
    float total = 1.0f;
    bool shrink_on_expire = true;
    EaseKind ease = EaseKind::EaseInCubic; // Default: slow start, fast vanish
};

// 4. Parameterizable Breakable / Brick Component (for Breakout & Obstacles)
struct Breakable {
    int hp = 1;
    int max_hp = 1;
    int score_value = 100;
    bool destroy_on_zero = true;
};

// 5. Parameterizable Paddle / Player Steering
struct MotorControl {
    float accel_x = 900.0f;
    float accel_y = 0.0f;          // 0 = Ground/Paddle mode; >0 = 360° thruster mode
    float max_speed = 480.0f;
    bool instant_velocity = false;
};

namespace world_behaviors {

inline void update(entt::registry& reg, float dt) {
    // 1. Oscillators (Patrols, Orbits, Swaying Branches)
    for (auto [ent, tr, osc] : reg.view<Transform, Oscillator>().each()) {
        osc.phase_x += osc.freq_x * dt;
        osc.phase_y += osc.freq_y * dt;
        tr.x = osc.origin_x + std::sin(osc.phase_x) * osc.amp_x;
        tr.y = osc.origin_y + std::sin(osc.phase_y) * osc.amp_y;
    }

    // 2. Timed Falling Platforms
    for (auto [ent, tr, tf] : reg.view<Transform, TimedFall>().each()) {
        if (!tf.triggered) continue;
        tf.timer += dt;
        if (tf.timer >= tf.delay) {
            tf.falling = true;
            if (!reg.all_of<RigidBody>(ent)) {
                reg.emplace<RigidBody>(ent, 0.0f, 40.0f, 1.0f, 0.2f, 0.0f, 1.0f, 1.0f, false);
            }
            if (auto* col = reg.try_get<Collider>(ent)) col->is_static = false;
        }
    }

    // 3. Lifetimes (auto-despawn expired particles/projectiles)
    for (auto [ent, life] : reg.view<Lifetime>().each()) {
        life.remaining -= dt;
        if (life.remaining <= 0.0f) {
            reg.destroy(ent);
        }
    }
}

} // namespace world_behaviors
