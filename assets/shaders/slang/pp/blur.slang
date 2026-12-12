// @tag: SHADER // POST-PROCESSING
// @title: blur.slang
// @desc: High-quality cinematic blur with radial blur, depth of field, and noise (downgradable for mobile)
// @category: Rendering

[shader("vertex")]
struct VsOut {
    float4 pos : SV_Position;
    float4 color : COLOR0;
    float2 texcoord : TEXCOORD0;
};

VsOut vs_main(AllegroVsIn input) {
    VsOut out;
    out.pos = input.al_pos;
    out.color = input.al_color;
    out.texcoord = input.al_texcoord;
    return out;
}

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float blur_amount = uIntensity;
    float2 focal_point = uFocalPoint;
    float2 resolution = iResolution;
    bool high_quality = true; // Set to false for mobile fallback
    
    // Center of screen
    float cx = 0.5;
    float cy = 0.5;
    
    // Distance from focal point (normalized 0.0..1.0)
    float dx = uv.x - cx;
    float dy = uv.y - cy;
    float dist = length(float2(dx, dy));
    
    // --- High Quality Path (Desktop) ---
    if (high_quality) {
        // Radial blur based on distance from center
        float blur_radius = blur_amount * (1.0 - dist * 2.0);
        blur_radius = clamp(blur_radius, 0.0, 0.5);
        
        // Sample center
        float4 center = texture(al_tex, uv);
        
        // Sample blurred pixels using radial pattern
        float4 blurred = float4(0.0);
        int samples = 16; // High quality: 16 samples
        float angle = 0.0;
        
        for (int i = 0; i < samples; ++i) {
            float a = angle + float(i) * 2.0 * 3.14159265f / float(samples);
            float r = blur_radius * 0.5f;
            float2 sample_uv = uv + float2(cos(a), sin(a)) * r;
            sample_uv = clamp(sample_uv, 0.0, 1.0);
            blurred += texture(al_tex, sample_uv);
            angle += 2.0 * 3.14159265f / float(samples);
        }
        blurred /= float(samples);
        
        // Depth of field effect
        float dof = 1.0 - dist * blur_amount * 2.0;
        dof = clamp(dof, 0.0, 1.0);
        
        // Add noise for film grain
        float noise_intensity = 0.05f;
        float2 noise_uv = uv * resolution;
        float noise = hash21(noise_uv) * noise_intensity;
        
        float4 result = lerp(center, blurred, dof) + noise;
        
        return result;
    }
    
    // --- Mobile Fallback Path (Low Quality) ---
    else {
        // Simple box blur for performance
        float blur_radius = blur_amount * 4.0f;
        blur_radius = clamp(blur_radius, 0.0, 0.3f);
        
        // Sample center
        float4 center = texture(al_tex, uv);
        
        // Simple box blur (4 samples)
        float4 blurred = float4(0.0);
        int samples = 4; // Mobile: 4 samples
        
        for (int i = 0; i < samples; ++i) {
            float2 offset = float2(
                (float(i) - float(samples) / 2.0f) * blur_radius,
                0.0
            );
            float2 sample_uv = uv + offset;
            sample_uv = clamp(sample_uv, 0.0, 1.0);
            blurred += texture(al_tex, sample_uv);
        }
        blurred /= float(samples);
        
        // Simple depth of field
        float dof = 1.0 - dist * blur_amount;
        dof = clamp(dof, 0.0, 1.0);
        
        float4 result = lerp(center, blurred, dof);
        
        return result;
    }
}

// Simple hash function for noise
float hash21(float2 p) {
    float4CONST float h = float4(127.1, 313.7, 74.7, 193.5);
    float2 p2 = frac(p * h.xy + h.zw);
    return fract(sin(dot(p2, h.xy)) * 43758.5453123);
}
