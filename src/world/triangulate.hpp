#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <vector>
#include <cmath>
#include <algorithm>
#include "world/components.hpp"
#include "ui/theme.hpp"

struct TriMeshConfig {
    float connect_radius = 210.0f;
    float audio_boost = 0.25f;
    bool fill_triangles = false;
    float line_alpha = 0.75f;
    float fill_alpha = 0.14f;
};

namespace world_triangulate {

/// Applies radial attraction (strength > 0) or repulsion shockwave (strength < 0) around (px, py)
template <typename Tag>
inline void apply_pointer_force(entt::registry& reg, float px, float py, float strength, float dt, float max_range = 650.0f) {
    for (auto [ent, tr, rb] : reg.view<Tag, Transform, RigidBody>().each()) {
        float dx = px - tr.x;
        float dy = py - tr.y;
        float dist = std::hypot(dx, dy);
        if (dist > max_range) continue;

        float safe_dist = std::max(36.0f, dist);
        float falloff = 1.0f - (dist / max_range);
        rb.vx += (dx / safe_dist) * strength * falloff * dt;
        rb.vy += (dy / safe_dist) * strength * falloff * dt;
    }
}

/// Renders an audio-reactive proximity line & triangle mesh connecting all entities with Tag
template <typename Tag>
inline void render_mesh(entt::registry& reg, std::vector<Transform>& scratch_nodes,
                        const NeoTheme& t, float smooth_bass, const TriMeshConfig& cfg = {}) {
    scratch_nodes.clear();
    for (auto [ent, tr] : reg.view<Tag, Transform>().each()) {
        scratch_nodes.push_back(tr);
    }

    float max_r = cfg.connect_radius * (1.0f + smooth_bass * cfg.audio_boost);
    float max_r_sq = max_r * max_r;
    const size_t n = scratch_nodes.size();

    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            float dx_ij = scratch_nodes[j].x - scratch_nodes[i].x;
            float dy_ij = scratch_nodes[j].y - scratch_nodes[i].y;
            float d_ij_sq = dx_ij * dx_ij + dy_ij * dy_ij;
            if (d_ij_sq > max_r_sq) continue;

            float alpha = 1.0f - (std::sqrt(d_ij_sq) / max_r);
            ALLEGRO_COLOR line_col = al_map_rgba_f(t.bg.r, t.bg.g, t.bg.b, alpha * cfg.line_alpha);
            al_draw_line(scratch_nodes[i].x, scratch_nodes[i].y,
                         scratch_nodes[j].x, scratch_nodes[j].y,
                         line_col, 1.0f + smooth_bass * 2.0f);

            if (cfg.fill_triangles) {
                for (size_t k = j + 1; k < n; ++k) {
                    float dx_ik = scratch_nodes[k].x - scratch_nodes[i].x;
                    float dy_ik = scratch_nodes[k].y - scratch_nodes[i].y;
                    float dx_jk = scratch_nodes[k].x - scratch_nodes[j].x;
                    float dy_jk = scratch_nodes[k].y - scratch_nodes[j].y;

                    if ((dx_ik * dx_ik + dy_ik * dy_ik) <= max_r_sq &&
                        (dx_jk * dx_jk + dy_jk * dy_jk) <= max_r_sq) {
                        ALLEGRO_COLOR tri_fill = al_map_rgba_f(t.bg.r, t.bg.g, t.bg.b, alpha * cfg.fill_alpha);
                        al_draw_filled_triangle(scratch_nodes[i].x, scratch_nodes[i].y,
                                                scratch_nodes[j].x, scratch_nodes[j].y,
                                                scratch_nodes[k].x, scratch_nodes[k].y, tri_fill);
                    }
                }
            }
        }
    }
}

} // namespace world_triangulate
