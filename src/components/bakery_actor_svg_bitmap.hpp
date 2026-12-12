#pragma once
#include "components/svg_bakery_common.hpp"
#include <entt/entt.hpp>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Backend-agnostic RGBA8 bitmap buffer (uploadable to ALLEGRO_BITMAP* or SDL_GPUTexture*)
struct CpuBakedSvgBitmap {
    std::vector<uint8_t> rgba_pixels; // width * height * 4 bytes (little-endian RGBA8)
    uint32_t             width  = 0u;
    uint32_t             height = 0u;
};

// Component attached to an actor that wants an SVG rasterized/baked at a target resolution
struct BakerySvgBitmapSource {
    std::string   svg_uri;               // e.g. "assets://svg/icon_badge.svg"
    std::string   baked_bitmap_uri;      // e.g. "assets://baked_tex/icon_badge_256x256.png"
    SvgBakePolicy policy        = SvgBakePolicy::LoadBakedOrBake;

    uint32_t      width_px      = 256u;  // Target raster width in pixels
    uint32_t      height_px     = 256u;  // Target raster height in pixels
    float         dpi_scale     = 1.0f;  // e.g. 2.0f on Retina/HiDPI -> 512x512 effective
    uint32_t      bg_rgba       = 0x00000000u; // Transparent background by default
    bool          dirty         = true;

    [[nodiscard]] uint32_t effective_width() const noexcept {
        const float w = static_cast<float>(width_px) * (dpi_scale > 0.0f ? dpi_scale : 1.0f);
        return w >= 1.0f ? static_cast<uint32_t>(w + 0.5f) : 1u;
    }

    [[nodiscard]] uint32_t effective_height() const noexcept {
        const float h = static_cast<float>(height_px) * (dpi_scale > 0.0f ? dpi_scale : 1.0f);
        return h >= 1.0f ? static_cast<uint32_t>(h + 0.5f) : 1u;
    }
};

// Output component consumed by Allegro 5 (al_lock_bitmap) or SDL_GPU (SDL_UploadToGPUTexture)
struct BakedSvgBitmapOutput {
    CpuBakedSvgBitmap bitmap{};
    SvgBakeryStatus   status = SvgBakeryStatus::Idle;
    std::string       message;
    uint32_t          revision = 0u;
};

using LoadPrebakedBitmapFn = std::function<bool(
    const std::string& bitmap_uri,
    uint32_t expected_w,
    uint32_t expected_h,
    CpuBakedSvgBitmap& out_bitmap
)>;

using BakeSvgToBitmapFn = std::function<bool(
    const BakerySvgBitmapSource& spec,
    bool save_to_disk,
    CpuBakedSvgBitmap& out_bitmap,
    std::string& out_error
)>;

inline void step_bakery_svg_bitmaps(entt::registry& reg,
                                    const LoadPrebakedBitmapFn& load_prebaked,
                                    const BakeSvgToBitmapFn& bake_runtime,
                                    bool filesystem_writable = true) {
    for (auto [entity, spec] : reg.view<BakerySvgBitmapSource>().each()) {
        if (!spec.dirty) continue;

        auto& out = reg.get_or_emplace<BakedSvgBitmapOutput>(entity);
        out.status = SvgBakeryStatus::Queued;

        const uint32_t target_w = spec.effective_width();
        const uint32_t target_h = spec.effective_height();

        // 1. Try pre-baked bitmap first (ideal for WASM builds without SVG runtime)
        const bool can_use_prebaked =
            (spec.policy == SvgBakePolicy::LoadBakedOrBake ||
             spec.policy == SvgBakePolicy::RequirePrebakedOnly) &&
            !spec.baked_bitmap_uri.empty() &&
            static_cast<bool>(load_prebaked);

        if (can_use_prebaked && load_prebaked(spec.baked_bitmap_uri, target_w, target_h, out.bitmap)) {
            out.status   = SvgBakeryStatus::LoadedBaked;
            out.message  = "Loaded pre-baked bitmap: " + spec.baked_bitmap_uri;
            out.revision += 1u;
            spec.dirty   = false;
            continue;
        }

        if (spec.policy == SvgBakePolicy::RequirePrebakedOnly) {
            out.status  = SvgBakeryStatus::Failed;
            out.message = "Pre-baked bitmap missing (RequirePrebakedOnly): " + spec.baked_bitmap_uri;
            spec.dirty  = false;
            continue;
        }

        // 2. Fallback: rasterize SVG at (target_w x target_h) in memory & optionally save
        if (!bake_runtime) {
            out.status  = SvgBakeryStatus::Failed;
            out.message = "No runtime SVG bitmap baker bound";
            spec.dirty  = false;
            continue;
        }

        const bool should_save = filesystem_writable &&
            !spec.baked_bitmap_uri.empty() &&
            (spec.policy == SvgBakePolicy::LoadBakedOrBake ||
             spec.policy == SvgBakePolicy::ForceRebakeAndSave);

        std::string err;
        if (bake_runtime(spec, should_save, out.bitmap, err)) {
            out.status   = SvgBakeryStatus::BakedAtRuntime;
            out.message  = should_save ? ("Rasterized & saved: " + spec.baked_bitmap_uri) : "Rasterized in memory";
            out.revision += 1u;
        } else {
            out.status  = SvgBakeryStatus::Failed;
            out.message = err.empty() ? ("SVG bitmap bake failed: " + spec.svg_uri) : err;
        }

        spec.dirty = false;
    }
}