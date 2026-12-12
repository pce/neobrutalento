// src/svg/outline_ribbon_compute.cpp
#include "svg/outline_ribbon_compute.hpp"
#include <SDL3/SDL_log.h>
#include <cstdio>

bool OutlineRibbonCompute::init(SDL_GPUDevice* device, const char* shader_base_path) {
    device_ = device;
    if (!device_) return false;

    const SDL_GPUShaderFormat supported = SDL_GetGPUShaderFormats(device_);
    SDL_GPUComputeFormat fmt = SDL_GPU_COMPUTEFORMAT_INVALID;
    char path[512]{};

    if (supported & SDL_GPU_SHADERFORMAT_SPIRV) {
        fmt = SDL_GPU_COMPUTEFORMAT_SPIRV;
        std::snprintf(path, sizeof(path), "%s.spv", shader_base_path);
    } else if (supported & SDL_GPU_SHADERFORMAT_METALLIB) {
        fmt = SDL_GPU_COMPUTEFORMAT_METALLIB;
        std::snprintf(path, sizeof(path), "%s.metallib", shader_base_path);
    } else if (supported & SDL_GPU_SHADERFORMAT_MSL) {
        fmt = SDL_GPU_COMPUTEFORMAT_MSL;
        std::snprintf(path, sizeof(path), "%s.msl", shader_base_path);
    } else {
        SDL_Log("OutlineRibbonCompute: no supported compute shader format");
        return false;
    }

    size_t code_size = 0;
    void* code = SDL_LoadFile(path, &code_size);
    if (!code || code_size == 0) {
        SDL_Log("OutlineRibbonCompute: failed loading '%s': %s", path, SDL_GetError());
        if (code) SDL_free(code);
        return false;
    }

    SDL_GPUComputePipelineCreateInfo info{};
    info.code                           = static_cast<const Uint8*>(code);
    info.code_size                      = code_size;
    info.entrypoint                     = "cs_expand_outline_ribbon";
    info.format                         = fmt;
    info.num_samplers                   = 0;
    info.num_readonly_storage_textures  = 0;
    info.num_readonly_storage_buffers   = 1; // gContourPoints (StructuredBuffer<float2>)
    info.num_readwrite_storage_textures = 0;
    info.num_readwrite_storage_buffers  = 2; // gVertices (RWStructuredBuffer<float4>), gIndices (RWStructuredBuffer<uint>)
    info.num_uniform_buffers            = 1;
    info.threadcount_x                  = 64;
    info.threadcount_y                  = 1;
    info.threadcount_z                  = 1;

    pipeline_ = SDL_CreateGPUComputePipeline(device_, &info);
    SDL_free(code);

    if (!pipeline_) {
        SDL_Log("OutlineRibbonCompute: SDL_CreateGPUComputePipeline failed: %s", SDL_GetError());
        return false;
    }
    return true;
}

