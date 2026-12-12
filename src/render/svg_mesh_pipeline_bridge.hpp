// src/render/svg_mesh_pipeline_bridge.hpp
#pragma once
#include "render/pipeline.hpp"
#include "components/bakery_actor_svg_mesh.hpp"
#include "components/media_sources.hpp"
#include "ecs_bits/spatial_easing.hpp"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <algorithm>
#include <cstdint>
#include <vector>

// Optional tag component if you want to separate world SVG meshes from crisp post-UI SVG meshes
struct UiSpaceSvgMesh {};

struct AllegroCompiledMesh {
    std::vector<ALLEGRO_VERTEX> vertices;
    std::vector<int>            indices;
    uint32_t                    revision = 0u;
    float                       effective_scale = 100.0f;
};

// Call once during startup (alongside al_init_primitives_addon())
inline bool init_allegro_svg_mesh_renderer() {
    return al_init_primitives_addon();
}

// Call during fixed/frame update after step_bakery_svg_meshes(...)
// Pass `pipeline.get_scale()` so mesh vertex sizes track render resolution scaling cleanly.
inline void sync_allegro_svg_meshes(entt::registry& reg,
                                    float base_pixels_per_unit = 100.0f,
                                    float render_scale = 1.0f) {
    const float effective_scale = std::max(base_pixels_per_unit, 1.0f) * std::max(render_scale, 0.05f);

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
            compiled.effective_scale == effective_scale &&
            !compiled.vertices.empty()) {
            continue;
        }

        compiled.vertices.clear();
        compiled.vertices.reserve(baked.mesh.vertices.size());

        const glm::vec3 center = 0.5f * (baked.mesh.bounds_min + baked.mesh.bounds_max);
        const float span_x = std::max(baked.mesh.bounds_max.x - baked.mesh.bounds_min.x, 1e-5f);
        const float span_y = std::max(baked.mesh.bounds_max.y - baked.mesh.bounds_min.y, 1e-5f);

        for (const glm::vec4& v : baked.mesh.vertices) {
            ALLEGRO_VERTEX av{};
            // Allegro 2D screen space has +Y pointing down; flip local +Y for upward world coordinates
            av.x = (v.x - center.x) * effective_scale;
            av.y = -(v.y - center.y) * effective_scale;
            av.z = v.z * effective_scale;
            av.u = ((v.x - baked.mesh.bounds_min.x) / span_x) * effective_scale;
            av.v = (1.0f - (v.y - baked.mesh.bounds_min.y) / span_y) * effective_scale;
            av.color = al_map_rgba_f(1.0f, 1.0f, 1.0f, 1.0f);
            compiled.vertices.push_back(av);
        }

        compiled.indices.clear();
        compiled.indices.reserve(baked.mesh.indices.size());
        for (uint32_t idx : baked.mesh.indices) {
            compiled.indices.push_back(static_cast<int>(idx));
        }

        compiled.revision = baked.revision;
        compiled.effective_scale = effective_scale;
    }
}

namespace detail {

template <typename Predicate>
void draw_compiled_meshes_filtered(entt::registry& reg,
                                   float position_scale,
                                   const Predicate& pred) {
    ALLEGRO_TRANSFORM prev_transform{};
    al_copy_transform(&prev_transform, al_get_current_transform());

    std::vector<ALLEGRO_VERTEX> tinted_verts;

    for (auto [entity, compiled] : reg.view<const AllegroCompiledMesh>().each()) {
        if (!pred(reg, entity)) continue;
        if (compiled.vertices.empty() || compiled.indices.size() < 3) continue;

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

        ALLEGRO_COLOR tint = al_map_rgba_f(1.0f, 1.0f, 1.0f, 1.0f);
        if (const auto* tl = reg.try_get<const VisualTintLayerComponent>(entity)) {
            tint = al_map_rgba_f(tl->color.r, tl->color.g, tl->color.b, tl->color.a);
        } else if (const auto* src = reg.try_get<const ActorRenderSource>(entity)) {
            tint = al_map_rgba_f(src->tint.r, src->tint.g, src->tint.b, src->tint.a);
        }

        tinted_verts.assign(compiled.vertices.begin(), compiled.vertices.end());
        for (auto& av : tinted_verts) {
            av.color = tint;
        }

        ALLEGRO_TRANSFORM xform{};
        al_identity_transform(&xform);
        al_scale_transform(&xform, scale.x, scale.y);
        al_rotate_transform(&xform, rot_rad);
        al_translate_transform(&xform, pos.x * position_scale, pos.y * position_scale);
        al_compose_transform(&xform, &prev_transform);
        al_use_transform(&xform);

        al_draw_indexed_prim(
            tinted_verts.data(),
            nullptr,
            nullptr,
            compiled.indices.data(),
            static_cast<int>(compiled.indices.size()),
            ALLEGRO_PRIM_TRIANGLE_LIST
        );
    }

    al_use_transform(&prev_transform);
}

} // namespace detail

// Draws world SVG meshes inside `fbo_scene` (receives post-processing passes)
inline void render_world_svg_meshes(entt::registry& reg, float position_scale = 1.0f) {
    detail::draw_compiled_meshes_filtered(reg, position_scale,
        [](const entt::registry& r, entt::entity e) {
            return !r.all_of<UiSpaceSvgMesh>(e);
        });
}

// Draws sharp UI SVG meshes in `draw_ui_fn` (after post-processing)
inline void render_ui_svg_meshes(entt::registry& reg, float position_scale = 1.0f) {
    detail::draw_compiled_meshes_filtered(reg, position_scale,
        [](const entt::registry& r, entt::entity e) {
            return r.all_of<UiSpaceSvgMesh>(e);
        });
}