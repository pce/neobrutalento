#version 140
// Vulkan GLSL 1.0 / ES 3.0 compatible
// Cinematic High-Quality Box Blur with Depth of Field

layout(location = 0) in vec2 fragTexCoord;
layout(location = 0) out vec4 color_out;

layout(std430, binding = 0) uniform Uniforms {
    vec2 resolution;
    float blurAmount;
    float focusPointX;
    float focusPointY;
    float depthOfField;
    float contrast;
    float colorGrade;
    float noiseIntensity;
};

layout(binding = 1) uniform sampler2D videoTexture;

// Simple hash function for noise
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 313.7))) * 43758.5453123);
}

void main() {
    vec2 tex_offset = 1.0 / resolution;
    
    // Calculate focus distance based on distance from focus point
    vec2 dir = fragTexCoord - vec2(focusPointX, focusPointY);
    float dist = length(dir);
    float focus_dist = 0.05 + dist * 0.3;
    
    // Apply depth of field blur
    float blur = blurAmount * (1.0 - smoothstep(0.0, 1.0, focus_dist * depthOfField));
    
    // Sample with blur kernel (3x3 box blur)
    vec3 result = texture(videoTexture, fragTexCoord).rgb;
    
    if (blur > 0.001) {
        float kernel[9] = float[](0.042, 0.084, 0.042, 0.084, 1.0, 0.084, 0.042, 0.084, 0.042);
        vec3 sample[9];
        for (int i = 0; i < 9; i++) {
            sample[i] = texture(videoTexture, fragTexCoord + vec2(tex_offset.x * (i % 3 - 1), tex_offset.y * ((i / 3) - 1))).rgb;
        }
        result = dot(sample, kernel);
    }
    
    // Apply contrast
    result = clamp(result * contrast + (1.0 - contrast) * 0.5, 0.0, 1.0);
    
    // Apply color grading
    if (colorGrade > 0.0) {
        vec3 grade = vec3(0.0);
        if (colorGrade < 0.5) {
            // Warm (cinematic sunset)
            grade = vec3(1.0, 0.8, 0.6) * colorGrade * 0.3;
        } else {
            // Cool (cinematic night)
            grade = vec3(0.6, 0.8, 1.0) * (colorGrade - 0.5) * 0.3;
        }
        result += grade;
    }
    
    // Add film grain/noise
    if (noiseIntensity > 0.001) {
        float grain = hash(fragTexCoord * (1.0 + noiseIntensity * 10.0));
        result += (grain - 0.5) * noiseIntensity * 0.05;
    }
    
    // Final blur pass for consistency
    float final_dist = length(fragTexCoord - vec2(focusPointX, focusPointY));
    float final_blur = blurAmount * (1.0 - smoothstep(0.0, 1.0, final_dist * depthOfField));
    
    if (final_blur > 0.001) {
        float kernel[9] = float[](0.042, 0.084, 0.042, 0.084, 1.0, 0.084, 0.042, 0.084, 0.042);
        vec3 sample[9];
        for (int i = 0; i < 9; i++) {
            sample[i] = texture(videoTexture, fragTexCoord + vec2(tex_offset.x * (i % 3 - 1), tex_offset.y * ((i / 3) - 1))).rgb;
        }
        result = dot(sample, kernel);
    }
    
    color_out = vec4(result, 1.0);
}
