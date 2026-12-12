// @title: ecs.svg_hybrid_lod
#pragma once
#include "components/bakery_actor_svg_bitmap.hpp"
#include "components/bakery_actor_svg_mesh.hpp"
#include "components/state_machine.hpp"
#include <entt/entt.hpp>
#include <algorithm>
#include <cstdint>
#include <unordered_set>

enum class ActiveSvgVisualMode : uint8_t {
    Bitmap = 0, // Prefer BakedSvgBitmapOutput
    Mesh   = 1  // Prefer BakedSvgMeshOutput
};

enum class SvgLodPolicy : uint8_t {
    ZoomThreshold = 0, // Switch to Mesh when zoom/scale >= mesh_zoom_threshold, else Bitmap
    FsmState      = 1, // Switch to Mesh when FsmState::current_state is in mesh_states, else Bitmap
    ZoomOrState   = 2  // Switch to Mesh if EITHER zoom threshold OR active FSM state matches
};

struct SvgHybridModeComponent {
    SvgLodPolicy policy = SvgLodPolicy::ZoomOrState;

    // Zoom / camera proximity metric (e.g. camera zoom, scale, or 1.0 / distance)
    float current_zoom        = 1.0f;
    float mesh_zoom_threshold = 1.75f;
    float hysteresis_band     = 0.15f; // Prevents rapid mode flapping right on the boundary

    // Optional FSM states that force high-detail mesh mode (e.g. "Inspect", "Morph", "Dash")
    std::unordered_set<uint32_t> mesh_states{};

    ActiveSvgVisualMode active_mode = ActiveSvgVisualMode::Bitmap;
    bool                mode_changed_this_frame = false;
};

/// Evaluates whether an entity should use Mesh or Bitmap right now
[[nodiscard]] inline ActiveSvgVisualMode evaluate_desired_svg_mode(
    const entt::registry& reg,
    entt::entity entity,
    const SvgHybridModeComponent& cfg) noexcept
{
    const bool state_wants_mesh = [&]() -> bool {
        if (cfg.policy != SvgLodPolicy::FsmState && cfg.policy != SvgLodPolicy::ZoomOrState) {
            return false;
        }
        const auto* fsm = reg.try_get<const FsmState>(entity);
        if (!fsm) return false;
        return cfg.mesh_states.contains(fsm->current_state);
    }();

    const bool zoom_wants_mesh = [&]() -> bool {
        if (cfg.policy != SvgLodPolicy::ZoomThreshold && cfg.policy != SvgLodPolicy::ZoomOrState) {
            return false;
        }
        const float h = std::max(cfg.hysteresis_band, 0.0f);
        // Apply hysteresis depending on current mode so hovering near threshold doesn't thrash
        const float threshold = (cfg.active_mode == ActiveSvgVisualMode::Bitmap)
            ? (cfg.mesh_zoom_threshold + h * 0.5f)
            : std::max(0.0f, cfg.mesh_zoom_threshold - h * 0.5f);
        return cfg.current_zoom >= threshold;
    }();

    if (cfg.policy == SvgLodPolicy::FsmState) {
        return state_wants_mesh ? ActiveSvgVisualMode::Mesh : ActiveSvgVisualMode::Bitmap;
    }
    if (cfg.policy == SvgLodPolicy::ZoomThreshold) {
        return zoom_wants_mesh ? ActiveSvgVisualMode::Mesh : ActiveSvgVisualMode::Bitmap;
    }
    return (state_wants_mesh || zoom_wants_mesh)
        ? ActiveSvgVisualMode::Mesh
        : ActiveSvgVisualMode::Bitmap;
}

// Updates `active_mode` and ensures the newly selected source is marked `dirty` if not yet baked.
// Call this BEFORE `step_bakery_svg_meshes` and `step_bakery_svg_bitmaps`.
inline void step_svg_hybrid_lod(entt::registry& reg) {
    for (auto [entity, hybrid] : reg.view<SvgHybridModeComponent>().each()) {
        hybrid.mode_changed_this_frame = false;

        const ActiveSvgVisualMode desired = evaluate_desired_svg_mode(reg, entity, hybrid);
        if (desired != hybrid.active_mode) {
            hybrid.active_mode = desired;
            hybrid.mode_changed_this_frame = true;
        }

        if (hybrid.active_mode == ActiveSvgVisualMode::Mesh) {
            if (auto* mesh_src = reg.try_get<BakerySvgMeshSource>(entity)) {
                const auto* mesh_out = reg.try_get<const BakedSvgMeshOutput>(entity);
                const bool has_ready_mesh = mesh_out &&
                    (mesh_out->status == SvgBakeryStatus::LoadedBaked ||
                     mesh_out->status == SvgBakeryStatus::BakedAtRuntime) &&
                    !mesh_out->mesh.vertices.empty();

                if (!has_ready_mesh && mesh_out?.status != SvgBakeryStatus::Failed) {
                    mesh_src->dirty = true;
                }
            }
        } else {
            if (auto* bmp_src = reg.try_get<BakerySvgBitmapSource>(entity)) {
                const auto* bmp_out = reg.try_get<const BakedSvgBitmapOutput>(entity);
                const bool has_ready_bmp = bmp_out &&
                    (bmp_out->status == SvgBakeryStatus::LoadedBaked ||
                     bmp_out->status == SvgBakeryStatus::BakedAtRuntime) &&
                    !bmp_out->bitmap.rgba_pixels.empty();

                if (!has_ready_bmp && bmp_out?.status != SvgBakeryStatus::Failed) {
                    bmp_src->dirty = true;
                }
            }
        }
    }
}
