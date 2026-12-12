#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uContrast = 1.0;             // 0.5 = 50% contrast, 2.0 = 200%
uniform float uBrightness = 1.0;           // 0.5 = 50% brightness, 1.5 = 150%
uniform float uSaturation = 1.0;           // 0.0 = grayscale, 1.0 = full color
uniform float uGamma = 2.2;                // Gamma correction
uniform float uColorTint = 0.0;            // 0.0 = none, 1.0 = full tint
uniform float uColorTintHue = 0.0;         // Hue angle (0-360)
uniform float uColorTintSat = 1.0;         // Saturation (0-1)

void main() {
    vec2 uv = varying_texcoord;
    
    // Sample texture
    vec4 color = texture2D(al_tex, uv);
    
    // Apply gamma
    color.rgb = pow(color.rgb, vec3(1.0 / uGamma));
    
    // Convert to grayscale for saturation calculation
    float gray = dot(color.rgb, vec3(0.299, 0.587, 0.114));
    
    // Apply saturation
    vec3 saturation_matrix = vec3(
        0.0, 0.349, 0.681,
        0.131, 0.769, 0.103,
        0.681, 0.189, 0.130
    );
    vec3 lms = color.rgb * saturation_matrix;
    lms.r *= uSaturation;
    vec3 rgb_back = lms * vec3(0.948, 0.436, 0.212);
    color.rgb = mix(rgb_back, vec3(gray), uSaturation);
    
    // Apply brightness
    color.rgb *= uBrightness;
    
    // Apply contrast
    color.rgb = (color.rgb - 0.5) * uContrast + 0.5;
    color.rgb = clamp(color.rgb, 0.0, 1.0);
    
    // Apply color tint
    if (uColorTint > 0.001) {
        // Convert to HSV
        float length = length(color.rgb);
        float angle = atan(color.rgb.y, color.rgb.x);
        vec3 hsv = vec3(length, 1.0, angle / 6.28318);
        
        // Rotate hue
        hsv.z += uColorTintHue * 0.01745; // Convert degrees to radians
        hsv.z = mod(hsv.z, 6.28318);
        
        // Apply saturation to tint
        hsv.y = mix(hsv.y, uColorTintSat, uColorTint);
        
        // Convert back to RGB
        float c = hsv.y * (1.0 - hsv.z);
        float x = c * (1.0 - hsv.w);
        float m = 1.0 - hsv.z - x;
        
        vec3 tint_rgb = vec3(
            c * hsv.x + x,
            c * hsv.y + y,
            c * hsv.z + z
        );
        
        color.rgb = mix(color.rgb, tint_rgb, uColorTint);
    }
    
    // Apply gamma again
    color.rgb = pow(color.rgb, vec3(uGamma));
    
    // Convert to monochrome
    float luma = dot(color.rgb, vec3(0.299, 0.587, 0.114));
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, luma);
    
    layout(location = 0) out vec4 color_out;
}
