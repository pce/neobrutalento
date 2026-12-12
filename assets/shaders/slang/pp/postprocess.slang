struct PostPush {
    float2 inv_resolution;     // (1.0 / width, 1.0 / height)
    float  time_sec;           // For subtle time-varying grain
    float  exposure;           // Pre-tonemap exposure multiplier (e.g. 1.05)

    float  bloom_threshold;    // Luminance threshold for bloom extraction (e.g. 0.8)
    float  bloom_intensity;    // Bloom contribution weight (e.g. 0.35)
    float  bloom_radius_px;    // Sample spread in texels (e.g. 3.0)
    float  chromatic_aberration; // Edge UV split amount (e.g. 0.0012)

    float  vignette_strength;  // Corner darkening strength (e.g. 0.4)
    float  vignette_softness;  // Edge falloff width (e.g. 0.55)
    float  film_grain_strength;// Subtle grain amount (e.g. 0.02)
    float  _pad0;
};

Texture2D<float4>       gSceneTex : register(t0, space2);
SamplerState            gSampler  : register(s0, space2);
ConstantBuffer<PostPush> uPost    : register(b0, space3);

struct VsOut {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

[shader("vertex")]
VsOut vs_fullscreen(uint vertex_id : SV_VertexID) {
    // Full-screen triangle covering [-1, 1] clip space with UVs in [0, 1]
    float2 pos = float2(
        (vertex_id == 1) ?  3.0 : -1.0,
        (vertex_id == 2) ? -3.0 :  1.0
    );

    VsOut out;
    out.position = float4(pos, 0.0, 1.0);
    // Map clip space to UV with top-left origin matching SDL_GPU / Vulkan / Metal
    out.uv = float2(
        (pos.x + 1.0) * 0.5,
        (1.0 - pos.y) * 0.5
    );
    return out;
}

float luminance(float3 c) {
    return dot(c, float3(0.2126, 0.7152, 0.0722));
}

float hash12(float2 p) {
    float3 p3 = frac(float3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return frac((p3.x + p3.y) * p3.z);
}

float3 extract_bloom(float2 uv) {
    if (uPost.bloom_intensity <= 1e-5) {
        return float3(0.0, 0.0, 0.0);
    }

    float3 acc = float3(0.0, 0.0, 0.0);
    float weight_sum = 0.0;

    // 5x5 neighborhood around pixel; for larger multi-scale bloom, downsample first
    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            float2 offset = float2(float(x), float(y)) * uPost.inv_resolution * uPost.bloom_radius_px;
            float2 sample_uv = clamp(uv + offset, float2(0.0, 0.0), float2(1.0, 1.0));
            float3 s = gSceneTex.Sample(gSampler, sample_uv).rgb;

            float lum = luminance(s);
            float knee = max(lum - uPost.bloom_threshold, 0.0);
            float mask = (lum > uPost.bloom_threshold) ? 1.0 : 0.0;
            float w = exp(-0.35 * float(x * x + y * y));

            acc += s * (knee / max(lum, 1e-4)) * mask * w;
            weight_sum += w;
        }
    }

    return (weight_sum > 0.0) ? (acc / weight_sum) : float3(0.0, 0.0, 0.0);
}

// Narkowicz ACES fitted tone mapping curve
float3 aces_film(float3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

[shader("fragment")]
float4 fs_post(VsOut input) : SV_Target0 {
    float2 uv = input.uv;
    float2 centered = uv * 2.0 - 1.0;
    float radial = length(centered);

    // 1. Edge-weighted chromatic aberration
    float3 col;
    if (uPost.chromatic_aberration > 1e-6) {
        float2 dir = (radial > 1e-5) ? (centered / radial) : float2(0.0, 0.0);
        float2 ca_offset = dir * uPost.chromatic_aberration * saturate(radial);

        float r = gSceneTex.Sample(gSampler, clamp(uv + ca_offset, float2(0.0, 0.0), float2(1.0, 1.0))).r;
        float g = gSceneTex.Sample(gSampler, clamp(uv,             float2(0.0, 0.0), float2(1.0, 1.0))).g;
        float b = gSceneTex.Sample(gSampler, clamp(uv - ca_offset, float2(0.0, 0.0), float2(1.0, 1.0))).b;
        col = float3(r, g, b);
    } else {
        col = gSceneTex.Sample(gSampler, uv).rgb;
    }

    // 2. Thresholded soft bloom
    col += extract_bloom(uv) * uPost.bloom_intensity;

    // 3. Subtle film grain (seeded per pixel + time)
    if (uPost.film_grain_strength > 1e-5) {
        float2 px_coord = uv / max(uPost.inv_resolution, float2(1e-5, 1e-5));
        float n = (hash12(px_coord + float2(uPost.time_sec * 41.0, uPost.time_sec * 19.0)) - 0.5) * 2.0;
        col += float3(n * uPost.film_grain_strength, n * uPost.film_grain_strength, n * uPost.film_grain_strength);
    }

    // 4. Vignette
    if (uPost.vignette_strength > 1e-5) {
        float inner = max(0.05, 1.15 - uPost.vignette_softness);
        float vig = smoothstep(1.15, inner, radial * (0.65 + uPost.vignette_strength * 0.5));
        col *= lerp(1.0, vig, saturate(uPost.vignette_strength));
    }

    // 5. Exposure + ACES tone mapping
    float3 mapped = aces_film(max(col, float3(0.0, 0.0, 0.0)) * uPost.exposure);
    return float4(mapped, 1.0);