#version 100
precision highp float;

uniform sampler2D al_tex;
uniform vec2 iResolution;
uniform float iTime;
uniform float uAmbient;        // Base ambient light level (0.12 = dark theater, 1.0 = house lights on)
uniform int uLightCount;       // Active PointLight count (0..16)

// Packed per-light arrays in screen-space pixel coordinates:
// uLightPos[i]    = vec2(screen_x, screen_y)
// uLightColor[i]  = vec3(r, g, b)
// uLightParams[i] = vec3(radius_px, intensity, flicker)
uniform vec2 uLightPos[16];
uniform vec3 uLightColor[16];
uniform vec3 uLightParams[16];

varying vec2 varying_texcoord;
varying vec4 varying_color;

const int MAX_LIGHTS = 16;

void main() {
    vec4 scene = texture2D(al_tex, varying_texcoord) * varying_color;

    // Convert normalized Allegro UV (bottom-left origin in FBO) to top-left screen pixel coords
    vec2 frag_px = vec2(
        varying_texcoord.x * iResolution.x,
        (1.0 - varying_texcoord.y) * iResolution.y
    );

    vec3 accum_light = vec3(uAmbient);

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) break;

        float radius    = max(1.0, uLightParams[i].x);
        float intensity = uLightParams[i].y;
        float flicker   = uLightParams[i].z;

        float dist = distance(frag_px, uLightPos[i]);
        if (dist < radius) {
            // Smooth quadratic falloff: 1.0 at center -> 0.0 at outer radius
            float norm = 1.0 - (dist / radius);
            float atten = norm * norm;

            // Subtle projector / neon tube flicker modulation
            float mod_flicker = 1.0 - flicker * 0.5 * (0.5 + 0.5 * sin(iTime * 29.0 + float(i) * 4.1));
            accum_light += uLightColor[i] * (intensity * atten * mod_flicker);
        }
    }

    // Preserve crisp monochrome contrast while clamping specular blowout
    vec3 lit_rgb = scene.rgb * min(accum_light, vec3(1.45));
    gl_FragColor = vec4(lit_rgb, scene.a);
}
