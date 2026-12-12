// @tag: SHADER // POST-PROCESSING
// @title: flash.slang
// @desc: Flash post-processing (screen whiteout)
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float intensity = uIntensity;
    
    // Flash effect
    float3 flash_color = float3(1.0, 1.0, 1.0) * intensity;
    
    // Sample input and blend with flash
    float4 src = texture(al_tex, uv);
    float4 result = lerp(src, float4(flash_color, 1.0), intensity);
    
    return result;
}
