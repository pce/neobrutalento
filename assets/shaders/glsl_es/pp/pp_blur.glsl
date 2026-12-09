#version 100 es
// Optimized cinematic blur post-processing with DoF, color grading, and noise
// WebGL / GLSL ES 1.00 compatible

precision mediump float;
precision mediump sampler2D;

uniform sampler2D videoTexture;
uniform vec2 resolution;
uniform float blurAmount;
uniform vec2 focusPoint = vec2(0.5, 0.5);
uniform float depthOfField = 0.0;
uniform float contrast = 1.0;
uniform float colorGrade = 0.0;
uniform float noiseIntensity = 0.0;

// Simple hash function for noise
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 313.7))) * 43758.5453123);
}

// Optimized box blur with shared kernel
void main() {
    vec2 tex_offset = 1.0 / resolution;
    
    // Calculate focus distance based on distance from focus point
    float dist = length(gl_FragCoord.xy - focusPoint);
    float focus_dist = 0.05 + dist * 0.3;
    
    // Apply depth of field blur
    float blur = blurAmount * (1.0 - smoothstep(0.0, 1.0, focus_dist * depthOfField));
    
    // Sample with blur kernel (box blur)
    vec3 result = texture2D(videoTexture, gl_FragCoord.xy).rgb;
    
    if (blur > 0.001) {
        // 3x3 box blur kernel
        float kernel[9] = float[](0.042, 0.084, 0.042, 0.084, 1.0, 0.084, 0.042, 0.084, 0.042);
        vec3 sample[9];
        for (int i = 0; i < 9; i++) {
            sample[i] = texture2D(videoTexture, gl_FragCoord.xy + vec2(tex_offset.x * (i % 3 - 1), tex_offset.y * ((i / 3) - 1))).rgb;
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
        float grain = hash(gl_FragCoord.xy * (1.0 + noiseIntensity * 10.0));
        result += (grain - 0.5) * noiseIntensity * 0.05;
    }
    
    // Recalculate focus distance for final output
    float final_dist = length(gl_FragCoord.xy - focusPoint);
    float final_blur = blurAmount * (1.0 - smoothstep(0.0, 1.0, final_dist * depthOfField));
    
    // Final blur pass for consistency
    if (final_blur > 0.001) {
        float kernel[9] = float[](0.042, 0.084, 0.042, 0.084, 1.0, 0.084, 0.042, 0.084, 0.042);
        vec3 sample[9];
        for (int i = 0; i < 9; i++) {
            sample[i] = texture2D(videoTexture, gl_FragCoord.xy + vec2(tex_offset.x * (i % 3 - 1), tex_offset.y * ((i / 3) - 1))).rgb;
        }
        result = dot(sample, kernel);
    }
    
    gl_FragColor = vec4(result, 1.0);
}
