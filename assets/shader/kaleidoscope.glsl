#ifdef GL_ES
precision highp float;
#endif

varying vec2 varying_texcoord;

// Standard & Game-Uniforms
uniform vec2  iResolution;
uniform float iTime;
uniform vec2  uCamOffset;
uniform float uAudioBass;
uniform float uShapeDensity;
uniform float uKaleidoscopeSegments = 8.0f;  // Number of mirror segments
uniform float uKaleidoscopeZoom = 1.0f;      // Zoom level for kaleidoscope effect
uniform float uKaleidoscopeDistortion = 0.0f; // Distortion intensity

// 2D-Rotationsmatrix
mat2 rot(float a) {
    float s = sin(a), c = cos(a);
    return mat2(c, -s, s, c);
}

// Signed Distance Function for kaleidoscope geometry
float map(vec3 p) {
    // Apply kaleidoscope symmetry
    float angle = atan(p.y, p.x);
    float segments = uKaleidoscopeSegments * 2.0;
    float normalized_angle = mod(angle * segments, 2.0 * 3.14159);
    normalized_angle = abs(normalized_angle - 3.14159);
    
    vec3 q = vec3(p.x, p.y, p.z);
    q.z = mod(p.z + iTime * (2.0 + uShapeDensity * 3.0), 4.0) - 2.0;
    q.xy = mod(p.xy + 2.0, 4.0) - 2.0;
    
    // Apply distortion
    float dist = length(q.xy);
    float distortion = uKaleidoscopeDistortion;
    q.xy *= rot(distortion * dist * iTime * 0.5);
    
    // Geometry: layered rings with kaleidoscope symmetry
    float scale = 0.55 + uAudioBass * 0.25;
    vec3 d = abs(q) - vec3(scale);
    float box = length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
    
    float inner = length(q) - (scale * 1.15);
    return max(box, -inner);
}

void main() {
    // UV on -1.0 to +1.0 centered (with aspect ratio)
    vec2 uv = (varying_texcoord * 2.0 - 1.0);
    uv.x *= iResolution.x / iResolution.y;
    
    // Kaleidoscope camera
    vec3 ro = vec3(uCamOffset.x * 0.002, uCamOffset.y * 0.002, -3.0);
    vec3 rd = normalize(vec3(uv, 1.2));
    
    // Raymarching with kaleidoscope symmetry
    float t = 0.0;
    float d = 0.0;
    for (int i = 0; i < 48; i++) {
        vec3 p = ro + rd * t;
        d = map(p);
        if (d < 0.002 || t > 25.0) break;
        t += d;
    }
    
    // Monochrome shading with kaleidoscope pattern
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    
    vec3 color = col_bg;
    if (t < 25.0) {
        float fog = 1.0 - clamp(t / 25.0, 0.0, 1.0);
        float shade = floor(fog * 4.0) / 3.0;
        color = mix(col_bg, col_ink, shade);
        
        // Add kaleidoscope ring pattern
        float ring_angle = atan(p.y, p.x);
        float segments = uKaleidoscopeSegments * 2.0;
        float ring_index = mod(ring_angle * segments, 2.0 * 3.14159);
        ring_index = abs(ring_index - 3.14159);
        float ring_pattern = sin(ring_index * 4.0 + iTime * 2.0);
        color = mix(color, vec3(0.5), clamp(ring_pattern + 0.5, 0.0, 1.0) * 0.3);
    }
    
    gl_FragColor = vec4(color, 1.0);
}
