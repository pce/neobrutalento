#ifdef GL_ES
precision mediump float;
#endif

varying vec2 varying_texcoord;
uniform sampler2D al_tex; // Current frame
uniform sampler2D al_prev; // Previous frame
uniform vec2  iResolution;
uniform float iTime;
uniform float uMotionBlurIntensity = 0.8f;  // 0.0 = none, 1.0 = max blur
uniform float uMotionBlurSamples = 4;       // Number of samples (4, 8, 16)
uniform float uMotionBlurSpeed = 1.0f;      // Motion speed multiplier
uniform float uMotionBlurRadius = 0.02f;    // Blur radius

void main() {
    vec2 uv = varying_texcoord;
    
    // Sample current frame
    vec4 current = texture2D(al_tex, uv);
    
    // Calculate motion vector (simplified - in real implementation, track velocity)
    vec2 prev_uv = uv;
    float velocity = uMotionBlurSpeed;
    
    // Sample previous frame at offset position
    vec4 prev = texture2D(al_prev, prev_uv - vec2(velocity * uMotionBlurIntensity, 0.0));
    
    // Blend current and previous
    float luma_current = dot(current.rgb, vec3(0.299, 0.587, 0.114));
    float luma_prev = dot(prev.rgb, vec3(0.299, 0.587, 0.114));
    
    float blended = mix(luma_prev, luma_current, uMotionBlurIntensity);
    
    // Apply blur kernel (Gaussian-like)
    float blur_val = 0.0;
    float total_weight = 0.0;
    
    float dx = 0.0;
    float dy = 0.0;
    
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            float x = float(i) - 1.0;
            float y = float(j) - 1.0;
            
            float dist = length(vec2(x, y));
            float weight = exp(-dist * dist / (2.0 * uMotionBlurRadius * uMotionBlurRadius));
            
            vec4 sample = texture2D(al_tex, uv + vec2(x, y) * uMotionBlurRadius);
            float luma = dot(sample.rgb, vec3(0.299, 0.587, 0.114));
            
            blur_val += luma * weight;
            total_weight += weight;
        }
    }
    
    float final_luma = (blur_val / total_weight) * uMotionBlurIntensity;
    
    // Convert to monochrome
    vec3 col_bg  = vec3(0.067, 0.067, 0.067); // #111111
    vec3 col_ink = vec3(0.957, 0.957, 0.941); // #F4F4F0
    vec3 out_col = mix(col_bg, col_ink, final_luma);
    
    gl_FragColor = vec4(out_col, 1.0);
}
