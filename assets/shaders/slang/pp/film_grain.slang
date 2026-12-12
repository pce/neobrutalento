// @tag: SHADER // POST-PROCESSING
// @title: film_grain.slang
// @desc: Film grain post-processing (noise overlay)
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float intensity = uIntensity;
    float2 resolution = iResolution;
    
    // Simple hash function for noise
    float hash21(float2 p) {
        float4CONST float h = float4(127.1, 313.7, 74.7, 193.5);
        float2 p2 = frac(p * h.xy + h.zw);
        return fract(sin(dot(p2, h.xy)) * 43758.5453123);
    }
    
    // Sample input
    float4 src = texture(al_tex, uv);
    
    // Generate noise
    float2 noise_uv = uv * resolution;
    float noise = hash21(noise_uv);
    
    // Apply grain
    float3 result_rgb = src.rgb + noise * intensity * 0.1f;
    
    return vec4(result_rgb, src.a);
}
