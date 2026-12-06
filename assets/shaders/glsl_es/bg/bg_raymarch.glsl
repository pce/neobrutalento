#ifdef GL_ES
precision highp float;
#endif

varying vec2 varying_texcoord;

// Standard & Game-Uniforms
uniform vec2  iResolution;
uniform float iTime;
uniform vec2  uCamOffset;    // Gekoppelt an deine Game-Kamera!
uniform float uAudioBass;    // 0.0 bis 1.0 (aus deinem Audio-Analyzer)
uniform float uShapeDensity; // Parameter fur Spiel-Intensitat / Level-Speed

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
    // UV auf -1.0 bis +1.0 zentrieren (mit Seitenverhaltnis)
    vec2 uv = (varying_texcoord * 2.0 - 1.0);
    uv.x *= iResolution.x / iResolution.y;

    // Kamera reagiert subtil auf Game-Kamera (Parallax im 3D-Raum)
    vec3 ro = vec3(uCamOffset.x * 0.002, uCamOffset.y * 0.002, -3.0);
    vec3 rd = normalize(vec3(uv, 1.2));

    // Raymarching Loop (max. 48 Schritte -> extrem schnell, auch auf WebGL/Pi)
    float t = 0.0;
    float d = 0.0;
    for (int i = 0; i < 48; i++) {
        vec3 p = ro + rd * t;
        d = map(p);
        if (d < 0.002 || t > 25.0) break;
        t += d;
    }

    // Monochromes Shading (Off-White #F4F4F0 und Hartes Schwarz #111111)
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0

    vec3 color = col_bg;
    if (t < 25.0) {
        // Tiefennebel + harte Kanten-Betonung
        float fog = 1.0 - clamp(t / 25.0, 0.0, 1.0);
        // Quantisierte Graustufen fur brutalen Graphic-Novel / Print-Look
        float shade = floor(fog * 4.0) / 3.0;
        color = mix(col_bg, col_ink, shade);
    }

    gl_FragColor = vec4(color, 1.0);
}
