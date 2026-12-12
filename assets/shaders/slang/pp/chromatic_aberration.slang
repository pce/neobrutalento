// @tag: SHADER // POST-PROCESSING
// @title: chromatic_aberration.slang
// @desc: Chromatic aberration effect (RGB channel separation)
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float intensity = uIntensity;
    float2 resolution = iResolution;
    
    // Shift R and B channels
    float r_shift = intensity * 0.002f;
    float b_shift = intensity * 0.002f;
    
    float2 r_uv = uv + float2(r_shift, 0.0);
    float2 b_uv = uv - float2(b_shift, 0.0);
    
    // Sample shifted channels
    float4 r = clamp(texture(al_tex, r_uv), 0.0, 1.0);
    float4 g = texture(al_tex, uv);
    float4 b = clamp(texture(al_tex, b_uv), 0.0, 1.0);
    
    // Recombine with aberration
    float3 result_rgb = float3(r.r, g.rgb, b.b);
    
    return vec4(result_rgb, g.a);
}
