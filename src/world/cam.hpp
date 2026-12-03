#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <array>

struct Camera {
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    float target_x = 0.0f;
    float target_y = 0.0f;
    float zoom = 1.0f;
    float fov = 60.0f;
    float aspect = 16.0f / 9.0f;
    float near_plane = 0.1f;
    float far_plane = 1000.0f;
    float parallax_factor = 0.5f;
    float parallax_offset_x = 0.0f;
    float parallax_offset_y = 0.0f;

    void update(float dt);
    void set_target(float tx, float ty);
    void set_zoom(float z);
    void set_parallax(float factor, float ox, float oy);
    ALLEGRO_TRANSFORM& get_transform();
    void apply_transform();
};
