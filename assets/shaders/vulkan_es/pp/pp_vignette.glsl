#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uVignetteDarkness = 0.3;     // 0.0 = none, 1.0 = max dark
uniform float uVignetteRadius = 0.8;       // 0.0 = full screen, 1.0 = center only
uniform float uVignetteSoftness = 0.5;     // 0.0 = hard, 1.0 = soft
uniform float uVignetteColor = 0.0;        // 0.0 = black, 1.0 = white overlay
uniform float uVignetteAnimated = 0.0;     // 0.0 = static, 1.0 = pulsing

void main() {
    vec2 uv = varying_texcoord;
    
    // Calculate distance from center (normalized 0.0 to 1.0)
    float dist = length(uv);
    
    // Apply radius
    dist = clamp(dist, 0.0, uVignetteRadius);
    
    // Calculate vignette factor
    float vignette = 1.0;
    if (uVignetteDarkness > 0.001) {
        float falloff = 1.0 - dist / uVignetteRadius;
        falloff = pow(falloff, 2.0 / uVignetteSoftness);
        
        // Add animation if enabled
        if (uVignetteAnimated > 0.5) {
            float pulse = sin(iTime * 2.0) * 0.1;
            falloff = clamp(falloff + pulse, 0.0, 1.0);
        }
        
        vignette = falloff;
    }
    
    // Sample texture
    vec4 color = texture2D(al_tex, uv);
    
    // Apply vignette
    float luma = dot(color.rgb, vec3(0.299, 0.587, 0.114));
    float adjusted_luma = mix(luma, luma * (1.0 - uVignetteDarkness), vignette);
    
    // Apply color overlay
    vec3 overlay = vec3(uVignetteColor);
    vec3 final_color = mix(color.rgb, overlay, uVignetteDarkness * (1.0 - vignette));
    
    // Convert to monochrome
    float final_luma = dot(final_color, vec3(0.299, 0.587, 0.114));
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, final_luma);
    
    layout(location = 0) out vec4 color_out;
}
