#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <cmath>

struct Camera {
    float pos_x = 0.0f, pos_y = 0.0f;
    float target_x = 0.0f, target_y = 0.0f;
    float smooth_speed = 8.0f;
    float zoom = 1.0f;
    float view_w = 1280.0f, view_h = 720.0f;

    // Screen shake from impacts
    float shake_trauma = 0.0f;
    float shake_offset_x = 0.0f, shake_offset_y = 0.0f;

    ALLEGRO_TRANSFORM transform{};

    void set_target(float tx, float ty, bool snap = false) {
        target_x = tx;
        target_y = ty;
        if (snap) { pos_x = tx; pos_y = ty; }
    }

    void add_trauma(float amount) {
        shake_trauma = std::clamp(shake_trauma + amount, 0.0f, 1.0f);
    }

    void update(float dt) {
        float t = std::clamp(smooth_speed * dt, 0.0f, 1.0f);
        pos_x += (target_x - pos_x) * t;
        pos_y += (target_y - pos_y) * t;

        if (shake_trauma > 0.001f) {
            float mag = shake_trauma * shake_trauma * 18.0f;
            shake_offset_x = std::sin(pos_x * 13.7f + shake_trauma * 91.0f) * mag;
            shake_offset_y = std::cos(pos_y * 17.3f + shake_trauma * 73.0f) * mag;
            shake_trauma = std::max(0.0f, shake_trauma - dt * 2.5f);
        } else {
            shake_offset_x = shake_offset_y = 0.0f;
        }
    }

    void apply_2d() {
        al_identity_transform(&transform);
        al_translate_transform(&transform, -(pos_x + shake_offset_x), -(pos_y + shake_offset_y));
        al_scale_transform(&transform, zoom, zoom);
        al_translate_transform(&transform, view_w * 0.5f, view_h * 0.5f);
        al_use_transform(&transform);
    }

    static void reset_screen_space() {
        ALLEGRO_TRANSFORM identity;
        al_identity_transform(&identity);
        al_use_transform(&identity);
    }
};
