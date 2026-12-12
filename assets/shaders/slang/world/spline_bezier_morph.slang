// shaders/spline_bezier_morph.slang
struct MorphUniforms {
    float4x4 mvp;
    float4   span_p0;
    float4   span_p1;
    float4   span_p2;
    float4   span_p3;
    float    morph_progress;
    float    eased_progress;
    float    edge_boost;
    float    _pad0;
};

ConstantBuffer<MorphUniforms> uMorph : register(b0, space1);

struct VsIn {
    float4 pos_u : POSITION; // xyz = position, w = spline parameter u in [0..1]
};

struct VsOut {
    float4 position : SV_Position;
    float  u_coord  : TEXCOORD0;
    float  t_eased  : TEXCOORD1;
};

float3 eval_cubic(float3 p0, float3 p1, float3 p2, float3 p3, float t) {
    float u = saturate(t);
    float inv = 1.0 - u;
    float inv2 = inv * inv;
    float u2 = u * u;
    return (inv2 * inv) * p0
         + (3.0 * inv2 * u) * p1
         + (3.0 * inv * u2) * p2
         + (u2 * u) * p3;
}

[shader("vertex")]
VsOut vs_main(VsIn input) {
    float u = saturate(input.pos_u.w);
    float3 curve_pt = eval_cubic(uMorph.span_p0.xyz, uMorph.span_p1.xyz,
                                 uMorph.span_p2.xyz, uMorph.span_p3.xyz, u);

    // Blend mesh vertex smoothly toward the active cubic Bezier span by eased_progress
    float3 morphed_pos = lerp(input.pos_u.xyz, curve_pt, saturate(uMorph.eased_progress));

    VsOut out;
    out.position = mul(uMorph.mvp, float4(morphed_pos, 1.0));
    out.u_coord  = u;
    out.t_eased  = uMorph.eased_progress;
    return out;
}

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    float edge_dist = min(input.u_coord, 1.0 - input.u_coord);
    float rim = (1.0 - smoothstep(0.0, 0.08, edge_dist)) * uMorph.edge_boost;
    float3 base_col = lerp(float3(0.20, 0.72, 0.96), float3(0.95, 0.62, 0.25), input.t_eased);
    return float4(base_col + rim, 1.0);
}