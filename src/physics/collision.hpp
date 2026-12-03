#pragma once
#include <allegro5/allegro.h>
#include <entt/entt.hpp>
#include <span>
#include <vector>
#include <cmath>
#include <string_view>

// Entity types
enum class EntityType {
    None,
    Circle,
    Rectangle,
    Line,
    Triangle,
    Point,
    Player,
    Platform,
    Tree,
    Branch,
    Obstacle,
    Enemy,
    Projectile
};

// Collision result
struct CollisionResult {
    bool collided = false;
    float penetration = 0.0f;
    float normal_x = 0.0f;
    float normal_y = 0.0f;
    float bounce_angle = 0.0f;
    float impact_force = 0.0f;
    std::string_view collision_type;
};

// Rigid Body Component (composable with shape types)
struct RigidBody {
    float x = 0.0f;
    float y = 0.0f;
    float mass = 1.0f;
    float velocity_x = 0.0f;
    float velocity_y = 0.0f;
    float angular_velocity = 0.0f;
    float restitution = 0.8f; // Bounciness
    float friction = 0.1f;    // Friction coefficient
    float damping = 0.99f;
    bool active = true;
    float gravity_scale = 1.0f;
};

// Shape Component (defines collision geometry)
struct Shape {
    EntityType type = EntityType::None;
    float radius = 0.0f;      // For circles
    float width = 0.0f;      // For rectangles, lines, triangles
    float height = 0.0f;     // For rectangles, triangles
    float thickness = 1.0f;  // For lines
    float x1 = 0.0f, y1 = 0.0f; // Line start
    float x2 = 0.0f, y2 = 0.0f; // Line end
    float branch_count = 0;  // For trees
    float branch_length = 0.0f;
    float branch_angle = 0.0f;
};

// Audio Event Component (for audio-reactive collisions)
struct AudioEvent {
    bool emit_on_collision = false;
    std::string_view sound_id;
    float min_impact = 0.0f;
    float max_impact = 100.0f;
    float impact_threshold = 50.0f;
};

// Forest Jumper specific components
struct ForestPlayer {
    bool auto_jump = true;
    float jump_force = 15.0f;
    float jump_cooldown = 0.3f;
    float jump_timer = 0.0f;
    float fall_speed = 25.0f;
    float jump_height = 1.5f;
    float radius = 12.0f;
    bool grounded = false;
    float score = 0.0f;
    float high_score = 0.0f;
    float jump_velocity = 0.0f;  // Current jump velocity
    float bounce_velocity = 0.0f; // Bounce velocity from collisions
    float audio_reactive = 0.0f;  // Audio-reactive movement
    bool invincible = false;
    float invincible_timer = 0.0f;
};

// Platform Component (with elastic/flipper behavior)
struct Platform {
    float x = 0.0f;
    float y = 0.0f;
    float width = 50.0f;
    float height = 10.0f;
    float fall_speed = 0.5f;
    bool falling = false;
    bool recycled = false;
    float recycle_timer = 0.0f;
    float recycle_threshold = 5.0f;
    float elasticity = 1.5f;  // 1.0 = normal, 1.5 = elastic flipper, 0.0 = no bounce
    float bounce_force = 25.0f; // Force applied on collision
    float audio_reactive = 0.0f; // Audio-reactive movement
    bool is_flipper = false;
    bool is_static = false;
};

// Tree Component
struct Tree {
    float x = 0.0f;
    float y = 0.0f;
    float height = 100.0f;
    float width = 20.0f;
    float branch_count = 5;
    bool active = true;
    float sway_amplitude = 0.0f;  // Wind sway
    float sway_speed = 0.0f;
    float sway_phase = 0.0f;
    float audio_reactive = 0.0f;  // Audio-reactive sway
};

// Branch Component
struct Branch {
    float x = 0.0f;
    float y = 0.0f;
    float length = 30.0f;
    float angle = 0.0f;
    float sway_amplitude = 0.0f;
    float sway_speed = 0.0f;
    float sway_phase = 0.0f;
    float audio_reactive = 0.0f;
    bool is_interactive = false;
};

