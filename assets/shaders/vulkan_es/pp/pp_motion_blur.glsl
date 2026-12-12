#version 330
// Vulkan GLSL 1.0 / ES 3.0 compatible
// Cinematic High-Quality Motion Blur

layout(location = 0) in vec2 fragTexCoord;
layout(location = 0) out vec4 color_out;

layout(std430, binding = 0) uniform Uniforms {
    vec2 resolution;
    vec2 uFocalPoint;
    float uBlurAmount;
};

layout(binding = 1) uniform sampler2D videoTexture;

void main() {
    if (uBlurAmount <= 0.0005) {
        color_out = texture(videoTexture, fragTexCoord);
        return;
    }

    vec2 dir = fragTexCoord - uFocalPoint;
    vec3 accum = vec3(0.0);

    for (int i = 0; i < 8; ++i) {
        float t = float(i) / 7.0;
        vec2 uv = clamp(fragTexCoord - dir * (t * uBlurAmount), 0.001, 0.999);
        accum += texture(videoTexture, uv).rgb;
    }

    color_out = vec4(accum / 8.0, 1.0);
}
