// @tag: SHADER // BACKGROUND
// @title: bg_raymarch.slang
// @desc: Raymarched background with audio reactivity and camera offset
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
    
    float t = iTime;
    float2 res = iResolution;
    float2 cam = uCamOffset;
    float bass = uAudioBass;
    float peak = uAudioPeak;
    
    // Raymarch background scene...
    // React to bass frequency for pulsing effect
    float pulse = 1.0 + bass * 0.1 * sin(t * 2.0);
    
    // React to peak for screen shake
    float shake_time = t * 3.0;
    float shake_mag = peak * 10.0;
    float2 shake_offset = float2(
        sin(shake_time * 10.0) * shake_mag,
        cos(shake_time * 10.0) * shake_mag
    );
    
    // Simple background color with audio reactivity
    float3 base_color = float3(0.1, 0.1, 0.15);
    float3 pulse_color = float3(0.05, 0.05, 0.1) * bass;
    
    float3 result_rgb = base_color + pulse_color;
    
    return vec4(result_rgb, 1.0);
}
