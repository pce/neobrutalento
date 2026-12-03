#pragma once
#include <vector>
#include <cstdint>
#include <entt/entt.hpp>

enum class EntityKind : uint8_t { Prop, Obstacle, Enemy, Npc };

struct WorldTable {
    std::vector<EntityKind> kind;
    std::vector<float> x, y, z;
    std::vector<float> vx, vy, vz;
    std::vector<float> scale_x, scale_y, scale_z;
    std::vector<uint16_t> sprite_id;
    std::vector<uint8_t> active; // 1 = aktiv, 0 = frei (kein Re-Allokieren nötig)
    std::vector<float> health;
    std::vector<float> max_health;
};

class WorldManager {
public:
    entt::registry registry;
    WorldTable world_data;
    float width = 1280.0f;
    float height = 720.0f;

    void init();
    void add_entity(EntityKind kind, float x, float y, float z, float scale_x, float scale_y, float scale_z, uint16_t sprite_id);
    void update(float dt);
    void render();
    void cleanup();
};
