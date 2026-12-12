#ifdef HAVE_LUNASVG
// src/svg/svg_extractor.cpp
#include "svg/svg_extractor.hpp"
#include <lunasvg.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {

// Applies LunaSVG's 2D affine matrix (a, b, c, d, e, f) to a 2D point
[[nodiscard]] inline glm::vec2 apply_lunasvg_matrix(const lunasvg::Matrix& m, float x, float y) noexcept {
    return glm::vec2{
        m.a * x + m.c * y + m.e,
        m.b * x + m.d * y + m.f
    };
}

// Elevates a line segment into a degree-3 cubic Bezier for uniform GPU evaluation
inline void emit_line_as_cubic(SvgFlatAsset& out, glm::vec2 p0, glm::vec2 p3) {
    if (glm::dot(p3 - p0, p3 - p0) < 1e-10f) return; // Skip degenerate zero-length edges
    out.segments.push_back(SvgCubicSegment{
        .p0 = p0,
        .p1 = p0 + (p3 - p0) * (1.0f / 3.0f),
        .p2 = p0 + (p3 - p0) * (2.0f / 3.0f),
        .p3 = p3
    });
}

// Elevates a quadratic Bezier (q0, q1, q2) into an exact cubic Bezier
inline void emit_quad_as_cubic(SvgFlatAsset& out, glm::vec2 q0, glm::vec2 q1, glm::vec2 q2) {
    out.segments.push_back(SvgCubicSegment{
        .p0 = q0,
        .p1 = q0 + (2.0f / 3.0f) * (q1 - q0),
        .p2 = q2 + (2.0f / 3.0f) * (q1 - q2),
        .p3 = q2
    });
}

void extract_path_segments(const lunasvg::Path& path,
                           const lunasvg::Matrix& world_xform,
                           SvgFlatAsset& out) {
    lunasvg::PathIterator it(path);

    glm::vec2 start_pt{0.0f};
    glm::vec2 cur_pt{0.0f};
    uint32_t subpath_start_seg = static_cast<uint32_t>(out.segments.size());
    bool has_open_subpath = false;

    auto flush_subpath = [&](bool is_closed) {
        if (!has_open_subpath) return;
        uint32_t end_seg = static_cast<uint32_t>(out.segments.size());
        if (end_seg > subpath_start_seg) {
            out.subpaths.push_back(SvgSubPathRange{
                .first_segment = subpath_start_seg,
                .segment_count = end_seg - subpath_start_seg,
                .closed        = is_closed ? 1u : 0u,
                .winding_rule  = 0u
            });
        }
        has_open_subpath = false;
    };

    while (!it.isDone()) {
        const auto& seg = it.currentSegment();
        switch (seg.command) {
            case lunasvg::PathCommand::MoveTo: {
                flush_subpath(false);
                start_pt = apply_lunasvg_matrix(world_xform, seg.x1, seg.y1);
                cur_pt   = start_pt;
                subpath_start_seg = static_cast<uint32_t>(out.segments.size());
                has_open_subpath  = true;
                break;
            }
            case lunasvg::PathCommand::LineTo: {
                glm::vec2 p3 = apply_lunasvg_matrix(world_xform, seg.x1, seg.y1);
                emit_line_as_cubic(out, cur_pt, p3);
                cur_pt = p3;
                break;
            }
            case lunasvg::PathCommand::QuadTo: {
                glm::vec2 q1 = apply_lunasvg_matrix(world_xform, seg.x1, seg.y1);
                glm::vec2 q2 = apply_lunasvg_matrix(world_xform, seg.x2, seg.y2);
                emit_quad_as_cubic(out, cur_pt, q1, q2);
                cur_pt = q2;
                break;
            }
            case lunasvg::PathCommand::CubicTo: {
                glm::vec2 p1 = apply_lunasvg_matrix(world_xform, seg.x1, seg.y1);
                glm::vec2 p2 = apply_lunasvg_matrix(world_xform, seg.x2, seg.y2);
                glm::vec2 p3 = apply_lunasvg_matrix(world_xform, seg.x3, seg.y3);
                out.segments.push_back(SvgCubicSegment{
                    .p0 = cur_pt,
                    .p1 = p1,
                    .p2 = p2,
                    .p3 = p3
                });
                cur_pt = p3;
                break;
            }
            case lunasvg::PathCommand::Close: {
                emit_line_as_cubic(out, cur_pt, start_pt);
                cur_pt = start_pt;
                flush_subpath(true);
                break;
            }
        }
        it.next();
    }

    flush_subpath(false);
}

