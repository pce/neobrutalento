#pragma once
#include <allegro5/allegro.h>
#include <chrono>

#include <string_view>
#include "gfx/cam.hpp"
#include "world/parallax.hpp"
#include "core/input.hpp"

// Application State
enum class AppState {
    Menu,
    Playing,
    Paused,
    Settings,
    Credits,
    Quit
};

// Timing System (High-Precision)
struct Timing {
    float frame_time = 0.0166f; // ~60 FPS
    float last_time = 0.0f;
    float current_time = 0.0f;
    float delta_time = 0.0f;
    int frames = 0;
    float fps = 0.0f;
    
    void update();
    float get_delta();
    float get_delta_time() const { return delta_time; }
    float get_fps();
    void reset();
};

// Zero-Copy Arena Allocator (Simple Pool)
class Arena {
public:
    std::byte* data = nullptr;
    size_t capacity = 0;
    size_t offset = 0;
    
    Arena(size_t cap = 1024 * 1024); // 1MB default
    ~Arena();
    
    template<typename T>
    T* allocate(size_t count = 1) {
        if (offset + count * sizeof(T) > capacity) {
            throw std::bad_alloc("Arena capacity exceeded");
        }
        T* ptr = reinterpret_cast<T*>(data + offset);
        offset += count * sizeof(T);
        return ptr;
    }
    
    void* allocate_raw(size_t size) {
        if (offset + size > capacity) {
            throw std::bad_alloc();
        }
        void* ptr = data + offset;
        offset += size;
        return ptr;
    }
    
    void reset();
};

// Application Context (Global State)
struct AppContext {
    AppState state = AppState::Menu;
    Timing timing;
    Arena arena;
    
    // Window settings
    int window_width = 1280;
    int window_height = 720;
    bool window_resizable = true;
    
    // Input state (Zero-Copy via std::vector)
    std::vector<float> mouse_position;
    std::vector<bool> mouse_buttons;
    std::vector<float> keyboard_state;
    
    // Audio state
    float audio_bass = 0.0f;
    float audio_vocals = 0.0f;
    float audio_drums = 0.0f;
    
    // Render state
    bool vsync_enabled = true;
    float target_fps = 60.0f;
    float fixed_dt = 1.0f / 60.0f;
    float max_dt = 0.25f;
    bool paused = false;
    
    // ECS World (EnTT)
    entt::registry registry;
    entt::dispatcher dispatcher;
    
    // Camera (2D/3D, soft trauma shake)
    Camera cam;
    
    // Parallax System (multi-layer, auto-drift)
    ParallaxSystem parallax;
    
    // Input State (Device-Agnostic)
    InputState input;
    
    void init();
    void update();
    void shutdown();
};
