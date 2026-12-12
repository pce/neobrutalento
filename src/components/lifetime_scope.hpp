// src/ecs_bits/lifetime_scope.hpp
#pragma once
#include <entt/entt.hpp>
#include <cstdint>
#include <vector>

struct TimeToLive {
    float remaining_sec = 1.0f;
};

struct SceneScopeTag {
    uint32_t scope_id = 0;
};

inline void step_ttl_and_sweep(entt::registry& reg, float dt) {
    std::vector<entt::entity> expired;
    for (auto [e, ttl] : reg.view<TimeToLive>().each()) {
        ttl.remaining_sec -= dt;
        if (ttl.remaining_sec <= 0.0f) {
            expired.push_back(e);
        }
    }
    for (entt::entity e : expired) {
        if (reg.valid(e)) reg.destroy(e);
    }
}

inline void destroy_scene_scope(entt::registry& reg, uint32_t scope_id) {
    std::vector<entt::entity> to_remove;
    for (auto [e, tag] : reg.view<const SceneScopeTag>().each()) {
        if (tag.scope_id == scope_id) {
            to_remove.push_back(e);
        }
    }
    for (entt::entity e : to_remove) {
        if (reg.valid(e)) reg.destroy(e);
    }
}