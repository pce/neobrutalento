#ifdef GL_ES
precision mediump float;
#endif

varying vec2 varying_texcoord;
uniform sampler2D al_tex;

uniform vec2  uFocalPoint; // Normalized screen coords (0.5, 0.5 = center)
uniform float uBlurAmount; // 0.0 = off, 0.03 = subtle speed, 0.12 = hyper-dash

void main() {
    if (uBlurAmount <= 0.0005) {
        gl_FragColor = texture2D(al_tex, varying_texcoord);
        return;
    }

    vec2 dir = varying_texcoord - uFocalPoint;
    vec3 accum = vec3(0.0);

    for (int i = 0; i < 8; ++i) {
        float t = float(i) / 7.0;
        vec2 uv = clamp(varying_texcoord - dir * (t * uBlurAmount), 0.001, 0.999);
        accum += texture2D(al_tex, uv).rgb;
    }

    gl_FragColor = vec4(accum / 8.0, 1.0);
}
