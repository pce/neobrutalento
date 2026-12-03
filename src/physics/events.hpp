#pragma once
#include <entt/entt.hpp>
#include <string_view>

struct CollisionEvent {
    entt::entity a;
    entt::entity b;
    float impact_force = 0.0f;
    float normal_x = 0.0f;
    float normal_y = 0.0f;
    std::string_view sound_id; // Populated if either entity has AudioReactive
};

