#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uFlashIntensity = 0.0;       // 0.0 = none, 1.0 = max flash
uniform float uFlashDuration = 0.5;        // Duration in seconds
uniform float uFlashType = 0.0;            // 0 = white, 1 = strobe, 2 = pulse
uniform float uFlashColor = 0.0;           // 0.0 = white, 1.0 = red, 0.5 = yellow

void main() {
    vec2 uv = varying_texcoord;
    
    // Calculate flash progress
    float elapsed = mod(iTime, uFlashDuration);
    float progress = elapsed / uFlashDuration;
    
    float flash_val = 0.0;
    if (uFlashIntensity > 0.001) {
        if (uFlashType > 0.5 && uFlashType < 1.5) {
            // Strobe effect
            float strobe = sin(elapsed * 10.0);
            flash_val = (strobe + 1.0) * 0.5 * uFlashIntensity;
        } else if (uFlashType > 1.5) {
            // Pulse effect
            float pulse = sin(elapsed * 3.14159 * 2.0);
            flash_val = (pulse + 1.0) * 0.5 * uFlashIntensity;
        } else {
            // White flash
            flash_val = uFlashIntensity;
        }
    }
    
    // Sample texture
    vec4 color = texture2D(al_tex, uv);
    
    // Apply flash
    float luma = dot(color.rgb, vec3(0.299, 0.587, 0.114));
    
    // Color-based flash
    if (uFlashColor > 0.5) {
        float r = color.r + flash_val * (1.0 - uFlashColor);
        float g = color.g + flash_val * uFlashColor;
        float b = color.b + flash_val * (1.0 - uFlashColor);
        luma = dot(vec3(r, g, b), vec3(0.299, 0.587, 0.114));
    } else {
        luma = mix(luma, 1.0, flash_val);
    }
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, luma);
    
    layout(location = 0) out vec4 color_out;
}
