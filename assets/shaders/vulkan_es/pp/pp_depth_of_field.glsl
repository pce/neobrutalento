#ifdef GL_ES
precision highp float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex; // Input texture
uniform sampler2D al_depth; // Depth buffer
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uFocusDistance = 5.0;        // Focus distance
uniform float uFocusAperture = 0.01;       // Aperture size (0.0 = infinity, 1.0 = wide open)
uniform float uFocusBlur = 0.0;            // 0.0 = sharp, 1.0 = max blur
uniform float uFocusRadius = 1.0;          // Focus radius
uniform float uDoFIntensity = 0.8;         // 0.0 = none, 1.0 = max blur

void main() {
    vec2 uv = varying_texcoord;
    
    // Sample color and depth
    vec4 color = texture2D(al_tex, uv);
    float depth = texture2D(al_depth, uv).r;
    
    // Calculate focus blur
    float blur_amount = 0.0;
    if (uFocusBlur > 0.001 && uFocusAperture > 0.001) {
        float depth_diff = abs(depth - uFocusDistance);
        float max_depth = 10.0; // Adjust based on scene
        float normalized_diff = depth_diff / max_depth;
        
        // Blur increases with distance from focus
        float aperture_factor = uFocusAperture * 2.0;
        blur_amount = normalized_diff * aperture_factor * uFocusBlur;
        
        // Apply focus radius
        blur_amount = min(blur_amount, uFocusRadius);
    }
    
    // Apply blur kernel
    float blur_radius = blur_amount * uDoFIntensity;
    
    float luma = 0.0;
    float total_weight = 0.0;
    
    // Gaussian blur kernel
    int kernel_size = int(blur_radius * 4.0);
    if (kernel_size < 3) kernel_size = 3;
    if (kernel_size > 15) kernel_size = 15;
    
    int radius = kernel_size / 2;
    
    for (int y = -radius; y <= radius; y++) {
        for (int x = -radius; x <= radius; x++) {
            vec2 sample_uv = uv + vec2(float(x), float(y)) * blur_radius;
            sample_uv = clamp(sample_uv, 0.0, 1.0);
            
            vec4 sample = texture2D(al_tex, sample_uv);
            float weight = exp(-(x*x + y*y) / (2.0 * blur_radius * blur_radius));
            
            luma += dot(sample.rgb, vec3(0.299, 0.587, 0.114)) * weight;
            total_weight += weight;
        }
    }
    
    float final_luma = luma / total_weight;
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, final_luma);
    
    layout(location = 0) out vec4 color_out;
}
