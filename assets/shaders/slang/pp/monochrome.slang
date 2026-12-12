// @tag: SHADER // POST-PROCESSING
// @title: monochrome.slang
// @desc: High-quality monochrome conversion with L*a*b* color space and optional palette dithering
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
    // Step 1: sRGB to linear RGB
    float3 linear_rgb = src.rgb;
    
    // Step 2: Apply gamma correction (sRGB EOTF)
    float3 srgb_rgb = gamma_to_srgb(linear_rgb);
    
    // Step 3: Convert to XYZ
    float3 xyz = rgb_to_xyz(srgb_rgb);
    
    // Step 4: Convert to L*a*b*
    float3 lab = xyz_to_lab(xyz);
    
    // L* is luminance (0.0..1.0), a* and b* are chromaticity
    float L = lab.x;
    float a = lab.y;
    float b = lab.z;
    
    // --- Monochrome Conversion Methods ---
    
    // Method 1: Luminance (L*)
    float luminance = L;
    
    // Method 2: Luminance with contrast
    float contrast = 1.0f;
    float luminance_contrast = contrast * (luminance - 0.5f) + 0.5f;
    
    // Method 3: Luminance with gamma
    float gamma = 1.0f;
    float luminance_gamma = pow(luminance, 1.0f / gamma);
    
    // Method 4: Luminance with tone mapping
    float tone_curve = 1.0f;
    float luminance_tone = tone_curve(luminance);
    
    // --- Palette Dithering (if enabled) ---
    
    float3 result_rgb = float3(luminance_tone, luminance_tone, luminance_tone);
    
    if (use_palette) {
        // Quantize to palette colors
        float3 quantized = quantize_to_palette(result_rgb, uPalette, 4);
        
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

// Cubic root (for L*a*b* conversion)
float cbrt(float x) {
    return copysign(pow(abs(x), 1.0f / 3.0f), x);
}

// Tone mapping curve (Reinhard)
float tone_curve(float v) {
    return v / (v + 1.0f);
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

// Floyd-Steinberg dithering for quantized colors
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
        
        // Distribute error
        next_error = float2(
            error.x + err * 7.0f / 48.0f,
            error.y + err * 3.0f / 48.0f
        );
        error = next_error;
    }
    
    return result;
}
