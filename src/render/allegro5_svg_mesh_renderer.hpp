// allegro5_svg_mesh_renderer.hpp
#pragma once
#include "components/bakery_actor_svg_mesh.hpp"
#include "components/media_sources.hpp"
#include "ecs_bits/spatial_easing.hpp"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

struct AllegroCompiledMesh {
    std::vector<ALLEGRO_VERTEX> vertices;
    std::vector<int>            indices;
    uint32_t                    revision = 0u;
    float                       pixels_per_world_unit = 100.0f;
};

inline void sync_allegro_svg_meshes(entt::registry& reg, float pixels_per_world_unit = 100.0f) {
    for (auto [entity, baked] : reg.view<const BakedSvgMeshOutput>().each()) {
        if (baked.status != SvgBakeryStatus::LoadedBaked &&
            baked.status != SvgBakeryStatus::BakedAtRuntime) {
            continue;
        }
        if (baked.mesh.vertices.empty() || baked.mesh.indices.empty()) {
            continue;
        }

        auto& compiled = reg.get_or_emplace<AllegroCompiledMesh>(entity);
        if (compiled.revision == baked.revision &&
            compiled.pixels_per_world_unit == pixels_per_world_unit &&
            !compiled.vertices.empty()) {
            continue;
        }

        compiled.vertices.clear();
        compiled.vertices.reserve(baked.mesh.vertices.size());

        // Center mesh around its bounding box center so rotation & scale pivot cleanly
        const glm::vec3 center = 0.5f * (baked.mesh.bounds_min + baked.mesh.bounds_max);
        const float scale_px = std::max(pixels_per_world_unit, 1.0f);

        for (const glm::vec4& v : baked.mesh.vertices) {
            ALLEGRO_VERTEX av{};
            // Note: in Allegro 2D screen space, +Y points downward; invert local +Y for upward world space
            av.x = (v.x - center.x) * scale_px;
            av.y = -(v.y - center.y) * scale_px;
            av.z = v.z * scale_px;
            // Optional UV mapping from normalized bounds
            const float span_x = std::max(baked.mesh.bounds_max.x - baked.mesh.bounds_min.x, 1e-5f);
            const float span_y = std::max(baked.mesh.bounds_max.y - baked.mesh.bounds_min.y, 1e-5f);
            av.u = ((v.x - baked.mesh.bounds_min.x) / span_x) * scale_px;
            av.v = (1.0f - (v.y - baked.mesh.bounds_min.y) / span_y) * scale_px;
            av.color = al_map_rgba_f(1.0f, 1.0f, 1.0f, 1.0f);
            compiled.vertices.push_back(av);
        }

        compiled.indices.clear();
        compiled.indices.reserve(baked.mesh.indices.size());
        for (uint32_t idx : baked.mesh.indices) {
            compiled.indices.push_back(static_cast<int>(idx));
        }

        compiled.revision = baked.revision;
        compiled.pixels_per_world_unit = pixels_per_world_unit;
    }
}

inline void render_allegro_svg_meshes(entt::registry& reg) {
    ALLEGRO_TRANSFORM prev_transform{};
    al_copy_transform(&prev_transform, al_get_current_transform());

    for (auto [entity, compiled] : reg.view<const AllegroCompiledMesh>().each()) {
        if (compiled.vertices.empty() || compiled.indices.size() < 3) {
            continue;
        }

        // Resolve position, scale, and rotation from WorldSpatial2D or Spatial2D
        glm::vec2 pos{0.0f, 0.0f};
        glm::vec2 scale{1.0f, 1.0f};
        float rot_rad = 0.0f;

        if (const auto* ws = reg.try_get<const WorldSpatial2D>(entity)) {
            pos = ws->world_pos;
            scale = ws->world_scale;
            rot_rad = ws->world_rotation_rad;
        } else if (const auto* sp = reg.try_get<const Spatial2D>(entity)) {
            pos = sp->pos;
            scale = sp->scale;
            rot_rad = sp->rotation_rad;
        }

        // Resolve tint from VisualTintLayerComponent or ActorRenderSource
        ALLEGRO_COLOR tint = al_map_rgba_f(1.0f, 1.0f, 1.0f, 1.0f);
        if (const auto* tl = reg.try_get<const VisualTintLayerComponent>(entity)) {
            tint = al_map_rgba_f(tl->color.r, tl->color.g, tl->color.b, tl->color.a);
        } else if (const auto* src = reg.try_get<const ActorRenderSource>(entity)) {
            tint = al_map_rgba_f(src->tint.r, src->tint.g, src->tint.b, src->tint.a);
        }

        // Apply per-vertex tint cleanly without mutating cached base vertices
        std::vector<ALLEGRO_VERTEX> tinted_verts = compiled.vertices;
        for (auto& av : tinted_verts) {
            av.color = tint;
        }

        ALLEGRO_TRANSFORM xform{};
        al_identity_transform(&xform);
        al_scale_transform(&xform, scale.x, scale.y);
        al_rotate_transform(&xform, rot_rad);
        al_translate_transform(&xform, pos.x, pos.y);
        al_compose_transform(&xform, &prev_transform);
        al_use_transform(&xform);

        al_draw_indexed_prim(
            tinted_verts.data(),
            nullptr,                      // Default ALLEGRO_VERTEX_DECL
            nullptr,                      // Untextured prim (pass ALLEGRO_BITMAP* if textured)
            compiled.indices.data(),
            static_cast<int>(compiled.indices.size()),
            ALLEGRO_PRIM_TRIANGLE_LIST
        );
    }

    al_use_transform(&prev_transform);
}