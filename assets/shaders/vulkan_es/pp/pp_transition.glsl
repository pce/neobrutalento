#ifdef GL_ES
precision highp float;
#endif

layout(location = 0) in vec2 fragTexCoord;

// Standard & Game-Uniforms
layout(std430, binding = 0) uniform Uniforms {
    float iTime;
uniform float uTransitionProgress = 0.0;  // 0.0 = start, 1.0 = end
uniform float uTransitionDuration = 2.0;   // Duration in seconds
uniform float uTransitionType = 0.0;       // 0 = fade, 1 = wipe, 2 = slide, 3 = kaleidoscope
uniform float uTransitionColor = 0.5;      // 0.0 = black, 1.0 = white, 0.5 = gray

// Transition types
float transition_fade(float t) {
    return t;
}

float transition_wipe(float t, vec2 uv) {
    float angle = atan(uv.y, uv.x);
    float dist = length(uv);
    float threshold = cos(angle + iTime * 2.0);
    return smoothstep(threshold, -threshold, dist);
}

float transition_slide(float t, vec2 uv) {
    float dir = uTransitionProgress < 0.5 ? 1.0 : -1.0;
    float pos = mod(uv.x * 20.0 + iTime * 10.0 * dir, 1.0);
    return smoothstep(0.0, 1.0, pos);
}

float transition_kaleidoscope(float t, vec2 uv) {
    float segments = 8.0;
    float angle = atan(uv.y, uv.x);
    float normalized = mod(angle * segments, 2.0 * 3.14159);
    normalized = abs(normalized - 3.14159);
    float pattern = sin(normalized * 4.0 + iTime * 2.0);
    return smoothstep(0.0, 1.0, (t + pattern * 0.5) / 1.5);
}

// Color transition
vec3 color_transition(float t, float color) {
    vec3 start = vec3(0.067, 0.067, 0.067);  // #111111
    vec3 end = vec3(0.957, 0.957, 0.941);    // #F4F4F0
    
    float lerp_t = smoothstep(0.0, 1.0, t);
    return mix(start, end, lerp_t);
}

void main() {
    // Calculate progress with easing
    float eased = uTransitionProgress;
    float duration = uTransitionDuration;
    float time = mod(iTime, duration);
    
    if (time < duration) {
        eased = time / duration;
    } else {
        eased = 1.0;
    }
    
    // Apply easing function
    float eased_eased = eased;
    if (eased < 0.5) {
        eased_eased = 2.0 * eased * eased;  // Ease in
    } else {
        eased_eased = 1.0 - 2.0 * (1.0 - eased) * (1.0 - eased);  // Ease out
    }
    
    // Calculate transition based on type
    float t = eased_eased;
    float transition_val = 0.0;
    
    if (uTransitionType > 0.5 && uTransitionType < 1.5) {
        transition_val = transition_fade(t);
    } else if (uTransitionType > 1.5 && uTransitionType < 2.5) {
        transition_val = transition_wipe(varying_texcoord, t);
    } else if (uTransitionType > 2.5 && uTransitionType < 3.5) {
        transition_val = transition_slide(varying_texcoord, t);
    } else if (uTransitionType > 3.5) {
        transition_val = transition_kaleidoscope(t, varying_texcoord);
    } else {
        transition_val = transition_fade(t);
    }
    
    // Apply color transition
    vec3 final_color = color_transition(transition_val, uTransitionColor);
    
    // Monochrome output
    gl_FragColor = vec4(final_color, 1.0);
}
