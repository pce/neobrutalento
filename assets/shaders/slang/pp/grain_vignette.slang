// @tag: SHADER // POST-PROCESSING
// @title: grain_vignette.slang
// @desc: Film grain with vignette post-processing
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float intensity = uIntensity;
    float2 resolution = iResolution;
    
    // Sample input
    float4 src = texture(al_tex, uv);
    
    // Vignette
    float dist = length(uv * 2.0 - float2(1.0, 1.0));
    float vignette = 1.0 - dist * intensity * 2.0;
    vignette = clamp(vignette, 0.0, 1.0);
    
    // Film grain
    float hash21(float2 p) {
        float4CONST float h = float4(127.1, 313.7, 74.7, 193.5);
        float2 p2 = frac(p * h.xy + h.zw);
        return fract(sin(dot(p2, h.xy)) * 43758.5453123);
    }
    
    float2 noise_uv = uv * resolution;
    float noise = hash21(noise_uv);
    
    // Apply both effects
    float3 result_rgb = src.rgb * vignette + noise * intensity * 0.05f;
    
    return vec4(result_rgb, src.a * vignette);
}
