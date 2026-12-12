// src/core/gpu_texture_format_selector.hpp
#pragma once
#include <cstdint>

#ifdef ENGINE_USE_SDL3
#include <SDL3/SDL_gpu.h>
#endif

enum class BasisTranscodeTarget : uint8_t {
    Astc4x4,
    Bc7,
    Rgba8
};

#ifdef ENGINE_USE_SDL3
struct SelectedGpuTextureFormat {
    SDL_GPUTextureFormat sdl_format     = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    BasisTranscodeTarget basis_target   = BasisTranscodeTarget::Rgba8;
    bool                 is_block_4x4   = false;
    uint32_t             bytes_per_block_or_px = 4u;
};

// Queries SDL_GPUDevice to choose ASTC 4x4, BC7, or RGBA8 fallback
[[nodiscard]] inline SelectedGpuTextureFormat select_ktx2_texture_format(
    SDL_GPUDevice* device,
    bool srgb = true,
    bool prefer_astc_first = true) noexcept
{
    constexpr SDL_GPUTextureType    kType  = SDL_GPU_TEXTURETYPE_2D;
    constexpr SDL_GPUTextureUsageFlags kUsage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

    const SDL_GPUTextureFormat astc_fmt = srgb
        ? SDL_GPU_TEXTUREFORMAT_ASTC_4x4_UNORM_SRGB
        : SDL_GPU_TEXTUREFORMAT_ASTC_4x4_UNORM;

    const SDL_GPUTextureFormat bc7_fmt = srgb
        ? SDL_GPU_TEXTUREFORMAT_BC7_UNORM_SRGB
        : SDL_GPU_TEXTUREFORMAT_BC7_UNORM;

    const SDL_GPUTextureFormat rgba_fmt = srgb
        ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB
        : SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

    auto supports = [&](SDL_GPUTextureFormat fmt) -> bool {
        return device && SDL_GPUTextureSupportsFormat(device, fmt, kType, kUsage);
    };

    if (prefer_astc_first) {
        if (supports(astc_fmt)) {
            return SelectedGpuTextureFormat{astc_fmt, BasisTranscodeTarget::Astc4x4, true, 16u};
        }
        if (supports(bc7_fmt)) {
            return SelectedGpuTextureFormat{bc7_fmt, BasisTranscodeTarget::Bc7, true, 16u};
        }
    } else {
        if (supports(bc7_fmt)) {
            return SelectedGpuTextureFormat{bc7_fmt, BasisTranscodeTarget::Bc7, true, 16u};
        }
        if (supports(astc_fmt)) {
            return SelectedGpuTextureFormat{astc_fmt, BasisTranscodeTarget::Astc4x4, true, 16u};
        }
    }

    return SelectedGpuTextureFormat{rgba_fmt, BasisTranscodeTarget::Rgba8, false, 4u};
}
#endif