#pragma once
#include <entt/entt.hpp>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <limits>
#include "world/components.hpp"
#include "world/visuals.hpp"
#include "core/input.hpp"

enum class TeamId : uint8_t {
    Home = 0, // Player 1's Team
    Away = 1  // Player 2 or Full AI Team
};

enum class ControlDriver : uint8_t {
    ManualP1,
    ManualP2,
    AiBot
};

// Tag for the ball / puck / primary objective
struct ObjectiveBallTag {};

// Attach to ANY actor that belongs to a team
struct TeamMember {
    TeamId team = TeamId::Home;
    ControlDriver driver = ControlDriver::AiBot;

    // Home formation anchor (where the actor returns when off-ball)
    float anchor_x = 0.0f;
    float anchor_y = 0.0f;
    float move_speed = 320.0f;
    float kick_power = 680.0f;
    float switch_cooldown = 0.0f;
};

// Normalized steering output produced by EITHER InputState OR AI
struct SteerIntent {
    float dir_x = 0.0f;
    float dir_y = 0.0f;
    bool kick_pressed = false;
    bool switch_pressed = false;
};

namespace world_team {

// 1. Auto-assigns ManualP1 to the nearest Home actor (or cycles on switch_pressed)
inline void update_focus(entt::registry& reg, const InputState& p1_input,
                         bool p2_active, const InputState* p2_input = nullptr) {
    // Locate primary ball (if present)
    float ball_x = 0.0f, ball_y = 0.0f;
    bool has_ball = false;
    for (auto [b_ent, b_tr] : reg.view<ObjectiveBallTag, Transform>().each()) {
        ball_x = b_tr.x;
        ball_y = b_tr.y;
        has_ball = true;
        break;
    }

    auto assign_team_focus = [&](TeamId target_team, ControlDriver manual_slot, const InputState& in) {
        entt::entity current_focused = entt::null;
        entt::entity nearest_ent = entt::null;
        entt::entity second_nearest_ent = entt::null;
        float best_dist_sq = std::numeric_limits<float>::max();
        float second_dist_sq = std::numeric_limits<float>::max();

        for (auto [ent, tr, member] : reg.view<Transform, TeamMember>().each()) {
            if (member.team != target_team) continue;
            if (member.driver == manual_slot) current_focused = ent;

            float d_sq = has_ball
                ? ((tr.x - ball_x) * (tr.x - ball_x) + (tr.y - ball_y) * (tr.y - ball_y))
                : 0.0f;

            if (d_sq ().each()) {
            if (member.team != target_team) continue;
            member.driver = (ent == chosen) ? manual_slot : ControlDriver::AiBot;

            if (auto* vis = reg.try_get<ShapeRender>(ent)) {
                if (target_team == TeamId::Home) {
                    vis->style = (ent == chosen) ? FillStyle::Inverted : FillStyle::Paper;
                }
            }
        }
    };

    assign_team_focus(TeamId::Home, ControlDriver::ManualP1, p1_input);

    // Seamless drop-in: if P2 is inactive, entire Away team defaults to AiBot
    if (p2_active && p2_input) {
        assign_team_focus(TeamId::Away, ControlDriver::ManualP2, *p2_input);
    } else {
        for (auto [ent, member] : reg.view<TeamMember>().each()) {
            if (member.team == TeamId::Away) member.driver = ControlDriver::AiBot;
        }
    }
}

// 2. Populates SteerIntent from InputState (for human-focused) or Tactical AI (for bots)
inline void update_intents(entt::registry& reg, const InputState& p1_input,
                           const InputState* p2_input = nullptr) {
    float ball_x = 0.0f, ball_y = 0.0f;
    bool has_ball = false;
    for (auto [b_ent, b_tr] : reg.view<ObjectiveBallTag, Transform>().each()) {
        ball_x = b_tr.x;
        ball_y = b_tr.y;
        has_ball = true;
        break;
    }

    for (auto [ent, tr, member, intent] : reg.view<Transform, TeamMember, SteerIntent>().each()) {
        intent = {}; // Reset per frame

        if (member.driver == ControlDriver::ManualP1) {
            intent.dir_x = p1_input.move_x;
            intent.dir_y = p1_input.move_y;
            intent.kick_pressed = p1_input.is_pressed(GameAction::Jump);
        } else if (member.driver == ControlDriver::ManualP2 && p2_input) {
            intent.dir_x = p2_input->move_x;
            intent.dir_y = p2_input->move_y;
            intent.kick_pressed = p2_input->is_pressed(GameAction::Jump);
        } else {
            // AiBot behavior: chase ball if near formation anchor, otherwise hold formation
            float target_x = member.anchor_x;
            float target_y = member.anchor_y;

            if (has_ball) {
                float dist_to_anchor = std::hypot(ball_x - member.anchor_x, ball_y - member.anchor_y);
                if (dist_to_anchor < 260.0f) {
                    target_x = ball_x;
                    target_y = ball_y;
                } else {
                    // Shift formation subtly toward ball
                    target_x += (ball_x - member.anchor_x) * 0.25f;
                    target_y += (ball_y - member.anchor_y) * 0.25f;
                }
            }

            float dx = target_x - tr.x;
            float dy = target_y - tr.y;
            float dist = std::hypot(dx, dy);
            if (dist > 8.0f) {
                intent.dir_x = (dx / dist) * 0.85f; // AI moves slightly slower than human focus
                intent.dir_y = (dy / dist) * 0.85f;
            }
            if (has_ball && std::hypot(ball_x - tr.x, ball_y - tr.y) < 34.0f) {
                intent.kick_pressed = true;
            }
        }
    }
}

// 3. Applies SteerIntent to RigidBody velocity & executes ball kicks
inline void apply_movement_and_kicks(entt::registry& reg, float dt) {
    // Apply velocities to all team members uniformly
    for (auto [ent, rb, member, intent] : reg.view<RigidBody, TeamMember, SteerIntent>().each()) {
        float target_vx = intent.dir_x * member.move_speed;
        float target_vy = intent.dir_y * member.move_speed;
        float accel = std::clamp(12.0f * dt, 0.0f, 1.0f);
        rb.vx += (target_vx - rb.vx) * accel;
        rb.vy += (target_vy - rb.vy) * accel;
    }

    // Check kick impulses against ObjectiveBallTag
    for (auto [b_ent, b_tr, b_rb] : reg.view<ObjectiveBallTag, Transform, RigidBody>().each()) {
        for (auto [p_ent, p_tr, member, intent] : reg.view<Transform, TeamMember, SteerIntent>().each()) {
            if (!intent.kick_pressed) continue;

            float dx = b_tr.x - p_tr.x;
            float dy = b_tr.y - p_tr.y;
            float dist = std::hypot(dx, dy);
            if (dist < 42.0f && dist > 0.001f) {
                b_rb.vx = (dx / dist) * member.kick_power;
                b_rb.vy = (dy / dist) * member.kick_power;
            }
        }
    }
}

} // namespace world_team
