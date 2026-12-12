#pragma once
#include "video/video_frame_ring.hpp"
#include <glm/glm.hpp>
#include <cstdint>
#include <string>

// Composable static or atlas/sprite-sheet image source
struct ImageSourceComponent {
    std::string uri;                 // e.g. "assets://textures/ui_card.ktx2" or "assets/hero.png"
    glm::vec2   uv_scale{1.0f, 1.0f};
    glm::ivec2  cell_size_px{0, 0};  // {0,0} = whole image; >0 = grid cell in pixels
    uint32_t    cell_index = 0u;
    bool        dirty      = true;
};

// Composable playback state shared by video streams and animated sources
struct PlaybackComponent {
    bool     playing        = true;
    bool     loop           = true;
    float    speed          = 1.0f;
    float    position_sec   = 0.0f;
    uint64_t last_pts_ms    = 0u;
};

// Composable streaming video source (backend-agnostic descriptor)
struct VideoSourceComponent {
    std::string uri;                 // e.g. "assets://video/intro.mp4" or stream identifier
    uint32_t    target_width  = 1280u;
    uint32_t    target_height = 720u;
    bool        dirty         = true;
};

// Connects an entity's video source to a shared triple-buffered VideoFrameRing
struct VideoRingLinkComponent {
    VideoFrameRing* ring = nullptr;
    uint32_t        last_uploaded_slot = UINT32_MAX;
    uint64_t        last_uploaded_pts  = 0u;
};

// Optional Unity-like crop / tint / layer override on any visual entity
struct VisualTintLayerComponent {
    glm::vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    int32_t   sort_order = 0;
};