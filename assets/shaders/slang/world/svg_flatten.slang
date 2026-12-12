// shaders/svg_flatten.slang
struct SvgCubicSegment {
    float2 p0;
    float2 p1;
    float2 p2;
    float2 p3;
};

struct FlattenPush {
    uint segment_offset;
    uint segment_count;
    uint contour_offset;
    uint subdivs_per_cubic; // e.g., 8 or 16
};

StructuredBuffer<SvgCubicSegment> gBeziers  : register(t0, space0);
RWStructuredBuffer<float2>        gContours : register(u0, space1);

[[vk::push_constant]] ConstantBuffer<FlattenPush> pc;

float2 eval_cubic(SvgCubicSegment b, float t) {
    float u  = 1.0 - t;
    float u2 = u * u;
    float t2 = t * t;
    return (u2 * u) * b.p0
         + (3.0 * u2 * t) * b.p1
         + (3.0 * u * t2) * b.p2
         + (t2 * t) * b.p3;
}

[shader("compute")]
[numthreads(64, 1, 1)]
void cs_flatten_beziers(uint3 tid : SV_DispatchThreadID) {
    uint total_points = pc.segment_count * pc.subdivs_per_cubic;
    if (tid.x >= total_points) return;

    uint seg_idx  = tid.x / pc.subdivs_per_cubic;
    uint step_idx = tid.x % pc.subdivs_per_cubic;

    float t = float(step_idx) / float(pc.subdivs_per_cubic);
    SvgCubicSegment seg = gBeziers[pc.segment_offset + seg_idx];

    gContours[pc.contour_offset + tid.x] = eval_cubic(seg, t);
}