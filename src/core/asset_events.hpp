// @tag: CORE // ASSET EVENTS
// @title: BakedSvgMeshPayload & BakedSvgOutlinePayload
// @desc: EnTT dispatcher event payloads emitted when background SVG mesh/outline baking completes.
#pragma once

#include <entt/entity/entity.hpp>
#include <glm/vec3.hpp>
#include <string>
#include <vector>
#include <cstdint>
#include "core/asset_uri_resolver.hpp"

/// Event payload emitted upon completion of asynchronous SVG triangle-mesh baking.
struct BakedSvgMeshPayload {
    bool ok = false;
    std::string mesh_name;
    entt::entity target_entity = entt::null;
    std::vector<glm::vec3> vertices;
    std::vector<uint32_t> indices;
};

/// Event payload emitted upon completion of asynchronous SVG stroke-outline baking.
struct BakedSvgOutlinePayload {
    bool ok = false;
    std::string mesh_name;
    entt::entity target_entity = entt::null;
    std::vector<glm::vec3> vertices;
    std::vector<uint32_t> indices;
};