// Obstacle Component (collision-only, no bounce)
struct Obstacle {
    float x = 0.0f;
    float y = 0.0f;
    float width = 40.0f;
    float height = 40.0f;
    float health = 100.0f;
    float max_health = 100.0f;
    float damage = 10.0f;
    float audio_reactive = 0.0f;
    bool is_destroyable = true;
    bool is_active = true;
};

// Enemy Component
struct Enemy {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 15.0f;
    float health = 50.0f;
    float max_health = 50.0f;
    float damage = 10.0f;
    float speed = 2.0f;
    float jump_force = 10.0f;
    float jump_cooldown = 1.0f;
    float jump_timer = 0.0f;
    float audio_reactive = 0.0f;
    bool is_aggressive = true;
    bool is_chasing = false;
    bool is_patrolling = false;
    float patrol_direction = 1.0f; // 1 = right, -1 = left
    float patrol_distance = 100.0f;
    float patrol_timer = 0.0f;
    bool is_dead = false;
    float death_animation_time = 0.0f;
};

// NPC Component
struct NPC {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 12.0f;
    float health = 100.0f;
    float max_health = 100.0f;
    float speed = 3.0f;
    float audio_reactive = 0.0f;
    bool is_following = false;
    float target_x = 0.0f;
    float target_y = 0.0f;
    bool is_dead = false;
    float death_animation_time = 0.0f;
    float dialogue_timer = 0.0f;
};

// Projectile Component
struct Projectile {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 5.0f;
    float velocity_x = 0.0f;
    float velocity_y = -15.0f;
    float damage = 20.0f;
    float lifetime = 3.0f;
    float age = 0.0f;
    float audio_reactive = 0.0f;
    bool is_active = true;
};

// Audio Event Component (for audio-reactive collisions)
struct AudioEvent {
    bool emit_on_collision = false;
    std::string_view sound_id;
    float min_impact = 0.0f;
    float max_impact = 100.0f;
    float impact_threshold = 50.0f;
    float min_velocity = 0.0f;
    float max_velocity = 100.0f;
    float velocity_threshold = 50.0f;
};

// Behavior Component (composable behavior flags)
struct Behavior {
    bool can_jump = true;
    bool can_bounce = true;
    bool can_destroy = false;
    bool can_destroy_hard = false;
    bool can_destroy_soft = false;
    bool can_destroy_very_hard = false;
    bool can_destroy_always = false;
    bool can_destroy_when_hit = false;
    bool can_destroy_when_low_health = false;
    bool can_destroy_when_full_health = false;
    bool can_destroy_when_audio = false;
    float destroy_threshold = 50.0f;
    float destroy_audio_threshold = 0.5f;
    float bounce_threshold = 30.0f;
    float bounce_force = 15.0f;
    float bounce_elevation = 0.5f;
    float bounce_angle = 0.0f;
    float bounce_audio_threshold = 0.3f;
    float bounce_audio_force = 20.0f;
    float bounce_audio_elevation = 0.3f;
    float bounce_audio_angle = 0.0f;
    float audio_reactive_bounce = 0.0f;
    float audio_reactive_bounce_force = 0.0f;
    float audio_reactive_bounce_elevation = 0.0f;
    float audio_reactive_bounce_angle = 0.0f;
};

// Flipper Platform Component (special elastic platform)
struct FlipperPlatform {
    float x = 0.0f;
    float y = 0.0f;
    float width = 60.0f;
    float height = 12.0f;
    float oscillation_speed = 5.0f;
    float oscillation_amplitude = 20.0f;
    float oscillation_phase = 0.0f;
    float bounce_force = 35.0f;
    float bounce_elevation = 1.0f;
    float bounce_angle = 0.0f;
    float audio_reactive = 0.0f;
    bool is_active = true;
    bool is_recycled = false;
};

// Bumper Platform Component (elastic bumpers)
struct BumperPlatform {
    float x = 0.0f;
    float y = 0.0f;
    float width = 50.0f;
    float height = 10.0f;
    float bounce_force = 40.0f;
    float bounce_elevation = 1.5f;
    float bounce_angle = 0.0f;
    float audio_reactive = 0.0f;
    bool is_active = true;
    bool is_recycled = false;
};

