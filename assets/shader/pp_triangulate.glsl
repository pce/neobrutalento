#ifdef GL_ES
precision mediump float;
#endif

varying vec2 varying_texcoord;
uniform sampler2D al_tex;

uniform vec2  iResolution;
uniform float uCellSize;     // Triangle size in pixels (e.g., 24.0; <= 1.0 = bypass)
uniform float uFadeProgress; // 0.0 = fully visible, 1.0 = wiped out (scene transition)

// Deterministic hash per triangle cell
float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

void main() {
    if (uCellSize <= 1.5 && uFadeProgress <= 0.001) {
        gl_FragColor = texture2D(al_tex, varying_texcoord);
        return;
    }

    float size = max(4.0, uCellSize);
    vec2 px = varying_texcoord * iResolution;

    // Skewed grid coordinates for equilateral triangles
    vec2 grid = px / size;
    vec2 id = floor(grid);
    vec2 f = fract(grid);

    // Split each square cell diagonally into upper/lower triangle
    float tri_half = step(1.0, f.x + f.y);
    vec2 tri_id = id + vec2(tri_half * 0.5, tri_half * 0.25);

    // Sample color at the centroid of the triangle
    vec2 center_uv = clamp(((id + vec2(0.33 + tri_half * 0.33)) * size) / iResolution, 0.001, 0.999);
    vec3 col = texture2D(al_tex, center_uv).rgb;

    // Crisp 1px wireframe edge along triangle hypotenuse & borders
    float edge = min(min(f.x, f.y), abs(f.x + f.y - 1.0));
    float wire = smoothstep(0.0, 0.06, edge);
    col = mix(vec3(0.067), col, wire);

    // Brutalist per-triangle fade transition
    if (uFadeProgress > 0.001) {
        float cell_threshold = hash21(tri_id);
        if (cell_threshold < uFadeProgress) {
            col = vec3(0.067, 0.067, 0.067); // Wipe to theme.ink (#111111)
        }
    }

    gl_FragColor = vec4(col, 1.0);
}
