// src/svg/svg_extractor.hpp
#pragma once

#include <lunasvg.h>
#include <glm/vec2.hpp>
#include <vector>
#include <cstdint>

// A flattened SVG asset converted to GPU-friendly cubic Bezier segments
struct SvgCubicSegment {
    glm::vec2 p0;
    glm::vec2 p1;
    glm::vec2 p2;
    glm::vec2 p3;
};

struct SvgSubPathRange {
    uint32_t first_segment = 0u;
    uint32_t segment_count = 0u;
    uint32_t closed        = 0u; // 1 = closed, 0 = open
    uint32_t winding_rule  = 0u; // 0 = even-odd, 1 = non-zero
};

// A flattened SVG asset converted to GPU-friendly cubic Bezier segments
struct SvgFlatAsset {
    std::vector<SvgCubicSegment> segments;
    std::vector<SvgSubPathRange> subpaths;
    glm::vec2 bounds_min;
    glm::vec2 bounds_max;
};

// Extracts SVG to a flat asset with cubic Bezier segments
class SvgExtractor {
public:
    // Extract from file
    [[nodiscard]] bool extract_from_file(const char* filepath, SvgFlatAsset& out_asset, bool normalize_to_unit = true);

    // Extract from XML data
    [[nodiscard]] bool extract_from_data(std::string_view svg_xml, SvgFlatAsset& out_asset, bool normalize_to_unit = true);
};
