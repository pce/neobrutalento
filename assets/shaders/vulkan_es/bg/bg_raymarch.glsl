// Vulkan GLSL 1.0 / ES 3.0 compatible
// Standard & Game-Uniforms
layout(std430) uniform Uniforms {
    vec2  iResolution;
    float iTime;
    vec2  uCamOffset;    // Camera offset from game camera
    float uAudioBass;    // 0.0 to 1.0 (from audio analyzer)
    float uShapeDensity; // Shape intensity / level speed
};

in vec2 fragTexCoord;

// 2D Rotation matrix for 3D objects
mat2 rot(float a) {
    float s = sin(a), c = cos(a);
    return mat2(c, -s, s, c);
}

// Signed Distance Function (SDF) for repeated 3D boxes/rings
float map(vec3 p) {
    // Endless repetition in space (domain repetition)
    vec3 q = p;
    q.z = mod(p.z + iTime * (2.0 + uShapeDensity * 3.0), 4.0) - 2.0;
    q.xy = mod(p.xy + 2.0, 4.0) - 2.0;

    // Rotation based on depth and time
    q.xy *= rot(iTime * 0.3 + p.z * 0.1);
    q.xz *= rot(iTime * 0.2);

    // Hollow octahedron / box frame (neobrutalist geometry)
    float scale = 0.55 + uAudioBass * 0.25;
    vec3 d = abs(q) - vec3(scale);
    float box = length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
    
    // Core cutout for wireframe/frame optics
    float inner = length(q) - (scale * 1.15);
    return max(box, -inner);
}

// 2D-Rotationsmatrix fur 3D-Objekte
mat2 rot(float a) {
    float s = sin(a), c = cos(a);
    return mat2(c, -s, s, c);
}

// Signed Distance Function (SDF) fur wiederholte 3D-Boxen/Ringe
float map(vec3 p) {
    // Endlose Wiederholung im Raum (Domain Repetition)
    vec3 q = p;
    q.z = mod(p.z + iTime * (2.0 + uShapeDensity * 3.0), 4.0) - 2.0;
    q.xy = mod(p.xy + 2.0, 4.0) - 2.0;

    // Rotation basierend auf Tiefe und Zeit
    q.xy *= rot(iTime * 0.3 + p.z * 0.1);
    q.xz *= rot(iTime * 0.2);

    // Hohler Oktaeder / Box-Rahmen (Neobrutalistische Geometrie)
    float scale = 0.55 + uAudioBass * 0.25;
    vec3 d = abs(q) - vec3(scale);
    float box = length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
    
    // Kern herausschneiden fur Wireframe-/Rahmen-Optik
    float inner = length(q) - (scale * 1.15);
    return max(box, -inner);
}

void main() {
    // UV centered at -1.0 to +1.0 (with aspect ratio)
    vec2 uv = (fragTexCoord * 2.0 - 1.0);
    uv.x *= iResolution.x / iResolution.y;

    // Camera subtly responds to game camera (parallax in 3D space)
    vec3 ro = vec3(uCamOffset.x * 0.002, uCamOffset.y * 0.002, -3.0);
    vec3 rd = normalize(vec3(uv, 1.2));

    // Raymarching loop (max 48 steps -> extremely fast, even on WebGL/Pi)
    float t = 0.0;
    float d = 0.0;
    for (int i = 0; i < 48; i++) {
        vec3 p = ro + rd * t;
        d = map(p);
        if (d < 0.002 || t > 25.0) break;
        t += d;
    }

    // Monochrome shading (Off-White #F4F4F0 and Hard Black #111111)
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0

    vec3 color = col_bg;
    if (t < 25.0) {
        // Fog + hard edge emphasis
        float fog = 1.0 - clamp(t / 25.0, 0.0, 1.0);
        // Quantized grayscale for brutal graphic novel / print look
        float shade = floor(fog * 4.0) / 3.0;
        color = mix(col_bg, col_ink, shade);
    }

    out vec4 color_out;
    color_out = vec4(color, 1.0);
}
