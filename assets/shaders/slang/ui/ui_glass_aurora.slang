// @tag: SHADER // UI GLASS AURORA (ALLEGRO SLANG)
// @title: ui_glass_aurora.slang
// @desc: Allegro-ready Slang vertex & fragment shader for frosted glass panels with backdrop refraction, aurora bands, and focus rim highlight.

struct AllegroVsIn {
    float4 al_pos      : POSITION0;
    float4 al_color    : COLOR0;
    float2 al_texcoord : TEXCOORD0;
};

struct VsOut {
    float4 position  : SV_Position;
    float4 color     : COLOR0;
    float2 uv        : TEXCOORD0;
    float2 screen_uv : TEXCOORD1;
};

// Allegro built-in projection & samplers
uniform float4x4 al_projview_matrix;

[[vk::binding(0, 0)]] Sampler2D al_tex;          // Allegro default texture slot
[[vk::binding(1, 0)]] Sampler2D gSceneBackdrop;  // Bound via al_set_shader_sampler("gSceneBackdrop", fbo_scene, 1)
[[vk::binding(2, 0)]] Sampler2D gPanelTex;       // Bound via al_set_shader_sampler("gPanelTex", panel_tex, 2)

// Uniforms matching UiGlassAuroraParams / ui_glass::bind_allegro_uniforms()
uniform float4 glass_tint;
uniform float4 aurora_top_color;
uniform float4 aurora_bottom_color;

uniform float  time_sec;
uniform float  curvature;
uniform float  refraction_uv;
uniform float  fresnel_power;

uniform float  fresnel_strength;
uniform float  aurora_intensity;
uniform float  aurora_speed;
uniform float  panel_alpha;

uniform int    band_count;
uniform int    has_panel_tex;
uniform int    has_backdrop_tex;
uniform int    focused_boost;

float hash21(float2 p) {
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float vnoise2(float2 p) {
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0 - 2.0 * f);

    float a = hash21(i);
    float b = hash21(i + float2(1.0, 0.0));
    float c = hash21(i + float2(0.0, 1.0));
    float d = hash21(i + float2(1.0, 1.0));

    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

float fbm_aurora(float2 p) {
    float sum = 0.0;
    float amp = 0.5;
    [unroll]
    for (int i = 0; i < 3; ++i) {
        sum += amp * vnoise2(p);
        p *= 2.03;
        amp *= 0.5;
    }
    return sum;
}

[shader("vertex")]
VsOut vs_main(AllegroVsIn input) {
    float4 pos = input.al_pos;
    float centered_x = (input.al_texcoord.x - 0.5) * 2.0;
    pos.z -= centered_x * centered_x * curvature;

    VsOut out;
    out.position  = mul(al_projview_matrix, pos);
    out.color     = input.al_color;
    out.uv        = input.al_texcoord;

    // Convert clip-space [-1..1] to normalized FBO backdrop UVs [0..1]
    float2 ndc = out.position.xy / max(0.0001, out.position.w);
    out.screen_uv = saturate(ndc * 0.5 + 0.5);
    return out;
}

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    float2 uv = input.uv;
    float t = time_sec * aurora_speed;

    // 1. Sample optional foreground panel mask/texture
    float4 panel_sample = (has_panel_tex != 0)
        ? gPanelTex.Sample(uv)
        : float4(1.0, 1.0, 1.0, 1.0);

    // 2. Subtle wave refraction sampling live fbo_scene backdrop
    float2 centered = (uv - 0.5) * 2.0;
    float radial = saturate(length(centered));
    float2 wave_offset = float2(
        sin(uv.y * 10.0 + t * 1.4),
        cos(uv.x * 10.0 - t * 1.1)
    ) * refraction_uv;

    float3 backdrop_rgb = glass_tint.rgb * 0.25;
    if (has_backdrop_tex != 0) {
        float2 back_uv = clamp(input.screen_uv + wave_offset, float2(0.001, 0.001), float2(0.999, 0.999));
        backdrop_rgb = gSceneBackdrop.Sample(back_uv).rgb;
    }

    float3 glass_base = lerp(
        backdrop_rgb,
        backdrop_rgb * glass_tint.rgb + glass_tint.rgb * 0.12,
        saturate(glass_tint.a)
    );

    // 3. Soft aurora light ribbons inside panel bounds
    float aurora_acc = 0.0;
    int bands = clamp(band_count, 1, 6);
    [unroll]
    for (int i = 0; i < 6; ++i) {
        if (i >= bands) break;
        float fi = float(i);
        float lane = (fi + 0.5) / float(bands);
        float ribbon_center = lerp(0.2, 0.8, lane)
                            + (fbm_aurora(float2(uv.x * 2.4 + fi * 1.9, t + fi * 0.65)) - 0.5) * 0.28;
        float dist = abs(uv.y - ribbon_center);
        float band = exp(-(dist * dist) / 0.014);
        float pulse = 0.78 + 0.22 * sin(t * 2.2 + fi * 1.7);
        aurora_acc += band * pulse;
    }
    aurora_acc = saturate(aurora_acc / float(bands) * 1.65);

    float v_edge_fade = smoothstep(0.0, 0.14, uv.y) * smoothstep(1.0, 0.86, uv.y);
    float3 aurora_grad = lerp(aurora_bottom_color.rgb, aurora_top_color.rgb, saturate(uv.y));
    float3 with_aurora = glass_base + aurora_grad * (aurora_acc * v_edge_fade * aurora_intensity);

    // 4. Crisp edge rim highlight (boosted when FocusNode is hovered/focused)
    float rim = pow(saturate(radial), max(fresnel_power, 0.5));
    float rim_scale = fresnel_strength * ((focused_boost != 0) ? 1.45 : 1.0);
    float3 rim_col = lerp(glass_tint.rgb, aurora_top_color.rgb, 0.35);
    float3 final_rgb = lerp(with_aurora * panel_sample.rgb, rim_col, saturate(rim * rim_scale));

    float out_alpha = saturate(panel_sample.a * panel_alpha * input.color.a);
    return float4(final_rgb, out_alpha);
}
