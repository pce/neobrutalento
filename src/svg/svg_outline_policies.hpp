// src/svg/svg_outline_policies.hpp
#pragma once
#include "svg/svg_extractor.hpp"
#include <concepts>
#include <cstdint>
#include <string_view>
#include <vector>

// Controls how outlines are extracted and converted into flat points/rings
struct SvgOutlineConfig {
    bool     normalize_to_unit = true;
    bool     flip_y_up         = true;
    uint32_t subdivs_per_cubic = 12;     // Flattening resolution per cubic segment
    float    stroke_width      = 0.0f;   // > 0.0f enables outline ribbon generation
    bool     emit_fill_rings   = true;   // Emit closed loops for cap/extrusion
    bool     emit_stroke_lines = false;  // Emit outline segments for wire/border rendering
};

// Flat polyline output ready for 2D triangulation, ribbon expansion, or GPU upload
struct SvgOutlineBatch {
    std::vector<glm::vec2>       points;       // Flattened 2D contour vertices
    std::vector<SvgSubPathRange> ring_ranges;  // [first_point, point_count, closed, winding]
    glm::vec2                    bounds_min{0.0f};
    glm::vec2                    bounds_max{0.0f};

    void clear() noexcept {
        points.clear();
        ring_ranges.clear();
        bounds_min = glm::vec2{0.0f};
        bounds_max = glm::vec2{0.0f};
    }
};

// C++23 concept for pluggable outline backends (LunaSVG, procedural paths, future glyph outlines)
template <typename Backend>
concept SvgOutlineBackend = requires(Backend& backend,
                                     std::string_view xml,
                                     SvgFlatAsset& flat_out,
                                     const SvgOutlineConfig& cfg) {
    { backend.extract_xml(xml, flat_out, cfg) } -> std::convertible_to<bool>;
};