#ifdef GL_ES
precision mediump float;
#endif

layout(location = 0) in vec2 fragTexCoord;
layout(binding = 0) uniform sampler2D al_tex;

layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uGrain;     // 0.0 to 0.25
uniform float uScanlines; // 0.0 to 0.5
uniform float uVignette;  // 0.0 to 1.0

float rand(vec2 co) {
    return fract(sin(dot(co, vec2(12.9898, 78.233)) + iTime * 19.19) * 43758.5453);
}

void main() {
    vec2 uv = varying_texcoord;
    vec3 col = texture2D(al_tex, uv).rgb;

    // 1. Animated Monochrome Grain
    float n = (rand(uv * iResolution) - 0.5) * uGrain;
    col += vec3(n);

    // 2. Crisp Horizontal Scanlines
    float scan = sin(uv.y * iResolution.y * 3.1415926) * 0.5 + 0.5;
    col *= 1.0 - (uScanlines * 0.35 * (1.0 - scan));

    // 3. Radial Vignette
    vec2 d = uv - 0.5;
    float vig = 1.0 - dot(d, d) * (uVignette * 1.6);
    col *= clamp(vig, 0.0, 1.0);

    gl_FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
