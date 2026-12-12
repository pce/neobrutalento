// @tag: SHADER // POST-PROCESSING
// @title: depth_of_field.slang
// @desc: Depth of field post-processing with focal point
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float dof_strength = uIntensity;
    float2 focal_point = uFocalPoint;
    float2 resolution = iResolution;
    
    // Distance from focal point (normalized 0.0..1.0)
    float dx = uv.x - focal_point.x;
    float dy = uv.y - focal_point.y;
    float dist = length(float2(dx, dy));
    
    // Blur based on distance from focus
    float blur = dist * dof_strength * 4.0f;
    blur = clamp(blur, 0.0, 0.3f);
    
    // Sample center
    float4 center = texture(al_tex, uv);
    
    // Sample blurred pixels (simple box blur)
    float4 blurred = float4(0.0);
    int samples = 4;
    for (int i = 0; i < samples; ++i) {
        float2 offset = float2(
            (float(i) - float(samples) / 2.0f) * blur,
            0.0
        );
        float2 sample_uv = uv + offset;
        sample_uv = clamp(sample_uv, 0.0, 1.0);
        blurred += texture(al_tex, sample_uv);
    }
    blurred /= float(samples);
    
    // Blend center and blurred
    float mix_factor = 1.0 - blur;
    mix_factor = clamp(mix_factor, 0.0, 1.0);
    float4 result = lerp(center, blurred, mix_factor);
    
    return result;
}
