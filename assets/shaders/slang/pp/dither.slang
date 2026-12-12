// @tag: SHADER // POST-PROCESSING
// @title: dither.slang
// @desc: Classic dithering patterns (Floyd-Steinberg, Stucki, Atkinson) with contrast and color selection
// @category: Rendering

[shader("fragment")]
float4 fs_main(VsOut input) : SV_Target0 {
    import allegro_interface;
    
    float2 uv = input.texcoord;
    float intensity = uIntensity;
    float2 resolution = iResolution;
    
    // Sample input
    float4 src = texture(al_tex, uv);
    
    // --- Dithering Patterns ---
    
    // 1. 2x2 Bayer Dither (simple, fast)
    float2 bayer_2x2(float2 uv) {
        float x = floor(uv.x * 2.0);
        float y = floor(uv.y * 2.0);
        float val = float((y & 1) * 2 + x);
        return val / 4.0;
    }
    
    // 2. 4x4 Bayer Dither
    float2 bayer_4x4(float2 uv) {
        float x = floor(uv.x * 4.0);
        float y = floor(uv.y * 4.0);
        float val = float(((y & 2) * 4 + (y & 1)) * 2 + (x & 2) * 4 + (x & 1));
        return val / 16.0;
    }
    
    // 3. 8x8 Bayer Dither
    float2 bayer_8x8(float2 uv) {
        float x = floor(uv.x * 8.0);
        float y = floor(uv.y * 8.0);
        float val = float((((y & 4) * 8 + (y & 2)) * 2 + (y & 1)) * 4 + (((x & 4) * 8 + (x & 2)) * 2 + (x & 1)));
        return val / 256.0;
    }
    
    // 4. Floyd-Steinberg Dither (error diffusion)
    // Error distribution: 7/48, 3/48, 5/48, 1/48, 1/48, 4/48
    float2 floyd_steinberg(float2 uv, float2& error, float2& next_error) {
        float x = floor(uv.x * 8.0);
        float y = floor(uv.y * 8.0);
        float val = float((y & 7) * 8 + x);
        float threshold = 0.5f;
        float quantized = val < threshold ? 0.0f : 1.0f;
        float error = (val - quantized) * intensity;
        
        // Distribute error to neighbors
        next_error = float2(
            error * 7.0f / 48.0f,  // (0, -1)
            error * 3.0f / 48.0f,  // (0, 0) - already applied
            error * 5.0f / 48.0f,  // (0, 1)
            error * 1.0f / 48.0f,  // (-1, -1)
            error * 1.0f / 48.0f,  // (-1, 0)
            error * 4.0f / 48.0f   // (-1, 1)
        );
        
        return quantized;
    }
    
    // 5. Stucki Dither (error diffusion)
    // Error distribution: 12/72, 4/72, 4/72, 2/72, 4/72, 4/72, 4/72, 1/72
    float2 stucki_dither(float2 uv, float2& error, float2& next_error) {
        float x = floor(uv.x * 8.0);
        float y = floor(uv.y * 8.0);
        float val = float((y & 7) * 8 + x);
        float threshold = 0.5f;
        float quantized = val < threshold ? 0.0f : 1.0f;
        float error = (val - quantized) * intensity;
        
        // Distribute error to neighbors
        next_error = float2(
            error * 12.0f / 72.0f, // (0, -1)
            error * 4.0f / 72.0f,  // (-1, -1)
            error * 4.0f / 72.0f,  // (-1, 0)
            error * 4.0f / 72.0f,  // (-1, 1)
            error * 2.0f / 72.0f,  // (0, 0) - already applied
            error * 4.0f / 72.0f,  // (0, 1)
            error * 4.0f / 72.0f,  // (1, 0)
            error * 1.0f / 72.0f   // (1, 1)
        );
        
        return quantized;
    }
    
    // 6. Atkinson Dither (error diffusion)
    // Error distribution: 6/84, 2/84, 2/84, 1/84, 2/84, 2/84, 2/84, 1/84
    float2 atkinson_dither(float2 uv, float2& error, float2& next_error) {
        float x = floor(uv.x * 8.0);
        float y = floor(uv.y * 8.0);
        float val = float((y & 7) * 8 + x);
        float threshold = 0.5f;
        float quantized = val < threshold ? 0.0f : 1.0f;
        float error = (val - quantized) * intensity;
        
        // Distribute error to neighbors
        next_error = float2(
            error * 6.0f / 84.0f,  // (0, -1)
            error * 2.0f / 84.0f,  // (-1, -1)
            error * 2.0f / 84.0f,  // (-1, 0)
            error * 2.0f / 84.0f,  // (-1, 1)
            error * 1.0f / 84.0f,  // (0, 0) - already applied
            error * 2.0f / 84.0f,  // (0, 1)
            error * 2.0f / 84.0f,  // (1, 0)
            error * 1.0f / 84.0f   // (1, 1)
        );
        
        return quantized;
    }
    
    // --- Color Selection ---
    
    // Black and white threshold
    float2 b_w_threshold(float2 uv) {
        return float2(0.5f, 0.5f);
    }
    
    // Red and cyan threshold
    float2 r_cyan_threshold(float2 uv) {
        return float2(0.3f, 0.7f);
    }
    
    // Green and magenta threshold
    float2 g_magenta_threshold(float2 uv) {
        return float2(0.3f, 0.3f);
    }
    
    // Blue and yellow threshold
    float2 b_yellow_threshold(float2 uv) {
        return float2(0.7f, 0.3f);
    }
    
    // Custom threshold based on position
    float2 custom_threshold(float2 uv) {
        float t = sin(uv.x * 10.0) * cos(uv.y * 10.0);
        return float2(0.5f + t * 0.2f, 0.5f + t * 0.2f);
    }
    
    // --- Dither Mode Selection ---
    
    // 0 = 2x2 Bayer, 1 = 4x4 Bayer, 2 = 8x8 Bayer, 3 = Floyd-Steinberg, 4 = Stucki, 5 = Atkinson
    float dither_mode = 0.0f;
    
    // --- Error Buffer (simulated with uniform for simplicity) ---
    // In a real implementation, this would be a uniform buffer updated each pixel
    float2 error_buffer = float2(0.0f, 0.0f);
    float2 next_error_buffer = float2(0.0f, 0.0f);
    
    // --- Main Dithering Logic ---
    
    float2 threshold = b_w_threshold(uv);
    
    if (dither_mode >= 3.0f) {
        // Error diffusion dithering
        float2 current_error = error_buffer;
        float2 current_next_error = next_error_buffer;
        
        float2 quantized = float2(0.0f, 0.0f);
        
        // R channel
        float r_val = src.r;
        float r_threshold = threshold.x;
        float r_quantized = r_val < r_threshold ? 0.0f : 1.0f;
        float r_error = (r_val - r_quantized) * intensity;
        quantized.x = r_quantized;
        
        // Update error buffer
        error_buffer = float2(
            current_next_error.x + r_error * 7.0f / 48.0f,
            current_next_error.y + r_error * 3.0f / 48.0f
        );
        
        // G channel
        float g_val = src.g;
        float g_threshold = threshold.y;
        float g_quantized = g_val < g_threshold ? 0.0f : 1.0f;
        float g_error = (g_val - g_quantized) * intensity;
        quantized.y = g_quantized;
        
        // Update error buffer
        error_buffer = float2(
            error_buffer.x + g_error * 5.0f / 48.0f,
            error_buffer.y + g_error * 1.0f / 48.0f
        );
        
        // B channel
        float b_val = src.b;
        float b_threshold = 1.0f - threshold.y;
        float b_quantized = b_val < b_threshold ? 0.0f : 1.0f;
        float b_error = (b_val - b_quantized) * intensity;
        quantized.z = b_quantized;
        
        // Update error buffer
        error_buffer = float2(
            error_buffer.x + b_error * 1.0f / 48.0f,
            error_buffer.y + b_error * 4.0f / 48.0f
        );
        
        // Store error for next pixel
        next_error_buffer = float2(
            error_buffer.x + b_error * 1.0f / 48.0f,
            error_buffer.y + b_error * 1.0f / 48.0f
        );
        
        result_rgb = float3(quantized.x, quantized.y, quantized.z);
    } else {
        // Bayer dithering
        float bayer_val = bayer_2x4x8(uv, dither_mode);
        float bayer_threshold = threshold.x;
        float3 result_rgb = float3(
            bayer_val < bayer_threshold ? 0.0f : 1.0f,
            bayer_val < bayer_threshold ? 0.0f : 1.0f,
            bayer_val < bayer_threshold ? 0.0f : 1.0f
        );
    }
    
    return vec4(result_rgb, src.a);
}

// Helper function for Bayer dithering
float bayer_2x4x8(float2 uv, float mode) {
    if (mode < 1.0f) {
        return bayer_2x2(uv);
    } else if (mode < 2.0f) {
        return bayer_4x4(uv);
    } else {
        return bayer_8x8(uv);
    }
}
