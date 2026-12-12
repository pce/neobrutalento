// @tag: COMPONENT // SKELETON & SHAPE ACTOR
// @title: SkeletonActor2D & BoneSlot
// @desc: Unified 1-to-16 joint forward-kinematics component supporting single shapes, articulated characters, and procedural gait/aim animation.
#pragma once

#include <allegro5/allegro.h>
#include <entt/entt.hpp>
#include <array>
#include <cstdint>
#include <cmath>
#include "world/components.hpp"

enum class LimbVisualKind : uint8_t {
    None = 0,
    Circle,
    Box,
    CapsuleLimb, // Tapered bone segment connecting joint -> child/tip
    Polygon,
    Bitmap       // Textured sprite attachment (head, weapon, shield)
};

struct BoneSlot {
    int8_t parent_idx = -1;       // -1 = root (attached to entity Transform); must be < own index

    // Bind / Rest Pose (local to parent joint)
    float rest_x = 0.0f;
    float rest_y = 0.0f;
    float rest_angle = 0.0f;

    // Animated Local Offset (written by procedural gait / state machine / IK)
    float anim_x = 0.0f;
    float anim_y = 0.0f;
    float anim_angle = 0.0f;
    float scale = 1.0f;

    // Solved World-Space Transform (computed each frame by FK solver)
    float world_x = 0.0f;
    float world_y = 0.0f;
    float world_angle = 0.0f;

    // Visual Descriptor for this Bone
    LimbVisualKind visual = LimbVisualKind::Box;
    FillStyle style = FillStyle::Paper;
    float half_w = 10.0f;         // Radius for Circle/Polygon, half-width for Box, length for CapsuleLimb
    float half_h = 10.0f;         // Half-height for Box, tip radius for CapsuleLimb
    uint8_t sides = 4;
    int8_t z_order = 0;           // Draw order relative to sibling limbs (back arm < torso < front arm)
    ALLEGRO_BITMAP* bitmap = nullptr;
};

enum class ProceduralGait : uint8_t {
    Static = 0,
    BreatheIdle,
    BipedWalkRun,
    QuadrupedGallop,
    SerpentWave
};

struct SkeletonActor2D {
    static constexpr size_t kMaxBones = 16;

    std::array<BoneSlot, kMaxBones> bones{};
    uint8_t bone_count = 0;

    ProceduralGait gait = ProceduralGait::BreatheIdle;
    float gait_phase = 0.0f;
    float gait_speed_scale = 1.0f;
    float look_angle = 0.0f;      // Optional head/weapon aim target angle (radians)
    bool flip_x = false;

    int8_t add_bone(BoneSlot slot) {
        if (bone_count >= kMaxBones) return -1;
        int8_t idx = static_cast<int8_t>(bone_count++);
        bones[idx] = slot;
        return idx;
    }

    // Archetype 1: Single Basic Shape Actor (1-Bone Skeleton)
    static SkeletonActor2D make_basic_shape(LimbVisualKind kind, FillStyle style, float hw, float hh = 0.0f, uint8_t sides = 4) {
        SkeletonActor2D skel;
        skel.gait = ProceduralGait::BreatheIdle;
        skel.add_bone(BoneSlot{
            .parent_idx = -1,
            .visual = kind,
            .style = style,
            .half_w = hw,
            .half_h = (hh > 0.0f) ? hh : hw,
            .sides = sides
        });
        return skel;
    }

    // Archetype 2: 8-Joint Articulated Martial Artist / Wanderer (Pelvis, Torso, Head, Scarf, 2 Arms, 2 Legs)
    static SkeletonActor2D make_biped_wanderer() {
        SkeletonActor2D skel;
        skel.gait = ProceduralGait::BipedWalkRun;

        // 0: Pelvis (Root)
        skel.add_bone({ .parent_idx = -1, .visual = LimbVisualKind::Box, .style = FillStyle::Inverted, .half_w = 9.0f, .half_h = 5.0f, .z_order = 0 });
        // 1: Torso (child of Pelvis)
        skel.add_bone({ .parent_idx = 0, .rest_y = -14.0f, .visual = LimbVisualKind::Box, .style = FillStyle::Paper, .half_w = 11.0f, .half_h = 13.0f, .z_order = 1 });
        // 2: Head (child of Torso)
        skel.add_bone({ .parent_idx = 1, .rest_y = -18.0f, .visual = LimbVisualKind::Circle, .style = FillStyle::Paper, .half_w = 9.0f, .z_order = 2 });
        // 3: Back Arm (child of Torso)
        skel.add_bone({ .parent_idx = 1, .rest_x = -4.0f, .rest_y = -8.0f, .rest_angle = 1.57f, .visual = LimbVisualKind::CapsuleLimb, .style = FillStyle::Inverted, .half_w = 18.0f, .half_h = 3.5f, .z_order = -1 });
        // 4: Front Arm (child of Torso)
        skel.add_bone({ .parent_idx = 1, .rest_x = 4.0f, .rest_y = -8.0f, .rest_angle = 1.57f, .visual = LimbVisualKind::CapsuleLimb, .style = FillStyle::Paper, .half_w = 18.0f, .half_h = 3.5f, .z_order = 3 });
        // 5: Back Leg (child of Pelvis)
        skel.add_bone({ .parent_idx = 0, .rest_x = -4.0f, .rest_y = 4.0f, .rest_angle = 1.57f, .visual = LimbVisualKind::CapsuleLimb, .style = FillStyle::Inverted, .half_w = 20.0f, .half_h = 4.0f, .z_order = -1 });
        // 6: Front Leg (child of Pelvis)
        skel.add_bone({ .parent_idx = 0, .rest_x = 4.0f, .rest_y = 4.0f, .rest_angle = 1.57f, .visual = LimbVisualKind::CapsuleLimb, .style = FillStyle::Paper, .half_w = 20.0f, .half_h = 4.0f, .z_order = 2 });
        return skel;
    }
};
