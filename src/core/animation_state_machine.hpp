#pragma once
#include <entt/entt.hpp>
#include <string_view>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
// #include <format> // Disabled for cross-platform compatibility - use str_fmt instead

// Animation State Types
enum class AnimationState {
    IDLE,
    JUMP_UP,
    JUMP_DOWN,
    JUMP_L,
    JUMP_R,
    FALL,
    LAND,
    BOUNCE,
    HIT,
    DEAD,
    TRANSITION_IN,
    TRANSITION_OUT,
    CHASE,
    ATTACK,
    DODGE,
    PATROL,
    SWAY,
    FLOAT,
    EXPLODE,
    FADE_IN,
    FADE_OUT,
    CUSTOM
};

// Animation State Data
struct AnimationStateData {
    AnimationState state = AnimationState::IDLE;
    float progress = 0.0f;          // 0.0 to 1.0
    float duration = 0.0f;         // Duration in seconds
    float blend_time = 0.1f;       // Blend time for transitions
    bool active = true;
    bool completed = false;
    bool interrupted = false;
    
    // Animation parameters
    std::string_view animation_name;
    std::string_view sprite_name;
    std::string_view sound_name;
    
    // Custom data (can be extended per state)
    std::vector<std::pair<std::string_view, float>> custom_params;
    
    // State metadata
    int priority = 0;
    int layer = 0;
    bool loop = false;
    bool one_shot = false;
    
    // Timing
    float start_time = 0.0f;
    float end_time = 0.0f;
    float elapsed_time = 0.0f;
    
    // Animation events
    std::vector<std::pair<std::string_view, std::function<void()>>> events;
    
    // Interpolation
    float interpolation_type = 0.0f; // 0 = linear, 1 = ease_in, 2 = ease_out, 3 = ease_in_out
    float interpolation_speed = 1.0f;
    
    // Cleanup
    void update(float dt);
    bool is_playing() const;
    bool is_complete() const;
    float get_progress() const;
    void set_progress(float p);
    void set_duration(float d);
    void set_blend_time(float b);
    void set_priority(int p);
    void set_layer(int l);
    void set_loop(bool l);
    void set_one_shot(bool o);
    void add_event(const std::string_view& name, std::function<void()> callback);
    void trigger_event(const std::string_view& name);
    void cleanup();
};

// Animation State Machine
class AnimationStateMachine {
public:
    entt::registry registry;
    
    // SoA storage (zero-copy via std::vector)
    std::vector<AnimationState> states;
    std::vector<float> state_progress;
    std::vector<float> state_duration;
    std::vector<float> state_blend_time;
    std::vector<bool> state_active;
    std::vector<bool> state_completed;
    std::vector<bool> state_interrupted;
    std::vector<int> state_priority;
    std::vector<int> state_layer;
    std::vector<bool> state_loop;
    std::vector<bool> state_one_shot;
    std::vector<float> state_start_time;
    std::vector<float> state_end_time;
    std::vector<float> state_elapsed_time;
    std::vector<float> state_interpolation_type;
    std::vector<float> state_interpolation_speed;
    
    // Animation events
    std::vector<std::pair<std::string_view, std::function<void()>>> global_events;
    
    // State machine configuration
    float default_duration = 0.5f;
    float default_blend_time = 0.1f;
    float default_interpolation_speed = 1.0f;
    int default_priority = 0;
    int default_layer = 0;
    
    // Initialize
    void init(int entity_count);
    void init_player();
    void init_enemy();
    void init_npc();
    void init_projectile();
    void init_platform();
    void init_tree();
    void init_boss();
    void init_particle();
    
    // Add states
    void add_state(int entity, AnimationState state, float duration = 0.0f, float blend_time = 0.0f);
    void add_idle(int entity);
    void add_jump_up(int entity);
    void add_jump_down(int entity);
    void add_jump_left(int entity);
    void add_jump_right(int entity);
    void add_fall(int entity);
    void add_land(int entity);
    void add_bounce(int entity);
    void add_hit(int entity);
    void add_dead(int entity);
    void add_transition_in(int entity, float duration = 0.5f);
    void add_transition_out(int entity, float duration = 0.5f);
    void add_chase(int entity);
    void add_attack(int entity);
    void add_dodge(int entity);
    void add_patrol(int entity);
    void add_sway(int entity);
    void add_float(int entity);
    void add_explode(int entity);
    void add_fade_in(int entity, float duration = 1.0f);
    void add_fade_out(int entity, float duration = 1.0f);
    void add_custom(int entity, AnimationState state, const std::string_view& name);
    
