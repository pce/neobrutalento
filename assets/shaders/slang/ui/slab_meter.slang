// shaders/slab_meter.slang
struct SlabMeterUniforms {
    float4 rect_ndc;   // (x_min, y_min, x_max, y_max)
    float4 fill_color;
    float4 bg_color;
    float  fill_ratio;
    float3 _pad;
};

ConstantBuffer<SlabMeterUniforms> uMeter : register(b0, space3);

struct VsOut {
    float4 position : SV_Position;
    float2 ndc_xy   : TEXCOORD0;
};

[shader("vertex")]
VsOut vs_main(uint vertex_id : SV_VertexID) {
    float2 pos = float2(
        (vertex_id == 1) ?  3.0 : -1.0,
        (vertex_id == 2) ? -3.0 :  1.0
    );
    VsOut out;
    out.position = float4(pos, 0.0, 1.0);
    out.ndc_xy = pos;
    return out;
}

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    float2 rmin = uMeter.rect_ndc.xy;
    float2 rmax = uMeter.rect_ndc.zw;

    if (input.ndc_xy.x < rmin.x || input.ndc_xy.x > rmax.x ||
        input.ndc_xy.y < rmin.y || input.ndc_xy.y > rmax.y) {
        discard;
    }

    float u = saturate((input.ndc_xy.x - rmin.x) / max(rmax.x - rmin.x, 1e-5));
    float fill_mask = (u <= saturate(uMeter.fill_ratio)) ? 1.0 : 0.0;
    return lerp(uMeter.bg_color, uMeter.fill_color, fill_mask);
}