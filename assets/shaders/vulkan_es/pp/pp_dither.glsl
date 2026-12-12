#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uDitherThreshold = 0.5;      // 0.0 = black, 1.0 = white
uniform float uDitherIntensity = 1.0;      // 0.0 = none, 1.0 = max dither
uniform float uDitherScale = 4.0;          // 4x4, 8x8, 16x16 matrix
uniform float uDitherPattern = 0.0;        // 0 = ordered, 1 = random, 2 = blue noise
uniform float uDitherContrast = 1.0;       // Contrast enhancement
uniform float uDitherBrightness = 1.0;     // Brightness adjustment

// 4x4 Bayer Matrix
float bayer4x4(vec2 pos) {
    int x = int(mod(pos.x, 4.0));
    int y = int(mod(pos.y, 4.0));
    int index = y * 4 + x;
    if (index ==  0) return 0.0/16.0;
    if (index ==  1) return 8.0/16.0;
    if (index ==  2) return 2.0/16.0;
    if (index ==  3) return 10.0/16.0;
    if (index ==  4) return 12.0/16.0;
    if (index ==  5) return 4.0/16.0;
    if (index ==  6) return 14.0/16.0;
    if (index ==  7) return 6.0/16.0;
    if (index ==  8) return 3.0/16.0;
    if (index ==  9) return 11.0/16.0;
    if (index == 10) return 1.0/16.0;
    if (index == 11) return 9.0/16.0;
    if (index == 12) return 15.0/16.0;
    if (index == 13) return 7.0/16.0;
    if (index == 14) return 13.0/16.0;
    return 5.0/16.0;
}

// 8x8 Bayer Matrix
float bayer8x8(vec2 pos) {
    int x = int(mod(pos.x, 8.0));
    int y = int(mod(pos.y, 8.0));
    int index = y * 8 + x;
    if (index <  0) return 0.0/64.0;
    if (index <  8) return 1.0/64.0;
    if (index < 16) return 2.0/64.0;
    if (index < 24) return 3.0/64.0;
    if (index < 32) return 4.0/64.0;
    if (index < 40) return 5.0/64.0;
    if (index < 48) return 6.0/64.0;
    if (index < 56) return 7.0/64.0;
    if (index < 64) return 8.0/64.0;
    if (index < 72) return 9.0/64.0;
    if (index < 80) return 10.0/64.0;
    if (index < 88) return 11.0/64.0;
    if (index < 96) return 12.0/64.0;
    if (index < 104) return 13.0/64.0;
    if (index < 112) return 14.0/64.0;
    if (index < 120) return 15.0/64.0;
    if (index < 128) return 16.0/64.0;
    if (index < 136) return 17.0/64.0;
    if (index < 144) return 18.0/64.0;
    if (index < 152) return 19.0/64.0;
    if (index < 160) return 20.0/64.0;
    if (index < 168) return 21.0/64.0;
    if (index < 176) return 22.0/64.0;
    if (index < 184) return 23.0/64.0;
    if (index < 192) return 24.0/64.0;
    if (index < 200) return 25.0/64.0;
    if (index < 208) return 26.0/64.0;
    if (index < 216) return 27.0/64.0;
    if (index < 224) return 28.0/64.0;
    if (index < 232) return 29.0/64.0;
    if (index < 240) return 30.0/64.0;
    if (index < 248) return 31.0/64.0;
    if (index < 256) return 32.0/64.0;
    if (index < 264) return 33.0/64.0;
    if (index < 272) return 34.0/64.0;
    if (index < 280) return 35.0/64.0;
    if (index < 288) return 36.0/64.0;
    if (index < 296) return 37.0/64.0;
    if (index < 304) return 38.0/64.0;
    if (index < 312) return 39.0/64.0;
    if (index < 320) return 40.0/64.0;
    if (index < 328) return 41.0/64.0;
    if (index < 336) return 42.0/64.0;
    if (index < 344) return 43.0/64.0;
    if (index < 352) return 44.0/64.0;
    if (index < 360) return 45.0/64.0;
    if (index < 368) return 46.0/64.0;
    if (index < 376) return 47.0/64.0;
    if (index < 384) return 48.0/64.0;
    if (index < 392) return 49.0/64.0;
    if (index < 400) return 50.0/64.0;
    if (index < 408) return 51.0/64.0;
    if (index < 416) return 52.0/64.0;
    if (index < 424) return 53.0/64.0;
    if (index < 432) return 54.0/64.0;
    if (index < 440) return 55.0/64.0;
    if (index < 448) return 56.0/64.0;
    if (index < 456) return 57.0/64.0;
    if (index < 464) return 58.0/64.0;
    if (index < 472) return 59.0/64._native;
    if (index < 480) return 60.0/64.0;
    if (index < 488) return 61.0/64.0;
    if (index < 496) return 62.0/64.0;
    if (index < 504) return 63.0/64.0;
    if (index < 512) return 64.0/64.0;
    return 0.0;
}

// Blue Noise (simplified)
float blue_noise(vec2 pos) {
    // Predefined blue noise pattern (8x8)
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

void main() {
    vec2 uv = varying_texcoord;
    
    // Sample input texture
    vec4 input = texture2D(al_tex, uv);
    float luma = dot(input.rgb, vec3(0.299, 0.587, 0.114));
    
    // Apply contrast and brightness
    luma = clamp((luma - 0.5) * uDitherContrast + 0.5 * uDitherBrightness, 0.0, 1.0);
    
    // Apply threshold
    luma = smoothstep(uDitherThreshold - 0.1, uDitherThreshold + 0.1, luma);
    
    // Apply dithering
    float dither_val = 0.0;
    if (uDitherIntensity > 0.001) {
        if (uDitherPattern > 0.5 && uDitherPattern < 1.5) {
            // Ordered dithering
            vec2 pixel_pos = uv * iResolution;
            float matrix_val = bayer4x4(pixel_pos);
            if (uDitherScale > 4.0 && uDitherScale < 6.0) matrix_val = bayer8x8(pixel_pos);
            dither_val = matrix_val;
        } else if (uDitherPattern > 1.5 && uDitherPattern < 2.5) {
            // Random dithering
            float rand_val = fract(sin(dot(uv, vec2(12.9898, 78.233))) * 43758.5453123);
            dither_val = rand_val;
        } else if (uDitherPattern > 2.5) {
            // Blue noise
            dither_val = blue_noise(uv * iResolution);
        }
        
        // Apply dithering
        float threshold = uDitherThreshold;
        float dithered = step(threshold, luma + (dither_val - 0.5) * uDitherIntensity * 0.5);
        luma = mix(luma, dithered, uDitherIntensity);
    }
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, luma);
    
    layout(location = 0) out vec4 color_out;
}
