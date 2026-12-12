// shaders/slab_mesh.slang
struct GpuTransform {
    float4x4 model;
    float4x4 uv_affine;
};

struct DrawPush {
    float4x4 view_proj;
    float3   light_dir;
    uint     transform_slot;
    uint     vertex_base; // First float4 index in gVertices
    float2   uv_scale;    // (1, 1) for actors; (tiles_x, tiles_y) or (1, 1) per tile
    uint     use_texture; // 1 = sample gTex2D, 0 = procedural shading
    uint     _pad0;
};

StructuredBuffer<float4>       gVertices   : register(t0, space0);
StructuredBuffer<GpuTransform> gTransforms : register(t1, space0);

ConstantBuffer<DrawPush> uDraw : register(b0, space1);

// Sampled 2D texture + sampler bound in fragment space2
Texture2D<float4> gTex2D    : register(t0, space2);
SamplerState      gSampler  : register(s0, space2);

struct VsInput {
    uint vertex_id   : SV_VertexID;
    uint instance_id : SV_InstanceID;
};

struct PsInput {
    float4 position  : SV_Position;
    float3 world_pos : TEXCOORD0;
    float2 uv_local  : TEXCOORD1;
    nointerpolation uint slot_idx : TEXCOORD2;
};

[shader("vertex")]
PsInput vs_main(VsInput input) {
    uint v_idx = uDraw.vertex_base + input.vertex_id;
    float4 local_pos4 = gVertices[v_idx];

    GpuTransform xf = gTransforms[uDraw.transform_slot + input.instance_id];

    // Map unit [-0.5, 0.5] quad/contour coordinates into [0, 1] UV space before affine transform
    float2 base_uv = local_pos4.xy + float2(0.5, 0.5);
    float4 affine2d = mul(xf.uv_affine, float4(local_pos4.xy, 0.0, 1.0));
    float3 obj_pos  = float3(affine2d.xy, local_pos4.z);
    float4 world4   = mul(xf.model, float4(obj_pos, 1.0));

    PsInput out;
    out.position  = mul(uDraw.view_proj, world4);
    out.world_pos = world4.xyz;
    out.uv_local  = base_uv * uDraw.uv_scale;
    out.slot_idx  = uDraw.transform_slot + input.instance_id;
    return out;
}

[shader("fragment")]
float4 fs_main(PsInput input) : SV_Target0 {
    float3 dpdx_w = ddx(input.world_pos);
    float3 dpdy_w = ddy(input.world_pos);
    float3 n = normalize(cross(dpdx_w, dpdy_w));

    float3 l = normalize(uDraw.light_dir);
    float ndotl = saturate(dot(n, l)) * 0.85 + 0.15;

    float3 base_rgb;
    if (uDraw.use_texture != 0u) {
        base_rgb = gTex2D.Sample(gSampler, input.uv_local).rgb;
    } else {
        float stripe = 0.85 + 0.15 * sin(input.uv_local.x * 12.0 + input.uv_local.y * 12.0);
        base_rgb = float3(0.24, 0.68, 0.92) * stripe;
    }

    return float4(base_rgb * ndotl, 1.0);
}