// Recursively walks <svg>, <g>, <path>, <rect>, <circle>, <polygon>, etc.
void traverse_element(const lunasvg::Element& elem,
                      const lunasvg::Matrix& parent_xform,
                      SvgFlatAsset& out) {
    if (elem.isNull()) return;

    // Accumulate local SVG transform attribute (translate, rotate, scale, matrix, skewX/Y)
    lunasvg::Matrix local_xform = elem.getLocalMatrix();
    lunasvg::Matrix world_xform = parent_xform * local_xform;

    // LunaSVG converts <rect>, <circle>, <ellipse>, <polygon>, <polyline> into a Path
    if (elem.isGeometry()) {
        lunasvg::Path path = elem.getPath();
        if (!path.isEmpty()) {
            extract_path_segments(path, world_xform, out);
        }
    }

    for (const auto& child : elem.children()) {
        traverse_element(child, world_xform, out);
    }
}

void compute_bounds_and_normalize(SvgFlatAsset& asset, bool normalize_to_unit) {
    if (asset.segments.empty()) return;

    glm::vec2 bmin{std::numeric_limits<float>::max()};
    glm::vec2 bmax{std::numeric_limits<float>::lowest()};

    for (const auto& s : asset.segments) {
        for (glm::vec2 p : {s.p0, s.p1, s.p2, s.p3}) {
            bmin = glm::min(bmin, p);
            bmax = glm::max(bmax, p);
        }
    }

    asset.bounds_min = bmin;
    asset.bounds_max = bmax;

    if (!normalize_to_unit) return;

    glm::vec2 center = (bmin + bmax) * 0.5f;
    glm::vec2 extent = bmax - bmin;
    float max_dim = std::max(extent.x, extent.y);
    if (max_dim <= 1e-6f) return;

    // Center at (0,0), flip SVG +Y-down to 3D +Y-up, and fit inside [-0.5, 0.5]
    float inv_scale = 1.0f / max_dim;
    auto norm_pt = [&](glm::vec2 p) -> glm::vec2 {
        glm::vec2 centered = (p - center) * inv_scale;
        return glm::vec2{centered.x, -centered.y};
    };

    for (auto& s : asset.segments) {
        s.p0 = norm_pt(s.p0);
        s.p1 = norm_pt(s.p1);
        s.p2 = norm_pt(s.p2);
        s.p3 = norm_pt(s.p3);
    }

    asset.bounds_min = glm::vec2{-0.5f * extent.x * inv_scale, -0.5f * extent.y * inv_scale};
    asset.bounds_max = -asset.bounds_min;
}

} // namespace

bool SvgExtractor::extract_from_file(const char* filepath, SvgFlatAsset& out_asset, bool normalize_to_unit) {
    auto doc = lunasvg::Document::loadFromFile(filepath);
    if (!doc) return false;

    out_asset.clear();
    traverse_element(doc->documentElement(), lunasvg::Matrix{}, out_asset);
    compute_bounds_and_normalize(out_asset, normalize_to_unit);
    return !out_asset.segments.empty();
}

bool SvgExtractor::extract_from_data(std::string_view svg_xml, SvgFlatAsset& out_asset, bool normalize_to_unit) {
    auto doc = lunasvg::Document::loadFromData(svg_xml.data(), svg_xml.size());
    if (!doc) return false;

    out_asset.clear();
    traverse_element(doc->documentElement(), lunasvg::Matrix{}, out_asset);
    compute_bounds_and_normalize(out_asset, normalize_to_unit);
    return !out_asset.segments.empty();
}
} // namespace svg
#endif