// Static Platform Component (no bounce, just collision)
struct StaticPlatform {
    float x = 0.0f;
    float y = 0.0f;
    float width = 50.0f;
    float height = 10.0f;
    float elasticity = 0.0f;
    float bounce_force = 0.0f;
    float bounce_elevation = 0.0f;
    float bounce_angle = 0.0f;
    float audio_reactive = 0.0f;
    bool is_active = true;
    bool is_recycled = false;
};

// World Type
enum class WorldType {
    Forest,      // Normal gravity, normal resistance
    Underwater,  // Less gravity, more resistance
    Space,       // Very low gravity, very low resistance
    Void         // No gravity, no resistance
};

// World Physics Properties
struct WorldPhysics {
    WorldType type = WorldType::Forest;
    float gravity = 9.81f;           // Forest: 9.81, Underwater: 4.0, Space: 0.5, Void: 0.0
    float air_resistance = 0.99f;    // Forest: 0.99, Underwater: 0.92, Space: 0.999, Void: 1.0
    float water_resistance = 0.92f;  // Underwater only
    float space_resistance = 0.999f; // Space only
    void_resistance = 1.0f;          // Void only
    float buoyancy = 0.0f;          // Forest: 0.0, Underwater: 0.3, Space: 0.0, Void: 0.0
    float max_depth = 1080.0f;      // Underwater: max screen height
    float water_level = 540.0f;     // Underwater: water surface
    float space_boundary = 0.0f;    // Space: no boundary
    float transition_duration = 2.0f; // World transition duration
    float transition_progress = 0.0f; // Current transition progress
};

// World Component (for world bounds and physics properties)
struct World {
    float width = 1920.0f;
    float height = 1080.0f;
    float camera_x = 0.0f;
    float camera_y = 0.0f;
    float camera_speed = 0.5f;
    float camera_smooth = 0.1f;
    float camera_target_x = 0.0f;
    float camera_target_y = 0.0f;
    float camera_shake = 0.0f;
    float camera_shake_speed = 0.0f;
    float camera_shake_amplitude = 0.0f;
    float camera_shake_phase = 0.0f;
    WorldPhysics physics;
    float current_world = 0; // 0 = Forest, 1 = Underwater, 2 = Space
    bool transitioning = false;
    float transition_timer = 0.0f;
    float transition_speed = 0.5f;
    float world_transition_x = 0.0f;
    float world_transition_y = 0.0f;
};

// Forest Physics Engine (ECS-based, zero-copy, behavior-driven, multi-world)
class ForestPhysics {
public:
    entt::registry registry;
    
