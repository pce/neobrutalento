#pragma once
#include <entt/entt.hpp>
#include <cmath>
#include <algorithm>
#include "world/components.hpp"
#include "core/easing.hpp"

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
