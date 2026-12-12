#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uGlitchIntensity = 0.0;      // 0.0 = none, 1.0 = max glitch
uniform float uGlitchHorizontal = 0.0;     // Horizontal displacement
uniform float uGlitchVertical = 0.0;       // Vertical displacement
uniform float uGlitchColorShift = 0.0;     // RGB color shift
uniform float uGlitchPhase = 0.0;          // Phase offset (animation)
uniform float uGlitchRandom = 0.0;         // 0.0 = deterministic, 1.0 = random

void main() {
    vec2 uv = varying_texcoord;
    
    // Calculate time-based phase
    float phase = uGlitchPhase + iTime * 2.0;
    
    // Calculate displacement
    float h_offset = uGlitchHorizontal;
    float v_offset = uGlitchVertical;
    
    // Add random component
    if (uGlitchRandom > 0.5) {
        float rand_val = fract(sin(phasephase * 3.0) * 100.0);
        h_offset += rand_val * 0.01;
        v_offset += rand_val * 0.01;
    }
    
    // Sample with displacement
    vec4 displaced = texture2D(al_tex, uv + vec2(h_offset, v_offset));
    
    // Apply color shift
    float r = displaced.r + uGlitchColorShift * 0.1;
    float g = displaced.g;
    float b = displaced.b + uGlitchColorShift * 0.1;
    
    // Add RGB split effect
    if (uGlitchIntensity > 0.5) {
        float split = (uGlitchIntensity - 0.5) * 2.0;
        float r_split = texture2D(al_tex, uv + vec2(split, 0.0)).r;
        float b_split = texture2D(al_tex, uv - vec2(split, 0.0)).b;
        r = mix(r, r_split, 0.5);
        b = mix(b, b_split, 0.5);
    }
    
    vec3 color = vec3(r, g, b);
    
    // Apply contrast
    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    luma = clamp((luma - 0.5) * 1.2 + 0.5, 0.0, 1.0);
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, luma);
    
    layout(location = 0) out vec4 color_out;
}
