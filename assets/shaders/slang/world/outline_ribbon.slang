// shaders/outline_ribbon.slang
struct OutlineRibbonPush {
    uint  contour_point_base;
    uint  segment_count;
    uint  vertex_base_float4;
    uint  index_base_u32;
    float half_width;
    float z_depth;
    uint  closed_loop;
    uint  _pad0;
};

StructuredBuffer<float2> gContourPoints : register(t0, space0);
RWStructuredBuffer<float4> gVertices      : register(u0, space1);
RWStructuredBuffer<uint>   gIndices       : register(u1, space1);

[[vk::push_constant]] ConstantBuffer<OutlineRibbonPush> pc;

[shader("compute")]
[numthreads(64, 1, 1)]
void cs_expand_outline_ribbon(uint3 tid : SV_DispatchThreadID) {
    if (tid.x >= pc.segment_count) return;

    // For closed loops, point_count == segment_count; for open loops, point_count == segment_count + 1
    uint point_count = (pc.closed_loop != 0u) ? pc.segment_count : (pc.segment_count + 1u);
    uint idx0 = pc.contour_point_base + tid.x;
    uint idx1 = pc.contour_point_base + ((tid.x + 1u) % point_count);

    float2 p0 = gContourPoints[idx0];
    float2 p1 = gContourPoints[idx1];

    float2 delta = p1 - p0;
    float len = length(delta);

    // Fallback perpendicular vector for zero-length segments
    float2 normal = (len > 1e-6)
        ? float2(-delta.y / len, delta.x / len)
        : float2(0.0, 1.0);

    float2 offset = normal * pc.half_width;

    // 4 ribbon corners for this segment:
    // v0: p0 - offset (start left)
    // v1: p0 + offset (start right)
    // v2: p1 + offset (end right)
    // v3: p1 - offset (end left)
    uint v_base = pc.vertex_base_float4 + tid.x * 4u;
    gVertices[v_base + 0u] = float4(p0 - offset, pc.z_depth, 1.0);
    gVertices[v_base + 1u] = float4(p0 + offset, pc.z_depth, 1.0);
    gVertices[v_base + 2u] = float4(p1 + offset, pc.z_depth, 1.0);
    gVertices[v_base + 3u] = float4(p1 - offset, pc.z_depth, 1.0);

    // 2 triangles (6 indices) forming the quad strip segment
    uint i_base = pc.index_base_u32 + tid.x * 6u;
    uint rel_v  = tid.x * 4u;
    gIndices[i_base + 0u] = rel_v + 0u;
    gIndices[i_base + 1u] = rel_v + 1u;
    gIndices[i_base + 2u] = rel_v + 2u;
    gIndices[i_base + 3u] = rel_v + 2u;
    gIndices[i_base + 4u] = rel_v + 3u;
    gIndices[i_base + 5u] = rel_v + 0u;
}