    // SoA storage (zero-copy via std::span)
    std::vector<float> positions_x;
    std::vector<float> positions_y;
    std::vector<float> velocities_x;
    std::vector<float> velocities_y;
    std::vector<float> accelerations_x;
    std::vector<float> accelerations_y;
    std::vector<float> masses;
    std::vector<float> restitutions;
    std::vector<float> frictions;
    std::vector<float> damping;
    std::vector<float> gravity_scales;
    std::vector<float> angular_velocities;
    std::vector<float> radii;
    std::vector<float> widths;
    std::vector<float> heights;
    std::vector<float> thicknesses;
    std::vector<float> x1s;
    std::vector<float> y1s;
    std::vector<float> x2s;
    std::vector<float> y2s;
    std::vector<float> branch_counts;
    std::vector<float> branch_lengths;
    std::vector<float> branch_angles;
    std::vector<float> fall_speeds;
    std::vector<float> recycle_timers;
    std::vector<float> recycle_thresholds;
    std::vector<float> jump_forces;
    std::vector<float> jump_cooldowns;
    std::vector<float> jump_timers;
    std::vector<float> fall_speeds_player;
    std::vector<float> jump_heights;
    std::vector<float> scores;
    std::vector<float> high_scores;
    std::vector<float> jump_velocities;
    std::vector<float> bounce_velocities;
    std::vector<float> audio_reactives;
    std::vector<bool> invincibles;
    std::vector<float> invincible_timers;
    std::vector<float> healths;
    std::vector<float> max_healths;
    std::vector<float> damages;
    std::vector<float> speeds;
    std::vector<float> audio_reactives_enemy;
    std::vector<bool> is_aggressives;
    std::vector<bool> is_chasings;
    std::vector<bool> is_patrolling;
    std::vector<float> patrol_directions;
    std::vector<float> patrol_distances;
    std::vector<float> patrol_timers;
    std::vector<bool> is_dead;
    std::vector<float> death_animation_times;
    std::vector<float> dialogue_timers;
    std::vector<float> lifetimes;
    std::vector<float> ages;
    std::vector<bool> is_actives;
    std::vector<float> elasticities;
    std::vector<float> bounce_forces;
    std::vector<float> bounce_elevations;
    std::vector<float> bounce_angles;
    std::vector<float> audio_reactives_platform;
    std::vector<bool> is_flippers;
    std::vector<bool> is_statics;
    std::vector<float> oscillation_speeds;
    std::vector<float> oscillation_amplitudes;
    std::vector<float> oscillation_phases;
    std::vector<float> sway_amplitudes;
    std::vector<float> sway_speeds;
    std::vector<float> sway_phases;
    std::vector<float> audio_reactives_tree;
    std::vector<bool> is_interactives;
    std::vector<bool> is_destroyables;
    std::vector<bool> is_destroyable_hard;
    std::vector<bool> is_destroyable_soft;
    std::vector<bool> is_destroyable_very_hard;
    std::vector<bool> is_destroyable_always;
    std::vector<bool> is_destroyable_when_hit;
    std::vector<bool> is_destroyable_when_low_health;
    std::vector<bool> is_destroyable_when_full_health;
    std::vector<bool> is_destroyable_when_audio;
    std::vector<float> destroy_thresholds;
    std::vector<float> destroy_audio_thresholds;
    std::vector<float> bounce_thresholds;
    std::vector<float> bounce_audio_thresholds;
    std::vector<bool> is_active;
    std::vector<float> oscillation_phases_platform;
    std::vector<float> oscillation_phases_enemy;
    std::vector<float> oscillation_phases_npc;
    std::vector<float> oscillation_phases_projectile;
    std::vector<float> oscillation_phases_world;
    std::vector<float> camera_shakes;
    std::vector<float> camera_shake_speeds;
    std::vector<float> camera_shake_amplitudes;
    std::vector<float> camera_shake_phases;
    std::vector<float> camera_targets_x;
    std::vector<float> camera_targets_y;
    std::vector<float> camera_speeds;
    std::vector<float> camera_smooths;
    std::vector<float> camera_positions_x;
    std::vector<float> camera_positions_y;
    
    float gravity = 9.81f;
    float time_step = 0.0166f; // ~60 FPS
    float global_damping = 0.99f;
    
    // World bounds
    float world_width = 1920.0f;
    float world_height = 1080.0f;
    
    // Audio events
    std::vector<std::pair<std::string_view, float>> audio_events;
    
    // Initialize
    void init(int entity_count);
    void init_player();
    void init_platforms(int count);
    void init_trees(int count);
    void init_branches(int count);
    void init_obstacles(int count);
    void init_enemies(int count);
    void init_npcs(int count);
    void init_projectiles(int count);
    void init_world();
    
    // Add entities
    void add_circle(float x, float y, float radius, float vx = 0.0f, float vy = 0.0f);
    void add_rectangle(float x, float y, float width, float height, float vx = 0.0f, float vy = 0.0f);
    void add_line(float x1, float y1, float x2, float y2, float vx = 0.0f, float vy = 0.0f);
    void add_triangle(float x, float y, float width, float height, float vx = 0.0f, float vy = 0.0f);
    void add_point(float x, float y, float vx = 0.0f, float vy = 0.0f);
    void add_player(float x, float y);
    void add_platform(float x, float y, float width, float height, Platform::Type type = Platform::Type::Normal);
    void add_tree(float x, float y, float height, float width, float branch_count = 5);
    void add_branch(float x, float y, float length, float angle);
    void add_obstacle(float x, float y, float width, float height, Obstacle::Type type = Obstacle::Type::Normal);
    void add_enemy(float x, float y, float radius, float health, float damage, float speed);
    void add_npc(float x, float y, float radius, float health, float speed);
    void add_projectile(float x, float y, float vx, float vy, float damage, float lifetime);
    void add_flipper_platform(float x, float y, float width, float height);
    void add_bumper_platform(float x, float y, float width, float height);
    void add_static_platform(float x, float y, float width, float height);
    void add_world();
    
