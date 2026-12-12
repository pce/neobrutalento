#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex;

layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uSegments; // e.g., 6.0 or 8.0 (0.0 = bypass)
uniform float uSpin;     // Rotation speed

void main() {
    if (uSegments < 2.0) {
        gl_FragColor = texture2D(al_tex, varying_texcoord);
        return;
    }

    vec2 uv = varying_texcoord - 0.5;
    float aspect = iResolution.x / max(1.0, iResolution.y);
    uv.x *= aspect;

    float r = length(uv);
    float a = atan(uv.y, uv.x) + iTime * uSpin;

    float slice = 6.2831853 / uSegments;
    a = mod(a, slice);
    // Mirror alternate slices for seamless kaleidoscope folds
    a = abs(a - slice * 0.5);

    vec2 sample_uv = vec2(cos(a), sin(a)) * r;
    sample_uv.x /= aspect;
    sample_uv = clamp(sample_uv + 0.5, 0.001, 0.999);

    gl_FragColor = texture2D(al_tex, sample_uv);
}
