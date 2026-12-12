
#include "core/gfx/ktx2_gpu_loader.hpp"
#include <ktx.h>
#include <SDL3/SDL_log.h>
#include <algorithm>
#include <cstring>

namespace {

ktx_transcode_fmt_e to_ktx_transcode_format(BasisTranscodeTarget target) noexcept {
    switch (target) {
        case BasisTranscodeTarget::Astc4x4: return KTX_TTF_ASTC_4x4_RGBA;
        case BasisTranscodeTarget::Bc7:     return KTX_TTF_BC7_RGBA;
        case BasisTranscodeTarget::Rgba8:
        default:                            return KTX_TTF_RGBA32;
    }
}

uint32_t calc_mip_byte_size(const SelectedGpuTextureFormat& chosen,
                            uint32_t mip_w,
                            uint32_t mip_h) noexcept {
    const uint32_t w = std::max(mip_w, 1u);
    const uint32_t h = std::max(mip_h, 1u);
    if (chosen.is_block_4x4) {
        const uint32_t blocks_x = (w + 3u) / 4u;
        const uint32_t blocks_y = (h + 3u) / 4u;
        return blocks_x * blocks_y * chosen.bytes_per_block_or_px;
    }
    return w * h * chosen.bytes_per_block_or_px;
}

} // namespace

LoadedGpuTexture Ktx2GpuLoader::load_from_memory(
    SDL_GPUDevice* device,
    std::span<const uint8_t> ktx2_bytes,
    bool srgb,
    bool prefer_astc_first)
{
    LoadedGpuTexture result{};
    if (!device || ktx2_bytes.empty()) return result;

    ktxTexture2* ktx2 = nullptr;
    KTX_error_code err = ktxTexture2_CreateFromMemory(
        ktx2_bytes.data(),
        ktx2_bytes.size(),
        KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT,
        &ktx2
    );
    if (err != KTX_SUCCESS || !ktx2) {
        SDL_Log("Ktx2GpuLoader: ktxTexture2_CreateFromMemory failed (%d)", static_cast<int>(err));
        return result;
    }

    const SelectedGpuTextureFormat chosen = select_ktx2_texture_format(device, srgb, prefer_astc_first);

    if (ktxTexture2_NeedsTranscoding(ktx2)) {
        const ktx_transcode_fmt_e tfmt = to_ktx_transcode_format(chosen.basis_target);
        err = ktxTexture2_TranscodeBasis(ktx2, tfmt, 0);
        if (err != KTX_SUCCESS) {
            SDL_Log("Ktx2GpuLoader: ktxTexture2_TranscodeBasis failed (%d)", static_cast<int>(err));
            ktxTexture_Destroy(ktxTexture(ktx2));
            return result;
        }
    }

    const uint32_t base_w   = std::max(ktx2->baseWidth, 1u);
    const uint32_t base_h   = std::max(ktx2->baseHeight, 1u);
    const uint32_t mips     = std::max(ktx2->numLevels, 1u);
    const ktx_uint8_t* raw_data = ktxTexture_GetData(ktxTexture(ktx2));
    const ktx_size_t   raw_size = ktxTexture_GetDataSize(ktxTexture(ktx2));

    if (!raw_data || raw_size == 0) {
        ktxTexture_Destroy(ktxTexture(ktx2));
        return result;
    }

    SDL_GPUTextureCreateInfo tex_info{};
    tex_info.type                 = SDL_GPU_TEXTURETYPE_2D;
    tex_info.format               = chosen.sdl_format;
    tex_info.width                = base_w;
    tex_info.height               = base_h;
    tex_info.layer_count_or_depth = 1;
    tex_info.num_levels           = mips;
    tex_info.sample_count         = SDL_GPU_SAMPLECOUNT_1;
    tex_info.usage                = SDL_GPU_TEXTUREUSAGE_SAMPLER;

    SDL_GPUTexture* gpu_tex = SDL_CreateGPUTexture(device, &tex_info);
    if (!gpu_tex) {
        SDL_Log("Ktx2GpuLoader: SDL_CreateGPUTexture failed: %s", SDL_GetError());
        ktxTexture_Destroy(ktxTexture(ktx2));
        return result;
    }

    SDL_GPUTransferBufferCreateInfo xfer_info{};
    xfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    xfer_info.size  = static_cast<Uint32>(raw_size);

    SDL_GPUTransferBuffer* xfer = SDL_CreateGPUTransferBuffer(device, &xfer_info);
    if (!xfer) {
        SDL_Log("Ktx2GpuLoader: SDL_CreateGPUTransferBuffer failed: %s", SDL_GetError());
        SDL_ReleaseGPUTexture(device, gpu_tex);
        ktxTexture_Destroy(ktxTexture(ktx2));
        return result;
    }

    if (void* mapped = SDL_MapGPUTransferBuffer(device, xfer, false)) {
        std::memcpy(mapped, raw_data, static_cast<size_t>(raw_size));
        SDL_UnmapGPUTransferBuffer(device, xfer);
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    if (cmd) {
        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
        for (uint32_t level = 0; level < mips; ++level) {
            ktx_size_t mip_offset = 0;
            if (ktxTexture_GetImageOffset(ktxTexture(ktx2), level, 0, 0, &mip_offset) != KTX_SUCCESS) {
                continue;
            }

            const uint32_t mw = std::max(base_w >> level, 1u);
            const uint32_t mh = std::max(base_h >> level, 1u);
            const uint32_t upload_w = chosen.is_block_4x4 ? ((mw + 3u) / 4u) * 4u : mw;
            const uint32_t upload_h = chosen.is_block_4x4 ? ((mh + 3u) / 4u) * 4u : mh;

            SDL_GPUTextureTransferInfo src{};
            src.transfer_buffer = xfer;
            src.offset          = static_cast<Uint32>(mip_offset);
            src.pixels_per_row  = upload_w;
            src.rows_per_layer  = upload_h;

            SDL_GPUTextureRegion dst{};
            dst.texture   = gpu_tex;
            dst.mip_level = level;
            dst.layer     = 0;
            dst.x         = 0;
            dst.y         = 0;
            dst.z         = 0;
            dst.w         = mw;
            dst.h         = mh;
            dst.d         = 1;

            (void)calc_mip_byte_size(chosen, mw, mh);
            SDL_UploadToGPUTexture(copy, &src, &dst, false);
        }
        SDL_EndGPUCopyPass(copy);
        SDL_SubmitGPUCommandBuffer(cmd);
    }

    SDL_ReleaseGPUTransferBuffer(device, xfer);
    ktxTexture_Destroy(ktxTexture(ktx2));

    result.texture    = gpu_tex;
    result.format     = chosen.sdl_format;
    result.width      = base_w;
    result.height     = base_h;
    result.mip_levels = mips;
    return result;
}

void Ktx2GpuLoader::release(SDL_GPUDevice* device, LoadedGpuTexture& tex) noexcept {
    if (device && tex.texture) {
        SDL_ReleaseGPUTexture(device, tex.texture);
    }
    tex = {};
}
