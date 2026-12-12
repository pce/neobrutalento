#pragma once
#include "components/svg_bakery_common.hpp"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Backend-agnostic triangulated SVG mesh payload
struct CpuBakedSvgMesh {
    std::vector<glm::vec4> vertices; // xyz = local position, w = curve/layer param
    std::vector<uint32_t>  indices;
    glm::vec3              bounds_min{0.0f};
    glm::vec3              bounds_max{0.0f};
};

// Component attached to an actor that wants an SVG converted/baked to a mesh
struct BakerySvgMeshSource {
    std::string   svg_uri;                 // e.g. "assets://svg/actor_body.svg"
    std::string   baked_pmesh_uri;         // e.g. "assets://pmesh/actor_body.pmesh"
    SvgBakePolicy policy               = SvgBakePolicy::LoadBakedOrBake;

    float         target_world_height  = 2.0f;
    uint32_t      subdivs_per_cubic    = 16u;
    bool          extrude_3d           = false;
    float         extrude_depth        = 0.15f;
    bool          dirty                = true;
};

// Output component populated once baked or loaded (consumable by Allegro 5 or SDL_GPU)
struct BakedSvgMeshOutput {
    CpuBakedSvgMesh mesh{};
    SvgBakeryStatus status = SvgBakeryStatus::Idle;
    std::string     message;
    uint32_t        revision = 0u;
};

// Pluggable backend hooks injected at startup:
// 1) Try loading pre-baked .pmesh (returns true if found and valid)
using LoadPrebakedPmeshFn = std::function<bool(
    const std::string& pmesh_uri,
    CpuBakedSvgMesh& out_mesh
)>;

// 2) Triangulate SVG at runtime (LunaSVG) and optionally save to `pmesh_uri` when writable
using BakeSvgToMeshFn = std::function<bool(
    const BakerySvgMeshSource& spec,
    bool save_to_disk,
    CpuBakedSvgMesh& out_mesh,
    std::string& out_error
)>;

inline void step_bakery_svg_meshes(entt::registry& reg,
                                   const LoadPrebakedPmeshFn& load_prebaked,
                                   const BakeSvgToMeshFn& bake_runtime,
                                   bool filesystem_writable = true) {
    for (auto [entity, spec] : reg.view<BakerySvgMeshSource>().each()) {
        if (!spec.dirty) continue;

        auto& out = reg.get_or_emplace<BakedSvgMeshOutput>(entity);
        out.status = SvgBakeryStatus::Queued;

        // 1. Check pre-baked .pmesh first when allowed by policy
        const bool can_use_prebaked =
            (spec.policy == SvgBakePolicy::LoadBakedOrBake ||
             spec.policy == SvgBakePolicy::RequirePrebakedOnly) &&
            !spec.baked_pmesh_uri.empty() &&
            static_cast<bool>(load_prebaked);

        if (can_use_prebaked && load_prebaked(spec.baked_pmesh_uri, out.mesh)) {
            out.status   = SvgBakeryStatus::LoadedBaked;
            out.message  = "Loaded pre-baked mesh: " + spec.baked_pmesh_uri;
            out.revision += 1u;
            spec.dirty   = false;
            continue;
        }

        if (spec.policy == SvgBakePolicy::RequirePrebakedOnly) {
            out.status  = SvgBakeryStatus::Failed;
            out.message = "Pre-baked mesh missing (RequirePrebakedOnly): " + spec.baked_pmesh_uri;
            spec.dirty  = false;
            continue;
        }

        // 2. Fallback: bake from SVG at runtime (and persist .pmesh if writable & requested)
        if (!bake_runtime) {
            out.status  = SvgBakeryStatus::Failed;
            out.message = "No runtime SVG mesh baker bound";
            spec.dirty  = false;
            continue;
        }

        const bool should_save = filesystem_writable &&
            !spec.baked_pmesh_uri.empty() &&
            (spec.policy == SvgBakePolicy::LoadBakedOrBake ||
             spec.policy == SvgBakePolicy::ForceRebakeAndSave);

        std::string err;
        if (bake_runtime(spec, should_save, out.mesh, err)) {
            out.status   = SvgBakeryStatus::BakedAtRuntime;
            out.message  = should_save ? ("Baked & saved: " + spec.baked_pmesh_uri) : "Baked in memory";
            out.revision += 1u;
        } else {
            out.status  = SvgBakeryStatus::Failed;
            out.message = err.empty() ? ("SVG mesh bake failed: " + spec.svg_uri) : err;
        }

        spec.dirty = false;
    }
}