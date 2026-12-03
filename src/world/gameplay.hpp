#pragma once
#include <entt/entt.hpp>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "world/components.hpp"
#include "world/visuals.hpp"
#include "world/behaviors.hpp"

enum class BoundsMode : uint8_t {
    WrapX,       // Wrap left/right (vertical jumpers)
    BounceWalls, // Reflect velocity on left/right/top walls (Breakout ball)
    ClampX,      // Stop at screen edges (Breakout paddle)
    DestroyOut   // Auto-destroy when leaving arena
};

struct ScreenBounds {
    BoundsMode mode = BoundsMode::WrapX;
    float min_x = 0.0f, max_x = 1280.0f;
    float min_y = 0.0f, max_y = 720.0f;
    float margin = 16.0f;
};

// Visual-only warning jitter (ideal for TimedFall platforms before they drop!)
struct TelegraphShake {
    float intensity = 3.5f;
    float frequency = 45.0f;
    float phase = 0.0f;
    bool active = false;
};

// Emitted when an entity falls below the bottom hazard line
struct OutOfBoundsBottomEvent {
    entt::entity entity;
};

namespace world_gameplay {

inline void update_bounds(entt::registry& reg, entt::dispatcher& dispatcher) {
    for (auto [ent, tr, bounds] : reg.view<Transform, ScreenBounds>().each()) {
        auto* rb = reg.try_get<RigidBody>(ent);

        if (bounds.mode == BoundsMode::WrapX) {
            float w = bounds.max_x - bounds.min_x;
            if (tr.x < bounds.min_x) tr.x += w;
            if (tr.x > bounds.max_x) tr.x -= w;
        } else if (bounds.mode == BoundsMode::ClampX) {
            tr.x = std::clamp(tr.x, bounds.min_x + bounds.margin, bounds.max_x - bounds.margin);
            if (rb && (tr.x <= bounds.min_x + bounds.margin || tr.x >= bounds.max_x - bounds.margin)) {
                rb->vx = 0.0f;
            }
        } else if (bounds.mode == BoundsMode::BounceWalls && rb) {
            if (tr.x - bounds.margin < bounds.min_x) { tr.x = bounds.min_x + bounds.margin; rb->vx = std::abs(rb->vx); }
            if (tr.x + bounds.margin > bounds.max_x) { tr.x = bounds.max_x - bounds.margin; rb->vx = -std::abs(rb->vx); }
            if (tr.y - bounds.margin < bounds.min_y) { tr.y = bounds.min_y + bounds.margin; rb->vy = std::abs(rb->vy); }
        }

        // Notify if entity drops below bottom threshold
        if (tr.y > bounds.max_y + bounds.margin) {
            if (bounds.mode == BoundsMode::DestroyOut) {
                reg.destroy(ent);
            } else {
                dispatcher.trigger(OutOfBoundsBottomEvent{ ent });
            }
        }
    }
}

// Syncs TelegraphShake automatically with TimedFall platforms
inline void update_telegraphs(entt::registry& reg, float dt) {
    for (auto [ent, shake, vis] : reg.view<TelegraphShake, ShapeRender>().each()) {
        if (const auto* tf = reg.try_get<TimedFall>(ent)) {
            shake.active = (tf->triggered && !tf->falling);
        }
        if (shake.active) {
            shake.phase += shake.frequency * dt;
            vis.scale_x = 1.0f + std::sin(shake.phase) * 0.06f;
            vis.scale_y = 1.0f - std::cos(shake.phase) * 0.08f;
        }
    }
}

} // namespace world_gameplay
