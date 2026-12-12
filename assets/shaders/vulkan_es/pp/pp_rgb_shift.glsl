#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uRGBShiftIntensity = 0.0;    // 0.0 = none, 1.0 = max shift
uniform float uRGBShiftHorizontal = 2.0;   // Horizontal shift in pixels
uniform float uRGBShiftVertical = 0.0;     // Vertical shift in pixels
uniform float uRGBShiftPhase = 0.0;        // Phase offset (animation)

void main() {
    vec2 uv = varying_texcoord;
    
    // Calculate time-based phase
    float phase = uRGBShiftPhase + iTime * 0.5;
    
    // Calculate displacement with phase
    float h_offset = uRGBShiftHorizontal + sin(phasephase * 3.0) * 0.5;
    float v_offset = uRGBShiftVertical + sin(phasephase * 3.0) * 0.5;
    
    // Sample RGB channels with offset
    vec4 red = texture2D(al_tex, uv + vec2(h_offset, v_offset));
    vec4 green = texture2D(al_tex, uv + vec2(h_offset * 0.5, v_offset * 0.5));
    vec4 blue = texture2D(al_tex, uv - vec2(h_offset, v_offset));
    
    // Combine channels
    vec3 color = vec3(
        mix(red.r, blue.r, uRGBShiftIntensity),
        green.r,
        mix(red.b, blue.b, uRGBShiftIntensity)
    );
    
    // Apply contrast
    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    luma = clamp((luma - 0.5) * 1.1 + 0.5, 0.0, 1.0);
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, luma);
    
    layout(location = 0) out vec4 color_out;
}
