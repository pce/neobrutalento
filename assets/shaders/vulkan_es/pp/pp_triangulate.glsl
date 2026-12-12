#ifdef GL_ES
precision highp float;
#endif

layout(location = 0) in vec2 fragTexCoord;

// Standard & Game-Uniforms
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
    vec2 uCamOffset;
    float uAudioBass;
uniform float uTriangulateIntensity = 0.0;  // 0.0 = off, 1.0 = max
uniform float uTriangulateSpeed = 1.0;      // Animation speed
uniform float uTriangulateScale = 1.0;      // Triangle size

// Triangle generation
float triangle(float t, float scale) {
    float p = sin(t * 3.14159 * 2.0 / 3.0) * sin(t * 3.14159);
    return clamp((p + 1.0) * 0.5, 0.0, 1.0);
}

// Signed Distance Function for triangulate geometry
float map(vec3 p) {
    // Triangulate pattern
    float t = length(p.xy) + p.z;
    float tri_pattern = triangle(t * uTriangulateSpeed, uTriangulateScale);
    
    // Add audio reactivity
    float audio_mod = sin(iTime * 4.0 + p.z * 2.0) * uAudioBass;
    
    // Geometry: layered triangles with audio modulation
    float scale = 0.55 + uAudioBass * 0.25;
    vec3 d = abs(p) - vec3(scale);
    float box = length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
    
    float inner = length(p) - (scale * 1.15);
    float result = max(box, -inner);
    
    // Apply triangulate effect
    result = mix(result, tri_pattern, uTriangulateIntensity);
    
    return result;
}

void main() {
    // UV on -1.0 to +1.0 centered (with aspect ratio)
    vec2 uv = (varying_texcoord * 2.0 - 1.0);
    uv.x *= iResolution.x / iResolution.y;
    
    // Camera
    vec3 ro = vec3(uCamOffset.x * 0.002, uCamOffset.y * 0.002, -3.0);
    vec3 rd = normalize(vec3(uv, 1.2));
    
    // Raymarching with triangulate effect
    float t = 0.0;
    float d = 0.0;
    for (int i = 0; i < 48; i++) {
        vec3 p = ro + rd * t;
        d = map(p);
        if (d < 0.002 || t > 25.0) break;
        t += d;
    }
    
    // Monochrome shading with triangulate pattern
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    
    vec3 color = col_bg;
    if (t < 25.0) {
        float fog = 1.0 - clamp(t / 25.0, 0.0, 1.0);
        float shade = floor(fog * 4.0) / 3.0;
        color = mix(col_bg, col_ink, shade);
        
        // Apply triangulate pattern
        float tri_pattern = triangle(t * uTriangulateSpeed, uTriangulateScale);
        color = mix(color, vec3(tri_pattern), uTriangulateIntensity);
    }
    
    out vec4 color_out = vec4(color, 1.0);
}
