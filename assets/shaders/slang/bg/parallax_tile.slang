// shaders/parallax_tile.slang
struct GpuTransform {
    float4x4 model;
    float4x4 uv_affine;
};

struct ParallaxTilePush {
    float2 camera_pos;
    float2 visible_size;
    float2 tile_size;
    float2 world_offset;
    float  scroll_factor;
    float  z_depth;
    uint   transform_base; // First GpuTransform index in gTransforms for this layer
    uint   tiles_x;        // ceil(visible_size.x / tile_size.x) + 2
    uint   tiles_y;        // 1 if !repeat_y, else ceil(visible_size.y / tile_size.y) + 2
    uint   repeat_x;
    uint   repeat_y;
    uint   _pad0;
};

RWStructuredBuffer<GpuTransform> gTransforms : register(u0, space1);

[[vk::push_constant]] ConstantBuffer<ParallaxTilePush> pc;

float4x4 make_trs(float3 pos, float3 scl) {
    return float4x4(
        scl.x, 0.0,   0.0,   pos.x,
        0.0,   scl.y, 0.0,   pos.y,
        0.0,   0.0,   scl.z, pos.z,
        0.0,   0.0,   0.0,   1.0
    );
}

[shader("compute")]
[numthreads(64, 1, 1)]
void cs_build_parallax_tiles(uint3 tid : SV_DispatchThreadID) {
    uint total_tiles = pc.tiles_x * pc.tiles_y;
    if (tid.x >= total_tiles) return;

    uint ix = tid.x % pc.tiles_x;
    uint iy = tid.x / pc.tiles_x;

    float2 parallax_origin = pc.camera_pos * (1.0 - pc.scroll_factor) + pc.world_offset;
    float2 tile_pos = parallax_origin;

    if (pc.repeat_x != 0) {
        float left_edge = pc.camera_pos.x - (pc.visible_size.x * 0.5) - pc.tile_size.x;
        float rel_x     = left_edge - parallax_origin.x;
        float first_ix  = floor(rel_x / pc.tile_size.x);
        tile_pos.x      = parallax_origin.x + (first_ix + float(ix)) * pc.tile_size.x;
    }

    if (pc.repeat_y != 0) {
        float bottom_edge = pc.camera_pos.y - (pc.visible_size.y * 0.5) - pc.tile_size.y;
        float rel_y       = bottom_edge - parallax_origin.y;
        float first_iy    = floor(rel_y / pc.tile_size.y);
        tile_pos.y        = parallax_origin.y + (first_iy + float(iy)) * pc.tile_size.y;
    }

    GpuTransform xf;
    xf.model     = make_trs(float3(tile_pos, pc.z_depth), float3(pc.tile_size, 1.0));
    xf.uv_affine = float4x4(
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0
    );

    gTransforms[pc.transform_base + tid.x] = xf;
}