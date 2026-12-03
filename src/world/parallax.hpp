#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <vector>
#include <string>

struct ParallaxLayer {
    std::string name;
    ALLEGRO_BITMAP* texture = nullptr;
    float scroll_factor = 1.0f;
    float z_depth = 0.0f;
    float offset_x = 0.0f;
    float offset_y = 0.0f;
    bool visible = true;
};

class ParallaxSystem {
public:
    std::vector<ParallaxLayer> layers;
    float cam_offset_x = 0.0f;
    float cam_offset_y = 0.0f;
    float cam_pos_x = 0.0f;
    float cam_pos_y = 0.0f;
    float width = 1280.0f;
    float height = 720.0f;
    float parallax_factor = 0.005f;

    void add_layer(const std::string& name, ALLEGRO_BITMAP* tex, float scroll_factor, float z_depth);
    void update(float dt);
    void render();
    void cleanup();
};
