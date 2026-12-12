#include "core/gpu_texture_format_selector.hpp"
#include <cstdint>
#include <span>

#ifdef ENGINE_USE_SDL3
#include <SDL3/SDL_gpu.h>

struct LoadedGpuTexture {
    SDL_GPUTexture*      texture      = nullptr;
    SDL_GPUTextureFormat format       = SDL_GPU_TEXTUREFORMAT_INVALID;
    uint32_t             width        = 0;
    uint32_t             height       = 0;
    uint32_t             mip_levels   = 0;
};

class Ktx2GpuLoader {
public:
    // Loads KTX2 memory buffer, transcodes if Basis Universal (ETC1S/UASTC), and uploads mips to SDL_GPU
    [[nodiscard]] static LoadedGpuTexture load_from_memory(
        SDL_GPUDevice* device,
        std::span<const uint8_t> ktx2_bytes,
        bool srgb = true,
        bool prefer_astc_first = true);

    static void release(SDL_GPUDevice* device, LoadedGpuTexture& tex) noexcept;
};
#endif