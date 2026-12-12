// @tag: SHADER // POST-PROCESSING
// @title: contrast.slang
// @desc: Contrast adjustment post-processing
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float contrast = uIntensity;
    
    // Sample input
    float4 src = texture(al_tex, uv);
    
    // Apply contrast
    float3 result_rgb = contrast * (src.rgb - 0.5f) + 0.5f;
    
    return vec4(result_rgb, src.a);
}
