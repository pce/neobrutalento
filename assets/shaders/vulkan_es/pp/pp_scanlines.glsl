#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uScanlineDensity = 4.0;      // Line density (lines per screen height)
uniform float uScanlineDarkness = 0.3;     // 0.0 = none, 1.0 = max dark
uniform float uScanlineAnimated = 0.0;     // 0.0 = static, 1.0 = scrolling
uniform float uScanlineOffset = 0.0;       // Initial offset

void main() {
    vec2 uv = varying_texcoord;
    
    // Calculate scanline position
    float scanline_pos = uv.y * iResolution.y;
    float line_spacing = iResolution.y / uScanlineDensity;
    float line_pos = mod(scanline_pos + uScanlineOffset, line_spacing);
    
    // Calculate scanline darkness
    float darkness = 0.0;
    if (uScanlineDarkness > 0.001) {
        float line_width = line_spacing * uScanlineDarkness;
        float dist_from_line = abs(line_pos - line_spacing * 0.5);
        darkness = 1.0 - smoothstep(0.0, line_width, dist_from_line);
    }
    
    // Add animation if enabled
    if (uScanlineAnimated > 0.5) {
        float speed = 0.5 + (uScanlineAnimated - 0.5) * 2.0;
        uScanlineOffset += speed;
    }
    
    // Sample texture
    vec4 color = texture2D(al_tex, uv);
    
    // Apply scanlines
    float luma = dot(color.rgb, vec3(0.299, 0.587, 0.114));
    float adjusted_luma = luma * (1.0 - darkness);
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, adjusted_luma);
    
    layout(location = 0) out vec4 color_out;
}
