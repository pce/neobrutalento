// @tag: GFX // MATERIAL SURFACE
// @title: MaterialSurface & PlaybackComponent
// @desc:  unified texture/video surface component with UV tiling, offset, tint, and optional custom shader.
#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <cstdint>
#include <string>

enum class SurfaceSourceKind : uint8_t {
    StaticImage = 0,
    Ktx2Texture,
    VideoStream
};

/// Unified texture/video surface attached to any EnTT entity (mirrors Unity Material/Texture params).
struct MaterialSurface {
    ALLEGRO_BITMAP* bitmap = nullptr;
    SurfaceSourceKind kind = SurfaceSourceKind::StaticImage;

    // World-space quad dimensions (if <= 0, falls back to bitmap pixel dimensions)
    float width  = 0.0f;
    float height = 0.0f;

    // Unity-style Texture Scale & Offset (ST) + Tint
    float uv_scale_x  = 1.0f;
    float uv_scale_y  = 1.0f;
    float uv_offset_x = 0.0f;
    float uv_offset_y = 0.0f;
    ALLEGRO_COLOR tint = { 1.0f, 1.0f, 1.0f, 1.0f };

    // Optional world-space material shader (e.g., dissolve, hologram, video CRT)
    ALLEGRO_SHADER* custom_shader = nullptr;
    float param_a = 0.0f;
    float param_b = 0.0f;
    bool tile_wrap = false;
    bool draw_shadow = false;
};

/// Playback transport state for entities driven by `VideoDecoderFeeder`.
struct PlaybackComponent {
    bool playing = true;
    bool loop    = true;
    float speed  = 1.0f;
    uint64_t current_pts_ms = 0;
};

namespace material_gfx {

/// Renders a `MaterialSurface` onto a world-space quad centered at `(cx, cy)` with size `(w, h)`.
inline void draw_surface_quad(const MaterialSurface& surf, float cx, float cy, float w, float h, float time_sec = 0.0f) {
    if (!surf.bitmap) return;

    float bw = static_cast<float>(al_get_bitmap_width(surf.bitmap));
    float bh = static_cast<float>(al_get_bitmap_height(surf.bitmap));
    if (bw <= 0.0f || bh <= 0.0f) return;

    float x0 = cx - w * 0.5f;
    float y0 = cy - h * 0.5f;
    float x1 = cx + w * 0.5f;
    float y1 = cy + h * 0.5f;

    float u0 = surf.uv_offset_x * bw;
    float v0 = surf.uv_offset_y * bh;
    float u1 = (surf.uv_offset_x + surf.uv_scale_x) * bw;
    float v1 = (surf.uv_offset_y + surf.uv_scale_y) * bh;

    if (surf.custom_shader) {
        al_use_shader(surf.custom_shader);
        al_set_shader_float("iTime", time_sec);
        al_set_shader_float("uParamA", surf.param_a);
        al_set_shader_float("uParamB", surf.param_b);
    }

    ALLEGRO_VERTEX verts[4] = {
        { x0, y0, 0.0f, u0, v0, surf.tint },
        { x1, y0, 0.0f, u1, v0, surf.tint },
        { x0, y1, 0.0f, u0, v1, surf.tint },
        { x1, y1, 0.0f, u1, v1, surf.tint }
    };
    al_draw_prim(verts, nullptr, surf.bitmap, 0, 4, ALLEGRO_PRIM_TRIANGLE_STRIP);

    if (surf.custom_shader) {
        al_use_shader(nullptr);
    }
}

} // namespace material_gfx
