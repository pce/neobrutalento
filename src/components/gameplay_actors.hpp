// @tag: COMPONENT // GAMEPLAY ACTORS
// @title: FlowSplineChain, NpcVisionSensor & ParticleEmitter
// @desc: Data-oriented intermediate representations for spline-animated flow actors, raycast LOS NPC AI, and declarative particle/audio emitters.
#pragma once

#include <entt/entt.hpp>
#include <glm/vec2.hpp>
#include <array>
#include <cstdint>
#include <string>

/// Intermediate representation for continuous spline/joint-chain flow animation.
/// Driven by entity velocity + harmonic phase; renders via `outline_ribbon` / `spline_bezier_morph` or primitive strips.
struct FlowSplineChain {
    static constexpr size_t kMaxNodes = 12;

    std::array<glm::vec2, kMaxNodes> nodes{};
    uint8_t node_count   = 8;
    float segment_length = 14.0f;
    float stiffness      = 0.35f; // [0.05 .. 0.95] follow tightness
    float wave_freq      = 6.5f;  // Sinusoidal swim/flutter frequency (Hz)
    float wave_amp       = 4.5f;  // Lateral wave amplitude (px)
    float base_thickness = 6.0f;
    float tip_thickness  = 1.0f;
    float phase          = 0.0f;
    bool initialized     = false;
};

/// Line-of-sight raycast sensor for NPCs, Spirit Guardians, or Sentries.
/// Updates `target_in_sight` against solid `Collider` geometry and drives `FsmState` transitions.
struct NpcVisionSensor {
    float view_range        = 340.0f;
    float half_fov_rad      = 0.65f;  // ~75-degree cone (set to 3.14159f for 360 aura)
    float facing_angle      = 0.0f;   // Radians (0 = right, PI = left)
    float ray_hit_fraction  = 1.0f;   // [0.0 .. 1.0] distance to nearest wall/target
    glm::vec2 last_ray_end  = { 0.0f, 0.0f };
    bool target_in_sight    = false;
    float sight_memory_sec  = 0.0f;   // Counts down after line-of-sight is blocked
    float memory_duration   = 1.5f;
};

enum class EmitterTrigger : uint8_t {
    Continuous = 0, // Emits at `rate_hz` while `active == true`
    OnCollision,    // Fires a burst whenever this entity receives a `CollisionEvent`
    OnFsmTransition // Fires a burst whenever `FsmState::current_state` changes
};

/// Declarative ECS particle & audio cue emitter (decouples VFX/SFX from gameplay logic).
struct ParticleEmitter {
    EmitterTrigger trigger = EmitterTrigger::OnCollision;
    bool active            = true;
    float rate_hz          = 18.0f;
    float accum_sec        = 0.0f;

    uint16_t burst_count   = 8;
    float min_speed        = 70.0f;
    float max_speed        = 240.0f;
    float lifetime         = 0.35f;
    float gravity_scale    = 0.25f;

    // Optional audio cue emitted alongside the particle burst
    std::string audio_uri;
    float audio_gain       = 0.8f;
    uint32_t last_fsm_state = UINT32_MAX;
};
