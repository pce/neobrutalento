#pragma once
#include <allegro5/allegro.h>
#include <vector>
#include <string_view>
#include <algorithm>
#include <cmath>
#include "gfx/cam.hpp"

struct ParallaxLayer {
    std::string_view name;
    ALLEGRO_BITMAP* texture = nullptr; // Non-owning pointer
    float scroll_x = 0.5f;
    float scroll_y = 0.5f;
    float z_depth = 0.0f;
    float auto_drift_x = 0.0f;
    float drift_accum_x = 0.0f;
    bool tile_x = true;
    bool tile_y = false;
    bool visible = true;
};

struct ParallaxSystem {
    std::vector<ParallaxLayer> layers;

    void add_layer(ParallaxLayer layer) {
        layers.push_back(layer);
        std::sort(layers.begin(), layers.end(), [](const ParallaxLayer& a, const ParallaxLayer& b) {
            return a.z_depth < b.z_depth;
        });
    }

    void add_layer(std::string_view name, ALLEGRO_BITMAP* tex, float scroll_factor, float z_depth) {
        add_layer(ParallaxLayer{
            .name = name,
            .texture = tex,
            .scroll_x = scroll_factor,
            .scroll_y = scroll_factor,
            .z_depth = z_depth
        });
    }

    void update(float dt) {
        for (auto& l : layers) {
            l.drift_accum_x += l.auto_drift_x * dt;
        }
    }

    void render(const Camera& cam) const {
        Camera::reset_screen_space();

        for (const auto& l : layers) {
            if (!l.visible || !l.texture) continue;

            float tex_w = static_cast<float>(al_get_bitmap_width(l.texture));
            float tex_h = static_cast<float>(al_get_bitmap_height(l.texture));
            if (tex_w <= 0.0f || tex_h <= 0.0f) continue;

            float raw_x = -(cam.pos_x * l.scroll_x) + l.drift_accum_x;
            float raw_y = -(cam.pos_y * l.scroll_y);

            float start_x = l.tile_x ? (std::fmod(raw_x, tex_w) - (raw_x > 0.0f ? tex_w : 0.0f)) : raw_x;
            float start_y = l.tile_y ? (std::fmod(raw_y, tex_h) - (raw_y > 0.0f ? tex_h : 0.0f)) : raw_y;

            float end_x = l.tile_x ? (cam.view_w + tex_w) : (start_x + tex_w);
            float end_y = l.tile_y ? (cam.view_h + tex_h) : (start_y + tex_h);

            for (float y = start_y; y < end_y; y += tex_h) {
                for (float x = start_x; x < end_x; x += tex_w) {
                    al_draw_bitmap(l.texture, x, y, 0);
                }
            }
        }
    }
};
