// @tag: RENDER // 2D POINT LIGHTING
// @title: render_lighting::sync_point_lights
// @desc: Packs active EnTT Transform + PointLight entities into screen-space uniform arrays for pp_lighting.glsl.
#pragma once

#include <allegro5/allegro.h>
#include <entt/entt.hpp>
#include <algorithm>
#include "render/pipeline.hpp"
#include "shader/shader_loader.hpp"
#include "render/fx_presets.hpp"
#include "gfx/cam.hpp"

/// World-space 2D radial light component attached to any EnTT entity.
struct PointLight {
    float radius = 260.0f;
    float intensity = 0.85f;
    float flicker = 0.0f;
    ALLEGRO_COLOR color = { 1.0f, 1.0f, 1.0f, 1.0f };
    bool enabled = true;
};

namespace render_lighting {

constexpr int kMaxLights = 16;

/// Registers the `"lighting"` post-processing pass onto `pipeline` (call during `on_init`).
inline bool register_pass(RenderPipeline& pipeline, AssetManager& assets,
                          ShaderBackend backend = ShaderLoader::default_backend()) {
    if (auto* sh = ShaderLoader::load(assets, ShaderDomain::Pp, "pp_lighting.glsl", "vert_default.glsl", backend)) {
        pipeline.add_pass("lighting", sh, { {"uAmbient", 1.0f} });
        return true;
    }
    return false;
}

/// Projects active `PointLight` entities through `cam` and binds their arrays to the `"lighting"` shader.
/// Call inside `on_update` (or right before `pipeline.execute`) while the display context is active.
inline void sync_point_lights(RenderPipeline& pipeline, entt::registry& reg,
                              const Camera& cam, float ambient_level) {
    PostPass* pass = render_fx::find_pass(pipeline, "lighting");
    if (!pass || !pass->shader) return;

    pass->enabled = true;
    render_fx::set_param(pipeline, "lighting", "uAmbient", ambient_level);

    float pos_arr[kMaxLights * 2]{};
    float col_arr[kMaxLights * 3]{};
    float prm_arr[kMaxLights * 3]{};
    int count = 0;

    for (auto [ent, tr, pl] : reg.view<Transform, PointLight>().each()) {
        if (!pl.enabled || count >= kMaxLights) continue;

        // World-space -> Screen-space pixel transform matching Camera::apply_2d()
        float sx = (tr.x - cam.pos_x) * cam.zoom + cam.view_w * 0.5f;
        float sy = (tr.y - cam.pos_y) * cam.zoom + cam.view_h * 0.5f;
        float sr = pl.radius * cam.zoom;

        // Cull lights completely outside the viewport
        if (sx + sr < 0.0f || sx - sr > cam.view_w || sy + sr < 0.0f || sy - sr > cam.view_h) {
            continue;
        }

        pos_arr[count * 2 + 0] = sx;
        pos_arr[count * 2 + 1] = sy;

        col_arr[count * 3 + 0] = pl.color.r;
        col_arr[count * 3 + 1] = pl.color.g;
        col_arr[count * 3 + 2] = pl.color.b;

        prm_arr[count * 3 + 0] = sr;
        prm_arr[count * 3 + 1] = pl.intensity;
        prm_arr[count * 3 + 2] = pl.flicker;
        ++count;
    }

    al_use_shader(pass->shader);
    al_set_shader_int("uLightCount", count);
    if (count > 0) {
        al_set_shader_float_vector("uLightPos",    2, pos_arr, count);
        al_set_shader_float_vector("uLightColor",  3, col_arr, count);
        al_set_shader_float_vector("uLightParams", 3, prm_arr, count);
    }
    al_use_shader(nullptr);
}

} // namespace render_lighting
