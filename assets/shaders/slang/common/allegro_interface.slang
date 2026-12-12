// @tag: SHADER // SHARED INTERFACE
// @title: allegro_interface.slang
// @desc: Canonical Allegro 5 vertex attributes, FBO texture sampler, and engine-wide uniform contract.
module allegro_interface;

public struct AllegroVSIn {
    float4 al_pos      : POSITION0;
    float4 al_color    : COLOR0;
    float2 al_texcoord : TEXCOORD0;
};

public struct AllegroVSOut {
    float4 pos      : SV_Position;
    float4 color    : COLOR0;
    float2 texcoord : TEXCOORD0;
};

// Bound automatically by Allegro 5 for bitmaps, FBO passes & MaterialSurface quads
[[vk::binding(0, 0)]] public Sampler2D al_tex;

// --- 1. Engine Global Uniforms (Bound automatically by RenderPipeline & app.hpp) ---
public uniform float4x4 al_projview_matrix; // Allegro orthographic/camera projection
public uniform float2   iResolution;        // Viewport or FBO size in pixels (w, h)
public uniform float    iTime;              // Elapsed runtime in seconds
public uniform float2   uCamOffset;         // World-space camera center (pos_x, pos_y)
public uniform float    uAudioBass;         // Smoothed sub-bass energy [0.0 .. 1.0]
public uniform float    uAudioPeak;         // Smoothed transient peak energy [0.0 .. 1.0]
public uniform float2   uFocalPoint;        // Normalized screen focal point [0.0 .. 1.0]

// --- 2. MaterialSurface & Per-Pass Uniforms ---
public uniform float    uIntensity;         // Primary effect mix / strength [0.0 .. 1.0]
public uniform float    uParamA;            // Custom material parameter A (MaterialSurface::param_a)
public uniform float    uParamB;            // Custom material parameter B (MaterialSurface::param_b)

// --- Color Palette for Tone Mapping & Dithering ---
public uniform float4    uPalette[4];        // 4-color palette (RGBA, each 4 bytes = 16 bytes total)
public uniform bool      use_palette = false; // If true, use palette for color mapping
