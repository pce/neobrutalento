// Vulkan GLSL 1.0 / ES 3.0 compatible
// Cinematic High-Quality Sobel Edge Detection

layout(std430) uniform Uniforms {
    vec2 resolution;
    float edgeThreshold;
    float contrast;
    float colorGrade;
    float noiseIntensity;
};

in vec2 fragTexCoord;
out vec4 color_out;

uniform sampler2D videoTexture;

// Sobel kernel for edge detection
float kernel[9] = float[](
    -1, -2, -1,
     0,  4,  0,
     1,  2,  1
);

void main() {
    vec2 tex_offset = 1.0 / resolution;
    
    // Sample 3x3 neighborhood
    vec3 sample[9];
    for (int i = 0; i < 9; i++) {
        sample[i] = texture(videoTexture, fragTexCoord + vec2(tex_offset.x * (i % 3 - 1), tex_offset.y * ((i / 3) - 1))).rgb;
    }
    
    // Apply Sobel kernel
    vec3 edgeColor = vec3(0.0);
    for (int i = 0; i < 9; i++) {
        edgeColor += sample[i] * kernel[i];
    }
    
    // Calculate edge magnitude
    float edgeMagnitude = length(edgeColor);
    
    // Apply threshold
    if (edgeMagnitude < edgeThreshold) {
        color_out = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    
    // Normalize edge color
    vec3 normalized = edgeColor / edgeMagnitude;
    
    // Apply contrast
    normalized = clamp(normalized * contrast + (1.0 - contrast) * 0.5, 0.0, 1.0);
    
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
        normalized += grade;
    }
    
    // Add film grain/noise
    if (noiseIntensity > 0.001) {
        float grain = hash(fragTexCoord * (1.0 + noiseIntensity * 10.0));
        normalized += (grain - 0.5) * noiseIntensity * 0.05;
    }
    
    color_out = vec4(normalized, 1.0);
}