    // Update
    void update(float dt);
    void update_player(float dt);
    void update_platforms(float dt);
    void update_trees(float dt);
    void update_branches(float dt);
    void update_obstacles(float dt);
    void update_enemies(float dt);
    void update_npcs(float dt);
    void update_projectiles(float dt);
    void update_world(float dt);
    void resolve_collisions();
    void resolve_player_collisions();
    void resolve_platform_collisions();
    void resolve_tree_collisions();
    void resolve_branch_collisions();
    void resolve_obstacle_collisions();
    void resolve_enemy_collisions();
    void resolve_npc_collisions();
    void resolve_projectile_collisions();
    void emit_audio_events();
    void handle_audio_reactive();
    void handle_camera();
    
    // Get entity data (zero-copy)
    float get_x(int entity) const;
    float get_y(int entity) const;
    float get_velocity_x(int entity) const;
    float get_velocity_y(int entity) const;
    float get_acceleration_x(int entity) const;
    float get_acceleration_y(int entity) const;
    float get_mass(int entity) const;
    float get_restitution(int entity) const;
    float get_friction(int entity) const;
    float get_radius(int entity) const;
    float get_width(int entity) const;
    float get_height(int entity) const;
    float get_thickness(int entity) const;
    bool is_active(int entity) const;
    bool is_destroyable(int entity) const;
    bool is_destroyable_hard(int entity) const;
    bool is_destroyable_soft(int entity) const;
    bool is_destroyable_very_hard(int entity) const;
    bool is_destroyable_always(int entity) const;
    bool is_destroyable_when_hit(int entity) const;
    bool is_destroyable_when_low_health(int entity) const;
    bool is_destroyable_when_full_health(int entity) const;
    bool is_destroyable_when_audio(int entity) const;
    float get_health(int entity) const;
    float get_max_health(int entity) const;
    float get_damage(int entity) const;
    float get_speed(int entity) const;
    float get_jump_force(int entity) const;
    float get_jump_cooldown(int entity) const;
    float get_jump_timer(int entity) const;
    float get_jump_velocity(int entity) const;
    float get_bounce_velocity(int entity) const;
    float get_audio_reactive(int entity) const;
    bool is_invincible(int entity) const;
    float get_invincible_timer(int entity) const;
    bool is_aggressive(int entity) const;
    bool is_chasing(int entity) const;
    bool is_patrolling(int entity) const;
    float get_patrol_direction(int entity) const;
    float get_patrol_distance(int entity) const;
    float get_patrol_timer(int entity) const;
    bool is_dead(int entity) const;
    float get_death_animation_time(int entity) const;
    float get_lifetime(int entity) const;
    float get_age(int entity) const;
    float get_bounce_force(int entity) const;
    float get_bounce_elevation(int entity) const;
    float get_bounce_angle(int entity) const;
    float get_bounce_threshold(int entity) const;
    float get_bounce_audio_threshold(int entity) const;
    float get_bounce_audio_force(int entity) const;
    float get_bounce_audio_elevation(int entity) const;
    float get_bounce_audio_angle(int entity) const;
    float get_audio_reactive_bounce(int entity) const;
    float get_audio_reactive_bounce_force(int entity) const;
    float get_audio_reactive_bounce_elevation(int entity) const;
    float get_audio_reactive_bounce_angle(int entity) const;
    float get_oscillation_speed(int entity) const;
    float get_oscillation_amplitude(int entity) const;
    float get_oscillation_phase(int entity) const;
    float get_sway_amplitude(int entity) const;
    float get_sway_speed(int entity) const;
    float get_sway_phase(int entity) const;
    float get_audio_reactive_sway(int entity) const;
    float get_oscillation_speed_platform(int entity) const;
    float get_oscillation_speed_enemy(int entity) const;
    float get_oscillation_speed_npc(int entity) const;
    float get_oscillation_speed_projectile(int entity) const;
    float get_oscillation_speed_world(int entity) const;
    float get_camera_shake(int entity) const;
    float get_camera_shake_speed(int entity) const;
    float get_camera_shake_amplitude(int entity) const;
    float get_camera_shake_phase(int entity) const;
    float get_camera_target_x(int entity) const;
    float get_camera_target_y(int entity) const;
    float get_camera_speed(int entity) const;
    float get_camera_smooth(int entity) const;
    float get_camera_position_x(int entity) const;
    float get_camera_position_y(int entity) const;
    
