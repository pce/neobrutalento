// @title: ecs.spatial_easing
// @desc:  
// @tag:   ecs
 
#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

enum class EaseStyle : uint8_t {
    Linear = 0,
    Smooth = 1,
    ExpSnap = 2
};

struct EaseSpec {
    EaseStyle style          = EaseStyle::ExpSnap;
    float     damping_rate   = 16.0f;
    float     transition_sec = 0.12f;
    float     time_scale     = 1.0f;
};

struct Spatial2D {
    glm::vec2 pos{0.0f};
    glm::vec2 vel{0.0f};
    glm::vec2 scale{1.0f};
    float     rotation_rad = 0.0f;
};

struct SpatialTarget2D {
    glm::vec2 target_pos{0.0f};
    glm::vec2 target_scale{1.0f};
    float     target_rotation_rad = 0.0f;
    EaseSpec  ease{};
    bool      snap_on_arrival = false;
};

struct ParentLink {
    entt::entity parent{entt::null};
    glm::vec2    local_offset{0.0f};
    float        local_rotation_rad = 0.0f;
};

struct WorldSpatial2D {
    glm::vec2 world_pos{0.0f};
    glm::vec2 world_scale{1.0f};
    float     world_rotation_rad = 0.0f;
};

[[nodiscard]] inline float ease_scalar(float current, float target, const EaseSpec& spec, float dt) noexcept {
    const float safe_dt = std::clamp(dt, 0.0f, 0.05f) * std::max(spec.time_scale, 0.0f);
    if (safe_dt <= 0.0f || spec.style == EaseStyle::Linear) {
        if (spec.style == EaseStyle::Linear && spec.transition_sec > 1e-5f) {
            const float alpha = std::clamp(safe_dt / spec.transition_sec, 0.0f, 1.0f);
            return current + (target - current) * alpha;
        }
        return target;
    }

    const float rate = (spec.style == EaseStyle::ExpSnap)
        ? std::max(spec.damping_rate, 0.01f)
        : (4.0f / std::max(spec.transition_sec, 0.01f));

    const float alpha = 1.0f - std::exp(-rate * safe_dt);
    return current + (target - current) * alpha;
}

inline void step_spatial_targets_2d(entt::registry& reg, float dt) {
    auto view = reg.view<Spatial2D, SpatialTarget2D>();
    for (auto [e, sp, tgt] : view.each()) {
        sp.pos.x = ease_scalar(sp.pos.x, tgt.target_pos.x, tgt.ease, dt);
        sp.pos.y = ease_scalar(sp.pos.y, tgt.target_pos.y, tgt.ease, dt);
        sp.scale.x = ease_scalar(sp.scale.x, tgt.target_scale.x, tgt.ease, dt);
        sp.scale.y = ease_scalar(sp.scale.y, tgt.target_scale.y, tgt.ease, dt);
        sp.rotation_rad = ease_scalar(sp.rotation_rad, tgt.target_rotation_rad, tgt.ease, dt);

        if (tgt.snap_on_arrival && glm::length(tgt.target_pos - sp.pos) < 1e-3f) {
            sp.pos = tgt.target_pos;
            sp.scale = tgt.target_scale;
            sp.rotation_rad = tgt.target_rotation_rad;
        }
    }
}

inline void resolve_world_spatial_2d(entt::registry& reg) {
    /// Pass 1: seed root entities
    for (auto [e, sp] : reg.view<const Spatial2D>().each()) {
        auto& ws = reg.get_or_emplace<WorldSpatial2D>(e);
        if (!reg.all_of<ParentLink>(e)) {
            ws.world_pos = sp.pos;
            ws.world_scale = sp.scale;
            ws.world_rotation_rad = sp.rotation_rad;
        }
    }

    /// Pass 2: propagate parent -> child (handles multi-level chains cleanly)
    bool changed = true;
    int guard = 0;
    while (changed && guard++ < 16) {
        changed = false;
        for (auto [e, sp, link] : reg.view<const Spatial2D, const ParentLink>().each()) {
            if (!reg.valid(link.parent) || !reg.all_of<WorldSpatial2D>(link.parent)) continue;
            const auto& pws = reg.get<const WorldSpatial2D>(link.parent);
            auto& ws = reg.get_or_emplace<WorldSpatial2D>(e);

            const float c = std::cos(pws.world_rotation_rad);
            const float s = std::sin(pws.world_rotation_rad);
            const glm::vec2 rot_off{
                link.local_offset.x * c - link.local_offset.y * s,
                link.local_offset.x * s + link.local_offset.y * c
            };

            const glm::vec2 next_pos = pws.world_pos + rot_off * pws.world_scale + sp.pos;
            const glm::vec2 next_scale = pws.world_scale * sp.scale;
            const float next_rot = pws.world_rotation_rad + pws.world_rotation_rad * 0.0f + link.local_rotation_rad + sp.rotation_rad;

            if (next_pos != ws.world_pos || next_scale != ws.world_scale || next_rot != ws.world_rotation_rad) {
                ws.world_pos = next_pos;
                ws.world_scale = next_scale;
                ws.world_rotation_rad = next_rot;
                changed = true;
            }
        }
    }
}
