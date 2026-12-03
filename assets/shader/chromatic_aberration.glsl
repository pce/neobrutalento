#ifdef GL_ES
precision mediump float;
#endif

varying vec2 varying_texcoord;
uniform sampler2D al_tex; // Input texture
uniform vec2  iResolution;
uniform float iTime;
uniform float uChromaticOffset = 0.003f;    // Red/Blue offset
uniform float uChromaticIntensity = 1.0f;   // 0.0 = none, 1.0 = max
uniform float uChromaticPhase = 0.0f;       // Phase offset (animation)
uniform float uChromaticContrast = 1.0f;    // Contrast

void main() {
    vec2 uv = varying_texcoord;
    
    // Calculate time-based phase
    float phase = uChromaticPhase + iTime * 0.1;
    
    // Sample RGB channels with offset
    vec4 red = texture2D(al_tex, uv + vec2(uChromaticOffset * uChromaticIntensity, 0.0));
    vec4 green = texture2D(al_tex, uv);
    vec4 blue = texture2D(al_tex, uv - vec2(uChromaticOffset * uChromaticIntensity, 0.0));
    
    // Combine with phase-based mixing
    float phase_factor = sin(phasephase * 3.0);
    float mix_factor = (phase_factor + 1.0) * 0.5;
    
    vec3 color = mix(red.rgb, blue.rgb, mix_factor * uChromaticIntensity);
    
    // Apply contrast
    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    luma = clamp((luma - 0.5) * uChromaticContrast + 0.5, 0.0, 1.0);
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, luma);
    
    gl_FragColor = vec4(out_col, 1.0);
}
