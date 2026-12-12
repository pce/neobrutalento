// Vulkan GLSL 1.0 / ES 3.0 compatible
// Cinematic High-Quality RGB Glitch Effect

layout(std430) uniform Uniforms {
    float time;
    float glitchAmount;
    float glitchSpeed;
    float glitchIntensity;
    float glitchHorizontal;
    float glitchVertical;
    float glitchColorShift;
    float glitchPhase;
    float glitchRandom;
};

in vec2 fragTexCoord;
out vec4 color_out;

uniform sampler2D videoTexture;

// Simple hash function for noise
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 313.7))) * 43758.5453123);
}

void main() {
    vec2 uv = fragTexCoord;
    
    // Calculate time-based phase
    float phase = glitchPhase + time * glitchSpeed;
    
    // Calculate displacement
    float h_offset = glitchHorizontal;
    float v_offset = glitchVertical;
    
    // Add random component
    if (glitchRandom > 0.5) {
        float rand_val = hash(vec2(phase, fragTexCoord.x)) * 0.02;
        h_offset += rand_val;
        v_offset += rand_val;
    }
    
    // Sample with displacement
    vec4 displaced = texture(videoTexture, uv + vec2(h_offset, v_offset));
    
    // Apply color shift
    float r = displaced.r + glitchColorShift * 0.1;
    float g = displaced.g;
    float b = displaced.b + glitchColorShift * 0.1;
    
    // Add RGB split effect
    if (glitchIntensity > 0.0) {
        float split = glitchIntensity * 0.05;
        float r_split = texture(videoTexture, uv + vec2(split, 0.0)).r;
        float b_split = texture(videoTexture, uv - vec2(split, 0.0)).b;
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
    
    color_out = vec4(out_col, 1.0);
}
