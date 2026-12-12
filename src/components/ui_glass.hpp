// @tag: COMPONENT // UI GLASS AURORA
// @title: UiGlassAuroraParams & FocusNode
// @desc: Zero-copy 16-byte-aligned EnTT component matching UiGlassAuroraPush Slang UBO layout.
#pragma once

#include <allegro5/allegro.h>
#include <entt/entt.hpp>
#include <array>
#include <cstdint>
#include <span>

/// Interactive focus & hover state attached to any UI panel or widget entity.
struct FocusNode {
    uint32_t tab_order = 0;
    bool focused       = false;
    bool hovered       = false;
    float focus_blend  = 0.0f; // Smoothly interpolated [0.0 .. 1.0] for rim boost
};

/// 16-byte-aligned POD matching Slang `UiGlassAuroraPush` (`ConstantBuffer` / push constant).
/// Can be uploaded zero-copy via `std::as_bytes(std::span{&comp, 1})`.
struct alignas(16) UiGlassAuroraParams {
    std::array<float, 16> mvp = {
        1,0,0,0,  0,1,0,0,  0,0,1,0,  0,0,0,1
    };
    std::array<float, 4> glass_tint          = { 0.94f, 0.94f, 0.92f, 0.72f };
    std::array<float, 4> aurora_top_color    = { 0.85f, 0.92f, 0.95f, 1.0f };
    std::array<float, 4> aurora_bottom_color = { 0.25f, 0.30f, 0.34f, 1.0f };

    float time_sec         = 0.0f;
    float curvature        = 0.0f;
    float refraction_uv    = 0.006f;
    float fresnel_power    = 3.0f;

    float fresnel_strength = 0.45f;
    float aurora_intensity = 0.28f;
    float aurora_speed     = 0.25f;
    float panel_alpha      = 0.92f;

    uint32_t band_count       = 3u;
    uint32_t has_panel_tex    = 0u;
    uint32_t has_backdrop_tex = 1u;
    uint32_t focused_boost    = 0u;

    /// Zero-copy raw byte view for Vulkan/Metal/SDL3 GPU UBO or push-constant upload.
    [[nodiscard]] std::span<const std::byte> as_bytes() const noexcept {
        return std::as_bytes(std::span{ this, 1 });
    }
};

static_assert(sizeof(UiGlassAuroraParams) == 160, "Must match Slang UiGlassAuroraPush 160-byte layout");
