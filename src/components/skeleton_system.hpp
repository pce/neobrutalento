// @tag: ACTOR SYSTEM // SKELETON FK & RENDERER
// @title: skeleton_system
// @desc: Procedural gait driver, topological 2D forward-kinematics solver, and brutalist limb renderer.
#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <entt/entt.hpp>
#include <algorithm>
#include <cmath>
#include "components/skeleton_actor.hpp"
#include "ui/theme.hpp"

namespace skeleton_system {

/// Updates procedural joint animation and solves world-space Forward Kinematics for all `SkeletonActor2D` entities.
inline void update(entt::registry& reg, float dt) {
    for (auto [ent, tr, skel] : reg.view<Transform, SkeletonActor2D>().each()) {
        float speed = 0.0f;
        if (const auto* rb = reg.try_get<RigidBody>(ent)) {
            speed = std::hypot(rb->vx, rb->vy);
            if (std::abs(rb->vx) > 8.0f) skel.flip_x = (rb->vx < 0.0f);
        }

        // 1. Procedural Gait & Breathing Driver
        float move_blend = std::clamp(speed / 260.0f, 0.0f, 1.0f);
        skel.gait_phase += dt * (2.5f + move_blend * 9.5f) * skel.gait_speed_scale;

        for (uint8_t i = 0; i < skel.bone_count; ++i) {
            skel.bones[i].anim_x = 0.0f;
            skel.bones[i].anim_y = 0.0f;
            skel.bones[i].anim_angle = 0.0f;
        }

        if (skel.gait == ProceduralGait::BreatheIdle && skel.bone_count > 0) {
            skel.bones[0].anim_y = std::sin(skel.gait_phase) * 2.5f;
        } else if (skel.gait == ProceduralGait::BipedWalkRun && skel.bone_count >= 7) {
            float swing = std::sin(skel.gait_phase) * (0.12f + move_blend * 0.68f);
            float bob   = std::abs(std::cos(skel.gait_phase)) * (1.2f + move_blend * 3.5f);

            skel.bones[0].anim_y     = -bob;                 // Pelvis bounce
            skel.bones[1].anim_angle = move_blend * 0.14f;   // Forward torso lean
            skel.bones[2].anim_angle = -move_blend * 0.08f;  // Head counter-stabilize
            skel.bones[3].anim_angle =  swing * 0.85f;       // Back arm opposite leg
            skel.bones[4].anim_angle = -swing * 0.85f;       // Front arm
            skel.bones[5].anim_angle = -swing;               // Back leg
            skel.bones[6].anim_angle =  swing;               // Front leg
        }

        // 2. Topological Forward Kinematics (Parent Index < Child Index)
        float dir_sign = skel.flip_x ? -1.0f : 1.0f;
        for (uint8_t i = 0; i < skel.bone_count; ++i) {
            BoneSlot& b = skel.bones[i];
            float lx = (b.rest_x + b.anim_x) * dir_sign;
            float ly = (b.rest_y + b.anim_y);
            float la = (b.rest_angle + b.anim_angle) * dir_sign;
            if (skel.flip_x && b.visual == LimbVisualKind::CapsuleLimb) {
                la = 3.1415926f - (b.rest_angle + b.anim_angle);
            }

            if (b.parent_idx >= 0 && b.parent_idx < static_cast<int8_t>(i)) {
                const BoneSlot& p = skel.bones[b.parent_idx];
                float c = std::cos(p.world_angle);
                float s = std::sin(p.world_angle);
                b.world_x = p.world_x + (lx * c - ly * s) * p.scale;
                b.world_y = p.world_y + (lx * s + ly * c) * p.scale;
                b.world_angle = p.world_angle + la;
                b.scale = p.scale;
            } else {
                float c = std::cos(tr.rotation);
                float s = std::sin(tr.rotation);
                b.world_x = tr.x + (lx * c - ly * s) * tr.scale;
                b.world_y = tr.y + (lx * s + ly * c) * tr.scale;
                b.world_angle = tr.rotation + la;
                b.scale = tr.scale;
            }
        }
    }
}

/// Renders all `SkeletonActor2D` entities sorted by per-bone `z_order`.
inline void render_all(entt::registry& reg, const NeoTheme& t) {
    for (auto [ent, skel] : reg.view<SkeletonActor2D>().each()) {
        if (skel.bone_count == 0) continue;

        // Build small stack index list sorted by z_order
        std::array<uint8_t, SkeletonActor2D::kMaxBones> order{};
        for (uint8_t i = 0; i < skel.bone_count; ++i) order[i] = i;
        std::sort(order.begin(), order.begin() + skel.bone_count, [&](uint8_t a, uint8_t b) {
            return skel.bones[a].z_order < skel.bones[b].z_order;
        });

        for (uint8_t k = 0; k < skel.bone_count; ++k) {
            const BoneSlot& b = skel.bones[order[k]];
            if (b.visual == LimbVisualKind::None) continue;

            ALLEGRO_COLOR fill = (b.style == FillStyle::Inverted) ? t.ink : t.bg;
            ALLEGRO_COLOR rim  = (b.style == FillStyle::Inverted) ? t.bg  : t.ink;
            bool filled = (b.style != FillStyle::Wireframe);

            if (b.visual == LimbVisualKind::Circle) {
                float r = b.half_w * b.scale;
                if (filled) {
                    al_draw_filled_circle(b.world_x + t.shadow_offset, b.world_y + t.shadow_offset, r, t.ink);
                    al_draw_filled_circle(b.world_x, b.world_y, r, fill);
                }
                al_draw_circle(b.world_x, b.world_y, r, rim, t.border_width);

            } else if (b.visual == LimbVisualKind::CapsuleLimb) {
                float len = b.half_w * b.scale;
                float thick = b.half_h * b.scale * 2.0f;
                float ex = b.world_x + std::cos(b.world_angle) * len;
                float ey = b.world_y + std::sin(b.world_angle) * len;

                al_draw_line(b.world_x + t.shadow_offset, b.world_y + t.shadow_offset,
                             ex + t.shadow_offset, ey + t.shadow_offset, t.ink, thick);
                al_draw_line(b.world_x, b.world_y, ex, ey, fill, thick);
                al_draw_circle(b.world_x, b.world_y, thick * 0.45f, rim, 1.5f);
                al_draw_circle(ex, ey, thick * 0.40f, rim, 1.5f);

            } else if (b.visual == LimbVisualKind::Box) {
                ALLEGRO_TRANSFORM prev, xf;
                al_copy_transform(&prev, al_get_current_transform());
                al_identity_transform(&xf);
                al_scale_transform(&xf, b.scale, b.scale);
                al_rotate_transform(&xf, b.world_angle);
                al_translate_transform(&xf, b.world_x, b.world_y);
                al_compose_transform(&xf, &prev);
                al_use_transform(&xf);

                if (filled) {
                    al_draw_filled_rectangle(-b.half_w + t.shadow_offset, -b.half_h + t.shadow_offset,
                                             b.half_w + t.shadow_offset, b.half_h + t.shadow_offset, t.ink);
                    al_draw_filled_rectangle(-b.half_w, -b.half_h, b.half_w, b.half_h, fill);
                }
                al_draw_rectangle(-b.half_w, -b.half_h, b.half_w, b.half_h, rim, t.border_width);
                al_use_transform(&prev);

            } else if (b.visual == LimbVisualKind::Bitmap && b.bitmap) {
                float bw = static_cast<float>(al_get_bitmap_width(b.bitmap));
                float bh = static_cast<float>(al_get_bitmap_height(b.bitmap));
                al_draw_scaled_rotated_bitmap(b.bitmap, bw * 0.5f, bh * 0.5f,
                                              b.world_x, b.world_y, b.scale, b.scale, b.world_angle, 0);
            }
        }
    }
}

} // namespace skeleton_system
