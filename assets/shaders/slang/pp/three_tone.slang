// @tag: SHADER // POST-PROCESSING
// @title: three_tone.slang
// @desc: High-quality three-tone conversion with L*a*b* color space and optional palette dithering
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
    float intensity = uIntensity;
    bool use_palette = use_palette;
    float2 resolution = iResolution;
    
    // Sample input
    float4 src = texture(al_tex, uv);
    
    // --- Color Space Conversion (sRGB to L*a*b*) ---
    float3 linear_rgb = src.rgb;
    float3 srgb_rgb = gamma_to_srgb(linear_rgb);
    float3 xyz = rgb_to_xyz(srgb_rgb);
    float3 lab = xyz_to_lab(xyz);
    
    float L = lab.x;
    float a = lab.y;
    float b = lab.z;
    
    // --- Three-Tone Conversion ---
    // Split into three tones based on luminance thresholds
    float threshold1 = 0.33f;
    float threshold2 = 0.66f;
    
    float3 highlight = float3(1.0f, 1.0f, 1.0f);   // White
    float3 midtone = float3(0.5f, 0.5f, 0.5f);     // Gray
    float3 shadow = float3(0.0f, 0.0f, 0.0f);     // Black
    
    // Smooth transitions between tones
    float mix1 = clamp((L - threshold1) * 3.0f, 0.0f, 1.0f);
    float mix2 = clamp((L - threshold2) * 3.0f, 0.0f, 1.0f);
    
    float3 result_rgb = float3(0.0f);
    
    // Shadow to midtone
    result_rgb += lerp(shadow, midtone, mix1);
    
    // Midtone to highlight
    result_rgb += lerp(midtone, highlight, mix2);
    
    // Optional: Add color tint to each tone
    if (uParamA > 0.0f) {
        // Tint highlight
        result_rgb = lerp(result_rgb, uPalette[0].rgb, uParamA);
    }
    if (uParamB > 0.0f) {
        // Tint midtone
        result_rgb = lerp(result_rgb, uPalette[1].rgb, uParamB);
    }
    
    // Optional: Add color tint to shadow
    if (uParamA > 0.0f && uParamB > 0.0f) {
        result_rgb = lerp(result_rgb, uPalette[2].rgb, uParamA);
    }
    
    // --- Palette Dithering (if enabled) ---
    
    if (use_palette) {
        // Quantize to 3-color palette
        float3 quantized = quantize_to_palette(result_rgb, uPalette, 3);
        
        // Optional: Add dithering
        if (intensity > 0.0f) {
            result_rgb = dither_quantized(quantized, intensity, resolution);
        }
    }
    
    return vec4(result_rgb, src.a);
}

// sRGB to linear RGB (EOTF)
float3 gamma_to_srgb(float3 linear) {
    float3 threshold = float3(0.0031308f);
    float3 scale = float3(12.0f);
    float3 offset = float3(0.055f);
    
    float3 result = max(linear, threshold);
    result = lerp(scale * pow(result, 1.0f / 2.4f), scale * result + offset, result < threshold);
    
    return result;
}

// Linear RGB to XYZ (sRGB color space)
float3 rgb_to_xyz(float3 rgb) {
    float3 M = float3x3(
        0.4124564f, 0.3575761f, 0.1804176f,
        0.2126729f, 0.7151522f, 0.0721750f,
        0.0193339f, 0.1191920f, 0.9503041f
    );
    
    return mul(M, rgb);
}

// XYZ to L*a*b*
float3 xyz_to_lab(float3 xyz) {
    float3 white = float3(0.95047f, 1.0f, 1.08883f);
    
    float3 xyz_norm = xyz / white;
    float3 xyz_cbrt = cbrt(xyz_norm);
    
    float3 M = float3x3(
        0.4360747f, 0.2225036f, 0.0139321f,
        0.3417691f, 0.7076081f, 0.1369358f,
        0.1805016f, 0.0701859f, 0.9503041f
    );
    
    return mul(M, xyz_cbrt);
}

float cbrt(float x) {
    return copysign(pow(abs(x), 1.0f / 3.0f), x);
}

// Quantize color to palette
float3 quantize_to_palette(float3 color, float4 palette[4], int palette_size) {
    float3 closest = float3(0.0f);
    float min_dist = 1.0f;
    
    for (int i = 0; i < palette_size; ++i) {
        float dist = length(color - palette[i].rgb);
        if (dist < min_dist) {
            min_dist = dist;
            closest = palette[i].rgb;
        }
    }
    
    return closest;
}

float3 dither_quantized(float3 color, float intensity, float2 resolution) {
    float hash21(float2 p) {
        float4CONST float h = float4(127.1, 313.7, 74.7, 193.5);
        float2 p2 = frac(p * h.xy + h.zw);
        return fract(sin(dot(p2, h.xy)) * 43758.5453123);
    }
    
    float2 error = float2(0.0f, 0.0f);
    float2 next_error = float2(0.0f, 0.0f);
    
    float3 result = float3(0.0f, 0.0f, 0.0f);
    
    for (int c = 0; c < 3; ++c) {
        float val = color[c];
        float threshold = 0.5f;
        float quantized = val < threshold ? 0.0f : 1.0f;
        float err = (val - quantized) * intensity;
        
        result[c] = quantized;
        
        next_error = float2(
            error.x + err * 7.0f / 48.0f,
            error.y + err * 3.0f / 48.0f
        );
        error = next_error;
    }
    
    return result;
}