    // Update
    void update(float dt);
    void update_states();
    void handle_events();
    void resolve_state_transitions();
    
    // State transitions
    void transition_to(int entity, AnimationState state, float duration = 0.0f, float blend_time = 0.0f);
    void transition_to_idle(int entity, float duration = 0.5f);
    void transition_to_jump(int entity, float duration = 0.3f, float blend_time = 0.1f);
    void transition_to_fall(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_land(int entity, float duration = 0.3f, float blend_time = 0.1f);
    void transition_to_bounce(int entity, float duration = 0.2f, float blend_time = 0.1f);
    void transition_to_hit(int entity, float duration = 0.2f, float blend_time = 0.1f);
    void transition_to_dead(int entity, float duration = 1.0f, float blend_time = 0.5f);
    void transition_to_chase(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_attack(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_dodge(int entity, float duration = 0.3f, float blend_time = 0.1f);
    void transition_to_patrol(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_sway(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_float(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_explode(int entity, float duration = 0.5f, float blend_time = 0.1f);
    void transition_to_fade_in(int entity, float duration = 1.0f, float blend_time = 0.5f);
    void transition_to_fade_out(int entity, float duration = 1.0f, float blend_time = 0.5f);
    
    // State queries
    AnimationState get_state(int entity) const;
    bool is_state_active(int entity, AnimationState state) const;
    bool is_state_playing(int entity) const;
    bool is_state_complete(int entity) const;
    float get_state_progress(int entity) const;
    float get_state_duration(int entity) const;
    float get_state_elapsed_time(int entity) const;
    int get_state_priority(int entity) const;
    int get_state_layer(int entity) const;
    
    // Event handling
    void trigger_event(int entity, const std::string_view& event_name);
    void trigger_global_event(const std::string_view& event_name);
    
    // Cleanup
    void cleanup();
    
    // Helper functions
    static float interpolate(float a, float b, float t, float type = 0.0f);
    static float ease_in(float t);
    static float ease_out(float t);
    static float ease_in_out(float t);
    static float ease_linear(float t);
};

// Animation State Factory
class AnimationStateFactory {
public:
    // Create state data
    static std::shared_ptr<AnimationStateData> create_idle();
    static std::shared_ptr<AnimationStateData> create_jump_up();
    static std::shared_ptr<AnimationStateData> create_jump_down();
    static std::shared_ptr<AnimationStateData> create_jump_left();
    static std::shared_ptr<AnimationStateData> create_jump_right();
    static std::shared_ptr<AnimationStateData> create_fall();
    static std::shared_ptr<AnimationStateData> create_land();
    static std::shared_ptr<AnimationStateData> create_bounce();
    static std::shared_ptr<AnimationStateData> create_hit();
    static std::shared_ptr<AnimationStateData> create_dead();
    static std::shared_ptr<AnimationStateData> create_transition_in();
    static std::shared_ptr<AnimationStateData> create_transition_out();
    static std::shared_ptr<AnimationStateData> create_chase();
    static std::shared_ptr<AnimationStateData> create_attack();
    static std::shared_ptr<AnimationStateData> create_dodge();
    static std::shared_ptr<AnimationStateData> create_patrol();
    static std::shared_ptr<AnimationStateData> create_sway();
    static std::shared_ptr<AnimationStateData> create_float();
    static std::shared_ptr<AnimationStateData> create_explode();
    static std::shared_ptr<AnimationStateData> create_fade_in();
    static std::shared_ptr<AnimationStateData> create_fade_out();
    static std::shared_ptr<AnimationStateData> create_custom(const std::string_view& name);
    
    // Set common parameters
    void set_duration(std::shared_ptr<AnimationStateData> data, float duration);
    void set_blend_time(std::shared_ptr<AnimationStateData> data, float blend_time);
    void set_duration_and_blend(std::shared_ptr<AnimationStateData> data, float duration, float blend_time);
};

// Animation State Manager (per-entity state machine)
class AnimationStateManager {
public:
    entt::registry registry;
    AnimationStateMachine state_machine;
    
    // Initialize
    void init();
    
    // Add state
    void add_state(int entity, AnimationState state, float duration = 0.0f, float blend_time = 0.0f);
    
    // Update
    void update(float dt);
    
    // Transition
    void transition_to(int entity, AnimationState state, float duration = 0.0f, float blend_time = 0.0f);
    
    // Get state
    AnimationState get_state(int entity) const;
    
    // Cleanup
    void cleanup();
};