std::optional<OutlineRibbonSlice> OutlineRibbonCompute::build_ribbon(ArenaContext& ctx,
                                                                   SDL_GPUCommandBuffer* cmd,
                                                                   const BufferSlice& contour_slab_slice,
                                                                   const SvgOutlineBatch& batch,
                                                                   float half_width,
                                                                   float z_depth) {
    if (!device_ || !pipeline_ || !cmd || batch.points.size() < 2u) {
        return std::nullopt;
    }

    // Count total edge segments across all rings in SvgOutlineBatch
    uint32_t total_segments = 0;
    for (const auto& ring : batch.ring_ranges) {
        if (ring.segment_count >= 2u) {
            total_segments += (ring.segment_count - 1u);
            if (ring.closed != 0u) {
                total_segments += 1u;
            }
        }
    }

    if (total_segments == 0u) return std::nullopt;

    const uint32_t verts_per_seg   = 4u;
    const uint32_t indices_per_seg = 6u;
    const uint32_t total_verts     = total_segments * verts_per_seg;
    const uint32_t total_indices   = total_segments * indices_per_seg;

    const uint32_t v_bytes = total_verts * static_cast<uint32_t>(sizeof(glm::vec4));
    const uint32_t i_bytes = total_indices * static_cast<uint32_t>(sizeof(uint32_t));

    auto v_slice = ctx.slabs.allocate(SlabKind::Vertex, v_bytes, total_verts);
    auto i_slice = ctx.slabs.allocate(SlabKind::Index, i_bytes, total_indices);
    if (!v_slice || !i_slice) return std::nullopt;

    SDL_GPUBuffer* contour_buf = ctx.slabs.buffer(SlabKind::Contour);
    SDL_GPUBuffer* vertex_buf  = ctx.slabs.buffer(SlabKind::Vertex);
    SDL_GPUBuffer* index_buf   = ctx.slabs.buffer(SlabKind::Index);
    if (!contour_buf || !vertex_buf || !index_buf) return std::nullopt;

    SDL_GPUStorageBufferReadOnlyBinding ro_bindings[1]{};
    ro_bindings[0].buffer = contour_buf;

    SDL_GPUStorageBufferReadWriteBinding rw_bindings[2]{};
    rw_bindings[0].buffer = vertex_buf;
    rw_bindings[0].cycle  = false;
    rw_bindings[1].buffer = index_buf;
    rw_bindings[1].cycle  = false;

    SDL_GPUComputePass* cpass = SDL_BeginGPUComputePass(cmd, nullptr, 0, rw_bindings, 2);
    if (!cpass) return std::nullopt;

    SDL_BindGPUComputeStorageBuffers(cpass, 0, ro_bindings, 1);
    SDL_BindGPUComputePipeline(cpass, pipeline_);

    const uint32_t contour_base_vec2 = contour_slab_slice.byte_offset / static_cast<uint32_t>(sizeof(glm::vec2));
    const uint32_t vertex_base_vec4  = v_slice->byte_offset / static_cast<uint32_t>(sizeof(glm::vec4));
    const uint32_t index_base_u32    = i_slice->byte_offset / static_cast<uint32_t>(sizeof(uint32_t));

    // Dispatch per ring so each ring respects its own point range and closed/open flag
    uint32_t running_v_base = vertex_base_vec4;
    uint32_t running_i_base = index_base_u32;

    for (const auto& ring : batch.ring_ranges) {
        if (ring.segment_count < 2u) continue;

        const uint32_t ring_edges = (ring.segment_count - 1u) + ((ring.closed != 0u) ? 1u : 0u);
        if (ring_edges == 0u) continue;

        OutlineRibbonPush push{};
        push.contour_point_base = contour_base_vec2 + ring.first_segment;
        push.segment_count      = ring_edges;
        push.vertex_base_float4 = running_v_base;
        push.index_base_u32     = running_i_base;
        push.half_width         = half_width;
        push.z_depth            = z_depth;
        push.closed_loop        = ring.closed;

        SDL_PushGPUComputeUniformData(cmd, 0, &push, sizeof(push));

        const uint32_t groups_x = (ring_edges + 63u) / 64u;
        SDL_DispatchGPUCompute(cpass, groups_x, 1, 1);

        running_v_base += ring_edges * verts_per_seg;
        running_i_base += ring_edges * indices_per_seg;
    }

    SDL_EndGPUComputePass(cpass);

    OutlineRibbonSlice out{};
    out.mesh.byte_offset       = v_slice->byte_offset;
    out.mesh.count             = total_verts;
    out.mesh.version           = 1;
    out.mesh.index_byte_offset = i_slice->byte_offset;
    out.mesh.index_count       = total_indices;
    out.segment_count          = total_segments;
    return out;
}

void OutlineRibbonCompute::shutdown() {
    if (device_ && pipeline_) {
        SDL_ReleaseGPUComputePipeline(device_, pipeline_);
        pipeline_ = nullptr;
    }
    device_ = nullptr;
}