    // Cleanup
    void cleanup();
};

// Forest Physics Engine (ECS-based, zero-copy)
class ForestPhysics {
public:
    entt::registry registry;
    
    // SoA storage (zero-copy via std::span)
    std::vector<float> positions_x;
    std::vector<float> positions_y;
    std::vector<float> velocities_x;
    std::vector<float> velocities_y;
    std::vector<float> masses;
    std::vector<float> restitutions;
    std::vector<float> frictions;
    std::vector<float> damping;
    std::vector<float> gravity_scales;
    std::vector<float> angular_velocities;
    std::vector<float> radii;
    std::vector<float> widths;
    std::vector<float> heights;
    std::vector<float> thicknesses;
    std::vector<float> x1s;
    std::vector<float> y1s;
    std::vector<float> x2s;
    std::vector<float> y2s;
    std::vector<float> branch_counts;
    std::vector<float> branch_lengths;
    std::vector<float> branch_angles;
    std::vector<float> fall_speeds;
    std::vector<float> recycle_timers;
    std::vector<float> recycle_thresholds;
    std::vector<float> jump_forces;
    std::vector<float> jump_cooldowns;
    std::vector<float> jump_timers;
    std::vector<float> fall_speeds_player;
    std::vector<float> jump_heights;
    std::vector<float> scores;
    std::vector<float> high_scores;
    std::vector<bool> actives;
    std::vector<bool> auto_jumps;
    std::vector<bool> grounded;
    std::vector<bool> falling;
    std::vector<bool> recycled;
    std::vector<bool> emit_collision;
    std::vector<float> min_impacts;
    std::vector<float> max_impacts;
    std::vector<float> impact_thresholds;
    
    float gravity = 9.81f;
    float time_step = 0.0166f; // ~60 FPS
    float global_damping = 0.99f;
    
    // World bounds
    float world_width = 1920.0f;
    float world_height = 1080.0f;
    float camera_x = 0.0f;
    float camera_y = 0.0f;
    
    // Audio events
    std::vector<std::pair<std::string_view, float>> audio_events;
    
    // Initialize
    void init(int entity_count);
    void init_player();
    void init_platforms(int count);
    void init_trees(int count);
    void init_branches(int count);
    
    // Add entities
    void add_circle(float x, float y, float radius, float vx = 0.0f, float vy = 0.0f);
    void add_rectangle(float x, float y, float width, float height, float vx = 0.0f, float vy = 0.0f);
    void add_line(float x1, float y1, float x2, float y2, float vx = 0.0f, float vy = 0.0f);
    void add_triangle(float x, float y, float width, float height, float vx = 0.0f, float vy = 0.0f);
    void add_point(float x, float y, float vx = 0.0f, float vy = 0.0f);
    void add_player(float x, float y);
    void add_platform(float x, float y, float width, float height);
    void add_tree(float x, float y, float height, float width, float branch_count = 5);
    void add_branch(float x, float y, float length, float angle);
    void add_obstacle(float x, float y, float width, float height);
    void add_projectile(float x, float y, float vx, float vy);
    
    // Update
    void update(float dt);
    void update_player(float dt);
    void update_platforms(float dt);
    void update_trees(float dt);
    void update_branches(float dt);
    void resolve_collisions();
    void resolve_player_collisions();
    void resolve_platform_collisions();
    void resolve_tree_collisions();
    void resolve_branch_collisions();
    void resolve_projectile_collisions();
    void emit_audio_events();
    
    // Get entity data (zero-copy)
    float get_x(int entity) const;
    float get_y(int entity) const;
    float get_velocity_x(int entity) const;
    float get_velocity_y(int entity) const;
    float get_mass(int entity) const;
    float get_restitution(int entity) const;
    float get_friction(int entity) const;
    float get_radius(int entity) const;
    float get_width(int entity) const;
    float get_height(int entity) const;
    float get_thickness(int entity) const;
    bool is_active(int entity) const;
    
    // Cleanup
    void cleanup();
};
