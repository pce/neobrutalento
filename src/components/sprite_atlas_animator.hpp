// src/components/sprite_atlas_animator.hpp
#pragma once
#include "components/media_sources.hpp"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

struct SpriteAtlasClip {
    uint32_t start_cell  = 0;
    uint32_t cell_count  = 1;
    uint32_t sheet_cols  = 1;
    uint32_t sheet_rows  = 1;
    float    fps         = 12.0f;
    bool     loop        = true;
    bool     ping_pong   = false;
};

struct SpriteAtlasAnimator {
    SpriteAtlasClip clip{};
    float           elapsed_sec = 0.0f;
    uint32_t        active_cell = 0;
    bool            playing     = true;
    bool            finished    = false;
};

// Normalized [0..1] UV sub-rectangle updated whenever `active_cell` changes
struct AtlasUvRect {
    glm::vec2 uv_offset{0.0f, 0.0f};
    glm::vec2 uv_scale{1.0f, 1.0f};
};

[[nodiscard]] inline AtlasUvRect compute_atlas_uv_rect(uint32_t cell_index,
                                                       uint32_t sheet_cols,
                                                       uint32_t sheet_rows) noexcept {
    const uint32_t cols = std::max(sheet_cols, 1u);
    const uint32_t rows = std::max(sheet_rows, 1u);
    const uint32_t col  = cell_index % cols;
    const uint32_t row  = (cell_index / cols) % rows;

    const float du = 1.0f / static_cast<float>(cols);
    const float dv = 1.0f / static_cast<float>(rows);

    return AtlasUvRect{
        .uv_offset = glm::vec2{static_cast<float>(col) * du, static_cast<float>(row) * dv},
        .uv_scale  = glm::vec2{du, dv}
    };
}

inline void step_sprite_atlas_animators(entt::registry& reg, float dt) {
    const float safe_dt = std::clamp(dt, 0.0f, 0.05f);

    for (auto [entity, anim] : reg.view<SpriteAtlasAnimator>().each()) {
        if (anim.clip.cell_count == 0u || anim.clip.fps <= 0.0f) continue;

        if (anim.playing) {
            anim.elapsed_sec += safe_dt;
        }

        const uint32_t raw_step = static_cast<uint32_t>(std::floor(anim.elapsed_sec * anim.clip.fps));
        uint32_t local_idx = 0u;

        if (anim.clip.ping_pong && anim.clip.cell_count > 1u) {
            const uint32_t cycle = (anim.clip.cell_count - 1u) * 2u;
            const uint32_t pos = anim.clip.loop ? (raw_step % cycle) : std::min(raw_step, cycle);
            local_idx = (pos < anim.clip.cell_count) ? pos : (cycle - pos);
            anim.finished = (!anim.clip.loop && raw_step >= cycle);
        } else if (anim.clip.loop) {
            local_idx = raw_step % anim.clip.cell_count;
            anim.finished = false;
        } else {
            if (raw_step >= anim.clip.cell_count) {
                local_idx = anim.clip.cell_count - 1u;
                anim.finished = true;
            } else {
                local_idx = raw_step;
                anim.finished = false;
            }
        }

        const uint32_t next_cell = anim.clip.start_cell + local_idx;
        const bool cell_changed = (next_cell != anim.active_cell) || !reg.all_of<AtlasUvRect>(entity);
        anim.active_cell = next_cell;

        if (cell_changed) {
            reg.emplace_or_replace<AtlasUvRect>(
                entity,
                compute_atlas_uv_rect(next_cell, anim.clip.sheet_cols, anim.clip.sheet_rows));

            if (auto* img = reg.try_get<ImageSourceComponent>(entity)) {
                img->cell_index = next_cell;
                img->dirty = true;
            }
        }
    }
}