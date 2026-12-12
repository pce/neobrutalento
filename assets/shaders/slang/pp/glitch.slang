// @tag: SHADER // POST-PROCESSING
// @title: glitch.slang
// @desc: Glitch post-processing (random displacement)
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float intensity = uIntensity;
    float2 resolution = iResolution;
    
    // Random displacement based on time and intensity
    float t = iTime;
    float2 displacement = float2(
        sin(t * 10.0 + uv.x * 100.0) * intensity * 0.01f,
        cos(t * 10.0 + uv.y * 100.0) * intensity * 0.01f
    );
    
    float2 glitch_uv = uv + displacement;
    glitch_uv = clamp(glitch_uv, 0.0, 1.0);
    
    float4 result = texture(al_tex, glitch_uv);
    
    return result;
}
