// src/components/composable_actor.hpp
#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

// --- 1. Input Source Descriptors (Backend-Agnostic) ---

struct ImageSource {
    std::string uri;              // e.g. "assets://sprites/hero.png" or ".ktx2"
    glm::ivec2  frame_size{0, 0}; // {0,0} = full image; >0 = sprite sheet cell
    uint32_t    frame_index = 0;
};

struct SvgSource {
    std::string uri;              // e.g. "assets://svg/character.svg"
    float       target_world_height = 2.0f;
    uint32_t    subdivs_per_cubic   = 16;
    bool        extrude_3d          = false;
    float       extrude_depth       = 0.2f;
};

struct VideoFrameSource {
    std::string uri;              // e.g. "assets://video/intro.mp4" or frame sequence pattern
    float       playback_time_sec = 0.0f;
    bool        loop              = true;
    bool        playing           = true;
};

struct ProceduralSplineSource {
    std::vector<glm::vec3> control_points_a;
    std::vector<glm::vec3> control_points_b;
    float                  morph_progress   = 0.0f;
    float                  ribbon_thickness = 0.14f;
    uint32_t               samples_per_span = 24;
    float                  tension          = 0.5f;
};

struct PrebakedMeshSource {
    std::string pmesh_uri;        // e.g. "assets://pmesh/cached_hero.pmesh"
};

using VisualInputVariant = std::variant<
    ImageSource,
    SvgSource,
    VideoFrameSource,
    ProceduralSplineSource,
    PrebakedMeshSource
>;

enum class BakeOption : uint8_t {
    RuntimeOnly       = 0, // Generate in memory only (fast iteration)
    UseCacheOrBake    = 1, // Load baked .pmesh / atlas if present, otherwise bake & save
    ForceRebakeToDisk = 2  // Always re-generate and overwrite cached output on disk
};

struct BakeConfig {
    BakeOption  option          = BakeOption::UseCacheOrBake;
    std::string baked_cache_uri; // Optional e.g. "assets://pmesh/hero_idle.pmesh"
    bool        auto_rebake_on_change = true;
};

// --- 2. Composable Actor Visual & Bake Components ---

struct ActorRenderSource {
    VisualInputVariant input{};
    BakeConfig         bake{};
    glm::vec4          tint{1.0f};
    glm::vec2          pivot{0.5f, 0.5f};
    bool               flip_x = false;
    bool               flip_y = false;
    int32_t            sort_layer = 0;
    bool               dirty = true;
};

// Optional Unity-like state-to-visual binding (pairs with FsmState::current_state)
struct ActorVisualStateMap {
    std::unordered_map<uint32_t, VisualInputVariant> state_inputs;
    uint32_t active_state = UINT32_MAX;
    bool     preserve_bake_config = true;
};

// Tag / status component updated by whichever backend baker handles the entity
enum class BakeStatus : uint8_t {
    Idle      = 0,
    Pending   = 1,
    Ready     = 2,
    Unsupported = 3, // e.g. SvgSource in an Allegro build without SVG support
    Failed    = 4
};

struct ActorBakeState {
    BakeStatus  status = BakeStatus::Idle;
    std::string status_detail;
    uint32_t    revision = 0;
};