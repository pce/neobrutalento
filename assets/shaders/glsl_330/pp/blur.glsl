#version 450
// Cinematic blur post-processing with radial blur, DoF, color grading, and noise

// Vertex inputs (must match vertex buffer attribute locations)
layout(location = 0) in vec4 al_pos;
layout(location = 1) in vec4 al_color;
layout(location = 2) in vec2 al_texcoord;

// Fragment inputs (must match vertex shader output locations)
layout(location = 0) in vec4 varying_in;
layout(location = 1) in vec2 varying_in_texcoord;

// Uniform block for post-processing parameters
layout(set = 0, binding = 0) uniform PostProcessUBO {
    layout(std430, binding = 0) buffer VideoTexture {
        sampler2D videoTexture;
    };
    layout(std430, binding = 1) uniform Resolution {
        vec2 resolution;
    };
    layout(std430, binding = 2) uniform BlurParams {
        float blurAmount;
        vec2 focusPoint;
        float blurRadius;  // Radius of the blur circle (0.0 = none, 1.0 = full screen)
        float depthOfField;
        float contrast;
        float colorGrade;
        float noiseIntensity;
    };
};

// Simple hash function for noise
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 313.7))) * 43758.5453123);
}

// Radial blur effect
void main() {
    gl_Position = al_pos;
    
    vec2 tex_offset = 1.0 / resolution;
    
    // Calculate distance from focus point
    vec2 dir = varying_in_texcoord - blurParams.focusPoint;
    float dist = length(dir);
    
    // Create radial blur mask
    float blurMask = smoothstep(0.0, blurParams.blurRadius, dist);
    
    // Apply depth of field falloff
    float focus_dist = 0.05 + dist * 0.3;
    float dof = blurParams.blurAmount * (1.0 - smoothstep(0.0, 1.0, focus_dist * blurParams.depthOfField));
    
    // Sample with blur kernel (box blur)
    vec3 result = texture(videoTexture, varying_in_texcoord).rgb;
    
    if (dof > 0.001) {
        // 3x3 box blur kernel
        float kernel[9] = float[](0.042, 0.084, 0.042, 0.084, 1.0, 0.084, 0.042, 0.084, 0.042);
        vec3 sample[9];
        for (int i = 0; i < 9; i++) {
            sample[i] = texture(videoTexture, varying_in_texcoord + vec2(tex_offset.x * (i % 3 - 1), tex_offset.y * ((i / 3) - 1))).rgb;
        }
        result = dot(sample, kernel);
    }
    
    // Apply contrast
    result = clamp(result * blurParams.contrast + (1.0 - blurParams.contrast) * 0.5, 0.0, 1.0);
    
    // Apply color grading
    if (blurParams.colorGrade > 0.0) {
        vec3 grade = vec3(0.0);
        if (blurParams.colorGrade < 0.5) {
            // Warm (cinematic sunset)
            grade = vec3(1.0, 0.8, 0.6) * blurParams.colorGrade * 0.3;
        } else {
            // Cool (cinematic night)
            grade = vec3(0.6, 0.8, 1.0) * (blurParams.colorGrade - 0.5) * 0.3;
        }
        result += grade;
    }
    
    // Add film grain/noise
    if (blurParams.noiseIntensity > 0.001) {
        float grain = hash(varying_in_texcoord * (1.0 + blurParams.noiseIntensity * 10.0));
        result += (grain - 0.5) * blurParams.noiseIntensity * 0.05;
    }
    
    // Apply radial blur mask
    result *= blurMask;
    
    // Add vignette effect
    float vignette = 1.0 - smoothstep(0.0, 0.5, dist);
    result *= vignette;
    
    varying_color = vec4(result, 1.0);
}
