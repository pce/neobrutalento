#version 330
// Vulkan GLSL 1.0 / ES 3.0 compatible
// Cinematic High-Quality Film Grain Effect

layout(location = 0) in vec2 fragTexCoord;
layout(location = 0) out vec4 color_out;

layout(std430, binding = 0) uniform Uniforms {
    vec2 resolution;
    float iTime;
    float uFilmGrainIntensity;
    float uFilmGrainScale;
    float uFilmGrainType;
    float uFilmGrainContrast;
};

layout(binding = 1) uniform sampler2D videoTexture;

// Simple pseudo-random
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 313.7))) * 43758.5453123);
}

// Blue noise pattern
float blue_noise(vec2 pos) {
    float pattern[64] = float[](
        0.0,  0.5,  0.5,  1.0,
        0.5,  0.5,  1.0,  1.0,
        0.5,  1.0,  1.0,  1.0,
        1.0,  1.0,  1.0,  1.0,
        0.5,  0.5,  1.0,  1.0,
        0.5,  0.5,  1.0,  1.0,
        0.5,  1.0,  1.0,  1.0,
        1.0,  1.0,  1.0,  1.0
    );
    
    int x = int(mod(pos.x, 8.0));
    int y = int(mod(pos.y, 8.0));
    int index = y * 8 + x;
    return pattern[index];
}

// Value noise (simplified)
float value_noise(vec2 pos) {
    vec2 i = floor(pos);
    vec2 f = fract(pos);
    f = f * f * (3.0 - 2.0 * f);
    
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

void main() {
    vec2 uv = fragTexCoord;
    
    // Sample input texture
    vec4 input = texture(videoTexture, uv);
    float luma = dot(input.rgb, vec3(0.299, 0.587, 0.114));
    
    // Apply contrast
    luma = clamp((luma - 0.5) * uFilmGrainContrast + 0.5, 0.0, 1.0);
    
    // Generate grain
    float grain = 0.0;
    if (uFilmGrainIntensity > 0.001) {
        float scale = uFilmGrainScale;
        vec2 grain_uv = uv * scale;
        
        if (uFilmGrainType > 0.5 && uFilmGrainType < 1.5) {
            // Blue noise
            grain = blue_noise(grain_uv);
        } else if (uFilmGrainType > 1.5) {
            // Value noise
            grain = value_noise(grain_uv);
        } else {
            // Random
            grain = hash(grain_uv);
        }
        
        // Adjust grain based on intensity
        grain = (grain - 0.5) * uFilmGrainIntensity * 2.0;
    }
    
    // Apply grain
    float final_luma = luma + grain;
    final_luma = clamp(final_luma, 0.0, 1.0);
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, final_luma);
    
    color_out = vec4(out_col, 1.0);
}
