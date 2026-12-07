#pragma once
#include <cstdint>
#include <string_view>
#include "core/easing.hpp"

// 1. Core Spatial & Physics (shared by Player, Enemy, Platform, Tree, etc.)
struct Transform {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float rotation = 0.0f;
};

struct RigidBody {
    float vx = 0.0f, vy = 0.0f;
    float mass = 1.0f;
    float restitution = 0.8f;
    float friction = 0.1f;
    float damping = 0.99f;
    float gravity_scale = 1.0f;
    bool grounded = false;
};

// 2. Tagged Union / Variant-free Shape for fast collision dispatch
enum class ShapeKind : uint8_t { Circle, Box, Line };

struct Collider {
    ShapeKind kind = ShapeKind::Circle;
    float radius = 0.0f;
    float half_w = 0.0f, half_h = 0.0f;
    float x2 = 0.0f, y2 = 0.0f;
    bool is_trigger = false;
    bool is_static = false;
};

// 3. Orthogonal Behavioral Traits (Attach to ANY entity!)
struct Health {
    float current = 100.0f;
    float max = 100.0f;
    float damage_on_touch = 0.0f;
    float invincible_timer = 0.0f;
};

struct AudioReactive {
    float reactivity = 1.0f;
    std::string_view sound_id;
    float min_impact = 20.0f;
};

struct WindSway {
    float amplitude = 4.0f;
    float speed = 2.0f;
    float phase = 0.0f;
};

// 4. Lean Game-Specific Components & Tags
struct PlayerTag {};

struct JumperController {
    bool auto_jump = true;
    float jump_force = 450.0f;
    float jump_cooldown = 0.25f;
    float jump_timer = 0.0f;
};

struct PlatformBehavior {
    float bounce_impulse = 600.0f;
    float fall_speed = 0.0f;
    bool is_flipper = false;
    bool recyclable = true;
};



///  Parameterizable Oscillator / Orbit / Patrol Motion
struct Oscillator {
    float origin_x = 0.0f, origin_y = 0.0f;
    float amp_x = 0.0f, amp_y = 0.0f;          // amp_x=60, amp_y=0 -> patrol; amp_x=40, amp_y=40 -> orbit
    float freq_x = 1.5f, freq_y = 1.5f;
    float phase_x = 0.0f, phase_y = 1.570796f; // pi/2 phase offset produces circular orbit
};


struct TimedFall {
    float delay = 0.45f;
    float timer = 0.0f;
    float fall_gravity = 720.0f;
    bool triggered = false;
    bool falling = false;
};

struct Lifetime {
    float remaining = 1.0f;
    float total = 1.0f;
    bool shrink_on_expire = true;
    EaseKind ease = EaseKind::EaseInCubic;
};


struct Breakable {
    int hp = 1;
    int max_hp = 1;
    int score_value = 100;
    bool destroy_on_zero = true;
};

struct MotorControl {
    float accel_x = 900.0f;
    float accel_y = 0.0f;
    float max_speed = 480.0f;
    bool instant_velocity = false;
};

// 5. Visual Components
enum class VisualKind : int {
    Circle,
    Box,
    Polygon,
    Line,
    Ring
};

enum class FillStyle : int {
    Paper,
    Inverted,
    Wireframe
};

struct ShapeRender {
    VisualKind kind = VisualKind::Box;
    FillStyle style = FillStyle::Paper;
    float radius = 16.0f;
    float half_w = 24.0f;
    float half_h = 8.0f;
    float x2 = 0.0f, y2 = 0.0f;
    int sides = 3;
    float stroke_width = 2.0f;
    bool cast_shadow = true;
    float scale_x = 1.0f;
    float scale_y = 1.0f;
};

struct AudioPulse {
    float scale_amount = 0.25f;
    float spin_speed = 0.0f;
    bool use_peak = false;
};



// 7. Game-Specific Tags?
struct ForestPlayer {};
struct Tree {};
struct Branch {};
struct Platform {};
